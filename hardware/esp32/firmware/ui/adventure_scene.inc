// Navigation terrain is deliberately abstract; adventure scenery is continuous.
enum class Landscape { Meadow, Forest, Mountain, Desert, Water, Town, Castle, Cave, Dungeon, Toxic };
Landscape landscape_at(unsigned x,unsigned y){
 const auto land=trailLand(x,y);return land==TrailLand::Toxic?Landscape::Toxic:static_cast<Landscape>(land);
}
unsigned landscape_color(Landscape kind){
 const unsigned colors[]={0x7da469,0x346d55,0x788393,0xd5b370,0x497f9b,0xbda378,0x9296ae,0x72645c,0x655578,0x80558f};
 return colors[static_cast<unsigned>(kind)];
}
lv_obj_t* gradient(lv_obj_t* p,int x,int y,int w,int h,unsigned top,unsigned bottom,int radius=0){
 auto* o=box(p,x,y,w,h,top,radius);lv_obj_set_style_bg_grad_color(o,lv_color_hex(bottom),0);lv_obj_set_style_bg_grad_dir(o,LV_GRAD_DIR_VER,0);
 lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);return o;
}
unsigned mix_sky(unsigned a,unsigned b,unsigned step,unsigned total){
 unsigned out=0;for(unsigned shift:{0u,8u,16u}){const unsigned first=(a>>shift)&255,last=(b>>shift)&255;out|=((first*(total-step)+last*step)/total)<<shift;}return out;
}
lv_obj_t* landscape_picture(lv_obj_t* parent,const lv_image_dsc_t* source,int x,int y,unsigned size,unsigned tint=0){
 auto* image=lv_image_create(parent);lv_obj_set_pos(image,x,y);lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);if(!source||!source->header.w){safe_image_source(image,nullptr);return image;}safe_image_source(image,source);lv_image_set_pivot(image,0,0);lv_image_set_scale(image,size*256/source->header.w);lv_image_set_antialias(image,false);lv_obj_set_pos(image,x,y);lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);
 if(tint){lv_obj_set_style_image_recolor(image,lv_color_hex(0x18283f),0);lv_obj_set_style_image_recolor_opa(image,tint,0);}return image;
}
void scenery(lv_obj_t* p,int height,bool campsite=false){
 const auto local=landscape_at(g.s->world.x,g.s->world.y);
 const auto kind=campsite&&(local==Landscape::Town||local==Landscape::Castle)?Landscape::Meadow:local;
 const unsigned minute=g.s->wallMinute%1440;const bool night=minute<300||minute>=1200;
 const int town=currentTown(*g.s);const unsigned region=town>=0?town:g.s->world.x>=6?1:g.s->world.y>=6?2:0;
 const bool dark=!atHome(*g.s)&&!g.s->world.guardianDefeated[region];
 const bool rain=!night&&((g.s->wallMinute/180+g.s->world.x*3+g.s->world.y)%9==0);
 const auto light=skyLighting(minute,rain,dark);const unsigned sky=light.sky,horizon=light.horizon;
 for(int band=0;band<16;++band){int y=band*height/16;box(p,0,y,W,(band+1)*height/16-y,mix_sky(sky,horizon,band,15));}
 const unsigned moon=light.sun;const unsigned spans[]={12,20,26,30,32,32,30,26,20,12};
 for(unsigned row=0;row<10;++row)box(p,278+(32-spans[row])/2,28+row*3,spans[row],3,moon);
 if(night)for(int i=0;i<13;++i)box(p,12+(i*61)%344,16+(i*29)%105,2,2,0xb1c7d4);
 const unsigned tint=light.tint;
 const bool home=atHome(*g.s)&&!campsite;
 const auto* scene=kind==Landscape::Toxic?art::toxic_landscape():worldSceneImageFrames[home?0:static_cast<unsigned>(kind)];
 landscape_picture(p,scene,0,0,W,tint);
 if(campsite)landscape_picture(p,&campSceneImage,0,kind==Landscape::Water?54:0,W,tint/2);
 if(home)landscape_picture(p,&homeExteriorImage,122,70,124,tint);
 if(rain)for(int i=0;i<28;++i)box(p,(i*53)%366,15+(i*37)%(height-20),1,8,0xacc4cb);
 if(dark&&town>=0&&!campsite&&!boost_hud_visible())hud_label(p,"A town waiting for its light",14,29,320);
}
void animate_position(lv_obj_t* o,int from,int to,bool horizontal){
 lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,o);lv_anim_set_values(&a,from,to);lv_anim_set_duration(&a,420);lv_anim_set_path_cb(&a,lv_anim_path_ease_in_out);
 lv_anim_set_exec_cb(&a,horizontal?+[](void* p,int32_t v){lv_obj_set_x(static_cast<lv_obj_t*>(p),v);}: +[](void* p,int32_t v){lv_obj_set_y(static_cast<lv_obj_t*>(p),v);});lv_anim_start(&a);
}
lv_point_t riding_anchor(const Monster& m){
 // Coordinates in the unchanged 96px monster frames. Aquatic bodies have
 // very different silhouettes: Cogglefin's raised tail is not its back,
 // Bytebat's ears are not its head, and hat stems/crowns are not seats.
 // These calibrated points are compiled data; animation never reads/scans SD.
 struct Seat{unsigned char x,y;};
 static constexpr Seat seats[kSpeciesCount][3]={
  {{48,24},{48,24},{48,24}}, // Dewdrop (not a mount)
  {{48,24},{48,24},{48,24}}, // Spriggle (not a mount)
  {{48,24},{48,24},{48,24}}, // Mossmellow
  {{48,24},{48,24},{48,24}}, // Bellibloom
  {{48,24},{48,24},{48,30}}, // Bramblebuck: below adult antlers
  {{48,24},{48,24},{48,24}}, // Wickwyrm
  {{48,24},{48,29},{48,24}}, // Coalcoat: young forehead
  {{48,24},{48,24},{48,24}}, // Kilnram
  {{48,32},{48,37},{48,27}}, // Abacrab: head / abacus frame
  {{48,34},{48,46},{48,45}}, // Bytebat: between the ears
  {{48,26},{48,26},{48,20}}, // Socktopus: soft head
  {{48,24},{48,24},{48,24}}, // Turnipunk
  {{48,29},{48,31},{48,31}}, // Jellyjester: hat, below its stem
  {{55,36},{56,28},{58,31}}, // Lanternoodle: head, below antennae
  {{52,41},{54,40},{50,55}}, // Cogglefin: actual back, below the raised tail
  {{48,35},{48,24},{48,24}}, // Hushmallow: baby fleece
  {{48,24},{48,24},{48,24}}, // Prismantler
  {{54,43},{49,29},{49,40}}, // Orbitoad: head, below the orbiting pebbles
  {{48,24},{48,24},{48,24}}, // Aurorook
  {{48,24},{48,24},{48,24}}, // Wishmane
  {{48,46},{48,37},{52,32}}, // Nythera: shoulders, not horns or wings
  {{45,31},{48,37},{48,35}}  // Silverdrop: jelly, below the crest
 };
 if(m.species>=kSpeciesCount)return {48,24};
 const auto seat=seats[m.species][std::min(3u,std::max(1u,unsigned(m.stage)))-1];return {seat.x,seat.y};
}
bool rider_image_ready(lv_obj_t* image){
 const auto* source=lv_image_get_src(image);
 if(!source||lv_image_src_get_type(source)!=LV_IMAGE_SRC_VARIABLE)return false;
 const auto* frame=static_cast<const lv_image_dsc_t*>(source);
 return frame->header.w==96&&frame->header.h==96&&frame->data&&frame->data_size;
}
void position_rider(lv_obj_t* mount){
 if(!g.riderImage)return;
 if(lv_obj_has_flag(mount,LV_OBJ_FLAG_HIDDEN)||!rider_image_ready(mount)||!rider_image_ready(g.riderImage)){
  lv_obj_add_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN);return;
 }
 lv_obj_remove_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN);
 lv_point_t pivot{};lv_image_get_pivot(mount,&pivot);
 const double angle=lv_image_get_rotation(mount)*3.14159265358979323846/1800.0;
 const double x=(g.riderAnchor.x-pivot.x)*lv_image_get_scale_x(mount)/256.0;
 const double y=(g.riderAnchor.y-pivot.y)*lv_image_get_scale_y(mount)/256.0;
 const int seatX=std::lround(lv_obj_get_style_x(mount,0)+lv_obj_get_style_translate_x(mount,0)+pivot.x+x*std::cos(angle)-y*std::sin(angle));
 const int seatY=std::lround(lv_obj_get_style_y(mount,0)+lv_obj_get_style_translate_y(mount,0)+pivot.y+x*std::sin(angle)+y*std::cos(angle));
 // The hero rotates about the seat itself. Breathing, walk lift and jiggle
 // move that point with the mount, even though the hero's lean is subtler.
 const int nextX=seatX-g.riderPivot.x,nextY=seatY-g.riderPivot.y;
 if(lv_obj_get_style_x(g.riderImage,0)!=nextX)lv_obj_set_x(g.riderImage,nextX);
 if(lv_obj_get_style_y(g.riderImage,0)!=nextY)lv_obj_set_y(g.riderImage,nextY);
}
void draw_companions(bool camp=false){
 const unsigned carrier=camp?kNoIndex:current_ride();const unsigned featured=featuredPartySlot(*g.s);
 const auto position=[&](unsigned slot,unsigned lead){return slot==lead?0:slot<lead?slot+1:slot;};
 for(unsigned depth=1;depth<=g.s->partyCount;++depth){const unsigned rank=depth==g.s->partyCount?0:depth;
  for(unsigned slot=0;slot<g.s->partyCount;++slot){if(position(slot,featured)!=rank)continue;
   const auto idx=g.s->party[slot];const auto& m=g.s->monsters[idx];
   const int size=camp?(rank?96:144):(rank?116:168),x=rank==1?8:rank==2?(camp?264:244):(camp?112:96),y=camp?(rank?184:158):(rank?118:137);
   auto* hit=box(g.scene,x,y,size,size,0);lv_obj_set_style_bg_opa(hit,LV_OPA_TRANSP,0);lv_obj_add_flag(hit,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_flag(hit,LV_OBJ_FLAG_OVERFLOW_VISIBLE);bind(hit,Command::PetTap,idx);
   auto* im=companion_picture(hit,idx,0,0,size);track_pet(im,idx);
   if(idx==carrier){
    const int heroSize=size*96/168;lv_obj_add_event_cb(hit,[](lv_event_t* e){lv_event_set_ext_draw_size(e,64);},LV_EVENT_REFR_EXT_DRAW_SIZE,nullptr);lv_obj_refresh_ext_draw_size(hit);
    g.riderIndex=idx;g.riderAnchor=riding_anchor(m);g.riderPivot={48,67};
    g.riderImage=landscape_picture(hit,art::rider(g.profileLoaded?g.playerProfile.avatar:0),0,0,heroSize);lv_image_set_pivot(g.riderImage,g.riderPivot.x,g.riderPivot.y);position_rider(im);
   }
   if(!m.hp){lv_obj_set_style_image_opa(im,110,0);hud_label(hit,"KO",size/2-16,8,40);}
   if(!rank){g.petImage=im;char info[80];std::snprintf(info,sizeof(info),"%s  Lv %u  HP %u%s",m.nickname,m.level,m.hp,!m.hp?"  KO":"");hud_label(g.scene,info,8,SCENE_H-24,W-16,LV_TEXT_ALIGN_CENTER);}
   if(rank){char hp[48];std::snprintf(hp,sizeof(hp),"HP %u%s",m.hp,!m.hp?"  KO":"");hud_label(g.scene,hp,rank==1?8:274,camp?282:254,86,LV_TEXT_ALIGN_CENTER);}
   if(g.featureTransitionUntil>lv_tick_get()){
    const auto old=position(slot,g.previousFeaturedSlot);int oldX=old==1?8:old==2?(camp?264:244):(camp?112:96),oldY=camp?(old?184:158):(old?118:137);
    animate_position(hit,oldX,x,true);animate_position(hit,oldY,y,false);
   }
  }
 }
}
