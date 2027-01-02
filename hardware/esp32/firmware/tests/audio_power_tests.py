"""Exercise actual audio lifecycle/worker bodies against fake codec + RTOS I/O.
The full ESP-IDF build checks hardware types; this host harness drives the same
functions through repeated playback, recording, cancellation and failure paths.
"""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
source=(root/'runtime/audio.cpp').read_text()
def function(name):
    start=source.index(name);begin=source.index('{',start);depth=1;end=begin+1
    while depth:
        depth+=(source[end]=='{')-(source[end]=='}');end+=1
    return source[start:end]
functions='\n'.join(function(n)for n in ['bool combatSound(', 'esp_codec_dev_sample_info_t audioFormat()', 'bool openOutput(', 'void closeOutput()', 'bool voiceSilence()', 'void finishEffect()', 'bool voiceInputMute(', 'bool voiceOutputMute(', 'VoiceFeedbackResult audio_voice_feedback(', 'void audio_release_voice()', 'bool audio_voice_reserved()', 'void playBanter(', 'void playTitle()', 'void playKitchenDing()', 'void task(void*)', 'void audio_set_listening(bool yes)', 'void audio_enable(bool yes)', 'void audio_play(', 'void audio_banter(', 'void audio_stop()', 'void audio_request_listening(bool yes)'])
harness=r'''
#include "audio.hpp"
#include "monster_banter.hpp"
#include "title_song.hpp"
#include "kitchen_ding.hpp"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <vector>
#include <string>
#include <algorithm>
#define CONFIG_HEARTHWILD_BOARD_WATCH_206 1
#define ESP_LOGW(...) ((void)0)
constexpr int ESP_CODEC_DEV_OK=0,portMAX_DELAY=0,pdTRUE=1;
#define pdMS_TO_TICKS(x) (x)
struct esp_codec_dev_sample_info_t{int bits_per_sample,channel,sample_rate,mclk_multiple;};
namespace hw {int boosts=0;struct PowerBoost{PowerBoost(){++boosts;}~PowerBoost(){--boosts;}};}
namespace hw {
int codec=1,microphone=2,queue=1,captureMutex=1,mutexDepth=0;
bool outputOpen=false,initialized=true,failInput=false,failOutput=false;std::atomic<bool>rxEnabled{false};
std::atomic<bool>enabled{true},listening{false},captureRequested{false},voiceReserved{false};
std::atomic<unsigned>generation{0};unsigned currentGeneration=0;short lastOutputSample=0;
bool cancelOnVoice=false,cancelOnLock=false,cancelOnOpen=false;
bool playing=false;bool driverOut=false,driverIn=false;unsigned reads=0;
std::vector<std::string>trace;std::vector<short>written;
struct audio_codec_if_t{int(*mute)(const audio_codec_if_t*,bool);int(*mute_mic)(const audio_codec_if_t*,bool);};
bool inputMuted=false,failMicMute=false,failMicUnmute=false,failDacMute=false,feedbackValid=true,cancelFeedbackWrite=false,failVoiceWrite=false;
unsigned feedbackDelay=0;bool cancelHaptic=false;std::vector<bool> haptics;
int checkedMic(const audio_codec_if_t*,bool mute){trace.push_back(mute?"mic-mute":"mic-unmute");if(mute?failMicMute:failMicUnmute)return -1;inputMuted=mute;return 0;}
int checkedDac(const audio_codec_if_t*,bool mute){trace.push_back(mute?"dac-mute":"dac-unmute");return failDacMute?-1:0;}
const audio_codec_if_t inChip{nullptr,checkedMic},outChip{checkedDac,nullptr};
const audio_codec_if_t* microphoneChip=&inChip;const audio_codec_if_t* chipIf=&outChip;
constexpr auto& toneTable=pcm::sine;
bool validFeedback(std::uint32_t token){return token==42&&feedbackValid;}
void silentFeedback(bool start){haptics.push_back(start);trace.push_back(start?"haptic-start":"haptic-end");if(cancelHaptic)feedbackValid=false;}
void vTaskDelay(unsigned ms){feedbackDelay+=ms;}

struct Cue{Sound sound;unsigned species=0,stage=2;PetMood mood=PetMood::Happy;unsigned variation=0;unsigned generation=0;};
Cue queued{Sound::Hit};struct Stop{};
int xQueueReceive(int,Cue*out,int){if(reads++)throw Stop{};*out=queued;return pdTRUE;}
unsigned resets=0,overwrites=0;void xQueueReset(int){++resets;}
void xQueueOverwrite(int,const Cue* cue){queued=*cue;++overwrites;}
unsigned uxQueueMessagesWaiting(int){return 0;}
void xSemaphoreTake(int,int){assert(!mutexDepth);++mutexDepth;if(cancelOnLock){cancelOnLock=false;++generation;}}
void xSemaphoreGive(int){assert(mutexDepth==1);--mutexDepth;}
int esp_codec_dev_open(int id,esp_codec_dev_sample_info_t*f){assert(f->sample_rate==16000);trace.push_back(id==1?"out+":"in+");if(id==1){driverOut=true;if(cancelOnOpen){cancelOnOpen=false;++generation;}if(failOutput)return -1;}else{assert(driverOut);driverIn=true;if(failInput)return -1;}return 0;}
int esp_codec_dev_close(int id){trace.push_back(id==1?"out-":"in-");if(id==1){assert(!driverIn);driverOut=false;}else driverIn=false;return 0;}
int esp_codec_dev_set_out_mute(int,bool muted){trace.push_back(muted?"mute":"unmute");assert(driverOut);return 0;}
int esp_codec_dev_write(int,const short* pcm,unsigned bytes){assert(driverOut&&(!driverIn||inputMuted));if(failVoiceWrite)return -1;trace.push_back("write");written.insert(written.end(),pcm,pcm+bytes/2);if(cancelFeedbackWrite){feedbackValid=false;cancelFeedbackWrite=false;}if(cancelOnVoice&&std::any_of(pcm,pcm+bytes/2,[](short v){return v!=0;})){cancelOnVoice=false;++generation;}return 0;}
struct Note{float hz;unsigned ms;float volume;};std::vector<Note> notes;
void note(float hz,unsigned ms,float volume=2200){assert(driverOut&&!driverIn&&boosts);notes.push_back({hz,ms,volume});}
void impact(unsigned,bool){assert(driverOut&&!driverIn&&boosts);}
'''+functions+r'''
}
int main(){using namespace hw;
queued.sound=Sound::Banter;
for(unsigned n=0;n<6;++n){reads=0;queued.generation=generation.load();try{task(nullptr);}catch(Stop&){}assert(!playing&&!driverOut&&!driverIn&&!outputOpen&&!mutexDepth&&!boosts);audio_set_listening(true);assert(listening&&rxEnabled&&driverOut&&driverIn&&outputOpen);audio_set_listening(true);audio_set_listening(false);assert(!listening&&!rxEnabled&&!driverIn&&!driverOut&&!outputOpen&&!mutexDepth);audio_set_listening(false);audio_release_voice();assert(!audio_voice_reserved());}
assert(written.size()>3360);for(unsigned i=0;i<1680;++i)assert(written[i]==0&&written[written.size()-1-i]==0);
notes.clear();queued.sound=Sound::Blocked;reads=0;queued.generation=generation.load();try{task(nullptr);}catch(Stop&){}assert(notes.size()==3&&notes[0].hz==330&&notes[0].ms==110&&notes[1].hz==0&&notes[1].ms==35&&notes[1].volume==0&&notes[2].hz==196&&notes[2].ms==180&&!playing&&!driverOut&&!outputOpen&&!mutexDepth&&!boosts);
notes.clear();queued.sound=Sound::Growth;reads=0;queued.generation=generation.load();try{task(nullptr);}catch(Stop&){}assert(notes.size()==3);assert(notes[0].hz==880&&notes[0].ms==90&&notes[0].volume==1700);assert(notes[1].hz==0&&notes[1].ms==70&&notes[1].volume==0);assert(notes[2].hz==880&&notes[2].ms==90&&notes[2].volume==1700);
written.clear();queued.sound=Sound::Banter;assert(openOutput(true));currentGeneration=generation;cancelOnVoice=true;playBanter(queued);closeOutput();assert(!cancelOnVoice&&written.size()<6000);for(unsigned i=0;i<1680;++i)assert(written[written.size()-1-i]==0);
written.clear();queued.sound=Sound::Title;reads=0;queued.generation=generation.load();try{task(nullptr);}catch(Stop&){}assert(written.size()>TitleSong{}.samples()&&!driverOut&&!playing&&!mutexDepth&&!boosts);for(unsigned i=0;i<1680;++i)assert(written[i]==0&&written[written.size()-1-i]==0);
written.clear();assert(openOutput(true));currentGeneration=generation;cancelOnVoice=true;playTitle();closeOutput();assert(!cancelOnVoice&&written.size()<6000);for(unsigned i=0;i<1680;++i)assert(written[written.size()-1-i]==0);
written.clear();queued.sound=Sound::KitchenDone;reads=0;queued.generation=generation.load();try{task(nullptr);}catch(Stop&){}assert(written.size()>KitchenDing{}.samples()&&!driverOut&&!playing&&!mutexDepth&&!boosts);for(unsigned i=0;i<1680;++i)assert(written[i]==0&&written[written.size()-1-i]==0);
written.clear();assert(openOutput(true));currentGeneration=generation;cancelOnVoice=true;playKitchenDing();closeOutput();assert(!cancelOnVoice&&written.size()<6000);for(unsigned i=0;i<1680;++i)assert(written[written.size()-1-i]==0);
failOutput=true;assert(!openOutput()&&!driverOut&&!outputOpen);failOutput=false;failInput=true;audio_set_listening(true);assert(!listening&&!rxEnabled&&!captureRequested&&!driverOut&&!outputOpen);failInput=false;audio_set_listening(true);assert(listening&&driverIn);audio_set_listening(false);audio_release_voice();
// Stopping after dequeue, during the mutex wait or while opening must never
// resurrect an old phrase. No samples from that old cue may reach the DAC.
written.clear();assert(openOutput());lastOutputSample=1234;finishEffect();closeOutput();assert(written.size()==128+1680&&written[0]<1234&&written[0]>1200&&written[127]==0&&written.back()==0);
written.clear();queued.sound=Sound::Banter;queued.generation=generation.load();audio_stop();reads=0;try{task(nullptr);}catch(Stop&){}assert(written.empty()&&!driverOut&&!mutexDepth);
for(unsigned stage=0;stage<2;++stage){written.clear();queued.generation=generation.load();reads=0;if(stage)cancelOnOpen=true;else cancelOnLock=true;try{task(nullptr);}catch(Stop&){}assert(written.empty()&&!driverOut&&!mutexDepth&&!playing);}
const auto old=generation.load();audio_enable(false);audio_enable(true);assert(generation.load()>old);
audio_play(Sound::Discovery);audio_play(Sound::Growth);assert(queued.sound==Sound::Growth&&overwrites>=2&&queued.generation==generation.load());
// Session cues use checked hardware mute, complete DMA frames and an
// exclusive reservation through release. Ordinary SFX cannot overlap.
audio_set_listening(true);written.clear();trace.clear();inputMuted=false;
auto ready=audio_voice_feedback(true,42,validFeedback,silentFeedback);assert(ready.emitted&&ready.ready&&!inputMuted&&driverIn&&voiceReserved&&written.size()==3360);
assert(trace.front()=="mic-mute"&&trace.back()=="mic-unmute");unsigned peak=0,active=0;for(unsigned i=0;i<1920;++i){peak=std::max(peak,unsigned(std::abs(int(written[i]))));active+=written[i]!=0;}assert(peak>=5900&&peak<=6000&&active>1750);long sum=0;unsigned positive=0,negative=0;for(unsigned i=0;i<1920;++i){sum+=written[i];positive+=written[i]>0;negative+=written[i]<0;}assert(positive>850&&negative>850&&std::abs(sum)<1920*30);unsigned startCrossings=0;for(unsigned i=1;i<1920;++i)startCrossings+=written[i-1]<=0&&written[i]>0;assert(startCrossings>=143&&startCrossings<=145);std::printf("PASS ready PCM:120ms, peak%u, positive%u/negative%u, DCsum%ld, cycles%u\n",peak,positive,negative,sum,startCrossings);for(unsigned i=1920;i<written.size();++i)assert(written[i]==0);assert(std::any_of(written.begin(),written.begin()+1920,[](short sample){return sample!=0;}));
const auto previousOverwrites=overwrites;audio_banter(0,3,PetMood::Happy,0);audio_play(Sound::Happy);assert(overwrites==previousOverwrites);
audio_request_listening(false);const auto beforeClosed=written.size();assert(!audio_voice_feedback(false,42,validFeedback,silentFeedback).emitted&&written.size()==beforeClosed);audio_set_listening(false);written.clear();trace.clear();
auto ended=audio_voice_feedback(false,42,validFeedback,silentFeedback);assert(ended.emitted&&ended.ready&&!driverIn&&!driverOut&&written.size()==2880&&voiceReserved);unsigned endCrossings=0;for(unsigned i=1;i<1440;++i)endCrossings+=written[i-1]<=0&&written[i]>0;assert(endCrossings>=71&&endCrossings<=73&&endCrossings+30<startCrossings);for(unsigned i=1440;i<written.size();++i)assert(written[i]==0);audio_release_voice();assert(!voiceReserved);
// Muted feedback is the same session boundary, not a generic button buzz.
audio_enable(false);audio_set_listening(true);written.clear();haptics.clear();feedbackDelay=0;ready=audio_voice_feedback(true,42,validFeedback,silentFeedback);assert(ready.ready&&ready.emitted&&written.empty()&&!inputMuted&&haptics==std::vector<bool>{true}&&feedbackDelay==60);audio_set_listening(false);ended=audio_voice_feedback(false,42,validFeedback,silentFeedback);assert(ended.ready&&written.empty()&&(haptics==std::vector<bool>{true,false})&&feedbackDelay==140);audio_release_voice();audio_enable(true);
// Speaker-only failures use a ready haptic after checked microphone restore.
// Capture/mute failures and cancellation still never fake readiness.
for(unsigned fault=0;fault<5;++fault){audio_set_listening(true);written.clear();haptics.clear();inputMuted=false;feedbackValid=true;failMicMute=fault==0;failMicUnmute=fault==1;failDacMute=fault==2;cancelFeedbackWrite=fault==3;failVoiceWrite=fault==4;ready=audio_voice_feedback(true,42,validFeedback,silentFeedback);if(fault==2||fault==4){assert(ready.ready&&ready.emitted&&!inputMuted&&haptics==std::vector<bool>{true});}else{assert(!ready.ready&&haptics.empty());if(fault==0)assert(written.empty()&&!ready.emitted);if(fault==1)assert(ready.emitted&&inputMuted);}failMicMute=failMicUnmute=failDacMute=failVoiceWrite=false;feedbackValid=true;audio_set_listening(false);audio_release_voice();}
// Speaker failure cannot fake readiness when microphone restore also fails.
audio_set_listening(true);haptics.clear();failDacMute=failMicUnmute=true;ready=audio_voice_feedback(true,42,validFeedback,silentFeedback);assert(!ready.ready&&haptics.empty());failDacMute=failMicUnmute=false;audio_set_listening(false);audio_release_voice();
// Cancellation during a fallback pulse cannot publish a ready microphone.
audio_set_listening(true);haptics.clear();failVoiceWrite=cancelHaptic=true;ready=audio_voice_feedback(true,42,validFeedback,silentFeedback);assert(!ready.ready&&haptics==std::vector<bool>{true});failVoiceWrite=cancelHaptic=false;feedbackValid=true;audio_set_listening(false);audio_release_voice();
// Missing fallback leaves a failed beep explicitly unready.
audio_set_listening(true);haptics.clear();failVoiceWrite=true;ready=audio_voice_feedback(true,42,validFeedback,nullptr);assert(!ready.ready&&!ready.emitted&&haptics.empty());failVoiceWrite=false;audio_set_listening(false);audio_release_voice();
audio_set_listening(true);written.clear();feedbackValid=false;assert(!audio_voice_feedback(true,42,validFeedback,silentFeedback).emitted&&written.empty());feedbackValid=true;audio_set_listening(false);audio_release_voice();
audio_enable(false);audio_set_listening(true);assert(!audio_voice_feedback(true,42,validFeedback,nullptr).ready);audio_set_listening(false);audio_release_voice();audio_enable(true);
voiceReserved=true;written.clear();queued.generation=generation.load();reads=0;try{task(nullptr);}catch(Stop&){}assert(written.empty()&&!driverOut);audio_release_voice();
puts("PASS actual audio lifecycle, voice reservation, checked mute/unmute failures, frame-aligned ready/end cues, muted boundary haptics, no recording of cue, no late/overlapping banter, cancellation and complete codec cleanup");
}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'test.cpp').write_text(harness)
 subprocess.run(['clang++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-fsanitize=undefined','-fno-sanitize-recover=all','-I'+str(root/'runtime'),'-I'+str(root/'core'),str(p/'test.cpp'),str(root/'core/hearthwild.cpp'),str(root/'core/chapter_two.cpp'),str(root/'core/family_archive.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
