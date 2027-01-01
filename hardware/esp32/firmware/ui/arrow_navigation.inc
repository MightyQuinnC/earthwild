// A reserved, static footer provides a touch alternative to every swipe surface.
// Arrow directions describe destinations; existing gesture directions are kept.
enum class ArrowSurface {None,Pages,Monster,Settings,Journal,Quests,Wifi,Showcase,Map,Scroll};
bool panel_content_paged(){
 return !(g.panel==Panel::Abilities&&selected()&&selected()->activeCount>kEquippedSpellLimit)&&
  g.panel!=Panel::ChapterProject&&g.panel!=Panel::ChapterPassenger&&g.panel!=Panel::ChapterBase&&g.panel!=Panel::ChapterNursery&&g.panel!=Panel::ChapterStory&&
  g.panel!=Panel::Care&&g.panel!=Panel::BreedingGifts&&g.panel!=Panel::Nearby&&g.panel!=Panel::Monster&&g.panel!=Panel::Map&&g.panel!=Panel::Settings&&g.panel!=Panel::Bag&&g.panel!=Panel::Wifi&&
  g.panel!=Panel::LevelUp&&g.panel!=Panel::BattleRewards&&g.panel!=Panel::SpellDecision&&g.panel!=Panel::Eating&&g.panel!=Panel::Playtime&&g.panel!=Panel::TravelerShow&&g.panel!=Panel::ShopAmount&&
  g.panel!=Panel::LarkMap&&g.panel!=Panel::LarkConfirm&&g.panel!=Panel::Event&&g.panel!=Panel::Berry&&g.panel!=Panel::Memory&&g.panel!=Panel::Birthday&&g.panel!=Panel::Dialogue&&
  !(g.teamPetView&&(g.panel==Panel::Care||g.panel==Panel::Monster));
}
ArrowSurface arrow_surface(){
 if(!g.s||!g.titleDismissed)return ArrowSurface::None;
 const bool setupWifi=g.setupActive&&g.setupStep==SetupStep::Wifi;
 if(g.setupActive&&!setupWifi)return ArrowSurface::None;
 if(g.panel==Panel::Wifi||setupWifi){
  if(g.wifiTyping||g.wifiChosen||g.wifiUseManual)return ArrowSurface::None;
  return g.wifiPicking||(g.hooks.wifi_status&&g.wifiView==1)?ArrowSurface::Wifi:ArrowSurface::None;
 }
 if(g.panel==Panel::None||g.panel==Panel::WatchFace||g.panel==Panel::Rename)return ArrowSurface::None;
 if(g.panel==Panel::Map||g.panel==Panel::LarkMap)return ArrowSurface::Map;
 if(g.panel==Panel::Showcase)return ArrowSurface::Showcase;
 if(g.panel==Panel::Birthday)return g.birthdayExport?ArrowSurface::None:ArrowSurface::Scroll;
 if(g.panel==Panel::Monster||(g.panel==Panel::Care&&g.teamPetView))return ArrowSurface::Monster;
 if(g.panel==Panel::Abilities&&selected()&&selected()->activeCount>kEquippedSpellLimit)return ArrowSurface::Scroll;
 if(g.panel==Panel::Settings)return ArrowSurface::Settings;
 if(g.panel==Panel::Journal)return ArrowSurface::Journal;
 if(g.panel==Panel::Quests)return ArrowSurface::Quests;
 return panel_content_paged()?ArrowSurface::Pages:ArrowSurface::None;
}
bool navigation_surface(){return arrow_surface()!=ArrowSurface::None;}
lv_obj_t* arrow_viewport(){
 if(g.panel==Panel::Map)return g.mapViewport;
 if(g.panel==Panel::Birthday)return g.birthdayViewport;
 return g.navigationViewport;
}
bool arrow_enabled(unsigned arrow){
 if(arrow>3||!g.s||!g.displayAwake||g.ioBusy)return false;
 switch(arrow_surface()){
 case ArrowSurface::Map:case ArrowSurface::Scroll:{
  auto* viewport=arrow_viewport();if(!viewport)return false;
  if(arrow==0)return lv_obj_get_scroll_x(viewport)>0;
  if(arrow==1)return lv_obj_get_scroll_right(viewport)>0;
  if(arrow==2)return lv_obj_get_scroll_y(viewport)>0;
  return lv_obj_get_scroll_bottom(viewport)>0;
 }
 case ArrowSurface::Monster:return arrow<2||(g.teamPetView&&g.s->partyCount>1);
 case ArrowSurface::Settings:case ArrowSurface::Journal:return arrow<2;
 case ArrowSurface::Quests:{
  const unsigned page=unsigned(std::max(0,g.bodyScroll)/std::max(1,g.contentStride));
  return arrow==0?(page>0||g.completedQuests):arrow==1?(page+1<g.contentPages||!g.completedQuests):false;
 }
 case ArrowSurface::Wifi:{const unsigned count=g.wifiPicking?g.wifiScan.count:g.wifiSaved.count;return arrow<2&&count>3;}
 case ArrowSurface::Showcase:return arrow<2&&showcase_count()>1;
 case ArrowSurface::Pages:return arrow<2&&g.contentPages>1;
 case ArrowSurface::None:return false;
 }
 return false;
}
void refresh_navigation(){
 if(!g.navigationDock||ui_pointer_held())return;
 for(unsigned i=0;i<4;++i)if(auto* target=g.navigationButtons[i]){
  const bool disabled=!arrow_enabled(i);
  if(disabled!=lv_obj_has_state(target,LV_STATE_DISABLED)){
   if(disabled)lv_obj_add_state(target,LV_STATE_DISABLED);else lv_obj_remove_state(target,LV_STATE_DISABLED);
  }
 }
}
void draw_navigation(){
 if(!navigation_surface()||g.navigationDock)return;
 auto* row=box(g.root,0,BOTTOM,W,H-BOTTOM,Ink);g.navigationDock=row;
 lv_obj_add_flag(row,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(row,LV_OBJ_FLAG_GESTURE_BUBBLE);
 static const char* const symbols[]={LV_SYMBOL_LEFT,LV_SYMBOL_RIGHT,LV_SYMBOL_UP,LV_SYMBOL_DOWN};
 for(unsigned i=0;i<4;++i){
  auto* target=button(row,symbols[i],36+int(i)*76,8,68,48,Command::ArrowNavigate,i);
  g.navigationButtons[i]=target;lv_obj_set_ext_click_area(target,0);
  lv_obj_set_style_text_font(target,&lv_font_montserrat_24,0);
  lv_obj_set_style_opa(target,LV_OPA_40,LV_STATE_DISABLED);
  if(!arrow_enabled(i))lv_obj_add_state(target,LV_STATE_DISABLED);
  lv_obj_set_style_bg_color(target,lv_color_hex(0x293b3f),LV_STATE_DISABLED);
  lv_obj_set_style_border_color(target,lv_color_hex(0x4a6060),LV_STATE_DISABLED);
  lv_obj_set_style_text_color(target,lv_color_hex(0x718280),LV_STATE_DISABLED);
 }
 refresh_navigation();
}
bool navigation_command(Command value,int arrow,int){
 if(value!=Command::ArrowNavigate)return false;
 if(arrow<0||arrow>3||!g.s||!g.root||!g.displayAwake||g.ioBusy||g.inputPending||!arrow_enabled(arrow))return true;
 const auto surface=arrow_surface();
 if(surface==ArrowSurface::Map||surface==ArrowSurface::Scroll){
  auto* viewport=arrow_viewport();if(!viewport)return true;
  const int step=surface==ArrowSurface::Map?(g.panel==Panel::Map?g.mapScale:48):std::max(48,int(lv_obj_get_height(viewport))-40);
  const int oldX=lv_obj_get_scroll_x(viewport),oldY=lv_obj_get_scroll_y(viewport);
  const int maxX=std::max(0,oldX+int(lv_obj_get_scroll_right(viewport))),maxY=std::max(0,oldY+int(lv_obj_get_scroll_bottom(viewport)));
  const int x=std::max(0,std::min(maxX,oldX+(arrow==0?-step:arrow==1?step:0)));
  const int y=std::max(0,std::min(maxY,oldY+(arrow==2?-step:arrow==3?step:0)));
  lv_obj_scroll_to(viewport,x,y,LV_ANIM_OFF);
  if(g.panel==Panel::Map){g.mapScrollX=x;g.mapScrollY=y;}
 }else if(surface==ArrowSurface::Monster){
  if(arrow<2)monster_page_swipe(arrow==0?LV_DIR_LEFT:LV_DIR_RIGHT);
  else cycle_party_monster(arrow==2?LV_DIR_BOTTOM:LV_DIR_TOP);
 }else if(surface==ArrowSurface::Showcase){showcase_command(Command::ShowcaseNext,arrow==0?-1:1,0);
 }else if(surface==ArrowSurface::Settings){settings_swipe(arrow==0?LV_DIR_RIGHT:LV_DIR_LEFT);
 }else if(surface==ArrowSurface::Journal){journal_swipe(arrow==0?LV_DIR_RIGHT:LV_DIR_LEFT);
 }else if(surface==ArrowSurface::Wifi){wifi_swipe(arrow==0?LV_DIR_RIGHT:LV_DIR_LEFT);
 }else if(surface==ArrowSurface::Quests){
  const unsigned page=unsigned(std::max(0,g.bodyScroll)/std::max(1,g.contentStride));
  if(g.contentPages>1&&((arrow==1&&page+1<g.contentPages)||(arrow==0&&page>0)))content_swipe(arrow==0?LV_DIR_RIGHT:LV_DIR_LEFT);
  else command(Command::QuestTab,arrow==1?1:0,0);
 }else if(surface==ArrowSurface::Pages){content_swipe(arrow==0?LV_DIR_RIGHT:LV_DIR_LEFT);}
 refresh_navigation();return true;
}
