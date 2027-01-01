#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace hearthwild;
int main(){
 static_assert(sizeof(Monster)==128&&sizeof(State)<16384&&kSaveVersion==6,"State6 migration; Monster ABI unchanged");
 for(unsigned species=0;species<kSpeciesCount;++species){Monster pet{};pet.species=species;assert(rideSpeedMultiplier(pet)==(species==6?2u:1u));}
 assert((speciesTravelSkills(6)&(unsigned(RideSkill::Climb)|unsigned(RideSkill::Dune)))==(unsigned(RideSkill::Climb)|unsigned(RideSkill::Dune)));
 auto slow=createGame(17,720);slow.encounterPacing=0xb000|600;sealState(slow);auto fast=slow,split=slow;
 assert(addSteps(slow,300,nullptr,false,100,1));assert(addSteps(fast,300,nullptr,false,100,2));
 for(unsigned step=0;step<300;++step)assert(addSteps(split,1,nullptr,false,100,2));
 assert(slow.world.x==4&&slow.world.y==3&&fast.world.x==4&&fast.world.y==2);
 assert(fast.totalSteps==300&&fast.totalSteps==slow.totalSteps&&fast.totalSteps==split.totalSteps);
 assert(fast.encounterPacing==slow.encounterPacing&&fast.encounterPacing==split.encounterPacing);
 assert(!std::memcmp(&slow.monsters[0],&fast.monsters[0],sizeof(Monster))&&!std::memcmp(&split.monsters[0],&fast.monsters[0],sizeof(Monster)));
 assert(fast.inventory.wood==slow.inventory.wood&&fast.inventory.food==slow.inventory.food&&fast.inventory.gold==slow.inventory.gold);
 assert(split.world.x==fast.world.x&&split.world.y==fast.world.y&&split.world.stepRemainder==fast.world.stepRemainder);
 auto partial=createGame(17,720);partial.encounterPacing=0xb000|600;const auto xp=partial.monsters[0].xp;assert(addSteps(partial,150,nullptr,false,100,2));assert(partial.world.y==3&&partial.totalSteps==150&&partial.monsters[0].xp==xp);
 // Switching onto a fast carrier at an odd partial distance keeps the extra
 // distance, rather than dropping it or inventing an additional sensor step.
 auto odd=createGame(17,720);odd.world.stepRemainder=299;odd.encounterPacing=0xb000|600;sealState(odd);assert(addSteps(odd,1,nullptr,false,100,2));assert(odd.world.y==3&&odd.world.stepRemainder==1&&odd.totalSteps==1);
 auto invalid=createGame(17,720);invalid.encounterPacing=0xb000|600;sealState(invalid);assert(addSteps(invalid,300,nullptr,false,100,99));assert(invalid.world.y==3&&invalid.totalSteps==300);
 auto paused=createGame(17,720);const auto old=paused.monsters[0];assert(addSteps(paused,300,nullptr,true,100,2));assert(paused.world.x==4&&paused.world.y==4&&paused.totalSteps==300&&paused.monsters[0].xp==old.xp);
 // The encounter occurs on the same tile in a batched sensor delivery and
 // single-step delivery, including fast carriers and lure/quiet modifiers.
 for(unsigned speed:{1u,2u})for(unsigned rate:{50u,100u,200u})for(unsigned offset:{0u,239u}){
  auto batch=createGame(17,720);batch.totalSteps=offset;batch.encounterPacing=0xb000|120;sealState(batch);auto sensors=batch;
  assert(addSteps(batch,300,nullptr,false,rate,speed));for(unsigned step=0;step<300;++step)assert(addSteps(sensors,1,nullptr,false,rate,speed));
  assert(batch.world.x==sensors.world.x&&batch.world.y==sensors.world.y&&batch.world.stepRemainder==sensors.world.stepRemainder&&batch.totalSteps==sensors.totalSteps&&batch.encounterPacing==sensors.encounterPacing&&batch.rng==sensors.rng);
  assert(batch.battle.phase==BattlePhase::Waiting&&batch.battle.enemySpecies==sensors.battle.enemySpecies&&batch.battle.enemyLevel==sensors.battle.enemyLevel);
  assert(!std::memcmp(&batch.monsters[0],&sensors.monsters[0],sizeof(Monster))&&validateState(batch)&&validateState(sensors));
 }
 // Both speed modes pay from the same clock. A prior map remainder cannot
 // be cashed once on foot and again by switching onto a fast carrier.
 for(unsigned offset:{0u,239u,299u,600u})for(unsigned remainder:{0u,4u,149u,299u})for(unsigned cut:{4u,150u,296u})for(unsigned rate:{50u,100u,200u})for(unsigned firstSpeed:{1u,2u}){
  auto base=createGame(17,720);base.totalSteps=offset;base.world.stepRemainder=remainder;base.encounterPacing=0xb000|600;sealState(base);auto normal=base,mixed=base,sensors=base;
  assert(addSteps(normal,300,nullptr,false,rate,1));assert(addSteps(mixed,cut,nullptr,false,rate,firstSpeed));assert(addSteps(mixed,300-cut,nullptr,false,rate,3-firstSpeed));
  for(unsigned step=0;step<300;++step)assert(addSteps(sensors,1,nullptr,false,rate,step<cut?firstSpeed:3-firstSpeed));
  assert(normal.monsters[0].xp==base.monsters[0].xp+6&&mixed.monsters[0].xp==normal.monsters[0].xp&&sensors.monsters[0].xp==normal.monsters[0].xp);
  assert(mixed.world.x==sensors.world.x&&mixed.world.y==sensors.world.y&&mixed.world.stepRemainder==sensors.world.stepRemainder&&mixed.encounterPacing==sensors.encounterPacing&&mixed.totalSteps==sensors.totalSteps&&mixed.rng==sensors.rng);
  assert(!std::memcmp(&mixed.monsters[0],&sensors.monsters[0],sizeof(Monster))&&validateState(normal)&&validateState(mixed)&&validateState(sensors));
 }
 for(unsigned speed:{1u,2u})for(unsigned offset:{239u,299u}){
  auto stopped=createGame(17,720);stopped.totalSteps=offset;stopped.encounterPacing=0xb000|1;sealState(stopped);const auto xp=stopped.monsters[0].xp;
  assert(addSteps(stopped,1000,nullptr,false,100,speed));assert(stopped.battle.phase==BattlePhase::Waiting&&stopped.totalSteps==offset+1000&&stopped.monsters[0].xp==xp+(offset==299?6:0));
  auto stationary=createGame(17,720);stationary.totalSteps=offset;sealState(stationary);assert(addSteps(stationary,1000,nullptr,true,100,speed)&&stationary.monsters[0].xp==0);
 }
 assert(validateState(slow)&&validateState(fast)&&validateState(split)&&validateState(partial)&&validateState(odd)&&validateState(invalid)&&validateState(paused));
 puts("PASS Coalcoat-only2x map distance; single training clock across both mount-switch directions/remainders/rates, no doubled XP, no paused/post-encounter XP, accepted-step/encounter/batch parity, odd-distance carry and schema5 ABI");
}
