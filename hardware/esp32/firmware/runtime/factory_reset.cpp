#include "factory_reset.hpp"
#include "nvs.h"
#include "nvs_flash.h"
#include "esp_ota_ops.h"
namespace hw {
namespace {
constexpr const char* resetNamespace="ew_reset";
bool confirmResetFirmware(){
 esp_ota_img_states_t state{};
 const auto result=esp_ota_get_state_partition(esp_ota_get_running_partition(),&state);
 if(result==ESP_ERR_NOT_FOUND)return true; // Initial USB install has no trial entry.
 if(result!=ESP_OK)return false;
 return state!=ESP_OTA_IMG_PENDING_VERIFY||esp_ota_mark_app_valid_cancel_rollback()==ESP_OK;
}
}
bool requestFactoryReset(){
 // Reset reboots immediately: do not let the bootloader mistake it for a failed OTA trial.
 if(!confirmResetFirmware())return false;
 nvs_handle_t handle=0;
 if(nvs_open(resetNamespace,NVS_READWRITE,&handle)!=ESP_OK)return false;
 unsigned char verified=0;
 const bool ok=nvs_set_u8(handle,"pending",1)==ESP_OK&&nvs_commit(handle)==ESP_OK&&nvs_get_u8(handle,"pending",&verified)==ESP_OK&&verified==1;
 nvs_close(handle);return ok;
}
bool resumeFactoryReset(){
 nvs_handle_t handle=0;const auto opened=nvs_open(resetNamespace,NVS_READONLY,&handle);
 if(opened==ESP_ERR_NVS_NOT_FOUND)return true;
 if(opened!=ESP_OK)return false;
 unsigned char pending=0;const auto read=nvs_get_u8(handle,"pending",&pending);nvs_close(handle);
 if(read==ESP_ERR_NVS_NOT_FOUND)return true;
 if(read!=ESP_OK||pending>1)return false;
 if(!pending)return true;
 if(!confirmResetFirmware())return false;
 // Keep the committed request until both player partitions have been erased.
 // A power loss retries this sequence. No OTA/app/bootloader partition is touched.
 if(nvs_flash_erase_partition("game_save")!=ESP_OK)return false;
 if(nvs_flash_erase_partition("family_archive")!=ESP_OK)return false;
 if(nvs_flash_deinit()!=ESP_OK)return false;
 if(nvs_flash_erase()!=ESP_OK)return false; // Wi-Fi, preferences and reset request last.
 return nvs_flash_init()==ESP_OK;
}
}
