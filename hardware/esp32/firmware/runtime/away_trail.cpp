#include "away_trail.hpp"
namespace hw {
hearthwild::Result continue_away_trail(hearthwild::State& state,const hearthwild::FamilyArchive* archive) {
  using namespace hearthwild;
  Result idle{};
  if(state.pendingRecruitId) return idle;
  if(state.world.camp||state.world.inTown||atHome(state)) return idle;
  bool awake=false;
  for(unsigned i=0;i<state.partyCount;++i) awake=awake||!state.monsters[state.party[i]].sleeping;
  if(!awake) return idle;
  const auto& fight=state.battle;
  if(fight.phase==BattlePhase::Won&&fight.autoControlled&&!fight.guardian&&!fight.arena) {
    return act(state,{fight.recruitEligible?ActionKind::Recruit:ActionKind::DeclineRecruit},archive);
  }
  if(fight.phase!=BattlePhase::None) return idle;
  if(state.event.type!=EncounterType::None&&state.interactUntilSecond&&state.elapsedSecond>=state.interactUntilSecond) return act(state,{ActionKind::SkipEvent},archive);
  // Banked tickets must not create a new fight while standing still. Fresh
  // walking triggers encounters in addSteps; finish only the current event here.
  return idle;
}
}
