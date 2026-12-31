"""Real manager commit/event handlers must reject events for forgotten targets."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];source=(root/'runtime/network.cpp').read_text()
def take(name):
 a=source.index(name);b=source.index('{',a);depth=1;c=b+1
 while depth:depth+=(source[c]=='{')-(source[c]=='}');c+=1
 return source[a:c]
assert 'if(changed)commitSavedWifiBook(candidate);' in source
code=r'''
#include "network.hpp"
#include "wifi_profiles.hpp"
#include "wifi_retry.hpp"
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
namespace hw {
#define portENTER_CRITICAL(...) ((void)0)
#define portEXIT_CRITICAL(...) ((void)0)
constexpr int ESP_OK=0,WIFI_EVENT=1,IP_EVENT=2,WIFI_EVENT_SCAN_DONE=3,IP_EVENT_STA_GOT_IP=4,WIFI_EVENT_STA_CONNECTED=5,IP_EVENT_STA_LOST_IP=6,WIFI_EVENT_STA_DISCONNECTED=7,WIFI_AUTH_OPEN=0,WIFI_REASON_ASSOC_LEAVE=8;
using esp_event_base_t=int;
struct wifi_ap_record_t{std::uint8_t ssid[33]{};std::int8_t rssi=0;unsigned authmode=0;};
struct wifi_event_sta_connected_t{std::uint8_t ssid[32]{},ssid_len=0;};
struct wifi_event_sta_disconnected_t{std::uint8_t ssid[32]{},ssid_len=0,reason=15;};
NetworkStatus status{};WifiBook savedWifi;WifiPowerPolicy wifiPower;WifiRetry retry;WifiScan scanStatus{};
std::uint32_t savedRevision=0;char forcedSsid[33]{};bool worker=true;
std::atomic<bool> radioReady{true},joinFailed{false},scanning{false};std::atomic<unsigned> disconnectReason{0},pendingWifiEvent{0},eventStackMinimum{~0u};
unsigned disconnects=0;
int esp_wifi_disconnect(){++disconnects;return ESP_OK;}
int esp_wifi_scan_get_ap_records(std::uint16_t*,wifi_ap_record_t*){return -1;}
unsigned uxTaskGetStackHighWaterMark(void*){return 3000;}
std::int64_t esp_timer_get_time(){return 1000000;}
void wifiDetail(const char* value){std::snprintf(status.wifiDetail,sizeof(status.wifiDetail),"%s",value);}
const char* joinFailure(){return "Login failed.";}
struct Backend{std::vector<std::uint8_t> slots[2];bool fail=false;bool read(unsigned i,std::vector<std::uint8_t>& out){out=slots[i];return !out.empty();}bool write(unsigned i,const std::vector<std::uint8_t>& bytes){assert(worker);slots[i]=bytes;return true;}bool commit(){assert(worker);return !fail;}}backend;
WifiJournal<Backend> wifiJournal(backend);
'''+take('bool wifiEventTargetLocked(')+'\n'+take('void event(')+'\n'+take('bool commitSavedWifiBook(')+r'''
wifi_event_sta_connected_t connected(const char* ssid){wifi_event_sta_connected_t e{};e.ssid_len=std::strlen(ssid);std::memcpy(e.ssid,ssid,e.ssid_len);return e;}
wifi_event_sta_disconnected_t disconnected(const char* ssid){wifi_event_sta_disconnected_t e{};e.ssid_len=std::strlen(ssid);std::memcpy(e.ssid,ssid,e.ssid_len);return e;}
void target(const char* ssid){std::strcpy(status.ssid,ssid);status.configured=true;status.connected=true;status.connecting=false;status.signal=-40;wifiDetail("Connected. Password saved.");retry.connected();disconnectReason=0;joinFailed=false;}
int exercise(){
 wifiPower.enable(true);assert(savedWifi.save("First","synthetic-first",false,true));target("First");std::strcpy(forcedSsid,"First");wifiDetail("Login failed.");disconnectReason=15;joinFailed=true;
 auto candidate=savedWifi;assert(candidate.forget("First")&&commitSavedWifiBook(candidate));assert(!savedWifi.count&&!status.configured&&!status.connected&&!status.connecting&&!status.ssid[0]&&!forcedSsid[0]&&status.signal==-127&&!disconnectReason&&!joinFailed&&disconnects==1&&std::strstr(status.wifiDetail,"Add a network"));
 const auto clear=status;const auto revision=savedRevision;auto oldJoined=connected("First");auto oldLeft=disconnected("First");
 event(nullptr,WIFI_EVENT,WIFI_EVENT_STA_CONNECTED,&oldJoined);event(nullptr,IP_EVENT,IP_EVENT_STA_GOT_IP,nullptr);event(nullptr,IP_EVENT,IP_EVENT_STA_LOST_IP,nullptr);event(nullptr,WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&oldLeft);assert(!std::memcmp(&status,&clear,sizeof(status))&&savedRevision==revision&&!joinFailed&&!disconnectReason&&!retry.inFlight);
 // Removing the current target preserves the other saved profile and its key.
 candidate=savedWifi;assert(candidate.save("First","synthetic-first",false,true)&&candidate.save("Second","synthetic-second",false,false)&&commitSavedWifiBook(candidate));target("First");candidate=savedWifi;assert(candidate.forget("First")&&commitSavedWifiBook(candidate));assert(savedWifi.count==1&&!std::strcmp(savedWifi.rows[0].ssid,"Second")&&!std::strcmp(savedWifi.rows[0].password,"synthetic-second")&&status.configured&&!status.connected&&!status.ssid[0]);event(nullptr,IP_EVENT,IP_EVENT_STA_GOT_IP,nullptr);assert(!status.connected);
 // Late station events from the removed AP cannot interrupt the new target.
 target("Second");const auto second=status;event(nullptr,WIFI_EVENT,WIFI_EVENT_STA_CONNECTED,&oldJoined);event(nullptr,WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,&oldLeft);assert(!std::memcmp(&status,&second,sizeof(status))&&!joinFailed);
 auto newJoined=connected("Second");status.connected=false;status.connecting=true;wifiDetail("Connecting saved network...");event(nullptr,IP_EVENT,IP_EVENT_STA_LOST_IP,nullptr);assert(!joinFailed&&std::strstr(status.wifiDetail,"Connecting saved"));event(nullptr,WIFI_EVENT,WIFI_EVENT_STA_CONNECTED,&newJoined);assert(retry.inFlight&&std::strstr(status.wifiDetail,"Waiting for IP"));event(nullptr,IP_EVENT,IP_EVENT_STA_GOT_IP,nullptr);assert(status.connected&&!retry.inFlight&&std::strstr(status.wifiDetail,"Connected"));event(nullptr,IP_EVENT,IP_EVENT_STA_LOST_IP,nullptr);assert(!status.connected&&joinFailed&&std::strstr(status.wifiDetail,"Reconnecting"));
 // Forgetting another saved network leaves an active target untouched.
 candidate=savedWifi;assert(candidate.save("Third","synthetic-third",false,false)&&commitSavedWifiBook(candidate));target("Second");const auto live=status;const auto before=disconnects;candidate=savedWifi;assert(candidate.forget("Third")&&commitSavedWifiBook(candidate));assert(!std::memcmp(&status,&live,sizeof(status))&&disconnects==before);
 // A failed forget commit must leave the current target and credentials usable.
 const auto book=encodeWifiBook(savedWifi,1);backend.fail=true;candidate=savedWifi;assert(candidate.forget("Second")&&!commitSavedWifiBook(candidate));assert(encodeWifiBook(savedWifi,1)==book&&status.connected&&!std::strcmp(status.ssid,"Second")&&disconnects==before);backend.fail=false;
 wifiPower.enable(false);const auto off=status;event(nullptr,IP_EVENT,IP_EVENT_STA_GOT_IP,nullptr);event(nullptr,WIFI_EVENT,WIFI_EVENT_STA_CONNECTED,&newJoined);assert(!std::memcmp(&status,&off,sizeof(status)));
 puts("PASS real Wi-Fi manager/event removal: last/current clears target and stale errors, late IP/STA rejected without saved target, old-SSID events cannot clobber new profile, remaining/new connections work, unrelated forget and failed commit preserve active profile");return 0;
}
}
int main(){return hw::exercise();}
'''
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'events.cpp').write_text(code)
 subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined','-I'+str(root/'runtime'),str(p/'events.cpp'),'-o',str(p/'events')],check=True)
 subprocess.run([str(p/'events')],check=True)
