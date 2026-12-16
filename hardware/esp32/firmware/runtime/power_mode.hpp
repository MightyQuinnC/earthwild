#pragma once
namespace hw {
// Automatic light sleep is gated by display/activity locks and a healthy motion FIFO.
bool power_init();
void power_set_active(bool);
void power_set_motion_ready(bool);
bool power_sleep_supported();
void power_acquire();
void power_release();
struct PowerBoost {PowerBoost(){power_acquire();}~PowerBoost(){power_release();}PowerBoost(const PowerBoost&)=delete;PowerBoost&operator=(const PowerBoost&)=delete;};
inline bool needsPerformance(bool display,bool voice,bool sound,bool network){return display||voice||sound||network;}
}
