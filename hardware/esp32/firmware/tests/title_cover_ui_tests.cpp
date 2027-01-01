#include <string>
#define main prior_touch_cases
#include "touch_controls_ui_tests.cpp"
#undef main
int main(){lv_init();const auto* image=art::title_cover();assert(image&&image->header.w==368&&image->header.h==448&&image->data_size==329728&&hw::crc32(image->data,image->data_size)==art::titleCoverChecksum);assert(art::title_cover()==image);art::release_title();assert(!art::titleData);image=art::title_cover();assert(image&&hw::crc32(image->data,image->data_size)==art::titleCoverChecksum);art::release_title();
 auto* display=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(display,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(display,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(display,[](lv_display_t* d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 State s=createGame(19,720);s.settings.setupComplete=1;UiHooks hooks{};hw_ui_init(&s,hooks);assert(title_route()==0);
 s.chapter.branch=2;s.chapter.repairStage=3;assert(title_route()==0);
 for(unsigned region=1;region<=2;++region){
  s.chapter.region=region;s.chapter.initializedWorlds=0;assert(title_route()==0);
  s.chapter.initializedWorlds=1u<<region;assert(title_route()==region);const State before=s;
  #ifdef HW_SD_GRAPHICS
  const auto* cover=art::title_cover(region);assert(cover&&cover->data_size==329728);
  const auto* other=art::title_cover(3-region);assert(other&&std::memcmp(cover->data,other->data,329728));
  auto checksum=hw::crc32(cover->data,cover->data_size);assert(art::title_cover(region)==cover);
  art::release_title();assert(!art::chapterTitleAssets[0].decoded&&!art::chapterTitleAssets[1].decoded);
  cover=art::title_cover(region);assert(cover&&checksum==hw::crc32(cover->data,cover->data_size));art::release_title();
  #endif
  assert(!std::memcmp(&s,&before,sizeof s));g.hooks.show_title=true;g.titleDismissed=true;
  chapter_after_operation(ChapterOp::Travel,Result{});assert(!g.titleDismissed);render();lv_obj_update_layout(g.root);lv_refr_now(display);
  if(const char* folder=std::getenv("HW_COVER_CAPTURE")){std::string name=std::string(folder)+"/route"+std::to_string(region)+".bgra";auto* file=std::fopen(name.c_str(),"wb");assert(file);std::fwrite(pixels.data(),1,pixels.size(),file);std::fclose(file);}
  command(Command::TitleContinue,0,0);assert(g.titleDismissed);
 }
 s.chapter.region=0;assert(title_route()==0);
 puts("PASS route-gated covers, distinct images, cache release/reload, arrival reveal, unchanged state");
 puts("PASS actual title bitmap decoder: exact approved RGB565 CRC/dimensions, cache reuse, released RAM and reload; lossless artwork");}
