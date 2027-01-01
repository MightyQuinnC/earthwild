#pragma once
#include "link_battle.hpp"
#include "../core/chapter_two.hpp"
#include "platform_store.hpp"
#include "archive_blobs.hpp"
#include "save_journal.hpp"
#include <map>
#include <set>
#include <vector>
#include <algorithm>
#include <cstring>
namespace hw {
using namespace hearthwild;
inline bool sameId(GameUuid a,GameUuid b){return a.low==b.low&&a.high==b.high;}
struct LinkWriter{std::vector<std::uint8_t> b;void n(std::uint64_t v,unsigned count){for(unsigned i=0;i<count;++i)b.push_back(v>>(8*i));}void raw(const void* p,std::size_t z){if(!z)return;auto* d=static_cast<const std::uint8_t*>(p);b.insert(b.end(),d,d+z);}void uuid(GameUuid id){n(id.low,8);n(id.high,8);}};
struct LinkReader{const std::uint8_t* p;std::size_t left;bool ok=true;std::uint64_t n(unsigned z){if(z>left){ok=false;return 0;}std::uint64_t v=0;for(unsigned i=0;i<z;++i)v|=std::uint64_t(p[i])<<(8*i);p+=z;left-=z;return v;}void raw(void* to,std::size_t z){if(z>left){ok=false;return;}std::memcpy(to,p,z);p+=z;left-=z;}GameUuid uuid(){return {n(8),n(8)};}};
struct PassportNode{FamilyNode node{};FamilyOrigin origin{};};
struct LinkPassport{Monster monster{};std::vector<PassportNode> nodes;};
inline bool tradeEligible(const State& s,unsigned i){return i<s.monsterCount&&chapterResidentLocal(s,i)&&s.battle.phase==BattlePhase::None&&s.event.type==EncounterType::None&&!s.pendingRecruitId&&!isEgg(s.monsters[i])&&!s.monsters[i].bred&&!s.monsters[i].partnerId&&!s.monsters[i].sleeping&&!s.monsters[i].hibernating&&s.monsters[i].hp;}
inline bool exportPassport(const State& s,FamilyArchive& archive,unsigned index,LinkPassport& out,std::size_t maxNodes=8192){
 if(!tradeEligible(s,index))return false;
 LinkPassport p;p.monster=s.monsters[index];std::vector<EntityId> todo{p.monster.id};std::set<EntityId> seen;
 while(!todo.empty()){auto id=todo.back();todo.pop_back();if(!seen.insert(id).second)continue;if(seen.size()>maxNodes)return false;PassportNode node;if(archive.parents(s.gameUuid,s.archiveHead,id,node.node)!=ArchiveStatus::Ok||archive.origin(s.gameUuid,s.archiveHead,id,node.origin)!=ArchiveStatus::Ok)return false;
 for(unsigned j=0;j<s.monsterCount;++j)if(s.monsters[j].id==id){const auto& m=s.monsters[j];node.node.sex=m.sex;node.node.stage=m.stage;std::memcpy(node.node.nickname,m.nickname,20);}
 p.nodes.push_back(node);if(node.node.parentA){todo.push_back(node.node.parentA);todo.push_back(node.node.parentB);}}
 std::sort(p.nodes.begin(),p.nodes.end(),[](const PassportNode&a,const PassportNode&b){return a.node.id<b.node.id;});out=std::move(p);return true;
}
inline std::vector<std::uint8_t> encodePassport(const LinkPassport& p){LinkWriter w;w.n(0x31505745,4);w.n(sizeof(Monster),2);w.n(p.nodes.size(),4);w.raw(&p.monster,sizeof(Monster));for(const auto& e:p.nodes){const auto& n=e.node;w.n(n.id,8);w.n(n.parentA,8);w.n(n.parentB,8);w.n(n.generation,8);w.n(n.species,1);w.n(n.sex,1);w.n(n.stage,1);w.raw(n.nickname,20);w.uuid(e.origin.game);w.n(e.origin.birth,8);}return w.b;}
inline bool decodePassport(const std::vector<std::uint8_t>& bytes,LinkPassport& out){
 LinkReader r{bytes.data(),bytes.size()};if(r.n(4)!=0x31505745||r.n(2)!=sizeof(Monster))return false;auto count=r.n(4);if(!count||count>8192||r.left!=sizeof(Monster)+count*79)return false;LinkPassport p;r.raw(&p.monster,sizeof(Monster));if(!validLinkMonster(p.monster)||p.monster.bred||p.monster.partnerId||p.monster.hibernating||p.monster.sleeping||!p.monster.hp)return false;
 std::map<EntityId,std::uint64_t> generations;EntityId prior=0;
 for(unsigned i=0;i<count;++i){PassportNode e;auto& n=e.node;n.id=r.n(8);n.parentA=r.n(8);n.parentB=r.n(8);n.generation=r.n(8);n.species=r.n(1);n.sex=r.n(1);n.stage=r.n(1);r.raw(n.nickname,20);e.origin.local=n.id;e.origin.game=r.uuid();e.origin.birth=r.n(8);
 if(!r.ok||n.id<=prior||!e.origin.birth||(!e.origin.game.low&&!e.origin.game.high)||n.species>=kSpeciesCount||n.sex>1||n.stage<1||n.stage>3||!std::memchr(n.nickname,0,20)||bool(n.parentA)!=bool(n.parentB))return false;
 if(n.parentA){if(n.parentA==n.parentB||!generations.count(n.parentA)||!generations.count(n.parentB)||n.generation!=std::max(generations[n.parentA],generations[n.parentB])+1)return false;}else if(n.generation!=1)return false;
 generations[n.id]=n.generation;prior=n.id;p.nodes.push_back(e);}
 const auto& root=p.nodes.back().node;if(root.id!=p.monster.id||root.id!=p.monster.lineageId||root.species!=p.monster.species||root.sex!=p.monster.sex||root.stage!=p.monster.stage)return false;
 // Reject unrelated injected nodes: every supplied ancestor must be reachable.
 std::set<EntityId> reached;std::vector<EntityId> todo{root.id};while(!todo.empty()){auto id=todo.back();todo.pop_back();if(!reached.insert(id).second)continue;auto at=std::lower_bound(p.nodes.begin(),p.nodes.end(),id,[](const PassportNode&a,EntityId b){return a.node.id<b;});if(at==p.nodes.end()||at->node.id!=id)return false;if(at->node.parentA){todo.push_back(at->node.parentA);todo.push_back(at->node.parentB);}}
 if(reached.size()!=p.nodes.size()||!r.ok||r.left)return false;
 out=std::move(p);return true;
}
// Immutable passport pages precede the small, verified activation record.
inline bool storePassport(ArchiveBlobStore& store,const std::vector<std::uint8_t>& bytes,ArchiveRef& out){ArchiveRef head{};std::size_t offset=0;while(offset<bytes.size()){const auto count=std::min<std::size_t>(4000,bytes.size()-offset);LinkWriter w;w.n(0x31544c45,4);w.n(head.sequence,8);w.n(head.checksum,4);w.n(offset,4);w.n(bytes.size(),4);w.raw(bytes.data()+offset,count);auto crc=crc32(w.b.data(),w.b.size());w.n(crc,4);std::uint64_t sequence=0;if(store.reserveSequence(sequence)!=BlobStatus::Ok||store.writeNew(sequence,w.b)!=BlobStatus::Ok)return false;std::vector<std::uint8_t> check;if(store.read(sequence,check)!=BlobStatus::Ok||check!=w.b)return false;head={sequence,crc,0};offset+=count;}out=head;return head.sequence!=0;}
inline bool loadPassport(ArchiveBlobStore& store,ArchiveRef ref,std::vector<std::uint8_t>& out){std::vector<std::uint8_t> result;std::size_t cursor=0;bool first=true;while(ref.sequence){std::vector<std::uint8_t> bytes;if(store.read(ref.sequence,bytes)!=BlobStatus::Ok||bytes.size()<29||bytes.size()>4096)return false;LinkReader r{bytes.data(),bytes.size()};if(r.n(4)!=0x31544c45)return false;ArchiveRef previous{r.n(8),static_cast<std::uint32_t>(r.n(4)),0};const auto offset=r.n(4),total=r.n(4);const auto count=bytes.size()-28;const auto crc=crc32(bytes.data(),bytes.size()-4);if(crc!=ref.checksum||previous.sequence>=ref.sequence||!total||total>1024*1024||offset>total||count>total-offset)return false;if(first){result.resize(total);cursor=total;first=false;}if(total!=result.size()||offset+count!=cursor)return false;std::memcpy(result.data()+offset,r.p,count);cursor=offset;ref=previous;}if(first||cursor)return false;
 out=std::move(result);return true;}
enum class TradePhase:std::uint8_t{None,Prepared,Commit,Applied,Aborted};
struct TradeEscrow{std::uint64_t revision=0;GameUuid game{},peer{},tx{};EntityId outgoing=0;ArchiveRef passport{};TradePhase phase=TradePhase::None;bool coordinator=false;bool breeding=false;SpellMask inherited=0;bool enhanced=false;std::uint8_t giftTier=0,peerGiftTier=0,hostBranch=0,guestBranch=0;};
class LinkTradeStore{
 PlatformStore& store_;ArchiveBlobStore& blobs_;TradeEscrow value_{};bool healthy_=true;
 static std::vector<std::uint8_t> encode(const TradeEscrow& e){LinkWriter w;w.n(e.breeding?(e.hostBranch||e.guestBranch?0x35454c45:e.enhanced?0x34454c45:0x33454c45):0x32454c45,4);w.n(e.revision,8);w.uuid(e.game);w.uuid(e.peer);w.uuid(e.tx);w.n(e.outgoing,8);w.n(e.passport.sequence,8);w.n(e.passport.checksum,4);w.n(unsigned(e.phase),1);w.n(e.coordinator,1);if(e.breeding){w.n(1,1);w.n(e.inherited,4);if(e.enhanced){w.n(1,1);w.n(e.giftTier,1);w.n(e.peerGiftTier,1);if(e.hostBranch||e.guestBranch){w.n(e.hostBranch,1);w.n(e.guestBranch,1);}}}w.n(crc32(w.b.data(),w.b.size()),4);return w.b;}
 static bool decode(const std::vector<std::uint8_t>& b,TradeEscrow& e){
  if(b.size()!=86&&b.size()!=91&&b.size()!=94&&b.size()!=96)return false;
  LinkReader tail{b.data()+b.size()-4,4};if(crc32(b.data(),b.size()-4)!=tail.n(4))return false;
  LinkReader r{b.data(),b.size()-4};const auto magic=r.n(4);if(magic!=(b.size()==96?0x35454c45:b.size()==94?0x34454c45:b.size()==91?0x33454c45:0x32454c45))return false;
  e={};e.revision=r.n(8);e.game=r.uuid();e.peer=r.uuid();e.tx=r.uuid();e.outgoing=r.n(8);e.passport.sequence=r.n(8);e.passport.checksum=r.n(4);auto phase=r.n(1),role=r.n(1);
  if(b.size()>=91){if(r.n(1)!=1)return false;e.breeding=true;e.inherited=r.n(4);if(b.size()>=94){if(r.n(1)!=1)return false;e.enhanced=true;e.giftTier=r.n(1);e.peerGiftTier=r.n(1);if(e.giftTier>4||e.peerGiftTier>4)return false;if(b.size()==96){e.hostBranch=r.n(1);e.guestBranch=r.n(1);if(e.hostBranch>2||e.guestBranch>2||(!e.hostBranch&&!e.guestBranch))return false;}}}
  if(!r.ok||r.left||!e.revision||phase>4||role>1)return false;
  e.phase=TradePhase(phase);e.coordinator=role;return !phase||(e.outgoing&&e.passport.sequence&&(e.tx.low||e.tx.high));
 }
public:
 LinkTradeStore(PlatformStore& store,ArchiveBlobStore& blobs):store_(store),blobs_(blobs){}
 bool load(GameUuid game){TradeEscrow latest{};bool any=false;for(const auto* key:{"link_a","link_b"}){std::vector<std::uint8_t> b;auto status=store_.readValue(key,b);if(status==ReadStatus::Missing)continue;if(status!=ReadStatus::Ok){healthy_=false;return false;}TradeEscrow e;if(!decode(b,e)){healthy_=false;return false;}if(!any||e.revision>latest.revision){latest=e;any=true;}}if(any&&sameId(game,latest.game))value_=latest;else{value_={};value_.revision=latest.revision;value_.game=game;}return true;}
 bool healthy()const{return healthy_;}bool pending()const{return value_.phase==TradePhase::Prepared||value_.phase==TradePhase::Commit;}const TradeEscrow& value()const{return value_;}
 bool save(TradeEscrow e){if(!healthy_)return false;e.revision=value_.revision+1;const auto bytes=encode(e);if(!store_.writeValue(e.revision&1?"link_a":"link_b",bytes)){healthy_=false;return false;}value_=e;return true;}
 bool prepare(GameUuid game,GameUuid peer,GameUuid tx,EntityId outgoing,bool coordinator,const std::vector<std::uint8_t>& passport){if(pending())return !value_.breeding&&sameId(value_.tx,tx)&&sameId(value_.peer,peer)&&value_.outgoing==outgoing;LinkPassport p;if(!decodePassport(passport,p))return false;TradeEscrow e;e.game=game;e.peer=peer;e.tx=tx;e.outgoing=outgoing;e.coordinator=coordinator;e.phase=TradePhase::Prepared;if(!storePassport(blobs_,passport,e.passport))return false;return save(e);}
 bool prepareBreeding(GameUuid game,GameUuid peer,GameUuid tx,EntityId outgoing,bool coordinator,const std::vector<std::uint8_t>& passport,SpellMask inherited,unsigned giftTier=0,unsigned peerGiftTier=0,unsigned hostBranch=0,unsigned guestBranch=0){
  if(giftTier>4||peerGiftTier>4||hostBranch>2||guestBranch>2)return false;
  if(pending())return value_.breeding&&sameId(value_.tx,tx)&&sameId(value_.peer,peer)&&value_.outgoing==outgoing&&value_.inherited==inherited&&value_.giftTier==giftTier&&value_.peerGiftTier==peerGiftTier&&value_.hostBranch==hostBranch&&value_.guestBranch==guestBranch;
  LinkPassport p;if(!decodePassport(passport,p)||p.monster.stage!=3)return false;
  TradeEscrow e;e.game=game;e.peer=peer;e.tx=tx;e.outgoing=outgoing;e.coordinator=coordinator;e.phase=TradePhase::Prepared;e.breeding=true;e.inherited=inherited;e.enhanced=true;e.giftTier=giftTier;e.peerGiftTier=peerGiftTier;e.hostBranch=hostBranch;e.guestBranch=guestBranch;
  if(!storePassport(blobs_,passport,e.passport))return false;
  return save(e);
 }
 bool decision(){if(value_.phase!=TradePhase::Prepared)return value_.phase==TradePhase::Commit||value_.phase==TradePhase::Applied;auto e=value_;e.phase=TradePhase::Commit;return save(e);}
 bool abort(){if(value_.phase!=TradePhase::Prepared)return value_.phase==TradePhase::Aborted;auto e=value_;e.phase=TradePhase::Aborted;return save(e);}
 bool applied(){auto e=value_;e.phase=TradePhase::Applied;return save(e);}
 bool incoming(LinkPassport& p){std::vector<std::uint8_t> bytes;return loadPassport(blobs_,value_.passport,bytes)&&decodePassport(bytes,p);}
};
inline bool applyLinkTrade(State& s,FamilyArchive& archive,ArchiveBatch& scratch,const TradeEscrow& escrow,const LinkPassport& p){
 if(escrow.breeding||!sameId(s.gameUuid,escrow.game)||escrow.phase!=TradePhase::Commit)return false;
 TradeReceipt receipt{};auto prior=archive.tradeReceipt(s.gameUuid,s.archiveHead,escrow.tx,receipt);if(prior==ArchiveStatus::Ok)return receipt.incoming&&receipt.outgoing==escrow.outgoing;if(prior!=ArchiveStatus::Missing)return false;
 unsigned index=0;while(index<s.monsterCount&&s.monsters[index].id!=escrow.outgoing)++index;if(!tradeEligible(s,index))return false;
 auto head=s.archiveHead;auto append=[&](ArchiveRecord record){scratch.count=1;scratch.records[0]=record;ArchiveRef next{};if(archive.appendBatch(s.gameUuid,head,scratch,next)!=ArchiveStatus::Ok)return false;head=next;return true;};
 std::map<EntityId,EntityId> ids;FamilyNode incomingRoot{};EntityId rootId=0;
 for(std::size_t i=0;i<p.nodes.size();++i){auto e=p.nodes[i];const bool root=i+1==p.nodes.size();EntityId local=0;auto found=archive.findOrigin(s.gameUuid,head,e.origin.game,e.origin.birth,local);if(found!=ArchiveStatus::Ok&&found!=ArchiveStatus::Missing)return false;
 if(root&&found==ArchiveStatus::Ok){for(unsigned j=0;j<s.monsterCount;++j)if(s.monsters[j].id==local)return false;}
 if(!root&&found==ArchiveStatus::Ok){ids[e.node.id]=local;continue;}if(s.nextMonsterId==UINT64_MAX)return false;local=s.nextMonsterId++;const auto old=e.node.id;e.node.id=local;e.node.parentA=e.node.parentA?ids.at(e.node.parentA):0;e.node.parentB=e.node.parentB?ids.at(e.node.parentB):0;e.node.partnerId=0;e.node.flags=0;ids[old]=local;ArchiveRecord birth;birth.kind=ArchiveRecordKind::Birth;birth.birth=e.node;if(!append(birth))return false;ArchiveRecord origin;origin.kind=ArchiveRecordKind::Origin;origin.origin={local,e.origin.game,e.origin.birth};if(!append(origin))return false;
 if(root){incomingRoot=e.node;rootId=local;}else{ArchiveRecord cold;cold.kind=ArchiveRecordKind::ColdPet;cold.pet.family=e.node;cold.pet.family.flags=FamilyDeparted|FamilyCold|FamilyHibernating;cold.pet.monsterBytes=sizeof(Monster);if(!append(cold))return false;}}
 ArchiveRecord departed;departed.kind=ArchiveRecordKind::ColdPet;auto& node=departed.pet.family;const auto outgoing=s.monsters[index];const auto lineage=s.lineage[index];node={outgoing.id,lineage.parentA,lineage.parentB,outgoing.partnerId,lineage.generation,outgoing.species,outgoing.sex,outgoing.stage,FamilyDeparted|FamilyCold|FamilyHibernating,{}};std::memcpy(node.nickname,outgoing.nickname,20);departed.pet.monsterBytes=sizeof(Monster);std::memcpy(departed.pet.monster,&outgoing,sizeof(Monster));if(!append(departed))return false;
 // Remove the old resident and append the new monotonically increasing identity.
 const unsigned last=s.monsterCount-1;for(unsigned j=index;j<last;++j){s.monsters[j]=s.monsters[j+1];s.lineage[j]=s.lineage[j+1];s.chapter.residentWorld[j]=s.chapter.residentWorld[j+1];}for(unsigned j=0;j<s.partyCount;++j){if(s.party[j]==index)s.party[j]=last;else if(s.party[j]>index)--s.party[j];}
 s.chapter.residentWorld[last]=s.chapter.region;s.monsters[last]=p.monster;s.monsters[last].id=s.monsters[last].lineageId=rootId;s.monsters[last].partnerId=0;s.lineage[last]={rootId,incomingRoot.parentA,incomingRoot.parentB,incomingRoot.generation};--s.ownedSpecies[outgoing.species];++s.ownedSpecies[p.monster.species];s.catalog[p.monster.species]|=1;
 // Old pair bonds are personal; they do not transfer with the traded monster.
 for(unsigned j=0;j<s.affectionCount;){if(s.affection[j].a==outgoing.id||s.affection[j].b==outgoing.id){for(unsigned k=j;k+1<s.affectionCount;++k)s.affection[k]=s.affection[k+1];s.affection[--s.affectionCount]={};}else ++j;}
 ArchiveRecord done;done.kind=ArchiveRecordKind::Trade;done.trade={escrow.tx,outgoing.id,rootId};if(!append(done))return false;s.archiveHead=head;sealState(s);return validateState(s)&&validateFamilyState(s,archive)==ArchiveStatus::Ok;
}
}
