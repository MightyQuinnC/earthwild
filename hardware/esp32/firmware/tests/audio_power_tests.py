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
functions='\n'.join(function(n)for n in ['bool combatSound(', 'esp_codec_dev_sample_info_t audioFormat()', 'bool openOutput(', 'void closeOutput()', 'bool voiceSilence()', 'void finishEffect()', 'void playBanter(', 'void playTitle()', 'void playKitchenDing()', 'void task(void*)', 'void audio_set_listening(bool yes)', 'void audio_enable(bool yes)', 'void audio_play(', 'void audio_banter(', 'void audio_stop()', 'void audio_request_listening(bool yes)'])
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
struct esp_codec_dev_sample_info_t{int bits_per_sample,channel,sample_rate,mclk_multiple;};
namespace hw {int boosts=0;struct PowerBoost{PowerBoost(){++boosts;}~PowerBoost(){--boosts;}};}
namespace hw {
int codec=1,microphone=2,queue=1,captureMutex=1,mutexDepth=0;
bool outputOpen=false,rxEnabled=false,initialized=true,failInput=false,failOutput=false;
std::atomic<bool>enabled{true},listening{false},captureRequested{false};
std::atomic<unsigned>generation{0};unsigned currentGeneration=0;short lastOutputSample=0;
bool cancelOnVoice=false,cancelOnLock=false,cancelOnOpen=false;
bool playing=false;bool driverOut=false,driverIn=false;unsigned reads=0;
std::vector<std::string>trace;std::vector<short>written;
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
int esp_codec_dev_write(int,const short* pcm,unsigned bytes){assert(driverOut&&!driverIn);written.insert(written.end(),pcm,pcm+bytes/2);if(cancelOnVoice&&std::any_of(pcm,pcm+bytes/2,[](short v){return v!=0;})){cancelOnVoice=false;++generation;}return 0;}
struct Note{float hz;unsigned ms;float volume;};std::vector<Note> notes;
void note(float hz,unsigned ms,float volume=2200){assert(driverOut&&!driverIn&&boosts);notes.push_back({hz,ms,volume});}
void impact(unsigned,bool){assert(driverOut&&!driverIn&&boosts);}
'''+functions+r'''
}
int main(){using namespace hw;
queued.sound=Sound::Banter;
for(unsigned n=0;n<6;++n){reads=0;queued.generation=generation.load();try{task(nullptr);}catch(Stop&){}assert(!playing&&!driverOut&&!driverIn&&!outputOpen&&!mutexDepth&&!boosts);audio_set_listening(true);assert(listening&&rxEnabled&&driverOut&&driverIn&&outputOpen);audio_set_listening(true);audio_set_listening(false);assert(!listening&&!rxEnabled&&!driverIn&&!driverOut&&!outputOpen&&!mutexDepth);audio_set_listening(false);}
assert(written.size()>3360);for(unsigned i=0;i<1680;++i)assert(written[i]==0&&written[written.size()-1-i]==0);
notes.clear();queued.sound=Sound::Blocked;reads=0;queued.generation=generation.load();try{task(nullptr);}catch(Stop&){}assert(notes.size()==3&&notes[0].hz==330&&notes[0].ms==110&&notes[1].hz==0&&notes[1].ms==35&&notes[1].volume==0&&notes[2].hz==196&&notes[2].ms==180&&!playing&&!driverOut&&!outputOpen&&!mutexDepth&&!boosts);
notes.clear();queued.sound=Sound::Growth;reads=0;queued.generation=generation.load();try{task(nullptr);}catch(Stop&){}assert(notes.size()==3);assert(notes[0].hz==880&&notes[0].ms==90&&notes[0].volume==1700);assert(notes[1].hz==0&&notes[1].ms==70&&notes[1].volume==0);assert(notes[2].hz==880&&notes[2].ms==90&&notes[2].volume==1700);
written.clear();queued.sound=Sound::Banter;assert(openOutput(true));currentGeneration=generation;cancelOnVoice=true;playBanter(queued);closeOutput();assert(!cancelOnVoice&&written.size()<6000);for(unsigned i=0;i<1680;++i)assert(written[written.size()-1-i]==0);
written.clear();queued.sound=Sound::Title;reads=0;queued.generation=generation.load();try{task(nullptr);}catch(Stop&){}assert(written.size()>TitleSong{}.samples()&&!driverOut&&!playing&&!mutexDepth&&!boosts);for(unsigned i=0;i<1680;++i)assert(written[i]==0&&written[written.size()-1-i]==0);
written.clear();assert(openOutput(true));currentGeneration=generation;cancelOnVoice=true;playTitle();closeOutput();assert(!cancelOnVoice&&written.size()<6000);for(unsigned i=0;i<1680;++i)assert(written[written.size()-1-i]==0);
written.clear();queued.sound=Sound::KitchenDone;reads=0;queued.generation=generation.load();try{task(nullptr);}catch(Stop&){}assert(written.size()>KitchenDing{}.samples()&&!driverOut&&!playing&&!mutexDepth&&!boosts);for(unsigned i=0;i<1680;++i)assert(written[i]==0&&written[written.size()-1-i]==0);
written.clear();assert(openOutput(true));currentGeneration=generation;cancelOnVoice=true;playKitchenDing();closeOutput();assert(!cancelOnVoice&&written.size()<6000);for(unsigned i=0;i<1680;++i)assert(written[written.size()-1-i]==0);
failOutput=true;assert(!openOutput()&&!driverOut&&!outputOpen);failOutput=false;failInput=true;audio_set_listening(true);assert(!listening&&!rxEnabled&&!captureRequested&&!driverOut&&!outputOpen);failInput=false;audio_set_listening(true);assert(listening&&driverIn);audio_set_listening(false);
// Stopping after dequeue, during the mutex wait or while opening must never
// resurrect an old phrase. No samples from that old cue may reach the DAC.
written.clear();assert(openOutput());lastOutputSample=1234;finishEffect();closeOutput();assert(written.size()==128+1680&&written[0]<1234&&written[0]>1200&&written[127]==0&&written.back()==0);
written.clear();queued.sound=Sound::Banter;queued.generation=generation.load();audio_stop();reads=0;try{task(nullptr);}catch(Stop&){}assert(written.empty()&&!driverOut&&!mutexDepth);
for(unsigned stage=0;stage<2;++stage){written.clear();queued.generation=generation.load();reads=0;if(stage)cancelOnOpen=true;else cancelOnLock=true;try{task(nullptr);}catch(Stop&){}assert(written.empty()&&!driverOut&&!mutexDepth&&!playing);}
const auto old=generation.load();audio_enable(false);audio_enable(true);assert(generation.load()>old);
audio_play(Sound::Discovery);audio_play(Sound::Growth);assert(queued.sound==Sound::Growth&&overwrites>=2&&queued.generation==generation.load());
assert(trace.size()>30);puts("PASS actual audio worker and codec lifecycle: repeated sound/PTT resume, idle close, shared TX microphone clock, mute, balanced locks/boosts, generation-stamped cancellation before/after mutex/codec setup, one-cue coalescing, DMA tail drain, cancel/idempotence and microphone-open failure cleanup");
}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'test.cpp').write_text(harness)
 subprocess.run(['clang++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-I'+str(root/'runtime'),'-I'+str(root/'core'),str(p/'test.cpp'),str(root/'core/hearthwild.cpp'),str(root/'core/family_archive.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test')],check=True)
