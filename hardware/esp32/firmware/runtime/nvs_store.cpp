#include "nvs_store.hpp"
#include "nvs_flash.h"
namespace hw {
bool NvsStore::open(const char* namespaceName,bool readOnly) {
  // A separate partition keeps game records independent of Wi-Fi credentials.
  // Initialization errors are surfaced; never erase a pet to recover space.
  if(handle_||absent_||!namespaceName||!namespaceName[0]) return false;
  readOnly_=readOnly;
  if(nvs_flash_init_partition("game_save")!=ESP_OK) return false;
  const auto result=nvs_open_from_partition("game_save",namespaceName,readOnly?NVS_READONLY:NVS_READWRITE,&handle_);
  if(readOnly&&result==ESP_ERR_NVS_NOT_FOUND) {absent_=true;return true;}
  return result==ESP_OK;
}
NvsStore::~NvsStore() { if(handle_) nvs_close(handle_); }
ReadStatus NvsStore::read(unsigned slot,std::vector<std::uint8_t>& bytes) {
  if(slot>1) return ReadStatus::Error;
  if(absent_) {bytes.clear();return ReadStatus::Missing;}
  if(!handle_) return ReadStatus::Error;
  const char* key=slot?"save_b":"save_a"; std::size_t size=0;
  auto err=nvs_get_blob(handle_,key,nullptr,&size);
  if(err==ESP_ERR_NVS_NOT_FOUND) return ReadStatus::Missing;
  if(err!=ESP_OK || size>SaveJournal::kMaxPayload+32) return ReadStatus::Error;
  bytes.resize(size); err=nvs_get_blob(handle_,key,bytes.data(),&size);
  return err==ESP_OK?ReadStatus::Ok:ReadStatus::Error;
}
bool NvsStore::write(unsigned slot,const std::vector<std::uint8_t>& bytes) {
  return handle_ && !readOnly_ && slot<2 && nvs_set_blob(handle_,slot?"save_b":"save_a",bytes.data(),bytes.size())==ESP_OK && nvs_commit(handle_)==ESP_OK;
}
ReadStatus NvsStore::readFormatReady(std::uint32_t& schema) {
  schema=0;
  if(absent_) return ReadStatus::Missing;
  if(!handle_) return ReadStatus::Error;
  const auto result=nvs_get_u32(handle_,"format_ready",&schema);
  if(result==ESP_ERR_NVS_NOT_FOUND) return ReadStatus::Missing;
  return result==ESP_OK?ReadStatus::Ok:ReadStatus::Error;
}
bool NvsStore::writeFormatReady(std::uint32_t schema) {
  if(!handle_||readOnly_||!schema) return false;
  std::uint32_t existing=0;
  const auto status=readFormatReady(existing);
  if(status==ReadStatus::Error||(status==ReadStatus::Ok&&existing!=schema)) return false;
  if(nvs_set_u32(handle_,"format_ready",schema)!=ESP_OK||nvs_commit(handle_)!=ESP_OK) return false;
  std::uint32_t verified=0;
  return nvs_get_u32(handle_,"format_ready",&verified)==ESP_OK&&verified==schema;
}
}
