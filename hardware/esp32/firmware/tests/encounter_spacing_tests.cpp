#include "../core/hearthwild.hpp"
#include "../runtime/away_trail.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace hearthwild;
int main(){auto s=createGame(17,720);s.world.x=3;s.world.y=4;s.encounterTickets=60;s.world.revealed[4*9+3]=s.world.visited[4*9+3]=1;sealState(s);const auto wood=s.inventory.wood;assert(addSteps(s,300)&&s.battle.phase==BattlePhase::None&&s.world.y==3);assert(addSteps(s,599)&&s.battle.phase==BattlePhase::None&&s.totalSteps==899);assert(addSteps(s,1)&&s.battle.phase==BattlePhase::Waiting&&s.battle.autoAtSecond==s.elapsedSecond+15);assert(s.inventory.wood==wood+3&&s.world.y==1);s.battle={};sealState(s);const auto idle=s;for(unsigned n=0;n<100;++n){auto r=hw::continue_away_trail(s);assert(!(r.events&Encounter));}assert(!std::memcmp(&idle,&s,sizeof(s)));
 assert(act(s,{ActionKind::SetDirection,2}));assert(addSteps(s,300)&&s.battle.phase==BattlePhase::None);assert(addSteps(s,599)&&s.battle.phase==BattlePhase::None);assert(addSteps(s,1)&&s.battle.phase==BattlePhase::Waiting);assert(validateState(s));
 auto camp=createGame(18,720);assert(act(camp,{ActionKind::SetCamp,1}));auto m=camp.monsters[0];assert(addSteps(camp,900)&&camp.encounterTickets==2&&camp.world.x==4&&camp.world.y==4&&camp.monsters[0].id==m.id&&camp.battle.phase==BattlePhase::None);assert(camp.inventory.wood==3&&camp.inventory.dust==1);puts("PASS 900-step encounters with 300-step movement and unchanged supplies, preserved banked tickets, no idle/backlog fights and valid saves");}
