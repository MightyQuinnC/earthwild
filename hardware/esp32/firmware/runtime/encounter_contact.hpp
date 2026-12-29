#pragma once
#include "hearthwild.hpp"
namespace hw {
// A contact accepted by the displayed offer claims time, never its reward.
// Apply before clock catch-up so a queued press cannot expire while waiting.
inline hearthwild::Result protectEncounterContact(hearthwild::State& state,bool contact){
 using namespace hearthwild;
 if(contact&&state.event.type!=EncounterType::None&&state.interactUntilSecond&&state.elapsedSecond<state.interactUntilSecond)
  return act(state,{ActionKind::EngageEvent});
 return {};
}
inline hearthwild::Result protectBattleContact(hearthwild::State& state,bool contact){
 using namespace hearthwild;
 if(contact&&state.battle.phase==BattlePhase::Waiting&&state.elapsedSecond<state.battle.autoAtSecond&&!needsReplacement(state))
  return act(state,{ActionKind::ChooseCommands});
 return {};
}
}
