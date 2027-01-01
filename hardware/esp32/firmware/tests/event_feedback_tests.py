"""Run the actual native event-routing functions; raw input stays vibration-free."""
from pathlib import Path
import subprocess,tempfile,re
root=Path(__file__).resolve().parents[1];app=(root/'main/app_main.cpp').read_text();ui=(root/'ui/hearthwild_ui.cpp').read_text()
def function(name):
 start=app.index(name);a=app.index('{',start);depth=1;b=a+1
 while depth:depth+=(app[b]=='{')-(app[b]=='}');b+=1
 return app[start:b]
assert sorted(map(int,re.findall(r'hw_board_vibrate\((\d+)\)',app)))==[70,80,90,100,140,180]
assert 'hooks.touch_feedback=' not in app and 'g.hooks.touch_feedback(' not in ui
assert 'if(!nightRest)hw_board_vibrate(90)' in app
assert 'hw_voice_set_silent_feedback(voiceBoundaryHaptic)' in app
assert 'hw_ui_voice_status(true,voice.message)' not in app and 'Thinking...' not in app
assert 'ioOverlay' not in ui and 'ioTimer' not in ui and '"Saving..."' not in ui
code=r'''
#include "hearthwild_ui.hpp"
#include "audio.hpp"
#include <cassert>
#include <vector>
#include <cstdio>
using namespace hearthwild;
State game{};bool nightRest=false,screenWakeRequested=false,awake=true;unsigned changes=0,audioCount=0;std::vector<unsigned>pulses;
void changed(){++changes;}bool awakeParty(){return awake;}void hw_board_vibrate(unsigned ms){pulses.push_back(ms);}
namespace hearthwild{unsigned char hw_ui_selected_monster(){return 0;}}
namespace hw{void audio_play(Sound,unsigned){++audioCount;}void audio_banter(unsigned,unsigned,PetMood,unsigned){++audioCount;}}
'''+function('void voiceBoundaryHaptic(')+function('void applyEvents(')+function('void cue(')+r'''
int main(){voiceBoundaryHaptic(true);voiceBoundaryHaptic(false);assert((pulses==std::vector<unsigned>{60,80}));nightRest=true;voiceBoundaryHaptic(true);voiceBoundaryHaptic(false);assert(pulses.size()==2);nightRest=false;pulses.clear();game.settings.soundEnabled=1;game.monsterCount=1;game.monsters[0].stage=3;Result r{};r.events=Encounter;applyEvents(r);assert(pulses==std::vector<unsigned>{140}&&audioCount==1&&screenWakeRequested);pulses.clear();awake=false;applyEvents(r);assert(pulses.empty());awake=true;nightRest=true;screenWakeRequested=false;applyEvents(r);assert(pulses.empty()&&!screenWakeRequested);nightRest=false;r.events=Recovered;applyEvents(r);assert(pulses==std::vector<unsigned>{80});pulses.clear();cue(UiCue::Discovery,0);cue(UiCue::Growth,0);cue(UiCue::KitchenDone,0);assert((pulses==std::vector<unsigned>{70,180,70}));pulses.clear();cue(UiCue::Error,0);cue(UiCue::Happy,0);cue(UiCue::BanterHappy,0);assert(pulses.empty());static_assert(unsigned(UiCue::KitchenDone)==20&&unsigned(hw::Sound::KitchenDone)==20,"Shared sound ID");puts("PASS actual session-boundary muted voice haptics and encounter/recovery/discovery/growth/cooking event vibrations, night/awake gates, no raw button/keyboard binding and no Saving overlay");}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-I'+str(root/'core'),'-I'+str(root/'ui'),'-I'+str(root/'runtime'),str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
