#include "browser_platform.hpp"
#include <emscripten.h>
EM_JS(int, read_platform_value, (const char* prefix,const char* key,unsigned char* out,int capacity), {
 try {
  var value=localStorage.getItem(UTF8ToString(prefix)+UTF8ToString(key));
  if(value===null)return -1;
  var bytes=atob(value);if(!bytes.length||bytes.length>capacity)return -2;
  for(var i=0;i<bytes.length;i++)HEAPU8[out+i]=bytes.charCodeAt(i);
  return bytes.length;
 }catch(e){return -2;}
});
EM_JS(int, write_platform_value, (const char* prefix,const char* key,const unsigned char* bytes,int size), {
 if(!globalThis.EarthwildArchiveWriter||!globalThis.EarthwildArchiveWriter.allowed)return 0;
 try {
  var raw="";for(var i=0;i<size;i++)raw+=String.fromCharCode(HEAPU8[bytes+i]);
  var name=UTF8ToString(prefix)+UTF8ToString(key),encoded=btoa(raw);
  localStorage.setItem(name,encoded);return localStorage.getItem(name)===encoded?1:0;
 }catch(e){return 0;}
});
namespace hw {
namespace {constexpr const char* slots[]={"profile_a","profile_b","profile_c"};}
ReadStatus BrowserPlatformStore::read(unsigned slot,std::vector<std::uint8_t>& bytes){return slot<3?readValue(slots[slot],bytes):ReadStatus::Error;}
bool BrowserPlatformStore::write(unsigned slot,const std::vector<std::uint8_t>& bytes){return slot<3&&writeValue(slots[slot],bytes);}
ReadStatus BrowserPlatformStore::readValue(const char* key,std::vector<std::uint8_t>& bytes){
 bytes.resize(4096);const int size=read_platform_value(prefix_,key,bytes.data(),bytes.size());
 if(size<0){bytes.clear();return size==-1?ReadStatus::Missing:ReadStatus::Error;}
 bytes.resize(size);return ReadStatus::Ok;
}
bool BrowserPlatformStore::writeValue(const char* key,const std::vector<std::uint8_t>& bytes){
 if(readOnly_||bytes.empty()||bytes.size()>4096)return false;
 return write_platform_value(prefix_,key,bytes.data(),bytes.size())!=0;
}
}
