#include "network.hpp"
#include "update_track.hpp"
#include "night_update_policy.hpp"
#include "bsp/esp-bsp.h"
#ifdef CONFIG_BSP_SD_FORMAT_ON_MOUNT_FAIL
#error "Updates must never format an SD card"
#endif
#include "wifi_retry.hpp"
#include "update_activity.hpp"
#include "wifi_session_policy.hpp"
#include "nvs.h"
#include "ota_stream.hpp"
#ifdef HW_SD_GRAPHICS
#include "graphics_device.hpp"
#endif
#include <algorithm>
#include <atomic>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <memory>
#include <ctime>
#include "cJSON.h"
#include "esp_crt_bundle.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/idf_additions.h"
#include "mbedtls/base64.h"
#include "mbedtls/pk.h"
#include "mbedtls/sha256.h"

extern const unsigned char release_public_start[] asm("_binary_release_public_pem_start");
namespace hw {
namespace {
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
constexpr char board[]="waveshare-esp32-s3-touch-amoled-2.06";
#else
constexpr char board[]="waveshare-esp32-s3-touch-amoled-1.8";
#endif
portMUX_TYPE guard=portMUX_INITIALIZER_UNLOCKED;
NetworkStatus status{};
UpdateActivity updateActivity;
WifiScan scanStatus{};
std::atomic<bool> externalPower{false},autoJob{false},autoPending{false},autoInstallAllowed{false},stagedAutomatic{false};
std::uint64_t chargeRetryAt=0;
NightUpdatePolicy nightPolicy;
std::uint64_t completedAutoSlot=~std::uint64_t(0);
std::atomic<bool> scanning{false};
std::atomic<bool> worker{false};
esp_timer_handle_t reconnectTimer=nullptr;
WifiRetry retry;
std::atomic<bool> radioReady{false},idleRadio{false};
std::atomic<int> appliedRadioMode{-1};
std::atomic<std::int64_t> setupDeadline{0};
bool sntpReady=false;
std::atomic<unsigned> disconnectReason{0};
void wifiDetail(const char* text){portENTER_CRITICAL(&guard);std::snprintf(status.wifiDetail,sizeof(status.wifiDetail),"%s",text);portEXIT_CRITICAL(&guard);}
const char* joinFailure(){
 switch(disconnectReason.load()){
 case WIFI_REASON_AUTH_FAIL:case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:case WIFI_REASON_HANDSHAKE_TIMEOUT:return "Login failed. Check password / router security.";
 case WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY:case WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD:return "Router security is incompatible. Check Wi-Fi settings.";
 case WIFI_REASON_NO_AP_FOUND:case WIFI_REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD:case WIFI_REASON_BEACON_TIMEOUT:return "Network unavailable. Move closer and retry.";
 case WIFI_REASON_ASSOC_TOOMANY:return "Router is full. Retry shortly.";
 default:return "Could not get a connection / address. Retry Wi-Fi.";
 }
}
// Preserve credentials and security settings; remove stale AP/channel pinning.
bool prepareSavedStation(){
 wifi_config_t cfg{};if(esp_wifi_get_config(WIFI_IF_STA,&cfg)!=ESP_OK)return false;
 if(cfg.sta.scan_method==WIFI_ALL_CHANNEL_SCAN&&cfg.sta.sort_method==WIFI_CONNECT_AP_BY_SIGNAL&&!cfg.sta.bssid_set&&!cfg.sta.channel&&cfg.sta.failure_retry_cnt==2&&cfg.sta.sae_pwe_h2e==WPA3_SAE_PWE_BOTH)return true;
 cfg.sta.scan_method=WIFI_ALL_CHANNEL_SCAN;cfg.sta.sort_method=WIFI_CONNECT_AP_BY_SIGNAL;cfg.sta.bssid_set=false;cfg.sta.channel=0;cfg.sta.failure_retry_cnt=2;cfg.sta.sae_pwe_h2e=WPA3_SAE_PWE_BOTH;
 return esp_wifi_set_config(WIFI_IF_STA,&cfg)==ESP_OK;
}
void applyRadioPower(){
 if(!radioReady||worker)return;
 const auto mode=idleRadio.load()?WIFI_PS_MAX_MODEM:WIFI_PS_MIN_MODEM;
 if(appliedRadioMode.load()!=int(mode)&&esp_wifi_set_ps(mode)==ESP_OK)appliedRadioMode=int(mode);
}
bool stopRadio(){
 if(!radioReady)return true;
 const bool wasConnected=network_status().connected;
 esp_wifi_disconnect();const auto err=esp_wifi_stop();
 if(err!=ESP_OK&&err!=ESP_ERR_WIFI_NOT_STARTED){ESP_LOGW("hw_wifi","Radio stop failed: %s",esp_err_to_name(err));return false;}
 if(sntpReady){esp_netif_sntp_deinit();sntpReady=false;}
 radioReady=false;setupDeadline=0;appliedRadioMode=-1;
 portENTER_CRITICAL(&guard);status.connected=false;status.radioActive=false;retry.manual();portEXIT_CRITICAL(&guard);if(wasConnected)wifiDetail("Password saved. Wi-Fi off to save power.");return true;
}
void finishWorker(){
 appliedRadioMode=-1;
 const auto now=esp_timer_get_time()/1000;
 const bool setupOpen=!autoJob&&setupDeadline.load()>now;
 if(!externalPower&&!setupOpen)stopRadio();
 updateActivity.finish(esp_timer_get_time(),network_status().update==UpdateStage::Ready);
 worker=false;applyRadioPower();
}
bool claimWorker(){
 portENTER_CRITICAL(&guard);const bool free=!worker&&!scanning;if(free)worker=true;portEXIT_CRITICAL(&guard);return free;
}
#ifdef HW_SD_GRAPHICS
constexpr bool compiledSd=true;
#else
constexpr bool compiledSd=false;
#endif
bool selectedSd=compiledSd,jobSd=compiledSd;
const esp_partition_t* staged=nullptr;
struct Release { char url[512],version[32],sha[65]; std::uint32_t size,build; bool sd=false;
#ifdef HW_SD_GRAPHICS
 char graphicsUrl[512]{},graphicsSha[65]{};std::uint32_t graphicsSize=0;
#endif
} release{};
void stage(UpdateStage s,const char* detail,unsigned percent=0) {
  portENTER_CRITICAL(&guard); status.update=s;status.percent=percent;
  std::snprintf(status.detail,sizeof(status.detail),"%s",detail); portEXIT_CRITICAL(&guard);
}
bool https(const char* url) { return url && std::strncmp(url,"https://",8)==0 && std::strlen(url)<512 && !std::strchr(url,'\n') && !std::strchr(url,'\r'); }
bool get(esp_http_client_handle_t client,std::string& result) {
  if(esp_http_client_open(client,0)!=ESP_OK) return false;
  const auto size=esp_http_client_fetch_headers(client);
  if(esp_http_client_get_status_code(client)!=200 || size>8192) return false;
  std::array<char,512> buffer{}; int n=0;
  while((n=esp_http_client_read(client,buffer.data(),buffer.size()))>0) {
    if(result.size()+n>8192) return false;
    result.append(buffer.data(),n);
  }
  return n==0 && esp_http_client_is_complete_data_received(client);
}
esp_http_client_handle_t clientFor(const char* url) {
  esp_http_client_config_t cfg{};cfg.url=url;cfg.timeout_ms=15000;
  cfg.crt_bundle_attach=esp_crt_bundle_attach;cfg.disable_auto_redirect=true;
  cfg.buffer_size=2048; cfg.keep_alive_enable=false;
  return esp_http_client_init(&cfg);
}
bool textField(cJSON* obj,const char* key,char* out,std::size_t cap) {
  auto p=cJSON_GetObjectItemCaseSensitive(obj,key);
  if(!cJSON_IsString(p)||!p->valuestring||std::strlen(p->valuestring)>=cap) return false;
  std::strcpy(out,p->valuestring); return true;
}
bool numberField(cJSON* obj,const char* key,std::uint32_t& out) {
  auto p=cJSON_GetObjectItemCaseSensitive(obj,key);
  if(!cJSON_IsNumber(p)||!std::isfinite(p->valuedouble)||p->valuedouble<0||p->valuedouble>4294967295.0||std::floor(p->valuedouble)!=p->valuedouble) return false;
  out=static_cast<std::uint32_t>(p->valuedouble);return true;
}
bool parseSigned(const std::string& envelope,Release& out) {
  auto json=cJSON_ParseWithLength(envelope.c_str(),envelope.size()+1);if(!json) return false;
  auto payload=cJSON_GetObjectItemCaseSensitive(json,"payload");
  auto signature=cJSON_GetObjectItemCaseSensitive(json,"signature");
  std::array<unsigned char,2048> decoded{};std::array<unsigned char,96> sig{};
  std::size_t length=0,sigLength=0;
  bool ok=cJSON_IsString(payload)&&cJSON_IsString(signature)&&payload->valuestring&&signature->valuestring;
  if(ok) ok=mbedtls_base64_decode(decoded.data(),decoded.size()-1,&length,reinterpret_cast<const unsigned char*>(payload->valuestring),std::strlen(payload->valuestring))==0 &&
    mbedtls_base64_decode(sig.data(),sig.size(),&sigLength,reinterpret_cast<const unsigned char*>(signature->valuestring),std::strlen(signature->valuestring))==0;
  cJSON_Delete(json);if(!ok) return false;
  std::array<unsigned char,32> hash{};
  mbedtls_pk_context key;mbedtls_pk_init(&key);
  ok=mbedtls_sha256(decoded.data(),length,hash.data(),0)==0 &&
    mbedtls_pk_parse_public_key(&key,release_public_start,std::strlen(reinterpret_cast<const char*>(release_public_start))+1)==0 &&
    mbedtls_pk_verify(&key,MBEDTLS_MD_SHA256,hash.data(),hash.size(),sig.data(),sigLength)==0;
  mbedtls_pk_free(&key);if(!ok) return false;
  json=cJSON_ParseWithLength(reinterpret_cast<const char*>(decoded.data()),length+1);
  if(!json) return false;
  char target[80]{};std::uint32_t format=0;
  ok=numberField(json,"format",format)&&format==1&&textField(json,"board",target,sizeof(target))&&std::strcmp(target,board)==0&&
    textField(json,"version",out.version,sizeof(out.version))&&out.version[0]&&
    textField(json,"firmware_url",out.url,sizeof(out.url))&&https(out.url)&&
    textField(json,"sha256",out.sha,sizeof(out.sha))&&std::strlen(out.sha)==64&&
    numberField(json,"build",out.build)&&numberField(json,"size",out.size)&&out.size>0;
  for(unsigned i=0;ok&&i<64;++i) ok=(out.sha[i]>='0'&&out.sha[i]<='9')||(out.sha[i]>='a'&&out.sha[i]<='f');
  if(ok){const auto* storage=cJSON_GetObjectItemCaseSensitive(json,"storage");out.sd=cJSON_IsString(storage)&&!std::strcmp(storage->valuestring,"sd");ok=out.sd==jobSd;}
#ifdef HW_SD_GRAPHICS
  if(ok&&out.sd){ok=textField(json,"graphics_index_url",out.graphicsUrl,sizeof(out.graphicsUrl))&&https(out.graphicsUrl)&&textField(json,"graphics_index_sha256",out.graphicsSha,sizeof(out.graphicsSha))&&std::strlen(out.graphicsSha)==64&&numberField(json,"graphics_index_size",out.graphicsSize)&&out.graphicsSize>=16&&out.graphicsSize<=16+graphics::max_entries*40;for(unsigned i=0;ok&&i<64;++i)ok=(out.graphicsSha[i]>='0'&&out.graphicsSha[i]<='9')||(out.graphicsSha[i]>='a'&&out.graphicsSha[i]<='f');}
#endif
  cJSON_Delete(json);return ok;
}
bool fetchRelease(Release& next){
  std::string url=CONFIG_HW_UPDATE_URL;const auto slash=url.find_last_of('/');if(jobSd&&slash!=std::string::npos)url=url.substr(0,slash+1)+"manifest-sd.json";url+=(url.find('?')==std::string::npos?"?":"&");url+="check="+std::to_string(kReleaseBuild)+"-"+std::to_string(esp_timer_get_time());auto client=clientFor(url.c_str());if(client)esp_http_client_set_header(client,"Cache-Control","no-cache");std::string body;
  const bool ok=client&&get(client,body)&&parseSigned(body,next);
  if(client){esp_http_client_close(client);esp_http_client_cleanup(client);}return ok;
}
bool startRadio(){
 if(radioReady)return true;
 if(!sntpReady){esp_sntp_config_t cfg=ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");sntpReady=esp_netif_sntp_init(&cfg)==ESP_OK;}
 if(esp_wifi_start()!=ESP_OK){if(sntpReady){esp_netif_sntp_deinit();sntpReady=false;}return false;}
 radioReady=true;portENTER_CRITICAL(&guard);status.radioActive=true;portEXIT_CRITICAL(&guard);applyRadioPower();return true;
}
bool connectSaved(){
 if(!network_status().configured){wifiDetail("Choose a Wi-Fi network first.");return false;}
 if(network_status().connected)return true;
 if(!prepareSavedStation()||!startRadio()){wifiDetail("Could not start Wi-Fi. Retry.");return false;}
 // Keep beacons/handshakes/DHCP responsive during this bounded join only.
 esp_wifi_set_ps(WIFI_PS_NONE);appliedRadioMode=WIFI_PS_NONE;
 disconnectReason=0;wifiDetail("Connecting saved Wi-Fi...");
 stage(UpdateStage::Checking,"Connecting saved Wi-Fi...");
 portENTER_CRITICAL(&guard);retry.manual();portEXIT_CRITICAL(&guard);
 const auto deadline=esp_timer_get_time()/1000+wifiConnectBudgetMs;
 unsigned attempts=0;
 while(esp_timer_get_time()/1000<deadline){
  if(autoJob&&!externalPower){wifiDetail("Automatic connection cancelled: charger unplugged.");return false;}
  if(network_status().connected)return true;
  const auto now=esp_timer_get_time()/1000;
  portENTER_CRITICAL(&guard);const auto action=retry.poll(now);portEXIT_CRITICAL(&guard);
  if(action==WifiJoinAction::Reset){esp_wifi_disconnect();wifiDetail("Connection stalled. Trying again...");}
  if(action==WifiJoinAction::Connect){
   char detail[96];std::snprintf(detail,sizeof(detail),"Connecting Wi-Fi, attempt %u...",++attempts);wifiDetail(detail);
   const auto err=esp_wifi_connect();
   if(err!=ESP_OK){ESP_LOGW("hw_wifi","Join request: %s",esp_err_to_name(err));portENTER_CRITICAL(&guard);retry.disconnected(now);portEXIT_CRITICAL(&guard);}
  }
  vTaskDelay(pdMS_TO_TICKS(100));
 }
 if(network_status().connected)return true;
 wifiDetail(joinFailure());esp_wifi_disconnect();return false;
}
void chargeConnectTask(void*){const auto previous=network_status().update;const bool ok=connectSaved();const auto net=network_status();stage(ok?(previous==UpdateStage::Checking?UpdateStage::Idle:previous):UpdateStage::Failed,ok?"Connected while on external power":net.wifiDetail);finishWorker();vTaskDeleteWithCaps(nullptr);}
void checkTask(void*) {
  if(!connectSaved()){stage(UpdateStage::Failed,network_status().wifiDetail);finishWorker();vTaskDeleteWithCaps(nullptr);return;}
  stage(UpdateStage::Checking,"Checking for updates");
  ESP_LOGI("hw_update","Checking signed release feed");
  if(std::time(nullptr)<1700000000)esp_netif_sntp_sync_wait(pdMS_TO_TICKS(15000));
  Release next{};const bool ok=fetchRelease(next);
  if(!ok) stage(UpdateStage::Failed,"Update check failed");
  else if(!updateOffered(kReleaseBuild,compiledSd,next.build,next.sd)) stage(UpdateStage::Current,"Up to date");
  else {
    release=next;
    portENTER_CRITICAL(&guard);std::snprintf(status.version,sizeof(status.version),"%s",next.version);portEXIT_CRITICAL(&guard);
    stage(UpdateStage::Available,"Update available");
    ESP_LOGI("hw_update","Verified release %s build %lu",next.version,static_cast<unsigned long>(next.build));
  }
  // The game task records a completed check; failed work remains retryable.
  finishWorker();vTaskDeleteWithCaps(nullptr);
}
#ifdef HW_SD_GRAPHICS
std::string graphicsBase(){std::string base=CONFIG_HW_UPDATE_URL;const auto slash=base.find_last_of('/');return slash==std::string::npos?std::string{}:base.substr(0,slash+1)+"graphics/";}
struct GraphicsFetch:graphics::Fetch {
 esp_http_client_handle_t client=nullptr;
 void close(){if(client){esp_http_client_close(client);esp_http_client_cleanup(client);client=nullptr;}}
 ~GraphicsFetch(){close();}
 bool fetch(const graphics::Entry& entry,graphics::Sink& sink)override{
  const auto url=graphicsBase()+graphics::hex(entry.sha)+".bin";bool ok=false;
  // Reuse a TLS connection only after the preceding response was fully read.
  // A server-closed idle connection is retried before writing any file bytes.
  for(unsigned attempt=0;attempt<2&&!ok;++attempt){
   if(client){if(esp_http_client_set_url(client,url.c_str())!=ESP_OK)close();}
   if(!client)client=clientFor(url.c_str());
   ok=client&&esp_http_client_open(client,0)==ESP_OK;
   if(ok){const auto size=esp_http_client_fetch_headers(client);ok=esp_http_client_get_status_code(client)==200&&(size<0||size==entry.size);}
   if(!ok)close();
  }
  std::unique_ptr<unsigned char,decltype(&heap_caps_free)> buffer(static_cast<unsigned char*>(heap_caps_malloc(4096,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)),heap_caps_free);ok=ok&&bool(buffer);unsigned received=0;
  while(ok&&received<entry.size){if(autoJob&&!externalPower){ok=false;break;}const auto n=esp_http_client_read(client,reinterpret_cast<char*>(buffer.get()),std::min<unsigned>(4096,entry.size-received));if(n<=0){ok=false;break;}ok=sink.write(buffer.get(),n);received+=n;vTaskDelay(1);}
  if(ok){unsigned char extra;ok=received==entry.size&&esp_http_client_read(client,reinterpret_cast<char*>(&extra),1)==0&&esp_http_client_is_complete_data_received(client);}
  if(!ok){close();}
  return ok;
 }
};
void graphicsProgress(unsigned done,unsigned count){if(done==1||done==count||done%50==0)ESP_LOGI("hw_graphics","Verified artwork %u/%u",done,count);stage(UpdateStage::Downloading,"Downloading / verifying artwork",count?done*100/count:0);}
bool preloadGraphics(const Release& next){
 if(!graphics::mounted()||!next.graphicsUrl[0])return false;
 stage(UpdateStage::Downloading,"Checking required artwork");auto client=clientFor(next.graphicsUrl);bool ok=client&&esp_http_client_open(client,0)==ESP_OK;
 if(ok){const auto size=esp_http_client_fetch_headers(client);ok=esp_http_client_get_status_code(client)==200&&(size<0||size==next.graphicsSize);}
 std::vector<unsigned char> data(next.graphicsSize);unsigned received=0;
 while(ok&&received<data.size()){const auto n=esp_http_client_read(client,reinterpret_cast<char*>(data.data()+received),data.size()-received);if(n<=0){ok=false;break;}received+=n;vTaskDelay(1);}
 if(ok){unsigned char extra;ok=received==data.size()&&esp_http_client_read(client,reinterpret_cast<char*>(&extra),1)==0&&esp_http_client_is_complete_data_received(client);}
 if(client){esp_http_client_close(client);esp_http_client_cleanup(client);}
 std::array<unsigned char,32> expected{};for(unsigned i=0;i<32;++i){char pair[3]={next.graphicsSha[i*2],next.graphicsSha[i*2+1],0};expected[i]=std::strtoul(pair,nullptr,16);}
 std::vector<graphics::Entry> entries;ok=ok&&graphics::decodeIndex(data,expected.data(),entries);
 if(ok){esp_wifi_set_ps(WIFI_PS_NONE);appliedRadioMode=WIFI_PS_NONE;GraphicsFetch fetch;ok=graphics::install(entries,fetch,graphicsProgress);}return ok;
}
void graphicsTask(void*){
 bool ok=(!autoJob||externalPower)&&graphics::mounted()&&connectSaved();
 if(ok){if(std::time(nullptr)<1700000000)esp_netif_sntp_sync_wait(pdMS_TO_TICKS(15000));esp_wifi_set_ps(WIFI_PS_NONE);appliedRadioMode=WIFI_PS_NONE;GraphicsFetch fetch;stage(UpdateStage::Downloading,"Preparing artwork");ok=graphics::installCurrent(fetch,graphicsProgress);}
 stage(ok?UpdateStage::Idle:UpdateStage::Failed,ok?"Artwork ready":graphics::lastError(),ok?100:0);finishWorker();vTaskDeleteWithCaps(nullptr);
}
#endif
void installTask(void*) {
  if(!connectSaved()){stage(UpdateStage::Failed,network_status().wifiDetail);finishWorker();vTaskDelete(nullptr);return;}
  stage(UpdateStage::Checking,"Refreshing update offer");staged=nullptr;
  Release& latest=release;latest={};
  if(!fetchRelease(latest)){stage(UpdateStage::Failed,"Cannot check latest release. Retry.");finishWorker();vTaskDelete(nullptr);return;}
  if(!updateOffered(kReleaseBuild,compiledSd,latest.build,latest.sd)){stage(UpdateStage::Current,"Up to date");finishWorker();vTaskDelete(nullptr);return;}
  if(latest.sd&&!bsp_sdcard&&bsp_sdcard_mount()!=ESP_OK){stage(UpdateStage::Failed,"Insert a formatted FAT32 card; retry.");finishWorker();vTaskDelete(nullptr);return;}
  portENTER_CRITICAL(&guard);std::snprintf(status.version,sizeof(status.version),"%.31s",latest.version);portEXIT_CRITICAL(&guard);
#ifdef HW_SD_GRAPHICS
  if(latest.sd&&!preloadGraphics(latest)){stage(UpdateStage::Failed,graphics::lastError());finishWorker();vTaskDelete(nullptr);return;}
#endif
  stage(UpdateStage::Downloading,"Downloading update");
  ESP_LOGI("hw_update","Downloading build %lu (%lu bytes)",static_cast<unsigned long>(release.build),static_cast<unsigned long>(release.size));
  wifi_ps_type_t previousPs=WIFI_PS_MIN_MODEM;
  const bool restorePs=esp_wifi_get_ps(&previousPs)==ESP_OK;
  if(restorePs)esp_wifi_set_ps(WIFI_PS_NONE);
  auto partition=esp_ota_get_next_update_partition(nullptr);
  auto client=clientFor(release.url);esp_ota_handle_t ota=0;bool begun=false;
  const char* failure="Cannot open download. Retry update.";
  bool ok=partition&&release.size<=partition->size&&client&&esp_http_client_open(client,0)==ESP_OK;
  if(ok) {failure="Download unavailable. Check updates.";auto length=esp_http_client_fetch_headers(client);ok=esp_http_client_get_status_code(client)==200&&(length<0||length==release.size);}
  if(ok) {stage(UpdateStage::Downloading,"Preparing update slot");failure="Cannot prepare update slot. Retry.";const auto err=esp_ota_begin(partition,OTA_WITH_SEQUENTIAL_WRITES,&ota);ok=err==ESP_OK;begun=ok;if(!ok)ESP_LOGE("hw_update","OTA begin: %s",esp_err_to_name(err));}
  const auto downloadStarted=esp_timer_get_time();unsigned loggedPercent=0;
  mbedtls_sha256_context hash;mbedtls_sha256_init(&hash);mbedtls_sha256_starts(&hash,0);
  constexpr unsigned bufferSize=4096;
  auto* buffer=static_cast<unsigned char*>(heap_caps_malloc(bufferSize,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
  ok=ok&&buffer;std::uint32_t received=0;
  while(ok&&received<release.size) {
    failure="Connection interrupted. Retry update.";
    const int n=esp_http_client_read(client,reinterpret_cast<char*>(buffer),std::min<std::size_t>(bufferSize,release.size-received));
    if(n<=0) {ok=false;break;}
    ok=writeOtaChunk(buffer,static_cast<std::size_t>(n),[&](const unsigned char* page,std::size_t length){const auto err=esp_ota_write(ota,page,length);if(err!=ESP_OK)ESP_LOGE("hw_update","OTA write: %s",esp_err_to_name(err));return err==ESP_OK;})&&mbedtls_sha256_update(&hash,buffer,n)==0;
    if(autoJob&&!externalPower){ok=false;failure="Cable unplugged. Automatic update cancelled safely.";break;}
    received+=n;const unsigned percent=received*100u/release.size;stage(UpdateStage::Downloading,"Downloading update",percent);
    if(percent/10>loggedPercent/10){loggedPercent=percent;ESP_LOGI("hw_update","Download %u%% (%lu bytes)",percent,static_cast<unsigned long>(received));}
    vTaskDelay(1); // Let idle/radio tasks run between bounded flash writes.
  }
  if(ok) {failure="Incomplete download. Retry update.";unsigned char extra;ok=esp_http_client_read(client,reinterpret_cast<char*>(&extra),1)==0&&esp_http_client_is_complete_data_received(client);}
  std::array<unsigned char,32> digest{};char hex[65]{};
  ok=ok&&received==release.size&&mbedtls_sha256_finish(&hash,digest.data())==0;
  for(unsigned i=0;i<digest.size();++i) std::snprintf(hex+i*2,3,"%02x",digest[i]);
  if(ok)failure="Download hash mismatch. Retry update.";
  ok=ok&&std::strcmp(hex,release.sha)==0;mbedtls_sha256_free(&hash);
  heap_caps_free(buffer);
  if(ok)ESP_LOGI("hw_update","SHA256 verified: %lu bytes in %lld seconds",static_cast<unsigned long>(received),static_cast<long long>((esp_timer_get_time()-downloadStarted)/1000000));
  if(begun) { if(ok){failure="Firmware validation failed. Check updates.";const auto err=esp_ota_end(ota);ok=err==ESP_OK;if(!ok)ESP_LOGE("hw_update","OTA final verification: %s",esp_err_to_name(err));}else esp_ota_abort(ota); }
  if(client) {esp_http_client_close(client);esp_http_client_cleanup(client);}
  if(restorePs)esp_wifi_set_ps(previousPs);
  if(ok) {staged=partition;stage(UpdateStage::Ready,"Saving before restart",100);ESP_LOGI("hw_update","Image hash verified; staged at 0x%lx",static_cast<unsigned long>(partition->address));}
  else stage(UpdateStage::Failed,failure);
  ESP_LOGI("hw_update","Update worker stack remaining: %u bytes",unsigned(uxTaskGetStackHighWaterMark(nullptr)));
  finishWorker();vTaskDelete(nullptr);
}
void reconnect(void*) {
 // Expired setup windows acquire the same operation slot as update jobs,
 // so a timer can never stop a radio underneath a newly started download.
 const auto now=esp_timer_get_time()/1000;
 if(externalPower||!radioReady||(setupDeadline&&now<setupDeadline))return;
 portENTER_CRITICAL(&guard);if(worker){portEXIT_CRITICAL(&guard);return;}worker=true;portEXIT_CRITICAL(&guard);
 if(scanning){esp_wifi_scan_stop();scanning=false;portENTER_CRITICAL(&guard);scanStatus.scanning=false;scanStatus.failed=true;++scanStatus.revision;portEXIT_CRITICAL(&guard);}
 finishWorker();
}
void event(void*,esp_event_base_t base,int32_t id,void* data) {
  if(base==WIFI_EVENT&&id==WIFI_EVENT_SCAN_DONE) {
    static wifi_ap_record_t records[32]; uint16_t count=32;
    const bool ok=esp_wifi_scan_get_ap_records(&count,records)==ESP_OK;
    WifiScan next{}; next.failed=!ok;
    if(ok) {
      std::sort(records,records+count,[](const auto&a,const auto&b){return a.rssi>b.rssi;});
      for(unsigned i=0;i<count&&next.count<12;++i) {
        if(!records[i].ssid[0]) continue;
        bool duplicate=false;
        for(unsigned j=0;j<next.count;++j) if(!std::strncmp(next.rows[j].ssid,reinterpret_cast<char*>(records[i].ssid),32)) duplicate=true;
        if(duplicate) continue;
        auto& row=next.rows[next.count++];
        std::snprintf(row.ssid,sizeof(row.ssid),"%.32s",reinterpret_cast<char*>(records[i].ssid));
        row.signal=records[i].rssi;row.secured=records[i].authmode!=WIFI_AUTH_OPEN;
      }
    }
    portENTER_CRITICAL(&guard);next.revision=scanStatus.revision+1;scanStatus=next;portEXIT_CRITICAL(&guard);
    scanning=false;
  } else if(base==IP_EVENT&&id==IP_EVENT_STA_GOT_IP) {
    if(!radioReady)return;
    disconnectReason=0;
    portENTER_CRITICAL(&guard);status.connected=true;retry.connected();portEXIT_CRITICAL(&guard);
    wifiDetail("Connected. Password saved.");
    ESP_LOGI("hw_wifi","Router joined; IP address acquired");
    if(!worker&&!externalPower)network_check_update();
  } else if(base==WIFI_EVENT&&id==WIFI_EVENT_STA_CONNECTED) {
    wifiDetail("Router joined. Waiting for IP address...");
    portENTER_CRITICAL(&guard);retry.started(esp_timer_get_time()/1000);portEXIT_CRITICAL(&guard);
  } else if(base==IP_EVENT&&id==IP_EVENT_STA_LOST_IP) {
    if(!radioReady)return;
    portENTER_CRITICAL(&guard);status.connected=false;retry.disconnected(esp_timer_get_time()/1000);portEXIT_CRITICAL(&guard);
    wifiDetail("IP address lost. Reconnect Wi-Fi.");
  } else if(base==WIFI_EVENT&&id==WIFI_EVENT_STA_DISCONNECTED) {
    const auto reason=data?static_cast<wifi_event_sta_disconnected_t*>(data)->reason:0;
    if(reason!=WIFI_REASON_ASSOC_LEAVE&&radioReady){disconnectReason=reason;wifiDetail(joinFailure());ESP_LOGW("hw_wifi","Router disconnect reason %u",unsigned(reason));}
    portENTER_CRITICAL(&guard);status.connected=false;if(reason!=WIFI_REASON_ASSOC_LEAVE)retry.disconnected(esp_timer_get_time()/1000);portEXIT_CRITICAL(&guard);
  }
}
}
void network_bind_motion_steps(StepInbox& steps){updateActivity.bind(steps);}
bool network_update_active(){return updateActivity.paused();}
std::uint64_t network_update_motion_cutoff(){return updateActivity.cutoffUs();}
void network_set_idle(bool idle){idleRadio=idle;applyRadioPower();}
NetworkStatus network_status() {portENTER_CRITICAL(&guard);auto copy=status;portEXIT_CRITICAL(&guard);return copy;}
WifiScan network_scan_status() {portENTER_CRITICAL(&guard);auto copy=scanStatus;portEXIT_CRITICAL(&guard);return copy;}
bool network_scan() {
  portENTER_CRITICAL(&guard);if(worker||scanning){portEXIT_CRITICAL(&guard);return false;}scanning=true;setupDeadline=esp_timer_get_time()/1000+wifiSetupWindowMs;portEXIT_CRITICAL(&guard);
  portENTER_CRITICAL(&guard);scanStatus.scanning=true;scanStatus.failed=false;++scanStatus.revision;portEXIT_CRITICAL(&guard);
  if(!startRadio()){scanning=false;portENTER_CRITICAL(&guard);scanStatus.scanning=false;scanStatus.failed=true;portEXIT_CRITICAL(&guard);return false;}
  setupDeadline=esp_timer_get_time()/1000+wifiSetupWindowMs;
  wifi_scan_config_t cfg{};cfg.show_hidden=false;
  if(esp_wifi_scan_start(&cfg,false)==ESP_OK)return true;
  stopRadio();scanning=false;
  portENTER_CRITICAL(&guard);scanStatus.scanning=false;scanStatus.failed=true;++scanStatus.revision;portEXIT_CRITICAL(&guard);
  return false;
}
bool network_init() {
  stage(CONFIG_HW_UPDATE_URL[0]?UpdateStage::Idle:UpdateStage::Unconfigured,CONFIG_HW_UPDATE_URL[0]?"Wi-Fi off. Check connects automatically.":"Release hosting not configured");
  if(esp_netif_init()!=ESP_OK) return false;
  auto loop=esp_event_loop_create_default();if(loop!=ESP_OK&&loop!=ESP_ERR_INVALID_STATE) return false;
  if(!esp_netif_create_default_wifi_sta()) return false;
  wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();if(esp_wifi_init(&init)!=ESP_OK) return false;
  if(esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,event,nullptr)!=ESP_OK ||
     esp_event_handler_register(IP_EVENT,ESP_EVENT_ANY_ID,event,nullptr)!=ESP_OK) return false;
  // Preserve the driver's saved SSID/password across OTA and power cycles.
  if(esp_wifi_set_storage(WIFI_STORAGE_FLASH)!=ESP_OK)return false;
  if(esp_wifi_set_mode(WIFI_MODE_STA)!=ESP_OK)return false;
  nvs_handle_t memory;if(nvs_open("hw_net",NVS_READONLY,&memory)==ESP_OK){nvs_get_u64(memory,"last_slot",&completedAutoSlot);nvs_close(memory);}
  wifi_config_t cfg{};
  if(esp_wifi_get_config(WIFI_IF_STA,&cfg)==ESP_OK&&cfg.sta.ssid[0]) {
    portENTER_CRITICAL(&guard);status.configured=true;
    std::snprintf(status.ssid,sizeof(status.ssid),"%.32s",reinterpret_cast<char*>(cfg.sta.ssid));portEXIT_CRITICAL(&guard);
  }
  esp_timer_create_args_t timer{};timer.callback=reconnect;timer.name="wifi_retry";
  if(esp_timer_create(&timer,&reconnectTimer)==ESP_OK) esp_timer_start_periodic(reconnectTimer,5000000);
  return true;
}
bool network_reconnect() {
 setupDeadline=esp_timer_get_time()/1000+wifiSetupWindowMs;
 return network_check_update();
}
void network_tick(std::uint64_t local,unsigned bed,unsigned wake,bool asleep,bool plugged,bool safeToUpdate,bool overnightRest){
 const bool unplugged=externalPower.exchange(plugged)&&!plugged;
 const unsigned duration=(wake+1440-bed)%1440,offset=(local%1440+1440-bed)%1440;
 const bool bedtime=asleep&&(overnightRest||(duration&&offset<duration));
 autoInstallAllowed=plugged&&bedtime&&safeToUpdate;
 if(unplugged&&!worker&&!scanning&&setupDeadline.load()<=esp_timer_get_time()/1000)stopRadio();
 if(!network_status().configured||worker||scanning)return;
 const auto current=network_status().update;
 if(!plugged&&stagedAutomatic&&current==UpdateStage::Ready){staged=nullptr;stagedAutomatic=false;autoPending=false;updateActivity.finish(esp_timer_get_time());stage(UpdateStage::Available,"Reconnect charger to retry the automatic update.");return;}
 // Ready belongs to the save/activation path; never replace it with a new check.
 if(current==UpdateStage::Checking||current==UpdateStage::Downloading||current==UpdateStage::Ready)return;
 const auto retryNow=std::uint64_t(esp_timer_get_time()/1000);
 const auto slot=local/30;nightPolicy.observe(slot);
 if(autoInstallAllowed){
  if(autoPending&&current==UpdateStage::Current){
   completedAutoSlot=slot;autoPending=false;nightPolicy.complete();
   nvs_handle_t memory;if(nvs_open("hw_net",NVS_READWRITE,&memory)==ESP_OK){nvs_set_u64(memory,"last_slot",completedAutoSlot);nvs_commit(memory);nvs_close(memory);}
  }
  if(autoPending&&current==UpdateStage::Failed){nightPolicy.failed(retryNow);}
  if(current==UpdateStage::Available){
   autoPending=true;if(nightPolicy.due(retryNow)){nightPolicy.started();if(!network_install_update(true)){nightPolicy.failed(retryNow);}}return;
  }
  if(completedAutoSlot!=slot&&nightPolicy.due(retryNow)){
   autoPending=true;nightPolicy.started();if(!network_check_update(true)){nightPolicy.failed(retryNow);}return;
  }
 }
 if(unplugged){autoPending=false;}
 const auto now=std::uint64_t(esp_timer_get_time()/1000);
 if(plugged&&!network_status().connected&&now>=chargeRetryAt&&claimWorker()){
  chargeRetryAt=now+60000;autoJob=false;
  if(xTaskCreateWithCaps(chargeConnectTask,"charge_wifi",6144,nullptr,2,nullptr,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)!=pdPASS)finishWorker();
 }
}
bool network_connect(const char* ssid,const char* password) {
  if(!ssid||!password||!ssid[0]||std::strlen(ssid)>32||std::strlen(password)>63)return false;
  if(worker||scanning){wifiDetail("Wi-Fi is busy. Wait for this attempt, then retry.");return false;}
  // A blank field for the same secured network must never erase its secret.
  wifi_config_t saved{};
  if(!password[0]&&esp_wifi_get_config(WIFI_IF_STA,&saved)==ESP_OK&&saved.sta.password[0]&&
     !std::strncmp(reinterpret_cast<const char*>(saved.sta.ssid),ssid,32))return network_reconnect();
  wifi_config_t cfg{};std::memcpy(cfg.sta.ssid,ssid,std::strlen(ssid));std::memcpy(cfg.sta.password,password,std::strlen(password));
  cfg.sta.threshold.authmode=WIFI_AUTH_OPEN;
  esp_wifi_disconnect();if(esp_wifi_set_config(WIFI_IF_STA,&cfg)!=ESP_OK) return false;
  portENTER_CRITICAL(&guard);status.configured=true;retry.manual();std::snprintf(status.ssid,sizeof(status.ssid),"%s",ssid);portEXIT_CRITICAL(&guard);
  setupDeadline=esp_timer_get_time()/1000+wifiSetupWindowMs;
  return network_check_update();
}
bool network_sd_selected(){return updateTrack(false,compiledSd,selectedSd,bsp_sdcard!=nullptr);}
bool network_storage_allowed(bool sd){bool present=bsp_sdcard!=nullptr;
#ifdef HW_SD_GRAPHICS
 present=present&&graphics::mounted()&&!graphics::faulted();
#endif
 return updateStorageAllowed(sd,compiledSd,present);}
bool network_select_sd(bool sd){
 if(!network_storage_allowed(sd)||worker||scanning||network_status().update==UpdateStage::Ready)return false;
 selectedSd=sd;autoPending=false;release={};stage(UpdateStage::Idle,sd?"microSD: insert FAT32 card.":"Built-in graphics: no card needed.");return true;
}
bool network_check_update(bool automatic) {
  if(!CONFIG_HW_UPDATE_URL[0]||network_status().update==UpdateStage::Ready)return false;
  if(!network_status().configured){stage(UpdateStage::Idle,"Save Wi-Fi in Settings first.");return false;}
  if(scanning)return false;
  if(updateTrack(automatic,compiledSd,selectedSd,bsp_sdcard!=nullptr)&&!network_storage_allowed(true)){stage(UpdateStage::Failed,"Insert a readable microSD card to update.");return false;}
  if(!claimWorker())return false;
  updateActivity.begin(esp_timer_get_time());
  jobSd=updateTrack(automatic,compiledSd,selectedSd,bsp_sdcard!=nullptr);autoJob=automatic;if(!automatic)autoPending=false;
  if(xTaskCreateWithCaps(checkTask,"update_check",12288,nullptr,3,nullptr,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)!=pdPASS) {
    finishWorker();stage(UpdateStage::Failed,"Not enough update memory");
    ESP_LOGE("hw_update","Check task allocation failed: internal=%u largest=%u",unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)));return false;
  }return true;
}
bool network_install_update(bool automatic) {
  if(network_status().update!=UpdateStage::Available||!network_status().configured||scanning) return false;
  if(updateTrack(automatic,compiledSd,selectedSd,bsp_sdcard!=nullptr)&&!network_storage_allowed(true)){stage(UpdateStage::Failed,"Insert a readable microSD card to update.");return false;}
  if(!claimWorker())return false;
  updateActivity.begin(esp_timer_get_time());
  setupDeadline=0; // Installing consumes the setup lease; radio closes when done on battery.
  jobSd=updateTrack(automatic,compiledSd,selectedSd,bsp_sdcard!=nullptr);autoJob=automatic;stagedAutomatic=automatic;if(!automatic)autoPending=false;
  if(xTaskCreate(installTask,"update_install",7168,nullptr,3,nullptr)!=pdPASS) {
    finishWorker();stage(UpdateStage::Failed,"Not enough download memory");
    ESP_LOGE("hw_update","Download task allocation failed: internal=%u largest=%u",unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)));return false;
  }return true;
}
bool network_activate_update() {
  return (!stagedAutomatic||autoInstallAllowed)&&network_status().update==UpdateStage::Ready&&staged&&esp_ota_set_boot_partition(staged)==ESP_OK;
}
}

namespace hw {
bool network_prepare_deep_sleep(){
 if(autoInstallAllowed&&autoPending)return false;
 if(!claimWorker())return false;
 const auto update=network_status().update;if(update==UpdateStage::Checking||update==UpdateStage::Downloading||update==UpdateStage::Ready){worker=false;return false;}
 externalPower=false;if(reconnectTimer)esp_timer_stop(reconnectTimer);const bool stopped=stopRadio();worker=false;return stopped;
}
}

namespace hw {
bool network_prepare_graphics(bool automatic){
#ifdef HW_SD_GRAPHICS
 if((automatic&&!externalPower)||graphics::ready()||!graphics::mounted()||!network_status().configured||!claimWorker())return false;
 updateActivity.begin(esp_timer_get_time());autoJob=automatic;stage(UpdateStage::Downloading,"Connecting for artwork");
 if(xTaskCreateWithCaps(graphicsTask,"graphics_setup",12288,nullptr,3,nullptr,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)!=pdPASS){finishWorker();stage(UpdateStage::Failed,"Not enough setup memory");return false;}return true;
#else
 return false;
#endif
}
}
