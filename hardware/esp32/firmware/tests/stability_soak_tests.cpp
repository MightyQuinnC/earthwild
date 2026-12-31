#include "../core/hearthwild.hpp"
#include "../runtime/save_journal.hpp"
#include <array>
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
struct Bank:hw::RecordStore{std::array<std::vector<unsigned char>,2> slots;hw::ReadStatus read(unsigned i,std::vector<unsigned char>& out)override{out=slots[i];return out.empty()?hw::ReadStatus::Missing:hw::ReadStatus::Ok;}bool write(unsigned i,const std::vector<unsigned char>& b)override{slots[i]=b;return true;}};
bool valid(const void* p,std::size_t n){return n==sizeof(State)&&validateState(*static_cast<const State*>(p));}
int main(){unsigned operations=0,reboots=0;for(unsigned seed=1;seed<=4;++seed){auto s=createGame(seed,720);s.settings.setupComplete=1;sealState(s);Bank bank;hw::SaveJournal journal(bank,3);assert(journal.save(&s,sizeof(s)));unsigned rng=seed;
 for(unsigned i=0;i<5000;++i){rng=rng*1664525u+1013904223u;const unsigned pick=rng%16;
 if(i%7==0)assert(advanceTime(s,s.wallMinute+1,s.elapsedSecond+60));
 else if(s.battle.phase==BattlePhase::Waiting)act(s,{ActionKind::ChooseCommands});
 else if(s.battle.phase==BattlePhase::Manual){if(needsReplacement(s)){bool chosen=false;for(unsigned k=0;k<s.partyCount;++k)if(s.monsters[s.party[k]].hp){act(s,{ActionKind::SelectReplacement,std::uint16_t(k)});chosen=true;break;}if(!chosen)act(s,{ActionKind::Run});}else act(s,{pick%2?ActionKind::Attack:ActionKind::AutoBattle});}
 else if(s.battle.phase==BattlePhase::Won)act(s,{pick%2?ActionKind::Recruit:ActionKind::DeclineRecruit});
 else if(s.battle.phase!=BattlePhase::None)act(s,{ActionKind::DeclineRecruit});
 else if(s.pendingRecruitId)act(s,{ActionKind::AckRecruit});
 else if(s.event.type!=EncounterType::None)act(s,{pick%2?ActionKind::InteractEvent:ActionKind::SkipEvent});
 else if(pick<6)addSteps(s,1+(rng%50));
 else {const ActionKind choices[]={ActionKind::Feed,ActionKind::Play,ActionKind::Wash,ActionKind::Wake,ActionKind::Sleep,ActionKind::Train,ActionKind::SetCamp,ActionKind::SetDirection,ActionKind::AcknowledgeGrowth,ActionKind::DeclineSpell};act(s,{choices[pick-6],std::uint16_t(pick==13?((rng>>8)%4):0)});}
 assert(validateState(s));++operations;
 if(i%100==99){assert(journal.save(&s,sizeof(s)));State restored{};std::size_t bytes=0;hw::SaveJournal boot(bank,3);assert(boot.load(&restored,sizeof(restored),bytes,valid)==hw::LoadStatus::Loaded&&bytes==sizeof(s)&&!std::memcmp(&s,&restored,sizeof(s)));++reboots;}
 }
 }
 std::printf("PASS extended deterministic soak: %u mixed travel/combat/care/event actions, %u confirmed save/reload boundaries, every state validated\n",operations,reboots);
}
