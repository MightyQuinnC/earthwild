#include "power_mode.hpp"
#include "esp_pm.h"
#include "esp_log.h"
namespace hw {namespace {esp_pm_lock_handle_t performance=nullptr,noSleep=nullptr,motionSafety=nullptr;bool active=false,motionReady=false;}
bool power_init(){
 if(esp_pm_lock_create(ESP_PM_CPU_FREQ_MAX,0,"earthwild_active",&performance)!=ESP_OK)return false;
 if(esp_pm_lock_create(ESP_PM_NO_LIGHT_SLEEP,0,"earthwild_busy",&noSleep)!=ESP_OK){esp_pm_lock_delete(performance);performance=nullptr;return false;}
 if(esp_pm_lock_create(ESP_PM_NO_LIGHT_SLEEP,0,"motion_fallback",&motionSafety)!=ESP_OK){esp_pm_lock_delete(noSleep);esp_pm_lock_delete(performance);noSleep=performance=nullptr;return false;}
 power_acquire();esp_pm_lock_acquire(motionSafety);active=true;motionReady=false;
 esp_pm_config_t cfg{};cfg.max_freq_mhz=240;cfg.min_freq_mhz=40;cfg.light_sleep_enable=true;
 const auto result=esp_pm_configure(&cfg);
 if(result!=ESP_OK){power_release();esp_pm_lock_release(motionSafety);esp_pm_lock_delete(performance);esp_pm_lock_delete(noSleep);esp_pm_lock_delete(motionSafety);performance=noSleep=motionSafety=nullptr;active=false;ESP_LOGW("hw_power","Automatic sleep unavailable; retaining default speed");return false;}
 ESP_LOGI("hw_power","Active 240 MHz; idle 40 MHz; automatic light sleep only with healthy buffered motion");return true;
}
void power_acquire(){if(performance){esp_pm_lock_acquire(noSleep);esp_pm_lock_acquire(performance);}}
void power_release(){if(performance){esp_pm_lock_release(performance);esp_pm_lock_release(noSleep);}}
void power_set_active(bool yes){if(!performance||yes==active)return;if(yes)power_acquire();else power_release();active=yes;}
bool power_sleep_supported(){return performance&&noSleep&&motionSafety;}
void power_set_motion_ready(bool yes){if(!motionSafety||yes==motionReady)return;if(yes)esp_pm_lock_release(motionSafety);else esp_pm_lock_acquire(motionSafety);motionReady=yes;}
}
