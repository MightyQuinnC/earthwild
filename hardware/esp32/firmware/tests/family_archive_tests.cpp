#include "../core/family_archive.hpp"
#include "../core/hearthwild.hpp"
#include "../runtime/archive_blobs.hpp"
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>
using namespace hearthwild;
namespace {
unsigned checks=0;void check(bool value,const char* name){++checks;if(!value){std::fprintf(stderr,"FAIL %s\n",name);std::abort();}}
struct Memory:hw::ArchiveBlobStore{
 std::map<std::uint64_t,std::vector<std::uint8_t>> data;std::uint64_t next=0;bool full=false,failWrite=false,failRead=false,damageRead=false;
 hw::BlobStatus read(std::uint64_t id,std::vector<std::uint8_t>& out)override{if(failRead)return hw::BlobStatus::IoError;const auto it=data.find(id);if(it==data.end())return hw::BlobStatus::Missing;out=it->second;if(damageRead&&!out.empty())out.back()^=1;return hw::BlobStatus::Ok;}
 hw::BlobStatus reserveSequence(std::uint64_t& id)override{if(full)return hw::BlobStatus::Full;id=++next;return hw::BlobStatus::Ok;}
 hw::BlobStatus writeNew(std::uint64_t id,const std::vector<std::uint8_t>& bytes)override{if(failWrite)return hw::BlobStatus::IoError;if(data.count(id))return hw::BlobStatus::Exists;data[id]=bytes;return hw::BlobStatus::Ok;}
};
FamilyNode node(EntityId id,EntityId a=0,EntityId b=0,std::uint64_t generation=1){FamilyNode n{};n.id=id;n.parentA=a;n.parentB=b;n.generation=generation;n.stage=1;std::snprintf(n.nickname,20,"Pet%llu",static_cast<unsigned long long>(id));return n;}
ArchiveRecord birth(FamilyNode n){ArchiveRecord r{};r.kind=ArchiveRecordKind::Birth;r.birth=n;return r;}
void append(FamilyArchive& archive,GameUuid uuid,ArchiveRef& head,const ArchiveBatch& batch){ArchiveRef next{};check(archive.appendBatch(uuid,head,batch,next)==ArchiveStatus::Ok,"append durable verified immutable batch");head=next;}
}
int main(){
 Memory store;FamilyArchive archive(store);const GameUuid uuid{17,23};ArchiveRef head{};FamilyNode out=node(999);bool relatedValue=true;
 check(archive.parents(uuid,head,1,out)==ArchiveStatus::Missing&&out.id==999,"empty archive does not invent founder or alter output");
 ArchiveBatch batch{};batch.count=2;batch.records[0]=birth(node(1));batch.records[1]=birth(node(2));append(archive,uuid,head,batch);const auto original=head;
 check(store.data[head.sequence].size()<=4096,"wire blob bounded to4KiB");
 ArchiveBatch read{};ArchiveRef previous{};check(archive.readBatch(uuid,head,read,previous)==ArchiveStatus::Ok&&read.count==2&&!previous.sequence&&read.records[1].birth.id==2,"canonical little endian roundtrip and exact predecessor");
 check(archive.parents(GameUuid{17,24},head,1,out)==ArchiveStatus::Corrupt,"save UUID cannot read another game archive");
 ArchiveRef wrong=head;wrong.checksum^=1;check(archive.parents(uuid,wrong,1,out)==ArchiveStatus::Corrupt&&out.id==999,"exact head digest authenticated before exposing data");
 batch={};batch.count=3;batch.records[0]=birth(node(3,1,2,2));batch.records[1]=birth(node(4,1,2,2));auto& couple=batch.records[2];couple.kind=ArchiveRecordKind::Couple;couple.couple.a=1;couple.couple.b=2;couple.couple.children[0]=3;couple.couple.children[1]=4;couple.couple.childCount=2;couple.couple.affection=88;append(archive,uuid,head,batch);
 check(archive.parents(uuid,head,1,out)==ArchiveStatus::Ok&&out.partnerId==2&&(out.flags&FamilyBred),"permanent couple merged into founder summary");
 check(archive.related(uuid,head,3,4,relatedValue)==ArchiveStatus::Ok&&relatedValue,"twins share ancestors");
 check(archive.related(uuid,head,1,3,relatedValue)==ArchiveStatus::Ok&&relatedValue,"direct parent related");
 check(archive.related(uuid,head,1,2,relatedValue)==ArchiveStatus::Ok&&!relatedValue,"unrelated founders remain unrelated despite partnership");
 FamilyNode rows[2]{};std::uint8_t count=0;bool more=false;
 check(archive.listPets(uuid,head,0,rows,2,count,more)==ArchiveStatus::Ok&&count==2&&more&&rows[0].id==1&&rows[1].id==2,"stable ascending page with continuation");
 check(archive.listPets(uuid,head,2,rows,2,count,more)==ArchiveStatus::Ok&&count==2&&!more&&rows[0].id==3&&rows[1].id==4,"next page never truncates history");
 check(archive.listChildren(uuid,head,1,0,rows,1,count,more)==ArchiveStatus::Ok&&count==1&&more&&rows[0].id==3,"twins paged from shared parent");
 check(archive.listChildren(uuid,head,1,3,rows,1,count,more)==ArchiveStatus::Ok&&count==1&&!more&&rows[0].id==4,"second twin remains reachable");
 // Frozen full-pet records preserve payload and independent courtship snapshots.
 batch={};batch.count=2;batch.records[0].kind=ArchiveRecordKind::ColdPet;auto& cold=batch.records[0].pet;cold.family=node(3,1,2,2);cold.family.flags=FamilyCold|FamilyHibernating;cold.family.stage=3;cold.monsterBytes=sizeof(Monster);std::memset(cold.monster,0x5a,cold.monsterBytes);
 batch.records[1].kind=ArchiveRecordKind::Couple;batch.records[1].couple.a=3;batch.records[1].couple.b=4;batch.records[1].couple.affection=71;append(archive,uuid,head,batch);
 PetRecord pet{};check(archive.getPet(uuid,head,3,pet)==ArchiveStatus::Ok&&pet.monsterBytes==sizeof(Monster)&&pet.monster[7]==0x5a&&pet.family.stage==3,"full cold state survives exact committed-head read");
 check(archive.parents(uuid,head,3,out)==ArchiveStatus::Ok&&!out.partnerId&&(out.flags&FamilyCold),"courtship snapshot does not invent lifelong partnership");
 CoupleRecord bond{};check(archive.getBond(uuid,head,4,3,bond)==ArchiveStatus::Ok&&bond.affection==71&&!bond.childCount,"unpaired bond snapshot survives cold storage and reversed query");
 // A failed root journal would retain this exact head. Staged records stay invisible.
 const auto committed=head;batch={};batch.count=1;batch.records[0]=birth(node(5));ArchiveRef orphan{};check(archive.appendBatch(uuid,head,batch,orphan)==ArchiveStatus::Ok,"prepare without activation");
 check(archive.parents(uuid,committed,5,out)==ArchiveStatus::Missing,"uncommitted tail invisible to accepted root");
 batch.records[0]=birth(node(6));append(archive,uuid,head,batch);check(head.sequence>orphan.sequence,"retry reserves fresh physical sequence");
 check(archive.parents(uuid,head,5,out)==ArchiveStatus::Missing&&archive.parents(uuid,head,6,out)==ArchiveStatus::Ok,"orphaned branch not linked into retry root");
 check(archive.parents(uuid,original,3,out)==ArchiveStatus::Missing,"older rollback root retains exact historical visibility");
 const auto before=head;ArchiveRef unchanged{999,111,0};store.full=true;batch.records[0]=birth(node(7));check(archive.appendBatch(uuid,head,batch,unchanged)==ArchiveStatus::Full&&unchanged.sequence==999,"storage full preserves caller root reference");store.full=false;
 store.failWrite=true;check(archive.appendBatch(uuid,head,batch,unchanged)==ArchiveStatus::IoError&&unchanged.sequence==999,"failed write cannot publish staged head");store.failWrite=false;
 store.damageRead=true;check(archive.appendBatch(uuid,head,batch,unchanged)==ArchiveStatus::Corrupt&&unchanged.sequence==999,"corrupt prior head blocks append safely");store.damageRead=false;
 check(head.sequence==before.sequence&&archive.parents(uuid,head,6,out)==ArchiveStatus::Ok,"old committed history remains readable after failures");
 auto damaged=store.data[original.sequence];store.data[original.sequence].back()^=1;relatedValue=true;check(archive.related(uuid,head,1,6,relatedValue)==ArchiveStatus::Corrupt&&relatedValue,"missing or corrupt ancestors never become unrelated");store.data[original.sequence]=damaged;
 store.failRead=true;check(archive.parents(uuid,head,1,out)==ArchiveStatus::IoError,"read IO propagated without fake founder");store.failRead=false;
 batch={};batch.count=1;batch.records[0]=birth(node(2));check(archive.appendBatch(uuid,head,batch,unchanged)==ArchiveStatus::Corrupt,"cannot rewrite birth identity");
 batch.records[0]=birth(node(8,8,1,2));check(archive.appendBatch(uuid,head,batch,unchanged)==ArchiveStatus::Corrupt,"self ancestry rejected");
 batch.records[0]=birth(node(10,1,9,2));check(archive.appendBatch(uuid,head,batch,unchanged)==ArchiveStatus::Missing,"missing parent blocks publication instead of creating a false founder");
 batch.records[0]=birth(node(10,1,2,999));check(archive.appendBatch(uuid,head,batch,unchanged)==ArchiveStatus::Corrupt,"false generation count rejected before allocating new storage");
 batch={};batch.count=1;batch.records[0].kind=ArchiveRecordKind::ColdPet;batch.records[0].pet=pet;batch.records[0].pet.monsterBytes=1;check(archive.appendBatch(uuid,head,batch,unchanged)==ArchiveStatus::Corrupt,"cold POD size must match current format exactly");
 // More than the old192 nodes and generations, with64-bit identities. No recursion.
 Memory deepStore;FamilyArchive deep(deepStore);ArchiveRef deepHead{};const EntityId base=1ull<<40;EntityId last=base+1,next=base+2;batch={};batch.count=1;batch.records[0]=birth(node(last));append(deep,uuid,deepHead,batch);
 for(std::uint64_t generation=2;generation<=260;++generation){batch={};batch.count=2;const auto partner=next++;const auto child=next++;batch.records[0]=birth(node(partner));batch.records[1]=birth(node(child,last,partner,generation));append(deep,uuid,deepHead,batch);last=child;}
 check(deep.parents(uuid,deepHead,last,out)==ArchiveStatus::Ok&&out.generation==260&&out.id>65535,"generation260 and64-bit identity beyond both former bounds");
 check(deep.related(uuid,deepHead,last,base+1,relatedValue)==ArchiveStatus::Ok&&relatedValue,"exact common ancestor260 generations back");
 batch={};batch.count=1;batch.records[0]=birth(node(next++));const auto outsider=batch.records[0].birth.id;append(deep,uuid,deepHead,batch);
 check(deep.related(uuid,deepHead,last,outsider,relatedValue)==ArchiveStatus::Ok&&!relatedValue,"deep unrelated founder result exact");relatedValue=true;
 check(deep.related(uuid,deepHead,last,next+100,relatedValue)==ArchiveStatus::Missing&&relatedValue,"unknown high ID fails closed");
 check(deep.listPets(uuid,deepHead,base+500,rows,2,count,more)==ArchiveStatus::Ok&&count==2&&more&&rows[0].id==base+501,"high64-bit page cursor preserves later ancestors");
 std::printf("Family archive: %u checks passed\n",checks);
}
