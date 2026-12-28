"""Execute actual board pulse scheduling with fake time, GPIO and one-shot timer."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];s=(root/'board/hw_board.cpp').read_text()
def function(name):
 start=s.index(name);a=s.index('{',start);depth=1;b=a+1
 while depth:depth+=(s[b]=='{')-(s[b]=='}');b+=1
 return s[start:b]
code=r'''
#include <atomic>
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#define CONFIG_HEARTHWILD_BOARD_WATCH_206 1
using esp_err_t=int;constexpr int ESP_OK=0,ESP_ERR_INVALID_STATE=1,ESP_ERR_TIMEOUT=2,pdTRUE=1,MOTOR_PIN=18;
int64_t now=0,scheduled=0;int pin=0;bool locked=false,failTimer=false;int motor_mutex=1,motor_timer=1;bool initialized=true,motor_ready=true;std::atomic<int64_t> motor_until{0};
int pdMS_TO_TICKS(int v){return v;}int xSemaphoreTake(int,int){if(locked)return 0;locked=true;return pdTRUE;}void xSemaphoreGive(int){locked=false;}
int64_t esp_timer_get_time(){return now;}int gpio_set_level(int,int v){pin=v;return ESP_OK;}int esp_timer_stop(int){scheduled=0;return ESP_OK;}int esp_timer_start_once(int,int64_t us){if(failTimer)return ESP_ERR_INVALID_STATE;scheduled=us;return ESP_OK;}
'''+function('void motorExpire(')+function('extern "C" esp_err_t hw_board_vibrate(')+r'''
int main(){
 assert(hw_board_vibrate(25)==ESP_OK&&pin==1&&scheduled==25000&&motor_until==25000);
 now=10000;motorExpire(nullptr);assert(pin==1&&scheduled==15000);now=25000;motorExpire(nullptr);assert(!pin&&motor_until==0);
 now=50000;hw_board_vibrate(25);now=60000;hw_board_vibrate(25);now=75000;motorExpire(nullptr);assert(pin==1&&scheduled==10000);now=85000;motorExpire(nullptr);assert(!pin);
 hw_board_vibrate(25);assert(pin);assert(hw_board_vibrate(0)==ESP_OK&&!pin&&!scheduled&&motor_until==0);
 hw_board_vibrate(1000);assert(pin&&scheduled==200000);locked=true;now+=210000;motorExpire(nullptr);assert(pin&&scheduled==1000);locked=false;motorExpire(nullptr);assert(!pin);
 failTimer=true;assert(hw_board_vibrate(25)!=ESP_OK&&!pin&&motor_until==0);failTimer=false;motor_ready=false;assert(hw_board_vibrate(25)==ESP_ERR_INVALID_STATE);
 puts("PASS actual haptic driver: immediate GPIO, exact25ms one-shot independent of polling, overlapping deadline/stale callback, bounded nonblocking retry, sleep/off cancellation,200ms safety cap and fail-off");}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror',str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
