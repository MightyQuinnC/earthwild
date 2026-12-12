#pragma once
#include <cstdint>
namespace hw {
enum class UpdateStage : std::uint8_t { Unconfigured, Idle, Checking, Current, Available, Downloading, Ready, Failed };
struct NetworkStatus {
  bool connected, configured;
  UpdateStage update;
  unsigned percent;
  char ssid[33], version[32], detail[96];
};
// UI calls are nonblocking. One worker owns network/download operations.
bool network_init();
bool network_connect(const char* ssid,const char* password);
NetworkStatus network_status();
bool network_check_update();
bool network_install_update();
// Only the game task may call after flushing its latest save successfully.
bool network_activate_update();
constexpr std::uint32_t kReleaseBuild=12;
}
