#pragma once
#include "hearthwild.hpp"
namespace hw {
// Commit meaningful gameplay boundaries before publishing their outcome.
inline bool checkpointBoundary(const hearthwild::State& before,const hearthwild::State& after,const hearthwild::Result& result) {
  using namespace hearthwild;
  const bool battleBoundary=before.battle.id!=after.battle.id ||
    (before.battle.phase!=after.battle.phase &&
      (after.battle.phase==BattlePhase::None||after.battle.phase==BattlePhase::Won||
       after.battle.phase==BattlePhase::Lost||after.battle.phase==BattlePhase::Fled||after.battle.phase==BattlePhase::EnemyFled));
  if(before.monsterCount!=after.monsterCount)return true;
  // Level-ups within a growth stage do not emit Grew. Catch those too,
  // including natural spell offers, before publishing the milestone.
  for(unsigned i=0;i<after.monsterCount;++i){
    const auto& old=before.monsters[i];const auto& next=after.monsters[i];
    if(old.id!=next.id||old.level!=next.level||old.stage!=next.stage||
       old.pendingSpells!=next.pendingSpells)return true;
  }
  return before.world.x!=after.world.x || before.world.y!=after.world.y ||
    before.world.inTown!=after.world.inTown || before.world.camp!=after.world.camp ||
    battleBoundary ||
    before.event.type!=after.event.type || before.event.id!=after.event.id ||
    (result.events & ~(Changed|TrailBlocked))!=0;
}
inline bool checkpointAction(hearthwild::ActionKind action) {
  using hearthwild::ActionKind;
  return action!=ActionKind::EngageEvent&&action!=ActionKind::SetDirection&&action!=ActionKind::SelectFeatured&&action!=ActionKind::PetTap&&action!=ActionKind::Attack&&action!=ActionKind::CastSpell&&action!=ActionKind::ChooseCommands&&action!=ActionKind::Run;
}
// Only an explicit shutdown drains non-milestone RAM progress here.
// No wall-clock interval can request a background save during ordinary play.
inline bool shutdownCheckpointDue(bool requested,std::uint32_t revision,std::uint32_t savedRevision,
                                  std::uint64_t nowUs,std::uint64_t lastAttemptUs) {
  return requested&&revision!=savedRevision&&nowUs-lastAttemptUs>=250000;
}
inline bool powerOffReady(bool requested,bool pendingSteps,bool storageHealthy,std::uint32_t revision,std::uint32_t savedRevision) {
  return requested&&!pendingSteps&&storageHealthy&&revision==savedRevision;
}
}
