#include "audio.hpp"
#include "power_mode.hpp"
#include "monster_banter.hpp"
#include "title_song.hpp"
#include "kitchen_ding.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include "bsp/esp-bsp.h"
#include "esp_codec_dev_defaults.h"
#include "esp_codec_dev.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
namespace hw {
namespace {
esp_codec_dev_handle_t codec=nullptr;
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
esp_codec_dev_handle_t microphone=nullptr;
const audio_codec_ctrl_if_t* microphoneControl=nullptr;
const audio_codec_if_t* microphoneChip=nullptr;
#endif
QueueHandle_t queue=nullptr;
SemaphoreHandle_t captureMutex=nullptr;
i2s_chan_handle_t txChannel=nullptr,rxChannel=nullptr;
const audio_codec_data_if_t* dataIf=nullptr;
const audio_codec_ctrl_if_t* controlIf=nullptr;
const audio_codec_gpio_if_t* gpioIf=nullptr;
const audio_codec_if_t* chipIf=nullptr;
std::atomic<bool> enabled{true}, listening{false}, playing{false};
std::atomic<std::uint32_t> generation{0};
std::uint32_t currentGeneration=0;
std::int16_t lastOutputSample=0;
std::atomic<bool> captureRequested{false},voiceReserved{false};
std::atomic<bool> rxEnabled{false};bool outputOpen=false;
bool initialized=false,attempted=false;
constexpr auto& toneTable=pcm::sine;
bool combatSound(Sound s){return s==Sound::Hit||s==Sound::Hurt||s==Sound::Fire||s==Sound::Magic||s==Sound::Ice||s==Sound::Heal||s==Sound::Zap||s==Sound::Poison||s==Sound::Shield;}
struct Cue {Sound sound;unsigned species;unsigned stage=2;PetMood mood=PetMood::Happy;unsigned variation=0;std::uint32_t generation=0;};
void releaseChannel(i2s_chan_handle_t& channel) {
  if(!channel) return;
  i2s_chan_info_t info{};
  if(i2s_channel_get_info(channel,&info)==ESP_OK&&info.is_enabled) i2s_channel_disable(channel);
  i2s_del_channel(channel);channel=nullptr;
}
bool initFailed() {
  listening=false;captureRequested=false;voiceReserved=false;initialized=false;outputOpen=false;playing=false;
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
  if(microphone){esp_codec_dev_delete(microphone);microphone=nullptr;}
  if(microphoneChip){audio_codec_delete_codec_if(microphoneChip);microphoneChip=nullptr;}
  if(microphoneControl){audio_codec_delete_ctrl_if(microphoneControl);microphoneControl=nullptr;}
#endif
  if(codec) {esp_codec_dev_delete(codec);codec=nullptr;}
  if(chipIf) {audio_codec_delete_codec_if(chipIf);chipIf=nullptr;}
  if(dataIf) {audio_codec_delete_data_if(dataIf);dataIf=nullptr;}
  if(controlIf) {audio_codec_delete_ctrl_if(controlIf);controlIf=nullptr;}
  if(gpioIf) {audio_codec_delete_gpio_if(gpioIf);gpioIf=nullptr;}
  releaseChannel(rxChannel);releaseChannel(txChannel);rxEnabled=false;
  if(queue) {vQueueDelete(queue);queue=nullptr;}
  if(captureMutex) {vSemaphoreDelete(captureMutex);captureMutex=nullptr;}
  ESP_LOGW("pet_audio","Audio unavailable; partially initialized resources released");
  return false;
}
void note(float hz,unsigned duration,float amplitude=2200) {
  constexpr unsigned rate=16000, chunk=256;
  std::int16_t samples[chunk]{};
  const unsigned total=duration*rate/1000;
  const auto increment=static_cast<std::uint32_t>(hz*(4294967296.0/rate));
  for(unsigned n=0;n<total;n+=chunk) {
    if(!enabled || listening || generation.load()!=currentGeneration) return;
    const unsigned count=std::min(chunk,total-n);
    for(unsigned i=0;i<count;++i) {
      const unsigned t=n+i;
      const unsigned envelope=std::min(1024u,std::min(t*1024/160,(total-t)*1024/240));
      const std::uint32_t phase=increment*t;
      const int tone=toneTable[phase>>24]+toneTable[(phase*2u)>>24]/7;
      const int scaled=static_cast<int>(tone*amplitude/32768);
      samples[i]=static_cast<std::int16_t>(scaled*static_cast<int>(envelope)/1024);
    }
    if(esp_codec_dev_write(codec,samples,count*sizeof(samples[0]))!=ESP_CODEC_DEV_OK) return;
    lastOutputSample=samples[count-1];
  }
}
void impact(unsigned duration,bool hurt){
  constexpr unsigned rate=16000,totalMax=2048;const unsigned total=std::min(totalMax,duration*rate/1000);
  std::int16_t pcm[256];std::uint32_t random=0x4a317u,phase=0;
  for(unsigned n=0;n<total;n+=256){
    if(!enabled||listening||generation.load()!=currentGeneration)return;
    const unsigned count=std::min(256u,total-n);
    for(unsigned i=0;i<count;++i){const unsigned t=n+i,left=total-t;random=random*1664525u+1013904223u;phase+=static_cast<std::uint32_t>((hurt?85:145)*(4294967296.0/rate));const int noise=int((random>>19)&8191)-4096;const int tone=toneTable[phase>>24]/12;const int envelope=static_cast<int>(std::min(left*1024/total,t*1024/32));pcm[i]=static_cast<std::int16_t>((noise/3+tone)*envelope/1024*envelope/1024);}
    if(esp_codec_dev_write(codec,pcm,count*sizeof(pcm[0]))!=ESP_CODEC_DEV_OK)return;
    lastOutputSample=pcm[count-1];
  }
}
esp_codec_dev_sample_info_t audioFormat(){esp_codec_dev_sample_info_t f{};f.bits_per_sample=16;f.channel=1;f.sample_rate=16000;f.mclk_multiple=256;return f;}
bool openOutput(bool muted=false){
 if(outputOpen){if(muted)esp_codec_dev_set_out_mute(codec,true);return true;}
 auto format=audioFormat();
 if(esp_codec_dev_open(codec,&format)!=ESP_CODEC_DEV_OK){esp_codec_dev_close(codec);return false;}
 outputOpen=true;esp_codec_dev_set_out_mute(codec,muted);return true;
}
void closeOutput(){if(outputOpen){esp_codec_dev_close(codec);outputOpen=false;}}
// One full DMA ring plus one descriptor pushes earlier samples through the
// speaker before mute/power-down. Runs only in the audio worker, never the UI.
bool voiceSilence(){
 std::int16_t zeros[240]{};
 for(unsigned i=0;i<7;++i)if(esp_codec_dev_write(codec,zeros,sizeof(zeros))!=ESP_CODEC_DEV_OK)return false;
 return true;
}
void finishEffect(){
 if(lastOutputSample){std::int16_t ramp[128];for(unsigned i=0;i<128;++i)ramp[i]=std::int32_t(lastOutputSample)*(127-int(i))/128;esp_codec_dev_write(codec,ramp,sizeof(ramp));lastOutputSample=0;}
 voiceSilence();
}
bool voiceInputMute(bool muted){
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
 const auto* input=microphoneChip;
#else
 const auto* input=chipIf;
#endif
 // The SDK's public mute wrapper discards the driver's I2C result.
 return input&&input->mute_mic&&input->mute_mic(input,muted)==ESP_CODEC_DEV_OK;
}
bool voiceOutputMute(bool muted){return chipIf&&chipIf->mute&&chipIf->mute(chipIf,muted)==ESP_CODEC_DEV_OK;}
void playBanter(const Cue& cue){
 if(!voiceSilence())return;
 esp_codec_dev_set_out_mute(codec,false);
 MonsterBanter talk{cue.species,cue.stage,cue.variation,cue.mood};
 std::int16_t pcm[256],last=0;bool ok=true;
 for(unsigned n=0;n<talk.samples();n+=256){
  if(!enabled||listening||generation.load()!=currentGeneration)break;
  const unsigned count=std::min(256u,talk.samples()-n);
  for(unsigned i=0;i<count;++i)pcm[i]=talk.sample(n+i);
  if(esp_codec_dev_write(codec,pcm,count*sizeof(pcm[0]))!=ESP_CODEC_DEV_OK){ok=false;break;}
  last=pcm[count-1];
 }
 if(ok){
  // A canceled phrase also ends at zero instead of snapping mid-wave.
  if(last){for(unsigned i=0;i<128;++i)pcm[i]=std::int32_t(last)*(127-int(i))/128;ok=esp_codec_dev_write(codec,pcm,128*sizeof(pcm[0]))==ESP_CODEC_DEV_OK;}
  if(ok)voiceSilence();
 }
 esp_codec_dev_set_out_mute(codec,true);
}

void playTitle(){
 if(!voiceSilence())return;
 esp_codec_dev_set_out_mute(codec,false);
 TitleSong song;std::int16_t pcm[256],last=0;bool ok=true;
 for(unsigned n=0;n<song.samples();n+=256){
  if(!enabled||listening||generation.load()!=currentGeneration)break;
  const unsigned count=std::min(256u,song.samples()-n);
  for(unsigned i=0;i<count;++i)pcm[i]=song.sample(n+i);
  if(esp_codec_dev_write(codec,pcm,count*sizeof(pcm[0]))!=ESP_CODEC_DEV_OK){ok=false;break;}
  last=pcm[count-1];
 }
 if(ok){if(last){for(unsigned i=0;i<128;++i)pcm[i]=std::int32_t(last)*(127-int(i))/128;ok=esp_codec_dev_write(codec,pcm,128*sizeof(pcm[0]))==ESP_CODEC_DEV_OK;}if(ok)voiceSilence();}
 esp_codec_dev_set_out_mute(codec,true);
}
void playKitchenDing(){
 if(!voiceSilence())return;
 esp_codec_dev_set_out_mute(codec,false);KitchenDing ding;std::int16_t pcm[256],last=0;bool ok=true;
 for(unsigned n=0;n<ding.samples();n+=256){
  if(!enabled||listening||generation.load()!=currentGeneration)break;
  const unsigned count=std::min(256u,ding.samples()-n);
  for(unsigned i=0;i<count;++i)pcm[i]=ding.sample(n+i);
  if(esp_codec_dev_write(codec,pcm,count*sizeof(pcm[0]))!=ESP_CODEC_DEV_OK){ok=false;break;}
  last=pcm[count-1];
 }
 if(ok){if(last){for(unsigned i=0;i<128;++i)pcm[i]=std::int32_t(last)*(127-int(i))/128;ok=esp_codec_dev_write(codec,pcm,128*sizeof(pcm[0]))==ESP_CODEC_DEV_OK;}if(ok)voiceSilence();}
 esp_codec_dev_set_out_mute(codec,true);
}
void task(void*) {
  Cue cue{};
  for(;;) {
    if(xQueueReceive(queue,&cue,portMAX_DELAY)!=pdTRUE) continue;
    if(!enabled || listening || voiceReserved || cue.generation!=generation.load()) continue;
    hw::PowerBoost performance;
    xSemaphoreTake(captureMutex,portMAX_DELAY);
    if(!enabled||listening||voiceReserved||cue.generation!=generation.load()||!openOutput(true)){xSemaphoreGive(captureMutex);continue;}
    // A Stop/screen transition may arrive while codec setup is in progress.
    if(cue.generation!=generation.load()||!enabled||listening||voiceReserved){closeOutput();xSemaphoreGive(captureMutex);continue;}
    playing=true;currentGeneration=cue.generation;lastOutputSample=0;
    const bool phrase=cue.sound==Sound::Banter||cue.sound==Sound::Title||cue.sound==Sound::KitchenDone;
    if(!phrase)esp_codec_dev_set_out_mute(codec,false);
    const float voice=420.0f+(cue.species*83u)%620;
    switch(cue.sound) {
      case Sound::Banter:playBanter(cue);break;
      case Sound::Title:playTitle();break;
      case Sound::KitchenDone:playKitchenDing();break;
      case Sound::Error: note(175,90,2600);break;
      case Sound::Blocked: note(330,110,3200);note(0,35,0);note(196,180,3200);break;
      case Sound::Happy:note(voice,70);note(voice*1.25f,60);note(voice*1.5f,100);break;
      case Sound::Grumpy:note(voice*.65f,110);note(voice*.47f,140);break;
      case Sound::Discovery:note(659,80);note(880,80);note(1319,180);break;
      case Sound::Encounter:note(523,60);note(659,60);note(784,100);break;
      case Sound::Stop: break; // UI cue 6 is reserved for the browser stop command.
      case Sound::Hit: impact(70,false);break;
      case Sound::Hurt: impact(90,true);break;
      case Sound::Fire: for(unsigned i=0;i<4;++i)note(170+i*120,25,2000-i*180);break;
      case Sound::Zap: note(2200,25,1100);note(900,25,1400);note(1800,35,1000);break;
      case Sound::Poison:note(240,35,1100);note(320,35,1000);note(190,45,850);break;
      case Sound::Shield:note(784,35,1000);note(1568,60,850);break;
      case Sound::Magic: note(440,35);note(880,35);note(1320,55);break;
      case Sound::Ice: note(1760,35,1400);note(2093,65,1300);break;
      case Sound::Heal: note(523,40);note(659,40);note(1047,70);break;
      case Sound::Growth: {
        note(880,90,1700);note(0,70,0);note(880,90,1700);
        break;
      }
    }
    // DAC writes are queued. Drain a full DMA ring before closing ordinary
    // effects too, so short battle/level-up notes keep their complete tails.
    if(!phrase){finishEffect();esp_codec_dev_set_out_mute(codec,true);}
    closeOutput();playing=false;
    xSemaphoreGive(captureMutex);
  }
}
}
bool audio_init() {
  if(attempted) return initialized;
  attempted=true;
  i2s_chan_config_t channels=I2S_CHANNEL_DEFAULT_CONFIG(static_cast<i2s_port_t>(CONFIG_BSP_I2S_NUM),I2S_ROLE_MASTER);
  channels.auto_clear=true;channels.dma_desc_num=6;channels.dma_frame_num=240;
  if(i2s_new_channel(&channels,&txChannel,&rxChannel)!=ESP_OK) return initFailed();
  i2s_std_config_t cfg{};
  cfg.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(16000);
  cfg.slot_cfg=I2S_STD_PHILIP_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_MONO);
  cfg.gpio_cfg.mclk=BSP_I2S_MCLK;cfg.gpio_cfg.bclk=BSP_I2S_SCLK;cfg.gpio_cfg.ws=BSP_I2S_LCLK;
  cfg.gpio_cfg.dout=BSP_I2S_DOUT;cfg.gpio_cfg.din=BSP_I2S_DSIN;
  if(i2s_channel_init_std_mode(txChannel,&cfg)!=ESP_OK || i2s_channel_init_std_mode(rxChannel,&cfg)!=ESP_OK) return initFailed();
  audio_codec_i2s_cfg_t i2s{};i2s.port=CONFIG_BSP_I2S_NUM;i2s.tx_handle=txChannel;i2s.rx_handle=rxChannel;
  dataIf=audio_codec_new_i2s_data(&i2s);
  audio_codec_i2c_cfg_t i2c{};i2c.port=BSP_I2C_NUM;i2c.addr=ES8311_CODEC_DEFAULT_ADDR;i2c.bus_handle=bsp_i2c_get_handle();
  controlIf=audio_codec_new_i2c_ctrl(&i2c);
  gpioIf=audio_codec_new_gpio();
  if(!dataIf||!controlIf||!gpioIf) return initFailed();
  es8311_codec_cfg_t device{};device.ctrl_if=controlIf;device.gpio_if=gpioIf;
 #if CONFIG_HEARTHWILD_BOARD_WATCH_206
  device.codec_mode=ESP_CODEC_DEV_WORK_MODE_DAC;
#else
  device.codec_mode=ESP_CODEC_DEV_WORK_MODE_BOTH;
#endif
  device.pa_pin=BSP_POWER_AMP_IO;
  device.use_mclk=true;device.hw_gain.pa_voltage=5.0;device.hw_gain.codec_dac_voltage=3.3;
  chipIf=es8311_codec_new(&device);
  if(!chipIf) return initFailed();
  esp_codec_dev_cfg_t dev{};
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
  dev.dev_type=ESP_CODEC_DEV_TYPE_OUT;
#else
  dev.dev_type=ESP_CODEC_DEV_TYPE_IN_OUT;
#endif
  dev.codec_if=chipIf;dev.data_if=dataIf;
  codec=esp_codec_dev_new(&dev);
  if(!codec) return initFailed();
  esp_codec_dev_sample_info_t format{};format.bits_per_sample=16;format.channel=1;format.sample_rate=16000;format.mclk_multiple=256;
  if(esp_codec_dev_open(codec,&format)!=ESP_CODEC_DEV_OK) return initFailed();
  outputOpen=true;
  if(esp_codec_dev_set_out_vol(codec,100)!=ESP_CODEC_DEV_OK)return initFailed();
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
  // This watch records through its separate ES7210, not the ES8311 DAC.
  // Select MIC1 only: standard mono I2S, no 3-channel TDM interpretation.
  i2c.addr=ES7210_CODEC_DEFAULT_ADDR;microphoneControl=audio_codec_new_i2c_ctrl(&i2c);
  if(!microphoneControl)return initFailed();
  es7210_codec_cfg_t adc{};adc.ctrl_if=microphoneControl;adc.mic_selected=ES7210_SEL_MIC1;
  microphoneChip=es7210_codec_new(&adc);if(!microphoneChip)return initFailed();
  dev.dev_type=ESP_CODEC_DEV_TYPE_IN;dev.codec_if=microphoneChip;microphone=esp_codec_dev_new(&dev);
  if(!microphone||esp_codec_dev_open(microphone,&format)!=ESP_CODEC_DEV_OK||esp_codec_dev_set_in_gain(microphone,24)!=ESP_CODEC_DEV_OK)return initFailed();
#else
  if(esp_codec_dev_set_in_gain(codec,24)!=ESP_CODEC_DEV_OK)return initFailed();
#endif
  // Let the codec driver stop DMA and power down both chips between uses.
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
  if(esp_codec_dev_close(microphone)!=ESP_CODEC_DEV_OK)return initFailed();
#endif
  closeOutput();rxEnabled=false;
  captureMutex=xSemaphoreCreateMutex();
  queue=xQueueCreate(1,sizeof(Cue));
  if(!captureMutex||!queue) return initFailed();
  initialized=xTaskCreate(task,"pet_audio",4096,nullptr,2,nullptr)==pdPASS;
  if(!initialized) return initFailed();
  return initialized;
}
void audio_enable(bool yes) { enabled=yes;if(!yes)audio_stop(); }
void audio_play(Sound sound,unsigned species) { if(sound==Sound::Stop){audio_stop();return;}if(enabled&&queue&&!listening&&!voiceReserved){if(combatSound(sound)){++generation;xQueueReset(queue);}Cue cue{sound,species};cue.generation=generation.load();xQueueOverwrite(queue,&cue);} }
void audio_banter(unsigned species,unsigned stage,PetMood mood,unsigned variation){if(enabled&&queue&&!listening&&!voiceReserved&&!playing&&uxQueueMessagesWaiting(queue)==0){Cue cue{Sound::Banter,species,stage,mood,variation};cue.generation=generation.load();xQueueOverwrite(queue,&cue);}}
void audio_stop() {++generation;if(queue)xQueueReset(queue);}
void audio_request_listening(bool yes){if(yes)voiceReserved=true;captureRequested=yes;listening=yes&&initialized;if(yes)audio_stop();}
bool audio_capture_active(){return rxEnabled.load();}
bool audio_voice_reserved(){return voiceReserved.load();}
void audio_release_voice(){if(!rxEnabled){captureRequested=false;listening=false;voiceReserved=false;}}
void audio_set_listening(bool yes) {
  audio_request_listening(yes);
  if(!initialized) return;
  // No GUI/game/model lock is acquired here. The reader never holds this mutex.
  // IDF disable marks RX stopped before waiting for the current bounded read.
  xSemaphoreTake(captureMutex,portMAX_DELAY);
  const bool want=captureRequested.load();
  if(want&&!rxEnabled) {
    // Keep TX/MCLK alive while the watch's separate ES7210 is recording.
    bool ok=openOutput(true);
    if(ok)esp_codec_dev_set_out_mute(codec,true);
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
    auto format=audioFormat();
    if(ok)ok=esp_codec_dev_open(microphone,&format)==ESP_CODEC_DEV_OK;
#endif
    if(ok)rxEnabled=true;
    else {
      captureRequested=false;
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
      esp_codec_dev_close(microphone);
#endif
      closeOutput();ESP_LOGW("pet_audio","Microphone start failed");
    }
  } else if(!want&&rxEnabled) {
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
    esp_codec_dev_close(microphone);
#endif
    rxEnabled=false;closeOutput();
  }
  listening=captureRequested.load()&&rxEnabled;
  xSemaphoreGive(captureMutex);
}
VoiceFeedbackResult audio_voice_feedback(bool starting,std::uint32_t token,bool(*valid)(std::uint32_t),void(*silentFeedback)(bool)){
 VoiceFeedbackResult result{};
 if(!initialized||!valid||!voiceReserved||!valid(token))return result;
 PowerBoost performance;
 xSemaphoreTake(captureMutex,portMAX_DELAY);
 if(!voiceReserved||!valid(token)||(starting?!rxEnabled.load():rxEnabled.load()||captureRequested.load())){xSemaphoreGive(captureMutex);return result;}
 if(starting&&!voiceInputMute(true)){xSemaphoreGive(captureMutex);return result;}
 bool ok=true;playing=true;
 if(enabled){
  ok=openOutput(true)&&voiceOutputMute(false);
  // A steady electronic beep:120ms at1200Hz when ready,90ms at800Hz
  // when released. Five-ms ramps avoid clicks;6000 peak gives a clear cue
  // without clipping. Signed64-bit envelope math preserves both half waves.
  // Six silent frames drain the DMA ring before capture resumes.
  std::int16_t pcm[240]{};const unsigned hz=starting?1200:800;
  const unsigned toneFrames=starting?8:6,toneSamples=toneFrames*240;
  const auto increment=std::uint32_t(hz*(4294967296.0/16000));
  for(unsigned frame=0;ok&&frame<toneFrames+6;++frame){
   if(!valid(token)||!enabled){ok=false;break;}
   for(unsigned i=0;i<240;++i){const unsigned sample=frame*240+i;const unsigned envelope=frame<toneFrames?std::min(80u,std::min(sample,toneSamples-1-sample)):0;pcm[i]=frame<toneFrames?std::int64_t(toneTable[(increment*sample)>>24])*envelope*6000/(32768*80):0;}
   ok=esp_codec_dev_write(codec,pcm,sizeof(pcm))==ESP_CODEC_DEV_OK;
  }
 }else{
  ok=silentFeedback&&valid(token);
  if(ok){silentFeedback(starting);const unsigned duration=starting?60:80;for(unsigned waited=0;waited<duration&&ok;waited+=10){vTaskDelay(pdMS_TO_TICKS(10));ok=valid(token);}}
 }
 result.emitted=ok;
 if(outputOpen)ok=voiceOutputMute(true)&&ok;
 if(starting){
  // Capture and its warmup completed before entering this function. A failed
  // speaker cue must not make an otherwise ready microphone silently unusable.
  // Restore/verify the microphone before promising readiness via the fallback.
  const bool microphoneReady=valid(token)&&voiceInputMute(false);
  if(!ok&&microphoneReady&&silentFeedback&&valid(token)){
   silentFeedback(true);result.emitted=true;
   for(unsigned waited=0;waited<60&&valid(token);waited+=10)vTaskDelay(pdMS_TO_TICKS(10));
   result.ready=valid(token);
  }else result.ready=ok&&microphoneReady;
 }else{result.ready=ok;closeOutput();}
 playing=false;xSemaphoreGive(captureMutex);return result;
}
bool audio_busy() {return playing;}
bool audio_read(std::int16_t* samples,std::size_t count) {
  if(!initialized||!listening||!samples||!count||count>2048) return false;
  std::size_t received=0;
  const auto bytes=count*sizeof(samples[0]);
  const auto ret=i2s_channel_read(rxChannel,samples,bytes,&received,100);
  return ret==ESP_OK&&received==bytes&&listening.load();
}
}
