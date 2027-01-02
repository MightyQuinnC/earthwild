#include "../../hardware/esp32/firmware/ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
using namespace hearthwild;
int main(int argc, char** argv) {
  assert(argc == 2); lv_init();
  auto* display = lv_display_create(96, 96);
  std::vector<unsigned char> pixels(96 * 96 * 4);
  lv_display_set_color_format(display, LV_COLOR_FORMAT_ARGB8888);
  lv_display_set_buffers(display, pixels.data(), nullptr, pixels.size(), LV_DISPLAY_RENDER_MODE_FULL);
  lv_display_set_flush_cb(display, [](lv_display_t* d, const lv_area_t*, unsigned char*) { lv_display_flush_ready(d); });
  auto* screen = lv_obj_create(nullptr); lv_obj_remove_style_all(screen);
  lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_style_bg_opa(screen, LV_OPA_TRANSP, 0); lv_screen_load(screen);
  const auto output = std::string(argv[1]);
  auto* metadata = std::fopen((output + "/native-records.json").c_str(), "wb"); assert(metadata); std::fputs("[\n", metadata);
  for (unsigned species = 0; species < kSpeciesCount; ++species) {
    const unsigned forms = species == 20 ? 2 : 1;
    for (unsigned form = 0; form < forms; ++form) for (unsigned grey = 0; grey < 2; ++grey) {
      lv_obj_clean(screen); std::fill(pixels.begin(), pixels.end(), 0);
      auto* image = picture(screen, species, 3, 0, 0, 96, grey, 0, false, form ? 0 : 1);
      const auto* source = static_cast<const lv_image_dsc_t*>(lv_image_get_src(image));
      assert(source && source->header.w == 96 && source->header.h == 96);
      assert(lv_image_get_scale_x(image) == 256 && lv_image_get_scale_y(image) == 256);
      if (grey) {
        assert(lv_obj_get_style_image_recolor_opa(image, 0) == LV_OPA_COVER);
        assert(lv_color_to_u32(lv_obj_get_style_image_recolor(image, 0)) == lv_color_to_u32(lv_color_hex(0x536161)));
      }
      lv_obj_update_layout(screen); lv_obj_invalidate(screen); lv_refr_now(display);
      char name[64]; std::snprintf(name, sizeof(name), "%02u-%s%s.bgra", species, form ? "female-" : "", grey ? "grey" : "color");
      auto* file = std::fopen((output + "/" + name).c_str(), "wb"); assert(file);
      assert(std::fwrite(pixels.data(), 1, pixels.size(), file) == pixels.size()); std::fclose(file);
    }
    std::fprintf(metadata, "  {\"id\":%u,\"dex_number\":%u,\"species_id\":\"%s\",\"name\":\"%s\",\"stars\":%u,\"breed_only\":%s}%s\n", species, species + 1, kSpecies[species].id, kSpecies[species].name, unsigned(speciesStars(species)), kSpecies[species].breedOnly ? "true" : "false", species + 1 == kSpeciesCount ? "" : ",");
  }
  std::fputs("]\n", metadata); std::fclose(metadata);
  puts("PASS 60 Adult normal-pose color and actual Dex grey profiles, plus Nythera female; no player state or hardware accessed.");
}
