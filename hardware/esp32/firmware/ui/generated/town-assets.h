#pragma once
#include "lvgl.h"
namespace hearthwild::art {
const lv_image_dsc_t* town_building(unsigned);
const lv_image_dsc_t* town_ground_image(unsigned);
const lv_image_dsc_t* town_frame(unsigned);
const lv_image_dsc_t* town_damaged_building(unsigned);
const lv_image_dsc_t* town_monster_building(unsigned,unsigned,bool);
const lv_image_dsc_t* town_material(unsigned);
const lv_image_dsc_t* town_prop(unsigned);
const lv_image_dsc_t* town_district_ground(unsigned,bool);
const lv_image_dsc_t* town_service(unsigned);
const lv_image_dsc_t* toxic_landscape();
const lv_image_dsc_t* catalog_item_image(unsigned);
const lv_image_dsc_t* inventory_item_image(unsigned);
const lv_image_dsc_t* spell_fx_image(unsigned,unsigned);
void trim_town_cache(unsigned);
}
