#define main previous_touch_tests
#include "touch_controls_ui_tests.cpp"
#undef main
#include "../runtime/device_memory.hpp"
const char* memory(unsigned row){static char text[128];hw::DeviceMemory m{};m.flash=32u<<20;m.appUsed=5934464;m.appCapacity=13u<<20;m.psramTotal=8u<<20;m.psramFree=5u<<20;m.ramTotal=320u<<10;m.ramFree=18u<<10;m.sdGraphics=m.cardMounted=m.cardSpaceKnown=true;m.cardTotal=32ull<<30;m.cardFree=30ull<<30;hw::memoryRow(m,row,text,sizeof(text));return text;}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);auto saved=s;UiHooks h{};h.build_version=[](){return "0.1.113";};h.memory_info=memory;h.device_info=[](){return "Waveshare 2.06 AMOLED\nMotion: Ready\nIdle light sleep: Ready\nBrightness: 50%\nAutosaves ready";};hw_ui_init(&s,h);open(Panel::Diagnostics);render();assert(g.contentPages>=2);assert(!lv_obj_has_flag(g.body,LV_OBJ_FLAG_SCROLLABLE));
 for(unsigned page=0;page<g.contentPages;++page){lv_obj_update_layout(g.root);lv_refr_now(d);char path[80];std::snprintf(path,sizeof(path),"/tmp/ew113-memory-page-%u.bgra",page+1);FILE*f=std::fopen(path,"wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);assert(content_swipe(LV_DIR_LEFT));}
 assert(g.bodyScroll==0);assert(!std::memcmp(&s,&saved,sizeof(s)));puts("PASS actual watch-size memory pages, swipe navigation, no scrolling and unchanged saved game");}
