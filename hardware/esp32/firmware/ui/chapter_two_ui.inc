// Modal Chapter Two views use the existing queued input and core transactions.
const char* chapter_species_flavor(unsigned id){
 static const char* const words[]={
 "Tinklet checks every loose screw twice. The second check, it insists, is for pleasure.","Crumbit curls around warm meteor pebbles. Friends may borrow the warmest one.","Lumenmoth turns its lamp toward the last traveler. Nobody should be left behind.","Spoolip considers a good knot an introduction. An excellent knot is practically a friendship.","Kettlekip whistles when excited. It calls the steam an impressive battle cry.","Hitchkin thinks upside down. Its best ideas arrive on the ceiling.","Bellhopper tunes its knees before a leap. An audience earns an unnecessary encore.","Orbitusk polishes its whistling tusks before charging. Occasionally it forgets the charging.","Velvetray folds its sail over tired friends. It knows the sun will return.","Scopelet studies distant lights, then trips over nearby stones.","Comettern announces every delivery as an expedition. The next garden counts.","Murmurn labels its favorite echoes. It lends quiet ones to sleepless friends.","Prismole holds crystals to the light. The prettiest are never for sale.","Gravellan pretends juggling floating stones is easy. One always follows late.","Cindervane stores heat in its tail. A patient pause earns a brilliant display.","Noctifern's glass leaves remember everyone who sheltered beneath them.","Nightsail traces slow constellations. Patient travelers learn its favorite route.","Orrastra gives the stars precise instructions. He is delighted when they seem to comply.","Bubblebun hides bread behind its ears. Crumbs betray its innocent face.","Skipjackle treats every landing as a performance. It always waits for applause.","Moorf reserves energy for important matters. Helping a friend always qualifies.","Kelpoodle tidies ropes, gardens and visitors. An untangled fringe improves introductions.","Nudgenut considers every narrow path its own. It is polite once everyone agrees.","Siltkit buries interesting things for safekeeping. It remembers their owners less reliably.","Ribbonray leads every procession. It circles back instead of admitting a missed turn.","Pearlchime enjoys applause so much it sometimes rings before the performance.","Inkwink practices vanishing behind its cloak. Its wink is the last thing to disappear.","Pricklebrine turns its spines away from visitors. It has thought about safer hugs.","Thermutt shares the warmest panel with anyone who scratches its stone ears.","Keelback arrives early. A dependable friend is finer than a shiny shell.","Riftrill grumbles at lost travelers while guiding them safely home.","Choiracle believes useful explanations deserve magnificent finales.","Vaultusk treasures delicate antiques. Its warning sneeze is almost enough notice.","Veilfin studies unfamiliar utensils. A sensible use for a fork still eludes it.","Aurellume collects lost buttons. Returning one is its favorite introduction.","Thaloryn commands currents with precision. Sharing the wheel is his proudest difficult achievement.","Asterune carries two distant skies in its glow. Its family began with a connection between friends."};
 return id>=22&&id<22+sizeof(words)/sizeof(*words)?words[id-22]:"";
}
unsigned chapter_branch(){return g.s->chapter.branch?g.s->chapter.branch:g.playerProfile.avatar?2:1;}
// A previously prepared expedition remains accessible from its cached card
// after reboot; full-pack verification is intentionally lazy at startup.
bool chapter_boarding_art_ready(){return (g.s->chapter.initializedWorlds&(1u<<chapter_branch()))||!g.hooks.chapter_artwork_ready||g.hooks.chapter_artwork_ready();}
bool chapter_magic(){return g.s->chapter.stableInstalled&(1u<<chapter_branch());}
bool chapter_at_ship(){return !g.s->chapter.region&&g.s->world.inTown&&currentTown(*g.s)==(chapter_branch()==1?1:2);}
Result chapter_dispatch(ChapterOp op,unsigned value=0,unsigned extra=0){return dispatch({ActionKind::ChapterTwo,static_cast<unsigned short>(op),static_cast<unsigned short>(value),static_cast<unsigned short>(extra)});}
#include "chapter_two_dialogue.inc"
void chapter_open_story(unsigned area){
 if(!g.s->chapter.region||area>=5)return;
 if(chapterAreaAt(*g.s,g.s->world.x,g.s->world.y)!=area){const auto& at=chapterArea(chapter_branch(),area);char text[220];std::snprintf(text,sizeof(text),"%s\nAt %u,%u. Walk here to meet the residents. %s",at.name,at.x,at.y,at.hint);hw_ui_notice("Map destination",text);return;}
 g.chapterArea=area;g.chapterStart=g.chapterNext=0;g.chapterMore=false;open(Panel::ChapterStory);
}
void chapter_map_markers(lv_obj_t* canvas){
 if(g.s->chapter.region){
  for(unsigned i=0;i<5;++i){const auto& a=chapterArea(chapter_branch(),i);if(!g.s->world.revealed[a.y*9+a.x])continue;const unsigned cell=a.y*9+a.x;const bool zoom=g.s->world.visited[cell]&&(g.s->chapter.areaCleared[g.s->chapter.region-1]&(1u<<i))&&cell!=g.s->world.y*9+g.s->world.x;auto* marker=button(canvas,LV_SYMBOL_HOME,a.x*g.mapScale,a.y*g.mapScale,g.mapScale,g.mapScale,zoom?Command::MapCheckpoint:Command::ChapterOpen,zoom?cell:10+i);lv_obj_add_event_cb(marker,map_pan,LV_EVENT_ALL,nullptr);}
  for(unsigned i=0;i<5;++i)if(g.s->chapter.storySteps[g.s->chapter.region-1][i]==1&&!(g.s->chapter.surveyFound[g.s->chapter.region-1]&(1u<<i))){const auto& q=chapterSurvey(chapter_branch(),i);auto* pin=button(canvas,LV_SYMBOL_GPS,q.x*g.mapScale,q.y*g.mapScale,g.mapScale,g.mapScale,Command::ChapterOpen,20+i);lv_obj_add_event_cb(pin,map_pan,LV_EVENT_ALL,nullptr);}
  auto* base=button(canvas,LV_SYMBOL_HOME,4*g.mapScale,7*g.mapScale,g.mapScale,g.mapScale,chapterAtBase(*g.s)?Command::ChapterOpen:Command::MapCheckpoint,chapterAtBase(*g.s)?2:67);lv_obj_add_event_cb(base,map_pan,LV_EVENT_ALL,nullptr);
 }else if(g.s->chapter.repairAccepted){for(unsigned i=0;i<3;++i){if(g.s->chapter.partsFound&(1u<<i))continue;const auto& part=chapterPart(chapter_branch(),i);auto* marker=button(canvas,LV_SYMBOL_GPS,part.x*g.mapScale,part.y*g.mapScale,g.mapScale,g.mapScale,Command::ChapterTrack,i,1);lv_obj_add_event_cb(marker,map_pan,LV_EVENT_ALL,nullptr);lv_obj_set_style_border_color(marker,lv_color_hex(0xf2c76c),0);}}
}
void chapter_search_button(){
 if(g.panel!=Panel::None||g.s->world.inTown||g.s->world.camp)return;
 if(g.s->chapter.region){for(unsigned area=0;area<5;++area){const auto& survey=chapterSurvey(chapter_branch(),area);if(g.s->chapter.storySteps[g.s->chapter.region-1][area]==1&&!(g.s->chapter.surveyFound[g.s->chapter.region-1]&(1u<<area))&&g.s->world.x==survey.x&&g.s->world.y==survey.y){button(g.scene,"Investigate",70,SCENE_H-70,228,54,Command::ChapterAction,unsigned(ChapterOp::Survey),area);return;}}return;}
 if(!g.s->chapter.repairAccepted)return;
 for(unsigned i=0;i<3;++i){const auto& part=chapterPart(chapter_branch(),i);if(!(g.s->chapter.partsFound&(1u<<i))&&g.s->world.x==part.x&&g.s->world.y==part.y){button(g.scene,"Search",86,SCENE_H-70,196,54,Command::ChapterAction,unsigned(ChapterOp::SearchPart),i);return;}}
}
lv_obj_t* chapter_prop(lv_obj_t* parent,unsigned kind,int x,int y,int size,Command cmd,int a=0,int b=0,unsigned state=0,const char* caption=nullptr){
 auto* target=box(parent,x,y,size,size+(caption?20:0),0);lv_obj_set_style_bg_opa(target,LV_OPA_TRANSP,0);lv_obj_add_flag(target,LV_OBJ_FLAG_CLICKABLE);bind(target,cmd,a,b);
 const auto* source=kind==1&&!chapter_magic()?art::town_building(15):art::chapterTwoProp(g.s->chapter.region,kind,state);if(source)landscape_picture(target,source,0,0,size);else tile(target,"town",kind==4?(g.s->chapter.region==1?12:13):kind==1?15:kind==2?11:kind==3?14:1,0,0,size);
 if(caption){const unsigned first=lv_obj_get_child_count(target);hud_label(target,caption,0,size+1,size,LV_TEXT_ALIGN_CENTER);for(unsigned i=first;i<lv_obj_get_child_count(target);++i)lv_obj_set_style_text_font(lv_obj_get_child(target,i),&lv_font_montserrat_14,0);}
 return target;
}
void draw_chapter_scene(){
 const unsigned region=g.s->chapter.region,zone=chapterZone(g.s->world.x,g.s->world.y);const bool base=chapterAtBase(*g.s);const unsigned area=chapterAreaAt(*g.s,g.s->world.x,g.s->world.y);
 const auto* image=art::chapterTwoScene(region,zone,area<5||base);
 const auto ambient=skyLighting(g.s->wallMinute%1440,false,false);
 if(image)landscape_picture(g.scene,image,0,0,W,ambient.tint);else{scenery(g.scene,SCENE_H);for(unsigned n=0;n<18;++n)box(g.scene,(n*71)%W,40+(n*37)%190,3,3,region==1?0xb8c4ec:0x71cbd2);}
 if(base){
  hud_label(g.scene,region==1?"Wayfarer Landing":"Lanternwake Landing",8,34,104,LV_TEXT_ALIGN_CENTER);
  // The top-center landing pads are farther back than the local services.
  // Match that perspective while keeping every foot/runner inside the round
  // floor and the complete vessel, caption and tap target visible.
  chapter_prop(g.scene,4,region==1?144:134,region==1?0:4,region==1?80:84,Command::ChapterBoard,1,0,2,"Sail home");
  chapter_prop(g.scene,0,26,78,96,Command::ChapterOpen,2,0,0,"Shelter");
  chapter_prop(g.scene,1,24,228,64,Command::ChapterOpen,3,0,0,"Stable");
  if(chapter_magic())chapter_prop(g.scene,2,280,228,64,Command::ChapterOpen,4,0,0,"Nursery");
  for(unsigned slot=0;slot<g.s->partyCount;++slot){const auto i=g.s->party[slot];auto* pet=companion_picture(g.scene,i,118+slot*48,248,44);track_pet(pet,i);lv_obj_add_flag(pet,LV_OBJ_FLAG_CLICKABLE);bind(pet,Command::PetTap,i);}
 }else if(area<5){
  hud_label(g.scene,chapterArea(chapter_branch(),area).name,16,34,336,LV_TEXT_ALIGN_CENTER);
  const unsigned npc=region==1?(area==0?0:area==1?1:area==3?2:0):(area==1?5:area==2?6:area==3?4:3);
  auto* person=box(g.scene,34,110,92,116,0);lv_obj_set_style_bg_opa(person,LV_OPA_TRANSP,0);lv_obj_add_flag(person,LV_OBJ_FLAG_CLICKABLE);bind(person,Command::ChapterOpen,10+area);const auto* face=art::chapterTwoNpc(npc);if(region==1&&area==2)picture(person,32,3,0,0,92);else if(area==4&&!(g.s->chapter.bossRecruited&(1u<<region))){}else if(face)landscape_picture(person,face,0,0,92);else avatar_picture(person,region==1?1:0,10,16,72);
  if(area==4&&!(g.s->chapter.bossRecruited&(1u<<region))){auto* boss=picture(g.scene,region==1?39:57,3,176,96,136);lv_obj_add_flag(boss,LV_OBJ_FLAG_CLICKABLE);bind(boss,Command::ChapterOpen,14);lv_obj_add_flag(person,LV_OBJ_FLAG_HIDDEN);}else if(area==0)picture(g.scene,region==1?25:42,3,196,150,88);
  button(g.scene,area==4?((g.s->chapter.bossRecruited&(1u<<region))?"Visit the station":"Meet the navigator"):"Talk / help",60,SCENE_H-68,248,54,Command::ChapterOpen,10+area);
 }else draw_companions();
}
void draw_chapter_panel(lv_obj_t* p){
 const unsigned branch=chapter_branch();char text[256];
 if(g.panel==Panel::ChapterStory&&(!g.s->chapter.region||g.chapterArea>=5)){label(p,"Visit a new-world settlement to meet its residents.",8,12,312);return;}
 if(g.panel==Panel::ChapterProject){
  if(!chapterEligible(*g.s)){large_text(label(p,"Breed a companion and complete your Link device to explore this project.",8,12,312));return;}
  if(!g.s->chapter.repairAccepted){large_text(label(p,branch==1?"Neri unfolds Ticktock's preserved charts. Someone expected to return. Help restore the Wayfarer?":"Reed recognizes the First Harbor route. Help Mossmarket restore the Lanternwake?",8,8,312));button(p,"Take a closer look",4,186,320,54,Command::ChapterAction,unsigned(ChapterOp::AcceptRepairs));label(p,"B: Prepare first",8,246,312,Mint);return;}
  if(g.s->chapter.repairStage==3&&!chapter_boarding_art_ready()){large_text(label(p,"Download the new-world artwork before boarding. Your current game stays available offline.",8,8,312));g.artworkStatusLabel=label(p,g.hooks.artwork_status?g.hooks.artwork_status():"Artwork download required",8,108,312,Mint);button(p,"Prepare artwork",4,190,320,50,Command::ArtworkRepair);return;}
  if(g.s->chapter.repairStage==3){large_text(label(p,branch==1?"The Wayfarer is ready. Its drive answers your Link and your companion. One passenger aboard; everyone else stays safely here.":"The Lanternwake is watertight and balanced. Your companion steadied the trial. One passenger aboard; everyone else stays safely here.",8,4,312));button(p,"Begin the voyage",4,188,320,54,Command::ChapterBoard);label(p,"B: Prepare longer",8,248,312,Mint);return;}
  const unsigned next=g.s->chapter.repairStage;const auto& part=chapterPart(branch,next);std::snprintf(text,sizeof(text),"%u / 3  %s",next+1,part.quest);large_text(label(p,text,8,0,312));std::snprintf(text,sizeof(text),"%s\nSearch square %u,%u\n%s",part.name,part.x,part.y,g.s->chapter.partsFound&(1u<<next)?"Safe in Story bag. Return to the ship to fit it.":"Guaranteed salvage. Find it on the map, then return to the ship.");label(p,text,8,76,312);
  if(g.s->chapter.partsFound&(1u<<next)){auto* install=button(p,"Fit component",4,202,320,54,Command::ChapterAction,unsigned(ChapterOp::InstallRepair));if(!chapter_at_ship())lv_obj_add_state(install,LV_STATE_DISABLED);}else button(p,"Track on map",4,202,320,54,Command::ChapterTrack,next);return;
 }
 if(g.panel==Panel::ChapterPassenger){
  if(g.chapterBoardConfirm&&g.chapterPassenger<g.s->monsterCount){const auto& m=g.s->monsters[g.chapterPassenger];companion_picture(p,g.chapterPassenger,112,0,96);std::snprintf(text,sizeof(text),"Travel with %s? Bag, gold and every monster's progress stay safe. Other companions stay at this base.",m.nickname);label(p,text,8,108,312);button(p,"Board",4,186,156,54,Command::ChapterAction,unsigned(g.chapterReturning?ChapterOp::Return:ChapterOp::Travel),g.chapterPassenger);button(p,"Choose another",172,186,152,54,Command::ChapterBoard,g.chapterReturning);return;}
  label(p,g.chapterReturning?"Choose one passenger for home":"Choose one traveling companion",8,0,312);
  for(unsigned slot=0;slot<g.s->partyCount;++slot){const unsigned i=g.s->party[slot];const auto& m=g.s->monsters[i];auto* card=button(p,"",4,38+slot*72,320,64,Command::ChapterPassenger,i);companion_picture(card,i,4,4,54);label(card,m.nickname,70,6,240);std::snprintf(text,sizeof(text),"Lv %u  %s",m.level,stage_name(m.stage));label(card,text,70,32,240);if(!m.hp||m.sleeping||m.hibernating||isEgg(m))lv_obj_add_state(card,LV_STATE_DISABLED);}return;
 }
 if(g.panel==Panel::ChapterBase){
  label(p,branch==1?"Vexa: The Wayfarer can take you home anytime.":"Sella: The Lanternwake stays here. This landing is yours to return to.",8,0,312);
  button(p,"Rest / recover",4,70,156,50,Command::ChapterAction,unsigned(ChapterOp::Recover));button(p,"Sail home",172,70,152,50,Command::ChapterBoard,1);
  button(p,"Local stable",4,130,156,50,Command::ChapterOpen,3);button(p,"Kitchen",172,130,152,50,Command::Open,unsigned(Panel::HomeKitchen));
  if(chapter_magic()){button(p,"Magic transfer",4,190,156,50,Command::ChapterOpen,5);button(p,"Breed / eggs",172,190,152,50,Command::ChapterOpen,4);}else if(g.s->chapter.magicStable&(1u<<branch))button(p,"Set up Magic Stable",4,190,320,50,Command::ChapterAction,unsigned(ChapterOp::SetUpStable));else label(p,"Clear the first area's main quest to earn the Magic Stable.",8,216,312,Mint);return;
 }
 if(g.panel==Panel::ChapterNursery){
  button(p,"Choose parents",4,8,320,60,Command::PairChoose);button(p,"Egg nursery",4,82,320,60,Command::Open,unsigned(Panel::Eggs));button(p,"Blessing shrine",4,156,320,60,Command::Open,unsigned(Panel::Shrine));return;
 }
 if(g.panel==Panel::ChapterTransfer){
  lv_obj_update_layout(p);const int stride=lv_obj_get_content_height(p);unsigned row=0;
  for(unsigned i=0;i<g.s->monsterCount;++i){const auto& m=g.s->monsters[i];if(resident_in_party(i))continue;const unsigned page=row/3,slot=row%3;const int top=page*stride;
   if(!slot){auto* heading=label(p,"Move your own monsters. Party monsters must be stored first.",8,top,312,Mint);lv_obj_set_style_text_font(heading,&lv_font_montserrat_14,0);}
   const unsigned dest=local_resident(i)?(g.s->chapter.region?0:branch):g.s->chapter.region;auto* card=button(p,"",4,top+38+slot*64,320,60,Command::ChapterTransfer,i,dest);companion_picture(card,i,4,3,52);auto* title=label(card,m.nickname,68,5,238);lv_label_set_long_mode(title,LV_LABEL_LONG_DOT);label(card,g.s->chapter.residentWorld[i]?"At landing base":"At Hearth",68,31,238,Mint);++row;}
  if(!row){label(p,"Drop off a companion before transferring. Each move keeps its name and history.",8,12,312);}return;
 }
 if(g.panel==Panel::ChapterStory){
  const unsigned ri=g.s->chapter.region-1,step=g.s->chapter.storySteps[ri][g.chapterArea];const char* story=chapter_story_text(branch,g.chapterArea,step);lv_obj_update_layout(p);const int h=lv_obj_get_content_height(p),w=lv_obj_get_content_width(p)-16;lv_obj_remove_flag(p,LV_OBJ_FLAG_SCROLLABLE);g.bodyScroll=0;
  auto* words=label(p,dialogue_page(story,g.chapterStart,w,std::max(28,h-94),g.chapterNext),8,0,w);lv_obj_set_style_text_font(words,dialogue_font(),0);lv_obj_set_style_text_line_space(words,4,0);g.chapterMore=g.chapterNext<std::strlen(story);
  if(g.chapterMore){button(p,"Continue",4,h-70,320,54,Command::ChapterStoryNext);lv_obj_add_flag(words,LV_OBJ_FLAG_CLICKABLE);bind(words,Command::ChapterStoryNext);}
  else if(step>=3){if(g.chapterArea==4&&!(g.s->chapter.bossRecruited&(1u<<g.s->chapter.region)))button(p,"Rematch",4,h-70,156,54,Command::ChapterAction,unsigned(ChapterOp::ChallengeBoss));button(p,"Explore",172,h-70,152,54,Command::Back);}
  else{const bool boss=g.chapterArea==4&&step==2;const unsigned walked=g.s->chapter.areaWalk[ri][g.chapterArea],needed=step*150;auto* proceed=button(p,boss?"Stand your ground":step==0?"Lend a hand":step==1?"Report findings":"Finish together",4,h-70,156,54,boss?Command::ChapterAction:Command::ChapterChoice,boss?unsigned(ChapterOp::ChallengeBoss):0);button(p,"Prepare first",172,h-70,152,54,Command::Back);if(needed>walked||(step==1&&!(g.s->chapter.surveyFound[ri]&(1u<<g.chapterArea)))){lv_obj_add_state(proceed,LV_STATE_DISABLED);if(step==1&&!(g.s->chapter.surveyFound[ri]&(1u<<g.chapterArea)))std::snprintf(text,sizeof(text),"Investigate the marked survey site first");else std::snprintf(text,sizeof(text),"Local trails: %u / %u steps",std::min(walked,needed),needed);auto* progress=label(p,text,8,h-98,w,Mint);lv_obj_set_style_text_font(progress,&lv_font_montserrat_14,0);}}return;
 }
}
void chapter_after_operation(ChapterOp op,const Result& result){
 if(!result){hw_ui_notice("Expedition",result.message);return;}
 if(op==ChapterOp::Travel||op==ChapterOp::Return){g.homeTown=g.homeRoom=g.innRoom=g.stableVisit=g.monsterDistrict=false;g.pathCount=g.pathCursor=0;g.town=-1;g.selected=g.s->partyCount?g.s->party[0]:0;g.chapterBoardConfirm=false;close();if(op==ChapterOp::Travel)hw_ui_notice("EarthWild: Chapter Two",g.s->chapter.region==1?"The Wayfarer rests at its landing. One companion, a fresh map and the first trail to Driftwake. Sail home from the landing anytime.":"The Lanternwake rests at its dock. One companion, a fresh map and the first trail to Sunspool. Sail home from the landing anytime.");return;}
 if(op==ChapterOp::Survey){close();hw_ui_notice("Survey recorded","Your companion helped inspect the site. The findings are saved. Return to the settlement after exploring its local trails.");return;}
 if(op==ChapterOp::SearchPart){close();hw_ui_notice("Component recovered","Your companion found the protected component. It is safe in Story bag. The map pin cleared. Return to the crew to fit it.");return;}
 if(op==ChapterOp::InstallRepair){const unsigned stage=g.s->chapter.repairStage;const char* messages[2][3]={{"Wreckage is cleared. Hull and landing struts stand safely. The one-companion cabin is restored.","The navigation lens shines beside Ticktock's preserved charts. Neri lights the cockpit display.","The Link guides your companion through drive calibration. A short local test flight returns safely. Scaffolding comes down: the Wayfarer is ready."},{"Plating and pressure seal close the damaged seams. The windows and one-companion cabin are dry.","The pump restores circulation. The propeller turns. Orrin catches a rattling kettle before anyone mistakes it for a fault.","The ballast valve holds through a shallow test dive. Your companion warns of a vibrating valve; you correct the flow. The Lanternwake is ready."}};hw_ui_notice("Ship restored",messages[chapter_branch()==2][std::min(3u,stage)-1]);return;}
 if(op==ChapterOp::ChallengeBoss){close();return;}
 if(op==ChapterOp::Recover){hw_ui_notice("Landing shelter","Your team rests safely. HP, MP and battle conditions are restored.");return;}
 g.dirty=true;
}
bool chapter_ui_command(Command c,int a,int b){
 if(g.panel==Panel::ChapterStory&&(c==Command::Interact||c==Command::TextNext||c==Command::ChapterStoryNext)){if(g.chapterMore){g.chapterStart=g.chapterNext;g.dirty=true;}return true;}
 if(g.s->chapter.region&&g.panel==Panel::None&&(c==Command::Interact||c==Command::Enter||c==Command::TownInteract)){if(chapterAtBase(*g.s))open(Panel::ChapterBase);else{const unsigned area=chapterAreaAt(*g.s,g.s->world.x,g.s->world.y);if(area<5)chapter_open_story(area);}return true;}
 switch(c){
 case Command::ChapterOpen:
  if(a>=20){const auto& q=chapterSurvey(chapter_branch(),a-20);char clue[180];std::snprintf(clue,sizeof(clue),"%s\nInvestigate at %u,%u. %s",q.name,q.x,q.y,q.quest);hw_ui_notice("Local survey",clue);return true;}if(a>=10){chapter_open_story(a-10);return true;}if(a==2){if(chapterAtBase(*g.s))open(Panel::ChapterBase);else hw_ui_notice("Landing base","Return to the ship at 4,7 for shelter or a crossing home.");return true;}
  if(a==3){if(chapterAtBase(*g.s)){g.stableVisit=true;open(Panel::StableKeeper);}return true;}
  if(a==4){if(!chapter_magic()){hw_ui_notice("Magic Stable","Finish the first area's main quest, then set up its reward at the landing.");return true;}g.stableVisit=true;open(Panel::ChapterNursery);return true;}
  if(a==5){if(chapter_magic()&&(chapterAtBase(*g.s)||at_stable()))open(Panel::ChapterTransfer);else hw_ui_notice("Magic Stable","Use the linked stable at Hearth or your landing base to move companions between worlds.");return true;}
  open(Panel::ChapterProject);return true;
 case Command::ChapterAction:{if(a<0||unsigned(a)>unsigned(ChapterOp::Survey))return true;const auto op=static_cast<ChapterOp>(a);const auto r=chapter_dispatch(op,b);chapter_after_operation(op,r);return true;}
 case Command::ChapterBoard:if(!a&&!chapter_boarding_art_ready()){hw_ui_notice("Prepare artwork","Connect Wi-Fi and prepare Chapter Two artwork before boarding. Your current game is available.");return true;}g.chapterReturning=a!=0;g.chapterBoardConfirm=false;g.chapterPassenger=kNoIndex;open(Panel::ChapterPassenger);return true;
 case Command::ChapterPassenger:if(a>=0&&a<g.s->monsterCount&&resident_in_party(a)){g.chapterPassenger=a;g.chapterBoardConfirm=true;g.dirty=true;}return true;
 case Command::ChapterTrack:{if(a<0||a>=3||g.s->chapter.region)return true;g.chapterTracked=a;const auto& part=chapterPart(chapter_branch(),a);if(b){char text[180];std::snprintf(text,sizeof(text),"%s: %s\nSearch square %u,%u. This component stays until collected.",part.quest,part.name,part.x,part.y);hw_ui_notice("Salvage pin",text);}else{const int dx=int(part.x)-g.s->world.x,dy=int(part.y)-g.s->world.y;if(dx||dy)dispatch({ActionKind::SetDirection,static_cast<unsigned short>(std::abs(dx)>std::abs(dy)?dx>0?1:3:dy>0?2:0)});open(Panel::Map);}return true;}
 case Command::ChapterChoice:{if(g.panel!=Panel::ChapterStory)return true;const auto r=chapter_dispatch(ChapterOp::Story,g.chapterArea,a);if(!r)hw_ui_notice("Local project",r.message);else{g.chapterStart=g.chapterNext=0;g.dirty=true;}return true;}
 case Command::ChapterTransfer:{if(a<0||a>=g.s->monsterCount)return true;const auto r=chapter_dispatch(ChapterOp::Transfer,a,b);if(!r)hw_ui_notice("Magic Stable",r.message);else{g.body=nullptr;g.bodyScroll=0;g.dirty=true;}return true;}
 default:return false;
 }
}
