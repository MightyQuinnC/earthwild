// Navigation terrain is deliberately abstract; adventure scenery is continuous.
enum class Landscape { Meadow, Forest, Mountain, Desert, Water, Town, Castle, Cave, Dungeon };
Landscape landscape_at(unsigned x,unsigned y){
 if((x==4&&(y==1||y==4))||(x==7&&y==4)||(x==2&&y==7))return Landscape::Town;
 if((x==7&&y==7)||(x==8&&y>=4))return Landscape::Water;
 const unsigned h=tileHabitat(x,y);
 return h==1?(x==8?Landscape::Mountain:Landscape::Desert):h==2?Landscape::Mountain:h==0&&((x+y)%3)?Landscape::Forest:Landscape::Meadow;
}
unsigned landscape_color(Landscape kind){
 const unsigned colors[]={0x7da469,0x346d55,0x788393,0xd5b370,0x497f9b,0xbda378,0x9296ae,0x72645c,0x655578};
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
 auto* image=lv_image_create(parent);lv_image_set_src(image,source);lv_image_set_pivot(image,0,0);lv_image_set_scale(image,size*256/source->header.w);lv_image_set_antialias(image,false);lv_obj_set_pos(image,x,y);lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);
 if(tint){lv_obj_set_style_image_recolor(image,lv_color_hex(0x18283f),0);lv_obj_set_style_image_recolor_opa(image,tint,0);}return image;
}
void scenery(lv_obj_t* p,int height,bool campsite=false){
 const auto local=landscape_at(g.s->world.x,g.s->world.y);
 const auto kind=campsite&&(local==Landscape::Town||local==Landscape::Castle)?Landscape::Meadow:local;
 const unsigned hour=g.s->wallMinute%1440/60;const bool night=hour<6||hour>=20,dusk=hour>=17&&hour<20;
 const int town=currentTown(*g.s);const unsigned region=town>=0?town:g.s->world.x>=6?1:g.s->world.y>=6?2:0;
 const bool dark=!atHome(*g.s)&&!g.s->world.guardianDefeated[region];
 const bool rain=!night&&((g.s->wallMinute/180+g.s->world.x*3+g.s->world.y)%9==0);
 const unsigned sky=night?0x12213d:dark?0x333e49:dusk?0xb77a87:rain?0x627d8c:0x79bfd9;
 const unsigned horizon=night?0x3d5672:dark?0x656f70:dusk?0xedbf95:rain?0xa1b6b5:0xc9e6d2;
 for(int band=0;band<16;++band){int y=band*height/16;box(p,0,y,W,(band+1)*height/16-y,mix_sky(sky,horizon,band,15));}
 const unsigned moon=night?0xeee6b8:dusk?0xf2c184:0xffe6ae;const unsigned spans[]={12,20,26,30,32,32,30,26,20,12};
 for(unsigned row=0;row<10;++row)box(p,278+(32-spans[row])/2,28+row*3,spans[row],3,moon);
 if(night)for(int i=0;i<13;++i)box(p,12+(i*61)%344,16+(i*29)%105,2,2,0xb1c7d4);
 const unsigned tint=dark?(night?135u:110u):night?88u:dusk?30u:rain?38u:0u;
 const bool home=atHome(*g.s)&&!campsite;
 const auto* scene=worldSceneImageFrames[home?0:static_cast<unsigned>(kind)];
 landscape_picture(p,scene,0,0,W,tint);
 if(campsite)landscape_picture(p,&campSceneImage,0,kind==Landscape::Water?54:0,W,tint/2);
 if(home)landscape_picture(p,&homeExteriorImage,122,70,124,tint);
 if(rain)for(int i=0;i<28;++i)box(p,(i*53)%366,15+(i*37)%(height-20),1,8,0xacc4cb);
 if(dark&&town>=0&&!campsite)hud_label(p,"A town waiting for its light",14,29,320);
}
void animate_position(lv_obj_t* o,int from,int to,bool horizontal){
 lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,o);lv_anim_set_values(&a,from,to);lv_anim_set_duration(&a,420);lv_anim_set_path_cb(&a,lv_anim_path_ease_in_out);
 lv_anim_set_exec_cb(&a,horizontal?+[](void* p,int32_t v){lv_obj_set_x(static_cast<lv_obj_t*>(p),v);}: +[](void* p,int32_t v){lv_obj_set_y(static_cast<lv_obj_t*>(p),v);});lv_anim_start(&a);
}
void draw_companions(bool camp=false){
 const unsigned featured=featuredPartySlot(*g.s);
 const auto position=[&](unsigned slot,unsigned lead){return slot==lead?0:slot<lead?slot+1:slot;};
 for(unsigned depth=1;depth<=g.s->partyCount;++depth){const unsigned rank=depth==g.s->partyCount?0:depth;
  for(unsigned slot=0;slot<g.s->partyCount;++slot){if(position(slot,featured)!=rank)continue;
   const auto idx=g.s->party[slot];const auto& m=g.s->monsters[idx];
   const int size=camp?(rank?96:144):(rank?116:168),x=rank==1?8:rank==2?(camp?264:244):(camp?112:96),y=camp?(rank?184:158):(rank?118:137);
   auto* hit=box(g.scene,x,y,size,size,0);lv_obj_set_style_bg_opa(hit,LV_OPA_TRANSP,0);lv_obj_add_flag(hit,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_flag(hit,LV_OBJ_FLAG_OVERFLOW_VISIBLE);bind(hit,Command::PetTap,idx);
   auto* im=companion_picture(hit,idx,0,0,size);track_pet(im,idx);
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
