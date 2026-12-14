#include "power_mode.hpp"
#include "esp_pm.h"
#include "esp_log.h"
namespace hw {namespace {esp_pm_lock_handle_t performance=nullptr;bool active=false;}
bool power_init(){
 if(esp_pm_lock_create(ESP_PM_CPU_FREQ_MAX,0,"earthwild_active",&performance)!=ESP_OK)return false;
 if(esp_pm_lock_acquire(performance)!=ESP_OK){esp_pm_lock_delete(performance);performance=nullptr;return false;}
 active=true;esp_pm_config_t cfg{};cfg.max_freq_mhz=240;cfg.min_freq_mhz=40;cfg.light_sleep_enable=false;
 const auto result=esp_pm_configure(&cfg);
 if(result!=ESP_OK){esp_pm_lock_release(performance);esp_pm_lock_delete(performance);performance=nullptr;active=false;ESP_LOGW("hw_power","Frequency scaling unavailable; retaining default speed");return false;}
 ESP_LOGI("hw_power","Active 240 MHz; idle 40 MHz; no deep/light sleep");return true;
}
void power_acquire(){if(performance)esp_pm_lock_acquire(performance);}
void power_release(){if(performance)esp_pm_lock_release(performance);}
void power_set_active(bool yes){if(!performance||yes==active)return;if(yes)power_acquire();else power_release();active=yes;}
}
