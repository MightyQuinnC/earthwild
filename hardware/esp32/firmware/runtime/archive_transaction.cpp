#include "archive_transaction.hpp"
#include "../core/chapter_two.hpp"

namespace hw {
namespace {
using namespace hearthwild;
bool sameUuid(GameUuid a,GameUuid b) {return a.low==b.low&&a.high==b.high;}
bool sameHead(ArchiveRef a,ArchiveRef b) {return a.sequence==b.sequence&&a.checksum==b.checksum&&a.reserved==b.reserved;}
bool sameFamily(const State& a,const State& b) {
  if(!sameUuid(a.gameUuid,b.gameUuid)||!sameHead(a.archiveHead,b.archiveHead)||a.nextMonsterId!=b.nextMonsterId||a.monsterCount!=b.monsterCount||a.lineageCount!=b.lineageCount) return false;
  for(unsigned i=0;i<kSpeciesCount;++i) if(a.ownedSpecies[i]!=b.ownedSpecies[i]) return false;
  for(unsigned i=0;i<a.monsterCount;++i) {
    const auto& x=a.monsters[i];const auto& y=b.monsters[i];
    if(x.id!=y.id||x.lineageId!=y.lineageId||x.partnerId!=y.partnerId||x.species!=y.species||x.sex!=y.sex||x.bred!=y.bred) return false;
    const auto& p=a.lineage[i];const auto& q=b.lineage[i];
    if(p.id!=q.id||p.parentA!=q.parentA||p.parentB!=q.parentB||p.generation!=q.generation) return false;
  }
  return true;
}
}
hearthwild::ArchiveStatus stageInitialFamily(hearthwild::State& candidate,
  hearthwild::FamilyArchive& archive,hearthwild::ArchiveBatch& scratch) {
  using namespace hearthwild;
  if(candidate.archiveHead.sequence||candidate.archiveHead.checksum||candidate.archiveHead.reserved)
    return ArchiveStatus::Corrupt;
  ArchiveRef head{};std::uint32_t cursor=0;bool done=false;
  while(!done) {
    const auto prior=cursor;
    auto status=initialArchiveBatch(candidate,cursor,scratch,done);
    if(status!=ArchiveStatus::Ok) return status;
    if(!done&&cursor<=prior) return ArchiveStatus::Corrupt;
    if(scratch.count) {
      ArchiveRef next{};status=archive.appendBatch(candidate.gameUuid,head,scratch,next);
      if(status!=ArchiveStatus::Ok) return status;
      head=next;
    }
  }
  if(!head.sequence) return ArchiveStatus::Corrupt;
  candidate.archiveHead=head;sealState(candidate);
  const auto checked=validateFamilyState(candidate,archive);
  if(checked!=ArchiveStatus::Ok) {candidate.archiveHead={};sealState(candidate);}
  return checked;
}
hearthwild::ArchiveStatus stageFamilyDelta(const hearthwild::State& before,
  hearthwild::State& candidate,hearthwild::FamilyArchive& archive,
  hearthwild::ArchiveBatch& scratch,bool& appended) {
  using namespace hearthwild;
  appended=false;
  if(!sameUuid(before.gameUuid,candidate.gameUuid)||!sameHead(before.archiveHead,candidate.archiveHead)||!before.archiveHead.sequence)
    return ArchiveStatus::Corrupt;
  auto head=before.archiveHead;std::uint32_t cursor=0;bool done=false;
  while(!done) {
    const auto prior=cursor;
    auto status=archiveDeltaBatch(before,candidate,cursor,scratch,done);
    if(status!=ArchiveStatus::Ok) return status;
    if(!done&&cursor<=prior) return ArchiveStatus::Corrupt;
    if(scratch.count) {
      ArchiveRef next{};status=archive.appendBatch(candidate.gameUuid,head,scratch,next);
      if(status!=ArchiveStatus::Ok) return status;
      head=next;appended=true;
    }
  }
  const bool genealogyChanged=appended||!sameFamily(before,candidate);
  candidate.archiveHead=head;sealState(candidate);
  if(!validateState(candidate)) {candidate.archiveHead=before.archiveHead;sealState(candidate);return ArchiveStatus::Corrupt;}
  if(genealogyChanged) {
    const auto checked=validateFamilyState(candidate,archive);
    if(checked!=ArchiveStatus::Ok) {candidate.archiveHead=before.archiveHead;sealState(candidate);return checked;}
  }
  return ArchiveStatus::Ok;
}
hearthwild::ArchiveStatus verifyFamilyHead(const hearthwild::State& state,
  hearthwild::FamilyArchive& archive,hearthwild::ArchiveBatch& scratch) {
  (void)scratch;
  return hearthwild::validateFamilyState(state,archive);
}
hearthwild::ArchiveStatus listColdFamily(const hearthwild::State& state,
  hearthwild::FamilyArchive& archive,hearthwild::EntityId after,
  hearthwild::FamilyNode* rows,std::uint8_t capacity,std::uint8_t& count,bool& more,bool includeAllBases) {
  using namespace hearthwild;
  count=0;more=false;
  if(!rows||!capacity) return ArchiveStatus::Corrupt;
  FamilyNode page[4]{};auto cursor=after;bool pending=true;
  while(pending) {
    std::uint8_t size=0;
    const auto status=archive.listPets(state.gameUuid,state.archiveHead,cursor,page,4,size,pending);
    if(status!=ArchiveStatus::Ok) {count=0;more=false;return status;}
    if(pending&&!size) {count=0;return ArchiveStatus::Corrupt;}
    for(unsigned i=0;i<size;++i) {
      if(page[i].id<=cursor) {count=0;more=false;return ArchiveStatus::Corrupt;}
      cursor=page[i].id;
      bool resident=false;
      for(unsigned j=0;j<state.monsterCount;++j) resident=resident||state.monsters[j].id==page[i].id;
      if(resident||(page[i].flags&FamilyDeparted)||!(page[i].flags&FamilyCold)) continue;
      if(!includeAllBases&&((page[i].flags>>4)&3)!=state.chapter.region&&!(state.chapter.stableInstalled&(1u<<state.chapter.branch)))continue;
      if(count==capacity) {more=true;return ArchiveStatus::Ok;}
      rows[count++]=page[i];
    }
  }
  return ArchiveStatus::Ok;
}
}
