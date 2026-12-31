#include "../../tests/baby_fixture.hpp"
#include "hearthwild.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
State ready(){auto s=createBabyFixture(17,720);s.settings.setupComplete=1;s.world.camp=s.world.inTown=0;s.battle={};s.event={};s.interactUntilSecond=0;s.encounterPacing=0xb000|600;for(unsigned c=0;c<81;++c)s.world.revealed[c]=s.world.visited[c]=1;return s;}
int main(){
 for(unsigned town=0;town<3;++town){auto s=ready();const unsigned x[]={4,7,2},y[]={1,4,7};s.world.x=x[town];s.world.y=y[town];s.world.guardianDefeated[0]=s.world.guardianDefeated[1]=1;s.world.camp=1;s.world.townDiscovered[0]=s.world.townDiscovered[1]=1;sealState(s);assert(act(s,{ActionKind::EnterTown}));assert(!s.world.camp&&s.world.inTown);s.world.camp=1;sealState(s);assert(act(s,{ActionKind::LeaveTown}));assert(!s.world.inTown&&!s.world.camp);assert(act(s,{ActionKind::SetDirection,static_cast<unsigned short>(town==0?2:town==1?3:1)}));assert(addSteps(s,300));assert(s.world.x!=x[town]||s.world.y!=y[town]);assert(validateState(s));}
 // A blocked north edge turns east immediately, retaining partial progress.
 auto s=ready();s.world.x=4;s.world.y=0;s.world.direction=0;s.world.stepRemainder=285;sealState(s);
 const auto steps=s.totalSteps;assert(!(addSteps(s,15).events&TrailBlocked));assert(s.world.direction==1&&s.world.x==5&&s.world.y==0&&!s.world.stepRemainder&&s.totalSteps==steps+15);assert(validateState(s));
 State reload{};assert(importStatePayload(&s,sizeof(s),reload));assert(reload.world.direction==1&&reload.totalSteps==s.totalSteps);
 // Every tile/direction finds the first legal clockwise heading, without
 // changing position before 300 steps or raising repeated sound events.
 for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x)for(unsigned dir=0;dir<4;++dir){
  auto p=ready();p.world.x=x;p.world.y=y;p.world.direction=dir;sealState(p);
  const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};unsigned expected=dir,turns=0;
  while(turns<4&&!canEnterTile(p,x+dx[expected],y+dy[expected])){expected=(expected+1)%4;++turns;}
  const auto r=addSteps(p,1);assert(r&&!(r.events&TrailBlocked));assert(p.world.direction==expected&&p.world.x==x&&p.world.y==y);assert(p.world.stepRemainder==(turns==4?0:1));assert(validateState(p));
 }
 // Every ordinary meadow/forest square is traversable with any party family.
 auto ordinary=ready();ordinary.monsters[0].species=2;
 for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x){const auto land=trailLand(x,y);if(land==TrailLand::Meadow||land==TrailLand::Forest)assert(canEnterTile(ordinary,x,y));}
 // Zoom clears stale camping/progress; leaving the beacon onto ordinary land works.
 auto zoom=ready();zoom.world.x=4;zoom.world.y=4;zoom.world.visited[19]=1;zoom.inventory.feathers=2;zoom.world.camp=1;zoom.world.stepRemainder=299;sealState(zoom);
 assert(act(zoom,{ActionKind::Zoom,19}));assert(!zoom.world.camp&&!zoom.world.stepRemainder);assert(act(zoom,{ActionKind::SetDirection,3}));
 assert(!(addSteps(zoom,300).events&TrailBlocked));assert(zoom.world.x==0&&zoom.world.y==2);
 auto blocked=ready();blocked.world.x=8;blocked.world.y=1;blocked.world.direction=2;assert(!canEnterTile(blocked,8,2));sealState(blocked);assert(!(addSteps(blocked,15).events&TrailBlocked));assert(blocked.world.direction!=2);assert(blocked.world.x==8&&blocked.world.y==1);
 for(unsigned pause=0;pause<5;++pause){auto p=ready();p.world.x=4;p.world.y=0;p.world.direction=0;if(pause==0)p.world.camp=1;if(pause==1)p.world.inTown=1;if(pause==2)p.monsters[0].sleeping=1;if(pause==3)p.monsters[0].hp=0;if(pause==4)p.event={EncounterType::Clue,1,0};sealState(p);assert(!(addSteps(p,15).events&TrailBlocked));}
 auto partial=ready();partial.world.x=4;partial.world.y=1;partial.world.direction=0;sealState(partial);assert(!(addSteps(partial,315).events&TrailBlocked));assert(partial.world.y==0&&partial.world.direction==1&&partial.world.stepRemainder==15);
 std::puts("PASS town departure clears stale camp flags; all three towns travel; silent clockwise detours across every tile/direction, batches and reload; pauses silent; partial credit retained; State3 preserved");
}
