#define main prior_touch_test
#include "touch_controls_ui_tests.cpp"
#undef main
#include <string>

static UiWifiStatus wifiState{};
static UiWifiSaved savedNetworks{};
static UiWifiScan scannedNetworks{};
static hw::BirthdayMemory birthdayCard{};
static unsigned calendarCalls=0,gameActions=0,arrowChecks=0;
static lv_area_t actual_bounds(lv_obj_t* object){
 lv_obj_update_layout(g.root);lv_area_t area;lv_obj_get_coords(object,&area);
 lv_obj_get_transformed_area(object,&area,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);return area;
}
static lv_obj_t* text_fragment(lv_obj_t* o,const char* v){if(!o)return nullptr;if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),v))return o;for(unsigned n=0;n<lv_obj_get_child_count(o);++n)if(auto* found=text_fragment(lv_obj_get_child(o,n),v))return found;return nullptr;}
static void pointer_tick(){lv_tick_inc(10);lv_timer_handler();}
// Deliberately do not call hw_ui_tick until the queued release was inspected.
static void queued_tap(lv_obj_t* target,bool enabled=true){
 assert(target);const auto area=actual_bounds(target);px=(area.x1+area.x2)/2;py=(area.y1+area.y2)/2;
 const auto accepted=g.performance.accepted;down=true;pointer_tick();pointer_tick();down=false;pointer_tick();pointer_tick();
 if(enabled){
  assert(g.inputPending);const auto pending=g.pendingInput;
  input_command(Command::ArrowNavigate,3,0);assert(g.inputPending&&g.pendingInput.command==pending.command&&g.pendingInput.a==pending.a);
  hw_ui_process_input();assert(!g.inputPending&&g.performance.accepted==accepted+1);
 }else assert(!g.inputPending&&g.performance.accepted==accepted);
 hw_ui_tick();
}
static void arrow(unsigned index,bool enabled=true){queued_tap(find(g.root,Command::ArrowNavigate,index),enabled);}
static void dock(){
 if(!(g.navigationDock&&!g.footerTimeLabel&&!g.footerDateLabel))std::fprintf(stderr,"dock missing checks%u panel%d surface%d dock%p time%p date%p pages%u\n",arrowChecks,int(g.panel),int(arrow_surface()),static_cast<void*>(g.navigationDock),static_cast<void*>(g.footerTimeLabel),static_cast<void*>(g.footerDateLabel),g.contentPages);
 assert(g.navigationDock&&!g.footerTimeLabel&&!g.footerDateLabel);
 const auto row=actual_bounds(g.navigationDock);lv_area_t previous{};
 for(unsigned i=0;i<4;++i){auto* target=find(g.root,Command::ArrowNavigate,i);assert(target==g.navigationButtons[i]);
  const auto area=actual_bounds(target);assert(area.x2-area.x1+1>=44&&area.y2-area.y1+1>=44);
  assert(area.x1>=row.x1&&area.x2<=row.x2&&area.y1>=row.y1&&area.y2<=row.y2);
  if(i)assert(area.x1>previous.x2);previous=area;++arrowChecks;
 }
 if(g.body){const auto body=actual_bounds(g.body);assert(body.y2<=row.y1);}
}
static void capture(lv_display_t* display,const std::vector<unsigned char>& pixels,const std::string& name){
 const char* folder=std::getenv("EARTHWILD_ARROW_SCREENSHOTS");if(!folder)return;
 lv_obj_update_layout(g.root);lv_obj_invalidate(lv_screen_active());lv_refr_now(display);
 const auto width=lv_display_get_horizontal_resolution(display),height=lv_display_get_vertical_resolution(display);
 const auto path=std::string(folder)+"/"+name+"-"+std::to_string(width)+".bgra";
 auto* out=std::fopen(path.c_str(),"wb");assert(out);assert(std::fwrite(pixels.data(),1,width*height*4,out)==unsigned(width*height*4));std::fclose(out);
}
static State fixture(){
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;
 for(unsigned i=1;i<3;++i){s.monsters[i]=s.monsters[0];s.monsters[i].id=s.monsters[i].lineageId=i+1;s.lineage[i]={i+1,0,0,1};s.party[i]=i;}
 s.reportCount=5;for(unsigned i=0;i<5;++i)std::snprintf(s.reports[i].text,80,"A trail report describes friendly explorers, useful supplies and a long walk.");
 s.partyCount=s.monsterCount=s.lineageCount=s.ownedSpecies[0]=3;s.nextMonsterId=4;s.world.inTown=0;
 for(auto& tile:s.world.revealed)tile=1;for(auto& tile:s.world.visited)tile=1;sealState(s);assert(validateState(s));return s;
}
int main(){
 lv_init();auto* display=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);
 lv_display_set_color_format(display,LV_COLOR_FORMAT_ARGB8888);
 lv_display_set_flush_cb(display,[](lv_display_t* d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto* input=lv_indev_create();lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);
 lv_indev_set_read_cb(input,[](lv_indev_t*,lv_indev_data_t* value){value->point={px,py};value->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 savedNetworks.count=scannedNetworks.count=7;wifiState.enabled=true;
 for(unsigned i=0;i<7;++i){std::snprintf(savedNetworks.rows[i].ssid,33,"Saved %u",i);std::snprintf(scannedNetworks.rows[i].ssid,33,"Available %u",i);}
 UiHooks hooks{};hooks.responsive_input=true;hooks.touch_feedback=[](){++presses;};
 hooks.dispatch=[](Action a){++gameActions;return act(*g.s,a);};
 hooks.player_settings=[](UiPlayerSettings& p){++calendarCalls;p.year=2028;p.month=2;p.day=29;return true;};
 hooks.learned_hints=[](){return (1ull<<47)-1;};hooks.wifi_setup_available=true;
 hooks.wifi_status=[](){return wifiState;};hooks.wifi_saved_networks=[](){return savedNetworks;};hooks.wifi_scan_status=[](){return scannedNetworks;};
 hooks.birthday_card=[](unsigned,hw::BirthdayMemory& out){out=birthdayCard;return true;};
 hooks.share_birthday_card=[](){return Result{};};
 for(unsigned width:{410u,368u}){
  lv_display_set_resolution(display,width,width==410?502:448);lv_display_set_buffers(display,pixels.data(),nullptr,width*(width==410?502:448)*4,LV_DISPLAY_RENDER_MODE_FULL);
  auto s=fixture();const State original=s;hw_ui_init(&s,hooks);assert(!g.navigationDock&&g.footerTimeLabel&&find(g.root,Command::ShowcaseOpen));
  open(Panel::Settings);render();dock();auto* fourth=find(g.root,Command::SetupEdit,int(SetupStep::Time));assert(fourth&&lv_obj_get_y(fourth)+lv_obj_get_height(fourth)<=lv_obj_get_height(g.body));capture(display,pixels,"settings");
  assert(!lv_obj_has_state(g.navigationButtons[0],LV_STATE_DISABLED)&&lv_obj_has_state(g.navigationButtons[2],LV_STATE_DISABLED));
  arrow(0);assert(g.settingsPage==2);arrow(1);assert(g.settingsPage==0);arrow(2,false);arrow(3,false);
  const auto targets=g.navigationButtons;const auto renders=g.performance.renders;for(unsigned n=0;n<1000;++n){lv_tick_inc(10);hw_ui_tick();}
  assert(targets==g.navigationButtons&&renders==g.performance.renders&&!g.footerTimeLabel&&!g.footerDateLabel);

  g.teamPetView=true;g.selected=0;g.monsterInfoPage=0;open(Panel::Monster);render();dock();capture(display,pixels,"monster");
  auto* xp=text_fragment(g.body,"XP ");auto* passives=text_fragment(g.body,"Stoutheart");assert(xp&&passives&&lv_obj_get_y(passives)+lv_obj_get_height(passives)<=lv_obj_get_height(g.body));
  arrow(1);assert(g.monsterInfoPage==1);arrow(0);assert(g.monsterInfoPage==0);arrow(3);assert(g.selected==1);arrow(2);assert(g.selected==0);
  open(Panel::Care);render();dock();arrow(0);assert(g.panel==Panel::Monster&&g.monsterInfoPage==2);
  command(Command::ShowcaseOpen,0,0);render();dock();capture(display,pixels,"showcase");
  arrow(1);assert(g.showcaseSlot==1);arrow(0);assert(g.showcaseSlot==0);arrow(2,false);arrow(3,false);
  close();render();assert(!g.navigationDock&&g.footerTimeLabel);

  open(Panel::Map);render();lv_obj_scroll_to(g.mapViewport,0,0,LV_ANIM_OFF);refresh_navigation();dock();capture(display,pixels,"map");
  arrow(0,false);arrow(2,false);arrow(1);assert(lv_obj_get_scroll_x(g.mapViewport)>0);arrow(3);assert(lv_obj_get_scroll_y(g.mapViewport)>0);
  arrow(0);arrow(2);assert(!lv_obj_get_scroll_x(g.mapViewport)&&!lv_obj_get_scroll_y(g.mapViewport));
  close();g.homeRoom=g.homeTown=true;g.player={5,3};open(Panel::Book);render();dock();assert(g.contentPages>1);const auto stride=g.contentStride;const auto first=g.navigationButtons;
  arrow(1);assert(g.bodyScroll==stride&&first==g.navigationButtons);arrow(0);assert(!g.bodyScroll);arrow(3,false);capture(display,pixels,"dex");
  g.homeTown=true;g.homeRoom=false;open(Panel::HearthGuide);render();dock();arrow(1);arrow(1);capture(display,pixels,"pip-controls");auto* lesson=text_fragment(g.body,"Adventure bottom:");assert(lesson&&lv_obj_get_y(lesson)+lv_obj_get_height(lesson)<=lv_obj_get_height(lv_obj_get_parent(lesson)));g.homeRoom=true;
  open(Panel::Journal);render();dock();g.bodyScroll=0;g.journalPage=0;render();assert(g.contentPages>1);
  arrow(1);assert(g.bodyScroll>0&&g.journalPage==0);const unsigned remaining=g.contentPages-unsigned(g.bodyScroll/g.contentStride);for(unsigned n=0;n<remaining;++n)arrow(1);
  assert(g.journalPage==1);arrow(0);assert(g.journalPage==0);
  open(Panel::Quests);render();dock();g.completedQuests=false;render();arrow(1);assert(g.completedQuests);arrow(0);assert(!g.completedQuests);
  assert(!std::memcmp(&s,&original,sizeof(s)));
  const auto savedMonster=s.monsters[0];auto& legacy=s.monsters[0];legacy.activeCount=6;legacy.spellHistory=63;legacy.naturalHistory=legacy.naturalSpells=7;legacy.pendingSpells=0;
  for(unsigned spell=0;spell<6;++spell)legacy.activeSpells[spell]=spell;sealState(s);assert(validateState(s));const State legacyBefore=s;
  g.selected=0;open(Panel::Abilities);render();dock();capture(display,pixels,"legacy-skills");assert(arrow_surface()==ArrowSurface::Scroll&&g.navigationViewport==g.body);
  arrow(3);assert(lv_obj_get_scroll_y(g.body)>0);arrow(2);assert(!lv_obj_get_scroll_y(g.body));arrow(0,false);assert(!std::memcmp(&s,&legacyBefore,sizeof(s)));
  s.monsters[0]=savedMonster;sealState(s);close();render();

  open(Panel::Wifi);g.wifiView=1;g.wifiPage=0;render();dock();capture(display,pixels,"wifi-saved");
  arrow(1);assert(g.wifiPage==1);arrow(0);assert(g.wifiPage==0);arrow(2,false);
  g.wifiPicking=true;g.wifiView=0;g.wifiPage=0;render();dock();capture(display,pixels,"wifi-scan");arrow(0);assert(g.wifiPage==2);arrow(1);assert(g.wifiPage==0);
  g.wifiPicking=false;g.wifiView=1;g.wifiPage=0;render();command(Command::WifiSavedSelect,0,0);command(Command::WifiPasswordEdit,0,0);render();
  assert(g.wifiTyping&&g.wifiPassword&&!g.navigationDock&&!find(g.root,Command::ArrowNavigate));
  command(Command::Back,0,0);close();render();

  birthdayCard={};birthdayCard.game=s.gameUuid;birthdayCard.year=2028;birthdayCard.total=birthdayCard.counts[0]=120;
  g.homeTown=g.homeRoom=true;g.player={5,3};open_birthday(false,2028);render();dock();capture(display,pixels,"birthday");
  assert(g.birthdayViewport&&g.birthdayShareButton);const auto beforeY=lv_obj_get_scroll_y(g.birthdayViewport);
  arrow(3);assert(lv_obj_get_scroll_y(g.birthdayViewport)>beforeY&&g.birthdayOffset==unsigned(lv_obj_get_scroll_y(g.birthdayViewport))&&g.birthdayRenderOk);arrow(2);assert(!lv_obj_get_scroll_y(g.birthdayViewport));arrow(0,false);
  assert(!std::memcmp(&s,&original,sizeof(s)));command(Command::Back,0,0);render();

  // Lark arrows pan the map only; they never pick or travel to a square.
  s.event={EncounterType::Clue,s.nextBattleId++,3};sealState(s);hw_ui_init(&s,hooks);command(Command::TravelerAccept,0,0);render();dock();
  const State lark=s;lv_obj_scroll_to(g.navigationViewport,0,0,LV_ANIM_OFF);refresh_navigation();
  arrow(1);arrow(3);assert(g.panel==Panel::LarkMap&&!std::memcmp(&s,&lark,sizeof(s)));capture(display,pixels,"lark");
  s=original;hw_ui_init(&s,hooks);assert(!g.navigationDock&&g.footerTimeLabel);
 }
 assert(!presses);std::printf("PASS %u large static arrows at410x502/368x448 via queued responsive input: settings, monster/page/party, Care, Showcase, map/Lark pan without travel, Dex pagination, Journal/Quest tabs+subpages, saved/scan Wi-Fi, keyboard exclusion, birthday scroll/share separation, idle axes disabled, footer-clock lifecycle, duplicate rejection and unchanged monsters/save bytes/no haptics.\n",arrowChecks);
}
