#pragma once
#include "paired_sidecar.hpp"
#include "platform_clock.hpp"
#include <atomic>

namespace hw {
class PlatformStore : public RecordStore {
public:
  virtual ReadStatus readValue(const char* key,std::vector<std::uint8_t>&)=0;
  virtual bool writeValue(const char* key,const std::vector<std::uint8_t>&)=0;
};
enum class PlatformLoad { Ready,Legacy,Recovery };
class PlayerPlatform {
public:
  explicit PlayerPlatform(PlatformStore& store):store_(store),sidecar_(store){}
  PlatformLoad load(const hearthwild::State&,const SaveJournal&,const PlatformProfile& legacy,const void* originalPayload=nullptr,std::size_t originalSize=0);
  // Bootstrap an EMPTY, separate profile bank from a successfully authenticated
  // old bank. Does not write, stamp time or publish a root. Caller then uses
  // prepare -> new journal save -> confirm; old bank remains rollback-readable.
  bool adoptMigrationProfile(const hearthwild::State&,const PlayerPlatform& verifiedSource);
  // Synchronize candidate care before this call. State timestamp/head/seal are
  // finalized before SHA identity and sidecar staging. No live profile publish.
  bool prepare(hearthwild::State& candidate,const SaveJournal&,
               PlatformProfile desired,std::int64_t rawSecond);
  bool confirm(const hearthwild::State&,const SaveJournal&,bool publishProfile=true);
  bool beginRtcInitialization(hearthwild::GameUuid,std::uint64_t nonce);
  PlatformProfile& profile(){return profile_;}
  const PlatformProfile& profile()const{return profile_;}
  bool healthy()const{return healthy_;}
  bool recovering()const{return recovering_;}
private:
  PlatformStore& store_;
  PairedSidecar sidecar_;
  PlatformProfile profile_{},pending_{};
  RootIdentity staged_{};
  std::atomic<bool> healthy_{true},recovering_{false};
  bool hasStaged_=false,loaded_=false;
};
}
