// Towns retain the same world coordinates and service contracts. Artwork is
// decorative; all routes and touch targets use the explicit town layout.
Position town_object_position(unsigned object){auto p=hw::townBuilding(currentTown(*g.s),object);return {30+p.x*44,12+p.y*44};}
Position town_object_approach(unsigned object){if(winding_town())return city_position(city_route().buildings[object%4].approach);auto p=hw::townApproach(currentTown(*g.s),object);return {p.x,p.y};}
unsigned town_repair_stage(unsigned t){return g.hooks.town_repair_stage?std::min(4u,g.hooks.town_repair_stage(t)):!g.s->world.guardianDefeated[t]?0:hw::townRepairStage(*g.s,t);}
void town_sprite(lv_obj_t* parent,unsigned sprite,int x,int y,unsigned size,bool dim=false){const auto minute=g.s->wallMinute%1440;landscape_picture(parent,art::town_building(sprite),x,y,size,dim?95:minute<300||minute>=1200?60:0);}
void town_flash(lv_obj_t* image){
 if(!image){return;}
 lv_obj_set_style_image_recolor(image,lv_color_white(),0);
 lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,image);lv_anim_set_values(&a,210,0);lv_anim_set_duration(&a,220);
 lv_anim_set_exec_cb(&a,[](void* p,int32_t v){lv_obj_set_style_image_recolor_opa(static_cast<lv_obj_t*>(p),v,0);});lv_anim_start(&a);
}
void town_ground(unsigned town,unsigned repair,bool neighborhood=false){
 const bool night=g.s->wallMinute%1440<300||g.s->wallMinute%1440>=1200;
 landscape_picture(g.scene,art::town_ground_image(town),0,0,W);
 if(!repair){auto* shade=box(g.scene,0,0,W,SCENE_H,0x263933);lv_obj_set_style_bg_opa(shade,LV_OPA_40,0);}
 if(repair<2){for(unsigned n=0;n<7;++n){int x=n%2?39:280,y=106+(n%3)*42;box(g.scene,x,y,16,4,0x625f50);box(g.scene,x+5,y-3,8,5,0x87816a);}}
 if(repair<3){for(int x:{38,287}){box(g.scene,x,92,4,34,0x83623e);box(g.scene,x+28,92,4,34,0x83623e);box(g.scene,x,104,32,4,0xb29362);}}
 if(repair>=3)for(int x:{40,320}){box(g.scene,x,107,3,25,0x745538);box(g.scene,x-3,106,9,9,0xe2c36a);}
 if(repair>=4||neighborhood)for(unsigned i=0;i<9;++i){int x=i%2?294:42,y=109+(i%3)*42;box(g.scene,x+i%3*6,y,3,7,0x2e6547);box(g.scene,x+i%3*6-2,y-2,7,4,i%2?0xe0a7b4:0xe8d77b);}
 if(town==0){for(int x=128;x<248;x+=22){box(g.scene,x,77,2,16,0x765640);box(g.scene,x-3,80,8,6,repair?0xe2ad5d:0x796953);}}
 if(night){auto* shade=box(g.scene,0,0,W,SCENE_H,0x142944);lv_obj_set_style_bg_opa(shade,LV_OPA_30,0);}
}
void town_board(lv_obj_t* group,bool lit,unsigned width=88){
 const int w=width-8;box(group,8,38,5,36,0x60452e);box(group,width-16,38,5,36,0x60452e);box(group,4,15,w,46,lit?0x805b39:0x4d493d);
 for(unsigned i=0;i<(width<60?1u:3u);++i){int x=10+i*23;box(group,x,24,16,26,lit?0xe8ddb0:0x8a9187);box(group,x+6,26,3,3,0xb85c51);for(int y=34;y<47;y+=5)box(group,x+3,y,10,1,0x70685a);}
}
Position hearth_return(){auto p=hw::hearthReturn(g.hearthArea);return {p.x,p.y};}
void change_hearth_area(unsigned area){
 if(area>3||(!hw::hearthPassageOpen(*g.s,area)&&area))return;
 const unsigned previous=g.hearthArea;g.hearthArea=area;g.townFocus=-1;g.pathCount=g.pathCursor=0;g.arrival=Context::Arrival::None;
 auto p=area?hw::hearthReturn(area):hw::hearthGateApproach(previous);g.player={p.x,p.y};
 if(area){if(p.x==0)++g.player.x;else if(p.x==6)--g.player.x;else --g.player.y;}
 for(auto& f:g.followers){f=g.player;}
 close();g.dirty=true;
}
void draw_passage_art(lv_obj_t* hit,bool open,const char* name){
 landscape_picture(hit,art::town_prop(open?1:0),6,16,64);
 auto* tag=box(hit,0,0,76,20,0x152d32,3);auto* text=label(tag,name,2,2,72);lv_obj_set_style_text_font(text,&lv_font_montserrat_14,0);lv_obj_set_style_text_align(text,LV_TEXT_ALIGN_CENTER,0);town_decoration(hit);
}
void draw_hearth_gate(unsigned area,bool returning=false){
 auto p=returning?hw::hearthReturn(g.hearthArea):hw::hearthGate(area);const bool open=returning||hw::hearthPassageOpen(*g.s,area);
 const int x=std::max(0,std::min(W-76,10+p.x*44)),y=std::max(0,std::min(SCENE_H-80,p.y*44));
 auto* hit=box(g.scene,x,y,76,80,0);g.hearthGates[area]=hit;lv_obj_set_style_bg_opa(hit,LV_OPA_TRANSP,0);lv_obj_add_flag(hit,LV_OBJ_FLAG_CLICKABLE);bind(hit,Command::HearthGate,returning?0:area);
 draw_passage_art(hit,open,returning?"Home":area==1?"North":area==2?"East":"West");
}
void draw_town_party(){
 for(int i=int(g.s->partyCount)-1;i>=0;--i){auto p=g.followers[i];const auto pixel=actor_pixel(p);auto* hit=box(g.scene,pixel.x,pixel.y,44,44,0);g.townFollowers[i]=hit;lv_obj_set_style_bg_opa(hit,LV_OPA_TRANSP,0);auto* pet=companion_picture(hit,g.s->party[i],0,0,40);if(winding_town()){town_actor_outline(pet);}track_pet(pet,g.s->party[i]);lv_obj_add_flag(hit,LV_OBJ_FLAG_CLICKABLE);bind(hit,Command::PetTap,g.s->party[i]);}
 const auto hero=actor_pixel(g.player,true);
 if(winding_town()){g.townAvatar=box(g.scene,hero.x,hero.y,32,42,0);lv_obj_set_style_bg_opa(g.townAvatar,LV_OPA_TRANSP,0);lv_obj_add_flag(g.townAvatar,LV_OBJ_FLAG_OVERFLOW_VISIBLE);town_actor_outline(avatar_picture(g.townAvatar,g.playerProfile.avatar,0,0,32));town_decoration(g.townAvatar);}
 else{g.townAvatar=avatar_picture(g.scene,g.playerProfile.avatar,hero.x,hero.y,32);}
}
void draw_hearth_neighborhood(){
 town_ground(g.hearthArea-1,4,true);
 for(unsigned cottage=0;cottage<2;++cottage){const int x=cottage?250:30;auto* group=box(g.scene,x,12,88,88,0);lv_obj_set_style_bg_opa(group,LV_OPA_TRANSP,0);lv_obj_add_flag(group,LV_OBJ_FLAG_CLICKABLE);bind(group,Command::HearthCottage,cottage);g.hearthCottages[cottage]=group;town_sprite(group,g.hearthArea==2?7:g.hearthArea==3?11:14,0,0,88);}
 if(g.hearthArea==1){for(int x=38;x<106;x+=16)for(int y=236;y<292;y+=16){box(g.scene,x,y,13,10,0x765c3f);box(g.scene,x+4,y-3,5,7,0x9dbb66);}}
 if(g.hearthArea==2){for(int x:{40,282}){box(g.scene,x,244,45,12,0xa07e53);box(g.scene,x+5,256,5,18,0x604b34);box(g.scene,x+34,256,5,18,0x604b34);box(g.scene,x+18,238,12,6,0x99a5a0);}}
 if(g.hearthArea==3){box(g.scene,34,238,76,51,0x386c87);for(int y=246;y<287;y+=14)box(g.scene,42,y,57,2,0x7bbbc4);}
 for(unsigned id=(g.hearthArea-1)*2;id<g.hearthArea*2;++id)if(hw::hearthResidentPresent(*g.s,id)){
  const auto at=hearth_resident_position(id);auto* hit=box(g.scene,30+at.x*44,12+at.y*44-24,44,68,0);g.hearthResidents[id]=hit;lv_obj_set_style_bg_opa(hit,LV_OPA_TRANSP,0);lv_obj_add_flag(hit,LV_OBJ_FLAG_CLICKABLE);bind(hit,Command::HearthResidentTap,id);
  if(id%2)picture(hit,hw::hearthResidentSpecies(id),3,0,24,44);else tile(hit,"town",id==2?10:9,0,24,44);npc_bubble(hit,false);town_decoration(hit);
 }
 draw_town_party();draw_hearth_gate(0,true);hud_label(g.scene,hw::hearthAreaName(g.hearthArea),70,4,228,LV_TEXT_ALIGN_CENTER);
}
