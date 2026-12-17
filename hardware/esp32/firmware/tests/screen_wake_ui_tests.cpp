#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
int main(){
 lv_init();auto* d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);
 lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);
 lv_display_set_flush_cb(d,[](lv_display_t* display,const lv_area_t*,unsigned char*){lv_display_flush_ready(display);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=1;sealState(s);UiHooks hooks{};hw_ui_init(&s,hooks);
 const auto before=s;render();assert(g.scene&&lv_obj_get_style_opa(g.scene,0)==LV_OPA_COVER);
 hw_ui_set_display_awake(false);assert(!g.displayAwake);hw_ui_set_display_awake(true);
 assert(g.displayAwake&&!g.dirty&&g.scene&&lv_obj_get_style_opa(g.scene,0)==LV_OPA_COVER);
 for(unsigned i=0;i<12;++i){lv_tick_inc(50);lv_anim_refr_now();assert(lv_obj_get_style_opa(g.scene,0)==LV_OPA_COVER);}
 command(Command::Navigate,4,0);render();lv_obj_scroll_to(g.mapViewport,0,30,LV_ANIM_OFF);
 hw_ui_set_display_awake(false);hw_ui_set_display_awake(true);assert(g.panel==Panel::Map&&g.mapScrollY==30);
 assert(!std::memcmp(&before,&s,sizeof(s)));
 puts("PASS full-opacity first/wake frame, no fade over 600ms, prepared before panel reveal, map viewport retained, unchanged game/save");
}
