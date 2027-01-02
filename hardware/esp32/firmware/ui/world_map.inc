// One terrain grid for the world map and Lark's destination picker. Location
// artwork is decorative; exactly one non-overlapping action owns each square.
constexpr unsigned MapFog=0x273c40;
enum class MapPlaceKind {None,Town,Home,Beacon,Base,Survey,Salvage};
struct MapPlace {MapPlaceKind kind=MapPlaceKind::None;Command command=Command::MapCheckpoint;int a=0,b=0;};
int map_hud_height(){return boost_hud_visible()?86:54;}
int map_view_height(){return SCENE_H-58-map_hud_height();}
unsigned map_terrain_color(unsigned cell){
 if(!g.s->world.revealed[cell])return MapFog;
 const auto land=g.s->chapter.region?chapterLand(g.s->chapter.region,cell%9,cell/9):trailLand(cell%9,cell/9);
 static constexpr unsigned colors[]={0x6f8651,0x365d43,0x7b7971,0xb59c67,0x3e6c88,0x846b54,0x80558f};
 return colors[unsigned(land)];
}
MapPlace map_place(unsigned cell){
 const auto& s=*g.s;const bool revealed=s.world.revealed[cell];
 const unsigned branch=s.chapter.region?s.chapter.region:s.chapter.branch?s.chapter.branch:g.playerProfile.avatar?2:1;
 if(s.chapter.region){
  // Accepted quest coordinates are already known even if their terrain is fogged.
  for(unsigned i=0;i<5;++i){const auto& q=chapterSurvey(branch,i);
   if(s.chapter.storySteps[s.chapter.region-1][i]==1&&!(s.chapter.surveyFound[s.chapter.region-1]&(1u<<i))&&cell==q.y*9u+q.x)
    return {MapPlaceKind::Survey,Command::ChapterOpen,int(20+i),0};
  }
  if(!revealed)return {};
  if(cell==67)return {MapPlaceKind::Base,chapterAtBase(s)?Command::ChapterOpen:Command::MapCheckpoint,chapterAtBase(s)?2:67,0};
  for(unsigned i=0;i<5;++i){const auto& area=chapterArea(branch,i);if(cell!=area.y*9u+area.x)continue;
   const bool zoom=s.world.visited[cell]&&(s.chapter.areaCleared[s.chapter.region-1]&(1u<<i))&&cell!=s.world.y*9u+s.world.x;
   return {MapPlaceKind::Town,zoom?Command::MapCheckpoint:Command::ChapterOpen,zoom?int(cell):int(10+i),0};
  }
  return {};
 }
 if(s.chapter.repairAccepted)for(unsigned i=0;i<3;++i){const auto& part=chapterPart(branch,i);
  if(!(s.chapter.partsFound&(1u<<i))&&cell==part.y*9u+part.x)return {MapPlaceKind::Salvage,Command::ChapterTrack,int(i),1};
 }
 if(!revealed)return {};
 static constexpr unsigned townCells[]={13,43,65};
 for(unsigned i=0;i<3;++i)if(cell==townCells[i]&&s.world.townDiscovered[i])return {MapPlaceKind::Town,Command::MapTown,int(i),0};
 static constexpr unsigned checkpoints[]={40,19,16,67,70,46};
 for(unsigned checkpoint:checkpoints)if(cell==checkpoint&&s.world.visited[cell])return {cell==40?MapPlaceKind::Home:MapPlaceKind::Beacon,Command::MapCheckpoint,int(cell),0};
 return {};
}
lv_obj_t* map_viewport(lv_obj_t* parent,int x,int y,int w,int h){
 auto* viewport=box(parent,x,y,w,h,MapFog);
 lv_obj_add_flag(viewport,static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_PRESS_LOCK));
 lv_obj_remove_flag(viewport,static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER));
 lv_obj_set_scrollbar_mode(viewport,LV_SCROLLBAR_MODE_OFF);lv_obj_set_scroll_dir(viewport,LV_DIR_ALL);
 return viewport;
}
// Map panning follows both axes immediately, with no inertial work after release.
void map_pan(lv_event_t* e){
 auto* input=lv_event_get_indev(e);if(!input||g.ioBusy||!g.mapViewport)return;
 lv_point_t point;lv_indev_get_point(input,&point);const auto code=lv_event_get_code(e);
 if(code==LV_EVENT_PRESSED){g.mapPress=point;g.mapPanX=lv_obj_get_scroll_x(g.mapViewport);g.mapPanY=lv_obj_get_scroll_y(g.mapViewport);g.mapDragging=false;}
 if(code!=LV_EVENT_PRESSING)return;
 const int dx=point.x-g.mapPress.x,dy=point.y-g.mapPress.y;
 if(!g.mapDragging&&std::abs(dx)<8&&std::abs(dy)<8)return;
 g.mapDragging=true;
 lv_area_t area;lv_obj_get_coords(g.mapViewport,&area);lv_obj_get_transformed_area(g.mapViewport,&area,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);
 const int width=std::max(1,int(area.x2-area.x1+1));
 const int x=std::max(0,std::min(9*g.mapScale-W,g.mapPanX-dx*W/width));
 const int y=std::max(0,std::min(9*g.mapScale-map_view_height(),g.mapPanY-dy*W/width));
 lv_obj_scroll_to(g.mapViewport,x,y,LV_ANIM_OFF);
}
lv_obj_t* draw_map_tile(lv_obj_t* parent,unsigned cell,int stride,bool picker){
 const auto place=map_place(cell);const bool action=picker||place.kind!=MapPlaceKind::None;
 // The main map marks known blocked terrain; unexplored terrain stays hidden.
 // Lark retains its existing full destination eligibility preview.
 const bool can=(!picker&&!g.s->world.revealed[cell])||canEnterTile(*g.s,cell%9,cell/9);
 const int size=stride-4;
 auto* tile=action?button(parent,"",int(cell%9)*stride,int(cell/9)*stride,size,size,picker?Command::LarkPick:place.command,picker?int(cell):place.a,picker?0:place.b):box(parent,int(cell%9)*stride,int(cell/9)*stride,size,size,map_terrain_color(cell),5);
 lv_obj_set_ext_click_area(tile,0);
 lv_obj_set_style_bg_color(tile,lv_color_hex(map_terrain_color(cell)),0);
 lv_obj_set_style_border_width(tile,1,0);lv_obj_set_style_border_color(tile,lv_color_hex(0x72927a),0);
 if(action&&!picker)lv_obj_add_event_cb(tile,map_pan,LV_EVENT_ALL,nullptr);
 if(place.kind!=MapPlaceKind::None){
  if(place.kind==MapPlaceKind::Town||place.kind==MapPlaceKind::Home){
   auto* icon=lv_image_create(tile);safe_image_source(icon,&icons[static_cast<int>(Icon::Town)].d);
   lv_image_set_scale(icon,std::min(384,(size-6)*256/16));lv_image_set_antialias(icon,false);lv_obj_center(icon);lv_obj_remove_flag(icon,LV_OBJ_FLAG_CLICKABLE);
  }else{
   auto* icon=label(tile,place.kind==MapPlaceKind::Base?LV_SYMBOL_HOME:LV_SYMBOL_GPS,0,0,size,place.kind==MapPlaceKind::Salvage||place.kind==MapPlaceKind::Survey?0xf2c76c:Cream);
   lv_obj_set_style_text_align(icon,LV_TEXT_ALIGN_CENTER,0);lv_obj_center(icon);
  }
  if(place.kind==MapPlaceKind::Salvage||place.kind==MapPlaceKind::Survey)lv_obj_set_style_border_color(tile,lv_color_hex(0xf2c76c),0);
 }
 if(!can){
  auto* cross=label(tile,"X",place.kind==MapPlaceKind::None?0:size-15,place.kind==MapPlaceKind::None?0:1,place.kind==MapPlaceKind::None?size:14,0xf4a59a);
  lv_obj_set_style_text_font(cross,&lv_font_montserrat_14,0);lv_obj_set_style_text_align(cross,LV_TEXT_ALIGN_CENTER,0);
  if(place.kind==MapPlaceKind::None)lv_obj_center(cross);
 }
 if(cell==g.s->world.y*9u+g.s->world.x){
  lv_obj_set_style_border_color(tile,lv_color_hex(Cream),0);lv_obj_set_style_border_width(tile,3,0);
  // Center the location marker inside the actual tile; keep it decorative.
  auto* pin=lv_image_create(tile);safe_image_source(pin,&icons[static_cast<int>(Icon::Location)].d);
  lv_obj_center(pin);lv_image_set_antialias(pin,false);lv_obj_remove_flag(pin,LV_OBJ_FLAG_CLICKABLE);
 }
 return tile;
}
