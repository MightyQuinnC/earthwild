#pragma once
#include <cstddef>
#include <cstdint>

namespace hearthwild_nearby {
constexpr std::uint8_t kProtocolVersion = 1;
constexpr std::uint8_t kSpeciesCount = 22;
constexpr std::size_t kAdvertisementBytes = 28;
constexpr unsigned kPeerCapacity = 8;
constexpr std::uint64_t kGreetingCooldownMs = 60000;
constexpr std::uint64_t kGlobalGreetingSpacingMs = 8000;
constexpr std::uint64_t kSightingSeparationMs = 750;
constexpr std::uint64_t kSightingWindowMs = 35000;
constexpr std::uint64_t kPendingLifetimeMs = 60000;
// Custom 128-bit UUID in Bluetooth wire (little-endian) byte order.
extern const std::uint8_t kServiceUuid[16];

struct Packet { std::uint32_t token; std::uint8_t species, stage; };
struct Greeting { std::uint8_t species, stage; };
bool encode(const Packet&, std::uint8_t* output, std::size_t capacity);
bool parse(const std::uint8_t* advertisement, std::size_t length, Packet& output);

// Fixed RAM-only cosmetic tracker. No game State, rewards, names, or player IDs.
class Tracker {
 public:
  void init(std::uint32_t ownToken);
  void setEnabled(bool enabled);
  bool observe(const Packet&, std::uint64_t nowMs);
  bool poll(Greeting&, std::uint64_t nowMs);
 private:
  struct Peer {
    std::uint32_t token;
    std::uint64_t lastSeen, lastDistinct, lastGreeting;
    std::uint8_t species, stage, sightings, greeted, pending;
  };
  struct Pending { Packet packet; std::uint64_t created; };
  Peer peers_[kPeerCapacity]{};
  Pending queue_[kPeerCapacity]{};
  std::uint32_t ownToken_ = 0;
  std::uint64_t lastGlobal_ = 0;
  std::uint8_t queueCount_ = 0;
  bool enabled_ = false, greetedAny_ = false;
};
} // namespace hearthwild_nearby
