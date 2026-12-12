#include "../runtime/nvs_platform.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
namespace {
struct Handle{bool readOnly=false;};
std::map<nvs_handle_t,Handle> handles;
std::map<std::string,std::vector<std::uint8_t>> blobs;
unsigned checks=0,writes=0,commits=0;
bool exists=false,initError=false,openError=false,readError=false,setError=false,commitError=false,readbackError=false,wrongType=false;
void check(bool good,const char* why){++checks;if(!good){std::fprintf(stderr,"NVS platform check failed: %s\n",why);std::abort();}}
}
esp_err_t nvs_flash_init_partition(const char* p){check(std::strcmp(p,"game_save")==0,"dedicated existing save partition");return initError?ESP_FAIL:ESP_OK;}
esp_err_t nvs_open_from_partition(const char* p,const char* name,nvs_open_mode_t mode,nvs_handle_t* out){
 check(std::strcmp(p,"game_save")==0&&std::strcmp(name,"platform_v1")==0,"isolated platform namespace");
 if(openError)return ESP_FAIL;
 if(!exists&&mode==NVS_READONLY)return ESP_ERR_NVS_NOT_FOUND;
 exists=true;*out=handles.size()+1;handles[*out]={mode==NVS_READONLY};return ESP_OK;
}
void nvs_close(nvs_handle_t h){handles.erase(h);}
esp_err_t nvs_get_blob(nvs_handle_t h,const char* key,void* data,std::size_t* size){
 check(handles.count(h),"read uses open handle");if(readError)return ESP_FAIL;if(wrongType)return ESP_ERR_NVS_TYPE_MISMATCH;
 const auto it=blobs.find(key);if(it==blobs.end())return ESP_ERR_NVS_NOT_FOUND;
 if(!data){*size=it->second.size();return ESP_OK;}
 if(*size<it->second.size())return ESP_FAIL;
 std::memcpy(data,it->second.data(),it->second.size());*size=it->second.size();return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t h,const char* key,const void* p,std::size_t size){
 check(handles.count(h)&&!handles.at(h).readOnly,"never writes readonly handle");if(setError)return ESP_FAIL;
 const auto* bytes=static_cast<const std::uint8_t*>(p);blobs[key]={bytes,bytes+size};++writes;return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t h){check(handles.count(h),"commit open handle");++commits;if(readbackError)readError=true;return commitError?ESP_FAIL:ESP_OK;}
int main(){
 std::vector<std::uint8_t> b{99};
 {hw::NvsPlatformStore absent;check(absent.open(true),"missing readonly namespace is readable absence");check(!exists&&absent.read(0,b)==hw::ReadStatus::Missing&&b.empty(),"absence does not create namespace");check(!absent.write(0,{1})&&writes==0&&commits==0,"absence never creates defaults");}
 {hw::NvsPlatformStore failed;initError=true;check(!failed.open(),"partition init error fails closed");initError=false;openError=true;check(!failed.open(),"namespace open error fails closed");openError=false;}
 hw::NvsPlatformStore active;check(active.open(),"open writable namespace");check(active.read(0,b)==hw::ReadStatus::Missing,"missing profile");
 check(active.write(0,{1,2,3})&&active.read(0,b)==hw::ReadStatus::Ok&&b==std::vector<std::uint8_t>({1,2,3}),"verified profile slot roundtrip");
 check(active.writeValue("rtc_pending",{7,8})&&active.readValue("rtc_pending",b)==hw::ReadStatus::Ok&&b==std::vector<std::uint8_t>({7,8}),"marker distinct from slot");
 const auto before=writes;check(!active.write(3,{2})&&!active.write(1,{})&&!active.write(1,std::vector<std::uint8_t>(4097,0))&&writes==before,"out of bounds and empty writes rejected");
 blobs["profile_b"]={};check(active.read(1,b)==hw::ReadStatus::Error&&b.empty(),"empty blob rejected");blobs["profile_b"].resize(4097);check(active.read(1,b)==hw::ReadStatus::Error&&b.empty(),"oversized blob rejected before allocation");
 wrongType=true;check(active.read(0,b)==hw::ReadStatus::Error,"wrong NVS type rejected");wrongType=false;
 setError=true;check(!active.write(1,{3}),"set error never reports success");setError=false;
 commitError=true;check(!active.write(1,{3}),"commit uncertainty never reports success");commitError=false;
 readbackError=true;check(!active.write(1,{4}),"readback failure never reports success");readbackError=false;readError=false;
 {hw::NvsPlatformStore readonly;check(readonly.open(true)&&readonly.read(0,b)==hw::ReadStatus::Ok,"readonly existing profile readable");const auto count=writes;check(!readonly.writeValue("clock_ready",{1})&&writes==count,"readonly marker denied");}
 std::printf("Native platform NVS: %u checks passed\n",checks);
}
