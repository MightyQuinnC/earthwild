"""Run actual artwork workers and entrypoints; offline play must not depend on network."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];s=(root/'runtime/network.cpp').read_text()
def take(name):
 a=s.index(name);b=s.index('{',a);depth=1;c=b+1
 while depth:depth+=(s[c]=='{')-(s[c]=='}');c+=1
 return s[a:c]
code=r'''
#include <cassert>
#include <array>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <atomic>
#include <string>
#define pdMS_TO_TICKS(x) (x)
#define ESP_LOGI(...) ((void)0)
#define portENTER_CRITICAL(...) ((void)0)
#define portEXIT_CRITICAL(...) ((void)0)
#define HW_SD_GRAPHICS 1
#define xTaskCreateWithCaps(...) launch()
constexpr int WIFI_PS_NONE=0,pdPASS=1;
enum class UpdateStage{Idle,Available,Downloading,Failed};
std::atomic<bool> autoJob{false},externalPower{false},artworkBackground{false},updateRequestQueued{false},worker{false};std::atomic<std::uint64_t> repairRetryAtMs{0};
int appliedRadioMode=-1,joins=0,finishes=0,deletes=0,launches=0,predicateCalls=0;bool connectOk=false,cardOk=false,downloadOk=false,completePack=false,wifiOn=false,launchOk=true;unsigned missingImages=0,localChecks=0;bool localRecovery=false;UpdateStage lastStage;std::string detail;unsigned percent=0;std::uint64_t clockUs=0;
struct Net{char wifiDetail[96]="Login failed. Check router security.";bool connected=false,artworkRepairing=false;unsigned artworkPercent=0;char artworkDetail[96]{};}status;
struct {bool paused(){return false;}}updateActivity;
bool wifiWanted(){return wifiOn;}
Net network_status(){return status;}
bool claimWorker(){if(worker)return false;worker=true;return true;}
bool connectSaved(){++joins;return connectOk;}
void stage(UpdateStage value,const char* text,unsigned progress=0){lastStage=value;detail=text;percent=progress;}
void finishWorker(){++finishes;worker=false;}void vTaskDeleteWithCaps(void*){++deletes;}
void esp_netif_sntp_sync_wait(unsigned){}void esp_wifi_set_ps(int){}
std::uint64_t esp_timer_get_time(){return clockUs;}
int launch(){++launches;return launchOk?pdPASS:0;}
struct GraphicsFetch{};
void graphicsProgress(unsigned,unsigned);
bool httpOpen=true,httpComplete=true,indexOk=true;unsigned httpRead=0;
struct Release{char graphicsUrl[64]="https://fixture.invalid/index",graphicsSha[65]{};unsigned graphicsSize=16;};
void* clientFor(const char*){return reinterpret_cast<void*>(1);}
int esp_http_client_open(void*,int){httpRead=0;return httpOpen?0:-1;}
std::int64_t esp_http_client_fetch_headers(void*){return 16;}
int esp_http_client_get_status_code(void*){return 200;}
int esp_http_client_read(void*,char* out,unsigned n){if(httpRead>=16)return 0;const unsigned count=std::min(n,16-httpRead);std::memset(out,0,count);httpRead+=count;return count;}
bool esp_http_client_is_complete_data_received(void*){return httpComplete;}
void esp_http_client_close(void*){}void esp_http_client_cleanup(void*){}
void vTaskDelay(unsigned){}
constexpr int ESP_OK=0;
namespace graphics{struct Entry{};bool decodeIndex(const std::vector<unsigned char>&,const unsigned char*,std::vector<Entry>& out){if(indexOk)out.push_back({});return indexOk;}bool install(const std::vector<Entry>&,GraphicsFetch&,decltype(graphicsProgress)* progress){progress(1,1);return downloadOk;}unsigned missingCount(){return missingImages;}unsigned recheckMissing(bool(*proceed)()){++localChecks;if(proceed&&!proceed())return 0;if(localRecovery){completePack=true;missingImages=0;return 1;}return 0;}bool mounted(){return cardOk;}bool complete(){return completePack;}bool installCurrent(GraphicsFetch&,decltype(graphicsProgress)* progress,bool(*proceed)()){if(proceed){++predicateCalls;if(!proceed())return false;}progress(1,10);return downloadOk;}const char* lastError(){return "Old artwork missing / hash mismatch";}}
'''+take('bool continueArtworkTransfer()')+'\n'+take('void artworkStatus(')+'\n'+take('void graphicsProgress(')+'\n'+take('bool preloadGraphics(')+'\n'+take('void graphicsTask(void*)')+'\n'+take('bool network_repair_graphics()')+r'''
int main(){
 graphicsTask(nullptr);assert(lastStage==UpdateStage::Failed&&detail.find("microSD")!=std::string::npos&&joins==0&&!status.artworkRepairing);
 cardOk=true;graphicsTask(nullptr);assert(lastStage==UpdateStage::Failed&&detail==status.wifiDetail&&joins==1);
 connectOk=true;graphicsTask(nullptr);assert(lastStage==UpdateStage::Failed&&detail==graphics::lastError()&&joins==2);
 downloadOk=true;graphicsTask(nullptr);assert(lastStage==UpdateStage::Idle&&detail=="Artwork ready"&&percent==100&&joins==3&&status.artworkPercent==100);
 autoJob=true;graphicsTask(nullptr);assert(lastStage==UpdateStage::Failed&&detail.find("Charger unplugged")!=std::string::npos&&joins==3);assert(finishes==5&&deletes==5);autoJob=false;
 // Offline and disconnected repairs never enable Wi-Fi or start a task.
 assert(!network_repair_graphics()&&!worker&&!launches&&std::strstr(status.artworkDetail,"Connect Wi-Fi"));wifiOn=true;assert(!network_repair_graphics()&&!launches);status.connected=true;cardOk=false;assert(!network_repair_graphics());cardOk=true;
 lastStage=UpdateStage::Available;detail="Existing OTA offer";assert(network_repair_graphics()&&worker&&artworkBackground&&!autoJob&&status.artworkRepairing);assert(launches==1&&lastStage==UpdateStage::Available);assert(network_repair_graphics()&&launches==1);graphicsTask(nullptr);assert(lastStage==UpdateStage::Available&&detail=="Existing OTA offer"&&!artworkBackground&&joins==3&&!worker&&!status.artworkRepairing&&status.artworkPercent==100);assert(!network_repair_graphics()&&launches==1&&predicateCalls==1);
 clockUs=60000000;launchOk=false;assert(!network_repair_graphics()&&!worker&&!artworkBackground&&lastStage==UpdateStage::Available);clockUs=120000000;launchOk=true;assert(network_repair_graphics());
 assert(continueArtworkTransfer());updateRequestQueued=true;assert(!continueArtworkTransfer());updateRequestQueued=false;wifiOn=false;assert(!continueArtworkTransfer());wifiOn=true;autoJob=true;assert(!continueArtworkTransfer());externalPower=true;assert(continueArtworkTransfer());artworkBackground=false;updateRequestQueued=true;assert(continueArtworkTransfer());
 artworkBackground=true;autoJob=false;externalPower=false;updateRequestQueued=true;lastStage=UpdateStage::Available;const auto previousJoins=joins;graphicsTask(nullptr);assert(predicateCalls==2&&lastStage==UpdateStage::Available&&joins==previousJoins&&!status.artworkRepairing);
 // A transient failed SD read is retried even with Wi-Fi off and no charger.
 updateRequestQueued=false;artworkBackground=false;wifiOn=false;status.connected=false;repairRetryAtMs=0;clockUs=180000000;completePack=false;missingImages=1;localRecovery=true;
 const auto offlineJoins=joins,offlinePredicates=predicateCalls;const auto checks=localChecks;
 assert(network_repair_graphics()&&worker&&artworkBackground);graphicsTask(nullptr);
 assert(completePack&&missingImages==0&&localChecks==checks+1&&joins==offlineJoins&&predicateCalls==offlinePredicates&&!wifiOn&&!worker&&lastStage==UpdateStage::Available);
 // Still-missing local artwork stays playable, with controlled retry and no radio.
 completePack=false;missingImages=1;localRecovery=false;clockUs=240000000;
 assert(network_repair_graphics());graphicsTask(nullptr);
 assert(!completePack&&missingImages==1&&joins==offlineJoins&&!wifiOn&&!network_repair_graphics());
 assert(std::strstr(status.artworkDetail,"Cached images retried"));
 Release release;std::memset(release.graphicsSha,'0',64);release.graphicsSha[64]=0;artworkBackground=false;cardOk=false;assert(!preloadGraphics(release)&&!status.artworkRepairing);cardOk=true;httpOpen=false;assert(!preloadGraphics(release)&&!status.artworkRepairing);httpOpen=true;httpComplete=false;assert(!preloadGraphics(release)&&!status.artworkRepairing);httpComplete=true;indexOk=false;assert(!preloadGraphics(release)&&!status.artworkRepairing);indexOk=true;downloadOk=false;assert(!preloadGraphics(release)&&!status.artworkRepairing);downloadOk=true;assert(preloadGraphics(release)&&!status.artworkRepairing&&status.artworkPercent==100);stage(UpdateStage::Failed,"Later firmware download interrupted");assert(!status.artworkRepairing);
 puts("PASS actual artwork worker: distinct charger/SD/Wi-Fi/artifact errors; offline background repair never enables radio, joins, pauses play or overwrites OTA status; guardedprogress,60s cooldown, low-memory cleanup and queued-OTA/Off preemption");
}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'test.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined',str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
