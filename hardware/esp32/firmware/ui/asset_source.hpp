#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif
namespace hw::graphics {
// Implemented by the SD store on the watch. The signed firmware pins each
// content hash; callers never choose a filesystem path or download URL.
bool read(std::uint16_t id,unsigned char* output,unsigned size);
bool isKnownMissing(std::uint16_t id);
}
namespace hearthwild::art::codec {
// One pointer-sized word, so every image does not cost extra internal RAM.
// External IDs occupy 1..65535; actual ESP/desktop image addresses are above
// that reserved range. Inspecting the union representation with memcpy avoids
// reading an inactive union member when distinguishing an ID from a pointer.
union Source {
 const unsigned char* bytes;std::uintptr_t tagged;
 constexpr Source(const unsigned char* p=nullptr):bytes(p){}
private:
 struct Tag{};
 constexpr Source(std::uintptr_t n,Tag):tagged(n){}
public:
 static constexpr Source external(std::uint16_t n){return Source(n,Tag{});}
 std::uintptr_t value()const{std::uintptr_t n;std::memcpy(&n,this,sizeof(n));return n;}
 std::uint16_t external_id()const{const auto n=value();return n<=65535?std::uint16_t(n):0;}
 const unsigned char* data()const{return value()>65535?bytes:nullptr;}
};
static_assert(sizeof(Source)==sizeof(void*),"Artwork source must stay pointer-sized");
struct SourceBytes {
 const unsigned char* data=nullptr;unsigned char* owned=nullptr;
 SourceBytes(Source source,unsigned size):data(source.data()){
#ifdef HW_SD_GRAPHICS
  if(!data&&source.external_id()&&!hw::graphics::isKnownMissing(source.external_id())){
#ifdef ESP_PLATFORM
   owned=static_cast<unsigned char*>(heap_caps_malloc(size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
#else
   owned=static_cast<unsigned char*>(std::malloc(size));
#endif
   if(owned&&hw::graphics::read(source.external_id(),owned,size))data=owned;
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
