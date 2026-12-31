#include "save_journal.hpp"
#include <cstring>
#include <algorithm>
#include <limits>

namespace hw {
namespace {
constexpr std::size_t header = 32;
void put32(std::uint8_t* p, std::uint32_t v) { for (unsigned i=0;i<4;++i) p[i]=v>>(i*8); }
std::uint32_t get32(const std::uint8_t* p) {
  std::uint32_t v=0; for(unsigned i=0;i<4;++i) v|=std::uint32_t(p[i])<<(i*8); return v;
}
void put64(std::uint8_t* p, std::uint64_t v) { for(unsigned i=0;i<8;++i) p[i]=v>>(i*8); }
std::uint64_t get64(const std::uint8_t* p) {
  std::uint64_t v=0; for(unsigned i=0;i<8;++i) v|=std::uint64_t(p[i])<<(i*8); return v;
}
bool valid(const std::vector<std::uint8_t>& b, std::uint32_t schema,
           std::size_t capacity, PayloadValidator check) {
  if(b.size()<header || get32(b.data())!=0x314a5748 || get32(b.data()+4)!=1 ||
     get32(b.data()+8)!=schema || !get64(b.data()+16)) return false;
  const auto size=get32(b.data()+12);
  if(size==0 || size>SaveJournal::kMaxPayload || size>capacity || b.size()!=header+size) return false;
  if(get32(b.data()+28)!=crc32(b.data(),28) || get32(b.data()+24)!=crc32(b.data()+header,size)) return false;
  return !check || check(b.data()+header,size);
}
}
std::uint32_t crc32(const void* ptr, std::size_t size) {
  auto p=static_cast<const std::uint8_t*>(ptr); std::uint32_t c=0xffffffff;
  for(std::size_t i=0;i<size;++i) { c^=p[i]; for(unsigned j=0;j<8;++j) c=(c>>1)^(0xedb88320u & (0u-(c&1))); }
  return ~c;
}
// SHA-256 binds a sidecar to the complete game payload. CRC-over-a-State's
// embedded CRC has a fixed residue and cannot identify distinct game states.
void PayloadHasher::transform(const std::uint8_t* block) {
  constexpr std::uint32_t constants[64]={
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
  auto& h=state_;
  const auto rotate=[](std::uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));};
    std::uint32_t w[64]{};
    for(unsigned i=0;i<16;++i)w[i]=(std::uint32_t(block[i*4])<<24)|(std::uint32_t(block[i*4+1])<<16)|(std::uint32_t(block[i*4+2])<<8)|block[i*4+3];
    for(unsigned i=16;i<64;++i){const auto a=w[i-15],b=w[i-2];w[i]=w[i-16]+(rotate(a,7)^rotate(a,18)^(a>>3))+w[i-7]+(rotate(b,17)^rotate(b,19)^(b>>10));}
    auto a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],v=h[7];
    for(unsigned i=0;i<64;++i){const auto t1=v+(rotate(e,6)^rotate(e,11)^rotate(e,25))+((e&f)^(~e&g))+constants[i]+w[i];const auto t2=(rotate(a,2)^rotate(a,13)^rotate(a,22))+((a&b)^(a&c)^(b&c));v=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;}
    h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=v;
}
void PayloadHasher::update(const void* source,std::size_t size) {
 if(!size)return;
 const auto* bytes=static_cast<const std::uint8_t*>(source);total_+=size;
 if(buffered_){const auto count=std::min(size,sizeof(pending_)-buffered_);std::memcpy(pending_+buffered_,bytes,count);buffered_+=count;bytes+=count;size-=count;if(buffered_==sizeof(pending_)){transform(pending_);buffered_=0;}}
 while(size>=64){transform(bytes);bytes+=64;size-=64;}
 if(size){std::memcpy(pending_,bytes,size);buffered_=size;}
}
PayloadDigest PayloadHasher::finish()const {
 auto copy=*this;std::uint8_t tail[128]{};
 if(copy.buffered_)std::memcpy(tail,copy.pending_,copy.buffered_);
 tail[copy.buffered_]=0x80;const unsigned finalBytes=copy.buffered_<56?64:128;const auto bits=copy.total_*8;
 for(unsigned i=0;i<8;++i)tail[finalBytes-1-i]=bits>>(8*i);
 copy.transform(tail);if(finalBytes==128)copy.transform(tail+64);
 PayloadDigest result{};for(unsigned i=0;i<8;++i)for(unsigned j=0;j<4;++j)result[i*4+j]=copy.state_[i]>>(24-8*j);return result;
}
PayloadDigest payloadDigest(const void* source,std::size_t size) {
 PayloadHasher hash;hash.update(source,size);return hash.finish();
}
LoadStatus SaveJournal::load(void* payload, std::size_t capacity, std::size_t& size, PayloadValidator check) {
  size=0; sequence_=0; latestSlot_=-1;retained_[0]={};retained_[1]={};
  bool present=false, error=false, damaged=false;
  std::vector<std::uint8_t> record;
  for(unsigned slot=0;slot<2;++slot) {
    record.clear(); const auto result=store_.read(slot,record);
    if(result==ReadStatus::Error) { error=true; continue; }
    if(result==ReadStatus::Missing) continue;
    present=true;
    if(!valid(record,schema_,capacity,check)) { damaged=true; continue; }
    auto seq=get64(record.data()+16);
    retained_[slot]={seq,payloadDigest(record.data()+header,get32(record.data()+12))};
    if(seq>sequence_) { sequence_=seq; latestSlot_=static_cast<int>(slot); size=get32(record.data()+12); std::memcpy(payload,record.data()+header,size); }
  }
  if(sequence_) return damaged||error ? LoadStatus::Recovered : LoadStatus::Loaded;
  return error?LoadStatus::IoError:present?LoadStatus::Corrupt:LoadStatus::Empty;
}
bool SaveJournal::save(const void* payload, std::size_t size) {
  if(!payload || !size || size>kMaxPayload || sequence_==std::numeric_limits<std::uint64_t>::max()) return false;
  std::vector<std::uint8_t> record(header+size,0);
  put32(record.data(),0x314a5748); put32(record.data()+4,1); put32(record.data()+8,schema_);
  put32(record.data()+12,static_cast<std::uint32_t>(size)); put64(record.data()+16,sequence_+1);
  put32(record.data()+24,crc32(payload,size)); put32(record.data()+28,crc32(record.data(),28));
  std::memcpy(record.data()+header,payload,size);
  // Records can be restored into either physical slot. Preserve the actual
  // accepted record even if its slot does not match sequence parity.
  const unsigned slot=latestSlot_<0?1u:static_cast<unsigned>(1-latestSlot_);
  if(!store_.write(slot,record)) return false;
  std::vector<std::uint8_t> verify;
  if(store_.read(slot,verify)!=ReadStatus::Ok || verify!=record) return false;
  ++sequence_; latestSlot_=static_cast<int>(slot);retained_[slot]={sequence_,payloadDigest(payload,size)}; return true;
}
unsigned SaveJournal::retainedRoots(JournalRootIdentity out[2]) const {
  if(!out)return 0;
  unsigned count=0;
  for(const auto& id:retained_)if(id.sequence)out[count++]=id;
  return count;
}
} // namespace hw
