#include "paired_sidecar.hpp"
#include <array>
#include <cstring>

namespace hw {
namespace {
constexpr std::size_t kHeader=96;
constexpr std::uint32_t kMagic=0x31535745; // EWS1, explicit little-endian wire data
void put32(std::uint8_t* p,std::uint32_t v) { for(unsigned i=0;i<4;++i)p[i]=v>>(8*i); }
void put64(std::uint8_t* p,std::uint64_t v) { for(unsigned i=0;i<8;++i)p[i]=v>>(8*i); }
std::uint32_t get32(const std::uint8_t* p) { std::uint32_t v=0;for(unsigned i=0;i<4;++i)v|=std::uint32_t(p[i])<<(8*i);return v; }
std::uint64_t get64(const std::uint8_t* p) { std::uint64_t v=0;for(unsigned i=0;i<8;++i)v|=std::uint64_t(p[i])<<(8*i);return v; }
bool validIdentity(const RootIdentity& id) { return id.sequence&&(id.game.low||id.game.high); }
bool sameGame(const RootIdentity& a,const RootIdentity& b) { return a.game.low==b.game.low&&a.game.high==b.game.high; }
bool decode(const std::vector<std::uint8_t>& bytes,RootIdentity& id,
            PayloadValidator validate) {
  if(bytes.size()<kHeader||get32(bytes.data())!=kMagic||get32(bytes.data()+4)!=1||
     get32(bytes.data()+8)!=kHeader)return false;
  const auto size=get32(bytes.data()+12);
  if(!size||size>PairedSidecar::kMaxPayload||bytes.size()!=kHeader+size)return false;
  for(unsigned i=76;i<92;++i)if(bytes[i])return false;
  if(get32(bytes.data()+92)!=crc32(bytes.data(),92)||
     get32(bytes.data()+72)!=crc32(bytes.data()+kHeader,size))return false;
  id.game={get64(bytes.data()+16),get64(bytes.data()+24)};id.sequence=get64(bytes.data()+32);
  std::memcpy(id.payloadDigest.data(),bytes.data()+40,id.payloadDigest.size());
  return validIdentity(id)&&(!validate||validate(bytes.data()+kHeader,size));
}
std::vector<std::uint8_t> encode(const RootIdentity& id,const void* payload,std::size_t size) {
  std::vector<std::uint8_t> bytes(kHeader+size,0);
  put32(bytes.data(),kMagic);put32(bytes.data()+4,1);put32(bytes.data()+8,kHeader);
  put32(bytes.data()+12,static_cast<std::uint32_t>(size));
  put64(bytes.data()+16,id.game.low);put64(bytes.data()+24,id.game.high);
  put64(bytes.data()+32,id.sequence);std::memcpy(bytes.data()+40,id.payloadDigest.data(),id.payloadDigest.size());
  put32(bytes.data()+72,crc32(payload,size));put32(bytes.data()+92,crc32(bytes.data(),92));
  std::memcpy(bytes.data()+kHeader,payload,size);return bytes;
}
}
bool sameRootIdentity(const RootIdentity& a,const RootIdentity& b) {
  return sameGame(a,b)&&a.sequence==b.sequence&&a.payloadDigest==b.payloadDigest;
}
SidecarStatus PairedSidecar::load(const RootIdentity& target,std::vector<std::uint8_t>& payload,
                                 PayloadValidator validate) {
  payload.clear();if(!validIdentity(target))return SidecarStatus::Invalid;
  bool found=false;std::vector<std::uint8_t> accepted;
  for(unsigned slot=0;slot<kSlots;++slot) {
    std::vector<std::uint8_t> bytes;const auto status=store_.read(slot,bytes);
    if(status==ReadStatus::Error)return SidecarStatus::IoError;
    if(status==ReadStatus::Missing)continue;
    RootIdentity id{};if(!decode(bytes,id,validate)||!sameRootIdentity(id,target))continue;
    std::vector<std::uint8_t> candidate(bytes.begin()+kHeader,bytes.end());
    if(found&&candidate!=accepted)return SidecarStatus::Corrupt;
    accepted=std::move(candidate);found=true;
  }
  if(!found)return SidecarStatus::Missing;
  payload=std::move(accepted);return SidecarStatus::Loaded;
}
SidecarStatus PairedSidecar::stage(const RootIdentity& next,const void* payload,std::size_t size,
                                  const JournalRootIdentity* retained,unsigned retainedCount,
                                  PayloadValidator validate) {
  if(uncertain_)return SidecarStatus::IoError;
  if(!validIdentity(next)||!payload||!size||size>kMaxPayload||retainedCount>2||
     (retainedCount&&!retained)||(validate&&!validate(payload,size)))return SidecarStatus::Invalid;
  for(unsigned i=0;i<retainedCount;++i)
    if(!retained[i].sequence||next.sequence<=retained[i].sequence)
      return SidecarStatus::Invalid;
  const auto desired=encode(next,payload,size);
  int destination=-1,matchingSlot=-1;unsigned matchingCount=0;bool identical=false,changedStaging=false;
  for(unsigned slot=0;slot<kSlots;++slot) {
    std::vector<std::uint8_t> bytes;const auto status=store_.read(slot,bytes);
    if(status==ReadStatus::Error)return SidecarStatus::IoError;
    if(status==ReadStatus::Missing) {if(destination<0)destination=slot;continue;}
    RootIdentity id{};const bool valid=decode(bytes,id,nullptr);
    if(valid&&sameRootIdentity(id,next)) {
      matchingSlot=static_cast<int>(slot);++matchingCount;
      if(bytes==desired)identical=true;else changedStaging=true;
      continue;
    }
    bool protectedSlot=false;
    if(valid)for(unsigned i=0;i<retainedCount;++i)protectedSlot|=id.sequence==retained[i].sequence&&id.payloadDigest==retained[i].payloadDigest;
    if(!protectedSlot&&destination<0)destination=slot;
  }
  // next.sequence is greater than every retained root, so an exact matching
  // candidate is an ORPHAN staging record, not accepted history. A profile-only
  // retry may have identical State bytes but a different player profile.
  if(changedStaging) {
    if(matchingCount!=1)return SidecarStatus::Conflict;
    destination=matchingSlot;identical=false;
  }
  if(identical)return SidecarStatus::Loaded;
  if(destination<0)return SidecarStatus::NoSlot;
  if(!store_.write(static_cast<unsigned>(destination),desired)) {uncertain_=true;return SidecarStatus::IoError;}
  std::vector<std::uint8_t> verified;
  if(store_.read(static_cast<unsigned>(destination),verified)!=ReadStatus::Ok||verified!=desired) {
    uncertain_=true;return SidecarStatus::IoError;
  }
  return SidecarStatus::Loaded;
}
} // namespace hw
