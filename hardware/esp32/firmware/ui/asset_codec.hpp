#pragma once
#include "generated/assets.h"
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
  const unsigned char *encoded;
  unsigned encoded_size;
  unsigned short width, height;
  bool alpha;
  unsigned char *decoded = nullptr;
  lv_image_dsc_t descriptor{};
  unsigned last_use=0;
};
constexpr unsigned runtime_bitmap_budget = total_bitmap_bytes + 64u*96*96*3;
inline unsigned cached_bytes = 0,access_counter=0,decode_count=0,cache_hits=0;
inline const lv_image_dsc_t *image(Asset &asset) {
  asset.last_use=++access_counter;
  if (asset.decoded){++cache_hits;return &asset.descriptor;}
  const unsigned pixels = unsigned(asset.width) * asset.height;
  const unsigned bytes = pixels * (asset.alpha ? 3u : 2u);
  if (!pixels || bytes > runtime_bitmap_budget || cached_bytes > runtime_bitmap_budget - bytes)
    return nullptr;
#ifdef ESP_PLATFORM
  auto *data =
      static_cast<unsigned char *>(heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
#else
  auto *data = static_cast<unsigned char *>(std::malloc(bytes));
#endif
  if (!data)
    return nullptr;
  const auto *cursor = asset.encoded;
  const auto *end = cursor + asset.encoded_size;
  unsigned at = 0;
  const unsigned channels = asset.alpha ? 3u : 2u;
  bool valid = true;
  while (cursor < end && at < pixels) {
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
  d.header.cf = asset.alpha ? LV_COLOR_FORMAT_RGB565A8 : LV_COLOR_FORMAT_RGB565;
  d.header.w = asset.width;
  d.header.h = asset.height;
  d.header.stride = asset.width * 2;
  d.data_size = bytes;
  d.data = data;
  return &d;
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
  cached_bytes-=unsigned(oldest->width)*oldest->height*(oldest->alpha?3u:2u);oldest->decoded=nullptr;oldest->descriptor={};--count;
 }
 return count;
}
} // namespace hearthwild::art::codec
