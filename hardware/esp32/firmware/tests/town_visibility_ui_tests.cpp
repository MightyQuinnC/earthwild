#define main prior_district_tests
#include "town_district_ui_tests.cpp"
#undef main
void outline_geometry(lv_obj_t* group){
 lv_obj_update_layout(group);lv_obj_t* original=nullptr;unsigned outlined=0;for(unsigned n=0;n<lv_obj_get_child_count(group);++n){auto* p=lv_obj_get_child(group,n);if(lv_obj_check_type(p,&lv_image_class)&&lv_obj_get_style_image_recolor_opa(p,0)!=LV_OPA_COVER){original=p;}}
 assert(original);for(unsigned n=0;n<lv_obj_get_child_count(group);++n){auto* p=lv_obj_get_child(group,n);if(!lv_obj_check_type(p,&lv_image_class)||p==original){continue;}assert(!lv_obj_has_flag(p,LV_OBJ_FLAG_CLICKABLE));assert(lv_image_get_src(p)==lv_image_get_src(original));assert(lv_image_get_scale_x(p)==lv_image_get_scale_x(original));assert(std::abs(lv_obj_get_x(p)-lv_obj_get_x(original))+std::abs(lv_obj_get_y(p)-lv_obj_get_y(original))==2);++outlined;}assert(outlined==4);
}
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 for(unsigned town=0;town<3;++town)for(bool monsters:{false,true}){
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;const unsigned x[]={4,7,2},y[]={1,4,7};s.world.x=x[town];s.world.y=y[town];s.world.inTown=1;for(unsigned t=0;t<3;++t){s.world.guardianDefeated[t]=s.world.townDiscovered[t]=1;s.world.revealed[y[t]*9+x[t]]=s.world.visited[y[t]*9+x[t]]=1;}s.quests[town].completions=14;sealState(s);const auto before=s;hw_ui_init(&s,{});g.playerProfile.avatar=town==2?1:0;render();if(monsters){change_district();render();}
 const auto* ground=winding_floor(town,4);const auto decodeCount=art::codec::decode_count;assert(winding_floor(town,4)==ground&&art::codec::decode_count==decodeCount);outline_geometry(g.townAvatar);for(unsigned n=4;n<6;++n){outline_geometry(g.townObjects[n]);auto* tag=lv_obj_get_child(g.townObjects[n],-1);assert(lv_obj_get_width(tag)==72&&lv_obj_get_x(tag)>=0&&lv_obj_get_x(tag)+72<=lv_obj_get_width(g.townObjects[n]));assert(lv_obj_get_child_count(tag)==1);auto* name=lv_obj_get_child(tag,0);assert(lv_obj_check_type(name,&lv_label_class));assert(!std::strchr(lv_label_get_text(name),' '));assert(lv_obj_get_style_text_font(name,0)==&lv_font_montserrat_14);}
 shot(d,pixels,town,monsters?"contrast-monsters-day":"contrast-humans-day");assert(!std::memcmp(&before,&s,sizeof(s)));
 s.wallMinute=1380;sealState(s);const auto night=s;render();outline_geometry(g.townAvatar);shot(d,pixels,town,monsters?"contrast-monsters-night":"contrast-humans-night");assert(!std::memcmp(&night,&s,sizeof(s)));
 }
 puts("PASS six districts day/night: matching two-pixel sprite outlines share cached art, unclipped single-font NPC labels, cached subdued ground, unchanged save");
}
