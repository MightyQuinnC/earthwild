#pragma once
#include "link_trade.hpp"
#include "../core/slime_lineage.hpp"
#include "../core/chapter_two.hpp"
#include "breeding_gifts.hpp"
#include <tuple>
namespace hw {
inline unsigned passportSlimeDepth(const LinkPassport& p){
 if(p.monster.species!=0||breedingDepth(p.monster)<9)return 0;
 return pureSlimeDepth(p.monster.id,[&](EntityId id,FamilyNode& out){auto at=std::lower_bound(p.nodes.begin(),p.nodes.end(),id,[](const PassportNode& a,EntityId b){return a.node.id<b;});if(at==p.nodes.end()||at->node.id!=id)return ArchiveStatus::Missing;out=at->node;return ArchiveStatus::Ok;});
}
inline bool crossRouteSsr(const LinkPassport& a,const LinkPassport& b,unsigned branchA,unsigned branchB){
 return (branchA==1&&branchB==2&&a.monster.species==38&&b.monster.species==56)||(branchA==2&&branchB==1&&a.monster.species==56&&b.monster.species==38);
}
inline SpellPlan linkBreedOptions(const LinkPassport& a,const LinkPassport& b,unsigned branchA=0,unsigned branchB=0){
 auto plan=breedingSpellOptions(a.monster,b.monster,passportSlimeDepth(a),passportSlimeDepth(b));
 if(crossRouteSsr(a,b,branchA,branchB)){plan.childSpecies=58;naturalSpellPlan(58,plan.naturalSpells);plan.inheritedMask=a.monster.spellHistory|b.monster.spellHistory;for(unsigned i=0;i<kSpellCount;++i)if(spellDefinition(i).signature)plan.inheritedMask&=~(1u<<i);plan.needsSelection=__builtin_popcount(plan.inheritedMask)>kInheritedSpellLimit;}
 return plan;
}
inline bool linkBreedEligible(const State& s,unsigned i){
 if(!s.breederUnlocked||!tradeEligible(s,i)||!chapterResidentLocal(s,i)||s.monsters[i].stage!=3||s.monsters[i].level<20||!s.inventory.food)return false;
 bool party=false,backup=false;
 for(unsigned slot=0;slot<s.partyCount;++slot){const auto index=s.party[slot];party|=index==i;const auto& m=s.monsters[index];if(index!=i&&m.hp&&!m.sleeping&&!m.hibernating&&!isEgg(m))backup=true;}
 // A last parent may depart only where its egg can immediately be hatched.
 return party&&(backup||(!s.chapter.region&&atHome(s))||(s.world.inTown&&currentTown(s)==2)||chapterBreedingAvailable(s));
}
inline const char* linkBreedPairReason(const LinkPassport& host,const LinkPassport& guest,unsigned hostBranch=0,unsigned guestBranch=0){
 const auto& a=host.monster;const auto& b=guest.monster;
 if(a.stage!=3||b.stage!=3||a.level<20||b.level<20)return "Both parents must be adults, level 20 or above.";
 if(a.sex==b.sex)return "Choose an adult male and female.";
 using Origin=std::tuple<std::uint64_t,std::uint64_t,EntityId>;
 std::set<Origin> origins;for(const auto& n:host.nodes)origins.emplace(n.origin.game.low,n.origin.game.high,n.origin.birth);
 for(const auto& n:guest.nodes)if(origins.count({n.origin.game.low,n.origin.game.high,n.origin.birth}))return "These parents share ancestry. Choose unrelated families.";
 if(host.nodes.empty()||guest.nodes.empty()||std::max(host.nodes.back().node.generation,guest.nodes.back().node.generation)==UINT64_MAX)return "Family history is unavailable or full.";
 const auto plan=linkBreedOptions(host,guest,hostBranch,guestBranch);
 if((a.species==38&&b.species==56)||(a.species==56&&b.species==38)){if(!crossRouteSsr(host,guest,hostBranch,guestBranch))return "Asterune needs a boy-route Nightsail and girl-route Aurellume through the Link.";}
 if(plan.childSpecies>=kSpeciesCount)return "This pair has no breeding recipe.";
 if(plan.childSpecies==20&&!((a.species==19&&b.species==18)||(a.species==18&&b.species==19)))return "Nythera requires Wishmane + an unrelated Aurorook.";
 return nullptr;
}
inline bool applyLinkBreeding(State& s,FamilyArchive& archive,ArchiveBatch& scratch,const TradeEscrow& escrow,const LinkPassport& peer,PlatformProfile* profile=nullptr){
 if(!escrow.breeding||!sameId(s.gameUuid,escrow.game)||escrow.phase!=TradePhase::Commit)return false;
 TradeReceipt receipt{};const auto prior=archive.tradeReceipt(s.gameUuid,s.archiveHead,escrow.tx,receipt);
 if(prior==ArchiveStatus::Ok)return receipt.incoming&&receipt.outgoing==escrow.outgoing;
 if(prior!=ArchiveStatus::Missing)return false;
 unsigned index=0;while(index<s.monsterCount&&s.monsters[index].id!=escrow.outgoing)++index;
 if(!linkBreedEligible(s,index))return false;
 if(escrow.enhanced&&escrow.giftTier&&((escrow.giftTier==1&&!s.inventory.gifts)||(escrow.giftTier>=2&&(!profile||!profile->rareBondGifts[escrow.giftTier-2]))))return false;
 LinkPassport local;if(!exportPassport(s,archive,index,local))return false;
 const auto& host=escrow.coordinator?local:peer;const auto& guest=escrow.coordinator?peer:local;
 if(linkBreedPairReason(host,guest,escrow.hostBranch,escrow.guestBranch))return false;
 const auto plan=linkBreedOptions(host,guest,escrow.hostBranch,escrow.guestBranch);
 const unsigned localBranch=escrow.coordinator?escrow.hostBranch:escrow.guestBranch;
 if(localBranch&&localBranch!=s.chapter.branch)return false;
 Monster egg{};if(!makeLinkEgg(egg,host.monster,guest.monster,escrow.inherited,escrow.tx.low^(escrow.tx.high*0x9e3779b97f4a7c15ull),escrow.coordinator?0:1,s.wallMinute,escrow.giftTier,escrow.peerGiftTier,escrow.enhanced,passportSlimeDepth(host),passportSlimeDepth(guest),crossRouteSsr(host,guest,escrow.hostBranch,escrow.guestBranch)))return false;
 auto head=s.archiveHead;
 auto append=[&](ArchiveRecord record){scratch.count=1;scratch.records[0]=record;ArchiveRef next{};if(archive.appendBatch(s.gameUuid,head,scratch,next)!=ArchiveStatus::Ok)return false;head=next;return true;};
 std::map<EntityId,EntityId> ids;
 // Import the other parent's complete ancestry as departed, never owned pets.
 for(auto entry:peer.nodes){EntityId id=0;const auto found=archive.findOrigin(s.gameUuid,head,entry.origin.game,entry.origin.birth,id);
  if(found!=ArchiveStatus::Ok&&found!=ArchiveStatus::Missing)return false;
  if(found==ArchiveStatus::Ok){ids[entry.node.id]=id;continue;}
  if(s.nextMonsterId==UINT64_MAX)return false;
  id=s.nextMonsterId++;ids[entry.node.id]=id;entry.node.id=id;entry.node.parentA=entry.node.parentA?ids.at(entry.node.parentA):0;entry.node.parentB=entry.node.parentB?ids.at(entry.node.parentB):0;entry.node.partnerId=0;entry.node.flags=0;
  ArchiveRecord birth{};birth.kind=ArchiveRecordKind::Birth;birth.birth=entry.node;if(!append(birth))return false;
  ArchiveRecord origin{};origin.kind=ArchiveRecordKind::Origin;origin.origin={id,entry.origin.game,entry.origin.birth};if(!append(origin))return false;
  ArchiveRecord cold{};cold.kind=ArchiveRecordKind::ColdPet;cold.pet.family=entry.node;cold.pet.family.flags=FamilyDeparted|FamilyCold|FamilyHibernating;cold.pet.monsterBytes=sizeof(Monster);if(!append(cold))return false;
 }
 const EntityId remoteId=ids.at(peer.monster.id);const auto outgoing=s.monsters[index];const auto lineage=s.lineage[index];
 ArchiveRecord departed{};departed.kind=ArchiveRecordKind::ColdPet;departed.pet.family={outgoing.id,lineage.parentA,lineage.parentB,remoteId,lineage.generation,outgoing.species,outgoing.sex,outgoing.stage,FamilyDeparted|FamilyCold|FamilyHibernating,{}};std::memcpy(departed.pet.family.nickname,outgoing.nickname,20);departed.pet.monsterBytes=sizeof(Monster);auto parent=outgoing;parent.bred=1;parent.partnerId=remoteId;parent.hibernating=1;std::memcpy(departed.pet.monster,&parent,sizeof(parent));if(!append(departed))return false;
 if(s.nextMonsterId==UINT64_MAX)return false;
 egg.id=egg.lineageId=s.nextMonsterId++;const auto st=stats(egg);egg.hp=egg.sleepStartHp=st.hp;egg.mp=egg.sleepStartMp=st.mp;
 const EntityId pa=escrow.coordinator?outgoing.id:remoteId,pb=escrow.coordinator?remoteId:outgoing.id;
 const auto generation=std::max(local.nodes.back().node.generation,peer.nodes.back().node.generation)+1;
 ArchiveRecord birth{};birth.kind=ArchiveRecordKind::Birth;birth.birth={egg.id,pa,pb,0,generation,egg.species,egg.sex,egg.stage,0,{}};std::memcpy(birth.birth.nickname,egg.nickname,20);if(!append(birth))return false;
 ArchiveRecord origin{};origin.kind=ArchiveRecordKind::Origin;origin.origin={egg.id,escrow.tx,escrow.coordinator?1u:2u};if(!append(origin))return false;
 const unsigned last=s.monsterCount-1;
 for(unsigned j=index;j<last;++j){s.monsters[j]=s.monsters[j+1];s.lineage[j]=s.lineage[j+1];s.chapter.residentWorld[j]=s.chapter.residentWorld[j+1];}
 for(unsigned j=0;j<s.partyCount;){if(s.party[j]==index){for(unsigned k=j+1;k<s.partyCount;++k)s.party[k-1]=s.party[k];s.party[--s.partyCount]=0;}else{if(s.party[j]>index)--s.party[j];++j;}}
 s.featuredSlot=0;s.chapter.residentWorld[last]=s.chapter.region;s.chapter.everBred=1;s.monsters[last]=egg;s.lineage[last]={egg.id,pa,pb,generation};--s.ownedSpecies[outgoing.species];++s.ownedSpecies[plan.childSpecies];s.catalog[plan.childSpecies]|=1;--s.inventory.food;if(escrow.enhanced&&escrow.giftTier){if(escrow.giftTier==1)--s.inventory.gifts;else --profile->rareBondGifts[escrow.giftTier-2];}s.pendingRecruitId=egg.id;
 for(unsigned j=0;j<s.affectionCount;){if(s.affection[j].a==outgoing.id||s.affection[j].b==outgoing.id){for(unsigned k=j+1;k<s.affectionCount;++k)s.affection[k]=s.affection[k+1];s.affection[--s.affectionCount]={};}else ++j;}
 ArchiveRecord done{};done.kind=ArchiveRecordKind::Trade;done.trade={escrow.tx,outgoing.id,egg.id};if(!append(done))return false;
 s.archiveHead=head;sealState(s);return validateState(s)&&validateFamilyState(s,archive)==ArchiveStatus::Ok;
}
}
