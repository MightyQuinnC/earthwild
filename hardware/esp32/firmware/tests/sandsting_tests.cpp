#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace hearthwild;
int main(){
 static_assert(sizeof(State)==15408&&kCatalogCapacity==64,"Existing save layout");
 assert(kSpeciesCount==60&&speciesStars(59)==2&&!kSpecies[59].breedOnly);
 assert(!std::strcmp(kSpecies[59].name,"Sandsting"));
 std::uint8_t passives[2]{};naturalPassivePlan(59,passives);
 assert(naturalSpellMask(59)==((1u<<3)|(1u<<26)|(1u<<12))&&passives[0]==4&&passives[1]==5);
 auto baseline=createGame(17,720);State loaded{};assert(importStatePayload(&baseline,sizeof(baseline),loaded)&&!std::memcmp(&baseline,&loaded,sizeof(baseline)));
 for(unsigned minute:{360u,720u,1320u})for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x){auto s=baseline;s.wallMinute=minute;s.world.x=x;s.world.y=y;assert((wildEncounterWeight(s,59)>0)==(trailLand(x,y)==TrailLand::Desert));}
 bool ages[3]{},caught=false;
 for(unsigned seed=1;seed<1000&&(!caught||!ages[0]||!ages[1]||!ages[2]);++seed){
  auto s=createGame(seed,720);s.wildVictories=20;s.monsters[0].grade=0x8a;s.monsters[0].level=100;s.monsters[0].hp=stats(s.monsters[0]).hp;s.monsters[0].mp=stats(s.monsters[0]).mp;s.world.x=2;s.world.y=1;s.world.revealed[11]=s.world.visited[11]=1;sealState(s);assert(validateState(s));
  assert(act(s,{ActionKind::StartEncounter}));if(s.battle.enemySpecies!=59)continue;
  const unsigned level=s.battle.enemyLevel,stage=level<10?1u:level<20?2u:3u;ages[stage-1]=true;
  s.battle.enemyHp=1;s.battle.phase=BattlePhase::Manual;sealState(s);
  for(unsigned turn=0;turn<20&&s.battle.phase==BattlePhase::Manual;++turn){s.battle.enemyDrowsy=1;sealState(s);assert(act(s,{ActionKind::Attack,static_cast<std::uint16_t>(activeBattleSlot(s))}));}
  assert(s.battle.phase==BattlePhase::Won);assert(act(s,{ActionKind::Recruit}));
  if(!s.pendingRecruitId)continue;
  caught=true;const unsigned pet=s.monsterCount-1;assert(s.monsters[pet].species==59&&s.monsters[pet].level==level&&s.monsters[pet].stage==stage);
  assert(dexStageCollected(s,59,stage)&&s.ownedSpecies[59]==1);
  assert(act(s,{ActionKind::AckRecruit}));s.world.x=s.world.y=4;s.world.inTown=s.world.camp=0;sealState(s);
  assert(act(s,{ActionKind::SetParty,1,static_cast<std::uint16_t>(pet)}));assert(canRide(s,pet)&&canEnterTile(s,2,1));
  assert(speciesTravelSkills(59)==unsigned(RideSkill::Dune));assert(validateState(s));
  assert(importStatePayload(&s,sizeof(s),loaded)&&!std::memcmp(&s,&loaded,sizeof(s)));
 }
 if(!(caught&&ages[0]&&ages[1]&&ages[2]))std::fprintf(stderr,"Sandsting fixture: caught=%u stages=%u/%u/%u\n",unsigned(caught),unsigned(ages[0]),unsigned(ages[1]),unsigned(ages[2]));
 assert(caught&&ages[0]&&ages[1]&&ages[2]);
 auto edge=baseline;edge.world.x=5;edge.world.y=4;assert(wildEncounterWeight(edge,5)>0&&!tileRideSkill(5,4));
 Monster parent{},mate{};parent.species=59;mate.species=0;assert(breedingSpellOptions(parent,mate).childSpecies==59);
 puts("PASS Sandsting desert-only all periods and growth stages, 2 stars, 3-spell/2-passive plan, real encounter/recruit/Dex/party Dune access, unchanged warm-edge route and save bytes");
}
