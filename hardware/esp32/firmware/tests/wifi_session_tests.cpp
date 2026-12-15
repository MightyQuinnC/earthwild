#include "../runtime/wifi_session_policy.hpp"
#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstdio>
using namespace hearthwild;
int main(){
 std::uint64_t night=0;const std::uint64_t day=20000*1440ull,never=~std::uint64_t(0);
 assert(!hw::automaticUpdateNight(day+119,1320,360,true,never,night));assert(hw::automaticUpdateNight(day+120,1320,360,true,never,night)&&night==19999);assert(!hw::automaticUpdateNight(day+121,1320,360,true,night,night));assert(!hw::automaticUpdateNight(day+120,1320,360,false,never,night));assert(!hw::automaticUpdateNight(day+360,1320,360,true,never,night));assert(hw::automaticUpdateNight(day+1440+120,1320,360,true,19999,night)&&night==20000);
 assert(hw::automaticUpdateNight(day+14*60,8*60,20*60,true,never,night)&&night==20000);assert(!hw::automaticUpdateNight(day,0,0,true,never,night));
 auto s=createGame(17,day+20*60);s.monsters[0].hp=1;s.monsters[0].mp=0;s.monsters[0].wakeLockedUntilMinute=day+22*60;sealState(s);assert(act(s,{ActionKind::Rest,0})&&s.monsters[0].sleeping&&!s.monsters[0].wakeLockedUntilMinute&&s.monsters[0].hp==1);assert(advanceTime(s,s.wallMinute+60,3600));assert(s.monsters[0].hp>1&&s.monsters[0].sleepMinutes==60);assert(act(s,{ActionKind::Wake,0}));const auto hp=s.monsters[0].hp;assert(act(s,{ActionKind::Sleep,0})&&s.monsters[0].hp==hp&&s.monsters[0].sleepMinutes==0);assert(advanceTime(s,s.wallMinute+1,3660)&&s.monsters[0].sleeping&&s.monsters[0].sleepMinutes==1&&validateState(s));
 puts("PASS sleep-midpoint once/night/reboot key/daytime-sleep scheduling; explicit early sleep/resleep overrides old wake lock, timed recovery continues without instant healing");
}
