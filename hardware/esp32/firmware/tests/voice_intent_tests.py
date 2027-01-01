"""Run actual app target/context/error/release bodies with synthetic game state."""
from pathlib import Path
import subprocess, tempfile
fw=Path(__file__).resolve().parents[1]
source=(fw/'main/app_main.cpp').read_text()
def body(name):
    start=source.index(name);begin=source.index('{',start);end=begin+1;depth=1
    while depth:
        depth+=(source[end]=='{')-(source[end]=='}');end+=1
    return source[start:end]
functions='\n'.join(body(n) for n in ['bool voiceTargetNearby(', 'unsigned char resolveVoiceTarget(', 'const char* voiceContextProblem(', 'void voiceIntentErrorCue(', 'void rejectVoiceIntent(', 'void finishVoiceIntent(', 'bool wakeForVoiceIntent('])
test=r'''
#include "chapter_two.hpp"
#include "audio.hpp"
#include "../board/side_buttons.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <vector>
using namespace hearthwild;
State game;
bool powerOffRequested=false,displayAwake=true,savesEnabled=true,nightRest=false,updating=false,growing=false;
bool voiceHeld=false,voiceUiClearPending=false,voiceHoldHandled=false,voiceErrorPending=false;
char voiceErrorMessage[120]{};std::int64_t voiceFinishDeadline=0;
struct Peer{bool busy=false;bool active(){return busy;}} peer;
Peer* liveLink=nullptr;
struct Trades{bool busy=false;bool pending(){return busy;}} linkTrades;
bool guiAllowed=true,wakeSucceeds=true;unsigned wakes=0;
unsigned buzzes=0,errors=0,finishes=0,uiCalls=0;std::vector<unsigned>durations;
namespace hw{bool network_update_active(){return updating;}void audio_play(Sound s,unsigned){assert(s==Sound::Error);++errors;}}
bool hw_ui_growth_active(){return growing;}
void hw_board_vibrate(unsigned ms){++buzzes;durations.push_back(ms);}
struct VoiceStatus{bool preparing=false;}status;
VoiceStatus hw_voice_status(){return status;}
void hw_voice_finish(){++finishes;}
std::int64_t esp_timer_get_time(){return 123456;}
bool hw_board_gui_lock(unsigned){return guiAllowed;}void hw_board_gui_unlock(){}
void setScreen(bool awake){++wakes;displayAwake=awake&&wakeSucceeds;}
void hw_ui_voice_status(bool,const char*){++uiCalls;}
'''+functions+r'''
void resetIntent(){guiAllowed=wakeSucceeds=true;wakes=0;voiceHeld=voiceUiClearPending=voiceHoldHandled=voiceErrorPending=false;voiceFinishDeadline=0;status={};voiceErrorMessage[0]=0;buzzes=errors=finishes=uiCalls=0;durations.clear();}
int main(){
 game=createGame(19,720);game.settings.setupComplete=1;
 // A valid local stable selection remains intentional. A stale non-party or
 // foreign-base selection in Adventure falls back to the featured party lead.
 auto& copy=game.monsters[1];copy=game.monsters[0];copy.id=copy.lineageId=game.nextMonsterId++;game.lineage[1]={copy.id,0,0,1};game.monsterCount=game.lineageCount=2;++game.ownedSpecies[0];sealState(game);assert(validateState(game));
 assert(resolveVoiceTarget(game,1)==1&&voiceTargetNearby(game,1));
 game.world.y=3;game.world.visited[31]=game.world.revealed[31]=1;sealState(game);assert(resolveVoiceTarget(game,1)==game.party[0]&&resolveVoiceTarget(game,255)==game.party[0]);
 assert(!voiceContextProblem(0));game.chapter.branch=1;game.chapter.residentWorld[1]=1;game.world.y=4;sealState(game);assert(!voiceTargetNearby(game,1)&&resolveVoiceTarget(game,1)==0);
 const State before=game;
 for(unsigned n=0;n<12;++n){
  powerOffRequested=n==0;displayAwake=n!=1;savesEnabled=n!=2;game.settings.setupComplete=n!=3;nightRest=n==4;updating=n==5;liveLink=n==6?&peer:nullptr;peer.busy=n==6;linkTrades.busy=n==7;game.battle.phase=n==8?BattlePhase::Waiting:BattlePhase::None;growing=n==9;game.monsters[0].sleeping=n==10;game.monsters[0].hibernating=n==11;
  assert(voiceContextProblem(0));
 }
 game=before;powerOffRequested=nightRest=updating=growing=peer.busy=linkTrades.busy=false;displayAwake=savesEnabled=true;liveLink=nullptr;assert(!voiceContextProblem(0));
 assert(voiceContextProblem(255));assert(!std::memcmp(&before,&game,sizeof game));
 // Error signalling belongs only to deliberate Talk intents, not raw taps.
 resetIntent();game.settings.soundEnabled=0;const auto silentBefore=game;rejectVoiceIntent("Voice is unavailable.");assert(!std::memcmp(&silentBefore,&game,sizeof game));assert(voiceErrorPending&&!std::strcmp(voiceErrorMessage,"Voice is unavailable.")&&buzzes==1&&durations[0]==100&&errors==0);
 resetIntent();game.settings.soundEnabled=1;const auto audibleBefore=game;rejectVoiceIntent("Finish your battle.");assert(!std::memcmp(&audibleBefore,&game,sizeof game));assert(buzzes==1&&errors==1&&voiceErrorPending);
 // Delayed held polling at the 2s edge never starts a microphone after release.
 for(unsigned ms:{1999u,2000u,2005u}){
  resetIntent();hw::buttons::SideA button;button.press(1000000);assert(button.held(2999000)==hw::buttons::Action::None);const auto action=button.release(1000000ull+ms*1000);
  if(action==hw::buttons::Action::TalkEnd)finishVoiceIntent();
  assert(finishes==0&&!voiceHeld&&!voiceFinishDeadline);
  if(ms<2000)assert(action==hw::buttons::Action::Tap&&!buzzes&&!errors&&!voiceErrorPending);
  else assert(action==hw::buttons::Action::TalkEnd&&buzzes==1&&errors==1&&voiceErrorPending);
  assert(button.release(4000000)==hw::buttons::Action::None&&button.held(4000001)==hw::buttons::Action::None);
 }
 // A normal sleeping display does not swallow a continued Talk hold. A short
 // wake press remains interaction-free, and a delayed wake can recover at2s.
 resetIntent();displayAwake=false;hw::buttons::SideA wakeKey;assert(wakeKey.press(1000000,false)==hw::buttons::Action::Wake);setScreen(true);assert(wakeKey.release(2999000)==hw::buttons::Action::None&&!buzzes&&!errors&&!finishes&&wakes==1);
 resetIntent();displayAwake=false;assert(wakeKey.press(4000000,false)==hw::buttons::Action::Wake);assert(wakeKey.held(6000000)==hw::buttons::Action::TalkStart);voiceHoldHandled=true;assert(wakeForVoiceIntent()&&displayAwake&&wakes==1&&!voiceContextProblem(resolveVoiceTarget(game,0))&&!buzzes&&!errors);voiceHeld=true;assert(wakeKey.release(6100000)==hw::buttons::Action::TalkEnd);finishVoiceIntent();assert(finishes==1&&!buzzes&&!errors);
 resetIntent();displayAwake=false;guiAllowed=false;assert(!wakeForVoiceIntent()&&!displayAwake&&buzzes==1&&errors==1&&voiceErrorPending);
 resetIntent();displayAwake=false;wakeSucceeds=false;assert(!wakeForVoiceIntent()&&!displayAwake&&wakes==1&&buzzes==1&&errors==1&&voiceErrorPending);
 resetIntent();displayAwake=true;assert(wakeForVoiceIntent()&&wakes==0&&!buzzes);nightRest=true;assert(voiceContextProblem(0));nightRest=false;
 // Normal accepted release closes once with no generic button/error vibration.
 resetIntent();voiceHeld=voiceHoldHandled=true;finishVoiceIntent();assert(finishes==1&&!voiceHeld&&voiceFinishDeadline==8123456&&!buzzes&&!errors&&!voiceErrorPending);
 // A release during preparation explains the cancellation, never a fake ready.
 resetIntent();voiceHeld=voiceHoldHandled=status.preparing=true;finishVoiceIntent();assert(finishes==1&&buzzes==1&&errors==1&&voiceErrorPending&&std::strstr(voiceErrorMessage,"before ready"));
 // A previously rejected long hold was already explained; release is silent.
 resetIntent();voiceHoldHandled=true;finishVoiceIntent();assert(!finishes&&!buzzes&&!errors&&!voiceErrorPending);
 puts("PASS actual Talk context/target policy, stale selection fallback, no game mutation, SoundOFF rejection,1999/2000/2005ms missed-poll feedback, no phantom capture or tap buzz, ready/early/rejected release");
}
'''
with tempfile.TemporaryDirectory() as d:
    p=Path(d);(p/'test.cpp').write_text(test)
    subprocess.run(['clang++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-fsanitize=undefined','-fno-sanitize-recover=all','-I'+str(fw/'core'),'-I'+str(fw/'runtime'),str(p/'test.cpp'),str(fw/'core/hearthwild.cpp'),str(fw/'core/chapter_two.cpp'),str(fw/'core/family_archive.cpp'),'-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test')],check=True)
