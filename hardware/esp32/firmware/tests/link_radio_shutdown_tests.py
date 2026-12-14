"""Run the actual NimBLE shutdown helper with fake host/controller I/O."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[1];s=(root/'nearby/hw_nearby.cpp').read_text()
def take(name):
 start=s.index(name);begin=s.index('{',start);end=begin+1;depth=1
 while depth:depth+=(s[end]=='{')-(s[end]=='}');end+=1
 return s[start:end]
code=r'''
#include <atomic>
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
#define ESP_LOGI(...) ((void)0)
#define ESP_LOGW(...) ((void)0)
#define pdMS_TO_TICKS(x) (x)
constexpr int ESP_OK=0,portMAX_DELAY=999;
std::atomic<bool> initialized{false},closing{false},synchronized{false};
std::atomic<unsigned>controlPosters{0};bool hostStopped=false,calloutReady=false;
int cycle=1,hostExited=2;void*hostTaskHandle=nullptr;bool failStop=false,failDeinit=false;
unsigned stops=0,deinits=0,waits=0;std::vector<std::string>trace;
void vTaskDelay(int){controlPosters=0;}
void ble_npl_callout_stop(int*){trace.push_back("scan-stop");}
int nimble_port_stop(){++stops;trace.push_back("host-stop");return failStop?-1:0;}
void xSemaphoreTake(int h,int){assert(h==hostExited);++waits;trace.push_back("host-exited");}
void ble_npl_callout_deinit(int*){assert(hostStopped);trace.push_back("callout-deinit");}
int nimble_port_deinit(){assert(hostStopped);++deinits;trace.push_back("controller-deinit");return failDeinit?-1:0;}
'''+take('bool stopStack()')+r'''
void running(){initialized=true;closing=false;synchronized=true;hostStopped=false;calloutReady=true;controlPosters=0;trace.clear();}
int main(){assert(stopStack()&&!stops&&!deinits);running();controlPosters=1;assert(stopStack()&&!initialized&&!closing&&!synchronized&&stops==1&&deinits==1&&waits==1);assert(trace==std::vector<std::string>({"scan-stop","host-stop","host-exited","callout-deinit","controller-deinit"}));assert(stopStack()&&deinits==1);
 running();failStop=true;assert(!stopStack()&&initialized&&closing&&!hostStopped&&deinits==1);failStop=false;assert(stopStack()&&!initialized);
 running();failDeinit=true;const auto priorStops=stops;assert(!stopStack()&&initialized&&closing&&hostStopped&&!calloutReady);failDeinit=false;assert(stopStack()&&!initialized&&stops==priorStops+1);puts("PASS actual Link radio shutdown order: quiesce posts/scans, stop host, wait exit, free callout, deinitialize controller; idempotence, host-stop retry and deinit retry without stopping an exited host");}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'test.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror',str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
