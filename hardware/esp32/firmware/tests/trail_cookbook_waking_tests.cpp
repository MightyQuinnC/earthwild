#include "../runtime/home_supplies.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;using namespace hw;
int main(){
 auto sleeping=[](){auto s=createGame(19,22*60);auto& m=s.monsters[0];m.sleeping=1;m.earlySleep=1;m.sleepMinutes=0;m.sleepStartHp=m.hp;m.sleepStartMp=m.mp;m.hunger=m.playNeed=0;m.wakeLockedUntilMinute=0;sealState(s);return s;};
 auto night=sleeping();assert(advanceTime(night,30*60,480*60));assert(!night.monsters[0].sleeping&&night.monsters[0].hunger==15&&night.monsters[0].playNeed==20);const auto awake=night;assert(act(night,{ActionKind::Wake,0}).error==Error::Sleeping);assert(!std::memcmp(&night,&awake,sizeof(night)));
 auto nap=sleeping();assert(advanceTime(nap,23*60,60*60));assert(act(nap,{ActionKind::Wake,0}));assert(nap.monsters[0].hunger==0&&nap.monsters[0].playNeed==0);
 auto manual=sleeping();assert(advanceTime(manual,28*60,360*60));assert(act(manual,{ActionKind::Wake,0}));assert(manual.monsters[0].hunger==15&&manual.monsters[0].playNeed==20);
 auto calendar=sleeping();for(unsigned i=0;i<480;++i)assert(advanceCalendarMinute(calendar,calendar.wallMinute,calendar.wallMinute+1,calendar.elapsedSecond+60));assert(calendar.monsters[0].hunger==15&&calendar.monsters[0].playNeed==20);
 auto capped=sleeping();capped.monsters[0].hunger=95;capped.monsters[0].playNeed=99;sealState(capped);assert(advanceTime(capped,30*60,480*60));assert(capped.monsters[0].hunger==100&&capped.monsters[0].playNeed==100);
 struct Land{unsigned x,y;TrailLand type;unsigned food,wood,stone,dust,meat;};
 for(const auto land:{Land{3,4,TrailLand::Forest,2,4,0,0,1},Land{3,3,TrailLand::Meadow,4,2,0,0,1},Land{6,5,TrailLand::Mountain,0,0,4,2,1},Land{6,2,TrailLand::Desert,1,0,2,4,0},Land{8,4,TrailLand::Water,4,0,0,2,1},Land{4,4,TrailLand::Town,0,4,2,1,0}}){
  auto s=createGame(17,720);s.world.x=land.x;s.world.y=land.y;s.world.camp=1;s.world.revealed[land.y*9+land.x]=s.world.visited[land.y*9+land.x]=1;sealState(s);auto tiny=s;const auto v=s.inventory;assert(trailLand(land.x,land.y)==land.type);assert(addSteps(s,1200));for(unsigned n=0;n<1200;++n)assert(addSteps(tiny,1));assert(!std::memcmp(&s.inventory,&tiny.inventory,sizeof(s.inventory)));assert(s.inventory.food==v.food+land.food&&s.inventory.wood==land.wood&&s.inventory.stone==land.stone&&s.inventory.dust==land.dust&&s.inventory.treats[0]==v.treats[0]+land.meat&&s.inventory.feathers==v.feathers+1&&s.inventory.gold==v.gold);assert(validateState(s));
 }
 PlatformProfile p{};assert(claimTrailRecipe(p,{EncounterType::Merchant,15,0})<0);assert(claimTrailRecipe(p,{EncounterType::Cache,5,0})==2);assert(claimTrailRecipe(p,{EncounterType::Clue,6,0})==3);for(unsigned page=4;page<kHomeRecipeCount;++page)assert(claimTrailRecipe(p,{EncounterType::Cache,15,0})==int(page));assert(claimTrailRecipe(p,{EncounterType::Cache,15,0})<0);
 PlatformProfile old{};learnHomeRecipe(old,3);assert(claimTrailRecipe(old,{EncounterType::Clue,5,0})==2&&homeRecipeKnown(old,3));std::vector<std::uint8_t> bytes;assert(encodePlatformProfile(old,bytes));PlatformProfile restored{};assert(decodePlatformProfile(bytes.data(),bytes.size(),restored)&&homeRecipeKnown(restored,2)&&homeRecipeKnown(restored,3));
 puts("PASS full-night wake needs once, short naps unchanged, manual/calendar/cap wake, terrain loot and tiny batch persistence, no passive gold, ordered unique cookbook and old out-of-order collection preserved");
}
