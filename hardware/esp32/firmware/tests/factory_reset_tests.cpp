#include "nvs.h"
#include "esp_ota_ops.h"
#include "../runtime/factory_reset.hpp"
#include <cassert>
#include <cstring>
#include <string>
#include <vector>
#include <cstdio>
bool trial=true,confirmOk=true;unsigned confirmations=0;
const esp_partition_t* esp_ota_get_running_partition(){static esp_partition_t p;return &p;}
int esp_ota_get_state_partition(const esp_partition_t*,esp_ota_img_states_t*state){*state=trial?ESP_OTA_IMG_PENDING_VERIFY:ESP_OTA_IMG_VALID;return ESP_OK;}
int esp_ota_mark_app_valid_cancel_rollback(){++confirmations;if(!confirmOk)return 9;trial=false;return ESP_OK;}
bool pending=false,commitOk=true;unsigned failAt=0;std::vector<std::string> erased;
int nvs_open(const char* ns,int,nvs_handle_t*h){assert(!std::strcmp(ns,"ew_reset"));*h=1;return 0;}
int nvs_set_u8(nvs_handle_t,const char*,unsigned char v){pending=v;return 0;}
int nvs_get_u8(nvs_handle_t,const char*,unsigned char*v){*v=pending;return pending?0:ESP_ERR_NVS_NOT_FOUND;}
int nvs_commit(nvs_handle_t){return commitOk?0:9;}
void nvs_close(nvs_handle_t){}
int nvs_flash_erase_partition(const char*p){erased.push_back(p);return failAt&&erased.size()==failAt?9:0;}
int nvs_flash_deinit(){return 0;}
int nvs_flash_erase(){erased.push_back("nvs");pending=false;return 0;}
int nvs_flash_init(){return 0;}
int main(){assert(hw::resumeFactoryReset()&&erased.empty()&&confirmations==0);confirmOk=false;assert(!hw::requestFactoryReset()&&!pending&&erased.empty());confirmOk=true;assert(hw::requestFactoryReset()&&!trial&&pending);pending=false;trial=true;commitOk=false;assert(!hw::requestFactoryReset());pending=false;commitOk=true;
 assert(hw::requestFactoryReset()&&pending&&erased.empty());failAt=2;assert(!hw::resumeFactoryReset()&&pending);assert(erased==std::vector<std::string>({"game_save","family_archive"}));erased.clear();failAt=0;trial=true;assert(hw::resumeFactoryReset()&&!pending&&!trial);assert(erased==std::vector<std::string>({"game_save","family_archive","nvs"}));erased.clear();assert(hw::resumeFactoryReset()&&erased.empty());puts("PASS confirmed reset request/readback, no reset on normal boot, interrupted erase resumes, exact player/archive/Wi-Fi partitions only; OTA and firmware untouched");}
