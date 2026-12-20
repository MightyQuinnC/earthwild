#include "../../hardware/esp32/firmware/ui/hearthwild_ui.cpp"
#include <string>
#include <vector>
#include <cstdio>
#include <cassert>
using namespace hearthwild;
int main(int argc,char** argv){assert(argc==2);lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> p(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,p.data(),nullptr,p.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto s=createGame(17,12*60);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);UiHooks h{};h.battery_status=[](){return UiBattery{true,false,85};};hw_ui_init(&s,h);
 auto shot=[&](const char* name){render();lv_obj_update_layout(g.root);lv_refr_now(d);const auto path=std::string(argv[1])+"/"+name+".bgra";auto*f=std::fopen(path.c_str(),"wb");assert(f);std::fwrite(p.data(),1,p.size(),f);std::fclose(f);};
 shot("adventure");
 for(unsigned y=2;y<=5;++y)for(unsigned x=2;x<=5;++x)s.world.revealed[y*9+x]=1;
 s.world.visited[4*9+4]=1;sealState(s);command(Command::Navigate,4,0);shot("map");
 command(Command::Navigate,0,0);g.selected=0;g.monsterInfoPage=0;shot("stats");
 puts("Captured current shared LVGL game; synthetic fixture only, no player saves touched.");
}
