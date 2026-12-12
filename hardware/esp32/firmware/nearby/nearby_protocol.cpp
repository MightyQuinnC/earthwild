#include "nearby_protocol.hpp"
#include <cstring>

namespace hearthwild_nearby {
// Human-readable UUID: 59f18463-c7b2-4b1a-8db0-dcd7e510a6ce.
const std::uint8_t kServiceUuid[16] = {
  0xce,0xa6,0x10,0xe5,0xd7,0xdc,0xb0,0x8d,
  0x1a,0x4b,0xb2,0xc7,0x63,0x84,0xf1,0x59
};
namespace {
bool valid(const Packet& p) {
  return p.token && p.species < kSpeciesCount && p.stage >= 1 && p.stage <= 3;
}
}
bool encode(const Packet& p, std::uint8_t* out, std::size_t capacity) {
  if (!out || capacity < kAdvertisementBytes || !valid(p)) return false;
  out[0]=2; out[1]=0x01; out[2]=0x06; // LE-only, generally discoverable.
  out[3]=24; out[4]=0x21;            // Service Data, 128-bit UUID.
  std::memcpy(out+5,kServiceUuid,16);
  out[21]=kProtocolVersion; out[22]=p.species; out[23]=p.stage;
  for (unsigned i=0;i<4;++i) out[24+i]=static_cast<std::uint8_t>(p.token>>(8*i));
  return true;
}
bool parse(const std::uint8_t* data, std::size_t length, Packet& out) {
  if (!data || !length || length > 31) return false;
  Packet candidate{};
  bool found=false;
  for (std::size_t at=0;at<length;) {
    const unsigned field=data[at];
    if (!field) {
      for (std::size_t i=at;i<length;++i) if (data[i]) return false;
      break;
    }
    if (field < 1 || field > length-at-1) return false;
    const auto type=data[at+1];
    const auto* bytes=data+at+2;
    const unsigned payload=field-1;
    if (type==0x21 && payload>=16 && std::memcmp(bytes,kServiceUuid,16)==0) {
      if (found || payload!=23 || bytes[16]!=kProtocolVersion) return false;
      candidate.species=bytes[17]; candidate.stage=bytes[18];
      for (unsigned i=0;i<4;++i) candidate.token|=std::uint32_t(bytes[19+i])<<(8*i);
      if (!valid(candidate)) return false;
      found=true;
    }
    at+=field+1;
  }
  if (!found) return false;
  out=candidate;
  return true;
}
void Tracker::init(std::uint32_t own) {
  *this=Tracker{};
  ownToken_=own;
}
void Tracker::setEnabled(bool enabled) {
  enabled_=enabled;
  if (!enabled) {
    queueCount_=0;
    for (auto& p:peers_) { p.pending=0; p.sightings=0; }
  }
}
bool Tracker::observe(const Packet& packet, std::uint64_t now) {
  if (!enabled_ || !valid(packet) || packet.token==ownToken_) return false;
  Peer* peer=nullptr;
  for (auto& p:peers_) if (p.token==packet.token) { peer=&p; break; }
  if (!peer) {
    for (auto& p:peers_) {
      if (!p.token) { peer=&p; break; }
      // Preserve a recent greeting's cooldown even under ninth-peer churn.
      if (!p.pending && (!p.greeted || (now>=p.lastGreeting && now-p.lastGreeting>=kGreetingCooldownMs)) &&
          (!peer || p.lastSeen<peer->lastSeen)) peer=&p;
    }
    if (!peer) return false;
    *peer=Peer{}; peer->token=packet.token;
  }
  if (now<peer->lastSeen) return false;
  const bool changed=peer->species!=packet.species || peer->stage!=packet.stage;
  if (!peer->sightings || changed || now-peer->lastSeen>kSightingWindowMs) {
    peer->sightings=1; peer->lastDistinct=now;
  } else if (now-peer->lastDistinct>=kSightingSeparationMs) {
    peer->sightings=2; peer->lastDistinct=now;
  }
  peer->lastSeen=now; peer->species=packet.species; peer->stage=packet.stage;
  if (peer->sightings<2 || peer->pending || queueCount_==kPeerCapacity) return false;
  if (peer->greeted && now-peer->lastGreeting<kGreetingCooldownMs) return false;
  if (greetedAny_ && (now<lastGlobal_ || now-lastGlobal_<kGlobalGreetingSpacingMs)) return false;
  queue_[queueCount_++]={packet,now};
  peer->pending=1; peer->greeted=1; peer->lastGreeting=now; peer->sightings=0;
  lastGlobal_=now; greetedAny_=true;
  return true;
}
bool Tracker::poll(Greeting& out, std::uint64_t now) {
  while (enabled_ && queueCount_) {
    const auto next=queue_[0];
    for (unsigned i=1;i<queueCount_;++i) queue_[i-1]=queue_[i];
    --queueCount_;
    for (auto& p:peers_) if (p.token==next.packet.token) p.pending=0;
    if (now<next.created || now-next.created>kPendingLifetimeMs) continue;
    out={next.packet.species,next.packet.stage};
    return true;
  }
  return false;
}
} // namespace hearthwild_nearby
