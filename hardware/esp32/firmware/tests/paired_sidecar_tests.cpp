#include "../runtime/paired_sidecar.hpp"
#include "../core/hearthwild.hpp"
#include <string>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace {
unsigned checks=0;
void check(bool pass,const char* why) { ++checks;if(!pass){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);} }
struct Store:hw::RecordStore {
  std::array<std::vector<std::uint8_t>,3> bytes{};
  int failRead=-1,failWrite=-1,corruptAfterWrite=-1;
  std::size_t cut=std::numeric_limits<std::size_t>::max();
  bool completeFalse=false,failReadAfterWrite=false;unsigned writes=0;
  hw::ReadStatus read(unsigned slot,std::vector<std::uint8_t>& out) override {
    if(slot>=bytes.size()||static_cast<int>(slot)==failRead)return hw::ReadStatus::Error;
    out=bytes[slot];return out.empty()?hw::ReadStatus::Missing:hw::ReadStatus::Ok;
  }
  bool write(unsigned slot,const std::vector<std::uint8_t>& value) override {
    ++writes;if(slot>=bytes.size()||static_cast<int>(slot)==failWrite)return false;
    bytes[slot]=value;
    if(cut<value.size()){bytes[slot].resize(cut);return false;}
    if(corruptAfterWrite>=0)bytes[slot][corruptAfterWrite%bytes[slot].size()]^=1;
    if(failReadAfterWrite)failRead=slot;
    return !completeFalse;
  }
};
hw::RootIdentity root(std::uint64_t seq,std::uint32_t crc=111) { return {{71,82},seq,hw::payloadDigest(&crc,sizeof(crc))}; }
hw::JournalRootIdentity retained(const hw::RootIdentity& value) { return {value.sequence,value.payloadDigest}; }
const std::array<std::uint8_t,8> a{{1,2,3,4,5,6,7,8}},b{{8,7,6,5,4,3,2,1}},c{{9,8,7,6,5,4,3,2}};
bool payloadValid(const void* p,std::size_t n){return n==8&&static_cast<const std::uint8_t*>(p)[0]!=0;}
void put32(std::uint8_t* p,std::uint32_t v){for(unsigned i=0;i<4;++i)p[i]=v>>(8*i);}
void roundTrip() {
  Store store;hw::PairedSidecar journal(store);std::vector<std::uint8_t> out;
  check(journal.load(root(1),out)==hw::SidecarStatus::Missing,"empty profile does not invent settings");
  check(journal.stage(root(1),a.data(),a.size(),nullptr,0,payloadValid)==hw::SidecarStatus::Loaded,"stage first settings");
  check(journal.load(root(1),out,payloadValid)==hw::SidecarStatus::Loaded&&out==std::vector<std::uint8_t>(a.begin(),a.end()),"profile exact roundtrip");
  check(journal.load(root(1,112),out)==hw::SidecarStatus::Missing,"wrong full-state checksum is not accepted");
  auto wrong=root(1);++wrong.game.high;
  check(journal.load(wrong,out)==hw::SidecarStatus::Missing,"wrong game identity not accepted");
  check(journal.load(root(2),out)==hw::SidecarStatus::Missing,"staged profile cannot stand in for a different root");
  const auto writes=store.writes;
  check(journal.stage(root(1),a.data(),a.size(),nullptr,0)==hw::SidecarStatus::Loaded&&store.writes==writes,"identical staging idempotent");
  check(journal.stage(root(1),b.data(),b.size(),nullptr,0)==hw::SidecarStatus::Loaded&&store.writes==writes+1,"uncommitted same-State profile-only retry replaces orphan");
  check(journal.load(root(1),out)==hw::SidecarStatus::Loaded&&out==std::vector<std::uint8_t>(b.begin(),b.end()),"profile-only retry loads exact requested profile");
  auto none=root(1);none.sequence=0;
  check(journal.stage(none,a.data(),a.size(),nullptr,0)==hw::SidecarStatus::Invalid,"zero root sequence rejected");
  check(journal.stage(root(2),nullptr,8,nullptr,0)==hw::SidecarStatus::Invalid,"null payload rejected");
  check(journal.stage(root(2),a.data(),0,nullptr,0)==hw::SidecarStatus::Invalid,"empty payload rejected");
  check(journal.stage(root(2),a.data(),hw::PairedSidecar::kMaxPayload+1,nullptr,0)==hw::SidecarStatus::Invalid,"oversized payload rejected before read");
  check(journal.stage(root(2),a.data(),a.size(),nullptr,1)==hw::SidecarStatus::Invalid,"null protection rejected");
  const hw::JournalRootIdentity r[]={retained(root(2))};
  check(journal.stage(root(2),a.data(),a.size(),r,1)==hw::SidecarStatus::Invalid,"non-new sequence rejected");
  std::array<std::uint8_t,8> invalid{};
  check(journal.stage(root(2),invalid.data(),invalid.size(),nullptr,0,payloadValid)==hw::SidecarStatus::Invalid,"semantic payload rejected");
}
Store seeded() {
  Store store;hw::PairedSidecar journal(store);
  check(journal.stage(root(1),a.data(),a.size(),nullptr,0)==hw::SidecarStatus::Loaded,"seed old root");
  const hw::JournalRootIdentity keep1[]={retained(root(1))};
  check(journal.stage(root(17,222),b.data(),b.size(),keep1,1)==hw::SidecarStatus::Loaded,"seed gap latest root");
  const hw::JournalRootIdentity keep2[]={retained(root(1)),retained(root(17,222))};
  check(journal.stage(root(18,333),c.data(),c.size(),keep2,2)==hw::SidecarStatus::Loaded,"seed uncommitted candidate");
  return store;
}
void protectedRoots() {
  auto store=seeded();const auto before=store.bytes;hw::PairedSidecar journal(store);
  const hw::JournalRootIdentity keep[]={retained(root(1)),retained(root(17,222))};
  check(journal.stage(root(18,444),a.data(),a.size(),keep,2)==hw::SidecarStatus::Loaded,"failed root can restage same next sequence with new CRC");
  check(store.bytes[0]==before[0]&&store.bytes[1]==before[1],"both non-adjacent physical roots protected");
  check(store.bytes[2]!=before[2],"only unreferenced candidate slot reused");
  std::vector<std::uint8_t> out;
  check(journal.load(root(1),out)==hw::SidecarStatus::Loaded,"fallback profile retained");
  check(journal.load(root(17,222),out)==hw::SidecarStatus::Loaded,"latest profile retained");
  // The journal metadata protects roots even if a restored record has another game UUID.
  auto other=root(30,555);other.game={99,100};
  check(journal.stage(other,c.data(),c.size(),keep,2)==hw::SidecarStatus::Loaded,"root protection independent of game UUID");
  check(store.bytes[0]==before[0]&&store.bytes[1]==before[1],"other-game candidate cannot evict retained profiles");
}
void faultMatrix() {
  const auto original=seeded();const hw::JournalRootIdentity keep[]={retained(root(1)),retained(root(17,222))};
  const std::size_t length=original.bytes[2].size();
  for(std::size_t cut=0;cut<length;++cut){
    auto store=original;store.cut=cut;hw::PairedSidecar journal(store);
    check(journal.stage(root(18,444),a.data(),a.size(),keep,2)==hw::SidecarStatus::IoError,"interrupted profile write rejected");
    check(journal.uncertain(),"interrupted write latches uncertainty");
    check(store.bytes[0]==original.bytes[0]&&store.bytes[1]==original.bytes[1],"interruption never overwrites either accepted sidecar");
    const auto writes=store.writes;
    check(journal.stage(root(19),a.data(),a.size(),keep,2)==hw::SidecarStatus::IoError&&store.writes==writes,"uncertain writer cannot retry");
    store.cut=std::numeric_limits<std::size_t>::max();hw::PairedSidecar reboot(store);std::vector<std::uint8_t> out;
    check(reboot.load(root(1),out)==hw::SidecarStatus::Loaded,"fallback survives every cut");
    check(reboot.load(root(17,222),out)==hw::SidecarStatus::Loaded,"latest survives every cut");
    check(reboot.load(root(18,444),out)==hw::SidecarStatus::Missing,"partial profile never loaded");
  }
  for(unsigned byte=0;byte<length;++byte){
    auto store=original;store.bytes[1][byte]^=1;hw::PairedSidecar journal(store);std::vector<std::uint8_t> out;
    check(journal.load(root(17,222),out)==hw::SidecarStatus::Missing,"bit corruption cannot authenticate latest profile");
    check(journal.load(root(1),out)==hw::SidecarStatus::Loaded,"unrelated exact old root readable for explicit recovery");
  }
  for(unsigned slot=0;slot<3;++slot){
    auto store=original;store.failRead=slot;hw::PairedSidecar journal(store);std::vector<std::uint8_t> out;
    check(journal.load(root(17,222),out)==hw::SidecarStatus::IoError,"read failure never masquerades as absent profile");
    check(journal.stage(root(18,444),a.data(),a.size(),keep,2)==hw::SidecarStatus::IoError&&store.writes==original.writes,"stage read failure performs no write");
  }
  for(unsigned kind=0;kind<3;++kind){
    auto store=original;store.completeFalse=kind==0;store.failReadAfterWrite=kind==1;store.corruptAfterWrite=kind==2?0:-1;
    hw::PairedSidecar journal(store);
    check(journal.stage(root(18,444),a.data(),a.size(),keep,2)==hw::SidecarStatus::IoError&&journal.uncertain(),"full-write uncertainty or wrong readback freezes writer");
    check(store.bytes[0]==original.bytes[0]&&store.bytes[1]==original.bytes[1],"readback failure protects roots");
  }
}
void metadata() {
  Store store;hw::SaveJournal journal(store,3);
  check(journal.save(a.data(),a.size()),"first game record");const auto early=store.bytes[1];
  for(unsigned i=2;i<=17;++i)check(journal.save(i%2?b.data():c.data(),a.size()),"later game record");
  store.bytes[0]=early; // Physically retained roots1 and17, not inferred16 and17.
  hw::SaveJournal reboot(store,3);std::array<std::uint8_t,8> out{};std::size_t size=0;
  check(reboot.load(out.data(),out.size(),size,payloadValid)==hw::LoadStatus::Loaded,"load non-adjacent valid game records");
  hw::JournalRootIdentity roots[2]{};
  check(reboot.retainedRoots(roots)==2&&roots[0].sequence==1&&roots[1].sequence==17,"metadata reflects actual slots");
  check(roots[0].payloadDigest==hw::payloadDigest(a.data(),a.size()),"metadata full game-payload SHA-256");
  check(reboot.save(c.data(),c.size()),"commit next game");
  check(reboot.retainedRoots(roots)==2&&roots[0].sequence==18&&roots[1].sequence==17,"metadata updates overwritten physical slot only");
  check(reboot.retainedRoots(nullptr)==0,"null metadata output safe");
  store.bytes[0][35]^=1;hw::SaveJournal recovered(store,3);
  check(recovered.load(out.data(),out.size(),size,payloadValid)==hw::LoadStatus::Recovered,"bad game root recovers valid game record");
  check(recovered.retainedRoots(roots)==1&&roots[0].sequence==17,"bad game record not advertised for profile protection");
  // Two different authenticated profile payloads for the exact same root are ambiguous.
  Store profiles;hw::PairedSidecar writer(profiles);
  check(writer.stage(root(1),a.data(),a.size(),nullptr,0)==hw::SidecarStatus::Loaded,"ambiguity baseline");
  profiles.bytes[1]=profiles.bytes[0];profiles.bytes[1][96]^=4;
  put32(profiles.bytes[1].data()+72,hw::crc32(profiles.bytes[1].data()+96,8));
  put32(profiles.bytes[1].data()+92,hw::crc32(profiles.bytes[1].data(),92));
  std::vector<std::uint8_t> profile;
  check(writer.load(root(1),profile)==hw::SidecarStatus::Corrupt,"conflicting exact-root profiles rejected");
}
}
std::string hex(const hw::PayloadDigest& digest) {char b[3]{};std::string out;for(auto v:digest){std::snprintf(b,sizeof(b),"%02x",v);out+=b;}return out;}
void digestVectors() {
  check(hex(hw::payloadDigest(nullptr,0))=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855","SHA256 empty known vector");
  check(hex(hw::payloadDigest("abc",3))=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad","SHA256 abc known vector");
  const std::string block="abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
  check(hex(hw::payloadDigest(block.data(),block.size()))=="248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1","SHA256 multi-block padding known vector");
  const std::string million(1000000,'a');
  check(hex(hw::payloadDigest(million.data(),million.size()))=="cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0","SHA256 million-byte known vector");
  auto one=hearthwild::createGame(42,480),two=one;++two.inventory.gold;hearthwild::sealState(two);
  check(hearthwild::validateState(one)&&hearthwild::validateState(two),"real State3 fixtures valid");
  check(hw::crc32(&one,sizeof(one))==hw::crc32(&two,sizeof(two)),"real-State transport CRC fixed-residue regression demonstrated");
  const hw::RootIdentity first{one.gameUuid,2,hw::payloadDigest(&one,sizeof(one))},second{two.gameUuid,2,hw::payloadDigest(&two,sizeof(two))};
  check(first.payloadDigest!=second.payloadDigest,"SHA256 distinguishes sealed State3 candidates despite CRC residue");
  Store store;hw::PairedSidecar writer(store);
  check(writer.stage(first,a.data(),a.size(),nullptr,0)==hw::SidecarStatus::Loaded,"stage candidate before interrupted game write");
  hw::PairedSidecar reboot(store);
  check(reboot.stage(second,b.data(),b.size(),nullptr,0)==hw::SidecarStatus::Loaded,"new same-sequence candidate can stage after reboot");
  std::vector<std::uint8_t> loaded;
  check(reboot.load(second,loaded)==hw::SidecarStatus::Loaded&&loaded==std::vector<std::uint8_t>(b.begin(),b.end()),"only exact new State settings returned");
  check(reboot.load(first,loaded)==hw::SidecarStatus::Missing,"uncommitted prior candidate not confused with accepted State");
  hw::PairedSidecar profileOnlyReboot(store);
  check(profileOnlyReboot.stage(second,c.data(),c.size(),nullptr,0)==hw::SidecarStatus::Loaded,"profile-only same-State retry after failed root write can progress");
  check(profileOnlyReboot.load(second,loaded)==hw::SidecarStatus::Loaded&&loaded==std::vector<std::uint8_t>(c.begin(),c.end()),"profile-only retry never returns stale staged settings");
}
int main(){roundTrip();protectedRoots();faultMatrix();metadata();digestVectors();std::printf("paired runtime sidecars: %u checks passed\n",checks);}
