#include "src/draw/lv_draw_image_private.h"
// Canonical ongoing effects stay step-based in the platform profile. These
// views only read them: the scene carries icons, the detail page carries counts.
static constexpr unsigned boost_items[4]={8,12,13,11};
static constexpr const char* boost_names[4]={"Trail Charm","Encounter Lure","Scholar Boost","Quiet Mist"};
static constexpr const char* boost_effects[4]={"2x steps","2x encounters","2x XP","Half encounters"};
bool boost_hud_visible(){for(unsigned i=0;i<4;++i)if((g.hooks.boost_seen&&g.hooks.boost_seen(i))||(g.hooks.boost_steps&&g.hooks.boost_steps(i)))return true;return false;}
bool boost_details_live(){return g.s&&g.panel==Panel::BoostInfo&&g.renderedPanel==Panel::BoostInfo&&!g.setupActive&&!g.listening&&!g.growthUntil&&!g.levels.count&&!g.s->pendingRecruitId&&g.s->battle.phase==BattlePhase::None&&g.s->event.type==EncounterType::None;}
bool boost_action_overlap(lv_obj_t* object,const lv_area_t& candidate){
 if(object==g.boostRow||lv_obj_has_flag(object,LV_OBJ_FLAG_HIDDEN))return false;
 if(lv_obj_has_flag(object,LV_OBJ_FLAG_CLICKABLE)&&!lv_obj_has_state(object,LV_STATE_DISABLED)){
  bool bound=false;for(unsigned n=0;n<lv_obj_get_event_count(object);++n){auto* descriptor=lv_obj_get_event_dsc(object,n);if(lv_event_dsc_get_cb(descriptor)==event){const auto* binding=static_cast<const Binding*>(lv_event_dsc_get_user_data(descriptor));bound=binding&&binding->command!=Command::BoostInfo;}}
  if(bound){lv_area_t area;lv_obj_get_coords(object,&area);if(lv_obj_check_type(object,&lv_image_class)){lv_point_t pivot{};lv_image_get_pivot(object,&pivot);lv_area_t pixels;lv_image_buf_get_transformed_area(&pixels,lv_obj_get_width(object),lv_obj_get_height(object),lv_image_get_rotation(object),lv_image_get_scale_x(object),lv_image_get_scale_y(object),&pivot);pixels.x1+=area.x1;pixels.x2+=area.x1;pixels.y1+=area.y1;pixels.y2+=area.y1;area=pixels;}if(candidate.x1<=area.x2&&area.x1<=candidate.x2&&candidate.y1<=area.y2&&area.y1<=candidate.y2)return true;}
 }
 for(unsigned n=0;n<lv_obj_get_child_count(object);++n)if(boost_action_overlap(lv_obj_get_child(object,n),candidate))return true;
 return false;
}
void layout_boost_strip(){
 if(!g.boostRow||g.panel==Panel::BoostInfo)return;
 unsigned count=0;for(unsigned i=0;i<4;++i)count+=g.boostWasSeen[i];
 const int visualWidth=count?int(count)*24-2:0,width=std::max(44,visualWidth);
 auto* parent=lv_obj_get_parent(g.boostRow);const int parentWidth=lv_obj_get_width(parent);
 lv_obj_set_width(g.boostRow,width);lv_obj_set_x(g.boostRow,std::max(0,parentWidth-width-8));
 unsigned visible=0;for(unsigned i=0;i<4;++i)if(g.boostIcons[i]){if(g.boostWasSeen[i]){lv_obj_remove_flag(g.boostIcons[i],LV_OBJ_FLAG_HIDDEN);lv_obj_set_pos(g.boostIcons[i],width-visualWidth+int(visible++)*24,0);}else lv_obj_add_flag(g.boostIcons[i],LV_OBJ_FLAG_HIDDEN);}
 if(!count){lv_obj_add_flag(g.boostRow,LV_OBJ_FLAG_HIDDEN);lv_obj_remove_flag(g.boostRow,LV_OBJ_FLAG_CLICKABLE);return;}
 lv_obj_remove_flag(g.boostRow,LV_OBJ_FLAG_HIDDEN);lv_obj_update_layout(g.root);lv_area_t area;lv_obj_get_coords(g.boostRow,&area);
 // Town buildings, map destinations and companion targets always win. The
 // compact art can remain visible when no clear 44px tap area is available.
 if(boost_action_overlap(g.root,area))lv_obj_remove_flag(g.boostRow,LV_OBJ_FLAG_CLICKABLE);else lv_obj_add_flag(g.boostRow,LV_OBJ_FLAG_CLICKABLE);
}
void patch_boost_hud(){
 if(!g.boostRow)return;
 const bool details=g.panel==Panel::BoostInfo;bool repack=false;
 for(unsigned i=0;i<4;++i){const unsigned left=g.hooks.boost_steps?g.hooks.boost_steps(i):0;const bool seen=(g.hooks.boost_seen&&g.hooks.boost_seen(i))||left;
  if(seen!=g.boostWasSeen[i]){g.boostWasSeen[i]=seen;repack=true;}
  if(left==g.boostValues[i]&&!repack)continue;
  g.boostValues[i]=left;
  if(details&&g.boostLabels[i]){char text[64];if(left)std::snprintf(text,sizeof(text),"%u walking steps left",left);else std::snprintf(text,sizeof(text),"%s",seen?"0 steps - used up":"0 steps - not used");if(std::strcmp(lv_label_get_text(g.boostLabels[i]),text))lv_label_set_text(g.boostLabels[i],text);lv_obj_set_style_text_color(g.boostLabels[i],lv_color_hex(left?Cream:Mint),0);}
  if(g.boostIcons[i]){lv_obj_set_style_image_recolor(g.boostIcons[i],lv_color_hex(0x929e9d),0);lv_obj_set_style_image_recolor_opa(g.boostIcons[i],left?LV_OPA_TRANSP:LV_OPA_COVER,0);lv_obj_set_style_image_opa(g.boostIcons[i],left?LV_OPA_COVER:150,0);}
 }
 if(!details&&repack)layout_boost_strip();
}
void boost_icon(lv_obj_t* parent,unsigned type,int x,int y,unsigned size){
 auto* icon=lv_image_create(parent);safe_image_source(icon,art::catalog_item_image(boost_items[type]));lv_image_set_pivot(icon,0,0);if(const auto* source=static_cast<const lv_image_dsc_t*>(lv_image_get_src(icon));source&&source->header.w)lv_image_set_scale(icon,size*256/source->header.w);lv_image_set_antialias(icon,false);lv_obj_set_pos(icon,x,y);lv_obj_remove_flag(icon,LV_OBJ_FLAG_CLICKABLE);g.boostIcons[type]=icon;
}
void draw_boost_hud(lv_obj_t* parent,int y){
 if(!boost_hud_visible())return;
 g.boostRow=box(parent,0,y,44,44,Ink);lv_obj_set_style_bg_opa(g.boostRow,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(g.boostRow,0,0);bind(g.boostRow,Command::BoostInfo);
 for(unsigned i=0;i<4;++i){boost_icon(g.boostRow,i,0,0,22);g.boostLabels[i]=nullptr;g.boostValues[i]=~0u;g.boostWasSeen[i]=false;}
 patch_boost_hud();layout_boost_strip();
}
void draw_boost_details(lv_obj_t* parent){
 g.boostRow=parent;lv_obj_update_layout(parent);const int width=lv_obj_get_content_width(parent),rowHeight=52;
 for(unsigned i=0;i<4;++i){auto* row=box(parent,4,int(i)*56,width-8,rowHeight,0x294443,4);boost_icon(row,i,8,12,32);auto* name=label(row,boost_names[i],48,2,width-64,Cream);lv_obj_set_style_text_font(name,&lv_font_montserrat_18,0);lv_label_set_long_mode(name,LV_LABEL_LONG_DOT);auto* effect=label(row,boost_effects[i],48,20,width-64,Mint);lv_obj_set_style_text_font(effect,&lv_font_montserrat_14,0);g.boostLabels[i]=label(row,"",48,35,width-64,Cream);lv_obj_set_style_text_font(g.boostLabels[i],&lv_font_montserrat_14,0);g.boostValues[i]=~0u;g.boostWasSeen[i]=false;}
 lv_obj_remove_flag(parent,LV_OBJ_FLAG_SCROLLABLE);patch_boost_hud();
}
