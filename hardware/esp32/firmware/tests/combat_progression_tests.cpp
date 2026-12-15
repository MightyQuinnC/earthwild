#include <initializer_list>

#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
int main(){
 auto legacy=createGame(91,720);auto& m=legacy.monsters[0];m.grade=4;m.level=23;m.stage=m.growthShownStage=3;m.growth=100;m.hp=stats(m).hp/2;m.mp=stats(m).mp/2;m.sleepStartHp=m.hp;m.sleepStartMp=m.mp;sealState(legacy);assert(validateState(legacy));const auto old=legacy;
 auto updated=legacy;auto r=upgradeProgression(updated);assert(r&&(r.events&Changed)&&validateState(updated));assert(updated.monsterCount==old.monsterCount&&updated.monsters[0].hp>0);
 auto expected=old;auto& e=expected.monsters[0];const auto& n=updated.monsters[0];e.grade=n.grade;e.hp=n.hp;e.mp=n.mp;e.sleepStartHp=n.sleepStartHp;e.sleepStartMp=n.sleepStartMp;sealState(expected);assert(!std::memcmp(&expected,&updated,sizeof(updated)));
 const auto stable=updated;assert(upgradeProgression(updated).events==0&&!std::memcmp(&updated,&stable,sizeof(updated)));
 auto active=old;active.battle.phase=BattlePhase::Manual;active.battle.id=1;active.battle.recruitEligible=1;const auto untouched=active;assert(!upgradeProgression(active).events&&!std::memcmp(&active,&untouched,sizeof(active)));
 for(unsigned sp=0;sp<kSpeciesCount;++sp)for(unsigned depth: {0u,1u,10u,63u})for(unsigned level: {1u,20u,100u}){auto pet=n;pet.species=sp;pet.grade=0x80|depth;pet.level=level;const auto v=stats(pet);assert(v.hp<=99&&v.mp<=99&&v.attack<=99&&v.defense<=99&&v.magic<=99&&v.speed<=99);assert(magicPower(pet,50)==50u*(100+v.magic)/100);}
 auto baby=createGame();assert(stats(baby.monsters[0]).hp>=2*stats(baby.monsters[0]).attack);
 puts("PASS progression preserves saved identity, collection, inventory, lineage and condition; active battles stay unchanged; ordinary stat ceilings and Magic scaling verified");
}
