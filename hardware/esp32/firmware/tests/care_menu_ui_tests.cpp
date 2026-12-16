#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
bool text(lv_obj_t* o,const char* s){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),s))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(text(lv_obj_get_child(o,i),s))return true;return false;}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].cleanliness=20;sealState(s);const auto before=s;hw_ui_init(&s,{});
 command(Command::PetMenu,0,0);render();assert(text(g.body,"Food")&&text(g.body,"Play")&&text(g.body,"Playtime")&&text(g.body,"Bath: visit Pip or an inn"));assert(!text(g.body,"Sleep")&&!text(g.body,"Train"));
 command(Command::CareAction,static_cast<int>(ActionKind::Wash),0);render();assert(s.monsters[0].cleanliness==20&&!std::memcmp(&before,&s,sizeof(s)));
 command(Command::Back,0,0);s.world.inTown=1;g.innRoom=true;render();assert(text(g.body,"Bath")&&!text(g.body,"Bath: visit"));command(Command::CareAction,static_cast<int>(ActionKind::Wash),0);render();assert(s.monsters[0].cleanliness==50);
 lv_refr_now(d);auto*f=std::fopen("/tmp/ew168-care-menu.bgra","wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);
 g.innRoom=false;s.world.x=4;s.world.y=4;s.world.inTown=0;g.homeTown=true;g.homeRoom=false;open(Panel::HearthFriend);render();assert(text(g.body,"Bathe party"));command(Command::FriendGroom,0,0);render();assert(s.monsters[0].cleanliness==80);
 close();command(Command::PetMenu,0,0);render();const auto prePlay=s;command(Command::PlaytimeStart,0,0);render();assert(g.panel==Panel::Playtime&&!std::memcmp(&prePlay,&s,sizeof(s)));command(Command::Back,0,0);render();assert(g.panel==Panel::Care&&!std::memcmp(&prePlay,&s,sizeof(s)));
 command(Command::PlaytimeStart,0,0);render();lv_refr_now(d);auto*park=std::fopen("/tmp/ew168-park.bgra","wb");assert(park);std::fwrite(pixels.data(),1,pixels.size(),park);std::fclose(park);lv_tick_inc(6001);hw_ui_tick();assert(g.panel==Panel::Care&&s.monsters[0].playNeed<prePlay.monsters[0].playNeed);const auto completed=s;lv_tick_inc(6001);hw_ui_tick();assert(!std::memcmp(&completed,&s,sizeof(s)));for(unsigned i=0;i<g.historyCount;++i)assert(g.history[i].panel!=Panel::Playtime);
 puts("PASS park scene completes once, B cancels without reward, no completed-scene back loop");
 puts("PASS labeled care menu, no sleep/training shortcut, bath only at inn or Pip, unchanged saves while viewing");}
