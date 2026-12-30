#pragma once
#include <cstdint>
#include <cstdlib>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif
namespace hw::graphics {
// Implemented by the SD store on the watch. The signed firmware pins each
// content hash; callers never choose a filesystem path or download URL.
bool read(std::uint16_t id,unsigned char* output,unsigned size);
}
namespace hearthwild::art::codec {
struct Source {
 const unsigned char* bytes=nullptr;std::uint16_t id=0;
 constexpr Source(const unsigned char* p=nullptr):bytes(p){}
 static constexpr Source external(std::uint16_t n){Source s;s.id=n;return s;}
};
struct SourceBytes {
 const unsigned char* data=nullptr;unsigned char* owned=nullptr;
 SourceBytes(Source source,unsigned size):data(source.bytes){
#ifdef HW_SD_GRAPHICS
  if(!data&&source.id){
#ifdef ESP_PLATFORM
   owned=static_cast<unsigned char*>(heap_caps_malloc(size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
#else
   owned=static_cast<unsigned char*>(std::malloc(size));
#endif
   if(owned&&hw::graphics::read(source.id,owned,size))data=owned;
  }
#else
  (void)size;
#endif
 }
 ~SourceBytes(){
#ifdef ESP_PLATFORM
 heap_caps_free(owned);
#else
 std::free(owned);
#endif
 }
 SourceBytes(const SourceBytes&)=delete;SourceBytes& operator=(const SourceBytes&)=delete;
};
}
