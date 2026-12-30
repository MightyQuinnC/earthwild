#pragma once
#include "hearthwild.hpp"
namespace hw {
// Uses existing saved daily-goal completions. No clock, save fields or migration.
// Thresholds can be extended as new community projects are introduced.
inline unsigned townRepairStage(const hearthwild::State& s,unsigned town){
 if(town>=3||!s.world.guardianDefeated[town])return 0;
 const auto goals=s.quests[town].completions;
 if(goals>=14)return 4;
 if(goals>=7)return 3;
 if(goals>=1)return 2;
 return 1;
}
inline unsigned nextTownRepairGoal(const hearthwild::State& s,unsigned town){
 if(town>=3){return 0;}
 const unsigned goals=s.quests[town].completions;
 return goals<1?1:goals<7?7:(goals/7+1)*7;
}
inline const char* townRepairName(unsigned stage){static const char* names[]={"Waiting for the lantern","Working together","Paths and debris cleared","Roofs and buildings repaired","Gardens and community hall"};return names[stage<5?stage:4];}
}
