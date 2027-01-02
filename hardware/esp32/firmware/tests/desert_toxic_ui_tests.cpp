#define main old_touch_scenarios
#include "touch_controls_ui_tests.cpp"
#undef main
#include <cstdlib>
#include <string>
int main(){
 lv_init();auto* d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);
 lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);
 lv_display_set_flush_cb(d,[](lv_display_t* display,const lv_area_t*,unsigned char*){lv_display_flush_ready(display);});
 auto s=createGame(17,1320);s.settings.setupComplete=1;s.world.x=s.world.y=0;s.world.revealed[0]=s.world.visited[0]=1;sealState(s);const auto before=s;
 hw_ui_init(&s,{});
 // Simulate precisely the toxic background missing from SD, retaining all
 // other artwork. A real framebuffer must still contain ground and pools.
 setenv("EARTHWILD_SD_MISSING_ID","504",1);art::trim_town_cache(0);
 auto* screen=lv_obj_create(nullptr);lv_obj_set_style_pad_all(screen,0,0);lv_obj_set_style_bg_color(screen,lv_color_hex(0),0);lv_screen_load(screen);
 scenery(screen,SCENE_H);lv_refr_now(d);unsigned land=0,pools=0;
 for(unsigned y=190;y<310;++y)for(unsigned x=0;x<368;++x){const auto i=(y*410+x)*4;const unsigned b=pixels[i],green=pixels[i+1],red=pixels[i+2];land+=red>35&&red*2>b;pools+=green>red+5&&green>b;}
 assert(land>20000&&pools>50);
 if(const auto* folder=std::getenv("EARTHWILD_DESERT_CAPTURES")){const auto path=std::string(folder)+"/toxic-night-fallback.bgra";auto* f=std::fopen(path.c_str(),"wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);}
 lv_screen_load(g.root);lv_obj_delete(screen);unsetenv("EARTHWILD_SD_MISSING_ID");
#ifdef HW_SD_GRAPHICS
 assert(art::toxic_landscape());
 for(int stage=1;stage<=3;++stage){
  for(unsigned mood=0;mood<5;++mood){const auto* image=art::chapterTwoMonster(59,stage,mood);assert(image&&image->header.w==96&&image->header.h==96&&image->data_size==27648);}
  for(unsigned avatar=0;avatar<2;++avatar){const auto* mount=art::chapterTwoMounted(59,stage,avatar);assert(mount&&mount->image&&mount->originX==16&&mount->originY==80&&mount->width==128&&mount->height==176);assert(mount->image->data_size==67584);}
 }
 assert(!art::chapterTwoMonster(60,1,0));
#endif
 assert(!std::memcmp(&s,&before,sizeof(s)));
 puts("PASS toxic night framebuffer retains visible terrain/pools with missing SD background, recovery to original art; Sandsting three ages/five moods/both mounted heroes and unchanged save");
}
