#pragma once
#include "hearthwild_ui.hpp"
#include "lvgl.h"
#include <algorithm>
#include <cstdint>
#include <limits>

namespace hw {
// Browser-only renderer transaction. The adapter owns mutation/input guards;
// JavaScript copies each synchronously flushed tile before requesting the next.
class BirthdayCapture {
public:
  bool active() const { return active_; }
  int begin() {
    if(active_||!lv_display_get_default())return 0;
    std::uint32_t width=0,height=0;
    if(!hearthwild::hw_ui_birthday_size(width,height)||width!=368||!height||
       height>static_cast<std::uint32_t>(std::numeric_limits<int>::max()))return 0;
    height_=height;next_=0;active_=true;return static_cast<int>(height);
  }
  bool tile(std::uint32_t offset) {
    if(!active_||offset!=next_||offset>=height_||!lv_display_get_default())return false;
    if(!hearthwild::hw_ui_birthday_render_tile(offset))return false;
    lv_refr_now(lv_display_get_default());
    next_+=std::min<std::uint32_t>(400,height_-next_);
    return true;
  }
  void end() {
    if(!active_)return;
    hearthwild::hw_ui_birthday_export_end();
    if(auto* display=lv_display_get_default())lv_refr_now(display);
    active_=false;height_=next_=0;
  }
private:
  bool active_=false;
  std::uint32_t height_=0,next_=0;
};
} // namespace hw
