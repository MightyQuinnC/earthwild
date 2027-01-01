#include "platform_store.hpp"
#include <cstring>
#include <limits>

namespace hw {
namespace {
void put(std::uint8_t* p,std::uint64_t n,unsigned size){for(unsigned i=0;i<size;++i)p[i]=n>>(8*i);}
std::uint64_t get(const std::uint8_t* p,unsigned size){std::uint64_t n=0;for(unsigned i=0;i<size;++i)n|=std::uint64_t(p[i])<<(8*i);return n;}
bool sameGame(hearthwild::GameUuid a,hearthwild::GameUuid b){return a.low==b.low&&a.high==b.high;}
RootIdentity identity(const hearthwild::State& s,std::uint64_t sequence){return {s.gameUuid,sequence,payloadDigest(&s,sizeof(s))};}
bool journalMatches(const hearthwild::State& state,const SaveJournal& journal){
 JournalRootIdentity roots[2]{};const auto count=journal.retainedRoots(roots);
 const auto digest=payloadDigest(&state,sizeof(state));
 for(unsigned i=0;i<count;++i)if(roots[i].sequence==journal.sequence()&&roots[i].payloadDigest==digest)return true;
 return false;
}
struct Marker {hearthwild::GameUuid game{};std::uint64_t nonce=0;bool active=false;};
ReadStatus marker(PlatformStore& store,const char* key,Marker& out){
 std::vector<std::uint8_t> b;const auto status=store.readValue(key,b);if(status!=ReadStatus::Ok)return status;
 if(b.size()!=40||get(b.data(),4)!=0x314d5045||get(b.data()+4,2)!=1||b[6]>1||b[7]||get(b.data()+36,4)!=crc32(b.data(),36))return ReadStatus::Error;
 Marker next{};next.active=b[6];next.game={get(b.data()+8,8),get(b.data()+16,8)};next.nonce=get(b.data()+24,8);
 if(get(b.data()+32,4))return ReadStatus::Error;
 out=next;return ReadStatus::Ok;
}
bool writeMarker(PlatformStore& store,const char* key,hearthwild::GameUuid game,bool active,std::uint64_t nonce=0){
 std::vector<std::uint8_t> bytes(40,0);put(bytes.data(),0x314d5045,4);put(bytes.data()+4,1,2);bytes[6]=active;
 put(bytes.data()+8,game.low,8);put(bytes.data()+16,game.high,8);put(bytes.data()+24,nonce,8);put(bytes.data()+36,crc32(bytes.data(),36),4);
 if(!store.writeValue(key,bytes))return false;
 std::vector<std::uint8_t> verify;
 return store.readValue(key,verify)==ReadStatus::Ok&&verify==bytes;
}
}
PlatformLoad PlayerPlatform::load(const hearthwild::State& state,const SaveJournal& journal,const PlatformProfile& legacy,const void* originalPayload,std::size_t originalSize){
 healthy_=true;recovering_=false;hasStaged_=false;loaded_=false;profile_=legacy;
 auto root=identity(state,journal.sequence());bool matches=journalMatches(state,journal);
 if(originalPayload){if(!hearthwild::checkpointPayloadMatches(originalPayload,originalSize,state)){healthy_=false;recovering_=true;return PlatformLoad::Recovery;}root.payloadDigest=payloadDigest(originalPayload,originalSize);JournalRootIdentity roots[2]{};const auto count=journal.retainedRoots(roots);matches=false;for(unsigned i=0;i<count;++i)matches|=roots[i].sequence==journal.sequence()&&roots[i].payloadDigest==root.payloadDigest;}
 if(!matches){healthy_=false;recovering_=true;return PlatformLoad::Recovery;}
 Marker ready{},initializing{};const auto readyRead=marker(store_,"clock_ready",ready),initRead=marker(store_,"rtc_pending",initializing);
 if(readyRead==ReadStatus::Error||initRead==ReadStatus::Error||(readyRead==ReadStatus::Ok&&(!ready.active||!sameGame(ready.game,state.gameUuid)))||(initRead==ReadStatus::Ok&&initializing.active&&!sameGame(initializing.game,state.gameUuid))){healthy_=false;recovering_=true;return PlatformLoad::Recovery;}
 std::vector<std::uint8_t> bytes;const auto status=sidecar_.load(root,bytes,validatePlatformPayload);
 if(status==SidecarStatus::Loaded){
  PlatformProfile decoded{};
  if(!decodePlatformProfile(bytes.data(),bytes.size(),decoded)||!platformProfileMatchesState(decoded,state)){healthy_=false;recovering_=true;return PlatformLoad::Recovery;}
  profile_=decoded;
  if(initRead==ReadStatus::Ok&&initializing.active){
   // A valid intent can outlive an interrupted RTC write/root commit. The
   // authenticated game/profile remain usable only for an explicit zero-care
   // manual rebase. Never clear an unmatched intent or resume away care here.
   if(!profile_.clockNonce||profile_.clockNonce!=initializing.nonce){recovering_=true;return PlatformLoad::Recovery;}
   if(!writeMarker(store_,"rtc_pending",state.gameUuid,false,profile_.clockNonce)){healthy_=false;recovering_=true;return PlatformLoad::Recovery;}
  }
  if(readyRead==ReadStatus::Missing&&!writeMarker(store_,"clock_ready",state.gameUuid,true)){healthy_=false;recovering_=true;return PlatformLoad::Recovery;}
  loaded_=true;return PlatformLoad::Ready;
 }
 if(status!=SidecarStatus::Missing||readyRead==ReadStatus::Ok){healthy_=false;recovering_=true;return PlatformLoad::Recovery;}
 if(initRead==ReadStatus::Ok&&initializing.active){recovering_=true;return PlatformLoad::Recovery;}
 loaded_=true;return PlatformLoad::Legacy;
}
bool PlayerPlatform::adoptMigrationProfile(const hearthwild::State& state,const PlayerPlatform& source){
 if(this==&source||hasStaged_||loaded_||!healthy_||recovering_||!source.loaded_||!source.healthy_||source.recovering_||!hearthwild::validateState(state)||!platformProfileMatchesState(source.profile_,state))return false;
 // A populated target may contain a newer accepted root. Never replace it with
 // an older source, even if its payload happens to describe the same hero.
 std::vector<std::uint8_t> bytes;
 for(unsigned i=0;i<PairedSidecar::kSlots;++i)if(store_.read(i,bytes)!=ReadStatus::Missing)return false;
 for(const auto* key:{"clock_ready","rtc_pending"})if(store_.readValue(key,bytes)!=ReadStatus::Missing)return false;
 profile_=source.profile_;loaded_=true;return true;
}
bool PlayerPlatform::prepare(hearthwild::State& candidate,const SaveJournal& journal,PlatformProfile desired,std::int64_t raw){
 if(!healthy_||sidecar_.uncertain()||journal.sequence()==std::numeric_limits<std::uint64_t>::max())return false;
 if(!stampPlatformCheckpoint(desired,candidate,raw))return false;
 const auto utc=raw+desired.rawToUtcSecond;
 const auto local=utc+utcOffsetMinutes(desired.timeZone,desired.automaticDst,utc)*60;
 if(local<0)return false;
 candidate.savedWallSecond=local;hearthwild::sealState(candidate);
 std::vector<std::uint8_t> payload;if(!encodePlatformProfile(desired,payload))return false;
 JournalRootIdentity protectedRoots[2]{};const auto count=journal.retainedRoots(protectedRoots);
 const auto next=identity(candidate,journal.sequence()+1);
 const auto status=sidecar_.stage(next,payload.data(),payload.size(),protectedRoots,count,validatePlatformPayload);
 if(status!=SidecarStatus::Loaded){if(sidecar_.uncertain()||status==SidecarStatus::IoError||status==SidecarStatus::Corrupt)healthy_=false;return false;}
 pending_=desired;staged_=next;hasStaged_=true;return true;
}
bool PlayerPlatform::confirm(const hearthwild::State& state,const SaveJournal& journal,bool publishProfile){
 if(!hasStaged_||!journalMatches(state,journal)||!sameRootIdentity(staged_,identity(state,journal.sequence()))){healthy_=false;return false;}
 if(!writeMarker(store_,"clock_ready",state.gameUuid,true)){healthy_=false;return false;}
 Marker initializing{};const auto read=marker(store_,"rtc_pending",initializing);
 if(read==ReadStatus::Error){healthy_=false;return false;}
 if(read==ReadStatus::Ok&&initializing.active){
  if(!sameGame(initializing.game,state.gameUuid)||pending_.clockNonce!=initializing.nonce||!writeMarker(store_,"rtc_pending",state.gameUuid,false,pending_.clockNonce)){healthy_=false;return false;}
 }
 if(publishProfile)profile_=pending_;
 hasStaged_=false;recovering_=false;loaded_=true;return true;
}
bool PlayerPlatform::beginRtcInitialization(hearthwild::GameUuid game,std::uint64_t nonce){
 if(!healthy_||!nonce)return false;
 if(!writeMarker(store_,"rtc_pending",game,true,nonce)){healthy_=false;return false;}
 recovering_=true;return true;
}
}
