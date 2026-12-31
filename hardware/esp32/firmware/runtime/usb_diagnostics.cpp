#ifdef HW_USB_DIAGNOSTICS
#include "usb_diagnostics.hpp"
#include "network.hpp"
#include "cJSON.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cstdio>
#include <cstring>
#include <cmath>
namespace hw {
namespace {
constexpr char qualificationMarker[]="EARTHWILD_USB_DIAGNOSTICS_ENABLED";
UsbDiagnosticHooks hooks;
void wipe(char* value,unsigned bytes){volatile char* p=value;while(bytes--)*p++=0;}
const char* text(cJSON* object,const char* name){auto* p=cJSON_GetObjectItemCaseSensitive(object,name);return cJSON_IsString(p)?p->valuestring:nullptr;}
void boolean(cJSON* o,const char* n,bool v){cJSON_AddBoolToObject(o,n,v);}
bool diagnosticIndex(cJSON* request,const char* name,unsigned limit,unsigned& result){const auto* item=cJSON_GetObjectItemCaseSensitive(request,name);if(!cJSON_IsNumber(item)||!std::isfinite(item->valuedouble)||item->valuedouble<0||item->valuedouble>=limit||std::floor(item->valuedouble)!=item->valuedouble)return false;result=static_cast<unsigned>(item->valuedouble);return true;}
void status(cJSON* reply){
 const auto net=network_status();
 cJSON_AddStringToObject(reply,"qualification",qualificationMarker);
 cJSON_AddStringToObject(reply,"version",esp_app_get_description()->version);
 cJSON_AddNumberToObject(reply,"uptime_ms",esp_timer_get_time()/1000);
 cJSON_AddNumberToObject(reply,"qualification_stack_free_min",uxTaskGetStackHighWaterMark(nullptr));
 cJSON_AddNumberToObject(reply,"dma_free",heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA|MALLOC_CAP_8BIT));
 cJSON_AddNumberToObject(reply,"dma_largest",heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA|MALLOC_CAP_8BIT));
 cJSON_AddNumberToObject(reply,"psram_free",heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
 auto* wifi=cJSON_AddObjectToObject(reply,"wifi");if(wifi){
  boolean(wifi,"enabled",net.wifiEnabled);boolean(wifi,"configured",net.configured);boolean(wifi,"radio",net.radioActive);boolean(wifi,"connected",net.connected);boolean(wifi,"connecting",net.connecting);
  cJSON_AddStringToObject(wifi,"ssid",net.ssid);cJSON_AddNumberToObject(wifi,"signal",net.signal);cJSON_AddStringToObject(wifi,"detail",net.wifiDetail);
  auto* saved=cJSON_AddArrayToObject(wifi,"saved");const auto profiles=network_saved_networks();
  if(saved)for(unsigned i=0;i<profiles.count;++i){auto* row=cJSON_CreateObject();if(!row)break;cJSON_AddStringToObject(row,"ssid",profiles.rows[i].ssid);boolean(row,"preferred",profiles.rows[i].preferred);boolean(row,"hidden",profiles.rows[i].hidden);boolean(row,"secured",profiles.rows[i].secured);auto apInfo=network_saved_ap_status(i);auto* ap=cJSON_AddObjectToObject(row,"ap");if(ap){boolean(ap,"visible",apInfo.visible);cJSON_AddNumberToObject(ap,"matches",apInfo.matchCount);cJSON_AddNumberToObject(ap,"rssi",apInfo.rssi);cJSON_AddNumberToObject(ap,"channel",apInfo.channel);cJSON_AddNumberToObject(ap,"authmode",apInfo.authmode);cJSON_AddNumberToObject(ap,"pairwise",apInfo.pairwise);cJSON_AddNumberToObject(ap,"group",apInfo.group);}cJSON_AddItemToArray(saved,row);}
 }
 auto* update=cJSON_AddObjectToObject(reply,"update");if(update){cJSON_AddNumberToObject(update,"stage",unsigned(net.update));cJSON_AddNumberToObject(update,"percent",net.percent);cJSON_AddStringToObject(update,"version",net.version);cJSON_AddStringToObject(update,"detail",net.detail);boolean(update,"motion_paused",network_update_active());}
 auto* artwork=cJSON_AddObjectToObject(reply,"artwork");if(artwork){boolean(artwork,"active",net.artworkRepairing);cJSON_AddNumberToObject(artwork,"percent",net.artworkPercent);cJSON_AddStringToObject(artwork,"detail",net.artworkDetail);}
 const auto trial=network_probe_status();auto* probe=cJSON_AddObjectToObject(reply,"probe");if(probe){cJSON_AddNumberToObject(probe,"id",trial.id);boolean(probe,"pending",trial.pending);boolean(probe,"finished",trial.finished);boolean(probe,"connected",trial.connected);cJSON_AddNumberToObject(probe,"disconnect_reason",trial.disconnectReason);}
 const auto retained=network_legacy_status();auto* legacy=cJSON_AddObjectToObject(reply,"legacy");if(legacy){boolean(legacy,"exists",retained.exists);boolean(legacy,"same_saved_ssid",retained.sameSavedSsid);boolean(legacy,"valid_format",retained.validFormat);boolean(legacy,"same_secret",retained.equalsSavedSecret);boolean(legacy,"verified",retained.verified);boolean(legacy,"adoption_pending",retained.adoptionPending);boolean(legacy,"adopted",retained.adopted);cJSON_AddNumberToObject(legacy,"event_stack_free_min",retained.eventStackMinimum);}
 char game[768]{};if(hooks.snapshot&&hooks.snapshot(game,sizeof(game))){if(auto* value=cJSON_Parse(game))cJSON_AddItemToObject(reply,"game",value);}else boolean(reply,"game_busy",true);
}
void command(char* line,unsigned length){
 auto* request=cJSON_ParseWithLength(line,length+1);if(!request)return;
 auto* reply=cJSON_CreateObject();if(!reply){cJSON_Delete(request);return;}
 auto* id=cJSON_GetObjectItemCaseSensitive(request,"id");if(cJSON_IsNumber(id)&&std::isfinite(id->valuedouble)&&id->valuedouble>=0&&id->valuedouble<=2147483647)cJSON_AddNumberToObject(reply,"id",id->valuedouble);
 const char* op=text(request,"op");bool accepted=false;
 if(op){
  if(!std::strcmp(op,"status")){status(reply);accepted=true;}
  else if(!std::strcmp(op,"wifi_on"))accepted=network_set_enabled(true);
  else if(!std::strcmp(op,"wifi_off"))accepted=network_set_enabled(false);
  else if(!std::strcmp(op,"reconnect"))accepted=network_reconnect();
  else if(!std::strcmp(op,"scan"))accepted=network_scan();
  else if(!std::strcmp(op,"provision")){const char* ssid=text(request,"ssid"),*secret=text(request,"password");if(ssid&&secret)accepted=network_save_network(ssid,secret,cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(request,"hidden")),false);}
  else if(!std::strcmp(op,"probe_credentials")){const char* ssid=text(request,"ssid"),*secret=text(request,"password");if(ssid&&secret)accepted=network_probe_credentials(ssid,secret,cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(request,"hidden")));}
  else if(!std::strcmp(op,"probe_legacy"))accepted=network_probe_legacy_credentials();
  else if(!std::strcmp(op,"probe_saved_ap")){unsigned savedIndex=0,apIndex=0;if(diagnosticIndex(request,"saved_index",6,savedIndex)&&diagnosticIndex(request,"ap_index",32,apIndex))accepted=network_probe_saved_ap(savedIndex,apIndex);}
  else if(!std::strcmp(op,"adopt_legacy"))accepted=network_adopt_verified_legacy();
  else if(!std::strcmp(op,"check_update"))accepted=network_check_update(false);
  else if(!std::strcmp(op,"repair_artwork"))accepted=network_repair_graphics();
  else if(!std::strcmp(op,"install_update"))accepted=hooks.install&&hooks.install();
  else if(!std::strcmp(op,"navigate")){const auto* page=text(request,"page");accepted=page&&hooks.navigate&&hooks.navigate(page);}
 }
 // A reply never echoes a request, a password, a player name or game contents.
 boolean(reply,"accepted",accepted);if(auto* encoded=cJSON_PrintUnformatted(reply)){std::printf("@EW_DIAG %s\n",encoded);std::fflush(stdout);cJSON_free(encoded);}
 if(auto* secret=cJSON_GetObjectItemCaseSensitive(request,"password");cJSON_IsString(secret)&&secret->valuestring)wipe(secret->valuestring,std::strlen(secret->valuestring));
 cJSON_Delete(reply);cJSON_Delete(request);
}
void task(void*){
 char line[512]{};unsigned length=0;bool dropping=false;
 for(;;){char input[64];const auto count=usb_serial_jtag_read_bytes(input,sizeof(input),0);
  for(int i=0;i<count;++i){const auto c=input[i];if(c=='\r')continue;if(c=='\n'){if(!dropping&&length)command(line,length);wipe(line,sizeof(line));length=0;dropping=false;}else if(!dropping){if(length+1<sizeof(line))line[length++]=c;else{wipe(line,sizeof(line));length=0;dropping=true;}}}
  wipe(input,sizeof(input));vTaskDelay(pdMS_TO_TICKS(20));
 }
}
}
bool usb_diagnostics_start(UsbDiagnosticHooks value){
 hooks=value;
 if(!usb_serial_jtag_is_driver_installed()){usb_serial_jtag_driver_config_t config{512,1024};if(usb_serial_jtag_driver_install(&config)!=ESP_OK)return false;}
 usb_serial_jtag_vfs_use_driver();
 ESP_LOGW("hw_diag","%s; local qualification, do not distribute",qualificationMarker);
 return xTaskCreateWithCaps(task,"usb_qualify",8192,nullptr,1,nullptr,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)==pdPASS;
}
}
#endif
