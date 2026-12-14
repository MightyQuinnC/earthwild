#include "esp_pm.h"
#include "../runtime/power_mode.hpp"
#include <cassert>
#include <cstdio>
unsigned lockCount=0;bool failConfig=false;esp_pm_config_t observed{};
int main(int argc,char**){for(unsigned bits=0;bits<16;++bits)assert(hw::needsPerformance(bits&1,bits&2,bits&4,bits&8)==(bits!=0));failConfig=argc>1;const bool ok=hw::power_init();assert(ok==!failConfig);assert(observed.max_freq_mhz==240&&observed.min_freq_mhz==80&&!observed.light_sleep_enable);if(failConfig){assert(!lockCount);hw::power_set_active(true);hw::PowerBoost b;assert(!lockCount);}else{assert(lockCount==1);hw::power_set_active(false);assert(!lockCount);hw::power_set_active(false);assert(!lockCount);{hw::PowerBoost one;assert(lockCount==1);{hw::PowerBoost two;assert(lockCount==2);}assert(lockCount==1);}assert(!lockCount);hw::power_set_active(true);hw::power_set_active(true);assert(lockCount==1);hw::power_set_active(false);assert(!lockCount);}puts("PASS idle 80/active 240MHz, no deep/light sleep, sound/voice/network boosts, nested leases, idempotent transitions and safe configuration-failure fallback");}
