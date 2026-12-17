#include "../core/hearthwild.hpp"
#include "../core/legacy_v1.hpp"
#include "../core/legacy_v2.hpp"
#include "../runtime/archive_blobs.hpp"
#include "../runtime/archive_transaction.hpp"
#include "../runtime/save_journal.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <vector>

namespace {
using namespace hearthwild;
unsigned checks=0;
void check(bool passed,const char* message) {
  ++checks;if(!passed){std::fprintf(stderr,"Archive transaction check failed: %s\n",message);std::exit(1);}
}
// Firmware callers keep these large objects in long-lived scratch, not task stacks.
State original{},candidate{},reloaded{},checkpoint{},other{};
ArchiveBatch scratch{},decoded{};
PetRecord coldPet{};
legacy_v1::State oldV1{};
legacy_v2::State oldV2{};
bool sameHead(ArchiveRef a,ArchiveRef b){return a.sequence==b.sequence&&a.checksum==b.checksum&&a.reserved==b.reserved;}
bool sameState(const State& a,const State& b){return std::memcmp(&a,&b,sizeof(a))==0;}
struct Blobs final : hw::ArchiveBlobStore {
  std::map<std::uint64_t,std::vector<std::uint8_t>> records;
  std::uint64_t highWater=0,failReadSequence=0;
  unsigned writes=0,reservations=0,failWriteAt=0;
  hw::BlobStatus writeFailure=hw::BlobStatus::Full,readFailure=hw::BlobStatus::IoError;
  bool persistFailedWrite=false;
  hw::BlobStatus read(std::uint64_t id,std::vector<std::uint8_t>& bytes) override {
    bytes.clear();if(id==failReadSequence)return readFailure;
    const auto found=records.find(id);if(found==records.end())return hw::BlobStatus::Missing;
    bytes=found->second;return hw::BlobStatus::Ok;
  }
  hw::BlobStatus reserveSequence(std::uint64_t& id) override {
    ++reservations;id=0;if(highWater==std::numeric_limits<std::uint64_t>::max())return hw::BlobStatus::Full;
    id=++highWater;return hw::BlobStatus::Ok;
  }
  hw::BlobStatus writeNew(std::uint64_t id,const std::vector<std::uint8_t>& bytes) override {
    ++writes;check(id&&id<=highWater,"archive writes use a reserved nonzero sequence");
    check(!bytes.empty()&&bytes.size()<=hw::kArchiveBlobBytes,"every staged encoded batch stays within 4KiB");
    if(records.count(id))return hw::BlobStatus::Exists;
    if(writes==failWriteAt) {if(persistFailedWrite)records[id]=bytes;return writeFailure;}
    records[id]=bytes;return hw::BlobStatus::Ok;
  }
};
enum class JournalFault { None, BeforeWrite, Torn, VerifyRead };
struct JournalStore final : hw::RecordStore {
  std::array<std::vector<std::uint8_t>,2> records;
  JournalFault next=JournalFault::None;
  bool failRead=false;
  unsigned writes=0;
  hw::ReadStatus read(unsigned slot,std::vector<std::uint8_t>& bytes) override {
    if(failRead){failRead=false;return hw::ReadStatus::Error;}
    bytes=records[slot];return bytes.empty()?hw::ReadStatus::Missing:hw::ReadStatus::Ok;
  }
  bool write(unsigned slot,const std::vector<std::uint8_t>& bytes) override {
    ++writes;const auto fault=next;next=JournalFault::None;
    if(fault==JournalFault::BeforeWrite)return false;
    records[slot]=bytes;
    if(fault==JournalFault::Torn){records[slot].resize(bytes.size()/2);return false;}
    if(fault==JournalFault::VerifyRead)failRead=true;
    return true;
  }
};
bool currentPayload(const void* payload,std::size_t size) {
  if(!payload||size!=sizeof(State))return false;
  std::uint16_t version=0;std::memcpy(&version,static_cast<const std::uint8_t*>(payload)+offsetof(State,version),sizeof(version));
  return version==kSaveVersion&&validateStatePayload(payload,size);
}
bool accepted(hw::LoadStatus status){return status==hw::LoadStatus::Loaded||status==hw::LoadStatus::Recovered;}
std::vector<std::uint8_t> fixture(const std::filesystem::path& path) {
  std::ifstream stream(path,std::ios::binary);check(stream.good(),"frozen migration fixture opens");
  return {std::istreambuf_iterator<char>(stream),std::istreambuf_iterator<char>()};
}
template<class Old> std::vector<std::uint8_t> expanded(const std::vector<std::uint8_t>& bytes,Old& old) {
  check(bytes.size()==sizeof(Old),"legacy byte count matches its frozen layout");std::memcpy(&old,bytes.data(),sizeof(old));
  check(validateStatePayload(&old,sizeof(old)),"original frozen legacy payload authenticates");
  // Expand a copy only; the independently generated frozen fixture is unchanged.
  while(old.monsterCount<12) {
    const auto i=old.monsterCount++;auto& pet=old.monsters[i];pet=old.monsters[0];
    pet.id=old.nextMonsterId++;pet.lineageId=++old.lineageCount;pet.partnerId=0;pet.bred=0;pet.hibernating=0;
    old.lineage[pet.lineageId-1]={pet.lineageId,0,0};
    std::snprintf(pet.nickname,sizeof(pet.nickname),"Founder %u",unsigned(i));
  }
  old.crc=hw::crc32(&old,offsetof(Old,crc));
  check(validateStatePayload(&old,sizeof(old)),"expanded legacy copy authenticates without altering original fixture");
  const auto* data=reinterpret_cast<const std::uint8_t*>(&old);return {data,data+sizeof(old)};
}
unsigned listed(FamilyArchive& archive,const State& state) {
  EntityId after=0;unsigned total=0;bool more=false;
  do {
    FamilyNode rows[5]{};std::uint8_t count=0;
    check(archive.listPets(state.gameUuid,state.archiveHead,after,rows,5,count,more)==ArchiveStatus::Ok,"committed family page reads");
    check(count<=5&&(!more||count),"family pagination is bounded and makes progress");
    for(unsigned i=0;i<count;++i){check(rows[i].id>after,"family page follows stable increasing IDs");after=rows[i].id;}
    total+=count;check(total<=1000,"family page traversal terminates");
  }while(more);
  return total;
}
void boundedChain(FamilyArchive& archive,const State& state) {
  auto head=state.archiveHead;unsigned count=0;
  while(head.sequence) {
    ArchiveRef previous{};check(archive.readBatch(state.gameUuid,head,decoded,previous)==ArchiveStatus::Ok,"exact committed linked batch authenticates");
    check(decoded.count&&decoded.count<=kArchiveBatchRecords&&previous.sequence<head.sequence,"batch count and links are bounded");
    head=previous;check(++count<=1000,"committed chain traversal terminates");
  }
  check(!head.checksum&&!head.reserved,"linked chain ends at exact empty reference");
}
void loadJournal(hw::SaveJournal& reader,FamilyArchive& archive) {
  std::size_t size=0;check(accepted(reader.load(&reloaded,sizeof(reloaded),size,currentPayload)),"current game journal recovers a complete state");
  check(size==sizeof(State)&&validateState(reloaded),"recovered state validates");
  check(hw::verifyFamilyHead(reloaded,archive,scratch)==ArchiveStatus::Ok,"recovered journal head names a complete immutable chain");
}
void testFreshAndExactHead() {
  Blobs blobs;FamilyArchive archive(blobs);JournalStore disk;hw::SaveJournal journal(disk,kSaveVersion);
  original=createGame(42,720);checkpoint=original;candidate=original;
  check(hw::stageInitialFamily(candidate,archive,scratch)==ArchiveStatus::Ok,"fresh family stages initial batch");
  check(sameState(original,checkpoint)&&candidate.archiveHead.sequence,"staging does not publish into original game");
  check(journal.save(&candidate,sizeof(candidate)),"fresh journal durably commits exact staged head");original=candidate;
  hw::SaveJournal reboot(disk,kSaveVersion);loadJournal(reboot,archive);
  check(sameState(original,reloaded)&&listed(archive,original)==1,"fresh commit reopens with one starter, not a fabricated history");
  boundedChain(archive,original);
  checkpoint=original;const auto writes=blobs.writes;
  check(hw::stageInitialFamily(candidate,archive,scratch)==ArchiveStatus::Corrupt&&blobs.writes==writes,"initial staging cannot reset an already committed head");
  candidate=original;candidate.archiveHead.checksum^=1;sealState(candidate);
  check(hw::verifyFamilyHead(candidate,archive,scratch)==ArchiveStatus::Corrupt,"wrong exact-head checksum is rejected");
  candidate=original;candidate.gameUuid.high^=1;sealState(candidate);
  check(hw::verifyFamilyHead(candidate,archive,scratch)==ArchiveStatus::Corrupt,"another game's head cannot be adopted");
  candidate=original;candidate.archiveHead.reserved=1;sealState(candidate);
  check(hw::verifyFamilyHead(candidate,archive,scratch)==ArchiveStatus::Corrupt,"reserved head metadata cannot be ignored");
  check(sameState(original,checkpoint),"invalid head probes leave authoritative game unchanged");
}
void testLegacyMultiBatch(const std::vector<std::uint8_t>& raw) {
  check(bool(importStatePayload(raw.data(),raw.size(),original)),"expanded frozen legacy state imports");checkpoint=original;
  Blobs blobs;FamilyArchive archive(blobs);JournalStore disk;hw::SaveJournal journal(disk,kSaveVersion);
  candidate=original;check(hw::stageInitialFamily(candidate,archive,scratch)==ArchiveStatus::Ok,"legacy family migration stages all batches");
  check(blobs.records.size()>1,"legacy migration spans multiple immutable batches");
  check(sameState(original,checkpoint),"legacy staging preserves source state until journal commit");
  check(journal.save(&candidate,sizeof(candidate)),"migrated family head commits to current journal");original=candidate;
  hw::SaveJournal reboot(disk,kSaveVersion);loadJournal(reboot,archive);
  check(sameState(reloaded,original)&&listed(archive,reloaded)==12,"multi-batch migration exposes every retained family member exactly once");
  check(reloaded.totalSteps==checkpoint.totalSteps&&reloaded.inventory.food==checkpoint.inventory.food&&reloaded.rng==checkpoint.rng,"migration invents no steps, meals, or RNG advancement");
  boundedChain(archive,reloaded);
}
void testPartialInitialFailure(const std::vector<std::uint8_t>& raw) {
  check(bool(importStatePayload(raw.data(),raw.size(),original)),"partial initial migration fixture imports");checkpoint=original;candidate=original;
  Blobs blobs;FamilyArchive archive(blobs);blobs.failWriteAt=2;blobs.writeFailure=hw::BlobStatus::Full;
  check(hw::stageInitialFamily(candidate,archive,scratch)==ArchiveStatus::Full,"full storage interrupts multi-batch initial staging");
  check(sameState(original,checkpoint)&&!candidate.archiveHead.sequence,"partial staging cannot publish a partial head");
  check(!blobs.records.empty(),"partial staging leaves a harmless durable orphan");const auto orphans=blobs.records;
  check(listed(archive,original)==0,"uncommitted orphan batches are invisible from empty original head");
  candidate=original;blobs.failWriteAt=0;
  check(hw::stageInitialFamily(candidate,archive,scratch)==ArchiveStatus::Ok,"retry stages a new complete initial chain");
  check(candidate.archiveHead.sequence>orphans.rbegin()->first&&listed(archive,candidate)==12,"retry uses fresh sequences and does not double-list orphan births");
  for(const auto& item:orphans)check(blobs.records.at(item.first)==item.second,"retry never rewrites an orphan blob");
  boundedChain(archive,candidate);
}
int indexOf(const State& state,EntityId id){for(unsigned i=0;i<state.monsterCount;++i)if(state.monsters[i].id==id)return int(i);return -1;}
void prepareColdBase(const std::vector<std::uint8_t>& raw,Blobs& blobs,FamilyArchive& archive,hw::SaveJournal& journal) {
  check(bool(importStatePayload(raw.data(),raw.size(),original)),"paired-parent legacy fixture imports");
  original.battle={};original.event={};original.pendingRecruitId=0;
  original.world.x=4;original.world.y=4;original.world.inTown=0;original.world.camp=1;
  check(original.monsterCount>=3&&original.monsters[0].bred&&original.monsters[1].bred,"frozen family fixture retains lifetime parents and child");
  original.partyCount=1;original.party[0]=2;original.monsters[0].hibernating=1;sealState(original);
  check(validateState(original),"home cold-storage fixture remains valid");candidate=original;
  check(hw::stageInitialFamily(candidate,archive,scratch)==ArchiveStatus::Ok&&journal.save(&candidate,sizeof(candidate)),"base family and exact head commit before cold transaction");
  original=candidate;checkpoint=original;check(!blobs.records.empty(),"base family has durable immutable records");
}
void makeColdCandidate() {
  candidate=original;check(bool(coldArchive(candidate,0)),"non-party hibernating parent can move to cold archive");
  check(validateState(candidate)&&candidate.monsterCount+1==original.monsterCount,"cold candidate evicts one resident without deleting ownership");
}
void testDeltaFailures(const std::vector<std::uint8_t>& raw) {
  for(const auto failure:{hw::BlobStatus::Full,hw::BlobStatus::IoError}) {
    Blobs blobs;FamilyArchive archive(blobs);JournalStore disk;hw::SaveJournal journal(disk,kSaveVersion);
    prepareColdBase(raw,blobs,archive,journal);const auto oldBlobs=blobs.records;makeColdCandidate();
    blobs.failWriteAt=blobs.writes+1;blobs.writeFailure=failure;blobs.persistFailedWrite=true;bool appended=false;
    const auto expected=failure==hw::BlobStatus::Full?ArchiveStatus::Full:ArchiveStatus::IoError;
    check(hw::stageFamilyDelta(original,candidate,archive,scratch,appended)==expected,"failed immutable append surfaces full/IO failure");
    check(sameState(original,checkpoint)&&sameHead(candidate.archiveHead,original.archiveHead),"append failure preserves authoritative state and exact candidate head");
    check(original.inventory.food==checkpoint.inventory.food&&original.rng==checkpoint.rng,"append failure spends no authoritative food or RNG");
    for(const auto& item:oldBlobs)check(blobs.records.at(item.first)==item.second,"failed delta never rewrites committed history");
    check(archive.getPet(original.gameUuid,original.archiveHead,original.monsters[0].id,coldPet)==ArchiveStatus::Missing,"orphan cold payload is invisible from original head");
    hw::SaveJournal reboot(disk,kSaveVersion);loadJournal(reboot,archive);check(sameState(reloaded,original),"journal remains on old resident state after append failure");
  }
}
void testJournalFailures(const std::vector<std::uint8_t>& raw) {
  for(const auto fault:{JournalFault::BeforeWrite,JournalFault::Torn,JournalFault::VerifyRead}) {
    Blobs blobs;FamilyArchive archive(blobs);JournalStore disk;hw::SaveJournal journal(disk,kSaveVersion);
    prepareColdBase(raw,blobs,archive,journal);const auto oldJournal=disk.records;makeColdCandidate();bool appended=false;
    check(hw::stageFamilyDelta(original,candidate,archive,scratch,appended)==ArchiveStatus::Ok&&appended,"cold payload appends before candidate journal save");
    const auto orphanHead=candidate.archiveHead;other=candidate;
    disk.next=fault;check(!journal.save(&candidate,sizeof(candidate)),"failed/torn/unverified journal save does not authorize publication");
    check(sameState(original,checkpoint),"journal failure cannot mutate live ownership, food, RNG, or head");
    check(disk.records[1]==oldJournal[1],"failed candidate save leaves earlier physical journal slot intact");
    hw::SaveJournal reboot(disk,kSaveVersion);loadJournal(reboot,archive);
    check(sameState(reloaded,fault==JournalFault::VerifyRead?other:original),"reboot accepts only a fully committed old or new journal record");
    check(archive.getPet(original.gameUuid,original.archiveHead,original.monsters[0].id,coldPet)==ArchiveStatus::Missing,"appended orphan cannot override old exact journal head");
    makeColdCandidate();appended=false;
    check(hw::stageFamilyDelta(original,candidate,archive,scratch,appended)==ArchiveStatus::Ok&&appended,"retry appends a fresh immutable transaction");
    check(candidate.archiveHead.sequence>orphanHead.sequence,"journal failure retry does not reuse old blob sequence");
    check(journal.save(&candidate,sizeof(candidate)),"retried candidate journal commits");original=candidate;
    hw::SaveJournal finalBoot(disk,kSaveVersion);loadJournal(finalBoot,archive);
    check(sameState(original,reloaded)&&listed(archive,reloaded)==checkpoint.monsterCount,"retry exposes complete family exactly once");
    check(archive.getPet(reloaded.gameUuid,reloaded.archiveHead,checkpoint.monsters[0].id,coldPet)==ArchiveStatus::Ok,"committed retry exposes cold pet payload");
    boundedChain(archive,reloaded);
  }
}
void testColdRestoreAndCorruption(const std::vector<std::uint8_t>& raw) {
  Blobs blobs;FamilyArchive archive(blobs);JournalStore disk;hw::SaveJournal journal(disk,kSaveVersion);
  prepareColdBase(raw,blobs,archive,journal);const Monster expected=original.monsters[0];const auto childId=original.monsters[2].id,partnerId=original.monsters[1].id;
  makeColdCandidate();bool appended=false;check(hw::stageFamilyDelta(original,candidate,archive,scratch,appended)==ArchiveStatus::Ok&&journal.save(&candidate,sizeof(candidate)),"cold pet and candidate head commit atomically");original=candidate;
  check(archive.getPet(original.gameUuid,original.archiveHead,expected.id,coldPet)==ArchiveStatus::Ok,"cold payload is reachable by exact committed head");
  check(coldPet.format==kArchivePetFormat&&coldPet.monsterBytes==sizeof(Monster)&&std::memcmp(coldPet.monster,&expected,sizeof(expected))==0,"cold archive retains complete monster byte payload");
  FamilyNode child{};check(archive.parents(original.gameUuid,original.archiveHead,childId,child)==ArchiveStatus::Ok&&((child.parentA==expected.id&&child.parentB==partnerId)||(child.parentB==expected.id&&child.parentA==partnerId)),"archived parent remains in child's permanent ancestry");
  check(related(original,expected.id,childId,&archive),"relatedness still sees cold parent");candidate=original;
  check(bool(restoreCold(candidate,coldPet))&&validateState(candidate),"cold pet can restore into warm home cache");
  auto converted=createGame();converted.monsters[0]=expected;check(bool(upgradeProgression(converted)),"archived legacy progression upgrades");
  const int restored=indexOf(candidate,expected.id);check(restored>=0&&std::memcmp(&candidate.monsters[restored],&converted.monsters[0],sizeof(expected))==0,"restoration retains all choices and lifetime partnership with proportional progression conversion");
  appended=false;check(hw::stageFamilyDelta(original,candidate,archive,scratch,appended)==ArchiveStatus::Ok&&journal.save(&candidate,sizeof(candidate)),"restored resident and exact head commit");original=candidate;
  hw::SaveJournal reboot(disk,kSaveVersion);loadJournal(reboot,archive);
  check(sameState(original,reloaded)&&listed(archive,reloaded)==3,"cold/restore transaction never duplicates a family member");
  other=original;const int a=indexOf(other,expected.id),b=indexOf(other,partnerId);
  check(a>=0&&b>=0,"restored paired parents are both resident");
  other.world.x=2;other.world.y=7;other.world.inTown=1;other.world.visited[65]=other.world.revealed[65]=1;
  for(unsigned i=0;i<3;++i)other.world.townDiscovered[i]=other.world.guardianDefeated[i]=1;
  other.breederUnlocked=1;other.partyCount=2;other.party[0]=std::uint8_t(a);other.party[1]=std::uint8_t(b);
  other.monsters[a].hibernating=other.monsters[b].hibernating=0;other.monsters[a].sleeping=other.monsters[b].sleeping=0;sealState(other);checkpoint=other;
  check(breed(other,std::uint8_t(a),std::uint8_t(b),Inheritance{},&archive).error==Error::AlreadyPaired&&sameState(other,checkpoint),"cold/restore cannot reset one-birth partnership or spend another meal");
  const auto complete=blobs.records;const auto oldest=blobs.records.begin()->first;checkpoint=original;
  blobs.records.erase(oldest);
  check(hw::verifyFamilyHead(original,archive,scratch)==ArchiveStatus::Missing,"missing committed ancestor batch fails explicitly");
  blobs.records=complete;blobs.records.at(oldest)[10]^=0x40;
  check(hw::verifyFamilyHead(original,archive,scratch)==ArchiveStatus::Corrupt,"committed batch CRC damage cannot truncate history silently");
  blobs.records=complete;blobs.failReadSequence=oldest;
  check(hw::verifyFamilyHead(original,archive,scratch)==ArchiveStatus::IoError,"committed chain read failure is not empty history");
  check(sameState(original,checkpoint),"archive corruption probes never modify live state");
  blobs.failReadSequence=0;check(hw::verifyFamilyHead(original,archive,scratch)==ArchiveStatus::Ok,"recovered backing bytes restore exact chain validation");
}
void testNewBirthGoodbye() {
 Blobs blobs;FamilyArchive archive(blobs);original=createGame(19,720);
 original.monsterCount=original.lineageCount=2;original.nextMonsterId=3;original.ownedSpecies[0]=2;
 original.monsters[1]=original.monsters[0];original.monsters[1].id=original.monsters[1].lineageId=2;original.lineage[1]={2,0,0,1};
 for(unsigned i=0;i<2;++i){auto&m=original.monsters[i];m.stage=m.growthShownStage=3;m.growth=100;m.sex=i;}
 original.partyCount=2;original.party[0]=0;original.party[1]=1;
 original.world.x=2;original.world.y=7;original.world.inTown=1;original.breederUnlocked=1;original.world.visited[65]=original.world.revealed[65]=1;
 for(unsigned i=0;i<3;++i)original.world.townDiscovered[i]=1;
 original.world.guardianDefeated[0]=original.world.guardianDefeated[1]=1;
 original.affectionCount=1;original.affection[0]={1,2,100,0,0};sealState(original);
 check(validateState(original),"new unrelated adult founders fixture valid");
 check(hw::stageInitialFamily(original,archive,scratch)==ArchiveStatus::Ok,"new founders archive valid");
 bool single=false,twins=false,failed=false;
 for(unsigned seed=1;seed<=2000&&!(single&&twins&&failed);++seed){candidate=original;candidate.rng=seed;sealState(candidate);const auto r=breed(candidate,0,1,Inheritance{},&archive);check(bool(r),"eligible parents can attempt breeding");
  if(!(r.events&Born)){check(!candidate.pendingRecruitId&&!candidate.monsters[0].bred&&candidate.monsterCount==2,"failed attempt keeps both parents and no goodbye");failed=true;continue;}
  check(candidate.pendingRecruitId==r.monsterId&&candidate.monsters[0].id==1&&candidate.monsters[1].id==2,"successful birth persists goodbye while parents remain visible");
  bool appended=false;check(hw::stageFamilyDelta(original,candidate,archive,scratch,appended)==ArchiveStatus::Ok,"birth commits valid baby ancestry before farewell");
  checkpoint=candidate;check(bool(act(candidate,{ActionKind::AckRecruit},&archive)),"new birth goodbye acknowledged");
  check(hw::stageFamilyDelta(checkpoint,candidate,archive,scratch,appended)==ArchiveStatus::Ok,"new departure ancestry commits");
  check(candidate.monsterCount==r.quantity&&candidate.partyCount==0&&!candidate.pendingRecruitId&&validateFamilyState(candidate,archive)==ArchiveStatus::Ok,"single/twin eggs survive in the nursery with permanent valid parents; hatch creates the next party");
  if(r.quantity==2)twins=true;else single=true;
 }
 check(single&&twins&&failed,"single birth twins and failed breeding all exercised");
}
void testPermanentGoodbye(const std::vector<std::uint8_t>& raw) {
 Blobs blobs;FamilyArchive archive(blobs);JournalStore disk;hw::SaveJournal journal(disk,kSaveVersion);
 prepareColdBase(raw,blobs,archive,journal);
 const auto first=original.monsters[0].id,second=original.monsters[1].id,baby=original.monsters[2].id;
 const auto priorCount=original.monsterCount;original.pendingRecruitId=baby;sealState(original);
 check(journal.save(&original,sizeof(original)),"pending goodbye is durable before departure");checkpoint=original;
 candidate=original;check(bool(act(candidate,{ActionKind::AckRecruit},&archive)),"acknowledging goodbye removes exactly the parents");
 check(candidate.monsterCount+2==priorCount&&indexOf(candidate,first)<0&&indexOf(candidate,second)<0&&indexOf(candidate,baby)>=0,"baby and unrelated monsters survive goodbye");
 check(validateState(candidate),"departure retains State3 validity");bool appended=false;
 check(hw::stageFamilyDelta(original,candidate,archive,scratch,appended)==ArchiveStatus::Ok&&appended,"departure history appends before publishing ownership");
 check(sameState(original,checkpoint),"staging departure never removes live parents before durable root");
 check(journal.save(&candidate,sizeof(candidate)),"departure commits exact root");original=candidate;
 check(validateFamilyState(original,archive)==ArchiveStatus::Ok,"departed ancestry and owned counts validate");
 FamilyNode parent{},child{};check(familyNode(original,first,parent,&archive)==ArchiveStatus::Ok&&(parent.flags&FamilyDeparted),"departed parent remains in unlimited ancestry");
 check(familyNode(original,baby,child,&archive)==ArchiveStatus::Ok&&(child.parentA==first||child.parentB==first),"child retains parent links");
 check(archive.getPet(original.gameUuid,original.archiveHead,first,coldPet)==ArchiveStatus::Ok,"departed parent's immutable record retained");
 candidate=original;check(restoreCold(candidate,coldPet).error==Error::Locked&&sameState(candidate,original),"departed parents cannot return through cold storage");
 FamilyNode rows[4]{};unsigned char count=0;bool more=false;check(hw::listColdFamily(original,archive,0,rows,4,count,more)==ArchiveStatus::Ok&&count==0,"departed parents absent from visitable stable");
 hw::SaveJournal reboot(disk,kSaveVersion);loadJournal(reboot,archive);check(sameState(reloaded,original),"reboot preserves baby and completed departure without replay");
}
}
int main(int argc,char** argv) {
  const auto directory=argc>1?std::filesystem::path(argv[1]):std::filesystem::path(__FILE__).parent_path()/"fixtures";
  const auto rawV1=fixture(directory/"state-v1-earthwild-0.1.6.bin"),rawV2=fixture(directory/"state-v2-earthwild-0.1.7.bin");
  const auto unchangedV1=rawV1,unchangedV2=rawV2;
  const auto manyV1=expanded(rawV1,oldV1),manyV2=expanded(rawV2,oldV2);
  testFreshAndExactHead();testLegacyMultiBatch(manyV1);testLegacyMultiBatch(manyV2);testPartialInitialFailure(manyV2);
  testDeltaFailures(rawV2);testJournalFailures(rawV2);testColdRestoreAndCorruption(rawV2);testPermanentGoodbye(rawV2);testNewBirthGoodbye();
  check(rawV1==unchangedV1&&rawV2==unchangedV2,"all transactions preserve in-memory frozen fixture bytes");
  check(fixture(directory/"state-v1-earthwild-0.1.6.bin")==unchangedV1&&fixture(directory/"state-v2-earthwild-0.1.7.bin")==unchangedV2,"frozen on-disk v1/v2 fixture bytes remain unchanged");
  std::printf("archive transactions: %u checks passed (migration, exact-head commits, orphan recovery, immutable retry, cold restoration)\n",checks);
}
