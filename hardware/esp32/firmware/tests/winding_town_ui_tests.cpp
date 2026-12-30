#define main original_layout_suite
#include "town_district_ui_tests.cpp"
#undef main
int main(){
 setbuf(stdout,nullptr);lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto*in=lv_indev_create();lv_indev_set_type(in,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(in,[](lv_indev_t*,lv_indev_data_t*v){v->point={px,py};v->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 for(unsigned t=0;t<3;++t)for(unsigned goals:{0u,1u,7u,14u})for(bool monsters:{false,true}){
  auto s=createGame(23,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;const unsigned x[]={4,7,2},y[]={1,4,7};s.world.x=x[t];s.world.y=y[t];s.world.inTown=1;s.world.guardianDefeated[t]=s.world.townDiscovered[t]=1;s.world.visited[y[t]*9+x[t]]=s.world.revealed[y[t]*9+x[t]]=1;s.quests[t].completions=goals;sealState(s);const auto before=s;
  UiHooks h{};h.dispatch=[](Action){return Result{};};hw_ui_init(&s,h);g.playerProfile.avatar=t==2?1:0;render();if(monsters){tap(g.districtDoor);walk();assert(g.monsterDistrict);}
  const auto& r=city_route();
  for(unsigned object=0;object<6;++object){tap(g.townObjects[object]);walk();if(object==1&&!monsters){assert(g.innRoom);command(Command::Back,0,0);render();}else{assert(g.panel!=Panel::None);command(Command::Back,0,0);render();}}
  if(goals>=14){tap(g.townHall);walk();assert(g.panel==Panel::Dialogue);command(Command::Back,0,0);render();}
  // Full-scene pointer lands on the same navigable node as collision checks.
  lv_obj_update_layout(g.root);lv_area_t a;lv_obj_get_coords(g.scene,&a);lv_obj_get_transformed_area(g.scene,&a,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);const auto destination=hw::townPixel(r.entry);px=a.x1+destination.x*(a.x2-a.x1+1)/W;py=a.y1+destination.y*(a.y2-a.y1+1)/SCENE_H;down=true;lv_tick_inc(40);lv_timer_handler();down=false;lv_tick_inc(40);lv_timer_handler();hw_ui_tick();walk();
  if(!monsters){assert(!s.world.inTown||g.player.x==r.entry.x);}assert(!std::memcmp(&s,&before,sizeof(s))); // hooks intentionally do not mutate synthetic world
  command(Command::Back,0,0);walk();assert(!g.monsterDistrict);assert(!std::memcmp(&s,&before,sizeof(s)));
 }
 puts("PASS six winding districts at 0/1/7/14 goals: real pointer buildings/NPCs/halls, inn return, floor navigation, B exit and unchanged saved payload");
}
