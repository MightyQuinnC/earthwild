"""Execute the board's real IRQ/read wrappers with a fake LVGL touch driver."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'board/hw_board.cpp').read_text()
def function(name):
 start=s.index(name);a=s.index('{',start);depth=1;b=a+1
 while depth:depth+=(s[b]=='{')-(s[b]=='}');b+=1
 return s[start:b]
code='''
#include <atomic>
#include <cassert>
#include <cstdio>
#include "touch_wake.hpp"
struct Touch{};using esp_lcd_touch_handle_t=Touch*;struct lv_indev_t{int mode=0;};struct lv_indev_data_t{int state;};
constexpr int LV_INDEV_STATE_RELEASED=0,LV_INDEV_STATE_PRESSED=1,LV_INDEV_MODE_EVENT=0,LV_INDEV_MODE_TIMER=1;
std::atomic<bool> screen_awake{false},touchWakePending{false};hw::TouchWakeGate touchWakeGate;
unsigned irqCalls=0,reads=0;bool finger=false;
void priorInterrupt(esp_lcd_touch_handle_t){++irqCalls;}void priorRead(lv_indev_t*,lv_indev_data_t* d){++reads;d->state=finger?1:0;}
auto originalTouchInterrupt=priorInterrupt;auto originalTouchRead=priorRead;
void lv_indev_set_mode(lv_indev_t* i,int m){i->mode=m;}
'''+function('void touchInterrupt(')+function('void touchRead(')+'''
int main(){
 touchInterrupt(nullptr);touchInterrupt(nullptr);assert(touchWakePending.exchange(false)&&!irqCalls&&!reads);
 screen_awake=true;lv_indev_t input;input.mode=LV_INDEV_MODE_TIMER;lv_indev_data_t data;touchWakeGate.arm();finger=true;
 for(unsigned i=0;i<40;++i){touchRead(&input,&data);assert(data.state==LV_INDEV_STATE_RELEASED&&input.mode==LV_INDEV_MODE_TIMER);}
 finger=false;touchRead(&input,&data);assert(!touchWakeGate.waiting&&input.mode==LV_INDEV_MODE_EVENT);
 finger=true;touchInterrupt(nullptr);touchRead(&input,&data);assert(irqCalls==1&&data.state==LV_INDEV_STATE_PRESSED&&!touchWakePending&&input.mode==LV_INDEV_MODE_TIMER);
 // No release IRQ: the armed read timer must still observe lift-off.
 for(unsigned n=0;n<20;++n){touchRead(&input,&data);assert(data.state==LV_INDEV_STATE_PRESSED&&input.mode==LV_INDEV_MODE_TIMER);}
 finger=false;touchRead(&input,&data);assert(data.state==LV_INDEV_STATE_RELEASED&&input.mode==LV_INDEV_MODE_EVENT&&irqCalls==1);
 touchWakeGate.arm();finger=false;touchRead(&input,&data);assert(!touchWakeGate.waiting);finger=true;touchRead(&input,&data);assert(data.state==LV_INDEV_STATE_PRESSED);
 puts("PASS actual board IRQ coalescing, no asleep LVGL work, held wake suppressed until release, next tap delivered, original awake IRQ preserved, no touch read polling while asleep");}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.cpp').write_text(code)
 subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-I'+str(root/'board'),str(p/'test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
