// Street geometry is shared by floor rendering, collision, walking and arrivals.
struct TownFloorCache{lv_image_dsc_t image{};unsigned key=~0u;unsigned short pixels[368*314];};
TownFloorCache* townFloor=nullptr;
const lv_image_dsc_t* winding_floor(unsigned town,unsigned repair){
 const auto light=skyLighting(g.s->wallMinute,false,!g.s->world.guardianDefeated[town]);
 const unsigned key=(town<<24)|(unsigned(g.monsterDistrict)<<20)|(repair<<12)|light.tint;
 if(!townFloor){
#ifdef ESP_PLATFORM
  void* memory=heap_caps_malloc(sizeof(TownFloorCache),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
  void* memory=std::malloc(sizeof(TownFloorCache));
#endif
  if(!memory){return nullptr;}townFloor=::new(memory)TownFloorCache;
 }
 if(townFloor->key==key){return &townFloor->image;}
 const auto* painting=art::town_district_ground(town,g.monsterDistrict);
 if(!painting){return nullptr;}
 lv_image_cache_drop(&townFloor->image);
 const unsigned fade=std::min(38u,light.tint/3);
 for(unsigned y=0;y<314;++y)for(unsigned x=0;x<368;++x){
  const unsigned sx=x*painting->header.w/368,sy=y*painting->header.h/314;
  const auto* bytes=painting->data+sy*painting->header.stride+sx*2;
  const unsigned color=bytes[0]|unsigned(bytes[1])<<8;
  unsigned red=(color>>11)&31,green=(color>>5)&63,blue=color&31;
  // Repairs brighten neglected streets; pixel clusters and paving remain intact.
  if(repair<3){const unsigned grey=(red*2+green+blue*2)/6;const unsigned dull=repair==0?34:repair==1?24:12;
   red=(red*(100-dull)+grey*dull)/100;green=(green*(100-dull)+grey*2*dull)/100;blue=(blue*(100-dull)+grey*dull)/100;
  }
  red=red*(100-fade)/100;green=green*(100-fade)/100;blue=std::min(31u,blue*(100-fade)/100+fade/14);
  townFloor->pixels[y*368+x]=(red<<11)|(green<<5)|blue;
 }
 auto& im=townFloor->image;im={};im.header.magic=LV_IMAGE_HEADER_MAGIC;im.header.cf=LV_COLOR_FORMAT_RGB565;im.header.w=368;im.header.h=314;im.header.stride=736;im.data_size=sizeof(townFloor->pixels);im.data=reinterpret_cast<const unsigned char*>(townFloor->pixels);townFloor->key=key;return &im;
}
void winding_floor_tap(lv_event_t* e){
 if(g.ioBusy||g.panel!=Panel::None||!winding_town()||lv_event_get_code(e)!=LV_EVENT_CLICKED){return;}
 auto* in=lv_event_get_indev(e);if(!in){return;}lv_point_t point;lv_indev_get_point(in,&point);lv_area_t area;lv_obj_get_coords(g.scene,&area);lv_obj_get_transformed_area(g.scene,&area,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);
 const int x=(point.x-area.x1)*W/std::max(1,int(area.x2-area.x1+1)),y=(point.y-area.y1)*SCENE_H/std::max(1,int(area.y2-area.y1+1));
 int best=100000;Position target=g.player;for(int gy=0;gy<14;++gy)for(int gx=0;gx<16;++gx){if(town_blocked(gx,gy)){continue;}auto p=hw::townPixel({gx,gy});int distance=(p.x-x)*(p.x-x)+(p.y-y)*(p.y-y);if(distance<best){best=distance;target={gx,gy};}}
 if(best<48*48){input_command(Command::TownTap,target.x,target.y);}
}
lv_obj_t* winding_hit(const hw::TownPlace& p,Command action,int arg=0){auto* group=box(g.scene,p.x,p.y,std::max(44,p.w),std::max(44,p.h),0);lv_obj_set_style_bg_opa(group,LV_OPA_TRANSP,0);lv_obj_add_flag(group,LV_OBJ_FLAG_CLICKABLE);bind(group,action,arg);return group;}
void winding_prop(unsigned id,int x,int y,unsigned size){landscape_picture(g.scene,art::town_prop(id),x,y,size);}
void town_nameplate(lv_obj_t* parent,const char* name){
 char shortName[24]{};unsigned length=0;while(name[length]&&name[length]!=' '&&length<sizeof(shortName)-1){shortName[length]=name[length];++length;}
 auto* tag=box(parent,2,2,72,20,0x152d32,3);lv_obj_set_style_border_color(tag,lv_color_hex(0xf1dfae),0);lv_obj_set_style_border_width(tag,1,0);
 auto* text=label(tag,shortName,2,2,68);lv_obj_set_style_text_align(text,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_style_text_font(text,&lv_font_montserrat_14,0);lv_obj_set_style_text_color(text,lv_color_hex(0xfff7db),0);
 lv_obj_add_flag(parent,LV_OBJ_FLAG_OVERFLOW_VISIBLE);town_decoration(parent);
}
void draw_winding_town(){
 const unsigned t=currentTown(*g.s),repair=town_repair_stage(t);const auto& r=city_route();const int sceneTown=t+(g.monsterDistrict?10:0);
 if(g.town!=sceneTown){g.town=sceneTown;if(!g.districtTransition){g.player=city_position(r.entry);for(auto& f:g.followers){f=g.player;}g.pathCount=g.pathCursor=0;}g.districtTransition=false;g.townFocus=-1;}
 landscape_picture(g.scene,winding_floor(t,repair),0,0,W);
 auto* floor=box(g.scene,0,0,W,SCENE_H,0);lv_obj_set_style_bg_opa(floor,LV_OPA_TRANSP,0);lv_obj_add_flag(floor,static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_PRESS_LOCK));lv_obj_add_event_cb(floor,winding_floor_tap,LV_EVENT_CLICKED,nullptr);
 const bool damaged=repair<3;
 for(unsigned i=0;i<4;++i){if(g.monsterDistrict&&(i!=2||t!=0)){continue;}const auto& p=r.buildings[i];auto* group=winding_hit(p,Command::TownObjectTap,i);g.townObjects[i]=group;
  if(g.monsterDistrict){landscape_picture(group,art::town_monster_building(t,i,damaged),0,0,p.w);}
  else if(i==3){landscape_picture(group,art::town_service(0),0,0,p.w,repair<3?35:0);}else{const unsigned sprite=i==0?t*4:i==1?t*4+1:t==0?2:t==1?7:11;landscape_picture(group,damaged?art::town_damaged_building(sprite):art::town_building(sprite),0,0,p.w);}
  town_decoration(group);
  if(i==2&&g.monsterDistrict){hud_label(group,"Arena",0,std::max(0,p.h-23),p.w,LV_TEXT_ALIGN_CENTER);}
  if(damaged&&i<3){if(repair==2){winding_prop(5,p.x+p.w-28,p.y+22,36);}else{winding_prop(4,p.x+p.w-22,p.y+p.h-22,28);}}
 }
 if(!g.monsterDistrict&&t>0){const auto&p=r.wreck;if(hw::heroTravelBranch(g.playerProfile.avatar,t)){g.townWreck=winding_hit(p,Command::TownWreckTap);g.townWreckImage=landscape_picture(g.townWreck,(g.s->chapter.repairAccepted&&g.s->chapter.repairStage?art::chapterTwoProp(g.s->chapter.branch,4,g.s->chapter.repairStage-1):art::town_building(t==1?12:13)),0,0,p.w);town_decoration(g.townWreck);}}
 if(g.monsterDistrict&&repair>=4){const auto&p=r.hall;g.townHall=winding_hit(p,Command::TownHallTap);landscape_picture(g.townHall,g.monsterDistrict?art::town_monster_building(t,3,false):art::town_building(t*4+3),0,0,p.w);town_decoration(g.townHall);}
 else if(g.monsterDistrict&&repair>=2){winding_prop(6,r.hall.x,r.hall.y,r.hall.w);tile(g.scene,"town",9,r.hall.x+8,r.hall.y+20,26);picture(g.scene,hw::monsterResidentSpecies(t,0),3,r.hall.x+37,r.hall.y+24,26);}
 if(repair>=4){for(unsigned i=0;i<4;++i){if(g.monsterDistrict&&(i!=2||t!=0)){continue;}const auto& p=r.buildings[i];winding_prop(7,p.x+p.w-28,p.y+p.h-13,30);}}
 if(!g.monsterDistrict&&t==2){const auto&p=r.shrine;auto* shrine=winding_hit(p,Command::ShrineTap);landscape_picture(shrine,art::town_service(1),0,0,p.w,repair<3?35:0);town_decoration(shrine);}
 // Passage and its approach sit on the same route used by B and automatic arrivals.
 g.districtDoor=winding_hit(r.passage,Command::DistrictDoor);draw_passage_art(g.districtDoor,repair>0,"Passage");
 for(unsigned i=0;i<2;++i){const auto p=hw::townPixel(r.npcs[i]);hw::TownPlace at{p.x-38,p.y-66,76,68,{}};auto* group=winding_hit(at,Command::TownObjectTap,4+i);g.townObjects[4+i]=group;
  if(g.monsterDistrict){town_actor_outline(picture(group,hw::monsterResidentSpecies(t,i),3,16,24,44));}else{tile(group,"town",9+i,16,24,44);town_actor_outline(lv_obj_get_child(group,-1));}town_nameplate(group,g.monsterDistrict?hw::monsterResidentName(t,i):hw::discoveryHint((2+t*2+i)*4).speaker);
 }
 if(g.monsterDistrict&&!guardianRecruited(*g.s,t)){const auto p=hw::townPixel(r.guardian);hw::TownPlace at{p.x-38,p.y-72,76,74,{}};g.townGuardian=winding_hit(at,Command::TownObjectTap,6);town_actor_outline(picture(g.townGuardian,guardianSpecies(t),3,12,18,52));static const char* names[]={"Mallow","Ticktock","Ruckus"};auto* name=box(g.townGuardian,0,0,76,18,0x152d32,2);auto* text=label(name,names[t],2,1,72);lv_obj_set_style_text_align(text,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_style_text_font(text,&lv_font_montserrat_14,0);lv_obj_add_flag(g.townGuardian,LV_OBJ_FLAG_OVERFLOW_VISIBLE);town_decoration(g.townGuardian);}
 if(hw::townAtPeace(*g.s,t)){const auto p=hw::townPixel(r.visitor);hw::TownPlace at{p.x-22,p.y-46,44,48,{}};g.districtVisitor=winding_hit(at,Command::TownVisitorTap);if(g.monsterDistrict){tile(g.districtVisitor,"town",9,0,0,44);town_actor_outline(lv_obj_get_child(g.districtVisitor,-1));}else{town_actor_outline(picture(g.districtVisitor,hw::monsterResidentSpecies(t,0),3,0,0,44));}town_decoration(g.districtVisitor);}
 draw_town_party();
 for(auto* target:g.townObjects){if(target){lv_obj_move_foreground(target);}}
 for(auto* target:{g.townHall,g.townWreck,g.districtDoor,g.districtVisitor,g.townGuardian}){if(target){lv_obj_move_foreground(target);}}
 // Labels never cover the central street or the people.
 auto* sign=box(g.scene,82,0,204,23,0x354b48,2);hud_label(sign,hw::districtName(t,g.monsterDistrict),0,1,204,LV_TEXT_ALIGN_CENTER);lv_obj_set_style_text_font(lv_obj_get_child(sign,0),&lv_font_montserrat_14,0);
}
