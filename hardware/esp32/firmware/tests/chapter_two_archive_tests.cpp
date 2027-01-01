#include "../core/chapter_two.hpp"
#include "../runtime/archive_blobs.hpp"
#include "../runtime/archive_transaction.hpp"
#include <map>
#include <vector>
#include <cstring>
#include <cstdio>
#include <cstdlib>
using namespace hearthwild;
static unsigned checks;
template<class T>static void check(const T& b,const char* m){++checks;if(!b){std::fprintf(stderr,"FAIL Chapter2 archive: %s\n",m);std::exit(1);}}
struct Blobs:hw::ArchiveBlobStore{std::map<std::uint64_t,std::vector<std::uint8_t>> data;std::uint64_t seq=0;bool full=false;hw::BlobStatus read(std::uint64_t i,std::vector<std::uint8_t>& b)override{auto it=data.find(i);if(it==data.end())return hw::BlobStatus::Missing;b=it->second;return hw::BlobStatus::Ok;}hw::BlobStatus reserveSequence(std::uint64_t& i)override{i=++seq;return hw::BlobStatus::Ok;}hw::BlobStatus writeNew(std::uint64_t i,const std::vector<std::uint8_t>& b)override{if(full)return hw::BlobStatus::Full;if(data.count(i))return hw::BlobStatus::Exists;data[i]=b;return hw::BlobStatus::Ok;}};
static ArchiveBatch scratch;
static void delta(const State& before,State& next,FamilyArchive& archive){bool appended=false;check(hw::stageFamilyDelta(before,next,archive,scratch,appended)==ArchiveStatus::Ok,"atomic family delta");check(validateState(next)&&validateFamilyState(next,archive)==ArchiveStatus::Ok,"state + canonical family validates");}
static void extraFounder(State& s){s.monsters[1]=s.monsters[0];auto& m=s.monsters[1];m.id=m.lineageId=2;m.sex^=1;m.hibernating=0;s.monsterCount=s.lineageCount=2;s.nextMonsterId=3;s.lineage[1]={2,0,0,1};++s.ownedSpecies[m.species];sealState(s);}
int main(){
 Blobs store;FamilyArchive archive(store);auto s=createGame(17,720);extraFounder(s);check(hw::stageInitialFamily(s,archive,scratch)==ArchiveStatus::Ok,"original archive staged");const auto old=s;const auto oldBytes=store.data;
 chapterSyncLegacy(s,0,true,&archive);s.chapter.repairAccepted=1;s.chapter.repairStage=3;s.chapter.partsFound=7;s.world.x=7;s.world.y=4;s.world.inTown=1;s.world.visited[43]=s.world.revealed[43]=1;sealState(s);check(chapterAct(s,ChapterOp::Travel,0)&&validateState(s),"enter moon base");s.chapter.areaCleared[0]=1;s.chapter.storySteps[0][0]=3;s.chapter.magicStable=2;sealState(s);check(chapterAct(s,ChapterOp::SetUpStable),"install earned stable");check(chapterAct(s,ChapterOp::Transfer,1,1),"move second founder to moon");check(act(s,{ActionKind::SetHibernation,1,1}),"deep sleep local companion");const auto beforeCold=s;check(coldArchive(s,1),"cold archive moon resident");delta(beforeCold,s,archive);PetRecord moon{};check(archive.getPet(s.gameUuid,s.archiveHead,2,moon)==ArchiveStatus::Ok&&((moon.family.flags>>4)&3)==1,"archive stores exact moon base in spare flags");
 for(const auto& item:oldBytes)check(store.data.at(item.first)==item.second,"old archive chunks immutable after new append");check(validateFamilyState(old,archive)==ArchiveStatus::Ok,"old rollback head remains valid after future append");
 const auto beforeRestore=s;check(restoreCold(s,moon)&&s.chapter.residentWorld[1]==1,"cold restore remains local and same individual");delta(beforeRestore,s,archive);check(s.monsters[1].id==2&&s.monsters[1].hibernating&&s.ownedSpecies[0]==2,"restore never duplicates or changes ownership");const auto valid=s;auto bad=moon;bad.monster[0]^=1;check(!restoreCold(s,bad)&&!std::memcmp(&valid,&s,sizeof s),"invalid cold record cannot mutate bases or roster");
 check(chapterAct(s,ChapterOp::Return,0),"return with one passenger");check(!chapterResidentLocal(s,1),"other sleeper remains at moon");check(act(s,{ActionKind::SetHibernation,1,0}).error==Error::Locked,"remote care/wake rejected");
 // Before the stable upgrade, records in a different base cannot leak through restore.
 auto locked=s;locked.chapter.magicStable=locked.chapter.stableInstalled=0;sealState(locked);auto snapshot=locked;check(!restoreCold(locked,moon)&&!std::memcmp(&locked,&snapshot,sizeof locked),"remote cold restore unavailable before MagicStable");
 // A failed archive write leaves the caller's previous root authoritative.
 check(chapterAct(s,ChapterOp::Travel,0),"revisit moon");const auto prior=s;auto candidate=s;check(coldArchive(candidate,1),"prepare cold candidate");store.full=true;bool appended=false;check(hw::stageFamilyDelta(prior,candidate,archive,scratch,appended)==ArchiveStatus::Full,"interrupted/full archive fails closed");check(validateFamilyState(prior,archive)==ArchiveStatus::Ok,"old game stays readable after failed write");
 std::printf("PASS Chapter2 archive %u checks\n",checks);
}
