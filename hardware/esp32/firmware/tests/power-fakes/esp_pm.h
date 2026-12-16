#pragma once
using esp_err_t=int;using esp_pm_lock_handle_t=void*;
constexpr int ESP_OK=0,ESP_FAIL=-1,ESP_PM_CPU_FREQ_MAX=1,ESP_PM_NO_LIGHT_SLEEP=2;
struct esp_pm_config_t{int max_freq_mhz,min_freq_mhz;bool light_sleep_enable;};
extern unsigned lockCount;extern bool failConfig;extern esp_pm_config_t observed;
inline int esp_pm_lock_create(int,int,const char*,void**out){static unsigned identity=0;*out=reinterpret_cast<void*>(static_cast<unsigned long>(++identity));return ESP_OK;}
inline int esp_pm_lock_acquire(void*){++lockCount;return ESP_OK;}
inline int esp_pm_lock_release(void*){--lockCount;return ESP_OK;}
inline int esp_pm_lock_delete(void*){return ESP_OK;}
inline int esp_pm_configure(const esp_pm_config_t*c){observed=*c;return failConfig?ESP_FAIL:ESP_OK;}
