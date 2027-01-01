"""Execute the actual app's short side-button dispatcher against a fake board."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / 'main/app_main.cpp').read_text()
marker = '} else if(input.type==HW_BOARD_PWR_SHORT||input.type==HW_BOARD_A_TAP)'
start = source.index(marker) + len('} else ')
opening = source.index('{', start)
depth, end = 1, opening + 1
while depth:
    depth += (source[end] == '{') - (source[end] == '}')
    end += 1
dispatcher = source[start:end]

program = r'''
#include <cassert>
#include <cstdio>
enum { HW_BOARD_PWR_SHORT, HW_BOARD_A_TAP, HW_BOARD_OTHER };
bool displayAwake=true, allowLock=true, heldLock=false;
unsigned lockAttempts=0, unlocks=0, wakes=0, actionA=0, actionB=0;
bool hw_board_gui_lock(unsigned timeout) {
  assert(timeout==200 && !heldLock); ++lockAttempts;
  if(!allowLock){return false;} heldLock=true; return true;
}
void hw_board_gui_unlock(){assert(heldLock);heldLock=false;++unlocks;}
void setScreen(bool awake){assert(heldLock && awake);displayAwake=awake;++wakes;}
bool hw_ui_side_button(bool a){assert(heldLock && displayAwake);if(a){++actionA;}else{++actionB;}return true;}
void handle(int type){struct {int type;} input{type};
''' + dispatcher + r'''
}
int main(){
 handle(HW_BOARD_A_TAP);assert(actionA==1 && !actionB && !wakes);
 handle(HW_BOARD_PWR_SHORT);assert(actionA==1 && actionB==1 && !wakes);
 displayAwake=false;handle(HW_BOARD_A_TAP);assert(displayAwake && wakes==1 && actionA==1 && actionB==1);
 displayAwake=false;handle(HW_BOARD_PWR_SHORT);assert(displayAwake && wakes==2 && actionA==1 && actionB==1);
 const auto beforeLocks=lockAttempts,beforeUnlocks=unlocks;
 handle(HW_BOARD_OTHER);assert(lockAttempts==beforeLocks && unlocks==beforeUnlocks);
 allowLock=false;handle(HW_BOARD_A_TAP);handle(HW_BOARD_PWR_SHORT);
 assert(!heldLock && unlocks==beforeUnlocks && actionA==1 && actionB==1);
 displayAwake=false;handle(HW_BOARD_A_TAP);handle(HW_BOARD_PWR_SHORT);
 assert(!displayAwake && wakes==2 && !heldLock && unlocks==beforeUnlocks);
 allowLock=true;
 for(unsigned i=0;i<10000;++i){handle(i&1?HW_BOARD_A_TAP:HW_BOARD_PWR_SHORT);}
 assert(wakes==3 && actionA+actionB==10001 && !heldLock && unlocks==10004);
 puts("PASS production short-button dispatcher: awake A/B, wake consumes either key, GUI-lock failure is harmless, no action outside lock, 10000 repeated events");
}
'''
with tempfile.TemporaryDirectory(prefix='earthwild-side-buttons-') as temporary:
    path = Path(temporary)
    (path / 'test.cpp').write_text(program)
    subprocess.run(['clang++', '-std=c++17', '-Wall', '-Wextra', '-Werror',
                    '-fsanitize=undefined', str(path / 'test.cpp'), '-o', str(path / 'test')], check=True)
    subprocess.run([str(path / 'test')], check=True)
