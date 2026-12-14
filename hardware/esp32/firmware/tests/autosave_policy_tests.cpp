#include "../runtime/autosave_policy.hpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace hearthwild;
int main(){
 auto before=createGame(17,720),after=before;Result r{};r.events=Changed;
 ++after.totalSteps;assert(!hw::checkpointBoundary(before,after,r)); // Coalesce individual footsteps.
 after.world.x++;assert(hw::checkpointBoundary(before,after,r)); // Crossing a grid commits now.
 after=before;after.world.inTown=!before.world.inTown;assert(hw::checkpointBoundary(before,after,r));
 after=before;after.world.camp=!before.world.camp;assert(hw::checkpointBoundary(before,after,r));
 after=before;after.battle.phase=BattlePhase::Lost;assert(hw::checkpointBoundary(before,after,r));
 after=before;for(auto event:{Victory,Defeat,Recruited,Born,Twins,TownLit,Grew,Found}){r.events=Changed|event;assert(hw::checkpointBoundary(before,after,r));}
 r.events=Changed|TrailBlocked;assert(!hw::checkpointBoundary(before,before,r)); // A blocked-step warning must not churn flash.
 for(auto action:{ActionKind::Feed,ActionKind::BuyFood,ActionKind::EnterTown,ActionKind::ClaimQuest,ActionKind::UseMedicine,ActionKind::LearnSpell,ActionKind::SetSleepSchedule})assert(hw::checkpointAction(action));
 assert(!hw::checkpointAction(ActionKind::Attack)&&!hw::checkpointAction(ActionKind::CastSpell)); // Ongoing combat coalesces; terminal states above commit immediately.
 assert(!hw::powerOffReady(true,false,true,8,7)); // Never power off with pending autosave work.
 assert(!hw::powerOffReady(true,true,true,8,8));assert(!hw::powerOffReady(true,false,false,8,8));
 assert(hw::powerOffReady(true,false,true,8,8));assert(!hw::powerOffReady(false,false,true,8,8));
 std::puts("PASS tile/town/camp/battle/reward autosave boundaries, care/shop/settings checkpoints, flash coalescing and power-off waits for already-confirmed progress");
}
