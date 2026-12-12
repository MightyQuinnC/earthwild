#include "../core/hearthwild.hpp"
#include "../core/legacy_v1.hpp"
#include "../runtime/save_journal.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace {
using namespace hearthwild;
unsigned checks=0;
void check(bool passed,const char* message) {
  ++checks;
  if(!passed) {std::fprintf(stderr,"Migration check failed: %s\n",message);std::exit(1);}
}
enum class Fault { None, TornHeader, TornPayload, VerifyRead };
struct Bank final : hw::RecordStore {
  std::array<std::vector<std::uint8_t>,2> records;
  unsigned writes=0;
  bool readOnly=false,failNextRead=false;
  Fault nextFault=Fault::None;
  hw::ReadStatus read(unsigned slot,std::vector<std::uint8_t>& out) override {
    if(failNextRead) {failNextRead=false;return hw::ReadStatus::Error;}
    out=records[slot];return out.empty()?hw::ReadStatus::Missing:hw::ReadStatus::Ok;
  }
  bool write(unsigned slot,const std::vector<std::uint8_t>& bytes) override {
    ++writes;
    if(readOnly)return false;
    records[slot]=bytes;
    const auto fault=nextFault;nextFault=Fault::None;
    if(fault==Fault::TornHeader||fault==Fault::TornPayload) {
      records[slot].resize(fault==Fault::TornHeader?20:bytes.size()/2);
      return false;
    }
    if(fault==Fault::VerifyRead)failNextRead=true;
    return true;
  }
};
using Raw=std::array<std::uint8_t,sizeof(State)>;
bool isVersion(const void* payload,std::size_t size,std::uint16_t wanted) {
  const auto expectedSize=wanted==1?sizeof(legacy_v1::State):sizeof(State);
  if(!payload||size!=expectedSize)return false;
  std::uint16_t version=0;
  std::memcpy(&version,static_cast<const std::uint8_t*>(payload)+offsetof(State,version),sizeof(version));
  return version==wanted&&validateStatePayload(payload,size);
}
bool oldPayload(const void* p,std::size_t n) {return isVersion(p,n,1);}
bool newPayload(const void* p,std::size_t n) {return isVersion(p,n,kSaveVersion);}
bool accepted(hw::LoadStatus status) {
  return status==hw::LoadStatus::Loaded||status==hw::LoadStatus::Recovered;
}
std::vector<std::uint8_t> readFixture(const std::filesystem::path& path) {
  std::ifstream file(path,std::ios::binary);
  check(file.good(),"frozen v1 fixture opens");
  return {std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
}
Bank seedLegacy(const std::vector<std::uint8_t>& fixture) {
  Bank bank;hw::SaveJournal writer(bank,1);
  check(writer.save(fixture.data(),fixture.size()),"seed first real schema-1 record");
  check(writer.save(fixture.data(),fixture.size()),"seed second real schema-1 record");
  bank.readOnly=true;return bank;
}
bool readImported(Bank& bank,std::uint32_t schema,State& destination) {
  Raw raw{};std::size_t size=0;hw::SaveJournal reader(bank,schema);
  if(!accepted(reader.load(raw.data(),raw.size(),size,schema==1?oldPayload:newPayload)))return false;
  return bool(importStatePayload(raw.data(),size,destination))&&validateState(destination);
}
// Only the journal/core migration boundary is modeled here. The production NVS
// activation marker and boot selection policy have their own integration tests.
bool migrateIntoSeparateBank(Bank& legacy,Bank& current,State& destination) {
  State imported{};
  if(!readImported(legacy,1,imported))return false;
  Raw ignored{};std::size_t size=0;hw::SaveJournal writer(current,kSaveVersion);
  const auto status=writer.load(ignored.data(),ignored.size(),size,newPayload);
  if(status==hw::LoadStatus::IoError)return false;
  if(!writer.save(&imported,sizeof(imported)))return false;
  destination=imported;return true;
}
void rollbackStillReadsV1(Bank& legacy,const std::vector<std::uint8_t>& fixture) {
  Raw out{};std::size_t size=0;hw::SaveJournal rollback(legacy,1);
  check(accepted(rollback.load(out.data(),out.size(),size,oldPayload)),"schema-1 rollback reader still loads legacy bank");
  check(size==fixture.size()&&std::memcmp(out.data(),fixture.data(),size)==0,"rollback sees original frozen progress byte for byte");
}
void preservedProgress(const legacy_v1::State& old,const State& current) {
  check(current.version==kSaveVersion&&validateState(current),"import produces authenticated v3 state");
  check(current.rng==old.rng&&current.nextBattleId==old.nextBattleId,"migration consumes no RNG or encounter IDs");
  check(current.totalSteps==12345&&current.wallMinute==old.wallMinute&&current.elapsedSecond==1823&&current.savedWallSecond==old.savedWallSecond,"walking and RTC checkpoints survive migration");
  check(current.monsterCount==2&&current.partyCount==2&&current.nextMonsterId==old.nextMonsterId,"ownership and team survive migration");
  check(std::memcmp(&current.world,&old.world,sizeof(old.world))==0,"map discovery and town restoration survive migration");
  check(std::memcmp(&current.inventory,&old.inventory,sizeof(old.inventory))==0,"migration grants and spends no inventory");
  check(std::memcmp(&current.battle,&old.battle,sizeof(old.battle))==0&&current.battle.phase==BattlePhase::Manual&&current.battle.commandMask==1,"partially planned manual battle survives without automatic turn");
  check(std::memcmp(current.quests,old.quests,sizeof(old.quests))==0&&std::memcmp(current.reports,old.reports,sizeof(old.reports))==0,"quest progress and journal survive migration");
  check(current.pendingRecruitId==old.pendingRecruitId&&current.knownRecipeHints==old.knownRecipeHints,"pending adoption and recipe hints survive migration");
  check(current.lineageCount==old.monsterCount&&current.affectionCount==old.affectionCount,"resident ancestry and courtship counts survive migration");
  auto parentId=[&old](std::uint16_t lineageId)->EntityId {for(unsigned i=0;i<old.monsterCount;++i)if(old.monsters[i].lineageId==lineageId)return old.monsters[i].id;return 0;};
  for(unsigned i=0;i<current.monsterCount;++i) {
    const auto& source=old.lineage[old.monsters[i].lineageId-1];const auto& target=current.lineage[i];
    check(target.id==old.monsters[i].id&&target.parentA==parentId(source.parentA)&&target.parentB==parentId(source.parentB)&&target.generation>=1,"ancestry IDs translate fieldwise without truncation");
  }
  for(unsigned i=0;i<old.affectionCount;++i) {
    const auto& source=old.affection[i];const auto& target=current.affection[i];
    check(target.a==source.a&&target.b==source.b&&target.value==source.value&&target.separatedAwakeMinutes==source.separatedAwakeMinutes,"courtship IDs and counters translate fieldwise");
  }
  for(unsigned i=0;i<old.monsterCount;++i) {
    const auto& before=old.monsters[i];const auto& after=current.monsters[i];
    check(after.id==before.id&&after.stage==before.stage&&after.growth==before.growth&&after.bond==before.bond&&std::memcmp(after.nickname,before.nickname,sizeof(before.nickname))==0,"companion identity and growth remain intact");
    check(after.activeCount==before.activeCount&&std::memcmp(after.activeSpells,before.activeSpells,sizeof(before.activeSpells))==0,"all four selected legacy spells retain their order");
    check(after.passiveCount==before.passiveCount&&std::memcmp(after.passives,before.passives,sizeof(before.passives))==0,"legacy passives retain their identity");
    check(after.hp==before.hp&&after.mp==before.mp&&after.sleepStartHp==before.sleepStartHp&&after.sleepStartMp==before.sleepStartMp,"v1 health mana and sleep baselines are not healed by translation");
    check(after.level==before.level&&after.xp==before.xp&&after.grade==before.grade,"migration grants no levels XP or breeding grade");
    check((after.spellHistory&before.spellHistory)==before.spellHistory&&(after.pendingSpells&before.pendingSpells)==before.pendingSpells,"learned and pending legacy spells are retained");
  }
}
void testLowVitalsAndStrictBanks(const std::vector<std::uint8_t>& fixture) {
  legacy_v1::State low{};std::memcpy(&low,fixture.data(),sizeof(low));
  low.monsters[0].hp=1;low.monsters[0].mp=4;
  low.crc=hw::crc32(&low,offsetof(legacy_v1::State,crc));
  std::vector<std::uint8_t> bytes(sizeof(low));std::memcpy(bytes.data(),&low,sizeof(low));
  check(oldPayload(bytes.data(),bytes.size()),"authentic low-health v1 fixture passes only the legacy ingress");
  auto legacy=seedLegacy(bytes);Bank current;State imported{};
  check(migrateIntoSeparateBank(legacy,current,imported),"low-health v1 checkpoint migrates through a verified separate journal");
  check(imported.monsters[0].hp==1&&imported.monsters[0].mp==4&&imported.rng==low.rng,"low health mana and RNG remain exact after first v3 save");
  State rebooted{};check(readImported(current,kSaveVersion,rebooted)&&rebooted.monsters[0].hp==1&&rebooted.monsters[0].mp==4,"verified v3 reboot does not heal the migrated companion");
  Bank wrongCurrent;hw::SaveJournal misleading(wrongCurrent,kSaveVersion);
  check(misleading.save(bytes.data(),bytes.size()),"construct valid transport with mismatched legacy inner format");
  check(!readImported(wrongCurrent,kSaveVersion,rebooted),"current bank rejects a schema-2 envelope around a legacy payload");
  Bank wrongLegacy;hw::SaveJournal misleadingOld(wrongLegacy,1);
  check(misleadingOld.save(&imported,sizeof(imported)),"construct valid legacy envelope around a current payload");
  check(!readImported(wrongLegacy,1,rebooted),"legacy bank rejects current payload rather than interpreting its layout");
}
void testInterruptedFirstWrite(const std::vector<std::uint8_t>& fixture,Fault fault) {
  auto legacy=seedLegacy(fixture);const auto untouched=legacy.records;const auto writes=legacy.writes;
  Bank current;current.nextFault=fault;State imported{};
  check(!migrateIntoSeparateBank(legacy,current,imported),"unverified first v3 write cannot enable migrated game");
  check(legacy.records==untouched&&legacy.writes==writes,"failed first v3 save never writes legacy bank");
  State recovered{};
  if(fault==Fault::VerifyRead) {
    check(readImported(current,kSaveVersion,recovered),"fully committed v3 record survives failed verification read");
  } else {
    check(!readImported(current,kSaveVersion,recovered),"torn first v3 record cannot authenticate");
    check(migrateIntoSeparateBank(legacy,current,recovered),"next boot retries from untouched v1 and verifies v3 save");
  }
  check(recovered.totalSteps==12345&&recovered.battle.commandMask==1,"first-save recovery preserves exact imported progress");
  rollbackStillReadsV1(legacy,fixture);
  check(legacy.records==untouched&&legacy.writes==writes,"retry and rollback reader leave both legacy records unchanged");
}
void testContinuedV2Saves(const std::vector<std::uint8_t>& fixture) {
  auto legacy=seedLegacy(fixture);const auto untouched=legacy.records;const auto legacyWrites=legacy.writes;
  Bank current;State game{};check(migrateIntoSeparateBank(legacy,current,game),"initial independent v3 bank commits");
  hw::SaveJournal autosave(current,kSaveVersion);Raw raw{};std::size_t size=0;
  check(accepted(autosave.load(raw.data(),raw.size(),size,newPayload)),"v3 journal resumes sequence after migration");
  for(unsigned i=0;i<3;++i) {
    check(bool(addSteps(game,300)),"actual new walking is accepted after migration");
    check(autosave.save(&game,sizeof(game)),"subsequent v3 autosave commits");
  }
  State latest{};check(readImported(current,kSaveVersion,latest),"new firmware reads valid current bank");
  check(latest.totalSteps==13245&&latest.totalSteps!=12345,"valid v3 bank preserves newer progress rather than legacy snapshot");
  check(latest.battle.phase==BattlePhase::Manual&&latest.battle.commandMask==1,"ordinary saves do not take over manual battle");
  const auto paid=game.totalSteps;
  check(bool(addSteps(game,300)),"new pending credit exists before interrupted autosave");
  current.nextFault=Fault::TornPayload;check(!autosave.save(&game,sizeof(game)),"later torn v3 save reports failure");
  check(readImported(current,kSaveVersion,latest)&&latest.totalSteps==paid,"later interruption recovers last complete v3 checkpoint");
  rollbackStillReadsV1(legacy,fixture);
  check(legacy.records==untouched&&legacy.writes==legacyWrites,"arbitrary v3 alternation preserves old-firmware rollback bank");
}
void testRejectedPayloads(const std::vector<std::uint8_t>& fixture) {
  auto invalid=fixture;legacy_v1::State old{};std::memcpy(&old,invalid.data(),sizeof(old));
  old.monsters[0].species=255;
  old.crc=hw::crc32(&old,offsetof(legacy_v1::State,crc));
  std::memcpy(invalid.data(),&old,sizeof(old));
  check(!validateStatePayload(invalid.data(),invalid.size()),"valid CRC does not authorize an invalid legacy monster");
  State destination=createGame(99,720);const auto before=destination;
  check(!importStatePayload(invalid.data(),invalid.size(),destination),"legacy converter rejects invalid semantic graph");
  check(std::memcmp(&destination,&before,sizeof(before))==0,"failed conversion leaves destination untouched");
  auto legacy=seedLegacy(invalid);const auto unchanged=legacy.records;const auto writes=legacy.writes;Bank current;
  check(!migrateIntoSeparateBank(legacy,current,destination)&&current.writes==0,"invalid legacy graph causes zero v3 writes");
  check(legacy.records==unchanged&&legacy.writes==writes,"invalid legacy records are preserved for recovery");
  auto damaged=fixture;damaged[100]^=0x80;
  check(!importStatePayload(damaged.data(),damaged.size(),destination),"legacy payload CRC damage is rejected");
  check(!importStatePayload(fixture.data(),fixture.size()-1,destination),"truncated frozen payload is rejected");
  check(!importStatePayload(nullptr,fixture.size(),destination),"missing payload is rejected");
  auto unknown=fixture;std::uint16_t version=99;
  std::memcpy(unknown.data()+offsetof(legacy_v1::State,version),&version,sizeof(version));
  check(!importStatePayload(unknown.data(),unknown.size(),destination),"unknown same-size payload version is rejected");
  check(std::memcmp(&destination,&before,sizeof(before))==0&&current.writes==0,"all rejected conversions preserve destination and storage");
}
}
int main(int argc,char** argv) {
  const auto path=argc>1?std::filesystem::path(argv[1]):std::filesystem::path(__FILE__).parent_path()/"fixtures/state-v1-earthwild-0.1.6.bin";
  const auto fixture=readFixture(path);
  check(fixture.size()==9536,"fixture has frozen released v1 payload size");
  check(oldPayload(fixture.data(),fixture.size()),"released v1 fixture authenticates before conversion");
  legacy_v1::State old{};std::memcpy(&old,fixture.data(),sizeof(old));State imported{};
  const auto result=importStatePayload(fixture.data(),fixture.size(),imported);
  check(bool(result)&&(result.events&Changed),"v1 import explicitly requests a new-format checkpoint");
  preservedProgress(old,imported);
  testInterruptedFirstWrite(fixture,Fault::TornHeader);
  testInterruptedFirstWrite(fixture,Fault::TornPayload);
  testInterruptedFirstWrite(fixture,Fault::VerifyRead);
  testContinuedV2Saves(fixture);
  testRejectedPayloads(fixture);
  testLowVitalsAndStrictBanks(fixture);
  std::printf("save migration: %u checks passed (frozen v1, independent v3 bank, interruption, rollback, semantic rejection)\n",checks);
}
