#pragma once
#include "lvgl.h"
#include <cstdint>

namespace hearthwild::art {
// One indivisible rider/monster frame. The original 96x96 monster origin is
// (originX,originY) in this larger canvas; use its scale, never fit the full
// pair back into a monster square. The image and view remain valid until trim.
struct MountedSprite {
  const lv_image_dsc_t* image;
  std::int16_t originX, originY, pivotX, pivotY;
  std::uint16_t width, height;
  // Visible A8>=16 bounds, right/bottom exclusive. Keep the complete pair
  // inside scene chrome without rescaling its monster body.
  std::int16_t boundsLeft, boundsTop, boundsRight, boundsBottom;
};
constexpr unsigned mounted_frame_count = 126;
constexpr unsigned mounted_frame_width = 128;
constexpr unsigned mounted_frame_height = 176;
#ifdef HW_SD_GRAPHICS
// stage: 1 Baby, 2 Young, 3 Adult. avatar: 0 boy, 1 girl.
// Nythera sex: 0 female, 1 male. Sex is ignored for other species.
// Invalid lookup, missing card/blob, or memory pressure returns nullptr.
const MountedSprite* mounted(unsigned species, int stage, unsigned avatar,
                             unsigned sex = 0);
// Only after deleting every LVGL object that references these frames.
void trim_mounted_cache(unsigned keep);
#else
inline const MountedSprite* mounted(unsigned, int, unsigned, unsigned = 0) {
  return nullptr;
}
inline void trim_mounted_cache(unsigned) {}
#endif
} // namespace hearthwild::art
