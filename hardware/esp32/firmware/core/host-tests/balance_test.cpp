#include "../../tests/baby_fixture.hpp"
#include "hearthwild.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
int main(){
 for(unsigned seed=1;seed<=64;++seed){
  auto s=createBabyFixture(seed,720);auto& m=s.monsters[0];
  assert(m.naturalLearnLevels[0]>=2&&m.naturalLearnLevels[0]<=9);
  assert(m.naturalLearnLevels[1]>=11&&m.naturalLearnLevels[1]<=19);
  assert(m.naturalLearnLevels[2]>=21&&m.naturalLearnLevels[2]<=100);
  const auto schedule=m;
  for(unsigned level=2;level<=21;++level){
   m.playsToday=0;m.xp=20+10*m.level;sealState(s);const auto history=m.spellHistory;
   const auto r=act(s,{ActionKind::Train,0});assert(r&&m.level==level);
   assert(m.stage==(level<10?1:level<20?2:3));
   if(level==10||level==20){assert((r.events&Grew)&&m.spellHistory==history);}
   else assert(!(r.events&Grew));
   assert(!std::memcmp(m.naturalLearnLevels,schedule.naturalLearnLevels,3));
   auto loaded=createBabyFixture();assert(importStatePayload(&s,sizeof(s),loaded));assert(!std::memcmp(&s,&loaded,sizeof(s)));
  }
 }
 auto s=createBabyFixture(9,720);s.world.x=4;s.world.y=3;s.world.revealed[31]=s.world.visited[31]=1;sealState(s);assert(act(s,{ActionKind::SetCamp,1}));const auto gold=s.inventory.gold;assert(addSteps(s,1200));assert(s.inventory.gold==gold&&s.inventory.wood==4&&s.inventory.food==8&&s.inventory.treats[0]==5);
 auto old=createBabyFixture(17,720);old.monsters[0].stage=3;old.monsters[0].growth=100;old.monsters[0].naturalLearnLevels[0]=15;old.monsters[0].naturalLearnLevels[1]=45;sealState(old);
 auto loaded=createBabyFixture();assert(importStatePayload(&old,sizeof(old),loaded));assert(!std::memcmp(&loaded,&old,sizeof(old)));
 assert(act(loaded,{ActionKind::Train,0}));assert(loaded.monsters[0].stage==3&&loaded.monsters[0].id==old.monsters[0].id);
 assert(loaded.monsters[0].naturalLearnLevels[0]<=9&&loaded.monsters[0].naturalLearnLevels[1]<=19);
 assert(kQuests[0].goldReward==60&&kQuests[1].goldReward==90&&kQuests[2].goldReward==120);
 // A zero-gold, depleted party can still heal by sleeping at home.
 auto poor=createBabyFixture(12,720);poor.inventory.gold=0;poor.monsters[0].hp=1;poor.monsters[0].mp=0;sealState(poor);
 assert(act(poor,{ActionKind::Sleep,0}));assert(advanceTime(poor,poor.wallMinute+360,21600));assert(poor.monsters[0].hp==stats(poor.monsters[0]).hp&&poor.monsters[0].mp==stats(poor.monsters[0]).mp);
 std::puts("Growth/balance: 64 saved schedules, every stage boundary, no simultaneous milestone spell, legacy ownership, step economy and free sleep recovery passed");
}
