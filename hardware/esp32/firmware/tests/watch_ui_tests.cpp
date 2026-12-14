#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hearthwild;
bool down=false;int px=0,py=0;unsigned taps=0;std::vector<unsigned char> framebuffer(410*502*4);
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(framebuffer.size());lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*a,unsigned char*p){for(int y=a->y1;y<=a->y2;++y)std::memcpy(framebuffer.data()+(y*410+a->x1)*4,p+(y-a->y1)*(a->x2-a->x1+1)*4,(a->x2-a->x1+1)*4);lv_display_flush_ready(d);});auto*input=lv_indev_create();lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(input,[](lv_indev_t*,lv_indev_data_t*p){p->point.x=px;p->point.y=py;p->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);const auto before=s;UiHooks hooks{};hooks.touch_feedback=[](){++taps;};hw_ui_init(&s,hooks);render();lv_obj_update_layout(g.root);assert(lv_obj_get_screen(g.root)!=g.root);assert(lv_obj_get_width(g.root)==368&&lv_obj_get_height(g.root)==448);assert(lv_obj_get_style_transform_scale_x(g.root,0)==285);assert(!std::memcmp(&s,&before,sizeof(s)));
 auto capture=[&](const char*path){render();lv_refr_now(d);auto*f=std::fopen(path,"wb");assert(f);std::fwrite(framebuffer.data(),1,framebuffer.size(),f);std::fclose(f);};capture("/tmp/earthwild-watch206.bgra");
 // The physical bag button is scaled from logical center (139,26).
 px=155;py=38;down=true;lv_tick_inc(40);lv_timer_handler();down=false;lv_tick_inc(40);lv_timer_handler();hw_ui_tick();assert(taps==1&&g.panel==Panel::Bag);capture("/tmp/earthwild-watch206-bag.bgra");
 hw_ui_init(&s,hooks);render();assert(lv_obj_get_screen(g.root)!=g.root);assert(!std::memcmp(&s,&before,sizeof(s)));std::puts("PASS 410x502 watch layout, uniform game scale, inverse-mapped touch, single light button haptic, preserved game state and screen reinitialization");}
