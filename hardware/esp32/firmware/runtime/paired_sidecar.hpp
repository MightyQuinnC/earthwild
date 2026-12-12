#pragma once
#include "save_journal.hpp"
#include "family_archive.hpp"

namespace hw {
// Runtime-only settings/clock metadata is committed BEFORE its matching game
// root. This identity includes SHA-256 of the complete State payload; a transport
// CRC over an embedded State CRC has a fixed residue and is not an identity.
struct RootIdentity {
  hearthwild::GameUuid game{};
  std::uint64_t sequence=0;
  PayloadDigest payloadDigest{};
};
bool sameRootIdentity(const RootIdentity&,const RootIdentity&);
enum class SidecarStatus { Loaded, Missing, Corrupt, IoError, Invalid, Conflict, NoSlot };
class PairedSidecar {
public:
  static constexpr unsigned kSlots=3;
  static constexpr std::size_t kMaxPayload=2048;
  explicit PairedSidecar(RecordStore& store):store_(store){}
  SidecarStatus load(const RootIdentity&,std::vector<std::uint8_t>& payload,
                     PayloadValidator validate=nullptr);
  // Protect BOTH retained game-root identities, including the older fallback.
  // Caller publishes the game journal only after this returns Loaded, then
  // commits its activation marker. A staged sidecar is never itself a game root.
  // An orphan of the same next identity may be replaced for profile-only retries.
  SidecarStatus stage(const RootIdentity& next,const void* payload,std::size_t size,
                      const JournalRootIdentity* retained,unsigned retainedCount,
                      PayloadValidator validate=nullptr);
  // A write or verification failure may have committed. Do not continue writes
  // in this instance; reboot and resolve the accepted root first.
  bool uncertain() const { return uncertain_; }
private:
  RecordStore& store_;
  bool uncertain_=false;
};
} // namespace hw
