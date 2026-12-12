#include "../runtime/nvs_store.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
struct Space {
  std::map<std::string,std::vector<std::uint8_t>> blobs;
  bool marker=false,wrongType=false;std::uint32_t schema=0;
};
struct Handle {std::string name;bool readOnly;};
std::map<std::string,Space> spaces;
std::map<nvs_handle_t,Handle> handles;
nvs_handle_t nextHandle=1;
bool failCommit=false,failRead=false,failSet=false;
unsigned writes=0,commits=0;
esp_err_t nvs_flash_init_partition(const char* p) {assert(std::strcmp(p,"game_save")==0);return ESP_OK;}
esp_err_t nvs_open_from_partition(const char* p,const char* name,nvs_open_mode_t mode,nvs_handle_t* out) {
  assert(std::strcmp(p,"game_save")==0);
  if(!spaces.count(name)&&mode==NVS_READONLY)return ESP_ERR_NVS_NOT_FOUND;
  spaces[name];*out=nextHandle++;handles[*out]={name,mode==NVS_READONLY};return ESP_OK;
}
void nvs_close(nvs_handle_t h) {handles.erase(h);}
esp_err_t nvs_get_blob(nvs_handle_t h,const char* key,void* out,std::size_t* size) {
  if(failRead)return ESP_FAIL;
  auto& s=spaces.at(handles.at(h).name);auto found=s.blobs.find(key);
  if(found==s.blobs.end())return ESP_ERR_NVS_NOT_FOUND;
  if(!out){*size=found->second.size();return ESP_OK;}
  if(*size<found->second.size())return ESP_FAIL;
  std::memcpy(out,found->second.data(),found->second.size());*size=found->second.size();return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t h,const char* key,const void* data,std::size_t size) {
  assert(!handles.at(h).readOnly);if(failSet)return ESP_FAIL;
  const auto* p=static_cast<const std::uint8_t*>(data);spaces.at(handles.at(h).name).blobs[key]={p,p+size};++writes;return ESP_OK;
}
esp_err_t nvs_get_u32(nvs_handle_t h,const char* key,std::uint32_t* value) {
  assert(std::strcmp(key,"format_ready")==0);if(failRead)return ESP_FAIL;
  auto& s=spaces.at(handles.at(h).name);
  if(s.wrongType)return ESP_ERR_NVS_TYPE_MISMATCH;
  if(!s.marker)return ESP_ERR_NVS_NOT_FOUND;
  *value=s.schema;return ESP_OK;
}
esp_err_t nvs_set_u32(nvs_handle_t h,const char* key,std::uint32_t value) {
  assert(std::strcmp(key,"format_ready")==0&&!handles.at(h).readOnly);if(failSet)return ESP_FAIL;
  auto& s=spaces.at(handles.at(h).name);s.marker=true;s.schema=value;++writes;return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t) {++commits;return failCommit?ESP_FAIL:ESP_OK;}
int main() {
  std::vector<std::uint8_t> bytes;std::uint32_t marker=77;
  {
    hw::NvsStore missing;assert(missing.open("hearthwild",true));
    assert(!spaces.count("hearthwild"));
    assert(missing.read(0,bytes)==hw::ReadStatus::Missing);
    assert(missing.readFormatReady(marker)==hw::ReadStatus::Missing&&marker==0);
    assert(!missing.write(0,{1,2})&&!missing.writeFormatReady(2));
    assert(writes==0&&commits==0);
  }
  spaces["hearthwild"].blobs["save_a"]={4,5,6};const auto old=spaces["hearthwild"].blobs;
  {
    hw::NvsStore legacy;assert(legacy.open("hearthwild",true));
    assert(legacy.read(0,bytes)==hw::ReadStatus::Ok&&bytes==old.at("save_a"));
    assert(!legacy.write(0,{9})&&!legacy.writeFormatReady(2));
  }
  hw::NvsStore active;assert(active.open("hearthwild_v2"));
  assert(active.readFormatReady(marker)==hw::ReadStatus::Missing);
  assert(active.write(1,{7,8,9}));assert(active.writeFormatReady(2));
  assert(active.readFormatReady(marker)==hw::ReadStatus::Ok&&marker==2);
  const auto before=writes;assert(!active.writeFormatReady(3)&&writes==before);
  spaces["hearthwild_v2"].wrongType=true;
  assert(active.readFormatReady(marker)==hw::ReadStatus::Error&&!active.writeFormatReady(2));
  spaces["hearthwild_v2"].wrongType=false;
  failCommit=true;assert(!active.writeFormatReady(2));failCommit=false;
  failRead=true;assert(active.readFormatReady(marker)==hw::ReadStatus::Error&&!active.writeFormatReady(2));failRead=false;
  failSet=true;assert(!active.writeFormatReady(2));failSet=false;
  assert(spaces["hearthwild"].blobs==old);
  std::puts("NVS bank isolation, read-only legacy, marker typing/commit/error checks passed");
}
