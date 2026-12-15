#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace hearthwild;
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});for(unsigned hour:{4u,7u}){auto s=createGame(17,hour*60);s.settings.setupComplete=1;s.world.x=1;s.world.y=4;s.world.revealed[37]=s.world.visited[37]=1;s.monsters[0].sleeping=0;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);assert(validateState(s));const auto before=s;hw_ui_init(&s,{});render();lv_refr_now(d);char path[80];std::snprintf(path,sizeof(path),"/tmp/ew167-sky-%uam.bgra",hour);auto*f=std::fopen(path,"wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);assert(!std::memcmp(&before,&s,sizeof(s)));}puts("PASS rendered uncleared forest at 4am and rainy 7am with original save unchanged");}
