#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
void walk(){for(unsigned n=0;n<80&&g.pathCursor<g.pathCount;++n){lv_tick_inc(100);hw_ui_tick();lv_timer_handler();}render();assert(g.pathCount==g.pathCursor);}
void shot(lv_display_t* d,const std::vector<unsigned char>& pixels,int town,const char* side){lv_refr_now(d);char path[90];std::snprintf(path,sizeof(path),"/tmp/ew180-%d-%s.bgra",town,side);auto* f=std::fopen(path,"wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);}
bool has(lv_obj_t* o,const char* value){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),value))return true;for(unsigned n=0;n<lv_obj_get_child_count(o);++n)if(has(lv_obj_get_child(o,n),value))return true;return false;}
int main(){
 lv_init();auto* d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t* d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 for(unsigned town=0;town<3;++town){
  auto s=createGame(17,720);const unsigned x[]={4,7,2},y[]={1,4,7};s.settings.setupComplete=1;s.world.x=x[town];s.world.y=y[town];s.world.inTown=1;s.world.camp=0;s.world.townDiscovered[town]=s.world.revealed[y[town]*9+x[town]]=s.world.visited[y[town]*9+x[town]]=1;s.monsters[0].growthShownStage=s.monsters[0].stage;std::strcpy(s.monsters[0].nickname,"Pebble");sealState(s);const auto original=s;
  hw_ui_init(&s,{});render();assert(!g.monsterDistrict&&g.districtDoor&&!g.townGuardian&&!g.districtVisitor);shot(d,pixels,town,"human-before");
  command(Command::TownObjectTap,4,0);walk();command(Command::Interact,0,0);render();assert(g.panel==Panel::Dialogue&&std::strstr(g.noticeText,"Pebble?"));assert(!has(g.root,"Challenge guardian"));command(Command::Back,0,0);render();
  // The actual passage tap walks to the door then loads the other half.
  lv_obj_send_event(g.districtDoor,LV_EVENT_CLICKED,nullptr);walk();assert(g.monsterDistrict&&g.townGuardian&&g.districtDoor&&!g.districtVisitor);assert(g.player.x==1&&g.player.y==3);shot(d,pixels,town,"monster-before");assert(!std::memcmp(&original,&s,sizeof(s)));
  command(Command::TownObjectTap,4,0);walk();command(Command::Interact,0,0);render();assert(g.panel==Panel::Dialogue&&std::strstr(g.noticeText,hw::residentReaction(town,true,false,0)));assert(!has(g.root,"Challenge guardian"));command(Command::Back,0,0);render();
  command(Command::TownObjectTap,6,0);walk();const auto boss=guardian_position(town);assert(near(boss.x,boss.y));command(Command::Interact,0,0);render();for(unsigned p=0;p<12&&g.noticeMore;++p){command(Command::Interact,0,0);render();}assert(has(g.root,"Challenge guardian"));command(Command::Back,0,0);render();
  // Back returns to the human district, never leaves the world town.
  command(Command::Back,0,0);render();assert(!g.monsterDistrict&&s.world.inTown&&g.player.x==5&&g.player.y==3);assert(!std::memcmp(&original,&s,sizeof(s)));
  // Existing liberated saves immediately show open passage and mixed visitors.
  s.world.guardianDefeated[town]=1;sealState(s);const auto peaceful=s;render();assert(g.districtVisitor&&!g.townGuardian);shot(d,pixels,town,"human-peace");
  command(Command::TownVisitorTap,0,0);walk();assert(g.panel==Panel::Dialogue);command(Command::Back,0,0);render();
  command(Command::DistrictDoor,0,0);walk();assert(g.monsterDistrict&&g.districtVisitor);shot(d,pixels,town,"monster-peace");
  command(Command::TownObjectTap,4,0);walk();command(Command::Interact,0,0);render();assert(std::strstr(g.noticeText,hw::residentReaction(town,true,true,0)));command(Command::Back,0,0);render();
  command(Command::TownVisitorTap,0,0);walk();assert(g.panel==Panel::Dialogue&&std::strstr(g.noticeText,"used to stop at the passage"));command(Command::Back,0,0);render();
  command(Command::Back,0,0);render();assert(!g.monsterDistrict&&s.world.inTown);assert(!std::memcmp(&peaceful,&s,sizeof(s)));
  // Return/inn/shrine remain exclusively on the human side. Reboot is safe.
  if(town==2){command(Command::ShrineTap,0,0);walk();assert(g.panel==Panel::Shrine);command(Command::Back,0,0);render();}
  hw_ui_init(&s,{});render();assert(!g.monsterDistrict&&g.districtVisitor&&validateState(s));assert(!std::memcmp(&peaceful,&s,sizeof(s)));
 }
 {auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;for(unsigned t=0;t<3;++t)s.world.guardianDefeated[t]=1;sealState(s);const auto saved=s;hw_ui_init(&s,{});g.homeTown=true;g.homeRoom=false;g.player={3,6};render();for(unsigned id=0;id<6;++id)assert(g.hearthResidents[id]);shot(d,pixels,3,"hearth-residents");for(unsigned id=0;id<6;++id){command(Command::HearthResidentTap,id,0);walk();assert(g.panel==Panel::Dialogue&&std::strstr(g.noticeTitle,hw::hearthResidentName(id)));command(Command::Back,0,0);render();}assert(!std::memcmp(&s,&saved,sizeof(s)));}
 puts("PASS all three human/monster district doors and path transitions, B return, separated bosses, named companion reactions, reciprocal distrust, peaceful mixed visitors, shrine, restart and byte-exact save preservation");
}
