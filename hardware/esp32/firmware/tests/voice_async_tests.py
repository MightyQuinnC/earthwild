"""Drive actual asynchronous mic warmup, cue, capture and decoder completion bodies."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];source=(root/'voice/hw_voice.cpp').read_text()
def take(name):
 start=source.index(name);first=source.index('{',start);depth=1;end=first+1
 while depth:depth+=(source[end]=='{')-(source[end]=='}');end+=1
 return source[start:end]
header=(root/'voice/hw_voice.h').read_text().replace('#pragma once','').replace('#include "esp_err.h"','using esp_err_t=int;')
code=r'''#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>
'''+header+r'''
#define portENTER_CRITICAL(...) ((void)0)
#define portEXIT_CRITICAL(...) ((void)0)
template<class...Args>void fakeLog(Args&&...){}
#define ESP_LOGI(...) fakeLog(__VA_ARGS__)
#define ESP_LOGW(...) fakeLog(__VA_ARGS__)
#define pdMS_TO_TICKS(x) (x)
constexpr int pdTRUE=1;constexpr int64_t kMaximumHoldUs=10000000;constexpr unsigned kTailSamples=16000;
[[maybe_unused]] constexpr const char* TAG="test";int state_lock=0,worker=1;
enum class Request{Idle,Starting,Hold,Finish,Cancel};Request request=Request::Idle;
uint32_t generation=0;bool has_result=false;hw_voice_status_t status{};hw_voice_result_t pending_result{};
void (*silent_feedback)(bool)=nullptr;
enum class Mode{Normal,FinishBefore,CancelBefore,FinishOpen,CancelOpen,FinishWarmup,CancelWarmup,FinishCue,CancelCue,MicFailure,WarmupFailure,StartFailure,ReadFailure,EarlyRecognition,Timeout,CancelRead,StopFailure,StopUnmuteFailure,StartBeepFallback};
Mode mode=Mode::Normal;unsigned notifications=0,codecCalls=0,warmReads=0,heldReads=0,decodes=0,readyCues=0,endCues=0,hapticEnds=0,hapticStarts=0;bool capture=false,requested=false,reserved=false;int64_t now=0;std::vector<std::string> trace;
int16_t storage[160]{};int16_t*pcm=storage;int chunk_samples=160;void*model_data=nullptr;
struct Model{void(*clean)(void*);};void clean(void*){trace.push_back("clean");}const Model model{clean};const Model*multinet=&model;
void xTaskNotifyGive(int){++notifications;}
int64_t esp_timer_get_time(){return now;}
void vTaskDelay(unsigned ticks){now+=ticks*1000;}
void ulTaskNotifyTake(int,unsigned ms){now+=ms*1000;if(mode!=Mode::Timeout)hw_voice_finish();}
void message(char* out,const char* text){std::snprintf(out,120,"%s",text);}
void haptic(bool start){if(start){++hapticStarts;trace.push_back("haptic-start");}else{++hapticEnds;trace.push_back("haptic-end");}}
namespace hw {
struct VoiceFeedbackResult{bool emitted=false,ready=false;};
void audio_request_listening(bool yes){requested=yes;if(yes)reserved=true;}
bool audio_capture_active(){return capture;}bool audio_voice_reserved(){return reserved;}
void audio_release_voice(){assert(!capture&&!requested);reserved=false;trace.push_back("release");}
void audio_set_listening(bool yes){++codecCalls;requested=yes;capture=yes&&mode!=Mode::MicFailure;trace.push_back(yes?"mic-open":"mic-close");if(yes&&mode==Mode::FinishOpen)hw_voice_finish();if(yes&&mode==Mode::CancelOpen)hw_voice_cancel();}
bool audio_read(int16_t*data,size_t samples){assert(capture&&requested);now+=mode==Mode::Timeout?3000000:10000;
 if(request==Request::Starting){++warmReads;trace.push_back("warm");if(mode==Mode::FinishWarmup)hw_voice_finish();if(mode==Mode::CancelWarmup)hw_voice_cancel();if(mode==Mode::WarmupFailure)return false;std::fill(data,data+samples,999);return true;}
 assert(request==Request::Hold);++heldReads;trace.push_back("capture");std::fill(data,data+samples,111);if(mode==Mode::ReadFailure)return false;
 if(heldReads==2&&mode!=Mode::Timeout){if(mode==Mode::CancelRead)hw_voice_cancel();else hw_voice_finish();}return true;
}
VoiceFeedbackResult audio_voice_feedback(bool start,uint32_t token,bool(*valid)(uint32_t),void(*silent)(bool)){
 assert(reserved&&valid(token));if(start){assert(capture&&requested&&warmReads==3&&request==Request::Starting&&!status.listening);trace.push_back("ready-cue");if(mode==Mode::FinishCue){hw_voice_finish();return{};}if(mode==Mode::CancelCue){hw_voice_cancel();return{};}if(mode==Mode::StartFailure)return{};if(mode==Mode::StartBeepFallback){assert(silent);silent(true);}++readyCues;return{true,true};}
 assert(!capture&&!requested&&request==Request::Finish&&!status.listening);trace.push_back("end-cue");++endCues;if(mode==Mode::StopFailure)return{};if(mode==Mode::StopUnmuteFailure)return{true,false};return{true,true};
}}
'''+take('Request current(')+r'''
bool detect(hw_voice_result_t& result){++decodes;if(pcm[0]==111){trace.push_back("decode-capture");if(mode!=Mode::EarlyRecognition)return false;}else{assert(pcm[0]==0);trace.push_back("decode-tail");assert(!capture&&endCues==1);}
 result.recognized=true;result.intent_id=HW_VOICE_HUNGRY;result.confidence=.9f;message(result.message,"A pet phrase was recognized offline.");return true;}
'''+ '\n'.join(take(x)for x in ['bool starting_current(', 'bool finishing_current(', 'void (*feedback_hook()', 'void worker_finish(', 'void run_session(', 'void service_request()', 'extern "C" void hw_voice_set_silent_feedback(', 'extern "C" bool hw_voice_start(', 'extern "C" void hw_voice_finish(', 'extern "C" void hw_voice_cancel(', 'extern "C" bool hw_voice_quiescent(', 'extern "C" bool hw_voice_poll(', 'extern "C" hw_voice_status_t hw_voice_status('])+r'''
size_t at(const char* text){const auto it=std::find(trace.begin(),trace.end(),text);assert(it!=trace.end());return static_cast<size_t>(it-trace.begin());}
void run(Mode next,unsigned id){mode=next;warmReads=heldReads=decodes=readyCues=endCues=hapticEnds=hapticStarts=0;trace.clear();now=0;const auto calls=codecCalls;
 assert(hw_voice_start(id)&&request==Request::Starting&&status.preparing&&!status.listening&&!hw_voice_quiescent()&&codecCalls==calls&&status.message[0]==0);
 assert(!hw_voice_start(id+10000)&&codecCalls==calls);
 if(mode==Mode::FinishBefore)hw_voice_finish();if(mode==Mode::CancelBefore)hw_voice_cancel();assert(codecCalls==calls);service_request();
 assert(hw_voice_quiescent()&&!capture&&!requested&&!reserved&&request==Request::Idle&&!status.preparing&&!status.listening&&!status.finishing);
 assert(!hw_voice_start(id+20000)&&request==Request::Idle&&has_result);hw_voice_result_t result{};assert(hw_voice_poll(&result)&&result.session_id==id&&!hw_voice_poll(&result));assert(!hw_voice_poll(nullptr));
 const auto cues=readyCues+endCues;hw_voice_finish();service_request();assert(cues==readyCues+endCues&&!hw_voice_poll(&result));
 const bool prepared=mode==Mode::Normal||mode==Mode::ReadFailure||mode==Mode::EarlyRecognition||mode==Mode::Timeout||mode==Mode::CancelRead||mode==Mode::StopFailure||mode==Mode::StopUnmuteFailure||mode==Mode::StartBeepFallback;
 if(prepared){assert(warmReads==3&&readyCues==1&&heldReads>=1&&at("ready-cue")<at("capture"));if(mode==Mode::CancelRead){assert(result.canceled&&!result.recognized&&endCues==0);}else{assert(endCues==1&&at("mic-close")<at("end-cue")&&at("end-cue")<at("release"));if(mode==Mode::ReadFailure){assert(!result.recognized&&std::strstr(result.message,"read"));}else if(mode==Mode::Timeout){assert(!result.recognized&&!result.canceled); }else{assert(result.recognized&&result.intent_id==HW_VOICE_HUNGRY);if(mode!=Mode::EarlyRecognition&&mode!=Mode::Timeout)assert(at("end-cue")<at("decode-tail"));}}if(mode==Mode::StopFailure)assert(hapticEnds==1);else assert(!hapticEnds);if(mode==Mode::StartBeepFallback)assert(hapticStarts==1);else assert(!hapticStarts);}
 else{assert(!heldReads&&!readyCues&&!endCues&&!decodes&&!result.recognized);if(mode==Mode::MicFailure||mode==Mode::WarmupFailure||mode==Mode::StartFailure)assert(!result.canceled&&std::strstr(result.message,"microphone"));else assert(result.canceled);}
}
int main(){status.initialized=status.available=true;hw_voice_set_silent_feedback(haptic);assert(hw_voice_quiescent()&&!hw_voice_start(0));for(unsigned i=0;i<1000;++i)run(static_cast<Mode>(i%19),i+1);status.available=false;assert(!hw_voice_start(2000)&&hw_voice_quiescent());
 puts("PASS 1000 actual async voice lifecycles: warmup before cue, first speech retained, ready/start admission, release/cancel before open/warmup/cue/read, end after capture close and before decoder tail, one result/cue, timeout and late release, codec failures and stop-cue fallback preserves recognition");}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'test.cpp').write_text(code);subprocess.run(['clang++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-fsanitize=undefined',str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)

# Execute the application's real admission, mailbox and care-reply blocks too:
# worker rejection must never replace the owner of an accepted finishing reply.
app=(root/'main/app_main.cpp').read_text()
def app_body(name):
 start=app.index(name);first=app.index('{',start);depth=1;end=first+1
 while depth:depth+=(app[end]=='{')-(app[end]=='}');end+=1
 return app[start:end]
admission=app_body('bool beginVoiceSession(')
mailbox=app_body('while(hw_voice_poll(&received))')
reply=app_body('if(hasPendingVoiceReply&&hw_board_gui_lock(100))')
app_code=r'''#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>
'''+header+r'''
template<class...Args>void fakeLog(Args&&...){}
#define ESP_LOGI(...) fakeLog(__VA_ARGS__)
constexpr const char* TAG="test";
std::uint32_t voiceSession=10;unsigned char voiceMonster=1;
bool voiceHeld=false,voiceUiClearPending=false,hasPendingVoiceReply=false,allowGui=true,workerAccept=false,queuedResult=false;std::int64_t voiceFinishDeadline=0;
hw_voice_result_t pendingVoiceReply{},incoming{};unsigned startCalls=0,lastCandidate=0,care[3]{},banter=0,reactions=0;
extern "C" bool hw_voice_start(std::uint32_t id){++startCalls;lastCandidate=id;return workerAccept;}
extern "C" bool hw_voice_poll(hw_voice_result_t*out){if(!queuedResult)return false;*out=incoming;queuedResult=false;return true;}
struct Monster{unsigned species=0,stage=2;};struct Game{unsigned monsterCount=3;Monster monsters[3]{};}game;
namespace hw{enum class PetMood:unsigned char{Happy};struct PetReply{PetMood mood=PetMood::Happy;unsigned variation=0;};void audio_banter(unsigned,unsigned,PetMood,unsigned){++banter;}}
struct Conversation{hw::PetReply ask(const Monster&,unsigned,std::uint64_t){return{};}}petConversation;
std::uint64_t actualElapsed(){return 0;}struct Care{unsigned talking=0,affection=0;};Care careMeters(const Monster&){return{};}
enum class ActionKind{TalkCare};struct Action{ActionKind kind;unsigned target;};bool dispatch(Action a){assert(a.kind==ActionKind::TalkCare);++care[a.target];return true;}
enum class UiPetExpression:unsigned char{Happy};void voiceIntentErrorCue(){}
void hw_ui_voice_status(bool,const char*){}void hw_ui_talk_progress(unsigned,unsigned,unsigned){}void hw_ui_pet_reaction(UiPetExpression,unsigned target){assert(target==voiceMonster);++reactions;}
bool hw_board_gui_lock(unsigned){return allowGui;}void hw_board_gui_unlock(){}
'''+admission+'\nvoid processVoiceReplies(){hw_voice_result_t received{};'+mailbox+reply+r'''}
int main(){
 // Rejected worker admission is transactional, including the selected monster.
 assert(!beginVoiceSession(2)&&voiceSession==10&&voiceMonster==1&&!voiceHeld&&!hasPendingVoiceReply&&startCalls==1&&lastCandidate==11);
 workerAccept=true;voiceHeld=true;assert(!beginVoiceSession(2)&&startCalls==1&&voiceSession==10&&voiceMonster==1);voiceHeld=false;
 // An accepted session is finishing when a rapid second press arrives. Its
 // pending mailbox result and care must still be applied to the first monster.
 voiceFinishDeadline=500;incoming.session_id=10;incoming.recognized=true;incoming.intent_id=HW_VOICE_HUNGRY;queuedResult=true;
 assert(!beginVoiceSession(2)&&startCalls==1&&voiceFinishDeadline==500&&voiceMonster==1&&queuedResult);
 allowGui=false;processVoiceReplies();assert(hasPendingVoiceReply&&pendingVoiceReply.session_id==10&&voiceFinishDeadline==0&&care[1]==0);
 assert(!beginVoiceSession(2)&&startCalls==1&&hasPendingVoiceReply&&voiceSession==10&&voiceMonster==1);
 allowGui=true;processVoiceReplies();assert(!hasPendingVoiceReply&&care[1]==1&&care[2]==0&&banter==1&&reactions==1);
 assert(beginVoiceSession(2)&&voiceSession==11&&voiceMonster==2&&voiceHeld&&lastCandidate==11);
 const auto acceptedCalls=startCalls;assert(!beginVoiceSession(1)&&voiceSession==11&&voiceMonster==2&&startCalls==acceptedCalls);
 // Old replies cannot affect a newly accepted session or its selected monster.
 incoming.session_id=10;queuedResult=true;processVoiceReplies();assert(care[1]==1&&care[2]==0&&voiceHeld);
 voiceHeld=false;voiceSession=std::numeric_limits<std::uint32_t>::max();assert(beginVoiceSession(0)&&voiceSession==1&&lastCandidate==1&&voiceMonster==0);
 puts("PASS actual app voice admission/mailbox/care blocks: rejected bounce preserves prior session, monster and reply; delayed UI care applied once; stale result ignored; wrapped IDs stay nonzero");
}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'app.cpp').write_text(app_code);subprocess.run(['clang++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-fsanitize=undefined',str(p/'app.cpp'),'-o',str(p/'app')],check=True);subprocess.run([str(p/'app')],check=True)
