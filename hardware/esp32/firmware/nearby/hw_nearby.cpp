#include "hw_nearby.h"
#include "sdkconfig.h"
#include "link_ble.hpp"

#if defined(CONFIG_HW_NEARBY_BLE) && CONFIG_HW_NEARBY_BLE
#include "nearby_protocol.hpp"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <atomic>
extern "C" {
#include "nimble/nimble_port.h"
#include "host/ble_hs.h"
#include "host/ble_gap.h"
#include "host/ble_hs_id.h"
}

namespace {
constexpr auto kTag="hw_nearby";
constexpr std::uint32_t kScanDurationMs=5000, kScanPeriodMs=30000;
portMUX_TYPE mutex=portMUX_INITIALIZER_UNLOCKED;
hearthwild_nearby::Tracker tracker;
hearthwild_nearby::Packet localPet{};
std::atomic<bool> initialized{false},desiredEnabled{false},synchronized{false},petDirty{true},closing{false};
bool hostStopped=false,calloutReady=false;
std::atomic<unsigned> controlPosters{0};
SemaphoreHandle_t hostExited=nullptr;
TaskHandle_t managerTaskHandle=nullptr;
std::uint8_t ownAddressType=BLE_OWN_ADDR_RANDOM;
ble_npl_event controlEvent;
ble_npl_callout cycle;
TaskHandle_t hostTaskHandle=nullptr;

std::uint64_t nowMs() { return static_cast<std::uint64_t>(esp_timer_get_time()/1000); }
bool wanted() {
  portENTER_CRITICAL(&mutex);
  const bool yes=initialized && desiredEnabled && !closing;
  portEXIT_CRITICAL(&mutex);
  return yes;
}
void postControl() {
  if(!initialized||closing)return;
  ++controlPosters;
  if(initialized&&!closing)ble_npl_eventq_put(nimble_port_get_dflt_eventq(),&controlEvent);
  --controlPosters;
}
int onGap(ble_gap_event* event,void*) {
  if (event->type==BLE_GAP_EVENT_DISC && wanted()) {
    hearthwild_nearby::Packet packet{};
    if (hearthwild_nearby::parse(event->disc.data,event->disc.length_data,packet)) {
      const auto now=nowMs();
      portENTER_CRITICAL(&mutex);
      tracker.observe(packet,now);
      portEXIT_CRITICAL(&mutex);
    }
  }
  return 0;
}
void advertiseIfNeeded() {
  hearthwild_nearby::Packet packet;
  portENTER_CRITICAL(&mutex);
  packet=localPet;
  const bool dirty=petDirty;
  petDirty=false;
  portEXIT_CRITICAL(&mutex);
  if (ble_gap_adv_active() && !dirty) return;
  if (ble_gap_adv_active()) ble_gap_adv_stop();
  std::uint8_t bytes[hearthwild_nearby::kAdvertisementBytes];
  if (!hearthwild_nearby::encode(packet,bytes,sizeof(bytes))) return;
  int rc=ble_gap_adv_set_data(bytes,sizeof(bytes));
  if (!rc) {
    ble_gap_adv_params params{};
    params.conn_mode=BLE_GAP_CONN_MODE_NON;
    params.disc_mode=BLE_GAP_DISC_MODE_GEN;
    params.itvl_min=1200; // 750 ms, in 0.625 ms units.
    params.itvl_max=1600; // 1000 ms.
    rc=ble_gap_adv_start(ownAddressType,nullptr,BLE_HS_FOREVER,&params,onGap,nullptr);
  }
  if (rc) {
    portENTER_CRITICAL(&mutex);
    petDirty=true;
    portEXIT_CRITICAL(&mutex);
    ESP_LOGW(kTag,"Advertising unavailable (NimBLE %d); retry next cycle",rc);
  }
}
void scanCycle(ble_npl_event*) {
  if (!synchronized || !wanted()) return;
  if(hw_link::active()){hearthwild_nearby::Packet packet;portENTER_CRITICAL(&mutex);packet=localPet;portEXIT_CRITICAL(&mutex);hw_link::host_tick(ownAddressType,packet.token,packet.species,packet.stage);ble_npl_callout_reset(&cycle,ble_npl_time_ms_to_ticks32(20));return;}
  advertiseIfNeeded();
  if (!ble_gap_disc_active()) {
    ble_gap_disc_params params{};
    params.passive=1;
    params.filter_duplicates=0; // Two separated sightings are checked in our cache.
    params.itvl=96;            // 60 ms scan interval.
    params.window=48;          // 30 ms window during each five-second scan.
    const int rc=ble_gap_disc(ownAddressType,kScanDurationMs,&params,onGap,nullptr);
    if (rc) ESP_LOGW(kTag,"Passive scan unavailable (NimBLE %d)",rc);
  }
  ble_npl_callout_reset(&cycle,ble_npl_time_ms_to_ticks32(kScanPeriodMs));
}
void applyControl(ble_npl_event*) {
  if (!synchronized) return;
  if (!wanted()) {
    hw_link::host_stop();
    ble_npl_callout_stop(&cycle);
    if (ble_gap_disc_active()) ble_gap_disc_cancel();
    if (ble_gap_adv_active()) ble_gap_adv_stop();
    return;
  }
  if(hw_link::active()){scanCycle(nullptr);return;}
  advertiseIfNeeded();
  // A pet repaint must not restart or extend the scan duty cycle.
  if (!ble_npl_callout_is_active(&cycle)) scanCycle(nullptr);
}
void onReset(int reason) {
  synchronized=false;
  ESP_LOGW(kTag,"NimBLE reset (%d); nearby greetings await synchronization",reason);
}
void onSync() {
  ble_addr_t address{};
  // Session-only non-resolvable address, not the board's persistent public MAC.
  int rc=ble_hs_id_gen_rnd(hw_link::active()?0:1,&address);
  if (!rc) rc=ble_hs_id_set_rnd(address.val);
  if (rc) {
    ESP_LOGW(kTag,"Private advertising address unavailable (%d)",rc);
    return;
  }
  ownAddressType=BLE_OWN_ADDR_RANDOM;
  synchronized=true;
  hw_link::host_synced();
  postControl();
}
void hostTask(void*) {
  nimble_port_run();
  synchronized=false;
  xSemaphoreGive(hostExited);
  vTaskDelete(nullptr);
}

bool cleanupStartFailure(){
  closing=true;initialized=true;hostStopped=true;
  while(controlPosters)vTaskDelay(pdMS_TO_TICKS(1));
  if(calloutReady){ble_npl_callout_deinit(&cycle);calloutReady=false;}
  if(nimble_port_deinit()==ESP_OK){initialized=false;closing=false;}
  return false;
}
bool startStack() {
  if (initialized) return true;
  hostStopped=false;closing=false;petDirty=true;
  xSemaphoreTake(hostExited,0);
  const auto nvs=nvs_flash_init();
  if (nvs!=ESP_OK) {
    // Never erase NVS to make Bluetooth start: it also contains the player's save.
    ESP_LOGW(kTag,"NVS unavailable; nearby pets disabled (%s)",esp_err_to_name(nvs));
    return false;
  }
  const auto err=nimble_port_init();
  if (err!=ESP_OK) {
    ESP_LOGW(kTag,"NimBLE unavailable (%s)",esp_err_to_name(err));
    return false;
  }
  std::uint32_t token=esp_random();
  if (!token) token=1;
  portENTER_CRITICAL(&mutex);localPet.token=token;tracker.init(token);tracker.setEnabled(desiredEnabled);portEXIT_CRITICAL(&mutex);
  controlEvent={};
  cycle={};
  ble_npl_event_init(&controlEvent,applyControl,nullptr);
  if (ble_npl_callout_init(&cycle,nimble_port_get_dflt_eventq(),scanCycle,nullptr)!=0) {
    return cleanupStartFailure();
  }
  calloutReady=true;
  if(hw_link::active())hw_link::host_init(postControl);
  ble_hs_cfg.reset_cb=onReset;
  ble_hs_cfg.sync_cb=onSync;
  initialized=true;
  // Check task allocation rather than relying on the stock wrapper's unchecked
  // xTaskCreate result. Failed startup leaves the game usable without greetings.
  if (xTaskCreatePinnedToCore(hostTask,"hw_nearby",NIMBLE_HS_STACK_SIZE,nullptr,
       configMAX_PRIORITIES-4,&hostTaskHandle,NIMBLE_CORE)!=pdPASS) {
    return cleanupStartFailure();
  }
  return true;
}
bool stopStack(){
  if(!initialized)return true;
  closing=true;while(controlPosters)vTaskDelay(pdMS_TO_TICKS(1));
  if(calloutReady)ble_npl_callout_stop(&cycle);
  // Must run off the GUI and host threads. Stop waits for host acknowledgment.
  if(!hostStopped){
    if(nimble_port_stop()!=0){ESP_LOGW(kTag,"Host stop failed; retrying");return false;}
    xSemaphoreTake(hostExited,portMAX_DELAY);hostStopped=true;
  }
  if(calloutReady){ble_npl_callout_deinit(&cycle);calloutReady=false;}
  if(nimble_port_deinit()!=ESP_OK){ESP_LOGW(kTag,"Controller deinit failed; retrying");return false;}
  initialized=false;synchronized=false;closing=false;hostTaskHandle=nullptr;
  ESP_LOGI(kTag,"Link session ended; Bluetooth controller off");return true;
}
void managerTask(void*){
  for(;;){
    ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
    for(;;){
      if(closing){if(!stopStack()){vTaskDelay(pdMS_TO_TICKS(500));continue;}}
      if(desiredEnabled&&!initialized){if(!startStack())desiredEnabled=false;continue;}
      if(!desiredEnabled&&initialized){if(!stopStack()){vTaskDelay(pdMS_TO_TICKS(500));}continue;}
      break;
    }
  }
}
} // namespace
extern "C" bool hw_nearby_init(void){
  if(managerTaskHandle)return true;
  if(!hostExited)hostExited=xSemaphoreCreateBinary();
  if(!hostExited)return false;
  if(xTaskCreate(managerTask,"link_radio",6144,nullptr,3,&managerTaskHandle)!=pdPASS){vSemaphoreDelete(hostExited);hostExited=nullptr;return false;}
  return true;
}
extern "C" void hw_nearby_set_pet(std::uint8_t species,std::uint8_t stage) {
  if (species>=hearthwild_nearby::kSpeciesCount || stage<1 || stage>3) return;
  portENTER_CRITICAL(&mutex);
  const bool changed=localPet.species!=species || localPet.stage!=stage;
  if (changed) { localPet.species=species; localPet.stage=stage; petDirty=true; }
  portEXIT_CRITICAL(&mutex);
  if (changed) postControl();
}
extern "C" void hw_nearby_set_enabled(bool enabled) {
  if (!managerTaskHandle) return;
  portENTER_CRITICAL(&mutex);
  desiredEnabled=enabled;
  tracker.setEnabled(enabled);
  portEXIT_CRITICAL(&mutex);
  postControl();xTaskNotifyGive(managerTaskHandle);
}
extern "C" bool hw_nearby_enabled(void) { return desiredEnabled; }
extern "C" bool hw_nearby_radio_active(void){return initialized||closing;}
extern "C" bool hw_nearby_poll(hw_nearby_greeting_t* greeting) {
  if (!greeting || !wanted()) return false;
  hearthwild_nearby::Greeting found{};
  const auto now=nowMs();
  portENTER_CRITICAL(&mutex);
  const bool available=tracker.poll(found,now);
  portEXIT_CRITICAL(&mutex);
  if (available) *greeting={found.species,found.stage};
  return available;
}
#else
// A disabled build does not initialize a controller, task, scan, or advertisement.
extern "C" bool hw_nearby_init(void) { return false; }
extern "C" void hw_nearby_set_pet(uint8_t,uint8_t) {}
extern "C" void hw_nearby_set_enabled(bool) {}
extern "C" bool hw_nearby_enabled(void) { return false; }
extern "C" bool hw_nearby_radio_active(void){return false;}
extern "C" bool hw_nearby_poll(hw_nearby_greeting_t*) { return false; }
#endif
