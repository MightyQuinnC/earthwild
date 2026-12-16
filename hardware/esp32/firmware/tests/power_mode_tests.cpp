#include "esp_pm.h"
#include "../runtime/power_mode.hpp"
#include <cassert>
#include <cstdio>
unsigned lockCount=0;bool failConfig=false;esp_pm_config_t observed{};
int main(int argc,char**){for(unsigned bits=0;bits<16;++bits)assert(hw::needsPerformance(bits&1,bits&2,bits&4,bits&8)==(bits!=0));failConfig=argc>1;const bool ok=hw::power_init();assert(ok==!failConfig);assert(observed.max_freq_mhz==240&&observed.min_freq_mhz==40&&observed.light_sleep_enable);
 if(failConfig){assert(!lockCount);hw::power_set_active(true);hw::power_set_motion_ready(true);hw::PowerBoost b;assert(!lockCount);}
 else{
  assert(lockCount==3);hw::power_set_active(false);assert(lockCount==1); // Sensor not yet proven: sleep is inhibited.
  hw::power_set_motion_ready(true);assert(!lockCount);hw::power_set_motion_ready(true);assert(!lockCount);
  {hw::PowerBoost one;assert(lockCount==2);{hw::PowerBoost two;assert(lockCount==4);}assert(lockCount==2);}assert(!lockCount);
  hw::power_set_motion_ready(false);assert(lockCount==1);hw::power_set_motion_ready(false);assert(lockCount==1);
  hw::power_set_active(true);hw::power_set_active(true);assert(lockCount==3);hw::power_set_motion_ready(true);assert(lockCount==2);hw::power_set_active(false);assert(!lockCount);
 }
 puts("PASS automatic light sleep with healthy FIFO only; display/audio/network leases inhibit sleep; 40/240MHz, nested leases, idempotence and safe configuration failure");}
