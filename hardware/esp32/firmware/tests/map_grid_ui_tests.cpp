#define main previous_touch_tests
#include "touch_controls_ui_tests.cpp"
#undef main

static unsigned checks=0;
static lv_area_t bounds(lv_obj_t* object){
 lv_obj_update_layout(g.root);lv_area_t area;lv_obj_get_coords(object,&area);
 lv_obj_get_transformed_area(object,&area,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);return area;
}
static void swipe(lv_obj_t* viewport,int dx,int dy){
 const auto area=bounds(viewport);px=(area.x1+area.x2)/2;py=(area.y1+area.y2)/2;
 down=true;pump();for(unsigned n=0;n<6;++n){px+=dx;py+=dy;pump();}down=false;pump();
}
static bool exact_click(lv_obj_t* o){lv_area_t a,b;lv_obj_get_coords(o,&a);lv_obj_get_click_area(o,&b);return a.x1==b.x1&&a.x2==b.x2&&a.y1==b.y1&&a.y2==b.y2;}
static bool has_cross(lv_obj_t* tile){
 for(unsigned i=0;i<lv_obj_get_child_count(tile);++i){auto* child=lv_obj_get_child(tile,i);if(lv_obj_check_type(child,&lv_label_class)&&!std::strcmp(lv_label_get_text(child),"X")){assert(!lv_obj_has_flag(child,LV_OBJ_FLAG_CLICKABLE));return true;}}
 return false;
}
static bool location_art(lv_obj_t* tile){
 for(unsigned n=0;n<lv_obj_get_child_count(tile);++n){auto* child=lv_obj_get_child(tile,n);
  if(lv_obj_check_type(child,&lv_image_class)&&lv_image_get_src(child)==&icons[static_cast<int>(Icon::Town)].d)return true;
  if(lv_obj_check_type(child,&lv_label_class)&&(!std::strcmp(lv_label_get_text(child),LV_SYMBOL_GPS)||!std::strcmp(lv_label_get_text(child),LV_SYMBOL_HOME)))return true;
 }
 return false;
}
static State fixture(unsigned world){
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;
 s.chapter.region=world;s.chapter.branch=world?world:1;s.chapter.initializedWorlds=6;
 s.chapter.areaCleared[0]=s.chapter.areaCleared[1]=31;
 s.world.x=4;s.world.y=4;for(auto& tile:s.world.revealed)tile=1;for(auto& tile:s.world.visited)tile=1;
 for(auto& town:s.world.townDiscovered)town=1;sealState(s);return s;
}
int main(){
 lv_init();auto* display=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);
 lv_display_set_color_format(display,LV_COLOR_FORMAT_ARGB8888);
 lv_display_set_flush_cb(display,[](lv_display_t* d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto* input=lv_indev_create();lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);
 lv_indev_set_read_cb(input,[](lv_indev_t*,lv_indev_data_t* v){v->point={px,py};v->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 UiHooks hooks{};hooks.responsive_input=true;hooks.dispatch=[](Action a){return act(*g.s,a);};hooks.touch_feedback=[](){++presses;};
 static constexpr unsigned palette[]={0x6f8651,0x365d43,0x7b7971,0xb59c67,0x3e6c88,0x846b54,0x80558f};
 for(unsigned width:{410u,368u}){
  const unsigned height=width==410?502:448;lv_display_set_resolution(display,width,height);
  lv_display_set_buffers(display,pixels.data(),nullptr,width*height*4,LV_DISPLAY_RENDER_MODE_FULL);
  for(unsigned world=0;world<3;++world){
   auto s=fixture(world);const State unchanged=s;hw_ui_init(&s,hooks);open(Panel::Map);render();
   assert(g.mapScale==48&&g.mapViewport&&map_view_height()==202);
   auto* canvas=lv_obj_get_child(g.mapViewport,0);assert(lv_obj_get_child_count(canvas)==81);
   for(unsigned cell=0;cell<81;++cell){auto* tile=lv_obj_get_child(canvas,cell);
    const auto land=world?chapterLand(world,cell%9,cell/9):trailLand(cell%9,cell/9);
    assert(lv_color_eq(lv_obj_get_style_bg_color(tile,0),lv_color_hex(palette[unsigned(land)])));
    assert(lv_obj_get_x(tile)==int(cell%9)*48&&lv_obj_get_y(tile)==int(cell/9)*48);
    assert(lv_obj_get_width(tile)==44&&lv_obj_get_height(tile)==44&&exact_click(tile));
    assert(location_art(tile)==(map_place(cell).kind!=MapPlaceKind::None));
    assert(has_cross(tile)==!canEnterTile(s,cell%9,cell/9));++checks;
   }
   const auto viewportBounds=bounds(g.mapViewport);for(auto* text:g.mapLifetimeHud)assert(bounds(text).y2<viewportBounds.y1);
   assert(find(g.root,Command::MapScale,-8)&&find(g.root,Command::MapScale,8)&&find(g.root,Command::Open,int(Panel::MapInfo))&&find(g.root,Command::Open,int(Panel::Directions)));
   lv_obj_scroll_to(g.mapViewport,0,60,LV_ANIM_OFF);const auto beforeX=lv_obj_get_scroll_x(g.mapViewport),beforeY=lv_obj_get_scroll_y(g.mapViewport);
   swipe(g.mapViewport,-6,-6);assert(lv_obj_get_scroll_x(g.mapViewport)>beforeX&&lv_obj_get_scroll_y(g.mapViewport)>beforeY&&g.panel==Panel::Map&&!g.inputPending);
   const auto stoppedX=lv_obj_get_scroll_x(g.mapViewport),stoppedY=lv_obj_get_scroll_y(g.mapViewport);for(unsigned n=0;n<10;++n)pump();
   assert(lv_obj_get_scroll_x(g.mapViewport)==stoppedX&&lv_obj_get_scroll_y(g.mapViewport)==stoppedY);
   const unsigned targetCell=world?58:40;
   auto* mainTarget=world?find(g.root,Command::MapCheckpoint,58):find(g.root,Command::MapCheckpoint,40);assert(mainTarget);
   lv_obj_scroll_to(g.mapViewport,std::max(0,int(targetCell%9)*48-160),std::max(0,int(targetCell/9)*48-72),LV_ANIM_OFF);tap(mainTarget);
   assert(g.panel==Panel::Travel&&g.travelCell==targetCell&&!g.inputPending);command(Command::Back,0,0);render();
   tap(find(g.root,Command::MapScale,8));assert(g.mapScale==56&&g.panel==Panel::Map);render();
   for(unsigned n=0;n<10;++n){command(Command::MapScale,-8,0);render();}assert(g.mapScale==24);
   for(unsigned n=0;n<10;++n){command(Command::MapScale,8,0);render();}assert(g.mapScale==72);
   assert(!std::memcmp(&s,&unchanged,sizeof(s)));

   // Every Lark cell owns only its own target, including discovered location icons.
   s.event={EncounterType::Clue,s.nextBattleId,3};sealState(s);const State larkUnchanged=s;
   hw_ui_init(&s,hooks);command(Command::TravelerAccept,0,0);render();auto* tile=find(g.root,Command::LarkPick,40);assert(tile);
   auto* larkViewport=lv_obj_get_parent(tile);
   for(unsigned cell=0;cell<81;++cell){auto* target=find(g.root,Command::LarkPick,cell);assert(target);
    assert(lv_obj_get_width(target)==44&&lv_obj_get_height(target)==44&&exact_click(target));
    assert(lv_color_eq(lv_obj_get_style_bg_color(target,0),lv_color_hex(map_terrain_color(cell))));
    assert(location_art(target)==(map_place(cell).kind!=MapPlaceKind::None));
    assert(has_cross(target)==!canEnterTile(s,cell%9,cell/9));++checks;
   }
   const int oldX=lv_obj_get_scroll_x(larkViewport);swipe(larkViewport,-7,0);
   assert(lv_obj_get_scroll_x(larkViewport)>oldX&&g.panel==Panel::LarkMap&&!g.inputPending);
   unsigned allowed=kNoIndex;for(unsigned cell=0;cell<81;++cell)if(cell!=40&&canEnterTile(s,cell%9,cell/9)){allowed=cell;break;}assert(allowed<81);
   tile=find(g.root,Command::LarkPick,allowed);lv_obj_scroll_to_view(tile,LV_ANIM_OFF);tap(tile);
   assert(g.panel==Panel::LarkConfirm&&g.larkDestination==allowed&&!g.inputPending);
   assert(!std::memcmp(&s,&larkUnchanged,sizeof(s)));command(Command::Back,0,0);render();assert(g.panel==Panel::LarkMap);

   // Fog hides towns, base and beacons even if their old visited flags remain.
   for(auto& r:s.world.revealed)r=0;s.chapter.repairAccepted=0;s.chapter.storySteps[0][0]=s.chapter.storySteps[1][0]=0;sealState(s);
   for(unsigned cell=0;cell<81;++cell)assert(map_place(cell).kind==MapPlaceKind::None);
   // The ordinary map never reveals hidden terrain through restriction marks.
   hw_ui_init(&s,hooks);open(Panel::Map);render();auto* fogCanvas=lv_obj_get_child(g.mapViewport,0);for(unsigned cell=0;cell<81;++cell)assert(!has_cross(lv_obj_get_child(fogCanvas,cell)));
   hw_ui_init(&s,hooks);open(Panel::LarkMap);render();
   if(world){s.chapter.storySteps[world-1][1]=1;const auto& q=chapterSurvey(world,1);assert(map_place(q.y*9+q.x).kind==MapPlaceKind::Survey);}
   else{s.chapter.repairAccepted=1;const auto& part=chapterPart(1,1);assert(part.x==2&&part.y==1&&map_place(11).kind==MapPlaceKind::Salvage);}
   sealState(s);render();tile=find(g.root,Command::LarkPick,31);lv_obj_scroll_to_view(tile,LV_ANIM_OFF);
   if(canEnterTile(s,4,3)){tap(tile);assert(g.panel==Panel::LarkConfirm&&g.larkDestination==31);}
  }
 }
 // Markers reflect automatic carriers, not whether a ride was explicitly
 // selected. KO, sleep, or removing the ability immediately blocks terrain.
 auto carrier=fixture(0);carrier.monsters[0].species=8;
 hw_ui_init(&carrier,hooks);open(Panel::Map);render();
 auto tile_at=[](unsigned cell){return lv_obj_get_child(lv_obj_get_child(g.mapViewport,0),cell);};
 assert(!preferred_ride()&&!has_cross(tile_at(43))&&!has_cross(tile_at(72)));
 const auto carrierBefore=carrier;carrier.monsters[0].hp=0;sealState(carrier);hw_ui_refresh();render();
 assert(has_cross(tile_at(43))&&has_cross(tile_at(72)));
 carrier=carrierBefore;carrier.monsters[0].sleeping=1;sealState(carrier);hw_ui_refresh();render();assert(has_cross(tile_at(43)));
 carrier=carrierBefore;hw_ui_refresh();render();assert(!has_cross(tile_at(43)));
 const auto readOnly=carrier;for(unsigned i=0;i<20;++i){hw_ui_refresh();render();}assert(!std::memcmp(&carrier,&readOnly,sizeof(carrier)));
 auto s=fixture(0);hw_ui_init(&s,hooks);for(unsigned y=1;y<=2;++y)for(unsigned x=1;x<=3;++x)assert(landscape_at(x,y)==Landscape::Desert);
 for(unsigned branch=1;branch<=2;++branch){s.chapter.branch=branch;s.chapter.repairAccepted=1;const auto& part=chapterPart(branch,1);
  assert(map_place(part.y*9+part.x).kind==MapPlaceKind::Salvage);
  s.world.x=branch==1?3:1;s.world.y=branch==1?1:6;s.world.inTown=0;sealState(s);close();render();
  assert(find(g.scene,Command::ChapterAction,int(ChapterOp::SearchPart)));
 }
 std::printf("PASS %u shared-grid cells across three worlds at410x502/368x448: terrain, fog, known quest pins, discovered locations, exact44px non-overlapping targets, actual two-axis pan/no inertia, Lark drag/tap targets, retained24..72 zoom/controls, desert adventure and legacy salvage search, unchanged saves/no haptics.\n",checks);
}
