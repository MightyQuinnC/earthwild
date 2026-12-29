#include "../runtime/autosave_policy.hpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <cstring>
#include "../runtime/save_journal.hpp"
#include "../runtime/confirmed_checkpoint.hpp"
using namespace hearthwild;
struct Records:hw::RecordStore {
 std::vector<std::uint8_t> slots[2];unsigned writes=0;bool fail=false;
 hw::ReadStatus read(unsigned i,std::vector<std::uint8_t>& out)override{out=slots[i];return out.empty()?hw::ReadStatus::Missing:hw::ReadStatus::Ok;}
 bool write(unsigned i,const std::vector<std::uint8_t>& bytes)override{if(fail)return false;slots[i]=bytes;++writes;return true;}
};
bool valid(const void* data,std::size_t bytes){return validateStatePayload(data,bytes);}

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
 // Plain level-ups and spell offers are milestones even without Grew.
 r.events=Changed;after=before;++after.monsters[0].level;assert(hw::checkpointBoundary(before,after,r));
 after=before;after.monsters[0].pendingSpells^=1;assert(hw::checkpointBoundary(before,after,r));
 for(auto phase:{BattlePhase::Won,BattlePhase::Lost,BattlePhase::Fled,BattlePhase::None}){
  before.battle.phase=BattlePhase::Manual;after=before;after.battle.phase=phase;assert(hw::checkpointBoundary(before,after,r));
 }
 before=createGame(17,720);before.battle.id=42;before.battle.phase=BattlePhase::Waiting;after=before;after.battle.phase=BattlePhase::Manual;
 assert(!hw::checkpointBoundary(before,after,r)); // Choosing commands is not a completed fight.
 before.battle.phase=BattlePhase::Manual;after=before;++after.battle.round;--after.monsters[0].hp;
 assert(!hw::checkpointBoundary(before,after,r)); // No save for each ordinary attack.
 for(auto action:{ActionKind::EngageEvent,ActionKind::SetDirection,ActionKind::SelectFeatured,ActionKind::PetTap,ActionKind::ChooseCommands,ActionKind::Run})assert(!hw::checkpointAction(action));
 for(auto action:{ActionKind::Breed,ActionKind::Recruit,ActionKind::BattleTreat,ActionKind::BattleMedicine,ActionKind::SetParty,ActionKind::SelectReplacement,ActionKind::DiscardItem,ActionKind::BlessEgg,ActionKind::SetSound})assert(hw::checkpointAction(action));
 // Actual single-step engine input: 299 footsteps stay in RAM, tile300 commits
 // the accumulated total and the complete unchanged companion payload once.
 Records records;hw::SaveJournal journal(records,3);bool enabled=true;
 auto live=createGame(17,720);live.settings.setupComplete=1;live.encounterPacing=0xb000|600;sealState(live);
 const auto initial=live;assert(journal.save(&live,sizeof(live)));
 for(unsigned n=1;n<=300;++n){
  auto next=live;const auto step=addSteps(next,1);assert(step);
  const bool checkpoint=hw::checkpointBoundary(live,next,step);
  assert(checkpoint==(n==300));
  if(checkpoint)assert(hw::saveConfirmedCheckpoint(journal,enabled,&next,sizeof(next)));
  live=next;
  for(unsigned sec=0;sec<3;++sec)assert(!hw::shutdownCheckpointDue(false,n,0,std::uint64_t(n*3+sec)*1000000,0));
  if(n==299){State restored{};std::size_t size=0;hw::SaveJournal reboot(records,3);assert(reboot.load(&restored,sizeof(restored),size,valid)==hw::LoadStatus::Loaded&&!std::memcmp(&restored,&initial,sizeof(live)));assert(records.writes==1);}
 }
 assert(records.writes==2&&live.totalSteps==initial.totalSteps+300);
 State restored{};std::size_t size=0;hw::SaveJournal reboot(records,3);assert(reboot.load(&restored,sizeof(restored),size,valid)==hw::LoadStatus::Loaded&&!std::memcmp(&restored,&live,sizeof(live)));
 // A later checkpoint failure never publishes its candidate or erases the last milestone.
 auto next=live;++next.monsters[0].level;sealState(next);assert(hw::checkpointBoundary(live,next,r));records.fail=true;
 assert(!hw::saveConfirmedCheckpoint(journal,enabled,&next,sizeof(next))&&!enabled);
 hw::SaveJournal failedBoot(records,3);assert(failedBoot.load(&restored,sizeof(restored),size,valid)==hw::LoadStatus::Loaded&&!std::memcmp(&restored,&live,sizeof(live)));
 assert(hw::shutdownCheckpointDue(true,4,3,1000000,0));
 assert(!hw::shutdownCheckpointDue(true,4,3,1000000,900000));
 assert(!hw::shutdownCheckpointDue(true,4,4,1000000,0));
 assert(!hw::powerOffReady(true,false,true,8,7)); // Never power off with pending autosave work.
 assert(!hw::powerOffReady(true,true,true,8,8));assert(!hw::powerOffReady(true,false,false,8,8));
 assert(hw::powerOffReady(true,false,true,8,8));assert(!hw::powerOffReady(false,false,true,8,8));
 std::puts("PASS milestone tile/level/spell/battle saves, no attack/minute/periodic drains, 299 real steps without writes then tile300 commits once, reboot rollback to last milestone, failed checkpoint preservation and protected shutdown");
}
