#include "../runtime/save_journal.hpp"
#include "../runtime/step_detector.hpp"
#include "../runtime/confirmed_checkpoint.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

struct MemoryStore : hw::RecordStore {
  std::vector<std::uint8_t> slots[2];
  bool fail=false, tear=false, io=false,failReadAfterWrite=false;
  unsigned writes=0;
  hw::ReadStatus read(unsigned s,std::vector<std::uint8_t>& out) override {
    if(io) return hw::ReadStatus::Error;
    out=slots[s]; return out.empty()?hw::ReadStatus::Missing:hw::ReadStatus::Ok;
  }
  bool write(unsigned s,const std::vector<std::uint8_t>& b) override {
    if(fail) return false;
    ++writes;
    slots[s]=b;
    if(tear) { slots[s].resize(b.size()/2); return false; }
    if(failReadAfterWrite) io=true;
    return true;
  }
};
bool isPositive(const void* p,std::size_t s) { int value=0; if(s!=sizeof(value)) return false; std::memcpy(&value,p,s); return value>0; }
int main() {
  using hw::LoadStatus;
  assert(hw::crc32("123456789",9)==0xcbf43926);
  MemoryStore mem; hw::SaveJournal journal(mem,1); int value=7,out=0; std::size_t bytes=0;
  assert(journal.load(&out,sizeof(out),bytes)==LoadStatus::Empty);
  assert(journal.save(&value,sizeof(value)) && journal.sequence()==1);
  value=8; assert(journal.save(&value,sizeof(value)));
  hw::SaveJournal reboot(mem,1);
  assert(reboot.load(&out,sizeof(out),bytes,isPositive)==LoadStatus::Loaded && out==8 && bytes==4);
  mem.tear=true; value=9; assert(!reboot.save(&value,sizeof(value)) && reboot.sequence()==2);
  hw::SaveJournal interrupted(mem,1);
  assert(interrupted.load(&out,sizeof(out),bytes)==LoadStatus::Recovered && out==8);
  mem.tear=false; assert(interrupted.save(&value,sizeof(value)));
  hw::SaveJournal repaired(mem,1);
  assert(repaired.load(&out,sizeof(out),bytes)==LoadStatus::Loaded && out==9);
  // Header corruption cannot turn an older valid payload into a newer record.
  mem.slots[1][16]^=0x40;
  hw::SaveJournal corrupt(mem,1);
  assert(corrupt.load(&out,sizeof(out),bytes)==LoadStatus::Recovered && out==8);
  mem.fail=true; value=10; assert(!corrupt.save(&value,sizeof(value)));
  mem.fail=false;
  hw::SaveJournal incompatible(mem,2);
  assert(incompatible.load(&out,sizeof(out),bytes)==LoadStatus::Corrupt);
  mem.io=true; assert(incompatible.load(&out,sizeof(out),bytes)==LoadStatus::IoError);
  mem.io=false;
  MemoryStore semantic; hw::SaveJournal checked(semantic,1);
  value=2; assert(checked.save(&value,4)); value=-1; assert(checked.save(&value,4));
  hw::SaveJournal semanticReboot(semantic,1);
  assert(semanticReboot.load(&out,sizeof(out),bytes,isPositive)==LoadStatus::Recovered && out==2);
  assert(!semanticReboot.save(nullptr,4));
  // Imported records may occupy either physical slot, independently of sequence
  // parity. A torn successor must not overwrite the sole accepted record.
  MemoryStore moved;hw::SaveJournal original(moved,1);value=17;
  assert(original.save(&value,sizeof(value)));
  std::swap(moved.slots[0],moved.slots[1]);
  const auto sole=moved.slots[0];
  hw::SaveJournal imported(moved,1);
  assert(imported.load(&out,sizeof(out),bytes,isPositive)==LoadStatus::Loaded&&out==17);
  moved.tear=true;value=18;assert(!imported.save(&value,sizeof(value)));
  assert(moved.slots[0]==sole&&imported.sequence()==1);
  hw::SaveJournal movedRecovery(moved,1);
  assert(movedRecovery.load(&out,sizeof(out),bytes,isPositive)==LoadStatus::Recovered&&out==17);
  moved.tear=false;assert(movedRecovery.save(&value,sizeof(value)));
  // Unknown bytes in an unactivated bank are not proof of a new installation.
  MemoryStore unknownBank,emptyLegacy;unknownBank.slots[0]={1,2,3};
  hw::SaveJournal unknown(unknownBank,2),legacyEmpty(emptyLegacy,1);
  const auto activeStatus=unknown.load(&out,sizeof(out),bytes,isPositive);
  const auto legacyStatus=legacyEmpty.load(&out,sizeof(out),bytes,isPositive);
  const auto unknownBytes=unknownBank.slots[0];
  assert(activeStatus==LoadStatus::Corrupt&&legacyStatus==LoadStatus::Empty);
  assert(!hw::canCreateFreshGame(activeStatus,legacyStatus)&&unknownBank.slots[0]==unknownBytes);
  assert(hw::canCreateFreshGame(LoadStatus::Empty,legacyStatus));
  assert(!hw::canCreateFreshGame(LoadStatus::IoError,legacyStatus));
  // A successful physical write followed by failed readback is uncertain,
  // rather than permission to retry an old live branch over the new record.
  MemoryStore uncertain;hw::SaveJournal uncertainJournal(uncertain,3);bool enabled=true;
  value=31;assert(hw::saveConfirmedCheckpoint(uncertainJournal,enabled,&value,sizeof(value)));
  uncertain.failReadAfterWrite=true;value=32;
  assert(!hw::saveConfirmedCheckpoint(uncertainJournal,enabled,&value,sizeof(value))&&!enabled);
  const auto committedBytes=uncertain.slots[0];const auto writeCount=uncertain.writes;
  uncertain.failReadAfterWrite=false;uncertain.io=false;value=31;
  assert(!hw::saveConfirmedCheckpoint(uncertainJournal,enabled,&value,sizeof(value)));
  assert(uncertain.writes==writeCount&&uncertain.slots[0]==committedBytes);
  hw::SaveJournal uncertainBoot(uncertain,3);
  assert(uncertainBoot.load(&out,sizeof(out),bytes,isPositive)==LoadStatus::Loaded&&out==32);
  MemoryStore failed;hw::SaveJournal failedJournal(failed,3);enabled=true;failed.fail=true;
  assert(!hw::saveConfirmedCheckpoint(failedJournal,enabled,&value,sizeof(value))&&!enabled);
  failed.fail=false;
  assert(!hw::saveConfirmedCheckpoint(failedJournal,enabled,&value,sizeof(value))&&failed.writes==0);
  hw::StepDetector detector; unsigned steps=0;
  for(unsigned t=0;t<5000;t+=20) steps+=detector.sample(0,0,1,t);
  assert(steps==0);
  // Synthetic 2Hz vertical acceleration validates cadence/orientation mechanics,
  // not physical pedometer accuracy.
  for(unsigned t=5000;t<15000;t+=20) {
    const float g=1+0.3f*std::sin((t-5000)*0.001f*4*3.14159265f);
    steps+=detector.sample(0,0,g,t);
  }
  assert(steps>=18 && steps<=21);
  const auto gaps=detector.gaps();
  assert(!detector.sample(0,0,1,20000) && detector.gaps()==gaps+1);
  assert(!detector.sample(0,0,NAN,20020));
  assert(!detector.sample(0,0,1,19900));
  std::printf("runtime: journal interruption/corruption/schema recovery and synthetic step checks passed (%u simulated steps)\n",steps);
}
