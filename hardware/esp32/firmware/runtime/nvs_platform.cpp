#include "nvs_platform.hpp"
#include "nvs_flash.h"
#include <cstring>
namespace hw {
namespace {constexpr const char* slots[]={"profile_a","profile_b","profile_c"};}
NvsPlatformStore::~NvsPlatformStore(){if(handle_)nvs_close(handle_);}
bool NvsPlatformStore::open(bool readOnly,const char* namespaceName){
 if(handle_||absent_||!namespaceName||!*namespaceName||std::strlen(namespaceName)>15)return false;
 readOnly_=readOnly;
 if(nvs_flash_init_partition("game_save")!=ESP_OK)return false;
 const auto result=nvs_open_from_partition("game_save",namespaceName,readOnly?NVS_READONLY:NVS_READWRITE,&handle_);
 if(readOnly&&result==ESP_ERR_NVS_NOT_FOUND){absent_=true;return true;}
 return result==ESP_OK;
}
ReadStatus NvsPlatformStore::read(unsigned slot,std::vector<std::uint8_t>& bytes){return slot<3?readValue(slots[slot],bytes):ReadStatus::Error;}
bool NvsPlatformStore::write(unsigned slot,const std::vector<std::uint8_t>& bytes){return slot<3&&writeValue(slots[slot],bytes);}
ReadStatus NvsPlatformStore::readValue(const char* key,std::vector<std::uint8_t>& bytes){
 bytes.clear();if(absent_)return ReadStatus::Missing;if(!handle_||!key)return ReadStatus::Error;
 std::size_t size=0;auto error=nvs_get_blob(handle_,key,nullptr,&size);if(error==ESP_ERR_NVS_NOT_FOUND)return ReadStatus::Missing;
 if(error!=ESP_OK||!size||size>4096)return ReadStatus::Error;
 bytes.resize(size);error=nvs_get_blob(handle_,key,bytes.data(),&size);
 if(error!=ESP_OK||size!=bytes.size()){bytes.clear();return ReadStatus::Error;}return ReadStatus::Ok;
}
bool NvsPlatformStore::writeValue(const char* key,const std::vector<std::uint8_t>& bytes){
 if(!handle_||readOnly_||!key||bytes.empty()||bytes.size()>4096)return false;
 if(nvs_set_blob(handle_,key,bytes.data(),bytes.size())!=ESP_OK||nvs_commit(handle_)!=ESP_OK)return false;
 std::vector<std::uint8_t> verify;return readValue(key,verify)==ReadStatus::Ok&&verify==bytes;
}
}
