#include "../core/chapter_two.hpp"
#include "../core/legacy_v5.hpp"
#include "desert_test_fixture.hpp"
#include <cassert>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <cstdio>
using namespace hearthwild;
static unsigned checks=0;
static unsigned next(unsigned& n){n^=n<<13;n^=n>>17;n^=n<<5;return n;}
static State fixture(){const auto path=std::filesystem::path(__FILE__).parent_path()/"fixtures/state5-0135-portfolio.bin";std::ifstream f(path,std::ios::binary);legacy_v5::State old{};f.read(reinterpret_cast<char*>(&old),sizeof old);assert(f.gcount()==sizeof old);State s{};assert(importStatePayload(&old,sizeof old,s));s.battle={};s.event={};s.pendingRecruitId=0;sealState(s);return s;}
static void place(State& s,unsigned x,unsigned y,bool town=false){s.world.x=x;s.world.y=y;s.world.inTown=town;s.world.camp=0;s.world.revealed[y*9+x]=s.world.visited[y*9+x]=1;sealState(s);}
int main(){
 for(unsigned avatar=0;avatar<2;++avatar){auto s=fixture();assert(addSyntheticDuneCompanion(s));assert(chapterSyncLegacy(s,avatar,true));const unsigned branch=avatar?2:1;place(s,branch==1?7:2,branch==1?4:7,true);assert(chapterAct(s,ChapterOp::AcceptRepairs));
  for(unsigned p=0;p<3;++p){const auto part=chapterPart(branch,p);place(s,part.x,part.y);assert(chapterAct(s,ChapterOp::SearchPart,p));}
  place(s,branch==1?7:2,branch==1?4:7,true);for(unsigned p=0;p<3;++p)assert(chapterAct(s,ChapterOp::InstallRepair));
  const auto permanent=s;assert(chapterAct(s,ChapterOp::Travel,s.party[0]));
  unsigned random=0xabc123u+avatar;
  for(unsigned trial=0;trial<6000;++trial){
   const auto before=s;const auto op=static_cast<ChapterOp>(next(random)%16);const unsigned arg=next(random)%90,extra=next(random)%8;
   const auto result=chapterAct(s,op,arg,extra);
   if(!result){assert(!std::memcmp(&s,&before,sizeof s));++checks;}
   assert(validateState(s));++checks;
   assert(s.monsterCount==permanent.monsterCount&&s.nextMonsterId==permanent.nextMonsterId);++checks;
   if(op!=ChapterOp::Recover||!result)assert(!std::memcmp(s.monsters,before.monsters,sizeof s.monsters));
   else {assert(chapterAtBase(before));for(unsigned i=0;i<s.monsterCount;++i){auto previous=before.monsters[i],current=s.monsters[i];previous.hp=current.hp;previous.mp=current.mp;previous.persistentShield=current.persistentShield;previous.persistentShieldTurns=current.persistentShieldTurns;previous.conditionTag=current.conditionTag;assert(!std::memcmp(&previous,&current,sizeof current));}}++checks;
   assert(!std::memcmp(&s.inventory,&permanent.inventory,sizeof s.inventory));++checks;
  }
  for(unsigned i=0;i<sizeof(State);i+=47){auto broken=s;reinterpret_cast<unsigned char*>(&broken)[i]^=0x80;const auto before=s;assert(!importStatePayload(&broken,sizeof broken,s));assert(!std::memcmp(&s,&before,sizeof s));checks+=2;}
 }
 std::printf("PASS Chapter2 randomized actions, rejected-intent atomicity, 2-route resident/identity/inventory conservation, State6 corrupt-import recovery: %u checks\n",checks);
}
