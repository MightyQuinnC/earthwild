#define main previous_town_tests
#include "town_district_ui_tests.cpp"
#undef main
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto*in=lv_indev_create();lv_indev_set_type(in,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(in,[](lv_indev_t*,lv_indev_data_t*v){v->point={px,py};v->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 auto prepare=[](unsigned t){auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;const unsigned xs[]={4,7,2},ys[]={1,4,7};s.world.x=xs[t];s.world.y=ys[t];s.world.inTown=1;for(unsigned n=0;n<3;++n){s.world.guardianDefeated[n]=s.world.townDiscovered[n]=1;s.world.revealed[ys[n]*9+xs[n]]=s.world.visited[ys[n]*9+xs[n]]=1;}sealState(s);return s;};
 for(unsigned t=0;t<3;++t){auto s=prepare(t);UiHooks h{};h.town_repair_stage=[ ](unsigned town){return hw::townRepairStage(*g.s,town);};hw_ui_init(&s,h);g.playerProfile.avatar=t==2?1:0;render();const auto saved=s;shot(d,pixels,t,"layout-rundown");
  if(t){assert(g.townWreck);g.playerProfile.avatar=1-g.playerProfile.avatar;render();assert(!g.townWreck);command(Command::TownWreckTap,0,0);assert(g.townFocus!=12);g.playerProfile.avatar=1-g.playerProfile.avatar;render();assert(g.townWreck);tap(g.townWreck);assert(g.townFocus==12);walk();assert(g.panel==Panel::Dialogue&&!std::strncmp(g.noticeText,"It looks broken.",16));assert(!std::memcmp(&s,&saved,sizeof(s)));command(Command::Back,0,0);render();}
  command(Command::TownObjectTap,1,0);walk();assert(g.innRoom);command(Command::Back,0,0);render();assert(!g.innRoom);
  command(Command::TownObjectTap,0,0);walk();assert(g.panel==Panel::Shop);command(Command::Back,0,0);render();
  command(Command::TownObjectTap,3,0);walk();assert(g.panel==Panel::Quest);command(Command::Back,0,0);render();
  command(Command::DistrictDoor,0,0);walk();assert(g.monsterDistrict&&!g.townHall);shot(d,pixels,t,"monster-rundown");for(unsigned goals:{1u,7u,14u}){s.quests[t].completions=goals;sealState(s);render();shot(d,pixels,t,goals==1?"repair-1":goals==7?"repair-7":"repair-14");assert(bool(g.townHall)==(goals>=14));command(Command::DistrictDoor,0,0);walk();shot(d,pixels,t,goals==1?"human-1":goals==7?"human-7":"human-14");assert(bool(g.townHall)==(goals>=14));command(Command::DistrictDoor,0,0);walk();}
  const auto repaired=s;tap(g.townHall);walk();assert(g.panel==Panel::Dialogue&&std::strstr(g.noticeTitle,"Community"));assert(!std::memcmp(&s,&repaired,sizeof(s)));
 }
 for(unsigned mask=0;mask<8;++mask){auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;for(unsigned t=0;t<3;++t)s.world.guardianDefeated[t]=(mask>>t)&1;sealState(s);const auto saved=s;hw_ui_init(&s,{});g.homeTown=true;g.homeRoom=false;g.player={3,6};render();if(mask==7)shot(d,pixels,3,"hearth-main");
  for(unsigned area=1;area<=3;++area){assert(g.hearthGates[area]);tap(g.hearthGates[area]);walk();if(!(mask&(1u<<(area-1)))){assert(!g.hearthArea&&g.panel==Panel::Dialogue);command(Command::Back,0,0);render();}
   else{assert(g.hearthArea==area);for(unsigned id=0;id<6;++id)assert(bool(g.hearthResidents[id])==(id/2+1==area));if(mask==7)shot(d,pixels,3,area==1?"hearth-north":area==2?"hearth-east":"hearth-west");tap(g.hearthCottages[0]);walk();assert(g.panel==Panel::Dialogue);command(Command::Back,0,0);render();for(unsigned id=(area-1)*2;id<area*2;++id){tap(g.hearthResidents[id]);walk();assert(g.panel==Panel::Dialogue&&std::strstr(g.noticeTitle,hw::hearthResidentName(id)));command(Command::Back,0,0);render();}command(Command::Back,0,0);walk();assert(!g.hearthArea);}
   assert(!std::memcmp(&s,&saved,sizeof(s)));
  }
 }
 puts("PASS real ship/gate/resident/cottage/hall taps, flash/walk/read flow, every lantern combination, all town shops/inns/boards, goals 1/7/14, B returns and byte-exact saved monsters/progress");
}
