"""Run the actual network radio-mode helpers with a fake Wi-Fi driver."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];source=(root/'runtime/network.cpp').read_text()
def take(name):
 start=source.index(name);begin=source.index('{',start);depth=1;end=begin+1
 while depth:depth+=(source[end]=='{')-(source[end]=='}');end+=1
 return source[start:end]
code='''#include <atomic>
#include <cassert>
#include <cstdio>
constexpr int ESP_OK=0,WIFI_PS_MIN_MODEM=1,WIFI_PS_MAX_MODEM=2;
std::atomic<bool> radioReady{false},idleRadio{false},worker{false};
std::atomic<int> appliedRadioMode{-1};int mode=0,calls=0;bool fail=false;
int esp_wifi_set_ps(int next){++calls;if(fail)return -1;mode=next;return ESP_OK;}
'''+ '\n'.join(take(x)for x in ['void applyRadioPower()', 'void finishWorker()', 'void network_set_idle(bool idle)'])+'''
int main(){network_set_idle(true);assert(!calls);radioReady=true;network_set_idle(false);assert(mode==WIFI_PS_MIN_MODEM);network_set_idle(true);assert(mode==WIFI_PS_MAX_MODEM);int before=calls;network_set_idle(true);assert(calls==before);worker=true;mode=0;network_set_idle(false);assert(!mode&&calls==before);finishWorker();assert(!worker&&mode==WIFI_PS_MIN_MODEM);worker=true;network_set_idle(true);assert(mode==WIFI_PS_MIN_MODEM);finishWorker();assert(mode==WIFI_PS_MAX_MODEM);fail=true;network_set_idle(false);assert(mode==WIFI_PS_MAX_MODEM&&appliedRadioMode==WIFI_PS_MAX_MODEM);fail=false;network_set_idle(false);assert(mode==WIFI_PS_MIN_MODEM);puts("PASS real radio helpers: asleep MAX/awake MIN, no redundant calls, uninitialized guard, OTA worker priority, restore after worker and retry on driver failure");}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'test.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror',str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
