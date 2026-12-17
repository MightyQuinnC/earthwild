#pragma once
#include "hearthwild.hpp"
namespace hw {
// Commit meaningful gameplay boundaries before publishing their outcome.
inline bool checkpointBoundary(const hearthwild::State& before,const hearthwild::State& after,const hearthwild::Result& result) {
  using namespace hearthwild;
  return before.world.x!=after.world.x || before.world.y!=after.world.y ||
    before.world.inTown!=after.world.inTown || before.world.camp!=after.world.camp ||
    before.battle.phase!=after.battle.phase ||
    before.event.type!=after.event.type || before.event.id!=after.event.id ||
    (result.events & ~(Changed|TrailBlocked))!=0;
}
inline bool checkpointAction(hearthwild::ActionKind action) {
  using hearthwild::ActionKind;
  return action!=ActionKind::PetTap&&action!=ActionKind::Attack&&action!=ActionKind::CastSpell&&action!=ActionKind::ChooseCommands&&action!=ActionKind::Run;
}
inline bool powerOffReady(bool requested,bool pendingSteps,bool storageHealthy,std::uint32_t revision,std::uint32_t savedRevision) {
  return requested&&!pendingSteps&&storageHealthy&&revision==savedRevision;
}
}
