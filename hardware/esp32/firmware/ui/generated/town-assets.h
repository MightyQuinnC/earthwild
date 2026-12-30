#pragma once
#include "lvgl.h"
namespace hearthwild::art {
const lv_image_dsc_t* town_building(unsigned);
const lv_image_dsc_t* town_ground_image(unsigned);
void trim_town_cache(unsigned);
}
