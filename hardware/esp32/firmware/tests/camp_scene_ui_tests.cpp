#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
bool artIn(lv_obj_t* o,const void* source){if(lv_obj_check_type(o,&lv_image_class)&&lv_image_get_src(o)==source)return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(artIn(lv_obj_get_child(o,i),source))return true;return false;}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto s=createGame(17,21*60+56);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;assert(act(s,{ActionKind::SetCamp,1}));UiHooks h{};hw_ui_init(&s,h);const auto before=s;render();assert(artIn(g.scene,&tentSprite.descriptor)&&artIn(g.scene,&fireSprite.descriptor)&&!artIn(g.scene,&homeRoomImage)&&g.petCount==1&&!std::memcmp(&before,&s,sizeof(s)));lv_refr_now(d);auto*f=std::fopen("/tmp/ew147-camp-awake.bgra","wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);
 assert(act(s,{ActionKind::Rest,0}));render();assert(party_sleeping()&&artIn(g.scene,&tentSprite.descriptor)&&!artIn(g.scene,&homeRoomImage));lv_refr_now(d);f=std::fopen("/tmp/ew147-camp-asleep.bgra","wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);assert(validateState(s));
 puts("PASS outskirts camp tent/fire and companion scene, unchanged location/save on rendering, camp rest stays outdoors rather than entering home bedroom");}
