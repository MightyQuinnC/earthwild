#pragma once
#include "generated/assets.h"
#include "asset_source.hpp"
#include <cstdlib>
#include <cstring>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif

namespace hearthwild::art::codec {
// Pixel-RLE: a tag's low seven bits are a count in [1,127]. A high bit
// repeats one RGB565(+alpha) pixel; a low bit precedes that many literal pixels.
// Only compressed constants live in flash. Each frame is decoded once, under
// the LVGL lock, into PSRAM. Descriptors/pointers remain valid for the UI lifetime.
struct Asset {
  Source encoded;
  unsigned encoded_size;
  unsigned short width, height;
  bool alpha;
  unsigned char raw_format=0; // 0=RLE,1=RGB565,2=RGB565A8,3=ARGB8888.
  unsigned char *decoded = nullptr;
  lv_image_dsc_t descriptor{};
  unsigned last_use=0;
  constexpr Asset(Source source={},unsigned size=0,unsigned short w=0,unsigned short h=0,bool hasAlpha=false,unsigned char* pixels=nullptr,lv_image_dsc_t image={},unsigned used=0,unsigned char format=0)
   :encoded(source),encoded_size(size),width(w),height(h),alpha(hasAlpha),raw_format(format),decoded(pixels),descriptor(image),last_use(used){}
};
// Fixed physical PSRAM ceiling: adding SD artwork must never grow the cache.
// Retain the released 0.1.135 allowance regardless of catalog size.
constexpr unsigned runtime_bitmap_budget = 2801664u;
inline unsigned cached_bytes = 0,access_counter=0,decode_count=0,cache_hits=0;
inline const lv_image_dsc_t *image(Asset &asset) {
  asset.last_use=++access_counter;
  if (asset.decoded){++cache_hits;return &asset.descriptor;}
#ifdef HW_SD_GRAPHICS
  if(asset.encoded.external_id()&&hw::graphics::isKnownMissing(asset.encoded.external_id()))return nullptr;
#endif
  const std::uint64_t pixelsWide=std::uint64_t(asset.width)*asset.height;
  const auto bytesWide=pixelsWide*(asset.raw_format==3?4u:asset.alpha?3u:2u);
  if (!pixelsWide || !asset.encoded_size || asset.raw_format>3 || bytesWide>runtime_bitmap_budget || cached_bytes>runtime_bitmap_budget-bytesWide)
    return nullptr;
  const unsigned pixels=static_cast<unsigned>(pixelsWide),bytes=static_cast<unsigned>(bytesWide);
  if ((asset.raw_format==1&&asset.alpha)||(asset.raw_format==2&&!asset.alpha))
    return nullptr;
#ifdef ESP_PLATFORM
  auto *data =
      static_cast<unsigned char *>(heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
#else
  auto *data = static_cast<unsigned char *>(std::malloc(bytes));
#endif
  if (!data)
    return nullptr;
  // Raw external frames can be read straight into their final PSRAM buffer.
  // Keeping a second full encoded frame temporarily used twice their RAM.
  bool direct=false,loaded=false;
#ifdef HW_SD_GRAPHICS
  direct=asset.raw_format&&asset.encoded.external_id();
  if(direct&&asset.encoded_size==bytes)loaded=hw::graphics::read(asset.encoded.external_id(),data,bytes);
#endif
  SourceBytes source(direct?Source{}:asset.encoded,direct?0:asset.encoded_size);
  if(direct?!loaded:!source.data){
#ifdef ESP_PLATFORM
    heap_caps_free(data);
#else
    std::free(data);
#endif
    return nullptr;
  }
  const auto *cursor = direct?data:source.data;
  const auto *end = cursor + asset.encoded_size;
  unsigned at = 0;
  const unsigned channels = asset.alpha ? 3u : 2u;
  bool valid = true;
  if(asset.raw_format){if(asset.encoded_size==bytes){if(!direct)std::memcpy(data,cursor,bytes);cursor=end;at=pixels;}else valid=false;}
  while (!asset.raw_format && cursor < end && at < pixels) {
    const unsigned tag = *cursor++, count = tag & 127u;
    const unsigned needed = (tag & 128u) ? channels : count * channels;
    if (!count || count > pixels - at || unsigned(end - cursor) < needed) {
      valid = false;
      break;
    }
    for (unsigned i = 0; i < count; ++i) {
      const auto *pixel = cursor + ((tag & 128u) ? 0 : i * channels);
      data[at * 2] = pixel[0];
      data[at * 2 + 1] = pixel[1];
      if (asset.alpha)
        data[pixels * 2 + at] = pixel[2];
      ++at;
    }
    cursor += needed;
  }
  if (!valid || at != pixels || cursor != end) {
#ifdef ESP_PLATFORM
    heap_caps_free(data);
#else
    std::free(data);
#endif
    return nullptr;
  }
  asset.decoded = data;++decode_count;
  cached_bytes += bytes;
  auto &d = asset.descriptor;
  d.header.magic = LV_IMAGE_HEADER_MAGIC;
  d.header.cf = asset.raw_format==3?LV_COLOR_FORMAT_ARGB8888:asset.alpha?LV_COLOR_FORMAT_RGB565A8:LV_COLOR_FORMAT_RGB565;
  d.header.w = asset.width;
  d.header.h = asset.height;
  d.header.stride = asset.width * (asset.raw_format==3?4:2);
  d.data_size = bytes;
  d.data = data;
  return &d;
}
// A scene's decoded cache can be released only after all referencing objects.
template<unsigned N> void trim_pointers(Asset* (&assets)[N],unsigned keep){
 unsigned count=0;for(auto* a:assets)count+=a->decoded!=nullptr;
 while(count>keep){Asset* oldest=nullptr;for(auto* a:assets)if(a->decoded&&(!oldest||a->last_use<oldest->last_use))oldest=a;if(!oldest)break;lv_image_cache_drop(&oldest->descriptor);
#ifdef ESP_PLATFORM
 heap_caps_free(oldest->decoded);
#else
 std::free(oldest->decoded);
#endif
 cached_bytes-=oldest->descriptor.data_size;oldest->decoded=nullptr;oldest->descriptor={};--count;}
}
// Invoke only after deleting the old screen, before building the next one.
// No descriptor still referenced by live LVGL objects may be evicted.
template<unsigned N> unsigned trim(Asset (&assets)[N],unsigned keep){
 unsigned count=0;for(auto& a:assets)if(a.decoded)++count;
 while(count>keep){Asset* oldest=nullptr;for(auto& a:assets)if(a.decoded&&(!oldest||a.last_use<oldest->last_use))oldest=&a;
  if(!oldest)break;
  lv_image_cache_drop(&oldest->descriptor);
#ifdef ESP_PLATFORM
  heap_caps_free(oldest->decoded);
#else
  std::free(oldest->decoded);
#endif
  cached_bytes-=oldest->descriptor.data_size;oldest->decoded=nullptr;oldest->descriptor={};--count;
 }
 return count;
}
} // namespace hearthwild::art::codec
