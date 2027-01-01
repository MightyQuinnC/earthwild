#include "family_archive.hpp"
#include "hearthwild.hpp"
#include "../runtime/archive_blobs.hpp"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <vector>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif

namespace hearthwild { namespace {
constexpr std::uint32_t kMagic=0x4d414645u; // EFAM, little endian
constexpr std::uint16_t kFormat=1;
constexpr std::size_t kHeader=48;
void* allocate(std::size_t bytes) {
#ifdef ESP_PLATFORM
 return heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
 return std::malloc(bytes);
#endif
}
void release(void* p) {
#ifdef ESP_PLATFORM
 heap_caps_free(p);
#else
 std::free(p);
#endif
}
template<class T> struct Scratch {
 T* value;
 Scratch():value(static_cast<T*>(allocate(sizeof(T)))) { if(value) ::new(static_cast<void*>(value)) T{}; }
 ~Scratch(){if(value){value->~T();release(value);}}
 T& operator*(){return *value;} T* operator->(){return value;} explicit operator bool()const{return value!=nullptr;}
};
class IdSet {
 EntityId* values_=nullptr;std::size_t size_=0,capacity_=0;
public:
 ~IdSet(){release(values_);}
 bool contains(EntityId id)const {return size_&&std::binary_search(values_,values_+size_,id);}
 bool insert(EntityId id){
  if(!id||contains(id))return true;
  if(size_==capacity_){
   const auto next=capacity_?capacity_*2:16;
   if(next<capacity_||next>std::numeric_limits<std::size_t>::max()/sizeof(EntityId))return false;
   auto* memory=static_cast<EntityId*>(allocate(next*sizeof(EntityId)));
   if(!memory)return false;
   if(size_)std::memcpy(memory,values_,size_*sizeof(EntityId));
   release(values_);values_=memory;capacity_=next;
  }
  auto* at=std::lower_bound(values_,values_+size_,id);
  std::memmove(at+1,at,(values_+size_-at)*sizeof(EntityId));*at=id;++size_;return true;
 }
 void erase(EntityId id){if(!size_)return;auto* at=std::lower_bound(values_,values_+size_,id);if(at==values_+size_||*at!=id)return;std::memmove(at,at+1,(values_+size_-at-1)*sizeof(EntityId));--size_;}
 bool empty()const{return size_==0;}
};
std::uint32_t checksum(const std::uint8_t* p,std::size_t n){std::uint32_t crc=0xffffffffu;for(std::size_t i=0;i<n;++i){crc^=p[i];for(unsigned bit=0;bit<8;++bit)crc=(crc>>1)^(0xedb88320u&(~(crc&1u)+1u));}return ~crc;}
bool validUuid(GameUuid id){return id.low||id.high;}
bool empty(ArchiveRef ref){return !ref.sequence&&!ref.checksum&&!ref.reserved;}
bool validNode(const FamilyNode& n){
 if(!n.id||!n.generation||n.species>=kSpeciesCount||n.sex>1||n.stage<1||n.stage>3||(n.flags&~63u)||((n.flags>>4)&3)>2||n.partnerId==n.id||!std::memchr(n.nickname,0,sizeof(n.nickname)))return false;
 if((!n.parentA)!=(!n.parentB))return false;
 if(!n.parentA)return n.generation==1;
 return n.parentA<n.id&&n.parentB<n.id&&n.parentA!=n.parentB&&n.generation>1;
}
// Gender can change through an egg blessing; identity, species and ancestry cannot.
bool sameBirth(const FamilyNode& a,const FamilyNode& b){return a.id==b.id&&a.parentA==b.parentA&&a.parentB==b.parentB&&a.generation==b.generation&&a.species==b.species;}
bool validRecord(const ArchiveRecord& r){
 switch(r.kind){
 case ArchiveRecordKind::Origin:return r.origin.local&&r.origin.birth&&(r.origin.game.low||r.origin.game.high);
 case ArchiveRecordKind::Trade:return (r.trade.transaction.low||r.trade.transaction.high)&&r.trade.outgoing&&r.trade.outgoing!=r.trade.incoming;
 case ArchiveRecordKind::Birth:return validNode(r.birth);
 case ArchiveRecordKind::ColdPet:return validNode(r.pet.family)&&r.pet.format==kArchivePetFormat&&r.pet.monsterBytes==sizeof(Monster)&&r.pet.monsterBytes<=kArchivePetBytes;
 case ArchiveRecordKind::Couple:{const auto& c=r.couple;if(!c.a||!c.b||c.a==c.b||c.childCount>2||c.affection>100||c.reserved)return false;for(unsigned i=0;i<c.childCount;++i)if(c.children[i]<=c.a||c.children[i]<=c.b||(i&&c.children[i]==c.children[0]))return false;for(unsigned i=c.childCount;i<2;++i)if(c.children[i])return false;return true;}
 }
 return false;
}
ArchiveStatus mapped(hw::BlobStatus value){switch(value){case hw::BlobStatus::Ok:return ArchiveStatus::Ok;case hw::BlobStatus::Missing:return ArchiveStatus::Missing;case hw::BlobStatus::Full:return ArchiveStatus::Full;case hw::BlobStatus::Corrupt:return ArchiveStatus::Corrupt;case hw::BlobStatus::Unsupported:return ArchiveStatus::Unsupported;default:return ArchiveStatus::IoError;}}
struct Writer {
 std::vector<std::uint8_t> bytes;
 void number(std::uint64_t value,unsigned count){for(unsigned i=0;i<count;++i)bytes.push_back(static_cast<std::uint8_t>(value>>(i*8)));}
 void data(const void* p,std::size_t n){const auto* first=static_cast<const std::uint8_t*>(p);bytes.insert(bytes.end(),first,first+n);}
 void node(const FamilyNode& n){number(n.id,8);number(n.parentA,8);number(n.parentB,8);number(n.partnerId,8);number(n.generation,8);number(n.species,1);number(n.sex,1);number(n.stage,1);number(n.flags,1);data(n.nickname,20);}
};
struct Reader {
 const std::uint8_t* p;std::size_t left;bool ok=true;
 std::uint64_t number(unsigned count){if(count>left){ok=false;return 0;}std::uint64_t value=0;for(unsigned i=0;i<count;++i)value|=static_cast<std::uint64_t>(p[i])<<(i*8);p+=count;left-=count;return value;}
 void data(void* to,std::size_t count){if(count>left){ok=false;return;}std::memcpy(to,p,count);p+=count;left-=count;}
 void node(FamilyNode& n){n.id=number(8);n.parentA=number(8);n.parentB=number(8);n.partnerId=number(8);n.generation=number(8);n.species=number(1);n.sex=number(1);n.stage=number(1);n.flags=number(1);data(n.nickname,20);}
};
void encodeRecord(Writer& w,const ArchiveRecord& r){
 w.number(static_cast<unsigned>(r.kind),1);
 if(r.kind==ArchiveRecordKind::Birth){w.number(64,2);w.node(r.birth);}
 else if(r.kind==ArchiveRecordKind::Couple){const auto& c=r.couple;w.number(40,2);w.number(c.a,8);w.number(c.b,8);w.number(c.children[0],8);w.number(c.children[1],8);w.number(c.childCount,1);w.number(c.affection,1);w.number(c.reserved,2);w.number(c.separatedAwakeMinutes,4);}
 else if(r.kind==ArchiveRecordKind::Origin){w.number(32,2);w.number(r.origin.local,8);w.number(r.origin.game.low,8);w.number(r.origin.game.high,8);w.number(r.origin.birth,8);}
 else if(r.kind==ArchiveRecordKind::Trade){w.number(32,2);w.number(r.trade.transaction.low,8);w.number(r.trade.transaction.high,8);w.number(r.trade.outgoing,8);w.number(r.trade.incoming,8);}
 else {w.number(68+r.pet.monsterBytes,2);w.node(r.pet.family);w.number(r.pet.format,2);w.number(r.pet.monsterBytes,2);w.data(r.pet.monster,r.pet.monsterBytes);}
}
bool decodeRecord(Reader& in,ArchiveRecord& r){
 r.kind=static_cast<ArchiveRecordKind>(in.number(1));const auto count=static_cast<std::size_t>(in.number(2));if(!in.ok||count>in.left)return false;
 Reader data{in.p,count};in.p+=count;in.left-=count;
 if(r.kind==ArchiveRecordKind::Birth){if(count!=64)return false;data.node(r.birth);}
 else if(r.kind==ArchiveRecordKind::Couple){if(count!=40)return false;auto& c=r.couple;c.a=data.number(8);c.b=data.number(8);c.children[0]=data.number(8);c.children[1]=data.number(8);c.childCount=data.number(1);c.affection=data.number(1);c.reserved=data.number(2);c.separatedAwakeMinutes=data.number(4);}
 else if(r.kind==ArchiveRecordKind::ColdPet){data.node(r.pet.family);r.pet.format=data.number(2);r.pet.monsterBytes=data.number(2);if(r.pet.monsterBytes>kArchivePetBytes)return false;data.data(r.pet.monster,r.pet.monsterBytes);}
 else if(r.kind==ArchiveRecordKind::Origin){if(count!=32)return false;r.origin.local=data.number(8);r.origin.game.low=data.number(8);r.origin.game.high=data.number(8);r.origin.birth=data.number(8);}
 else if(r.kind==ArchiveRecordKind::Trade){if(count!=32)return false;r.trade.transaction.low=data.number(8);r.trade.transaction.high=data.number(8);r.trade.outgoing=data.number(8);r.trade.incoming=data.number(8);}
 else return false;
 return data.ok&&!data.left&&validRecord(r);
}
template<class Visit> ArchiveStatus walk(const FamilyArchive& archive,GameUuid uuid,ArchiveRef head,Visit visit){
 if(!validUuid(uuid)||head.reserved||(!head.sequence&&head.checksum))return ArchiveStatus::Corrupt;
 Scratch<ArchiveBatch> batch;if(!batch)return ArchiveStatus::Full;
 EntityId lastBirth=0;bool hasBirth=false;
 while(head.sequence){
  ArchiveRef previous{};const auto status=archive.readBatch(uuid,head,*batch,previous);if(status!=ArchiveStatus::Ok)return status;
  for(unsigned j=batch->count;j>0;--j){const auto& record=batch->records[j-1];if(record.kind==ArchiveRecordKind::Birth){if(hasBirth&&record.birth.id>=lastBirth)return ArchiveStatus::Corrupt;lastBirth=record.birth.id;hasBirth=true;}const auto visited=visit(record);if(visited!=ArchiveStatus::Ok)return visited;}
  head=previous;
 }
 return ArchiveStatus::Ok;
}
struct Summary {
 FamilyNode birth{},cold{};bool found=false,hasCold=false,hasPartner=false;EntityId partner=0;
 ArchiveStatus observe(const ArchiveRecord& r,EntityId id){
  if(r.kind==ArchiveRecordKind::Birth&&r.birth.id==id){if(found)return ArchiveStatus::Corrupt;birth=r.birth;found=true;}
  if(r.kind==ArchiveRecordKind::ColdPet&&r.pet.family.id==id&&!hasCold){cold=r.pet.family;hasCold=true;}
  if(r.kind==ArchiveRecordKind::Couple&&r.couple.childCount&&(r.couple.a==id||r.couple.b==id)){const auto other=r.couple.a==id?r.couple.b:r.couple.a;if(hasPartner&&partner!=other)return ArchiveStatus::Corrupt;partner=other;hasPartner=true;}
  return ArchiveStatus::Ok;
 }
 ArchiveStatus finish(FamilyNode& out)const{if(!found)return ArchiveStatus::Missing;if(hasCold&&!sameBirth(birth,cold))return ArchiveStatus::Corrupt;out=hasCold?cold:birth;if(hasPartner){if(out.partnerId&&out.partnerId!=partner)return ArchiveStatus::Corrupt;out.partnerId=partner;out.flags|=FamilyBred;}return ArchiveStatus::Ok;}
};
} // namespace

ArchiveStatus FamilyArchive::readBatch(GameUuid uuid,ArchiveRef ref,ArchiveBatch& output,ArchiveRef& previous)const{
 if(!validUuid(uuid)||ref.reserved||(!ref.sequence&&ref.checksum))return ArchiveStatus::Corrupt;
 if(empty(ref))return ArchiveStatus::Missing;
 std::vector<std::uint8_t> bytes;const auto status=mapped(store_.read(ref.sequence,bytes));if(status!=ArchiveStatus::Ok)return status;
 if(bytes.size()<kHeader+4||bytes.size()>hw::kArchiveBlobBytes)return ArchiveStatus::Corrupt;
 const auto crc=checksum(bytes.data(),bytes.size()-4);Reader tail{bytes.data()+bytes.size()-4,4};if(crc!=ref.checksum||tail.number(4)!=crc)return ArchiveStatus::Corrupt;
 Reader in{bytes.data(),bytes.size()-4};if(in.number(4)!=kMagic||in.number(2)!=kFormat||in.number(2)!=bytes.size())return ArchiveStatus::Corrupt;
 if(in.number(8)!=uuid.low||in.number(8)!=uuid.high||in.number(8)!=ref.sequence)return ArchiveStatus::Corrupt;
 ArchiveRef parent{};parent.sequence=in.number(8);parent.checksum=in.number(4);const auto count=in.number(1);if(in.number(3)||count>kArchiveBatchRecords||!count||parent.sequence>=ref.sequence||(!parent.sequence&&parent.checksum))return ArchiveStatus::Corrupt;
 Scratch<ArchiveBatch> decoded;if(!decoded)return ArchiveStatus::Full;decoded->count=count;
 for(unsigned i=0;i<count;++i)if(!decodeRecord(in,decoded->records[i]))return ArchiveStatus::Corrupt;
 if(!in.ok||in.left)return ArchiveStatus::Corrupt;
 output=*decoded;previous=parent;return ArchiveStatus::Ok;
}
ArchiveStatus FamilyArchive::appendBatch(GameUuid uuid,ArchiveRef expected,const ArchiveBatch& batch,ArchiveRef& staged){
 if(!validUuid(uuid)||expected.reserved||(!expected.sequence&&expected.checksum)||batch.count>kArchiveBatchRecords)return ArchiveStatus::Corrupt;
 if(!batch.count){staged=expected;return ArchiveStatus::Ok;}
 for(unsigned i=0;i<batch.count;++i)if(!validRecord(batch.records[i]))return ArchiveStatus::Corrupt;
 EntityId maximum=0;
 const auto verified=walk(*this,uuid,expected,[&](const ArchiveRecord& r){if(r.kind==ArchiveRecordKind::Birth)maximum=std::max(maximum,r.birth.id);return ArchiveStatus::Ok;});if(verified!=ArchiveStatus::Ok)return verified;
 for(unsigned i=0;i<batch.count;++i)if(batch.records[i].kind==ArchiveRecordKind::Birth){if(batch.records[i].birth.id<=maximum)return ArchiveStatus::Corrupt;maximum=batch.records[i].birth.id;}
 const auto lookup=[&](EntityId id,FamilyNode& node){for(unsigned i=0;i<batch.count;++i)if(batch.records[i].kind==ArchiveRecordKind::Birth&&batch.records[i].birth.id==id){node=batch.records[i].birth;return ArchiveStatus::Ok;}return parents(uuid,expected,id,node);};
 // Authenticate references before reserving/writing a new immutable blob. A
 // missing ancestor cannot be turned into a founder or an unrelated parent.
 for(unsigned i=0;i<batch.count;++i){const auto& r=batch.records[i];
  if(r.kind==ArchiveRecordKind::Birth&&r.birth.parentA){FamilyNode a{},b{};auto found=lookup(r.birth.parentA,a);if(found!=ArchiveStatus::Ok)return found;found=lookup(r.birth.parentB,b);if(found!=ArchiveStatus::Ok)return found;const auto generation=std::max(a.generation,b.generation);if(generation==std::numeric_limits<std::uint64_t>::max()||r.birth.generation!=generation+1)return ArchiveStatus::Corrupt;}
  if(r.kind==ArchiveRecordKind::ColdPet){FamilyNode born{};const auto found=lookup(r.pet.family.id,born);if(found!=ArchiveStatus::Ok)return found;if(!sameBirth(born,r.pet.family))return ArchiveStatus::Corrupt;}
  if(r.kind==ArchiveRecordKind::Couple){FamilyNode a{},b{};auto found=lookup(r.couple.a,a);if(found!=ArchiveStatus::Ok)return found;found=lookup(r.couple.b,b);if(found!=ArchiveStatus::Ok)return found;if(r.couple.childCount&&((a.partnerId&&a.partnerId!=b.id)||(b.partnerId&&b.partnerId!=a.id)))return ArchiveStatus::Corrupt;for(unsigned child=0;child<r.couple.childCount;++child){FamilyNode n{};found=lookup(r.couple.children[child],n);if(found!=ArchiveStatus::Ok)return found;if(!((n.parentA==a.id&&n.parentB==b.id)||(n.parentA==b.id&&n.parentB==a.id)))return ArchiveStatus::Corrupt;}}
 }
 std::uint64_t sequence=0;auto status=mapped(store_.reserveSequence(sequence));if(status!=ArchiveStatus::Ok)return status;if(sequence<=expected.sequence)return ArchiveStatus::Corrupt;
 Writer out;out.bytes.reserve(hw::kArchiveBlobBytes);out.number(kMagic,4);out.number(kFormat,2);out.number(0,2);out.number(uuid.low,8);out.number(uuid.high,8);out.number(sequence,8);out.number(expected.sequence,8);out.number(expected.checksum,4);out.number(batch.count,1);out.number(0,3);
 for(unsigned i=0;i<batch.count;++i)encodeRecord(out,batch.records[i]);
 const auto length=out.bytes.size()+4;if(length>hw::kArchiveBlobBytes)return ArchiveStatus::Full;out.bytes[6]=length&255;out.bytes[7]=(length>>8)&255;const auto crc=checksum(out.bytes.data(),out.bytes.size());out.number(crc,4);
 status=mapped(store_.writeNew(sequence,out.bytes));if(status!=ArchiveStatus::Ok)return status;
 const ArchiveRef reference{sequence,crc,0};Scratch<ArchiveBatch> check;if(!check)return ArchiveStatus::Full;ArchiveRef back{};status=readBatch(uuid,reference,*check,back);if(status!=ArchiveStatus::Ok)return status;if(back.sequence!=expected.sequence||back.checksum!=expected.checksum)return ArchiveStatus::Corrupt;
 staged=reference;return ArchiveStatus::Ok;
}
ArchiveStatus FamilyArchive::parents(GameUuid uuid,ArchiveRef head,EntityId id,FamilyNode& output)const{
 if(!id)return ArchiveStatus::Missing;
 Summary summary;const auto status=walk(*this,uuid,head,[&](const ArchiveRecord& r){return summary.observe(r,id);});if(status!=ArchiveStatus::Ok)return status;FamilyNode node{};const auto result=summary.finish(node);if(result==ArchiveStatus::Ok)output=node;return result;
}
ArchiveStatus FamilyArchive::getPet(GameUuid uuid,ArchiveRef head,EntityId id,PetRecord& output)const{
 if(!id)return ArchiveStatus::Missing;
 Summary summary;Scratch<PetRecord> pet;if(!pet)return ArchiveStatus::Full;bool found=false;
 const auto status=walk(*this,uuid,head,[&](const ArchiveRecord& r){if(r.kind==ArchiveRecordKind::ColdPet&&r.pet.family.id==id&&!found){*pet=r.pet;found=true;}return summary.observe(r,id);});if(status!=ArchiveStatus::Ok)return status;
 FamilyNode node{};const auto result=summary.finish(node);if(result!=ArchiveStatus::Ok)return result;if(!found)return ArchiveStatus::Missing;pet->family=node;output=*pet;return ArchiveStatus::Ok;
}
ArchiveStatus FamilyArchive::getBond(GameUuid uuid,ArchiveRef head,EntityId a,EntityId b,CoupleRecord& output)const{
 if(!a||!b||a==b)return ArchiveStatus::Missing;
 CoupleRecord record{};bool found=false;
 const auto status=walk(*this,uuid,head,[&](const ArchiveRecord& r){if(!found&&r.kind==ArchiveRecordKind::Couple&&((r.couple.a==a&&r.couple.b==b)||(r.couple.a==b&&r.couple.b==a))){record=r.couple;found=true;}return ArchiveStatus::Ok;});
 if(status!=ArchiveStatus::Ok)return status;
 if(!found)return ArchiveStatus::Missing;
 output=record;return ArchiveStatus::Ok;
}
namespace {
template<class Filter> ArchiveStatus page(const FamilyArchive& archive,GameUuid uuid,ArchiveRef head,EntityId after,FamilyNode* rows,std::uint8_t capacity,std::uint8_t& count,bool& more,Filter filter){
 if(!rows||!capacity)return ArchiveStatus::Corrupt;
 const std::size_t wanted=static_cast<std::size_t>(capacity)+1;
 auto* selected=static_cast<FamilyNode*>(allocate(wanted*sizeof(FamilyNode)));if(!selected)return ArchiveStatus::Full;
 std::size_t size=0;
 auto status=walk(archive,uuid,head,[&](const ArchiveRecord& r){if(r.kind!=ArchiveRecordKind::Birth||r.birth.id<=after||!filter(r.birth))return ArchiveStatus::Ok;std::size_t at=0;while(at<size&&selected[at].id<r.birth.id)++at;if(at>=wanted)return ArchiveStatus::Ok;const auto end=std::min(size,wanted-1);for(auto i=end;i>at;--i)selected[i]=selected[i-1];selected[at]=r.birth;if(size<wanted)++size;return ArchiveStatus::Ok;});
 if(status!=ArchiveStatus::Ok){release(selected);return status;}
 const auto visible=std::min<std::size_t>(capacity,size);
 // One bounded summary array and one additional streaming pass update names,
 // cold flags and permanent partnerships without per-node whole-log scans.
 auto* summaries=static_cast<Summary*>(allocate(std::max<std::size_t>(1,visible)*sizeof(Summary)));if(!summaries){release(selected);return ArchiveStatus::Full;}
 for(std::size_t i=0;i<visible;++i)::new(static_cast<void*>(summaries+i))Summary{};
 status=walk(archive,uuid,head,[&](const ArchiveRecord& r){for(std::size_t i=0;i<visible;++i){const auto seen=summaries[i].observe(r,selected[i].id);if(seen!=ArchiveStatus::Ok)return seen;}return ArchiveStatus::Ok;});
 if(status==ArchiveStatus::Ok)for(std::size_t i=0;i<visible;++i){status=summaries[i].finish(selected[i]);if(status!=ArchiveStatus::Ok)break;}
 if(status==ArchiveStatus::Ok){for(std::size_t i=0;i<visible;++i)rows[i]=selected[i];count=visible;more=size>capacity;}
 release(summaries);release(selected);return status;
}
}
ArchiveStatus FamilyArchive::listPets(GameUuid uuid,ArchiveRef head,EntityId after,FamilyNode* rows,std::uint8_t capacity,std::uint8_t& count,bool& more)const{return page(*this,uuid,head,after,rows,capacity,count,more,[](const FamilyNode&){return true;});}
ArchiveStatus FamilyArchive::listChildren(GameUuid uuid,ArchiveRef head,EntityId parent,EntityId after,FamilyNode* rows,std::uint8_t capacity,std::uint8_t& count,bool& more)const{if(!parent)return ArchiveStatus::Missing;return page(*this,uuid,head,after,rows,capacity,count,more,[&](const FamilyNode& n){return n.parentA==parent||n.parentB==parent;});}
ArchiveStatus FamilyArchive::related(GameUuid uuid,ArchiveRef head,EntityId a,EntityId b,bool& output)const{
 if(!a||!b)return ArchiveStatus::Missing;
 bool hasOrigins=false;
 IdSet aa,bb;if(!aa.insert(a)||!bb.insert(b))return ArchiveStatus::Full;bool shared=false;
 const auto status=walk(*this,uuid,head,[&](const ArchiveRecord& r){if(r.kind==ArchiveRecordKind::Origin)hasOrigins=true;if(r.kind!=ArchiveRecordKind::Birth)return ArchiveStatus::Ok;const auto& n=r.birth;const bool first=aa.contains(n.id),second=bb.contains(n.id);if(first&&second)shared=true;if(first){aa.erase(n.id);if(!aa.insert(n.parentA)||!aa.insert(n.parentB))return ArchiveStatus::Full;}if(second){bb.erase(n.id);if(!bb.insert(n.parentA)||!bb.insert(n.parentB))return ArchiveStatus::Full;}return ArchiveStatus::Ok;});
 if(status!=ArchiveStatus::Ok)return status;
 if(!aa.empty()||!bb.empty())return ArchiveStatus::Missing;

 if(!shared&&hasOrigins){
  std::vector<FamilyOrigin> left,right;
  auto collect=[&](EntityId root,std::vector<FamilyOrigin>& out){std::vector<EntityId> todo{root},seen;while(!todo.empty()){const auto id=todo.back();todo.pop_back();if(std::find(seen.begin(),seen.end(),id)!=seen.end())continue;seen.push_back(id);FamilyNode node{};auto status=parents(uuid,head,id,node);if(status!=ArchiveStatus::Ok)return status;FamilyOrigin o{};status=origin(uuid,head,id,o);if(status!=ArchiveStatus::Ok)return status;out.push_back(o);if(node.parentA){todo.push_back(node.parentA);todo.push_back(node.parentB);}}return ArchiveStatus::Ok;};
  auto checked=collect(a,left);if(checked!=ArchiveStatus::Ok)return checked;checked=collect(b,right);if(checked!=ArchiveStatus::Ok)return checked;
  for(const auto& x:left)for(const auto& y:right)if(x.game.low==y.game.low&&x.game.high==y.game.high&&x.birth==y.birth)shared=true;
 }
 output=shared;return ArchiveStatus::Ok;
}
ArchiveStatus FamilyArchive::origin(GameUuid uuid,ArchiveRef head,EntityId id,FamilyOrigin& out)const{
 FamilyOrigin found{id,uuid,id};bool hit=false;const auto status=walk(*this,uuid,head,[&](const ArchiveRecord& r){if(r.kind==ArchiveRecordKind::Origin&&r.origin.local==id){if(hit&&(r.origin.game.low!=found.game.low||r.origin.game.high!=found.game.high||r.origin.birth!=found.birth))return ArchiveStatus::Corrupt;found=r.origin;hit=true;}return ArchiveStatus::Ok;});if(status==ArchiveStatus::Ok)out=found;return status;
}
ArchiveStatus FamilyArchive::findOrigin(GameUuid uuid,ArchiveRef head,GameUuid source,EntityId birth,EntityId& out)const{
 EntityId found=source.low==uuid.low&&source.high==uuid.high?birth:0;
 const auto status=walk(*this,uuid,head,[&](const ArchiveRecord& r){if(r.kind==ArchiveRecordKind::Origin&&r.origin.game.low==source.low&&r.origin.game.high==source.high&&r.origin.birth==birth)found=found?std::min(found,r.origin.local):r.origin.local;return ArchiveStatus::Ok;});if(status!=ArchiveStatus::Ok)return status;if(!found)return ArchiveStatus::Missing;FamilyNode node{};auto checked=parents(uuid,head,found,node);if(checked==ArchiveStatus::Ok)out=found;return checked;
}
ArchiveStatus FamilyArchive::tradeReceipt(GameUuid uuid,ArchiveRef head,GameUuid tx,TradeReceipt& out)const{
 bool found=false;TradeReceipt receipt{};const auto status=walk(*this,uuid,head,[&](const ArchiveRecord& r){if(r.kind==ArchiveRecordKind::Trade&&r.trade.transaction.low==tx.low&&r.trade.transaction.high==tx.high){if(found&&(receipt.outgoing!=r.trade.outgoing||receipt.incoming!=r.trade.incoming))return ArchiveStatus::Corrupt;receipt=r.trade;found=true;}return ArchiveStatus::Ok;});if(status!=ArchiveStatus::Ok)return status;if(!found)return ArchiveStatus::Missing;out=receipt;return ArchiveStatus::Ok;
}
} // namespace hearthwild
