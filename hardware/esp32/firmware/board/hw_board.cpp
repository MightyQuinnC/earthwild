#include "hw_board.h"
#include "side_buttons.hpp"
#include "qmi_fifo.hpp"
#include "motion_recovery.hpp"
#include "night_probe.hpp"
#include "touch_wake.hpp"
#include "nvs.h"
#include "esp_sleep.h"
#include "esp_attr.h"
#include "driver/rtc_io.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <ctime>
#include "bsp/esp-bsp.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "pcf85063a.h"
#ifdef M_PI
#undef M_PI // Pinned vendor QMI header declares the same macro unconditionally.
#endif
#include "qmi8658.h"

namespace {
constexpr char TAG[]="hw_board";
// GPIO0 is the BOOT input in the published Waveshare schematic. All display,
// touch, audio and shared-I2C pin definitions come from the pinned vendor BSP.
constexpr gpio_num_t BOOT_PIN=GPIO_NUM_0;
constexpr uint8_t PMU_ADDRESS=0x34, PMU_ID_REG=0x03, PMU_ID=0x4a;
constexpr uint8_t PMU_KEY_ENABLE=0x41, PMU_KEY_STATUS=0x49;
constexpr uint8_t PMU_SHORT=0x08, PMU_LONG=0x04;
constexpr uint8_t RTC_ENCODING_REG=0x03, RTC_ENCODING_2000=0xa7;
constexpr int I2C_TIMEOUT_MS=50;
QueueHandle_t events=nullptr;
SemaphoreHandle_t bus_mutex=nullptr;
i2c_master_dev_handle_t pmu=nullptr;
pcf85063a_dev_t rtc{};
qmi8658_dev_t imu{};
hw_board_status_t status{};
std::atomic<bool> screen_awake{false},screen_dimmed{false};
std::atomic<bool> motionPaused{false},touchWakePending{false};
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
esp_lcd_touch_interrupt_callback_t originalTouchInterrupt=nullptr;
lv_indev_read_cb_t originalTouchRead=nullptr;
hw::TouchWakeGate touchWakeGate;
void touchInterrupt(esp_lcd_touch_handle_t touch){
 if(!screen_awake.load()){touchWakePending.store(true);return;}
 if(originalTouchInterrupt)originalTouchInterrupt(touch);
}
void touchRead(lv_indev_t* input,lv_indev_data_t* data){
 if(originalTouchRead)originalTouchRead(input,data);
 const bool pressed=data->state==LV_INDEV_STATE_PRESSED;
 if(touchWakeGate.suppress(pressed))data->state=LV_INDEV_STATE_RELEASED;
 // Preserve factory IRQ-driven idle input, but finish each contact even if
 // the controller does not send a separate release interrupt. Poll only
 // while a finger (including the swallowed wake contact) is down.
 lv_indev_set_mode(input,(pressed||touchWakeGate.waiting)?LV_INDEV_MODE_TIMER:LV_INDEV_MODE_EVENT);
}
#endif
struct NightContext{uint32_t magic;int64_t untilRaw,serviceAfter;};
RTC_DATA_ATTR NightContext nightContext{};
constexpr uint32_t NIGHT_MAGIC=0x45574e31;
bool nightUserWake=false,nightMaintenanceBoot=false;
std::atomic<unsigned> screenBrightness{50};
hw::MotionFifo motionFifo;hw::LiveAccel liveAccel;hw::MotionRecovery motionRecovery;
std::atomic<bool> bufferedReady{false},motionAvailable{false};
std::atomic<int64_t> motionLastSample{0};
std::atomic<uint32_t> dropped{0};
bool initialized=false;
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
constexpr gpio_num_t MOTOR_PIN=GPIO_NUM_18;
std::atomic<int64_t> motor_until{0};
bool motor_ready=false;
esp_timer_handle_t motor_timer=nullptr;
SemaphoreHandle_t motor_mutex=nullptr;
void motorExpire(void*){
 // Never block the shared ESP timer task. A concurrent new pulse owns the
 // deadline and will arm its own timer; otherwise retry after one millisecond.
 if(xSemaphoreTake(motor_mutex,0)!=pdTRUE){(void)esp_timer_start_once(motor_timer,1000);return;}
 const auto remaining=motor_until.load()-esp_timer_get_time();
 if(remaining>0)(void)esp_timer_start_once(motor_timer,remaining);
 else{motor_until.store(0);gpio_set_level(MOTOR_PIN,0);}
 xSemaphoreGive(motor_mutex);
}
#endif
class BusLock {
public:
    BusLock():locked(bus_mutex&&xSemaphoreTake(bus_mutex,pdMS_TO_TICKS(200))==pdTRUE){}
    ~BusLock(){if(locked)xSemaphoreGive(bus_mutex);}
    explicit operator bool()const{return locked;}
private:bool locked;
};

esp_err_t attach(uint8_t address,i2c_master_dev_handle_t *device){
    const auto bus=bsp_i2c_get_handle();
    if(!bus||!device)return ESP_ERR_INVALID_STATE;
    esp_err_t ret=i2c_master_probe(bus,address,I2C_TIMEOUT_MS);
    if(ret!=ESP_OK)return ret;
    i2c_device_config_t config{};
    config.dev_addr_length=I2C_ADDR_BIT_LEN_7;
    config.device_address=address;
    config.scl_speed_hz=400000;
    return i2c_master_bus_add_device(bus,&config,device);
}
esp_err_t read(i2c_master_dev_handle_t dev,uint8_t reg,uint8_t *bytes,size_t length){
    if(!dev||!bytes||!length)return ESP_ERR_INVALID_ARG;
    return i2c_master_transmit_receive(dev,&reg,1,bytes,length,I2C_TIMEOUT_MS);
}
esp_err_t write(i2c_master_dev_handle_t dev,uint8_t reg,uint8_t value){
    if(!dev)return ESP_ERR_INVALID_STATE;
    const uint8_t bytes[]={reg,value};
    return i2c_master_transmit(dev,bytes,sizeof(bytes),I2C_TIMEOUT_MS);
}
esp_err_t update(i2c_master_dev_handle_t dev,uint8_t reg,uint8_t set,uint8_t clear=0){
    uint8_t before=0;
    esp_err_t ret=read(dev,reg,&before,1);
    if(ret!=ESP_OK)return ret; // Never turn a failed read into a register write.
    return write(dev,reg,static_cast<uint8_t>((before&~clear)|set));
}
void emit(hw_board_event_type_t type){
    const hw_board_event_t event{type,esp_timer_get_time()};
    if(xQueueSend(events,&event,0)==pdTRUE)return;
    dropped.fetch_add(1);
    // Overflow cancels a held interaction rather than losing its release forever.
    xQueueReset(events);
    const hw_board_event_t cancel{HW_BOARD_INPUT_CANCEL,event.monotonic_us};
    xQueueSend(events,&cancel,0);
    ESP_LOGW(TAG,"Input queue overflow; canceled pending interaction");
}
void poll_inputs(void*){
    int stable=1,candidate=gpio_get_level(BOOT_PIN);
    hw::buttons::SideA sideA;
    int64_t changed=esp_timer_get_time(),last_pmu=0;
    for(;;){
        const int level=gpio_get_level(BOOT_PIN);
        const int64_t now=esp_timer_get_time();
        if(level!=candidate){candidate=level;changed=now;}
        if(candidate!=stable&&now-changed>=40000){
            stable=candidate;
            if(!stable){if(sideA.press(changed,screen_awake.load())==hw::buttons::Action::Wake)emit(HW_BOARD_TOUCH_WAKE);else emit(HW_BOARD_A_DOWN);}
            else {const auto action=sideA.release(changed);if(action==hw::buttons::Action::Tap)emit(HW_BOARD_A_TAP);else if(action==hw::buttons::Action::TalkEnd)emit(HW_BOARD_BOOT_RELEASE);}
        }
        if(!stable&&!candidate&&sideA.held(now)==hw::buttons::Action::TalkStart)emit(HW_BOARD_BOOT_PRESS);
        if(status.pmu_available&&now-last_pmu>=(screen_awake.load()?80000:200000)){
            last_pmu=now;uint8_t flags=0;
            BusLock lock;
            if(lock&&read(pmu,PMU_KEY_STATUS,&flags,1)==ESP_OK){
                const uint8_t handled=flags&(PMU_SHORT|PMU_LONG);
                if(handled&&write(pmu,PMU_KEY_STATUS,handled)==ESP_OK){
                    // A long hold never also emits a short action from this read.
                    emit((handled&PMU_LONG)?HW_BOARD_PWR_LONG:HW_BOARD_PWR_SHORT);
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(screen_awake.load()?10:20));
    }
}
esp_err_t init_pmu(){
    esp_err_t ret=attach(PMU_ADDRESS,&pmu);if(ret!=ESP_OK)return ret;
    uint8_t id=0;ret=read(pmu,PMU_ID_REG,&id,1);
    if(ret!=ESP_OK)return ret;
    if(id!=PMU_ID)return ESP_ERR_NOT_FOUND;
    // Preserve charging limits, temperature monitoring, rails and long-off timing.
    ret=update(pmu,PMU_KEY_ENABLE,PMU_SHORT|PMU_LONG);
    if(ret!=ESP_OK)return ret;
    uint8_t flags=0;ret=read(pmu,PMU_KEY_STATUS,&flags,1);
    if(ret==ESP_OK&&flags&(PMU_SHORT|PMU_LONG))ret=write(pmu,PMU_KEY_STATUS,flags&(PMU_SHORT|PMU_LONG));
    uint8_t poweroff=0,timing=0;
    if(read(pmu,0x22,&poweroff,1)==ESP_OK&&read(pmu,0x27,&timing,1)==ESP_OK)ESP_LOGI(TAG,"Preserved PMU power config: 22=%02x 27=%02x",poweroff,timing);
    return ret;
}
hw::MotionIo motion_io(){return {nullptr,[](void*,uint8_t r,uint8_t* p,size_t n){return read(imu.dev_handle,r,p,n)==ESP_OK;},[](void*,uint8_t r,uint8_t v){return write(imu.dev_handle,r,v)==ESP_OK;},[](void*,unsigned ms){vTaskDelay(pdMS_TO_TICKS(ms));},[](void*)->int64_t{return esp_timer_get_time();}};}
esp_err_t init_imu(){
    // Reuse the bus without leaking a handle after a partial startup failure.
    if(imu.dev_handle){i2c_master_bus_rm_device(imu.dev_handle);imu.dev_handle=nullptr;}
    liveAccel.reset();
    const auto bus=bsp_i2c_get_handle();
    uint8_t address=0;
    for(const uint8_t candidate:{uint8_t(QMI8658_ADDRESS_HIGH),uint8_t(QMI8658_ADDRESS_LOW)})if(i2c_master_probe(bus,candidate,I2C_TIMEOUT_MS)==ESP_OK){address=candidate;break;}
    if(!address)return ESP_ERR_NOT_FOUND;
    esp_err_t ret=qmi8658_init(&imu,bus,address);if(ret!=ESP_OK)return ret;
    ret=qmi8658_enable_sensors(&imu,0);if(ret!=ESP_OK)return ret;
    ret=qmi8658_set_accel_range(&imu,QMI8658_ACCEL_RANGE_4G);if(ret!=ESP_OK)return ret;
    ret=qmi8658_set_accel_odr(&imu,QMI8658_ACCEL_ODR_62_5HZ);if(ret!=ESP_OK)return ret;
    qmi8658_set_accel_unit_mps2(&imu,true);
    // Gyro stays off. FIFO retains 62.5-Hz acceleration while the CPU sleeps.
    const hw::MotionIo io{nullptr,[](void*,uint8_t r,uint8_t* p,size_t n){return read(imu.dev_handle,r,p,n)==ESP_OK;},[](void*,uint8_t r,uint8_t v){return write(imu.dev_handle,r,v)==ESP_OK;},[](void*,unsigned ms){vTaskDelay(pdMS_TO_TICKS(ms));},[](void*)->int64_t{return esp_timer_get_time();}};
    if(!motionFifo.begin(io))ESP_LOGW(TAG,"FIFO unavailable; retaining live polling and disabling idle light sleep");
    return qmi8658_enable_sensors(&imu,QMI8658_ENABLE_ACCEL);
}
bool leap(int year){return year%4==0&&(year%100!=0||year%400==0);}
int month_days(int year,int month){constexpr int lengths[]={31,28,31,30,31,30,31,31,30,31,30,31};return lengths[month-1]+(month==2&&leap(year));}
bool bcd(uint8_t value,int maximum,int *out){const int n=(value>>4)*10+(value&15);if((value&15)>9||(value>>4)>9||n>maximum)return false;*out=n;return true;}
uint8_t encode(int n){return static_cast<uint8_t>(((n/10)<<4)|(n%10));}
int64_t epoch_seconds(int year,int month,int day,int hour,int minute,int second){
    int64_t days=0;for(int y=1970;y<year;y++)days+=leap(y)?366:365;
    for(int m=1;m<month;m++)days+=month_days(year,m);
    return ((days+day-1)*24+hour)*3600+minute*60+second;
}
}

extern "C" esp_err_t hw_board_init(void){
    if(initialized)return ESP_ERR_INVALID_STATE;
    events=xQueueCreate(24,sizeof(hw_board_event_t));bus_mutex=xSemaphoreCreateMutex();
    if(!events||!bus_mutex)return ESP_ERR_NO_MEM;
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
    bsp_display_cfg_t displayConfig{};
    displayConfig.lvgl_port_cfg=ESP_LVGL_PORT_INIT_CONFIG();
    // Rounded/clipped map layers require more than the BSP default 7 KiB.
    // Keep the stack internal: UI hooks can perform flash-backed checkpoints.
    displayConfig.lvgl_port_cfg.task_stack=16*1024;
    displayConfig.lvgl_port_cfg.task_priority=3; // Input/logic tasks can preempt drawing.
    displayConfig.buffer_size=BSP_LCD_DRAW_BUFF_SIZE;
    displayConfig.double_buffer=BSP_LCD_DRAW_BUFF_DOUBLE;
    displayConfig.flags.buff_dma=true;displayConfig.flags.buff_spiram=true;
    if(!bsp_display_start_with_config(&displayConfig))return ESP_FAIL;
#else
    if(!bsp_display_start())return ESP_FAIL;
#endif
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
    if(bsp_display_lock(200)){
      auto* input=bsp_display_get_input_dev();auto* touch=bsp_display_get_touch_handle();
      if(input&&touch){
        originalTouchRead=lv_indev_get_read_cb(input);lv_indev_set_read_cb(input,touchRead);
        originalTouchInterrupt=touch->config.interrupt_callback;
        if(esp_lcd_touch_register_interrupt_callback(touch,touchInterrupt)!=ESP_OK)ESP_LOGW(TAG,"Tap wake IRQ unavailable");
        if(esp_sleep_enable_gpio_wakeup()!=ESP_OK)ESP_LOGW(TAG,"Touch light-sleep wake unavailable");
      }
      bsp_display_unlock();
    }
#endif
    const auto bus=bsp_i2c_get_handle();
    status.revision=i2c_master_probe(bus,0x15,I2C_TIMEOUT_MS)==ESP_OK?2:i2c_master_probe(bus,0x38,I2C_TIMEOUT_MS)==ESP_OK?1:0;
#if CONFIG_HEARTHWILD_BOARD_V1
    if(status.revision!=1){ESP_LOGE(TAG,"Expected V1 FT3168 board; revision check failed");return ESP_ERR_INVALID_STATE;}
#elif CONFIG_HEARTHWILD_BOARD_V2
    if(status.revision!=2){ESP_LOGE(TAG,"Expected V2 CST820 board; revision check failed");return ESP_ERR_INVALID_STATE;}
#endif
    if(status.revision==0)return ESP_ERR_NOT_FOUND;
    nvs_handle_t displayPrefs=0;if(nvs_open("hw_display",NVS_READONLY,&displayPrefs)==ESP_OK){uint8_t saved=0;if(nvs_get_u8(displayPrefs,"brightness",&saved)==ESP_OK&&saved>=10&&saved<=100)screenBrightness=saved;nvs_close(displayPrefs);}
    ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_display_brightness_set(0));
    esp_err_t ret=init_pmu();status.pmu_available=ret==ESP_OK;if(ret!=ESP_OK)ESP_LOGW(TAG,"PMU unavailable: %s",esp_err_to_name(ret));
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
    // Published 2.06 schematic: GPIO18 sinks the motor transistor, ALDO3 is
    // its 3.0 V supply. Never run it continuously or touch charger settings.
    gpio_config_t motor{};motor.pin_bit_mask=1ULL<<MOTOR_PIN;motor.mode=GPIO_MODE_OUTPUT;
    if(gpio_config(&motor)==ESP_OK){gpio_set_level(MOTOR_PIN,0);
      uint8_t voltage=0;
      motor_ready=status.pmu_available&&read(pmu,0x94,&voltage,1)==ESP_OK&&
        write(pmu,0x94,(voltage&0xe0)|25)==ESP_OK&&update(pmu,0x90,0x04)==ESP_OK;
    }
    if(motor_ready){
      motor_mutex=xSemaphoreCreateMutex();esp_timer_create_args_t timer{};timer.callback=motorExpire;timer.name="hw_haptic";
      if(!motor_mutex||esp_timer_create(&timer,&motor_timer)!=ESP_OK){
        motor_ready=false;if(motor_mutex){vSemaphoreDelete(motor_mutex);motor_mutex=nullptr;}ESP_LOGW(TAG,"Haptic timer unavailable");
      }
    }
    status.revision=206;
#endif
    // Do not call vendor RTC init: it rewrites oscillator configuration and uses
    // a 1970 year offset. Preserve existing bytes; only our explicit set trusts them.
    rtc.bus_handle=bus;ret=attach(PCF85063A_ADDRESS,&rtc.dev_handle);status.rtc_available=ret==ESP_OK;
    if(ret!=ESP_OK)ESP_LOGW(TAG,"RTC unavailable: %s",esp_err_to_name(ret));
    ret=init_imu();status.imu_available=ret==ESP_OK;motionAvailable=status.imu_available;motionRecovery.started(esp_timer_get_time());if(ret!=ESP_OK)ESP_LOGW(TAG,"IMU unavailable; steps disabled: %s",esp_err_to_name(ret));
    gpio_config_t input{};input.pin_bit_mask=1ULL<<BOOT_PIN;input.mode=GPIO_MODE_INPUT;input.pull_up_en=GPIO_PULLUP_ENABLE;
    ret=gpio_config(&input);if(ret!=ESP_OK)return ret;
    initialized=true;
    if(xTaskCreate(poll_inputs,"hw_inputs",3072,nullptr,6,nullptr)!=pdPASS){initialized=false;return ESP_ERR_NO_MEM;}
    ESP_LOGI(TAG,"Board ready: revision=%d PMU=%d RTC=%d IMU=%d",status.revision,status.pmu_available,status.rtc_available,status.imu_available);
    return ESP_OK;
}
extern "C" bool hw_board_poll_event(hw_board_event_t *event,uint32_t timeout_ms){
 if(!initialized||!event)return false;
 if(touchWakePending.exchange(false)&&!screen_awake.load()){*event={HW_BOARD_TOUCH_WAKE,esp_timer_get_time()};if(nightMaintenanceBoot)nightUserWake=true;return true;}
 const bool received=xQueueReceive(events,event,pdMS_TO_TICKS(timeout_ms))==pdTRUE;
 if(received&&nightMaintenanceBoot&&(event->type==HW_BOARD_PWR_SHORT||event->type==HW_BOARD_A_TAP||event->type==HW_BOARD_BOOT_PRESS||event->type==HW_BOARD_TOUCH_WAKE))nightUserWake=true;
 return received;
}
extern "C" bool hw_board_gui_lock(uint32_t timeout_ms){return initialized&&bsp_display_lock(timeout_ms);}
extern "C" void hw_board_gui_unlock(void){bsp_display_unlock();}
extern "C" esp_err_t hw_board_set_screen_awake(bool awake){
    if(!initialized)return ESP_ERR_INVALID_STATE;
    if(!bsp_display_lock(200))return ESP_ERR_TIMEOUT;

    if(awake){
        // Keep the panel dark until the complete new frame has been submitted.
        // The BSP brightness command uses the same serialized LCD IO, so it
        // follows pending pixel transfers rather than exposing a striped redraw.
        if(auto display=lv_display_get_default()){
            lv_obj_invalidate(lv_display_get_screen_active(display));
            lv_refr_now(display);
        }
    }
    const esp_err_t ret=bsp_display_brightness_set(awake?screenBrightness.load():0);
    if(ret==ESP_OK){
        if(auto input=bsp_display_get_input_dev()){
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
          if(awake&&!screen_awake.load()){touchWakeGate.arm();lv_indev_set_mode(input,LV_INDEV_MODE_TIMER);lv_indev_reset(input,nullptr);}
#endif
          lv_indev_enable(input,awake);
        }
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
        if(awake)gpio_wakeup_disable(BSP_LCD_TOUCH_INT);
        else gpio_wakeup_enable(BSP_LCD_TOUCH_INT,GPIO_INTR_LOW_LEVEL);
#endif
        if(awake)lvgl_port_resume();else lvgl_port_stop();
        screen_awake.store(awake);screen_dimmed=false;
    }
    bsp_display_unlock();
    return ret;
}
extern "C" esp_err_t hw_board_set_screen_dimmed(bool dimmed){
    if(!initialized||!screen_awake.load())return ESP_ERR_INVALID_STATE;
    if(dimmed==screen_dimmed.load())return ESP_OK;
    if(!bsp_display_lock(200))return ESP_ERR_TIMEOUT;
    const auto ret=bsp_display_brightness_set(dimmed?std::max(5u,screenBrightness.load()*30/100):screenBrightness.load());
    if(ret==ESP_OK)screen_dimmed=dimmed;
    bsp_display_unlock();return ret;
}
extern "C" hw_board_status_t hw_board_status(void){auto result=status;result.imu_available=motionAvailable.load();result.display_awake=screen_awake.load();result.dropped_events=dropped.load();return result;}
extern "C" i2c_master_bus_handle_t hw_board_i2c_handle(void){return bsp_i2c_get_handle();}
extern "C" unsigned hw_board_get_brightness(void){return screenBrightness.load();}
extern "C" esp_err_t hw_board_set_brightness(unsigned percent,bool persist){
 if(percent<10||percent>100)return ESP_ERR_INVALID_ARG;
 if(persist){nvs_handle_t prefs=0;auto ret=nvs_open("hw_display",NVS_READWRITE,&prefs);if(ret!=ESP_OK)return ret;ret=nvs_set_u8(prefs,"brightness",percent);if(ret==ESP_OK)ret=nvs_commit(prefs);uint8_t confirmed=0;if(ret==ESP_OK)ret=nvs_get_u8(prefs,"brightness",&confirmed);nvs_close(prefs);if(ret!=ESP_OK)return ret;if(confirmed!=percent)return ESP_ERR_INVALID_RESPONSE;}
 screenBrightness=percent;if(!screen_awake.load())return ESP_OK;
 return bsp_display_brightness_set(screen_dimmed.load()?std::max(5u,percent*30/100):percent);
}
extern "C" bool hw_board_motion_buffered(void){return bufferedReady.load();}
extern "C" const char* hw_board_motion_state(void){
 if(motionPaused)return "Paused for sleep";
 if(!motionAvailable)return "Sensor unavailable";
 const auto at=motionLastSample.load();if(!at||esp_timer_get_time()-at>5000000)return "Waiting / retrying";
 return bufferedReady?"Buffered / receiving":"Live / receiving";
}
extern "C" unsigned hw_board_read_motion_batch(hw_accel_sample_t* samples,unsigned capacity){
 if(motionPaused||!samples||!capacity)return 0;
 BusLock lock;if(!lock){bufferedReady=false;return 0;}
 const auto now=esp_timer_get_time();
 if(motionRecovery.due(now,motionPaused)){
  motionRecovery.attempted(now);bufferedReady=false;
  if(motionAvailable)motionFifo.stop();
  const auto ret=init_imu();motionAvailable=ret==ESP_OK;
  ESP_LOGW(TAG,"Motion recovery: %s",esp_err_to_name(ret));
 }
 if(!motionAvailable)return 0;
 static hw::BufferedAccel raw[64];unsigned n=0;
 if(motionFifo.enabled())n=motionFifo.drain(raw,std::min(capacity,64u));
 // Switch immediately to acceleration-only polling after a FIFO failure.
 if(!motionFifo.enabled()){bufferedReady=false;if(liveAccel.sample(motion_io(),raw[0]))n=1;}
 else bufferedReady=motionFifo.healthy();
 for(unsigned i=0;i<n;++i){const auto& v=raw[i];samples[i]={v.x*9.80665f/8192,v.y*9.80665f/8192,v.z*9.80665f/8192,v.us,static_cast<uint32_t>(v.us/16000),v.gap};}
 if(n){motionRecovery.received(now);motionLastSample=now;}
 return n;
}
extern "C" esp_err_t hw_board_read_accel(hw_accel_sample_t *sample){
 if(!sample)return ESP_ERR_INVALID_ARG;
 if(!motionAvailable||motionPaused)return ESP_ERR_NOT_SUPPORTED;
 BusLock lock;if(!lock)return ESP_ERR_TIMEOUT;
 hw::BufferedAccel raw{};if(!liveAccel.sample(motion_io(),raw))return ESP_ERR_NOT_FOUND;
 *sample={raw.x*9.80665f/8192,raw.y*9.80665f/8192,raw.z*9.80665f/8192,raw.us,static_cast<uint32_t>(raw.us/16000),raw.gap};return ESP_OK;
}
extern "C" esp_err_t hw_board_rtc_read(int64_t *unix_ms,bool *valid){
    if(!unix_ms||!valid)return ESP_ERR_INVALID_ARG;
    *valid=false;*unix_ms=0;
    if(!status.rtc_available)return ESP_ERR_NOT_SUPPORTED;
    BusLock lock;if(!lock)return ESP_ERR_TIMEOUT;
    uint8_t control=0,marker=0,raw[7]{};esp_err_t ret=read(rtc.dev_handle,0x00,&control,1);if(ret!=ESP_OK)return ret;
    ret=read(rtc.dev_handle,RTC_ENCODING_REG,&marker,1);if(ret!=ESP_OK)return ret;
    ret=read(rtc.dev_handle,0x04,raw,sizeof(raw));if(ret!=ESP_OK)return ret;
    if(marker!=RTC_ENCODING_2000||(control&0x22)||(raw[0]&0x80))return ESP_OK; // STOP, 12h, or oscillator-stop.
    int sec=0,min=0,hour=0,day=0,month=0,year=0;
    if(!bcd(raw[0]&0x7f,59,&sec)||!bcd(raw[1]&0x7f,59,&min)||!bcd(raw[2]&0x3f,23,&hour)||!bcd(raw[3]&0x3f,31,&day)||!bcd(raw[5]&0x1f,12,&month)||!bcd(raw[6],99,&year))return ESP_OK;
    year+=2000;if(month<1||day<1||day>month_days(year,month)||(raw[4]&0x07)>6)return ESP_OK;
    *unix_ms=epoch_seconds(year,month,day,hour,min,sec)*1000;*valid=true;return ESP_OK;
}
extern "C" esp_err_t hw_board_rtc_set(int64_t unix_ms){
    if(unix_ms<946684800000LL||unix_ms>=4102444800000LL)return ESP_ERR_INVALID_ARG;
    if(!status.rtc_available)return ESP_ERR_NOT_SUPPORTED;
    const time_t seconds=static_cast<time_t>(unix_ms/1000);tm calendar{};if(!gmtime_r(&seconds,&calendar))return ESP_ERR_INVALID_ARG;
    BusLock lock;if(!lock)return ESP_ERR_TIMEOUT;
    esp_err_t ret=write(rtc.dev_handle,RTC_ENCODING_REG,0);if(ret!=ESP_OK)return ret;
    ret=update(rtc.dev_handle,0x00,0,0x22);if(ret!=ESP_OK)return ret; // Explicit initialization selects running 24h.
    const uint8_t bytes[]={0x04,encode(calendar.tm_sec),encode(calendar.tm_min),encode(calendar.tm_hour),encode(calendar.tm_mday),encode(calendar.tm_wday),encode(calendar.tm_mon+1),encode(calendar.tm_year-100)};
    ret=i2c_master_transmit(rtc.dev_handle,bytes,sizeof(bytes),I2C_TIMEOUT_MS);if(ret!=ESP_OK)return ret;
    uint8_t verify[7]{};ret=read(rtc.dev_handle,0x04,verify,sizeof(verify));if(ret!=ESP_OK)return ret;
    if(std::memcmp(bytes+1,verify,7)!=0)return ESP_ERR_INVALID_RESPONSE;
    return write(rtc.dev_handle,RTC_ENCODING_REG,RTC_ENCODING_2000);
}
extern "C" esp_err_t hw_board_battery(hw_board_battery_t *battery){
    if(!battery)return ESP_ERR_INVALID_ARG;
    *battery={false,false,false,false,-1,0,false};
    if(!status.pmu_available)return ESP_ERR_NOT_SUPPORTED;
    BusLock lock;if(!lock)return ESP_ERR_TIMEOUT;
    uint8_t flags[2]{},percent=0,adc=0;esp_err_t ret=read(pmu,0x00,flags,sizeof(flags));if(ret!=ESP_OK)return ret;
    battery->available=true;battery->present=flags[0]&0x08;battery->usb_present=(flags[0]&0x20)&&!(flags[1]&0x08);battery->charging=((flags[1]>>5)&7)==1;
    if(battery->present&&read(pmu,0xa4,&percent,1)==ESP_OK&&percent<=100)battery->percent=percent;
    if(battery->present&&read(pmu,0x30,&adc,1)==ESP_OK&&(adc&1)){uint8_t volts[2]{};if(read(pmu,0x34,volts,2)==ESP_OK){battery->millivolts=((volts[0]&0x1f)<<8)|volts[1];battery->voltage_valid=true;}}
    return ESP_OK;
}
extern "C" esp_err_t hw_board_power_off(void){
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
    (void)hw_board_vibrate(0);
#endif
    if(!status.pmu_available)return ESP_ERR_NOT_SUPPORTED;
    BusLock lock;if(!lock)return ESP_ERR_TIMEOUT;
    return update(pmu,0x10,0x01);
}

extern "C" esp_err_t hw_board_vibrate(unsigned duration_ms){
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
 if(!initialized||!motor_ready||!motor_mutex||!motor_timer)return ESP_ERR_INVALID_STATE;
 if(xSemaphoreTake(motor_mutex,pdMS_TO_TICKS(10))!=pdTRUE)return ESP_ERR_TIMEOUT;
 (void)esp_timer_stop(motor_timer);
 const unsigned duration=std::min(duration_ms,200u);
 motor_until.store(duration?esp_timer_get_time()+duration*1000:0);
 gpio_set_level(MOTOR_PIN,duration?1:0);
 const auto result=duration?esp_timer_start_once(motor_timer,duration*1000):ESP_OK;
 if(result!=ESP_OK){motor_until.store(0);gpio_set_level(MOTOR_PIN,0);}
 xSemaphoreGive(motor_mutex);return result;
#else
 (void)duration_ms;return ESP_ERR_NOT_SUPPORTED;
#endif
}

extern "C" bool hw_board_overnight_user_wake(void){return nightUserWake;}
extern "C" bool hw_board_overnight_maintenance_boot(void){return nightMaintenanceBoot&&!nightUserWake;}
extern "C" esp_err_t hw_board_motion_pause(bool paused){
 if(!motionAvailable)return ESP_ERR_NOT_SUPPORTED;
 BusLock lock;if(!lock)return ESP_ERR_TIMEOUT;
 if(motionPaused==paused)return ESP_OK;
 if(!paused){const hw::MotionIo io{nullptr,[](void*,uint8_t r,uint8_t* p,size_t n){return read(imu.dev_handle,r,p,n)==ESP_OK;},[](void*,uint8_t r,uint8_t v){return write(imu.dev_handle,r,v)==ESP_OK;},[](void*,unsigned ms){vTaskDelay(pdMS_TO_TICKS(ms));},[](void*)->int64_t{return esp_timer_get_time();}};motionFifo.begin(io);}
 const auto result=qmi8658_enable_sensors(&imu,paused?0:QMI8658_ENABLE_ACCEL);
 if(result==ESP_OK){if(paused)motionFifo.stop();motionPaused=paused;bufferedReady=false;liveAccel.reset();motionRecovery.started(esp_timer_get_time());motionLastSample=0;}return result;
}
extern "C" esp_err_t hw_board_overnight_sleep(unsigned seconds,bool plugged){
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
 if(!seconds||!status.rtc_available)return ESP_ERR_INVALID_STATE;
 int64_t ms=0;bool valid=false;if(hw_board_rtc_read(&ms,&valid)!=ESP_OK||!valid)return ESP_ERR_INVALID_STATE;
 // Published schematic: PWR pulls PWRON low, releasing its inverter; SYS_OUT
 // on RTC-capable GPIO10 goes high. Never use the non-RTC PMIC IRQ net.
 rtc_gpio_init(GPIO_NUM_10);rtc_gpio_set_direction(GPIO_NUM_10,RTC_GPIO_MODE_INPUT_ONLY);
 if(rtc_gpio_get_level(GPIO_NUM_10))return ESP_ERR_INVALID_STATE;
 auto err=esp_sleep_enable_ext0_wakeup(GPIO_NUM_10,1);if(err!=ESP_OK)return err;
 err=esp_sleep_enable_timer_wakeup(uint64_t(std::min(seconds,300u))*1000000);if(err!=ESP_OK)return err;
 if(hw_board_set_screen_awake(false)!=ESP_OK)return ESP_FAIL;
 if(hw_board_motion_pause(true)!=ESP_OK)return ESP_FAIL;
 (void)hw_board_vibrate(0);gpio_set_level(BSP_POWER_AMP_IO,0);
 nightContext={NIGHT_MAGIC,ms/1000+seconds,plugged?ms/1000+std::min(seconds,1800u):ms/1000};
 ESP_LOGI(TAG,"Overnight deep sleep: %u seconds to wake, charger probe <=300s",seconds);
 esp_deep_sleep_start();return ESP_FAIL;
#else
 (void)seconds;(void)plugged;return ESP_ERR_NOT_SUPPORTED;
#endif
}
extern "C" void hw_board_overnight_boot(void){
#if CONFIG_HEARTHWILD_BOARD_WATCH_206
 const auto cause=esp_sleep_get_wakeup_cause();
 if(nightContext.magic!=NIGHT_MAGIC)return;
 if(cause==ESP_SLEEP_WAKEUP_EXT0){nightUserWake=true;nightContext.magic=0;rtc_gpio_deinit(GPIO_NUM_10);return;}
 if(cause!=ESP_SLEEP_WAKEUP_TIMER){nightContext.magic=0;return;}
 // No screen, IMU, audio, game, filesystem or Wi-Fi startup for battery probes.
 if(bsp_i2c_init()!=ESP_OK){nightContext.magic=0;return;}
 bus_mutex=xSemaphoreCreateMutex();bool attached=false;int64_t ms=0;bool valid=false;uint8_t flags[2]{};
 if(bus_mutex&&attach(PCF85063A_ADDRESS,&rtc.dev_handle)==ESP_OK){status.rtc_available=true;attached=true;hw_board_rtc_read(&ms,&valid);}
 i2c_master_dev_handle_t probe=nullptr;const bool powerOk=attach(PMU_ADDRESS,&probe)==ESP_OK&&read(probe,0x00,flags,2)==ESP_OK;
 const bool plugged=powerOk&&(flags[0]&0x20)&&!(flags[1]&0x08);
 if(probe)i2c_master_bus_rm_device(probe);
 if(attached)i2c_master_bus_rm_device(rtc.dev_handle);
 rtc.dev_handle=nullptr;status.rtc_available=false;if(bus_mutex){vSemaphoreDelete(bus_mutex);bus_mutex=nullptr;}
 const auto decision=hw::nightProbe(ms/1000,nightContext.untilRaw,valid,plugged,nightContext.serviceAfter);
 if(decision==hw::NightProbeAction::Resume){nightContext.magic=0;return;}
 if(decision==hw::NightProbeAction::ChargerService){nightMaintenanceBoot=true;return;}
 // Failed charger read is retried at the next bounded timer wake, not treated
 // as a reason to run the game all night. PWR can always wake the CPU.
 esp_sleep_enable_ext0_wakeup(GPIO_NUM_10,1);
 esp_sleep_enable_timer_wakeup(uint64_t(std::min<int64_t>(300,nightContext.untilRaw-ms/1000))*1000000);
 esp_deep_sleep_start();
#endif
}
