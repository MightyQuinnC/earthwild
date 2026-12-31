"""Compile real manager/OTA entry points with a deterministic fake router and RTOS.
Credentials in this fixture are synthetic; no hardware or saved player files are read.
"""
from pathlib import Path
import subprocess,tempfile,sys
root=Path(__file__).resolve().parents[1]
source=(Path(sys.argv[1]) if len(sys.argv)>1 else root/'runtime/network.cpp').read_text()
def take(name):
 start=source.index(name);begin=source.index('{',start);depth=1;end=begin+1
 while depth:depth+=(source[end]=='{')-(source[end]=='}');end+=1
 return source[start:end]
code=r'''
#include "network.hpp"
#include "wifi_profiles.hpp"
#include "wifi_retry.hpp"
#include "wifi_session_policy.hpp"
#include "update_activity.hpp"
#include "update_track.hpp"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
namespace hw {
#define portENTER_CRITICAL(...) ((void)0)
#define portEXIT_CRITICAL(...) ((void)0)
 #define ESP_LOGI(...) ((void)0)
#define ESP_LOGW(...) ((void)0)
#define ESP_LOGE(...) ((void)0)
#define CONFIG_HW_UPDATE_URL "https://example.invalid/manifest.json"
#define pdMS_TO_TICKS(x) (x)
#define xTaskCreateWithCaps(...) launchMock()
#define xTaskCreate(...) launchMock()
constexpr int ESP_OK=0,ESP_ERR_WIFI_NOT_STARTED=2,pdPASS=1,pdTRUE=1,WIFI_PS_NONE=0,WIFI_PS_MIN_MODEM=1,WIFI_PS_MAX_MODEM=2;
WifiRetry retry;NetworkStatus status{};WifiScan scanStatus{};WifiBook savedWifi;WifiPowerPolicy wifiPower;UpdateActivity updateActivity;
std::atomic<bool> externalPower{false},autoJob{false},autoPending{false},autoInstallAllowed{false},stagedAutomatic{false},updateRequestQueued{false},joinFailed{false},sleepPrepared{false},worker{false},scanning{false},radioReady{false},idleRadio{false};
std::atomic<int> appliedRadioMode{-1};std::atomic<unsigned> managerEpoch{0},disconnectReason{0};bool sntpReady=false;
std::uint32_t savedRevision=1;char forcedSsid[33]{};bool compiledSd=false,selectedSd=false,jobSd=false;void* bsp_sdcard=nullptr;void* staged=nullptr;struct Release{}release;
enum class WifiCommandKind {Save,Forget,Prefer,Connect,Scan,Reconnect,CheckUpdate,InstallUpdate};struct WifiCommand{WifiCommandKind kind;char ssid[33]{},password[65]{};bool hidden=false,preferred=false,automatic=false;};
std::vector<WifiCommand> commands;void* wifiCommands=&commands;
int xQueueSend(void*,const WifiCommand* c,int){if(commands.size()==8)return 0;commands.push_back(*c);return pdTRUE;}
std::int64_t clockUs=0,connectAt=-1;unsigned connectCalls=0,launches=0,shutdowns=0;bool failLaunch=false,routerFailure=false;
bool frameMemory=true;
bool wifiHasFrameMemory(){return frameMemory;}
bool repeatBootstrapEnable=false;
std::string chosen;std::vector<std::string> attempted;
struct wifi_scan_config_t{bool show_hidden=false;};
int esp_wifi_scan_start(wifi_scan_config_t*,bool){return ESP_OK;}
int esp_wifi_set_ps(int mode){appliedRadioMode=mode;return ESP_OK;}
int esp_wifi_disconnect(){++shutdowns;status.connected=false;connectAt=-1;return ESP_OK;}
int esp_wifi_stop(){radioReady=false;return ESP_OK;}
void esp_netif_sntp_deinit(){}
int esp_wifi_connect(){++connectCalls;attempted.push_back(chosen);joinFailed=routerFailure||chosen=="Bad";connectAt=!joinFailed?clockUs+300000:-1;return ESP_OK;}
const char* esp_err_to_name(int){return "fake error";}
std::int64_t esp_timer_get_time(){return clockUs;}
void vTaskDelay(unsigned ticks){clockUs+=ticks*1000;if(repeatBootstrapEnable){const auto epoch=managerEpoch.load();assert(network_set_enabled(true)&&managerEpoch.load()==epoch);}}
int launchMock(){++launches;return failLaunch?0:pdPASS;}
bool startRadio(){radioReady=true;sntpReady=true;status.radioActive=true;return true;}
bool configureStation(const WifiCredential& profile){chosen=profile.ssid;return true;}
void wifiHeap(const char*){}
void wifiDetail(const char* s){std::snprintf(status.wifiDetail,sizeof(status.wifiDetail),"%s",s);}
const char* joinFailure(){return "Router unavailable";}
NetworkStatus network_status(){if(connectAt>=0&&clockUs>=connectAt)status.connected=true;auto copy=status;copy.wifiEnabled=wifiPower.enabled();return copy;}
WifiScan network_scan_status(){return scanStatus;}
bool wifiWanted(){return wifiPower.enabled();}
void stage(UpdateStage next,const char*,unsigned=0){status.update=next;}
'''
code+='\n'.join(take(name) for name in ['bool enqueueWifi(', 'bool queueUpdate(', 'void applyRadioPower()', 'bool stopRadio()', 'void finishWorker()', 'bool claimWorker()', 'bool connectSaved()', 'WifiSavedNetworks network_saved_networks()', 'bool network_set_enabled(', 'void network_observe_power(', 'bool network_scan()', 'bool network_save_network(', 'bool savedCommand(', 'bool network_connect_saved(', 'bool network_forget_saved(', 'bool network_prefer_saved(', 'bool network_reconnect()', 'bool network_storage_allowed(', 'bool network_select_sd(', 'bool network_check_update(', 'bool network_install_update('])
code+=r'''
int exercise(){
 StepInbox inbox;updateActivity.bind(inbox);status.configured=true;status.update=UpdateStage::Idle;
 network_observe_power(true);assert(network_status().wifiEnabled&&externalPower);network_observe_power(false);assert(!network_status().wifiEnabled);
 assert(network_set_enabled(true));for(unsigned i=0;i<1000;++i){clockUs+=1000000;network_observe_power(false);}assert(network_status().wifiEnabled);network_observe_power(true);network_observe_power(false);assert(!network_status().wifiEnabled);
 assert(network_set_enabled(false));network_observe_power(true);assert(network_status().wifiEnabled);assert(network_set_enabled(false)&&!network_status().wifiEnabled);network_observe_power(false);network_observe_power(true);assert(network_status().wifiEnabled);
 assert(savedWifi.save("Bad","synthetic-secret",false,true)&&savedWifi.save("Good","synthetic-other",false,false));scanStatus.count=2;std::strcpy(scanStatus.rows[0].ssid,"Bad");scanStatus.rows[0].signal=-30;std::strcpy(scanStatus.rows[1].ssid,"Good");scanStatus.rows[1].signal=-40;
 const auto onEpoch=managerEpoch.load();for(unsigned i=0;i<1000;++i)assert(network_set_enabled(true)&&managerEpoch.load()==onEpoch);repeatBootstrapEnable=true;
 worker=true;assert(connectSaved()&&attempted.size()==2&&attempted[0]=="Bad"&&attempted[1]=="Good");assert(!status.connecting&&savedWifi.count==2&&!std::strcmp(savedWifi.rows[0].password,"synthetic-secret"));finishWorker();repeatBootstrapEnable=false;assert(radioReady&&!worker);
 network_observe_power(false);const auto offEpoch=managerEpoch.load();for(unsigned i=0;i<1000;++i)assert(network_set_enabled(false)&&managerEpoch.load()==offEpoch);worker=true;finishWorker();assert(!radioReady&&!status.connected&&savedWifi.count==2);
 auto snapshot=network_saved_networks();assert(snapshot.count==2&&snapshot.rows[0].preferred&&snapshot.rows[0].secured);assert(network_connect_saved(1)&&!std::strcmp(commands.back().ssid,"Good"));savedWifi.forget("Bad");assert(!std::strcmp(commands.back().ssid,"Good"));assert(!network_connect_saved(5));
 commands.clear();const std::string psk(64,'a');assert(network_save_network("RawPSK",psk.c_str(),false,true)&&std::strlen(commands.back().password)==64&&commands.back().password[64]==0);const auto queuedCount=commands.size();assert(!network_save_network("Bad","short",false,true)&&!network_save_network("Bad",std::string(64,'G').c_str(),false,true)&&commands.size()==queuedCount);commands.clear();assert(network_save_network("Hidden","synthetic-password",true,true));assert(commands.back().kind==WifiCommandKind::Save&&commands.back().hidden&&commands.back().preferred);const auto scanEpoch=managerEpoch.load();assert(network_scan()&&scanStatus.scanning&&managerEpoch.load()>scanEpoch);const auto reconnectEpoch=managerEpoch.load();assert(network_reconnect()&&managerEpoch.load()>reconnectEpoch);assert(network_prefer_saved(0));assert(network_forget_saved(0));
 for(unsigned i=0;i<3;++i)assert(network_reconnect());const auto pending=commands.size();assert(pending==8&&!network_reconnect()&&commands.size()==pending);commands.clear();
 assert(network_set_enabled(false));status.update=UpdateStage::Idle;assert(network_check_update()&&worker&&updateActivity.paused());inbox.credit();assert(!inbox.pending());status.update=UpdateStage::Available;finishWorker();assert(!worker&&!updateActivity.paused()&&network_status().wifiEnabled);
 assert(network_install_update()&&worker&&updateActivity.paused());status.update=UpdateStage::Ready;finishWorker();assert(updateActivity.paused()&&!worker&&!network_set_enabled(true)&&!network_save_network("X","",false));assert(!network_check_update());updateActivity.finish(clockUs);status.update=UpdateStage::Failed;
 failLaunch=true;assert(!network_check_update()&&!worker&&!updateActivity.paused());failLaunch=false;
 // DMA exhaustion is reported before contacting the router and can recover.
 network_set_enabled(true);status.connected=false;connectAt=-1;frameMemory=false;const auto noMemoryCalls=connectCalls;worker=true;assert(!connectSaved()&&connectCalls==noMemoryCalls&&std::strstr(status.wifiDetail,"memory"));finishWorker();frameMemory=true;
 // A temporary router failure leaves both the secret and enabled intent intact.
 network_set_enabled(true);status.connected=false;connectAt=-1;worker=true;routerFailure=true;assert(!connectSaved());finishWorker();assert(network_status().wifiEnabled&&savedWifi.count==1);routerFailure=false;worker=true;assert(connectSaved());finishWorker();assert(status.connected);

 status.connected=false;connectAt=-1;commands.clear();status.update=UpdateStage::Idle;worker=true;inbox.credit();assert(network_check_update()&&updateRequestQueued&&updateActivity.paused()&&!inbox.pending());assert(commands.size()==1&&commands.back().kind==WifiCommandKind::CheckUpdate);assert(network_check_update()&&commands.size()==1);finishWorker();assert(!worker&&updateActivity.paused());assert(updateRequestQueued.exchange(false));assert(network_check_update()&&worker&&updateActivity.paused());status.update=UpdateStage::Available;finishWorker();assert(!updateActivity.paused());commands.clear();
 worker=true;assert(network_install_update()&&updateRequestQueued&&updateActivity.paused());finishWorker();assert(updateActivity.paused());assert(updateRequestQueued.exchange(false));assert(network_install_update()&&worker);status.update=UpdateStage::Failed;finishWorker();assert(!updateActivity.paused());commands.clear();
 worker=true;status.update=UpdateStage::Idle;assert(network_check_update()&&updateActivity.paused());assert(network_set_enabled(false)&&!updateRequestQueued&&!updateActivity.paused());finishWorker();assert(!radioReady&&!network_status().wifiEnabled);commands.clear();
 puts("PASS real Wi-Fi manager API: preferred failure falls back to available network; incorrect password/recovery retains credentials; charger/manual ON/OFF semantics; redacted saved list, stable queued SSIDs, bounded queue, hidden networks, low-memory OTA failure and motion pause lifecycle");return 0;
}
}
int main(){return hw::exercise();}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.cpp').write_text(code)
 subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined','-I'+str(root/'runtime'),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
 subprocess.run(['clang++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-fsanitize=undefined',str(root/'tests/wifi_profiles_tests.cpp'),'-o',str(p/'profiles')],check=True)
 subprocess.run([str(p/'profiles')],check=True)
subprocess.run([sys.executable,str(root/'tests/wifi_init_tests.py')],check=True)
subprocess.run([sys.executable,str(root/'tests/graphics_network_errors_tests.py')],check=True)
subprocess.run([sys.executable,str(root/'tests/wifi_night_marker_tests.py')],check=True)
subprocess.run([sys.executable,str(root/'tests/wifi_probe_tests.py')],check=True)
subprocess.run([sys.executable,str(root/'tests/wifi_forget_event_tests.py')],check=True)
