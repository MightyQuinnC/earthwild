"""Inject every native manager-initialization failure, then retry without leaks."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];source=(root/'runtime/network.cpp').read_text()
def take(name):
 start=source.index(name);begin=source.index('{',start);depth=1;end=begin+1
 while depth:depth+=(source[end]=='{')-(source[end]=='}');end+=1
 return source[start:end]
code=r'''
#include "wifi_profiles.hpp"
#include "network.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
namespace hw {
#define portENTER_CRITICAL(...) ((void)0)
#define portEXIT_CRITICAL(...) ((void)0)
#define CONFIG_HW_UPDATE_URL "https://example.invalid/manifest.json"
constexpr int ESP_OK=0,ESP_ERR_INVALID_STATE=2,ESP_EVENT_ANY_ID=0,WIFI_EVENT=1,IP_EVENT=2,WIFI_MODE_STA=1,WIFI_IF_STA=0,NVS_READONLY=1,NVS_READWRITE=2,WIFI_STORAGE_RAM=1,pdPASS=1,MALLOC_CAP_8BIT=2,MALLOC_CAP_INTERNAL=4;
using esp_netif_t=int;using TaskHandle_t=void*;using QueueHandle_t=void*;using nvs_handle_t=int;
struct wifi_init_config_t{};
#define WIFI_INIT_CONFIG_DEFAULT() wifi_init_config_t{}
struct wifi_config_t{struct {char ssid[32]{},password[64]{};}sta;};
NetworkStatus status{};WifiBook savedWifi;unsigned savedRevision=0;
esp_netif_t* stationNetif=nullptr;TaskHandle_t managerHandle=nullptr;QueueHandle_t wifiCommands=nullptr;nvs_handle_t wifiMemory=0;bool wifiInitialized=false,wifiEventRegistered=false,ipEventRegistered=false,managerInitialized=false;
std::uint64_t completedAutoSlot=0;
int fail=0,phase=0,netifs=0,drivers=0,events=0,handles=0,queues=0,tasks=0,legacyReads=0,writes=0;
bool pass(){return ++phase!=fail;}
int esp_netif_init(){return pass()?ESP_ERR_INVALID_STATE:-1;}
int esp_event_loop_create_default(){return pass()?ESP_ERR_INVALID_STATE:-1;}
esp_netif_t* esp_netif_create_default_wifi_sta(){if(!pass())return nullptr;++netifs;return reinterpret_cast<int*>(1);}
void esp_netif_destroy_default_wifi(esp_netif_t*){--netifs;}
int esp_wifi_init(wifi_init_config_t*){if(!pass())return -1;++drivers;return ESP_OK;}
void esp_wifi_deinit(){--drivers;}
void event(void*,int,int,void*){}
int esp_event_handler_register(int,int,decltype(event)*,void*){if(!pass())return -1;++events;return ESP_OK;}
void esp_event_handler_unregister(int,int,decltype(event)*){--events;}
int esp_wifi_set_mode(int){return pass()?ESP_OK:-1;}
int nvs_open(const char* name,int,nvs_handle_t* out){if(!std::strcmp(name,"hw_wifi")&&!pass())return -1;*out=++handles;return ESP_OK;}
void nvs_close(nvs_handle_t){--handles;}
void nvs_get_u64(nvs_handle_t,const char*,std::uint64_t*){}
struct {bool anyPresent=false,readError=false;}wifiNvs;
struct {bool load(WifiBook& book){if(!pass()){wifiNvs.anyPresent=true;return false;}book.save("Synthetic","fixture-secret",false,true);return true;}bool save(const WifiBook&){++writes;return true;}}wifiJournal;
int esp_wifi_get_config(int,wifi_config_t*){++legacyReads;return -1;}
int esp_wifi_set_storage(int){return pass()?ESP_OK:-1;}
struct WifiCommand{unsigned char bytes[104];};
void* xQueueCreate(unsigned,unsigned){if(!pass())return nullptr;++queues;return reinterpret_cast<void*>(2);}
void vQueueDelete(void*){--queues;}
void managerTask(void*){}
int xTaskCreateWithCaps(decltype(managerTask)*,const char*,unsigned,void*,unsigned,TaskHandle_t* out,unsigned caps){assert(caps==(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));if(!pass())return 0;++tasks;*out=reinterpret_cast<void*>(3);return pdPASS;}
void vTaskDeleteWithCaps(TaskHandle_t){--tasks;}
void stage(UpdateStage,const char*){}
void wifiDetail(const char*){}
'''+take('void cleanupNetworkInit()')+'\n'+take('struct NetworkInitGuard')+';\n'+take('bool network_init()')+r'''
void test(){
 for(int inject=1;inject<=12;++inject){
  fail=inject;phase=0;wifiNvs.anyPresent=wifiNvs.readError=false;assert(!network_init());assert(!managerInitialized&&!stationNetif&&!managerHandle&&!wifiCommands&&!wifiMemory&&!wifiInitialized&&!wifiEventRegistered&&!ipEventRegistered);assert(netifs==0&&drivers==0&&events==0&&handles==0&&queues==0&&tasks==0);assert(legacyReads==0&&writes==0);
  fail=0;phase=0;wifiNvs.anyPresent=wifiNvs.readError=true;assert(network_init());const auto phases=phase;assert(network_init()&&phase==phases);assert(netifs==1&&drivers==1&&events==2&&handles==1&&queues==1&&tasks==1);cleanupNetworkInit();managerInitialized=false;assert(netifs==0&&drivers==0&&events==0&&handles==0&&queues==0&&tasks==0);
 }
 puts("PASS native Wi-Fi init:12 injected failures release owned task/netif/driver/events/NVS/queue, all second attempts succeed, initialized calls idempotent; pre-existing global netif/event loop retained; corrupt credentials never reimported or overwritten");
}
}
int main(){hw::test();}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'test.cpp').write_text(code)
 subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined','-I'+str(root/'runtime'),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
 # Diagnostic builds must inspect the device's retained SDK record before RAM
 # station storage is selected, even when the modern journal already loaded.
 diagnostic=code[:code.index('void test(){')]
 diagnostic=diagnostic.replace('NetworkStatus status{};', '''NetworkStatus status{};WifiCredential retainedLegacy;const WifiCredential* credentialProbe=nullptr;
bool retainedLegacyExists=false,legacyVerified=false,legacyAdoptionPending=false,legacyAdopted=false;''')
 diagnostic=diagnostic.replace('int esp_wifi_get_config(int,wifi_config_t*){++legacyReads;return -1;}', '''int esp_wifi_get_config(int,wifi_config_t* cfg){++legacyReads;std::memcpy(cfg->sta.ssid,"Synthetic",9);std::memcpy(cfg->sta.password,"factory-secret",14);return ESP_OK;}''')
 diagnostic=diagnostic.replace('int esp_wifi_set_storage(int){return pass()?ESP_OK:-1;}', '''int esp_wifi_set_storage(int){assert(legacyReads==1&&retainedLegacyExists&&!std::strcmp(retainedLegacy.password,"factory-secret"));return pass()?ESP_OK:-1;}''')
 diagnostic=diagnostic.replace('void cleanupNetworkInit(){',take('void captureLegacyCredential(')+'\nvoid cleanupNetworkInit(){')
 diagnostic+=r'''
void test(){
 fail=0;phase=0;assert(network_init());assert(retainedLegacyExists&&!std::strcmp(retainedLegacy.ssid,"Synthetic")&&!std::strcmp(retainedLegacy.password,"factory-secret"));assert(!std::strcmp(savedWifi.rows[0].password,"fixture-secret")&&!writes);assert(network_init()&&legacyReads==1);cleanupNetworkInit();assert(!retainedLegacyExists&&!retainedLegacy.password[0]&&!credentialProbe);
 puts("PASS diagnostic init captures retained SDK credential before RAM storage without changing modern journal; initialized call is idempotent and cleanup wipes retained candidate");
}
}
int main(){hw::test();}
'''
 (p/'diag.cpp').write_text(diagnostic)
 subprocess.run(['clang++','-std=c++17','-DHW_USB_DIAGNOSTICS=1','-Wall','-Wextra','-Werror','-fsanitize=undefined','-I'+str(root/'runtime'),str(p/'diag.cpp'),'-o',str(p/'diag')],check=True)
 subprocess.run([str(p/'diag')],check=True)
