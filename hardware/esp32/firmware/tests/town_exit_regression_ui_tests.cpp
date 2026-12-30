#define main previous_district_suite
#include "town_district_ui_tests.cpp"
#undef main
lv_obj_t* exit_control(lv_obj_t* o){for(unsigned n=0;n<lv_obj_get_event_count(o);++n){auto*d=lv_obj_get_event_dsc(o,n);if(lv_event_dsc_get_cb(d)==event){auto*b=static_cast<Binding*>(lv_event_dsc_get_user_data(d));if(b->command==Command::Back){return o;}}}for(unsigned n=0;n<lv_obj_get_child_count(o);++n){if(auto*found=exit_control(lv_obj_get_child(o,n))){return found;}}return nullptr;}
unsigned departures=0;
int main(){
 setbuf(stdout,nullptr);lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto*in=lv_indev_create();lv_indev_set_type(in,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(in,[](lv_indev_t*,lv_indev_data_t*v){v->point={px,py};v->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 for(unsigned t=0;t<3;++t)for(bool monsterSide:{false,true})for(unsigned goals:{0u,14u}){
  auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;const unsigned x[]={4,7,2},y[]={1,4,7};s.world.x=x[t];s.world.y=y[t];s.world.inTown=1;s.world.guardianDefeated[t]=s.world.townDiscovered[t]=1;s.world.revealed[y[t]*9+x[t]]=s.world.visited[y[t]*9+x[t]]=1;s.quests[t].completions=goals;s.breederUnlocked=1;for(unsigned n=0;n<3;++n){s.world.guardianDefeated[n]=s.world.townDiscovered[n]=1;s.world.revealed[y[n]*9+x[n]]=s.world.visited[y[n]*9+x[n]]=1;}sealState(s);assert(validateState(s));const auto before=s;
  departures=0;UiHooks h{};h.dispatch=[](Action a){departures+=a.kind==ActionKind::LeaveTown;return act(*g.s,a);};hw_ui_init(&s,h);render();
  if(monsterSide){tap(g.districtDoor);walk();assert(g.monsterDistrict);}
  command(Command::TownObjectTap,4,0);walk();assert(g.panel==Panel::Dialogue);command(Command::Back,0,0);render();
  // Real B touch, real LeaveTown action: walking alone must not count as exit.
  tap(exit_control(g.root));walk();printf("Exit town%u side%u goals%u: inTown%u departures%u\n",t,monsterSide,goals,s.world.inTown,departures);assert(!s.world.inTown&&!g.monsterDistrict&&departures==1);assert(!g.homeTown&&g.town==-1&&g.panel==Panel::None);
  assert(!std::memcmp(before.monsters,s.monsters,sizeof(s.monsters)));assert(!std::memcmp(before.party,s.party,sizeof(s.party)));assert(!std::memcmp(&before.inventory,&s.inventory,sizeof(s.inventory)));assert(!std::memcmp(&before.settings,&s.settings,sizeof(s.settings)));assert(!std::memcmp(before.quests,s.quests,sizeof(s.quests)));assert(s.world.x==before.world.x&&s.world.y==before.world.y&&s.world.guardianDefeated[t]);assert(validateState(s));
 }
 puts("PASS real B -> new entrance -> actual LeaveTown exactly once, both districts/all towns, after dialogue, saved monsters/inventory/settings/goals preserved");
}
