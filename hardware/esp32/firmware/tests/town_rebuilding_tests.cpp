#include "../runtime/town_rebuilding.hpp"
#include "../runtime/town_layout.hpp"
#include "../runtime/hero_travel_story.hpp"
#include <cassert>
#include <initializer_list>
#include <cstring>
#include <cstdio>
int main(){assert(hw::heroTravelBranch(0,1)&&hw::heroTravelBranch(1,2)&&!hw::heroTravelBranch(0,2)&&!hw::heroTravelBranch(1,1));assert(std::strstr(hw::wreckObservation(0,1),"star chart")&&std::strstr(hw::wreckObservation(1,2),"sea chart"));assert(std::strstr(hw::heroTravelHint(1,4),"boy")&&std::strstr(hw::heroTravelHint(0,6),"girl"));using namespace hearthwild;auto s=createGame(17,720);auto old=s;
 for(unsigned t=0;t<3;++t){assert(hw::townRepairStage(s,t)==0);assert(!hw::hearthPassageOpen(s,t+1));}
 for(unsigned t=0;t<3;++t){s.world.guardianDefeated[t]=1;assert(hw::townRepairStage(s,t)==1);assert(hw::hearthPassageOpen(s,t+1));for(unsigned goals:{1u,6u,7u,13u,14u,28u,100u}){s.quests[t].completions=goals;assert(hw::townRepairStage(s,t)==(goals<7?2:goals<14?3:4));assert(hw::nextTownRepairGoal(s,t)>goals);}s.quests[t].completions=0;}
 auto saved=s;s.elapsedSecond+=99ull*24*3600;s.wallMinute+=99ull*24*60;for(unsigned t=0;t<3;++t)assert(hw::townRepairStage(s,t)==1);assert(!std::memcmp(s.monsters,old.monsters,sizeof(s.monsters)));
 for(unsigned t=0;t<3;++t)for(unsigned service=0;service<4;++service){const auto at=hw::townBuilding(t,service),p=hw::townApproach(t,service);assert(at.x>=0&&at.x<=5&&at.y>=0&&at.y<=5&&p.x>=0&&p.x<7&&p.y>=0&&p.y<7);}
 assert(!hw::hearthPassageOpen(s,0)&&!hw::hearthPassageOpen(s,4));assert(hw::townRepairStage(s,9)==0);assert(!std::memcmp(saved.monsters,s.monsters,sizeof(s.monsters)));puts("PASS lantern-specific Hearth gates; goals 1/7/14, continuing goal count, clock-independent repairs, existing goal progress and unchanged monsters/save layout");}
