#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
namespace hw_link {
enum class Phase:std::uint8_t {Off,Searching,Connecting,Pairing,Connected,Disconnected,Failed};
struct Peer{std::uint32_t token=0;std::uint8_t species=0,stage=0;};
struct Status{Phase phase=Phase::Off;std::uint32_t revision=0,token=0,peer=0,code=0;bool central=false,encrypted=false;char detail[80]{};};
constexpr std::size_t kMaxMessage=1024*1024;
bool start(bool host,unsigned code);void stop();bool active();Status status();unsigned peers(Peer* out,unsigned capacity);
bool select(std::uint32_t token);bool confirm(bool yes);bool send(const std::vector<std::uint8_t>&);bool receive(std::vector<std::uint8_t>&);bool idle();
// Only the existing NimBLE host thread calls these lifecycle hooks.
void host_init(void(*post)());void host_synced();void host_tick(std::uint8_t addressType,std::uint32_t token,std::uint8_t species,std::uint8_t stage);void host_stop();
}
