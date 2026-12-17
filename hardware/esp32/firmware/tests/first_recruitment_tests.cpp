#include "baby_fixture.hpp"
#include <initializer_list>
#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
int main(){
 for(unsigned bond:{0u,64u,65u})for(unsigned completed:{0u,1u,2u}){
  auto s=createBabyFixture(17,720);s.monsters[0].bond=bond;s.completedEncounters=completed;sealState(s);assert(s.monsters[0].stage==1&&act(s,{ActionKind::StartEncounter})&&s.battle.recruitEligible);
  Monster enemy{};enemy.species=s.battle.enemySpecies;enemy.level=s.battle.enemyLevel;enemy.stage=enemy.level>=20?3:enemy.level>=10?2:1;enemy.grade=0x80;assert(s.battle.enemyMaxHp==stats(enemy).hp/2);
  s.battle.phase=BattlePhase::Won;s.battle.enemyHp=0;s.battle.recruitEligible=0;sealState(s);const auto before=s;auto changed=upgradeProgression(s);assert(changed.events&Changed);auto expected=before;expected.battle.recruitEligible=1;sealState(expected);assert(!std::memcmp(&s,&expected,sizeof(s))&&validateState(s));
  auto attempted=s;attempted.battle.recruitmentTried=1;attempted.battle.recruitEligible=0;sealState(attempted);const auto tried=attempted;assert(!upgradeProgression(attempted).events&&!std::memcmp(&tried,&attempted,sizeof(tried)));
  auto arena=s;arena.battle.arena=1;arena.battle.recruitEligible=0;sealState(arena);const auto unchanged=arena;assert(!upgradeProgression(arena).events&&!std::memcmp(&unchanged,&arena,sizeof(arena)));
  bool joined=false;for(unsigned seed=1;seed<1000&&!joined;++seed){auto roll=s;roll.rng=seed;sealState(roll);auto r=act(roll,{ActionKind::Recruit});assert(r);if(r.events&Recruited){joined=true;assert(roll.monsterCount==2&&roll.pendingRecruitId&&validateState(roll));}}assert(joined);
 }
 puts("PASS first-victory Baby/low-affection recruitment, early-fight HP retained, saved victory eligibility-only repair, prior-attempt and Arena exclusions, successful valid new companion");
}
