"""Exercise actual session helpers against a fake radio and clock."""
from pathlib import Path
import subprocess,tempfile,sys
root=Path(__file__).resolve().parents[1];source=(Path(sys.argv[1])if len(sys.argv)>1 else root/'runtime/network.cpp').read_text()
def take(name):
 start=source.index(name);begin=source.index('{',start);depth=1;end=begin+1
 while depth:depth+=(source[end]=='{')-(source[end]=='}');end+=1
 return source[start:end]
code=r'''
#include <atomic>
#include <cassert>
#include <cstdio>
#include <vector>
#include "wifi_retry.hpp"
#include "update_track.hpp"
using hw::updateTrack;
bool compiledSd=false,selectedSd=false,jobSd=false;
#include "wifi_session_policy.hpp"
using hw::WifiRetry;using hw::wifiConnectBudgetMs;using hw::automaticUpdateNight;
std::atomic<bool> externalPower{false},autoJob{false},autoPending{false},autoInstallAllowed{false},stagedAutomatic{false};
std::uint64_t lastAutoNight=~std::uint64_t(0),chargeRetryAt=0;
bool network_check_update(bool automatic=false);bool network_install_update(bool automatic=false);
int reconnectTimer=1;void esp_timer_stop(int){}
using nvs_handle_t=int;constexpr int NVS_READWRITE=1;
int nvs_open(const char*,int,int*){return -1;}void nvs_set_u64(int,const char*,std::uint64_t){}void nvs_commit(int){}void nvs_close(int){}
#define portENTER_CRITICAL(...) ((void)0)
#define portEXIT_CRITICAL(...) ((void)0)
#define ESP_LOGW(...) ((void)0)
#define ESP_LOGE(...) ((void)0)
#define CONFIG_HW_UPDATE_URL "https://example.invalid/manifest.json"
#define pdMS_TO_TICKS(x) (x)
#define xTaskCreateWithCaps(...) launchMock()
#define xTaskCreate(code,name,stack,...) launchInternalMock(stack)
constexpr int ESP_OK=0,ESP_ERR_WIFI_NOT_STARTED=2,WIFI_PS_MIN_MODEM=1,WIFI_PS_MAX_MODEM=2,pdPASS=1;
enum class UpdateStage {Idle,Checking,Available,Failed,Downloading,Ready};
struct NetworkStatus{bool connected=false,configured=true,radioActive=false;UpdateStage update=UpdateStage::Available;}status;
struct Scan{bool scanning=false,failed=false;unsigned revision=0;}scanStatus;
std::atomic<bool> radioReady{false},idleRadio{false},worker{false},scanning{false};
std::atomic<int> appliedRadioMode{-1};std::atomic<std::int64_t> setupDeadline{0};bool sntpReady=false,restAutoChecked=false;
WifiRetry retry;int mode=0,modeCalls=0,connectCalls=0,launches=0,scanStops=0;bool failStop=false,failLaunch=false,failPower=false;
std::int64_t clockUs=0,connectAt=-1;std::vector<int> shutdown;
int esp_wifi_set_ps(int value){++modeCalls;if(failPower)return -1;mode=value;return ESP_OK;}
int esp_wifi_disconnect(){shutdown.push_back(1);return ESP_OK;}
int esp_wifi_stop(){shutdown.push_back(2);return failStop?-7:ESP_OK;}
void esp_netif_sntp_deinit(){shutdown.push_back(3);}
int esp_wifi_scan_stop(){++scanStops;return ESP_OK;}
int esp_wifi_connect(){++connectCalls;return ESP_OK;}
std::int64_t esp_timer_get_time(){return clockUs;}
void vTaskDelay(unsigned ticks){clockUs+=ticks*1000;}
int launchMock(){++launches;return failLaunch?0:pdPASS;}
int launchInternalMock(unsigned bytes){return bytes<=7680?launchMock():0;}
NetworkStatus network_status(){if(connectAt>=0&&clockUs/1000>=connectAt)status.connected=true;return status;}
void stage(UpdateStage next,const char*){status.update=next;}
bool startRadio(){radioReady=true;sntpReady=true;status.radioActive=true;return true;}
'''+ '\n'.join(take(x)for x in ['void applyRadioPower()', 'bool stopRadio()', 'void finishWorker()', 'bool claimWorker()', 'bool connectSaved()', 'void reconnect(void*)', 'void network_set_idle(bool idle)', 'bool network_check_update(bool automatic)', 'bool network_install_update(bool automatic)', 'void network_tick(', 'bool network_prepare_deep_sleep()']).replace('bool overnightRest){','bool overnightRest=false){')+r'''
int main(){
 network_set_idle(true);assert(!modeCalls);radioReady=true;network_set_idle(false);assert(mode==WIFI_PS_MIN_MODEM);network_set_idle(true);assert(mode==WIFI_PS_MAX_MODEM);const auto before=modeCalls;network_set_idle(true);assert(modeCalls==before);
 worker=true;status.connected=status.radioActive=true;sntpReady=true;finishWorker();assert(!worker&&!radioReady&&!status.connected&&!status.radioActive&&status.configured&&status.update==UpdateStage::Available);assert((shutdown==std::vector<int>{1,2,3}));const auto count=shutdown.size();stopRadio();assert(shutdown.size()==count);
 worker=true;connectAt=300;clockUs=0;assert(connectSaved()&&clockUs==300000);finishWorker();assert(!radioReady&&status.configured);
 status.connected=false;connectAt=-1;clockUs=0;worker=true;const auto previous=connectCalls;assert(!connectSaved()&&clockUs==wifiConnectBudgetMs*1000&&connectCalls==previous+1);finishWorker();assert(!radioReady);
 worker=true;radioReady=true;sntpReady=true;failStop=true;finishWorker();assert(!worker&&radioReady&&sntpReady);failStop=false;reconnect(nullptr);assert(!radioReady&&!sntpReady);
 radioReady=true;setupDeadline=1000;clockUs=500000;reconnect(nullptr);assert(radioReady);worker=true;clockUs=2000000;reconnect(nullptr);assert(radioReady);worker=false;scanning=true;scanStatus.scanning=true;reconnect(nullptr);assert(scanStops==1&&!scanning&&!scanStatus.scanning&&scanStatus.failed&&!radioReady);
 status.update=UpdateStage::Available;assert(network_install_update()&&worker);assert(!network_install_update());finishWorker();assert(!radioReady);status.connected=false;assert(network_check_update()&&worker);finishWorker();assert(!radioReady);failLaunch=true;assert(!network_check_update()&&!worker&&!radioReady&&status.update==UpdateStage::Failed);failLaunch=false;
 // Explicit Wi-Fi setup remains connected until its short setup lease expires.
 externalPower=false;autoJob=false;clockUs=1000000;setupDeadline=120000;radioReady=true;worker=true;status.connected=true;finishWorker();assert(radioReady&&status.connected&&!worker);reconnect(nullptr);assert(radioReady);
 externalPower=true;network_tick(20000*1440ull+840,1320,360,false,false,true);assert(radioReady&&!externalPower);
 clockUs=121000000;reconnect(nullptr);assert(!radioReady&&!setupDeadline);
 // Automatic work never inherits a manual setup lease; deep sleep always closes it.
 clockUs=0;setupDeadline=120000;autoJob=true;worker=true;radioReady=true;finishWorker();assert(!radioReady&&!setupDeadline);autoJob=false;
 setupDeadline=120000;radioReady=true;status.update=UpdateStage::Idle;assert(network_prepare_deep_sleep()&&!radioReady&&!setupDeadline);
 status.update=UpdateStage::Available;setupDeadline=120000;assert(network_install_update()&&worker&&!setupDeadline);finishWorker();assert(!radioReady);
 status.configured=false;assert(!network_check_update()&&!worker);status.configured=true;scanning=true;assert(!network_check_update()&&!worker);scanning=false;
 externalPower=true;worker=true;radioReady=true;status.connected=status.radioActive=true;finishWorker();assert(!worker&&radioReady&&status.connected);externalPower=false;reconnect(nullptr);assert(!radioReady);
 status.configured=true;status.update=UpdateStage::Idle;clockUs=0;chargeRetryAt=0;network_tick(20000*1440ull+840,1320,360,false,true,true);assert(worker&&externalPower&&!autoJob);finishWorker();status.connected=true;radioReady=true;status.radioActive=true;network_tick(20000*1440ull+1320,1320,360,true,true,true);assert(worker&&autoJob&&autoPending&&lastAutoNight==20000);finishWorker();status.update=UpdateStage::Available;network_tick(20000*1440ull+1321,1320,360,true,true,true);assert(worker&&autoJob&&!autoPending);network_tick(20000*1440ull+1322,1320,360,true,false,true);finishWorker();assert(!radioReady&&!externalPower);assert(network_check_update(false)&&worker&&!autoJob);finishWorker();
 worker=true;assert(!network_prepare_deep_sleep());worker=false;status.update=UpdateStage::Downloading;assert(!network_prepare_deep_sleep());status.update=UpdateStage::Idle;radioReady=true;assert(network_prepare_deep_sleep()&&!radioReady&&!worker);
 puts("PASS charger connection retained, unplug shuts down, bedtime auto check/install gates, manual battery checks, actual session radio shutdown/idempotence/retry, saved credentials and offer retained; offline manual check/install launch; bounded 30-second connection, setup timeout/hung scan cleanup and no shutdown during worker");
}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'test.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-I'+str(root/'runtime'),str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
