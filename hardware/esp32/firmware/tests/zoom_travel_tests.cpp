#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <initializer_list>
using namespace hearthwild;
// Navigation/camp fixtures reserve600 steps before an encounter; encounter
// timing and batch/sensor boundary parity are tested in encounter_spacing.
State ready(){auto s=createGame(17,720);s.settings.setupComplete=1;upgradeProgression(s);s.encounterPacing=0xb000|600;sealState(s);return s;}
void visit(State& s,unsigned cell){s.world.visited[cell]=s.world.revealed[cell]=1;sealState(s);}
int main(){
 const unsigned cells[]={13,43,65},directions[]={2,3,1};
 for(unsigned t=0;t<3;++t){auto s=ready();s.world.guardianDefeated[0]=s.world.guardianDefeated[1]=s.world.guardianDefeated[2]=1;for(auto& discovered:s.world.townDiscovered)discovered=1;visit(s,cells[t]);assert(act(s,{ActionKind::SetCamp,1}));const auto feathers=s.inventory.feathers;
 assert(act(s,{ActionKind::Zoom,static_cast<unsigned short>(cells[t])}));assert(!s.world.camp&&!s.world.inTown&&s.inventory.feathers==feathers-1&&validateState(s));
 assert(act(s,{ActionKind::SetDirection,static_cast<unsigned short>(directions[t])}));const auto x=s.world.x,y=s.world.y;s.encounterPacing=0xb000|600;sealState(s);for(unsigned n=0;n<300;++n)assert(addSteps(s,1));assert(s.world.x!=x||s.world.y!=y);assert(validateState(s));}
 auto stuck=ready();stuck.world.x=4;stuck.world.y=1;stuck.world.camp=1;visit(stuck,13);const auto before=stuck;assert(validateState(stuck));auto repaired=upgradeProgression(stuck);assert(repaired.events&Changed);assert(!stuck.world.camp&&stuck.world.x==4&&stuck.world.y==1);assert(!std::memcmp(stuck.monsters,before.monsters,sizeof(stuck.monsters))&&!std::memcmp(&stuck.inventory,&before.inventory,sizeof(stuck.inventory)));assert(act(stuck,{ActionKind::SetDirection,2}));assert(addSteps(stuck,300)&&stuck.world.y==2&&validateState(stuck));
 auto camp=ready();assert(act(camp,{ActionKind::SetCamp,1}));auto reload=camp;upgradeProgression(reload);assert(reload.world.camp&&validateState(reload));assert(addSteps(reload,900)&&reload.world.x==4&&reload.world.y==4);assert(act(reload,{ActionKind::SetCamp,0}));assert(addSteps(reload,300)&&reload.world.y==3);
 for(unsigned cell:cells){auto s=ready();s.world.x=cell%9;s.world.y=cell/9;visit(s,cell);const auto before=s;assert(!act(s,{ActionKind::SetCamp,1}));assert(!std::memcmp(&before,&s,sizeof(s)));}
 auto denied=ready();denied.event={EncounterType::Clue,1,0};sealState(denied);assert(!act(denied,{ActionKind::SetCamp,1}));
 auto rest=ready();assert(act(rest,{ActionKind::SetCamp,1}));rest.monsters[0].hp=0;rest.monsters[0].mp=0;sealState(rest);assert(act(rest,{ActionKind::Sleep,0}));assert(advanceTime(rest,rest.wallMinute+359,359*60));assert(!rest.monsters[0].hp);assert(advanceTime(rest,rest.wallMinute+1,360*60));assert(rest.monsters[0].hp==stats(rest.monsters[0]).hp&&rest.monsters[0].mp==stats(rest.monsters[0]).mp);assert(rest.world.camp&&validateState(rest));
 for(unsigned cell:{70u,44u}){auto s=ready();s.world.x=cell%9;s.world.y=cell/9;visit(s,cell);assert(!act(s,{ActionKind::SetCamp,1}));s.world.camp=1;sealState(s);assert(upgradeProgression(s).events&Changed);assert(!s.world.camp&&validateState(s));}
 auto invalid=ready();assert(act(invalid,{ActionKind::SetCamp,1}));const auto preserved=invalid;assert(!act(invalid,{ActionKind::Zoom,0}));assert(!std::memcmp(&invalid,&preserved,sizeof(invalid)));
 puts("PASS Zoom clears camp, single sensor steps resume travel, stuck-save repair preserves monsters/items, real camps persist, camp exit, town/encounter restrictions and failed Zoom unchanged");
}
