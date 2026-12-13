// Navigation terrain is deliberately abstract; adventure scenery is continuous.
enum class Landscape { Meadow, Forest, Mountain, Desert, Water, Town, Castle, Cave, Dungeon };
Landscape landscape_at(unsigned x,unsigned y){
 if((x==4&&(y==1||y==4))||(x==7&&y==4)||(x==2&&y==7))return Landscape::Town;
 if(x==7&&y==1)return Landscape::Castle;
 if((x==1&&y==2)||(x==1&&y==5))return Landscape::Cave;
 if(x==4&&y==7)return Landscape::Dungeon;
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
void scene_tree(lv_obj_t* p,int x,int y,int size,unsigned color){
 box(p,x+size*4/10,y+size/2,size/5,size*3/4,0x493b33);
 gradient(p,x,y,size,size,color,0x203c36,size/3);
 gradient(p,x+size/7,y-size/3,size*5/7,size*4/5,color,0x315143,size/3);
}
void scenery(lv_obj_t* p,int height){
 const auto kind=landscape_at(g.s->world.x,g.s->world.y);
 const unsigned hour=g.s->wallMinute%1440/60;
 const bool night=hour<6||hour>=20,dusk=hour>=17&&hour<20;
 const int town=currentTown(*g.s);const unsigned region=town>=0?town:g.s->world.x>=6?1:g.s->world.y>=6?2:0;
 const bool dark=!atHome(*g.s)&&!g.s->world.guardianDefeated[region];
 const bool rain=!night&&((g.s->wallMinute/180+g.s->world.x*3+g.s->world.y)%9==0);
 unsigned sky=night?0x15243f:dark?0x343948:dusk?0xc48481:rain?0x657f8b:0x8dc7d0;
 unsigned ground=night?0x233b40:dark?0x3c4145:landscape_color(kind);
 gradient(p,0,0,W,height,sky,night?0x536780:dark?0x5b5a60:dusk?0xf2c494:0xd7e4ce);
 box(p,278,30,28,28,night?0xe5e5c0:dusk?0xf6d591:0xffe5ac,14);
 if(night){for(int i=0;i<13;++i)box(p,12+(i*61)%344,16+(i*29)%105,2,2,0xb1c7d4);}
 gradient(p,-35,height/3,245,120,night?0x344754:dark?0x474b51:0x769b90,ground,80);
 gradient(p,170,height/3+20,260,110,night?0x2c424c:dark?0x414749:0x699687,ground,90);
 gradient(p,0,height/2,W,height/2,ground,night?0x172d33:dark?0x252e34:0x324e43);
 // A widening path draws the eye towards the companions, with no board grid.
 for(int y=height/2;y<height;y+=5){const int width=24+(y-height/2)*3/2;box(p,(W-width)/2,y,width,5,night?0x3e4c51:dark?0x55524c:kind==Landscape::Desert?0xb89b68:0xa69b78);}
 if(kind==Landscape::Forest){for(int i=0;i<4;++i){scene_tree(p,-16+i*30,65+i*7,68,night?0x24433e:0x376b51);scene_tree(p,274+i*25,68-i*4,74,night?0x29483f:0x498260);}}
 if(kind==Landscape::Mountain||kind==Landscape::Desert){for(int i=0;i<5;++i){const int x=i*90-20,y=55+(i%2)*24;for(int j=0;j<9;++j)box(p,x+40-j*5,y+j*9,8+j*10,9,kind==Landscape::Desert?0xaf8c63:night?0x455164:0x778897);if(kind==Landscape::Mountain)box(p,x+34,y+16,22,8,night?0x9baaba:0xe2e5da);}for(int i=0;i<5;++i)gradient(p,(i*83)%350,160+(i%2)*45,30,17,0x889288,0x555e5d,7);}
 if(kind==Landscape::Water){gradient(p,0,height/2,W,height/2-35,night?0x264960:0x548fa7,night?0x193b50:0x306e91);for(int i=0;i<9;++i)box(p,(i*71)%330,height/2+12+(i*19)%70,26+(i%3)*14,2,night?0x4b6a7c:0x9cc5cb);}
 if(kind==Landscape::Town||kind==Landscape::Castle){
  for(int i=0;i<4;++i){int x=i<2?12+i*65:230+(i-2)*65,y=90+(i%2)*18;
   gradient(p,x,y,62,90,dark?0x52525b:0xbebaa4,dark?0x3c4147:0x8c9889);
   for(int j=0;j<5;++j)box(p,x+26-j*7,y-25+j*6,10+j*14,6,dark?0x3d3d4c:0x567782);
   box(p,x+14,y+25,12,16,dark?0x252d38:night?0xe7b96e:0xd9c891,2);
  }
  if(kind==Landscape::Castle){gradient(p,120,70,128,92,0x9ba2ab,0x646f80);for(int i=0;i<5;++i)box(p,122+i*25,56,14,25,0x9ba2ab);box(p,160,112,44,55,0x273643,20);}
  if(town>=0&&g.s->world.townRestored[town]){for(int i=0;i<8;++i){box(p,16+i*45,188+(i%2)*7,4,9,0x6da275);box(p,13+i*45,184+(i%2)*7,10,6,0xe2a7a4,3);}}
 }
 if(kind==Landscape::Cave||kind==Landscape::Dungeon){gradient(p,93,65,182,125,kind==Landscape::Cave?0x7a7a74:0x666077,0x3e454d,52);box(p,143,110,82,85,0x15242d,38);if(kind==Landscape::Dungeon){for(int i=0;i<4;++i)box(p,93+i*49,65,34,25,0x696378);box(p,135,152,6,16,0xe49e72);box(p,230,152,6,16,0xe49e72);}}
 if(rain){for(int i=0;i<28;++i)box(p,(i*53)%366,15+(i*37)%(height-20),1,10,0xacc4cb);}
 if(dark&&town>=0){label(p,"A town waiting for its light",14,29,320,0xb6b5b7);}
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
   const int size=rank?116:168,x=rank==1?8:rank==2?244:96,y=rank?118:137;
   auto* hit=box(g.scene,x,y,size,size,0);lv_obj_set_style_bg_opa(hit,LV_OPA_TRANSP,0);lv_obj_add_flag(hit,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_flag(hit,LV_OBJ_FLAG_OVERFLOW_VISIBLE);bind(hit,Command::PetTap,idx);
   auto* im=picture(hit,m.species,m.stage,0,0,size,false,m.sleeping?3:m.hunger>75?2:0);track_pet(im,idx);
   if(!m.hp){lv_obj_set_style_image_opa(im,110,0);label(hit,"KO",size/2-16,8,40,0xf1a3a7);}
   else if(m.sleeping)label(hit,"Zzz",size/2,4,44);
   else if(m.hp*3<stats(m).hp)label(hit,"!",size/2,4,20,0xf1a3a7);
   else if(m.hunger>65)label(hit,":(",size/2,4,28,0xe9c38f);
   else if((g.s->wallMinute/180+g.s->world.x*3+g.s->world.y)%9==0)label(hit,kSpecies[m.species].family==Family::Ember?":(":":)",size/2,4,28,0xc7e4eb);
   else if(camp||m.bond>80)label(hit,":)",size/2,4,28,0xf1d493);
   if(!rank){g.petImage=im;char info[80];std::snprintf(info,sizeof(info),"%s  Lv %u  HP %u%s",m.nickname,m.level,m.hp,!m.hp?"  KO":"");auto* n=label(g.scene,info,32,SCENE_H-24,W-64);lv_obj_set_style_text_align(n,LV_TEXT_ALIGN_CENTER,0);}
   if(rank){char hp[48];std::snprintf(hp,sizeof(hp),"HP %u%s",m.hp,!m.hp?"  KO":m.sleeping?"  Zzz":"");auto* h=label(g.scene,hp,rank==1?8:274,254,86);lv_obj_set_style_text_align(h,LV_TEXT_ALIGN_CENTER,0);}
   if(g.featureTransitionUntil>lv_tick_get()){
    const auto old=position(slot,g.previousFeaturedSlot);int oldX=old==1?8:old==2?244:96,oldY=old?118:137;
    animate_position(hit,oldX,x,true);animate_position(hit,oldY,y,false);
   }
  }
 }
}
