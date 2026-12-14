#include "../runtime/platform_clock.hpp"
#include <cassert>
#include <cstdio>
using namespace hw;
int main(){
 auto s=hearthwild::createGame(7,720);s.totalSteps=12345;PlatformProfile p{};syncDailySteps(p,s);assert(dailySteps(p,s)==0&&p.stepDayBaseline==12345);
 s.totalSteps+=321;assert(dailySteps(p,s)==321);syncDailySteps(p,s);assert(dailySteps(p,s)==321);
 std::vector<std::uint8_t> data;assert(encodePlatformProfile(p,data));PlatformProfile loaded{};assert(decodePlatformProfile(data.data(),data.size(),loaded));assert(dailySteps(loaded,s)==321);
 s.wallMinute=1440;assert(dailySteps(loaded,s)==0);syncDailySteps(loaded,s);s.totalSteps+=15;assert(dailySteps(loaded,s)==15&&s.totalSteps==12681);
 s.totalSteps=5;syncDailySteps(loaded,s);assert(dailySteps(loaded,s)==0);assert(encodePlatformProfile(loaded,data));data[152]^=1;assert(!decodePlatformProfile(data.data(),data.size(),loaded));
 puts("PASS daily steps baseline, lifetime retention, saved reload, local-midnight reset, counter rollback guard and profile CRC");
}
