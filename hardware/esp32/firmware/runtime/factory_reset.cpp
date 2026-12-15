#include "factory_reset.hpp"
#include "nvs.h"
#include "nvs_flash.h"
namespace hw {
namespace {
constexpr const char* resetNamespace="ew_reset";
}
bool requestFactoryReset(){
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
 // Keep the committed request until both player partitions have been erased.
 // A power loss retries this sequence. No OTA/app/bootloader partition is touched.
 if(nvs_flash_erase_partition("game_save")!=ESP_OK)return false;
 if(nvs_flash_erase_partition("family_archive")!=ESP_OK)return false;
 if(nvs_flash_deinit()!=ESP_OK)return false;
 if(nvs_flash_erase()!=ESP_OK)return false; // Wi-Fi, preferences and reset request last.
 return nvs_flash_init()==ESP_OK;
}
}
