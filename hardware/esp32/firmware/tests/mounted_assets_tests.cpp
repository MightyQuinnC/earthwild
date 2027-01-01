#include "lvgl.h"
#include "mounted_assets.hpp"
#include "asset_codec.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <set>

int main() {
  lv_init();
  using namespace hearthwild::art;
  std::set<const lv_image_dsc_t*> descriptors;
  unsigned frames = 0;
  for (unsigned species = 2; species <= 21; ++species) {
    for (unsigned sex = 0; sex < (species == 20 ? 2u : 1u); ++sex) {
      for (unsigned avatar = 0; avatar < 2; ++avatar) {
        for (int stage = 1; stage <= 3; ++stage) {
          const auto* view = mounted(species, stage, avatar, sex);
          assert(view && view->image && view->image->data);
          assert(view->width == 128 && view->height == 176);
          assert(view->image->header.w == 128 && view->image->header.h == 176);
          assert(view->image->header.cf == LV_COLOR_FORMAT_RGB565A8);
          assert(view->image->data_size == 128u * 176u * 3u);
          assert(view->originX == 16 && view->originY == 80);
          assert(view->pivotX == view->originX + 48 && view->pivotY == view->originY + 48);
          assert(view->boundsLeft >= 2 && view->boundsTop >= 2);
          assert(view->boundsRight <= 126 && view->boundsBottom <= 174);
          assert(view->boundsLeft < view->boundsRight && view->boundsTop < view->boundsBottom);
          assert(mounted(species, stage, avatar, sex) == view);
          descriptors.insert(view->image); ++frames;
          trim_mounted_cache(3);
          assert(codec::cached_bytes <= 3u * 128u * 176u * 3u);
        }
      }
    }
  }
  assert(frames == 126 && descriptors.size() == 126);
  assert(!mounted(0, 1, 0) && !mounted(1, 1, 0) && !mounted(22, 1, 0));
  assert(!mounted(2, 0, 0) && !mounted(2, 4, 0) && !mounted(2, -1, 0));
  assert(!mounted(2, 1, 2) && !mounted(20, 1, 0, 2));
  trim_mounted_cache(0); assert(codec::cached_bytes == 0);
  setenv("EARTHWILD_SD_FAIL_READ", "1", 1);
  assert(!mounted(14, 3, 0) && !mounted(20, 2, 1, 1));
  assert(codec::cached_bytes == 0);
  unsetenv("EARTHWILD_SD_FAIL_READ");
  assert(mounted(14, 3, 0));
  setenv("EARTHWILD_SD_FAIL_READ", "1", 1);
  assert(mounted(14, 3, 0)); // Already verified/cached art survives removal.
  trim_mounted_cache(0); assert(!mounted(14, 3, 0));
  assert(codec::cached_bytes == 0);
  std::puts("PASS 126 mounted lookups, invalid keys, metadata, bounded cache, missing-card fallback and recovery");
}
