"""Actual deferred marker: GUI-called network_tick must never write NVS."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];s=(root/'runtime/network.cpp').read_text()
def take(name):
 a=s.index(name);b=s.index('{',a);d=1;c=b+1
 while d:d+=(s[c]=='{')-(s[c]=='}');c+=1
 return s[a:c]
assert 'nvs_' not in take('void network_tick(')
code=r'''
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstdio>
#define ESP_LOGW(...) ((void)0)
constexpr int ESP_OK=0,NVS_READWRITE=1;
constexpr std::uint64_t noCheckMarker=~std::uint64_t(0);
std::atomic<std::uint64_t> pendingCheckMarker{noCheckMarker},attemptedCheckMarker{noCheckMarker},checkMarkerRetryAt{0};
using nvs_handle_t=int;
bool worker=false,failOpen=false,failWrite=false,failCommit=false,replaceDuringCommit=false;unsigned opens=0,closes=0,commits=0;std::uint64_t clockUs=0,persisted=11,staged=0;
std::uint64_t esp_timer_get_time(){return clockUs;}
bool claimWorker(){if(worker)return false;worker=true;return true;}
void finishWorker(){worker=false;}
int nvs_open(const char*,int,int* h){++opens;if(failOpen)return -1;*h=1;return ESP_OK;}
int nvs_set_u64(int,const char*,std::uint64_t value){staged=value;return failWrite?-1:ESP_OK;}
int nvs_commit(int){++commits;if(replaceDuringCommit){pendingCheckMarker=34;checkMarkerRetryAt=0;}if(failCommit)return -1;persisted=staged;return ESP_OK;}
void nvs_close(int){++closes;}
'''+take('void persistCompletedCheck()')+r'''
int main(){
 persistCompletedCheck();assert(!opens);pendingCheckMarker=12;worker=true;persistCompletedCheck();assert(!opens);worker=false;
 failOpen=true;persistCompletedCheck();assert(persisted==11&&pendingCheckMarker==12&&attemptedCheckMarker==12&&!worker&&checkMarkerRetryAt==60000);const auto before=opens;persistCompletedCheck();assert(opens==before);
 failOpen=false;clockUs=60000000;failWrite=true;persistCompletedCheck();assert(persisted==11&&pendingCheckMarker==12&&closes==1&&!commits);
 failWrite=false;clockUs=120000000;failCommit=true;persistCompletedCheck();assert(persisted==11&&pendingCheckMarker==12&&closes==2);
 failCommit=false;clockUs=180000000;persistCompletedCheck();assert(persisted==12&&pendingCheckMarker==noCheckMarker&&!worker);
 pendingCheckMarker=20;persistCompletedCheck();assert(persisted==20&&pendingCheckMarker==noCheckMarker);
 pendingCheckMarker=33;replaceDuringCommit=true;persistCompletedCheck();assert(persisted==33&&pendingCheckMarker==34&&attemptedCheckMarker==33);replaceDuringCommit=false;persistCompletedCheck();assert(persisted==34&&pendingCheckMarker==noCheckMarker);
 puts("PASS deferred night marker: no GUI NVS; busy deferral, open/write/commit failure keeps prior marker,60s retry, disconnect retains completed fact and new slot survives older commit");
}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'t.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined',str(p/'t.cpp'),'-o',str(p/'t')],check=True);subprocess.run([str(p/'t')],check=True)
