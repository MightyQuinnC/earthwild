#pragma once
namespace hw {
// Frequency scaling only: no deep/light sleep, so IMU polling and RTC keep going.
bool power_init();
void power_set_active(bool);
void power_acquire();
void power_release();
struct PowerBoost {PowerBoost(){power_acquire();}~PowerBoost(){power_release();}PowerBoost(const PowerBoost&)=delete;PowerBoost&operator=(const PowerBoost&)=delete;};
inline bool needsPerformance(bool display,bool voice,bool sound,bool network){return display||voice||sound||network;}
}
