#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace hearthwild;
int main(){
 static_assert(sizeof(State)<16384&&sizeof(Monster)==128&&sizeof(Battle)==64,"State6 migration; Monster ABI unchanged");
 unsigned caught[3]={};
 for(const auto xy:{0u,22u,34u,40u,66u}){
  unsigned seen[3]={};
  for(unsigned seed=1;seed<=600;++seed){auto s=createGame(seed,720);s.world.x=xy%9;s.world.y=xy/9;s.world.revealed[xy]=s.world.visited[xy]=1;s.wildVictories=20;s.monsters[0].level=100;s.monsters[0].hp=stats(s.monsters[0]).hp;s.monsters[0].mp=stats(s.monsters[0]).mp;sealState(s);assert(act(s,{ActionKind::StartEncounter}));
   const auto level=s.battle.enemyLevel,stage=battleEnemyStage(s.battle),species=s.battle.enemySpecies;
   assert(level>=1&&level<=40&&stage==(level<10?1:level<20?2:3));++seen[stage-1];
   State loaded{};assert(importStatePayload(&s,sizeof(s),loaded)&&!std::memcmp(&s,&loaded,sizeof(s)));
   s.battle.phase=BattlePhase::Won;s.battle.enemyHp=0;s.battle.treatBonus=300;sealState(s);const auto original=s.monsters[0];assert(act(s,{ActionKind::Recruit}));
   if(s.pendingRecruitId){const auto&m=s.monsters[1];++caught[stage-1];assert(m.species==species&&m.level==level&&m.stage==stage&&m.growthShownStage==stage&&m.hp==stats(m).hp&&m.mp==stats(m).mp);assert(dexStageCollected(s,species,stage));assert(!std::memcmp(&original,&s.monsters[0],sizeof(Monster)));assert(validateState(s));}
  }
  for(auto count:seen)assert(count>25);
 }
 for(auto count:caught)assert(count>25);
 Battle special{};special.enemyLevel=8;special.guardian=1;assert(battleEnemyStage(special)==3);special.guardian=0;special.arena=1;assert(battleEnemyStage(special)==3);
 puts("PASS mixed Baby/Young/Adult across five terrains, caught level/stage and Dex, no existing monster changes, current battle save/reload, guardian/arena presentation unchanged");
}
