#include "network.hpp"
#include "update_track.hpp"
#include "night_update_policy.hpp"
#include "bsp/esp-bsp.h"
#ifdef CONFIG_BSP_SD_FORMAT_ON_MOUNT_FAIL
#error "Updates must never format an SD card"
#endif
#include "wifi_retry.hpp"
#include "wifi_profiles.hpp"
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
#include "esp_wifi_default.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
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
WifiBook savedWifi;
WifiPowerPolicy wifiPower;
std::uint32_t savedRevision=0;
std::atomic<unsigned> managerEpoch{0};
std::atomic<bool> joinFailed{false},sleepPrepared{false},updateRequestQueued{false};
std::atomic<bool> artworkBackground{false};
std::atomic<std::uint64_t> repairRetryAtMs{0};
char forcedSsid[33]{};
unsigned connectionFailures=0;
std::uint64_t reconnectAt=0;
enum class WifiCommandKind { Save, Forget, Prefer, Connect, Scan, Reconnect, CheckUpdate, InstallUpdate
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
 , Probe, ProbeLegacy, AdoptLegacy, ProbeSavedAp
#endif
};
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
const WifiCredential* credentialProbe=nullptr; // Only the current manager-owned join reads this pointer.
WifiProbeStatus credentialProbeStatus;
WifiCredential retainedLegacy;
bool retainedLegacyExists=false,legacyVerified=false,legacyAdoptionPending=false,legacyAdopted=false;
std::uint32_t legacyVerifiedRevision=0;
unsigned legacyVerifiedEpoch=0;
std::array<WifiApStatus,maxSavedWifi> savedApStatus{};
std::uint32_t savedApRevision=~std::uint32_t(0);
struct PrivateSavedAp {std::uint8_t savedIndex=0,channel=0,bssid[6]{};};
std::array<PrivateSavedAp,32> privateSavedAps{};
unsigned privateSavedApCount=0;
const std::uint8_t* pinnedProbeBssid=nullptr;
std::uint8_t pinnedProbeChannel=0;
#endif
struct WifiCommand {WifiCommandKind kind;char ssid[33]{},password[65]{};bool hidden=false,preferred=false,automatic=false;
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
 std::uint8_t probeBssid[6]{},probeChannel=0;std::uint32_t probeRevision=0;
#endif
};
QueueHandle_t wifiCommands=nullptr;
nvs_handle_t wifiMemory=0;
esp_netif_t* stationNetif=nullptr;
TaskHandle_t managerHandle=nullptr;
bool wifiInitialized=false,wifiEventRegistered=false,ipEventRegistered=false,managerInitialized=false;
struct WifiNvs {
 bool anyPresent=false,readError=false;
 bool read(unsigned slot,std::vector<std::uint8_t>& bytes){std::size_t size=0;const char* key=slot?"net_b":"net_a";if(!wifiMemory){readError=true;return false;}const auto err=nvs_get_blob(wifiMemory,key,nullptr,&size);if(err==ESP_ERR_NVS_NOT_FOUND)return false;if(err!=ESP_OK){readError=true;return false;}anyPresent=true;if(size!=608)return false;bytes.resize(size);if(nvs_get_blob(wifiMemory,key,bytes.data(),&size)!=ESP_OK){readError=true;return false;}return true;}
 bool write(unsigned slot,const std::vector<std::uint8_t>& bytes){return wifiMemory&&nvs_set_blob(wifiMemory,slot?"net_b":"net_a",bytes.data(),bytes.size())==ESP_OK;}
 bool commit(){return wifiMemory&&nvs_commit(wifiMemory)==ESP_OK;}
} wifiNvs;
WifiJournal<WifiNvs> wifiJournal(wifiNvs);
bool wifiWanted(){portENTER_CRITICAL(&guard);const bool on=wifiPower.enabled();portEXIT_CRITICAL(&guard);return on;}
void managerTask(void*);
bool enqueueWifi(const WifiCommand& command){if(!wifiCommands||updateActivity.paused())return false;return xQueueSend(wifiCommands,&command,0)==pdTRUE;}
bool queueUpdate(bool install,bool automatic){
 if(updateRequestQueued)return true;
 if(!wifiCommands||updateActivity.paused())return false;
 bool expected=false;if(!updateRequestQueued.compare_exchange_strong(expected,true))return true;
 updateActivity.begin(esp_timer_get_time());
 WifiCommand command{install?WifiCommandKind::InstallUpdate:WifiCommandKind::CheckUpdate};command.automatic=automatic;
 if(xQueueSend(wifiCommands,&command,0)!=pdTRUE){updateRequestQueued=false;updateActivity.finish(esp_timer_get_time());return false;}
 ++managerEpoch;return true;
}


NightUpdatePolicy nightPolicy;
std::uint64_t completedAutoSlot=~std::uint64_t(0);
constexpr std::uint64_t noCheckMarker=~std::uint64_t(0);
std::atomic<std::uint64_t> pendingCheckMarker{noCheckMarker},attemptedCheckMarker{noCheckMarker},checkMarkerRetryAt{0};
std::atomic<bool> scanning{false};
std::atomic<bool> worker{false};
WifiRetry retry;
std::atomic<bool> radioReady{false},idleRadio{false};
std::atomic<int> appliedRadioMode{-1};
bool sntpReady=false;
std::atomic<unsigned> disconnectReason{0};
std::atomic<unsigned> pendingWifiEvent{0},eventStackMinimum{~0u};
void reportWifiEvents(){
 const auto notice=pendingWifiEvent.exchange(0);if(!notice)return;
 ESP_LOGI("hw_wifi","Network event=%u; event task stack minimum=%u bytes",notice,eventStackMinimum.load());
}
bool wifiHasFrameMemory(){return wifiFrameHeadroom(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA|MALLOC_CAP_8BIT),heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA|MALLOC_CAP_8BIT));}
void wifiHeap(const char* phase){ESP_LOGI("hw_wifi","%s heap: internal free=%u largest=%u min=%u; DMA free=%u largest=%u; SPIRAM free=%u",phase,unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(heap_caps_get_free_size(MALLOC_CAP_DMA)),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_DMA)),unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));}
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
bool configureStation(const WifiCredential& profile){
 wifi_config_t cfg{};std::memcpy(cfg.sta.ssid,profile.ssid,std::strlen(profile.ssid));std::memcpy(cfg.sta.password,profile.password,std::strlen(profile.password));
 cfg.sta.scan_method=WIFI_ALL_CHANNEL_SCAN;cfg.sta.sort_method=WIFI_CONNECT_AP_BY_SIGNAL;cfg.sta.bssid_set=false;cfg.sta.channel=0;cfg.sta.failure_retry_cnt=1;cfg.sta.sae_pwe_h2e=WPA3_SAE_PWE_BOTH;
 cfg.sta.threshold.authmode=profile.password[0]?WIFI_AUTH_WPA2_PSK:WIFI_AUTH_OPEN;
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
 if(pinnedProbeBssid){cfg.sta.bssid_set=true;std::memcpy(cfg.sta.bssid,pinnedProbeBssid,6);cfg.sta.channel=pinnedProbeChannel;}
#endif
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
 radioReady=false;appliedRadioMode=-1;
 portENTER_CRITICAL(&guard);status.connected=false;status.radioActive=false;retry.manual();portEXIT_CRITICAL(&guard);if(wasConnected)wifiDetail("Password saved. Wi-Fi off to save power.");return true;
}
void finishWorker(){
 appliedRadioMode=-1;
 if(!wifiWanted())stopRadio();
 updateActivity.finish(esp_timer_get_time(),network_status().update==UpdateStage::Ready||updateRequestQueued.load());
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
 if(!network_status().configured){wifiDetail("Add a saved Wi-Fi network first.");return false;}
 if(network_status().connected){
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
  if(!credentialProbe)return true;
#else
  return true;
#endif
 }
 if(!startRadio()){wifiDetail("Could not start Wi-Fi. Retry.");return false;}
 if(!wifiHasFrameMemory()){wifiDetail("Wi-Fi needs more memory. Try again shortly.");wifiHeap("Low DMA headroom");return false;}
 const unsigned epoch=managerEpoch.load();
 esp_wifi_set_ps(WIFI_PS_NONE);appliedRadioMode=WIFI_PS_NONE;
 portENTER_CRITICAL(&guard);status.connecting=true;portEXIT_CRITICAL(&guard);
 WifiBook book;char forced[33]{};portENTER_CRITICAL(&guard);
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
 if(credentialProbe){book.count=1;book.rows[0]=*credentialProbe;}
 else
#endif
 {book=savedWifi;std::memcpy(forced,forcedSsid,sizeof(forced));forcedSsid[0]=0;}
 portEXIT_CRITICAL(&guard);
 std::array<int,maxSavedWifi> signal;signal.fill(-127);
 // Discovery runs on this background worker; normal touch rendering never waits.
 wifi_scan_config_t scan{};scan.show_hidden=true;
 if(esp_wifi_scan_start(&scan,true)==ESP_OK){const auto visible=network_scan_status();for(unsigned i=0;i<book.count;++i)for(unsigned j=0;j<visible.count;++j)if(!std::strcmp(book.rows[i].ssid,visible.rows[j].ssid))signal[i]=visible.rows[j].signal;}
 const auto order=wifiOrder(book,signal,book.find(forced));
 const auto deadline=esp_timer_get_time()/1000+wifiConnectBudgetMs;
 bool connected=false,lowMemory=false;
 for(unsigned choice=0;choice<book.count&&!connected&&esp_timer_get_time()/1000<deadline;++choice){
  if((autoJob&&!externalPower)||managerEpoch.load()!=epoch||!wifiWanted())break;
  const auto& profile=book.rows[order[choice]];
  esp_wifi_disconnect();vTaskDelay(pdMS_TO_TICKS(50));
  if(!configureStation(profile))continue;
  disconnectReason=0;joinFailed=false;
  portENTER_CRITICAL(&guard);status.connected=false;std::snprintf(status.ssid,sizeof(status.ssid),"%s",profile.ssid);portEXIT_CRITICAL(&guard);
  char progress[96];std::snprintf(progress,sizeof(progress),"Connecting saved network %u / %u...",choice+1,book.count);wifiDetail(progress);
  if(!wifiHasFrameMemory()){lowMemory=true;wifiHeap("Low DMA headroom");break;}
  wifiHeap("Before join");const auto err=esp_wifi_connect();if(err!=ESP_OK){ESP_LOGW("hw_wifi","Join request: %s",esp_err_to_name(err));continue;}
  const auto attemptDeadline=std::min<std::int64_t>(deadline,esp_timer_get_time()/1000+15000);
  while(esp_timer_get_time()/1000<attemptDeadline){
   if(network_status().connected){connected=true;break;}
   if(joinFailed||managerEpoch.load()!=epoch||(autoJob&&!externalPower)||!wifiWanted())break;
   vTaskDelay(pdMS_TO_TICKS(100));
  }
 }
 portENTER_CRITICAL(&guard);status.connecting=false;portEXIT_CRITICAL(&guard);
 if(!connected){wifiDetail(lowMemory?"Wi-Fi needs more memory. Try again shortly.":managerEpoch.load()!=epoch?"Connection request changed.":joinFailure());esp_wifi_disconnect();}
 // Secrets are stack-local only during joining; never passed to the UI/logger.
 volatile unsigned char* secret=reinterpret_cast<volatile unsigned char*>(&book);for(unsigned i=0;i<sizeof(book);++i)secret[i]=0;
 return connected;
}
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
// Chapter Two uses a separate content-addressed artwork host, preserving every
// old OTA URL and old SD blob. The signed application still pins every hash.
std::string graphicsBase(){return "https://earthwild-chapter-two-art.blond-ibex-8586.chatgpt.site/graphics/";}
bool continueArtworkTransfer(){return wifiWanted()&&(!autoJob||externalPower)&&!(artworkBackground&&updateRequestQueued);}
void artworkStatus(bool active,const char* detail,unsigned percent=0){portENTER_CRITICAL(&guard);status.artworkRepairing=active;status.artworkPercent=percent;std::snprintf(status.artworkDetail,sizeof(status.artworkDetail),"%s",detail);portEXIT_CRITICAL(&guard);}
struct GraphicsFetch:graphics::Fetch {
 esp_http_client_handle_t client=nullptr;
 void close(){if(client){esp_http_client_close(client);esp_http_client_cleanup(client);client=nullptr;}}
 ~GraphicsFetch(){close();}
 bool fetch(const graphics::Entry& entry,graphics::Sink& sink)override{
  if(!continueArtworkTransfer())return false;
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
  while(ok&&received<entry.size){if(!continueArtworkTransfer()){ok=false;break;}const auto n=esp_http_client_read(client,reinterpret_cast<char*>(buffer.get()),std::min<unsigned>(4096,entry.size-received));if(n<=0){ok=false;break;}ok=sink.write(buffer.get(),n);received+=n;vTaskDelay(1);}
  if(ok){unsigned char extra;ok=received==entry.size&&esp_http_client_read(client,reinterpret_cast<char*>(&extra),1)==0&&esp_http_client_is_complete_data_received(client);}
  if(!ok){close();}
  return ok;
 }
};
void graphicsProgress(unsigned done,unsigned count){if(done==1||done==count||done%50==0)ESP_LOGI("hw_graphics","Verified artwork %u/%u",done,count);artworkStatus(true,"Downloading / verifying artwork",count?done*100/count:0);if(!artworkBackground)stage(UpdateStage::Downloading,"Downloading / verifying artwork",count?done*100/count:0);}
bool preloadGraphics(const Release& next){
 if(!graphics::mounted()||!next.graphicsUrl[0]){artworkStatus(false,"Required artwork is unavailable.");return false;}
 artworkStatus(true,"Checking required artwork");
 stage(UpdateStage::Downloading,"Checking required artwork");auto client=clientFor(next.graphicsUrl);bool ok=client&&esp_http_client_open(client,0)==ESP_OK;
 if(ok){const auto size=esp_http_client_fetch_headers(client);ok=esp_http_client_get_status_code(client)==200&&(size<0||size==next.graphicsSize);}
 std::vector<unsigned char> data(next.graphicsSize);unsigned received=0;
 while(ok&&received<data.size()){const auto n=esp_http_client_read(client,reinterpret_cast<char*>(data.data()+received),data.size()-received);if(n<=0){ok=false;break;}received+=n;vTaskDelay(1);}
 if(ok){unsigned char extra;ok=received==data.size()&&esp_http_client_read(client,reinterpret_cast<char*>(&extra),1)==0&&esp_http_client_is_complete_data_received(client);}
 if(client){esp_http_client_close(client);esp_http_client_cleanup(client);}
 std::array<unsigned char,32> expected{};for(unsigned i=0;i<32;++i){char pair[3]={next.graphicsSha[i*2],next.graphicsSha[i*2+1],0};expected[i]=std::strtoul(pair,nullptr,16);}
 std::vector<graphics::Entry> entries;ok=ok&&graphics::decodeIndex(data,expected.data(),entries);
 if(ok){esp_wifi_set_ps(WIFI_PS_NONE);appliedRadioMode=WIFI_PS_NONE;GraphicsFetch fetch;ok=graphics::install(entries,fetch,graphicsProgress);}
 artworkStatus(false,ok?"Required artwork ready":"Required artwork check failed. Retry.",ok?100:network_status().artworkPercent);return ok;
}
void graphicsTask(void*){
 const bool background=artworkBackground.load();bool ok=false;char failure[96]{};artworkStatus(true,background?"Repairing artwork in background":"Preparing artwork");
 if(background)graphics::recheckMissing(+[](){return !updateActivity.paused();});
 if(autoJob&&!externalPower)std::snprintf(failure,sizeof(failure),"Charger unplugged. Artwork setup cancelled safely.");
 else if(!graphics::mounted())std::snprintf(failure,sizeof(failure),"microSD unavailable. Insert the card, then retry artwork.");
 else if(background&&graphics::complete())ok=true;
 else if(background&&(!wifiWanted()||!network_status().connected))std::snprintf(failure,sizeof(failure),"Cached images retried; waiting for enabled Wi-Fi.");
 else if(!background&&!connectSaved()){const auto net=network_status();std::snprintf(failure,sizeof(failure),"%s",net.wifiDetail[0]?net.wifiDetail:"Wi-Fi could not connect. Open Wi-Fi and retry.");}
 else{
  if(std::time(nullptr)<1700000000)esp_netif_sntp_sync_wait(pdMS_TO_TICKS(15000));
  esp_wifi_set_ps(WIFI_PS_NONE);appliedRadioMode=WIFI_PS_NONE;GraphicsFetch fetch;if(!background)stage(UpdateStage::Downloading,"Preparing artwork");ok=graphics::installCurrent(fetch,graphicsProgress,background?continueArtworkTransfer:nullptr);
  if(!ok)std::snprintf(failure,sizeof(failure),"%s",graphics::lastError()[0]?graphics::lastError():"Artwork download failed. Retry verified files.");
 }
 if(background){repairRetryAtMs=esp_timer_get_time()/1000+60000;ESP_LOGI("hw_graphics","Background artwork %s",ok?"ready":"deferred");}
 else stage(ok?UpdateStage::Idle:UpdateStage::Failed,ok?"Artwork ready":failure,ok?100:0);
 artworkStatus(false,ok?"Artwork ready":failure,ok?100:network_status().artworkPercent);artworkBackground=false;finishWorker();vTaskDeleteWithCaps(nullptr);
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
    if(!wifiWanted()||(autoJob&&!externalPower)){ok=false;failure="Wi-Fi disabled. Update cancelled safely.";break;}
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
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
void captureSavedApMetadata(const wifi_ap_record_t* records,unsigned count,bool ok){
 std::array<WifiApStatus,maxSavedWifi> next{};
 portENTER_CRITICAL(&guard);
 privateSavedAps={};privateSavedApCount=0;
 if(ok)for(unsigned i=0;i<count;++i)for(unsigned j=0;j<savedWifi.count;++j){
  if(std::strncmp(savedWifi.rows[j].ssid,reinterpret_cast<const char*>(records[i].ssid),32))continue;
  auto& ap=next[j];++ap.matchCount;
  if(privateSavedApCount<privateSavedAps.size()){auto& target=privateSavedAps[privateSavedApCount++];target.savedIndex=j;target.channel=records[i].primary;std::memcpy(target.bssid,records[i].bssid,6);}
  if(!ap.visible||records[i].rssi>ap.rssi){ap.visible=true;ap.rssi=records[i].rssi;ap.channel=records[i].primary;ap.authmode=records[i].authmode;ap.pairwise=records[i].pairwise_cipher;ap.group=records[i].group_cipher;}
 }
 savedApStatus=next;savedApRevision=savedRevision;
 portEXIT_CRITICAL(&guard);
}
#endif
bool wifiEventTargetLocked(const std::uint8_t* ssid=nullptr,unsigned length=0){
 if(!radioReady||!wifiPower.enabled()||!status.configured||!status.ssid[0]||savedWifi.find(status.ssid)<0)return false;
 return !ssid||(length==std::strlen(status.ssid)&&!std::memcmp(ssid,status.ssid,length));
}
void event(void*,esp_event_base_t base,int32_t id,void* data) {
  const unsigned remaining=uxTaskGetStackHighWaterMark(nullptr);auto minimum=eventStackMinimum.load();while(remaining<minimum&&!eventStackMinimum.compare_exchange_weak(minimum,remaining)){}
  if(base==WIFI_EVENT&&id==WIFI_EVENT_SCAN_DONE) {
    static wifi_ap_record_t records[32]; uint16_t count=32;
    const bool ok=esp_wifi_scan_get_ap_records(&count,records)==ESP_OK;
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
    captureSavedApMetadata(records,count,ok);
#endif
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
    portENTER_CRITICAL(&guard);if(!wifiEventTargetLocked()){portEXIT_CRITICAL(&guard);return;}
    disconnectReason=0;status.connected=true;retry.connected();std::snprintf(status.wifiDetail,sizeof(status.wifiDetail),"Connected. Password saved.");portEXIT_CRITICAL(&guard);
    pendingWifiEvent=1;

  } else if(base==WIFI_EVENT&&id==WIFI_EVENT_STA_CONNECTED) {
    const auto* connected=static_cast<wifi_event_sta_connected_t*>(data);
    portENTER_CRITICAL(&guard);if(!wifiEventTargetLocked(connected?connected->ssid:nullptr,connected?connected->ssid_len:0)){portEXIT_CRITICAL(&guard);return;}
    retry.started(esp_timer_get_time()/1000);std::snprintf(status.wifiDetail,sizeof(status.wifiDetail),"Router joined. Waiting for IP address...");portEXIT_CRITICAL(&guard);
  } else if(base==IP_EVENT&&id==IP_EVENT_STA_LOST_IP) {
    portENTER_CRITICAL(&guard);if(!wifiEventTargetLocked()||!status.connected){portEXIT_CRITICAL(&guard);return;}
    status.connected=false;retry.disconnected(esp_timer_get_time()/1000);joinFailed=true;std::snprintf(status.wifiDetail,sizeof(status.wifiDetail),"IP address lost. Reconnecting...");
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
    legacyVerified=false;
#endif
    portEXIT_CRITICAL(&guard);
  } else if(base==WIFI_EVENT&&id==WIFI_EVENT_STA_DISCONNECTED) {
    const auto* disconnected=static_cast<wifi_event_sta_disconnected_t*>(data);const auto reason=disconnected?disconnected->reason:0;
    portENTER_CRITICAL(&guard);if(!wifiEventTargetLocked(disconnected?disconnected->ssid:nullptr,disconnected?disconnected->ssid_len:0)){portEXIT_CRITICAL(&guard);return;}
    if(reason!=WIFI_REASON_ASSOC_LEAVE){disconnectReason=reason;joinFailed=true;std::snprintf(status.wifiDetail,sizeof(status.wifiDetail),"%s",joinFailure());pendingWifiEvent=unsigned(reason)+2;}
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
    legacyVerified=false;
#endif
    status.connected=false;if(reason!=WIFI_REASON_ASSOC_LEAVE)retry.disconnected(esp_timer_get_time()/1000);portEXIT_CRITICAL(&guard);
  }
}
void persistCompletedCheck(){
 const auto slot=pendingCheckMarker.load(),now=std::uint64_t(esp_timer_get_time()/1000);
 if(slot==noCheckMarker||now<checkMarkerRetryAt||!claimWorker())return;
 nvs_handle_t memory=0;bool ok=false;
 if(nvs_open("hw_net",NVS_READWRITE,&memory)==ESP_OK){ok=nvs_set_u64(memory,"last_slot",slot)==ESP_OK&&nvs_commit(memory)==ESP_OK;nvs_close(memory);}
 attemptedCheckMarker=slot;
 if(ok){auto expected=slot;pendingCheckMarker.compare_exchange_strong(expected,noCheckMarker);checkMarkerRetryAt=0;}
 else{checkMarkerRetryAt=pendingCheckMarker.load()==slot?now+60000:0;ESP_LOGW("hw_update","Check marker save deferred; previous marker retained");}
 finishWorker();
}
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
void captureLegacyCredential(const wifi_config_t* config){
 portENTER_CRITICAL(&guard);
 retainedLegacy={};retainedLegacyExists=config&&config->sta.ssid[0];legacyVerified=legacyAdoptionPending=legacyAdopted=false;
 if(retainedLegacyExists){std::memcpy(retainedLegacy.ssid,config->sta.ssid,32);std::memcpy(retainedLegacy.password,config->sta.password,64);}
 portEXIT_CRITICAL(&guard);
}
bool legacyProofValid(){
 return legacyVerified&&legacyVerifiedRevision==savedRevision&&legacyVerifiedEpoch==managerEpoch.load()&&wifiPower.enabled()&&status.connected&&!std::strcmp(status.ssid,retainedLegacy.ssid);
}
bool runCredentialProbe(const WifiCommand& command){
 bool known=false;portENTER_CRITICAL(&guard);known=savedWifi.find(command.ssid)>=0;portEXIT_CRITICAL(&guard);
 bool connected=false;unsigned reason=0;
 if(worker&&wifiWanted()&&known){
  WifiCredential temporary{};std::strcpy(temporary.ssid,command.ssid);std::strcpy(temporary.password,command.password);temporary.hidden=command.hidden;
  credentialProbe=&temporary;esp_wifi_disconnect();portENTER_CRITICAL(&guard);status.connected=false;portEXIT_CRITICAL(&guard);
  connected=connectSaved()&&wifiWanted();if(!connected)reason=disconnectReason.load();credentialProbe=nullptr;
  volatile unsigned char* wipe=reinterpret_cast<volatile unsigned char*>(&temporary);for(unsigned i=0;i<sizeof(temporary);++i)wipe[i]=0;
  if(connected)wifiDetail("Diagnostic connection verified; saved networks unchanged.");
 }else wifiDetail(known?"Diagnostic connection cancelled.":"Diagnostic target is not saved.");
 portENTER_CRITICAL(&guard);credentialProbeStatus.pending=false;credentialProbeStatus.finished=true;credentialProbeStatus.connected=connected;credentialProbeStatus.disconnectReason=reason;portEXIT_CRITICAL(&guard);
 return connected;
}
bool runLegacyCredentialProbe(){
 WifiCommand command{WifiCommandKind::Probe};std::uint32_t revision;unsigned epoch;
 portENTER_CRITICAL(&guard);
 const int index=savedWifi.find(retainedLegacy.ssid);
 const bool allowed=retainedLegacyExists&&index>=0&&wifiPersonalPassword(retainedLegacy.password)&&std::strcmp(savedWifi.rows[index].password,retainedLegacy.password);
 revision=savedRevision;epoch=managerEpoch.load();
 if(allowed){std::strcpy(command.ssid,retainedLegacy.ssid);std::strcpy(command.password,retainedLegacy.password);command.hidden=savedWifi.rows[index].hidden;}
 portEXIT_CRITICAL(&guard);
 const bool connected=allowed&&runCredentialProbe(command);
 portENTER_CRITICAL(&guard);
 legacyVerified=connected&&savedRevision==revision&&managerEpoch.load()==epoch&&wifiPower.enabled()&&status.connected;
 legacyVerifiedRevision=revision;legacyVerifiedEpoch=epoch;
 if(!allowed){credentialProbeStatus.pending=false;credentialProbeStatus.finished=true;credentialProbeStatus.connected=false;credentialProbeStatus.disconnectReason=0;}
 portEXIT_CRITICAL(&guard);
 volatile unsigned char* wipe=reinterpret_cast<volatile unsigned char*>(&command);for(unsigned i=0;i<sizeof(command);++i)wipe[i]=0;
 return connected;
}
bool runSavedApCredentialProbe(const WifiCommand& command){
 WifiCommand probe{WifiCommandKind::Probe};
 portENTER_CRITICAL(&guard);const int index=savedWifi.find(command.ssid);
 const bool allowed=worker&&wifiPower.enabled()&&index>=0&&savedRevision==command.probeRevision;
 if(allowed){std::strcpy(probe.ssid,savedWifi.rows[index].ssid);std::strcpy(probe.password,savedWifi.rows[index].password);probe.hidden=savedWifi.rows[index].hidden;}
 portEXIT_CRITICAL(&guard);
 bool connected=false;
 if(allowed){
  pinnedProbeBssid=command.probeBssid;pinnedProbeChannel=command.probeChannel;autoJob=false;
  connected=runCredentialProbe(probe);pinnedProbeBssid=nullptr;pinnedProbeChannel=0;
 }else{
  portENTER_CRITICAL(&guard);credentialProbeStatus.pending=false;credentialProbeStatus.finished=true;credentialProbeStatus.connected=false;credentialProbeStatus.disconnectReason=0;portEXIT_CRITICAL(&guard);
  wifiDetail("Saved AP diagnostic cancelled; scan and retry.");
 }
 volatile unsigned char* wipe=reinterpret_cast<volatile unsigned char*>(&probe);for(unsigned i=0;i<sizeof(probe);++i)wipe[i]=0;
 return connected;
}
bool adoptVerifiedLegacy(){
 WifiBook candidate;bool allowed;
 portENTER_CRITICAL(&guard);allowed=worker&&legacyProofValid();candidate=savedWifi;
 const int index=candidate.find(retainedLegacy.ssid);
 if(allowed&&index>=0){std::memset(candidate.rows[index].password,0,sizeof(candidate.rows[index].password));std::strcpy(candidate.rows[index].password,retainedLegacy.password);}else allowed=false;
 portEXIT_CRITICAL(&guard);
 const bool committed=allowed&&wifiJournal.save(candidate);
 portENTER_CRITICAL(&guard);
 if(committed){savedWifi=candidate;++savedRevision;legacyVerified=false;legacyAdopted=true;}
 legacyAdoptionPending=false;
 portEXIT_CRITICAL(&guard);
 volatile unsigned char* wipe=reinterpret_cast<volatile unsigned char*>(&candidate);for(unsigned i=0;i<sizeof(candidate);++i)wipe[i]=0;
 wifiDetail(committed?"Verified Wi-Fi credential saved.":allowed?"Could not save Wi-Fi. Existing networks kept.":"Legacy adoption cancelled; probe again.");
 return committed;
}
#endif
bool commitSavedWifiBook(const WifiBook& candidate){
 if(!wifiJournal.save(candidate)){wifiDetail("Could not save Wi-Fi. Existing networks kept.");return false;}
 portENTER_CRITICAL(&guard);
 const bool targetRemoved=status.ssid[0]&&candidate.find(status.ssid)<0;
 savedWifi=candidate;status.configured=savedWifi.count!=0;++savedRevision;
 if(forcedSsid[0]&&savedWifi.find(forcedSsid)<0)forcedSsid[0]=0;
 if(targetRemoved||!status.configured){
  status.connected=false;status.connecting=false;status.ssid[0]=0;status.signal=-127;disconnectReason=0;joinFailed=false;retry.manual();
  std::snprintf(status.wifiDetail,sizeof(status.wifiDetail),"%s",status.configured?"Saved networks updated.":"No saved Wi-Fi. Add a network.");
 }
 portEXIT_CRITICAL(&guard);
 if(targetRemoved)esp_wifi_disconnect();
 return true;
}
void managerTask(void*){
 WifiCommand command{};bool pending=false;
 for(;;){
  reportWifiEvents();
  if(!pending)pending=xQueueReceive(wifiCommands,&command,pdMS_TO_TICKS(100))==pdTRUE;
  if(pending){
   // Hold one local command until it can execute. Requeueing can lose a secret
   // if another producer refills the freed queue slot in the meantime.
   if(worker||(updateActivity.paused()&&!updateRequestQueued)){vTaskDelay(pdMS_TO_TICKS(100));continue;}
   bool processed=false;
   if(command.kind==WifiCommandKind::CheckUpdate||command.kind==WifiCommandKind::InstallUpdate){
    if(updateRequestQueued.exchange(false)){
     const bool ok=command.kind==WifiCommandKind::CheckUpdate?network_check_update(command.automatic):network_install_update(command.automatic);
     if(!ok)updateActivity.finish(esp_timer_get_time(),network_status().update==UpdateStage::Ready);
    }
    processed=true;
   }
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
   else if(command.kind==WifiCommandKind::Probe){if(claimWorker()){runCredentialProbe(command);finishWorker();processed=true;}}
   else if(command.kind==WifiCommandKind::ProbeLegacy){if(claimWorker()){runLegacyCredentialProbe();finishWorker();processed=true;}}
   else if(command.kind==WifiCommandKind::AdoptLegacy){if(claimWorker()){adoptVerifiedLegacy();finishWorker();processed=true;}}
   else if(command.kind==WifiCommandKind::ProbeSavedAp){if(claimWorker()){runSavedApCredentialProbe(command);finishWorker();processed=true;}}
#endif
   else if(command.kind==WifiCommandKind::Scan){
    if(claimWorker()){
     scanning=true;const bool ok=startRadio()&&esp_wifi_scan_start(nullptr,true)==ESP_OK;scanning=false;
     if(!ok){portENTER_CRITICAL(&guard);scanStatus.scanning=false;scanStatus.failed=true;++scanStatus.revision;portEXIT_CRITICAL(&guard);wifiDetail("Scan failed. Try again.");}finishWorker();processed=true;
    }
   }else if(claimWorker()){
    WifiBook candidate;portENTER_CRITICAL(&guard);candidate=savedWifi;portEXIT_CRITICAL(&guard);bool changed=false;
    if(command.kind==WifiCommandKind::Save)changed=candidate.save(command.ssid,command.password,command.hidden,command.preferred);
    else if(command.kind==WifiCommandKind::Forget)changed=candidate.forget(command.ssid);
    else if(command.kind==WifiCommandKind::Prefer)changed=candidate.prefer(command.ssid);
    if(changed)commitSavedWifiBook(candidate);
    if(command.kind==WifiCommandKind::Connect||command.kind==WifiCommandKind::Save){portENTER_CRITICAL(&guard);std::snprintf(forcedSsid,sizeof(forcedSsid),"%s",command.ssid);portEXIT_CRITICAL(&guard);esp_wifi_disconnect();}
    if(command.kind==WifiCommandKind::Reconnect){portENTER_CRITICAL(&guard);forcedSsid[0]=0;portEXIT_CRITICAL(&guard);esp_wifi_disconnect();}
    reconnectAt=0;connectionFailures=0;finishWorker();processed=true;
    volatile unsigned char* secret=reinterpret_cast<volatile unsigned char*>(&candidate);for(unsigned i=0;i<sizeof(candidate);++i)secret[i]=0;
   }
   if(processed){volatile unsigned char* secret=reinterpret_cast<volatile unsigned char*>(&command);for(unsigned i=0;i<sizeof(command);++i)secret[i]=0;pending=false;}
   else{vTaskDelay(pdMS_TO_TICKS(100));continue;}
  }
  if(sleepPrepared||worker||scanning||updateRequestQueued||updateActivity.paused())continue;
  persistCompletedCheck();
  applyRadioPower();
  if(!wifiWanted()){if(claimWorker()){stopRadio();finishWorker();}continue;}
  const auto net=network_status();
  if(net.connected){wifi_ap_record_t ap{};if(esp_wifi_sta_get_ap_info(&ap)==ESP_OK){portENTER_CRITICAL(&guard);status.signal=ap.rssi;portEXIT_CRITICAL(&guard);}connectionFailures=0;continue;}
  const auto now=std::uint64_t(esp_timer_get_time()/1000);
  if(!net.configured||now<reconnectAt||!claimWorker())continue;
  autoJob=false;const bool ok=connectSaved();
  if(ok){connectionFailures=0;reconnectAt=0;}else{connectionFailures=std::min(4u,connectionFailures+1);const unsigned delays[]={5000,15000,30000,60000};reconnectAt=esp_timer_get_time()/1000+delays[connectionFailures-1];}
  finishWorker();
 }
}
}
void network_bind_motion_steps(StepInbox& steps){updateActivity.bind(steps);}
bool network_update_active(){return updateActivity.paused();}
std::uint64_t network_update_motion_cutoff(){return updateActivity.cutoffUs();}
void network_set_idle(bool idle){idleRadio=idle;}
NetworkStatus network_status() {portENTER_CRITICAL(&guard);auto copy=status;copy.wifiEnabled=wifiPower.enabled();portEXIT_CRITICAL(&guard);return copy;}
WifiScan network_scan_status() {portENTER_CRITICAL(&guard);auto copy=scanStatus;portEXIT_CRITICAL(&guard);return copy;}
WifiSavedNetworks network_saved_networks(){WifiSavedNetworks result;portENTER_CRITICAL(&guard);result.count=savedWifi.count;result.revision=savedRevision;for(unsigned i=0;i<result.count;++i){std::strcpy(result.rows[i].ssid,savedWifi.rows[i].ssid);result.rows[i].preferred=i==savedWifi.preferred;result.rows[i].hidden=savedWifi.rows[i].hidden;result.rows[i].secured=savedWifi.rows[i].password[0];}portEXIT_CRITICAL(&guard);return result;}
bool network_set_enabled(bool on){if(updateActivity.paused()&&on)return false;if(!on&&updateRequestQueued.exchange(false))updateActivity.finish(esp_timer_get_time());portENTER_CRITICAL(&guard);const bool before=wifiPower.enabled();wifiPower.enable(on);status.wifiEnabled=wifiPower.enabled();const bool changed=before!=status.wifiEnabled;portEXIT_CRITICAL(&guard);if(changed)++managerEpoch;sleepPrepared=false;return true;}
void network_observe_power(bool plugged){const bool changed=externalPower.exchange(plugged)!=plugged;portENTER_CRITICAL(&guard);wifiPower.power(plugged);status.wifiEnabled=wifiPower.enabled();portEXIT_CRITICAL(&guard);if(changed){++managerEpoch;sleepPrepared=false;ESP_LOGI("hw_wifi","External power=%u; Wi-Fi enabled=%u",unsigned(plugged),unsigned(wifiWanted()));}}
bool network_scan(){WifiCommand command{WifiCommandKind::Scan};if(!enqueueWifi(command))return false;network_set_enabled(true);++managerEpoch;portENTER_CRITICAL(&guard);scanStatus.scanning=true;scanStatus.failed=false;++scanStatus.revision;portEXIT_CRITICAL(&guard);return true;}
bool network_save_network(const char* ssid,const char* password,bool hidden,bool preferred){if(!ssid||!password||!ssid[0]||std::strlen(ssid)>32||std::strlen(password)>64)return false;if(!wifiPersonalPassword(password)){wifiDetail("Use 8-63 characters, or 64 hexadecimal digits.");return false;}{portENTER_CRITICAL(&guard);const bool full=savedWifi.count==maxSavedWifi&&savedWifi.find(ssid)<0;portEXIT_CRITICAL(&guard);if(full){wifiDetail("Six networks saved. Forget one before adding.");return false;}}WifiCommand command{WifiCommandKind::Save};std::strcpy(command.ssid,ssid);std::strcpy(command.password,password);command.hidden=hidden;command.preferred=preferred;if(!enqueueWifi(command))return false;network_set_enabled(true);++managerEpoch;wifiDetail("Saving network and connecting...");return true;}
bool savedCommand(unsigned index,WifiCommandKind kind){WifiCommand command{kind};portENTER_CRITICAL(&guard);const bool valid=index<savedWifi.count;if(valid)std::strcpy(command.ssid,savedWifi.rows[index].ssid);portEXIT_CRITICAL(&guard);if(!valid||!enqueueWifi(command))return false;if(kind==WifiCommandKind::Connect)network_set_enabled(true);++managerEpoch;return true;}
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
WifiProbeStatus network_probe_status(){portENTER_CRITICAL(&guard);const auto result=credentialProbeStatus;portEXIT_CRITICAL(&guard);return result;}
WifiApStatus network_saved_ap_status(unsigned savedIndex){
 WifiApStatus result;portENTER_CRITICAL(&guard);
 if(savedIndex<savedWifi.count&&savedApRevision==savedRevision)result=savedApStatus[savedIndex];
 portEXIT_CRITICAL(&guard);return result;
}
bool network_probe_saved_ap(unsigned savedIndex,unsigned apIndex){
 if(updateActivity.paused())return false;
 WifiCommand command{WifiCommandKind::ProbeSavedAp};bool found=false;unsigned ordinal=0;
 portENTER_CRITICAL(&guard);
 if(savedIndex<savedWifi.count&&savedApRevision==savedRevision&&!credentialProbeStatus.pending&&!legacyAdoptionPending){
  for(unsigned i=0;i<privateSavedApCount;++i){const auto& target=privateSavedAps[i];if(target.savedIndex!=savedIndex)continue;if(ordinal++!=apIndex)continue;
   std::strcpy(command.ssid,savedWifi.rows[savedIndex].ssid);std::memcpy(command.probeBssid,target.bssid,6);command.probeChannel=target.channel;command.probeRevision=savedRevision;found=true;break;
  }
  if(found){legacyVerified=false;++credentialProbeStatus.id;credentialProbeStatus.pending=true;credentialProbeStatus.finished=credentialProbeStatus.connected=false;credentialProbeStatus.disconnectReason=0;}
 }
 portEXIT_CRITICAL(&guard);if(!found)return false;
 if(!enqueueWifi(command)){portENTER_CRITICAL(&guard);credentialProbeStatus.pending=false;portEXIT_CRITICAL(&guard);return false;}
 network_set_enabled(true);++managerEpoch;wifiDetail("Saved AP diagnostic queued; saved networks unchanged.");return true;
}
bool network_probe_credentials(const char* ssid,const char* password,bool hidden){
 if(!ssid||!password||!ssid[0]||std::strlen(ssid)>32||!wifiPersonalPassword(password)||updateActivity.paused())return false;
 portENTER_CRITICAL(&guard);const bool allowed=savedWifi.find(ssid)>=0&&!credentialProbeStatus.pending&&!legacyAdoptionPending;if(allowed){legacyVerified=false;++credentialProbeStatus.id;credentialProbeStatus.pending=true;credentialProbeStatus.finished=credentialProbeStatus.connected=false;credentialProbeStatus.disconnectReason=0;}portEXIT_CRITICAL(&guard);
 if(!allowed)return false;
 WifiCommand command{WifiCommandKind::Probe};std::strcpy(command.ssid,ssid);std::strcpy(command.password,password);command.hidden=hidden;
 const bool accepted=enqueueWifi(command);
 volatile unsigned char* wipe=reinterpret_cast<volatile unsigned char*>(command.password);for(unsigned i=0;i<sizeof(command.password);++i)wipe[i]=0;
 if(!accepted){portENTER_CRITICAL(&guard);credentialProbeStatus.pending=false;portEXIT_CRITICAL(&guard);return false;}
 network_set_enabled(true);++managerEpoch;wifiDetail("Diagnostic connection queued; saved networks unchanged.");return true;
}
WifiLegacyStatus network_legacy_status(){
 WifiLegacyStatus result;portENTER_CRITICAL(&guard);
 result.exists=retainedLegacyExists;const int index=savedWifi.find(retainedLegacy.ssid);
 result.sameSavedSsid=result.exists&&index>=0;result.validFormat=result.exists&&wifiPersonalPassword(retainedLegacy.password);
 result.equalsSavedSecret=result.sameSavedSsid&&!std::strcmp(savedWifi.rows[index].password,retainedLegacy.password);
 result.verified=legacyProofValid();result.adoptionPending=legacyAdoptionPending;result.adopted=legacyAdopted;
 portEXIT_CRITICAL(&guard);const auto minimum=eventStackMinimum.load();result.eventStackMinimum=minimum==~0u?0:minimum;return result;
}
bool network_probe_legacy_credentials(){
 if(updateActivity.paused())return false;
 const auto metadata=network_legacy_status();if(!metadata.exists||!metadata.sameSavedSsid||!metadata.validFormat||metadata.equalsSavedSecret)return false;
 portENTER_CRITICAL(&guard);const bool allowed=!credentialProbeStatus.pending&&!legacyAdoptionPending;
 if(allowed){legacyVerified=false;++credentialProbeStatus.id;credentialProbeStatus.pending=true;credentialProbeStatus.finished=credentialProbeStatus.connected=false;credentialProbeStatus.disconnectReason=0;}portEXIT_CRITICAL(&guard);if(!allowed)return false;
 WifiCommand command{WifiCommandKind::ProbeLegacy};
 if(!enqueueWifi(command)){portENTER_CRITICAL(&guard);credentialProbeStatus.pending=false;portEXIT_CRITICAL(&guard);return false;}
 network_set_enabled(true);++managerEpoch;wifiDetail("Retained Wi-Fi diagnostic queued; saved networks unchanged.");return true;
}
bool network_adopt_verified_legacy(){
 if(updateActivity.paused())return false;
 portENTER_CRITICAL(&guard);const bool allowed=legacyProofValid()&&!legacyAdoptionPending&&!credentialProbeStatus.pending;if(allowed)legacyAdoptionPending=true;portEXIT_CRITICAL(&guard);if(!allowed)return false;
 WifiCommand command{WifiCommandKind::AdoptLegacy};if(enqueueWifi(command))return true;
 portENTER_CRITICAL(&guard);legacyAdoptionPending=false;portEXIT_CRITICAL(&guard);return false;
}
#endif
bool network_connect_saved(unsigned i){return savedCommand(i,WifiCommandKind::Connect);}
bool network_forget_saved(unsigned i){return savedCommand(i,WifiCommandKind::Forget);}
bool network_prefer_saved(unsigned i){return savedCommand(i,WifiCommandKind::Prefer);}
void cleanupNetworkInit(){
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
 captureLegacyCredential(nullptr);credentialProbe=nullptr;
#endif
 if(managerHandle){vTaskDeleteWithCaps(managerHandle);managerHandle=nullptr;}
 if(wifiCommands){vQueueDelete(wifiCommands);wifiCommands=nullptr;}
 if(wifiMemory){nvs_close(wifiMemory);wifiMemory=0;}
 if(ipEventRegistered){esp_event_handler_unregister(IP_EVENT,ESP_EVENT_ANY_ID,event);ipEventRegistered=false;}
 if(wifiEventRegistered){esp_event_handler_unregister(WIFI_EVENT,ESP_EVENT_ANY_ID,event);wifiEventRegistered=false;}
 if(wifiInitialized){esp_wifi_deinit();wifiInitialized=false;}
 if(stationNetif){esp_netif_destroy_default_wifi(stationNetif);stationNetif=nullptr;}
}
struct NetworkInitGuard {bool done=false;~NetworkInitGuard(){if(!done)cleanupNetworkInit();}};
bool network_init() {
  if(managerInitialized)return true;
  NetworkInitGuard cleanup;
  stage(CONFIG_HW_UPDATE_URL[0]?UpdateStage::Idle:UpdateStage::Unconfigured,CONFIG_HW_UPDATE_URL[0]?"Wi-Fi off. Check connects automatically.":"Release hosting not configured");
  const auto netifResult=esp_netif_init();if(netifResult!=ESP_OK&&netifResult!=ESP_ERR_INVALID_STATE)return false;
  auto loop=esp_event_loop_create_default();if(loop!=ESP_OK&&loop!=ESP_ERR_INVALID_STATE) return false;
  stationNetif=esp_netif_create_default_wifi_sta();if(!stationNetif)return false;
  wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();if(esp_wifi_init(&init)!=ESP_OK)return false;
  wifiInitialized=true;
  if(esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,event,nullptr)!=ESP_OK)return false;
  wifiEventRegistered=true;
  if(esp_event_handler_register(IP_EVENT,ESP_EVENT_ANY_ID,event,nullptr)!=ESP_OK)return false;
  ipEventRegistered=true;
  if(esp_wifi_set_mode(WIFI_MODE_STA)!=ESP_OK)return false;
  nvs_handle_t memory;if(nvs_open("hw_net",NVS_READONLY,&memory)==ESP_OK){nvs_get_u64(memory,"last_slot",&completedAutoSlot);nvs_close(memory);}
  if(nvs_open("hw_wifi",NVS_READWRITE,&wifiMemory)!=ESP_OK)return false;
  wifiNvs.anyPresent=wifiNvs.readError=false;
  const bool loaded=wifiJournal.load(savedWifi);
  if(!loaded&&(wifiNvs.anyPresent||wifiNvs.readError)){wifiDetail("Saved Wi-Fi could not be read. Records preserved.");return false;}
  wifi_config_t legacy{};bool haveLegacy=false;
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
  haveLegacy=esp_wifi_get_config(WIFI_IF_STA,&legacy)==ESP_OK;captureLegacyCredential(haveLegacy?&legacy:nullptr);
#else
  if(!loaded)haveLegacy=esp_wifi_get_config(WIFI_IF_STA,&legacy)==ESP_OK;
#endif
  if(!loaded&&haveLegacy&&legacy.sta.ssid[0]){
   char ssid[33]{};std::memcpy(ssid,legacy.sta.ssid,32);char password[65]{};std::memcpy(password,legacy.sta.password,64);
   WifiBook migrated;if(!migrated.importLegacy(ssid,password)||!wifiJournal.save(migrated)){std::memset(password,0,sizeof(password));std::memset(&legacy,0,sizeof(legacy));wifiDetail("Could not migrate Wi-Fi; original password kept.");return false;}savedWifi=migrated;
   std::memset(password,0,sizeof(password));std::memset(&legacy,0,sizeof(legacy));
  }
  std::memset(&legacy,0,sizeof(legacy));
  // The credential journal owns persistence; joining never rewrites driver NVS.
  if(esp_wifi_set_storage(WIFI_STORAGE_RAM)!=ESP_OK)return false;
  status.configured=savedWifi.count!=0;++savedRevision;
  if(savedWifi.count)std::strcpy(status.ssid,savedWifi.rows[savedWifi.preferred].ssid);
  wifiCommands=xQueueCreate(8,sizeof(WifiCommand));if(!wifiCommands)return false;
  if(xTaskCreateWithCaps(managerTask,"wifi_manager",8192,nullptr,1,&managerHandle,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)!=pdPASS)return false;
  managerInitialized=true;cleanup.done=true;return true;
}
bool network_reconnect(){WifiCommand command{WifiCommandKind::Reconnect};if(!enqueueWifi(command))return false;const bool enabled=network_set_enabled(true);++managerEpoch;return enabled;}
void network_tick(std::uint64_t local,unsigned bed,unsigned wake,bool asleep,bool plugged,bool safeToUpdate,bool overnightRest){
 const bool unplugged=externalPower&&!plugged;network_observe_power(plugged);
 const unsigned duration=(wake+1440-bed)%1440,offset=(local%1440+1440-bed)%1440;
 const bool bedtime=asleep&&(overnightRest||(duration&&offset<duration));
 autoInstallAllowed=plugged&&wifiWanted()&&bedtime&&safeToUpdate;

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
   pendingCheckMarker=completedAutoSlot;checkMarkerRetryAt=0;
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

}
bool network_connect(const char* ssid,const char* password){return network_save_network(ssid,password,false,true);}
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
  if(!automatic&&!updateActivity.paused())network_set_enabled(true);
  if(automatic&&!wifiWanted())return false;
  if(!CONFIG_HW_UPDATE_URL[0]||network_status().update==UpdateStage::Ready)return false;
  if(!network_status().configured){stage(UpdateStage::Idle,"Save Wi-Fi in Settings first.");return false;}
  if(scanning)return queueUpdate(false,automatic);
  if(updateTrack(automatic,compiledSd,selectedSd,bsp_sdcard!=nullptr)&&!network_storage_allowed(true)){stage(UpdateStage::Failed,"Insert a readable microSD card to update.");return false;}
  if(!claimWorker())return queueUpdate(false,automatic);
  updateActivity.begin(esp_timer_get_time());
  jobSd=updateTrack(automatic,compiledSd,selectedSd,bsp_sdcard!=nullptr);autoJob=automatic;if(!automatic)autoPending=false;
  if(xTaskCreateWithCaps(checkTask,"update_check",12288,nullptr,1,nullptr,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)!=pdPASS) {
    finishWorker();stage(UpdateStage::Failed,"Not enough update memory");
    ESP_LOGE("hw_update","Check task allocation failed: internal=%u largest=%u",unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)));return false;
  }return true;
}
bool network_install_update(bool automatic) {
  if(!automatic&&!updateActivity.paused())network_set_enabled(true);
  if(automatic&&!wifiWanted())return false;
  if(network_status().update!=UpdateStage::Available||!network_status().configured)return false;
  if(scanning)return queueUpdate(true,automatic);
  if(updateTrack(automatic,compiledSd,selectedSd,bsp_sdcard!=nullptr)&&!network_storage_allowed(true)){stage(UpdateStage::Failed,"Insert a readable microSD card to update.");return false;}
  if(!claimWorker())return queueUpdate(true,automatic);
  updateActivity.begin(esp_timer_get_time());
  jobSd=updateTrack(automatic,compiledSd,selectedSd,bsp_sdcard!=nullptr);autoJob=automatic;stagedAutomatic=automatic;if(!automatic)autoPending=false;
  if(xTaskCreate(installTask,"update_install",7168,nullptr,1,nullptr)!=pdPASS) {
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
 if((autoInstallAllowed&&autoPending)||updateActivity.paused())return false;
 const auto pendingMarker=pendingCheckMarker.load();if(pendingMarker!=noCheckMarker&&attemptedCheckMarker.load()!=pendingMarker)return false;
 if(!claimWorker())return false;
 const auto update=network_status().update;if(update==UpdateStage::Checking||update==UpdateStage::Downloading||update==UpdateStage::Ready){worker=false;return false;}
 sleepPrepared=true;const bool stopped=stopRadio();worker=false;return stopped;
}
}

namespace hw {
bool network_prepare_graphics(bool automatic){
#ifdef HW_SD_GRAPHICS
 if(graphics::complete())return false;
 if(!automatic&&!updateActivity.paused())network_set_enabled(true);
 if((automatic&&!externalPower)||graphics::complete()||!graphics::mounted()||!network_status().configured||!claimWorker())return false;
 artworkBackground=false;updateActivity.begin(esp_timer_get_time());autoJob=automatic;stage(UpdateStage::Downloading,"Connecting for artwork");
 if(xTaskCreateWithCaps(graphicsTask,"graphics_setup",12288,nullptr,1,nullptr,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)!=pdPASS){finishWorker();stage(UpdateStage::Failed,"Not enough setup memory");return false;}return true;
#else
 return false;
#endif
}
bool network_repair_graphics(){
#ifdef HW_SD_GRAPHICS
 if(artworkBackground)return true;
 if(graphics::complete()){artworkStatus(false,"Artwork is up to date.",100);return false;}
 if(!graphics::mounted()){artworkStatus(false,"Insert a readable microSD card to repair artwork.");return false;}
 if((!wifiWanted()||!network_status().connected)&&!graphics::missingCount()){artworkStatus(false,"Connect Wi-Fi first to repair artwork.");return false;}
 if(updateActivity.paused()){artworkStatus(false,"Artwork waits until the update finishes.");return false;}
 const auto now=std::uint64_t(esp_timer_get_time()/1000);
 if(now<repairRetryAtMs)return false;
 if(!claimWorker()){artworkStatus(false,"Wi-Fi busy. Artwork repair is waiting.");return false;}
 artworkBackground=true;autoJob=false;repairRetryAtMs=now+60000;artworkStatus(true,"Repairing artwork in background");
 if(xTaskCreateWithCaps(graphicsTask,"artwork_repair",12288,nullptr,1,nullptr,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)!=pdPASS){artworkBackground=false;worker=false;artworkStatus(false,"Not enough memory. Artwork repair deferred.");return false;}
 return true;
#else
 return false;
#endif
}
}
