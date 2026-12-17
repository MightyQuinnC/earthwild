#include "audio.hpp"
#include "power_mode.hpp"
#include "monster_banter.hpp"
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
std::atomic<bool> captureRequested{false};
bool rxEnabled=false,outputOpen=false;
bool initialized=false,attempted=false;
static const std::int16_t toneTable[256]={0,804,1608,2410,3212,4011,4808,5602,6393,7179,7962,8739,9512,10278,11039,11793,12539,13279,14010,14732,15446,16151,16846,17530,18204,18868,19519,20159,20787,21403,22005,22594,23170,23731,24279,24811,25329,25832,26319,26790,27245,27683,28105,28510,28898,29268,29621,29956,30273,30571,30852,31113,31356,31580,31785,31971,32137,32285,32412,32521,32609,32678,32728,32757,32767,32757,32728,32678,32609,32521,32412,32285,32137,31971,31785,31580,31356,31113,30852,30571,30273,29956,29621,29268,28898,28510,28105,27683,27245,26790,26319,25832,25329,24811,24279,23731,23170,22594,22005,21403,20787,20159,19519,18868,18204,17530,16846,16151,15446,14732,14010,13279,12539,11793,11039,10278,9512,8739,7962,7179,6393,5602,4808,4011,3212,2410,1608,804,0,-804,-1608,-2410,-3212,-4011,-4808,-5602,-6393,-7179,-7962,-8739,-9512,-10278,-11039,-11793,-12539,-13279,-14010,-14732,-15446,-16151,-16846,-17530,-18204,-18868,-19519,-20159,-20787,-21403,-22005,-22594,-23170,-23731,-24279,-24811,-25329,-25832,-26319,-26790,-27245,-27683,-28105,-28510,-28898,-29268,-29621,-29956,-30273,-30571,-30852,-31113,-31356,-31580,-31785,-31971,-32137,-32285,-32412,-32521,-32609,-32678,-32728,-32757,-32767,-32757,-32728,-32678,-32609,-32521,-32412,-32285,-32137,-31971,-31785,-31580,-31356,-31113,-30852,-30571,-30273,-29956,-29621,-29268,-28898,-28510,-28105,-27683,-27245,-26790,-26319,-25832,-25329,-24811,-24279,-23731,-23170,-22594,-22005,-21403,-20787,-20159,-19519,-18868,-18204,-17530,-16846,-16151,-15446,-14732,-14010,-13279,-12539,-11793,-11039,-10278,-9512,-8739,-7962,-7179,-6393,-5602,-4808,-4011,-3212,-2410,-1608,-804};
bool combatSound(Sound s){return s==Sound::Hit||s==Sound::Hurt||s==Sound::Fire||s==Sound::Magic||s==Sound::Ice||s==Sound::Heal;}
struct Cue {Sound sound;unsigned species;unsigned stage=2;PetMood mood=PetMood::Happy;unsigned variation=0;};
void releaseChannel(i2s_chan_handle_t& channel) {
  if(!channel) return;
  i2s_chan_info_t info{};
  if(i2s_channel_get_info(channel,&info)==ESP_OK&&info.is_enabled) i2s_channel_disable(channel);
  i2s_del_channel(channel);channel=nullptr;
}
bool initFailed() {
  listening=false;captureRequested=false;initialized=false;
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
  }
}
void impact(unsigned duration,bool hurt){
  constexpr unsigned rate=16000,totalMax=2048;const unsigned total=std::min(totalMax,duration*rate/1000);
  std::int16_t pcm[256];std::uint32_t random=0x4a317u,phase=0;
  for(unsigned n=0;n<total;n+=256){
    if(!enabled||listening||generation.load()!=currentGeneration)return;
    const unsigned count=std::min(256u,total-n);
    for(unsigned i=0;i<count;++i){const unsigned t=n+i,left=total-t;random=random*1664525u+1013904223u;phase+=static_cast<std::uint32_t>((hurt?85:145)*(4294967296.0/rate));const int noise=int((random>>19)&8191)-4096;const int tone=toneTable[phase>>24]/12;const int envelope=static_cast<int>(left*1024/total);pcm[i]=static_cast<std::int16_t>((noise/3+tone)*envelope/1024*envelope/1024);}
    if(esp_codec_dev_write(codec,pcm,count*sizeof(pcm[0]))!=ESP_CODEC_DEV_OK)return;
  }
}
esp_codec_dev_sample_info_t audioFormat(){esp_codec_dev_sample_info_t f{};f.bits_per_sample=16;f.channel=1;f.sample_rate=16000;f.mclk_multiple=256;return f;}
bool openOutput(){
 if(outputOpen)return true;
 auto format=audioFormat();
 if(esp_codec_dev_open(codec,&format)!=ESP_CODEC_DEV_OK){esp_codec_dev_close(codec);return false;}
 outputOpen=true;esp_codec_dev_set_out_mute(codec,false);return true;
}
void closeOutput(){if(outputOpen){esp_codec_dev_close(codec);outputOpen=false;}}
void task(void*) {
  Cue cue{};
  for(;;) {
    if(xQueueReceive(queue,&cue,portMAX_DELAY)!=pdTRUE) continue;
    if(!enabled || listening) continue;
    hw::PowerBoost performance;
    xSemaphoreTake(captureMutex,portMAX_DELAY);
    if(!enabled||listening||!openOutput()){xSemaphoreGive(captureMutex);continue;}
    playing=true;currentGeneration=generation.load();
    const float voice=420.0f+(cue.species*83u)%620;
    switch(cue.sound) {
      case Sound::Banter:{
        MonsterBanter talk{cue.species,cue.stage,cue.variation,cue.mood};
        std::int16_t pcm[256];
        for(unsigned n=0;n<talk.samples();n+=256){
          if(!enabled||listening||generation.load()!=currentGeneration)break;
          const unsigned count=std::min(256u,talk.samples()-n);
          for(unsigned i=0;i<count;++i)pcm[i]=talk.sample(n+i);
          if(esp_codec_dev_write(codec,pcm,count*sizeof(pcm[0]))!=ESP_CODEC_DEV_OK)break;
        }break;
      }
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
      case Sound::Magic: note(440,35);note(880,35);note(1320,55);break;
      case Sound::Ice: note(1760,35,1400);note(2093,65,1300);break;
      case Sound::Heal: note(523,40);note(659,40);note(1047,70);break;
      case Sound::Growth: {
        const float melody[]={523,659,784,1047,988,880,784,1047,1319};
        for(unsigned i=0;i<9;++i) note(melody[i],i==8?1400:540,1700);
        break;
      }
    }
    closeOutput();playing=false;
    xSemaphoreGive(captureMutex);
  }
}
}
bool audio_init() {
  if(attempted) return initialized;
  attempted=true;
  i2s_chan_config_t channels=I2S_CHANNEL_DEFAULT_CONFIG(static_cast<i2s_port_t>(CONFIG_BSP_I2S_NUM),I2S_ROLE_MASTER);
  channels.auto_clear=true;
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
  queue=xQueueCreate(8,sizeof(Cue));
  if(!captureMutex||!queue) return initFailed();
  initialized=xTaskCreate(task,"pet_audio",4096,nullptr,3,nullptr)==pdPASS;
  if(!initialized) return initFailed();
  return initialized;
}
void audio_enable(bool yes) { enabled=yes;if(!yes&&queue)xQueueReset(queue); }
void audio_play(Sound sound,unsigned species) { if(enabled&&queue&&!listening){if(combatSound(sound)){++generation;xQueueReset(queue);}Cue cue{sound,species};xQueueSend(queue,&cue,0);} }
void audio_banter(unsigned species,unsigned stage,PetMood mood,unsigned variation){if(enabled&&queue&&!listening){Cue cue{Sound::Banter,species,stage,mood,variation};xQueueSend(queue,&cue,0);}}
void audio_stop() {++generation;if(queue)xQueueReset(queue);}
void audio_set_listening(bool yes) {
  captureRequested=yes;listening=yes&&initialized;
  if(yes&&queue)xQueueReset(queue);
  if(!initialized) return;
  // No GUI/game/model lock is acquired here. The reader never holds this mutex.
  // IDF disable marks RX stopped before waiting for the current bounded read.
  xSemaphoreTake(captureMutex,portMAX_DELAY);
  const bool want=captureRequested.load();
  if(want&&!rxEnabled) {
    // Keep TX/MCLK alive while the watch's separate ES7210 is recording.
    bool ok=openOutput();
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
bool audio_busy() {return playing;}
bool audio_read(std::int16_t* samples,std::size_t count) {
  if(!initialized||!listening||!samples||!count||count>2048) return false;
  std::size_t received=0;
  const auto bytes=count*sizeof(samples[0]);
  const auto ret=i2s_channel_read(rxChannel,samples,bytes,&received,100);
  return ret==ESP_OK&&received==bytes&&listening.load();
}
}
