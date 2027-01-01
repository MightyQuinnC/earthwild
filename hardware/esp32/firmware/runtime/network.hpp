#pragma once
#include <cstdint>
namespace hw {
enum class UpdateStage : std::uint8_t { Unconfigured, Idle, Checking, Current, Available, Downloading, Ready, Failed };
struct NetworkStatus {
  bool connected, configured, radioActive;
  bool wifiEnabled=false,connecting=false;std::int8_t signal=-127;
  bool artworkRepairing=false;unsigned artworkPercent=0;char artworkDetail[96]{};
  UpdateStage update;
  unsigned percent;
  char ssid[33], version[32], detail[96];
  char wifiDetail[96]{};
};
struct WifiScanRow { char ssid[33]{}; int8_t signal=0; bool secured=false; };
struct WifiScan { WifiScanRow rows[12]{}; uint32_t revision=0; uint8_t count=0; bool scanning=false, failed=false; };
struct WifiSavedRow {char ssid[33]{};bool preferred=false,hidden=false,secured=false;};
struct WifiSavedNetworks {WifiSavedRow rows[6]{};std::uint32_t revision=0;std::uint8_t count=0;};
WifiSavedNetworks network_saved_networks();
bool network_set_enabled(bool);
void network_observe_power(bool);
bool network_connect_saved(unsigned);
bool network_forget_saved(unsigned);
bool network_prefer_saved(unsigned);
bool network_save_network(const char*,const char*,bool hidden,bool preferred=true);
bool network_scan();
WifiScan network_scan_status();
// UI calls are nonblocking. One worker owns network/download operations.
bool network_init();
class StepInbox;
void network_bind_motion_steps(StepInbox&);
bool network_update_active();
std::uint64_t network_update_motion_cutoff();
bool network_connect(const char* ssid,const char* password);
bool network_reconnect();
#if defined(HW_USB_DIAGNOSTICS) && HW_USB_DIAGNOSTICS
struct WifiProbeStatus {std::uint32_t id=0;bool pending=false,finished=false,connected=false;unsigned disconnectReason=0;};
bool network_probe_credentials(const char* ssid,const char* password,bool hidden=false);
WifiProbeStatus network_probe_status();
struct WifiApStatus {
 bool visible=false;
 std::uint8_t matchCount=0,channel=0,authmode=0,pairwise=0,group=0;
 std::int8_t rssi=-127;
};
WifiApStatus network_saved_ap_status(unsigned savedIndex);
// AP indices refer to the last scan; no address or credential leaves the manager.
bool network_probe_saved_ap(unsigned savedIndex,unsigned apIndex);
struct WifiLegacyStatus {
 bool exists=false,sameSavedSsid=false,validFormat=false,equalsSavedSecret=false;
 bool verified=false,adoptionPending=false,adopted=false;
 std::uint32_t eventStackMinimum=0;
};
// Metadata only. The retained SDK credential is never returned to callers.
WifiLegacyStatus network_legacy_status();
bool network_probe_legacy_credentials();
bool network_adopt_verified_legacy();
#endif
void network_set_idle(bool idle);
void network_tick(std::uint64_t localMinute,unsigned bedMinute,unsigned wakeMinute,bool displayAsleep,bool externalPower=false,bool safeToUpdate=true,bool overnightRest=false);
NetworkStatus network_status();
bool network_sd_selected();
bool network_storage_allowed(bool sd);
bool network_select_sd(bool sd);
bool network_check_update(bool automatic=false);
bool network_install_update(bool automatic=false);
// Only the game task may call after flushing its latest save successfully.
bool network_activate_update();
bool network_prepare_deep_sleep();
// Bootstrap artwork download uses saved Wi-Fi and never changes game saves.
bool network_prepare_graphics(bool automatic=false);
// Opportunistic card repair: only already-enabled, connected Wi-Fi; never pauses play.
bool network_repair_graphics();
constexpr std::uint32_t kReleaseBuild=138;
}
