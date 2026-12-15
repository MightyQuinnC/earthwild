#include "nvs.h"
#include "../runtime/factory_reset.hpp"
#include <cassert>
#include <cstring>
#include <string>
#include <vector>
#include <cstdio>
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
int main(){assert(hw::resumeFactoryReset()&&erased.empty());commitOk=false;assert(!hw::requestFactoryReset());pending=false;commitOk=true;
 assert(hw::requestFactoryReset()&&pending&&erased.empty());failAt=2;assert(!hw::resumeFactoryReset()&&pending);assert(erased==std::vector<std::string>({"game_save","family_archive"}));erased.clear();failAt=0;assert(hw::resumeFactoryReset()&&!pending);assert(erased==std::vector<std::string>({"game_save","family_archive","nvs"}));erased.clear();assert(hw::resumeFactoryReset()&&erased.empty());puts("PASS confirmed reset request/readback, no reset on normal boot, interrupted erase resumes, exact player/archive/Wi-Fi partitions only; OTA and firmware untouched");}
