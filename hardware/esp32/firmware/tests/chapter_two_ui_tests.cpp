#define main original_touch_test_main
#include "touch_controls_ui_tests.cpp"
#undef main
#include <string>
#include "src/draw/lv_draw_image_private.h"
static unsigned checked=0;
static bool has_text(lv_obj_t* o,const char* v){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),v))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(has_text(lv_obj_get_child(o,i),v))return true;return false;}
static void shot(lv_display_t* d,const std::vector<unsigned char>& p,const std::string& n){const char* folder=std::getenv("EARTHWILD_C2_SCREENSHOTS");if(!folder)return;lv_refr_now(d);FILE* f=std::fopen((std::string(folder)+"/"+n+".bgra").c_str(),"wb");assert(f);const auto bytes=std::size_t(lv_display_get_horizontal_resolution(d))*lv_display_get_vertical_resolution(d)*4;assert(bytes<=p.size()&&std::fwrite(p.data(),1,bytes,f)==bytes);std::fclose(f);}
static void buttons_fit(){lv_obj_update_layout(g.root);std::vector<lv_obj_t*> buttons;for(unsigned n=0;n<lv_obj_get_child_count(g.body);++n){auto* c=lv_obj_get_child(g.body,n);if(lv_obj_get_style_border_width(c,0)!=1||!lv_obj_has_flag(c,LV_OBJ_FLAG_CLICKABLE))continue;lv_area_t a;lv_obj_get_coords(c,&a);if(a.y2<TOP||a.y1>=BOTTOM)continue;assert(lv_obj_get_width(c)>=44&&lv_obj_get_height(c)>=44);lv_area_t owner;lv_obj_get_coords(g.body,&owner);assert(a.y1>=owner.y1&&a.y2<=owner.y2&&a.x1>=owner.x1&&a.x2<=owner.x2);for(auto* old:buttons){lv_area_t b;lv_obj_get_coords(old,&b);assert(std::min(a.x2,b.x2)<std::max(a.x1,b.x1)||std::min(a.y2,b.y2)<std::max(a.y1,b.y1));}buttons.push_back(c);++checked;}}
static unsigned command_images(lv_obj_t* o,Command cmd,int value,const lv_image_dsc_t* source,bool bound=false){
 for(unsigned n=0;n<lv_obj_get_event_count(o);++n){auto* descriptor=lv_obj_get_event_dsc(o,n);if(lv_event_dsc_get_cb(descriptor)!=event)continue;const auto* binding=static_cast<const Binding*>(lv_event_dsc_get_user_data(descriptor));bound|=binding->command==cmd&&binding->a==value;}
 // The portrait may be a decorative child of the stable touch target. Match
 // its actual species source so the permanent local NPC is never a duplicate.
 unsigned count=bound&&lv_obj_check_type(o,&lv_image_class)&&lv_image_get_src(o)==source?1u:0u;
 for(unsigned i=0;i<lv_obj_get_child_count(o);++i)count+=command_images(lv_obj_get_child(o,i),cmd,value,source,bound);
 return count;
}
static void text_end(){for(unsigned page=0;page<25&&g.chapterMore;++page){tap(find(g.root,Command::ChapterStoryNext));render();}assert(!g.chapterMore);buttons_fit();}
static void set_tile(State& s,unsigned x,unsigned y){s.world.x=x;s.world.y=y;s.world.inTown=0;s.world.camp=0;s.world.visited[y*9+x]=s.world.revealed[y*9+x]=1;s.event={};s.battle.phase=BattlePhase::None;s.pendingRecruitId=0;sealState(s);close();render();}
static unsigned landingLayouts=0,landingTaps=0;
static lv_area_t visible_bounds(lv_obj_t* o){
 lv_area_t r;lv_obj_get_coords(o,&r);
 // Image widgets keep a 96px layout box but LVGL advanced hit-testing uses
 // their scaled content rectangle; match that real touch geometry.
 if(lv_obj_check_type(o,&lv_image_class)){lv_point_t pivot{};lv_image_get_pivot(o,&pivot);lv_area_t local;lv_image_buf_get_transformed_area(&local,lv_obj_get_width(o),lv_obj_get_height(o),lv_image_get_rotation(o),lv_image_get_scale_x(o),lv_image_get_scale_y(o),&pivot);local.x1+=r.x1;local.x2+=r.x1;local.y1+=r.y1;local.y2+=r.y1;r=local;}
 lv_obj_get_transformed_area(o,&r,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);return r;
}
#ifdef HW_SD_GRAPHICS
static bool source_below(lv_obj_t* o,const lv_image_dsc_t* expected){if(lv_obj_check_type(o,&lv_image_class)&&lv_image_get_src(o)==expected)return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(source_below(lv_obj_get_child(o,i),expected))return true;return false;}
#endif
static lv_obj_t* caption_below(lv_obj_t* o,const char* text){if(lv_obj_check_type(o,&lv_label_class)&&!std::strcmp(lv_label_get_text(o),text))return o;for(unsigned i=lv_obj_get_child_count(o);i;--i)if(auto* found=caption_below(lv_obj_get_child(o,i-1),text))return found;return nullptr;}
static void landing_regression(State& s,lv_display_t* display,const std::vector<unsigned char>& pixels,const std::string& name){
 assert(chapterAtBase(s)&&s.monsterCount>=3);const State original=s;const auto hooks=g.hooks;const auto region=s.chapter.region;
 // Exercise the most crowded supported landing with three real local pets.
 for(unsigned i=0;i<3;++i){s.party[i]=i;s.chapter.residentWorld[i]=region;}s.partyCount=3;s.featuredSlot=0;sealState(s);const State crowded=s;
 for(const unsigned width:{410u,368u}){
  lv_display_set_resolution(display,width,width==410?502:448);hw_ui_init(&s,hooks);render();assert(g.panel==Panel::None&&g.scene);
  const auto scene=visible_bounds(g.scene);std::vector<lv_obj_t*> targets;
  auto* ship=find(g.scene,Command::ChapterBoard,1);auto* shelter=find(g.scene,Command::ChapterOpen,2);auto* stable=find(g.scene,Command::ChapterOpen,3);auto* nursery=find(g.scene,Command::ChapterOpen,4);
  assert(ship&&shelter&&stable&&bool(nursery)==chapter_magic());targets={ship,shelter,stable};if(nursery)targets.push_back(nursery);
  for(unsigned i=0;i<3;++i){auto* pet=find(g.scene,Command::PetTap,i);assert(pet);targets.push_back(pet);}
  std::vector<lv_area_t> bounds;for(auto* target:targets){assert(lv_obj_has_flag(target,LV_OBJ_FLAG_CLICKABLE));const auto r=visible_bounds(target);if(!(r.x1>=scene.x1&&r.y1>=scene.y1&&r.x2<=scene.x2&&r.y2<=scene.y2))std::fprintf(stderr,"landing width%u target%zu bounds%d,%d..%d,%d scene%d,%d..%d,%d\n",width,bounds.size(),r.x1,r.y1,r.x2,r.y2,scene.x1,scene.y1,scene.x2,scene.y2);assert(r.x1>=scene.x1&&r.y1>=scene.y1&&r.x2<=scene.x2&&r.y2<=scene.y2);assert(r.x2-r.x1>=40&&r.y2-r.y1>=40);for(const auto& old:bounds)assert(r.x2<old.x1||old.x2<r.x1||r.y2<old.y1||old.y2<r.y1);bounds.push_back(r);}++landingLayouts;
#ifdef HW_SD_GRAPHICS
  const auto* ready=art::chapterTwoProp(region,4,2);assert(ready&&ready->data&&source_below(ship,ready));
  // These are landmarks of the unchanged environment artwork, not ship
  // placement constants. Opaque feet/runners must remain on the TOP landing floor;
  // the former foreground/path position fails this independent constraint.
  const double padX=region==1?184:164,padY=region==1?45:70,padRx=region==1?70:65,padRy=region==1?37:30;
  assert(ready->header.cf==LV_COLOR_FORMAT_RGB565A8&&ready->header.w==112&&ready->header.h==112);
  const auto* alpha=ready->data+ready->header.stride*ready->header.h;const double scale=double(lv_obj_get_width(ship))/112.0;unsigned contacts=0;
  for(unsigned y=100;y<108;++y)for(unsigned x=0;x<112;++x)if(alpha[y*112+x]>=160){const double groundX=lv_obj_get_x(ship)+x*scale,groundY=lv_obj_get_y(ship)+y*scale;const double dx=(groundX-padX)/padRx,dy=(groundY-padY)/padRy;assert(dx*dx+dy*dy<=1.0);++contacts;}assert(contacts>80);

#endif
  const auto shipBounds=visible_bounds(ship);auto* vesselCaption=caption_below(ship,"Sail home");auto* location=caption_below(g.root,region==1?"Wayfarer Landing":"Lanternwake Landing");assert(vesselCaption&&location);const auto captionBounds=visible_bounds(vesselCaption),titleBounds=visible_bounds(location);if(!(captionBounds.x1>=shipBounds.x1&&captionBounds.x2<=shipBounds.x2&&captionBounds.y1>=shipBounds.y1&&captionBounds.y2<=shipBounds.y2))std::fprintf(stderr,"caption region%u width%u ship%d,%d..%d,%d caption%d,%d..%d,%d\n",region,width,shipBounds.x1,shipBounds.y1,shipBounds.x2,shipBounds.y2,captionBounds.x1,captionBounds.y1,captionBounds.x2,captionBounds.y2);assert(captionBounds.x1>=shipBounds.x1&&captionBounds.x2<=shipBounds.x2&&captionBounds.y1>=shipBounds.y1&&captionBounds.y2<=shipBounds.y2);assert(titleBounds.x2<shipBounds.x1||shipBounds.x2<titleBounds.x1||titleBounds.y2<shipBounds.y1||shipBounds.y2<titleBounds.y1);
  shot(display,pixels,name+(width==410?"-three-party":"-three-party-phone"));
  for(const bool caption:{false,true}){
   ship=find(g.scene,Command::ChapterBoard,1);auto* target=caption?caption_below(ship,"Sail home"):ship;assert(target);tap(target);render();assert(g.panel==Panel::ChapterPassenger&&g.chapterReturning&&!g.chapterBoardConfirm);assert(!std::memcmp(&s,&crowded,sizeof(s)));++landingTaps;
   assert(hw_ui_side_button(false));hw_ui_process_input();render();assert(g.panel==Panel::None&&chapterAtBase(s)&&find(g.scene,Command::ChapterBoard,1));assert(!std::memcmp(&s,&crowded,sizeof(s)));
  }
  // A redraw/re-entry leaves the same parked, ready vessel available.
  command(Command::ChapterOpen,2,0);render();assert(g.panel==Panel::ChapterBase);assert(hw_ui_side_button(false));hw_ui_process_input();render();assert(g.panel==Panel::None&&find(g.scene,Command::ChapterBoard,1));assert(!std::memcmp(&s,&crowded,sizeof(s)));
 }
 s=original;lv_display_set_resolution(display,410,502);hw_ui_init(&s,hooks);render();assert(chapterAtBase(s)&&find(g.scene,Command::ChapterBoard,1));assert(!std::memcmp(&s,&original,sizeof(s)));
}
int main(){lv_init();auto* display=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(display,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(display,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(display,[](lv_display_t* d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto* input=lv_indev_create();lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(input,[](lv_indev_t*,lv_indev_data_t* v){v->point={px,py};v->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 for(unsigned branch=1;branch<=2;++branch){
#ifdef HW_SD_GRAPHICS
  assert(art::chapterTwoScene(branch,0,false)&&art::chapterTwoProp(branch,0)&&art::chapterTwoNpc(branch==1?0:3));
#endif
  auto s=createGame(1337+branch,720);s.settings.setupComplete=1;s.breederUnlocked=1;s.world.guardianDefeated[0]=s.world.guardianDefeated[1]=s.world.townDiscovered[0]=s.world.townDiscovered[1]=1;s.monsters[0].growthShownStage=s.monsters[0].stage;
  for(unsigned i=1;i<3;++i){s.monsters[i]=s.monsters[0];s.monsters[i].id=s.monsters[i].lineageId=i+1;s.monsters[i].sex=i%2;s.lineage[i]={i+1,0,0,1};s.party[i]=i;}s.monsterCount=s.lineageCount=s.partyCount=3;s.nextMonsterId=4;s.ownedSpecies[0]=3;
  // The second salvage quest now requires an awake Dune carrier in the party.
  s.monsters[2].species=5;s.monsters[2].hp=s.monsters[2].sleepStartHp=stats(s.monsters[2]).hp;s.monsters[2].mp=s.monsters[2].sleepStartMp=stats(s.monsters[2]).mp;
  std::uint8_t dunePlan[3];naturalSpellPlan(5,dunePlan);for(unsigned n=0;n<3;++n)s.monsters[2].naturalLearnLevels[n]=spellDefinition(dunePlan[n]).minLearnLevel;
  s.ownedSpecies[0]=2;s.ownedSpecies[5]=1;s.catalog[5]=1;
  chapterSyncLegacy(s,branch-1,true);s.world.x=branch==1?7:2;s.world.y=branch==1?4:7;s.world.inTown=1;s.world.visited[s.world.y*9+s.world.x]=s.world.revealed[s.world.y*9+s.world.x]=1;sealState(s);assert(validateState(s));
  UiHooks hooks{};hooks.dispatch=[](Action a){auto r=act(*g.s,a);if(!r)std::fprintf(stderr,"Action %u/%u/%u/%u failed %s\n",unsigned(a.kind),a.a,a.b,a.c,r.message);return r;};hooks.link_owned=[](){return true;};hooks.touch_feedback=[](){++presses;};hooks.player_settings=[](UiPlayerSettings& p){p.avatar=g.s->chapter.branch-1;return true;};hw_ui_init(&s,hooks);command(Command::ChapterOpen,0,0);render();buttons_fit();shot(display,pixels,"before-accept");tap(find(g.root,Command::ChapterAction,unsigned(ChapterOp::AcceptRepairs)));render();assert(s.chapter.repairAccepted);shot(display,pixels,"route"+std::to_string(branch)+"-project");
  const auto gold=s.inventory.gold;const auto identities=std::array<EntityId,3>{s.monsters[0].id,s.monsters[1].id,s.monsters[2].id};
  for(unsigned part=0;part<3;++part){const auto q=chapterPart(branch,part);set_tile(s,q.x,q.y);auto* search=find(g.root,Command::ChapterAction,unsigned(ChapterOp::SearchPart));assert(search);tap(search);assert(s.chapter.partsFound&(1u<<part));command(Command::Back,0,0);s.world.x=branch==1?7:2;s.world.y=branch==1?4:7;s.world.inTown=1;sealState(s);command(Command::ChapterOpen,0,0);render();tap(find(g.root,Command::ChapterAction,unsigned(ChapterOp::InstallRepair)));assert(s.chapter.repairStage==part+1);command(Command::Back,0,0);}
  command(Command::ChapterOpen,0,0);render();tap(find(g.root,Command::ChapterBoard));render();buttons_fit();tap(find(g.root,Command::ChapterPassenger,1));render();shot(display,pixels,"route"+std::to_string(branch)+"-passenger");tap(find(g.root,Command::ChapterAction,unsigned(ChapterOp::Travel)));assert(s.chapter.region==branch&&s.partyCount==1&&s.party[0]==1&&s.monsterCount==3&&s.inventory.gold==gold);assert(s.chapter.residentWorld[0]==0&&s.chapter.residentWorld[1]==branch&&s.chapter.residentWorld[2]==0);for(unsigned i=0;i<3;++i)assert(s.monsters[i].id==identities[i]);command(Command::Back,0,0);render();shot(display,pixels,"route"+std::to_string(branch)+"-landing");landing_regression(s,display,pixels,"route"+std::to_string(branch)+"-landing");
  for(unsigned area=0;area<5;++area){const auto at=chapterArea(branch,area);set_tile(s,at.x,at.y);shot(display,pixels,"route"+std::to_string(branch)+"-settlement"+std::to_string(area));command(Command::ChapterOpen,10+area,0);render();text_end();tap(find(g.root,Command::ChapterChoice));render();assert(s.chapter.storySteps[branch-1][area]==1);command(Command::Back,0,0);
   const auto survey=chapterSurvey(branch,area);set_tile(s,survey.x,survey.y);tap(find(g.root,Command::ChapterAction,unsigned(ChapterOp::Survey)));assert(s.chapter.surveyFound[branch-1]&(1u<<area));command(Command::Back,0,0);chapterWalked(s,300);sealState(s);set_tile(s,at.x,at.y);command(Command::ChapterOpen,10+area,0);render();text_end();tap(find(g.root,Command::ChapterChoice));render();assert(s.chapter.storySteps[branch-1][area]==2);text_end();shot(display,pixels,"route"+std::to_string(branch)+"-story"+std::to_string(area));
   if(area<4){tap(find(g.root,Command::ChapterChoice));assert(s.chapter.areaCleared[branch-1]&(1u<<area));}else{tap(find(g.root,Command::ChapterAction,unsigned(ChapterOp::ChallengeBoss)));assert(s.battle.guardian&&s.battle.enemySpecies==(branch==1?39:57));Result won{};chapterBattleWon(s,won);s.battle={};sealState(s);}command(Command::Back,0,0);
  }
  set_tile(s,4,0);render();const unsigned bossSpecies=branch==1?39:57;const auto* bossFrame=art::chapterTwoMonster(bossSpecies,3,0);if(!bossFrame)bossFrame=art::monster(kSpecies[bossSpecies].id,3,0);assert(command_images(g.root,Command::ChapterOpen,14,bossFrame)==1);shot(display,pixels,"route"+std::to_string(branch)+"-boss-uncaught");s.chapter.bossRecruited|=1u<<branch;sealState(s);render();assert(!command_images(g.root,Command::ChapterOpen,14,bossFrame)&&has_text(g.root,"Visit the station"));shot(display,pixels,"route"+std::to_string(branch)+"-boss-recruited");s.chapter.bossRecruited&=~(1u<<branch);sealState(s);
  set_tile(s,4,7);command(Command::ChapterOpen,2,0);render();buttons_fit();assert(has_text(g.body,"Set up Magic Stable"));tap(find(g.root,Command::ChapterAction,unsigned(ChapterOp::SetUpStable)));assert(chapterBreedingAvailable(s));render();command(Command::Back,0,0);render();shot(display,pixels,"route"+std::to_string(branch)+"-landing-stable");landing_regression(s,display,pixels,"route"+std::to_string(branch)+"-landing-stable");command(Command::ChapterOpen,4,0);render();buttons_fit();assert(find(g.root,Command::PairChoose)&&find(g.root,Command::Open,unsigned(Panel::Eggs))&&find(g.root,Command::Open,unsigned(Panel::Shrine)));command(Command::Back,0,0);command(Command::ChapterOpen,5,0);render();buttons_fit();assert(has_text(g.body,"At Hearth"));tap(find(g.root,Command::ChapterTransfer,0));assert(s.chapter.residentWorld[0]==branch&&s.monsters[0].id==identities[0]);shot(display,pixels,"route"+std::to_string(branch)+"-transfer");command(Command::Back,0,0);
  command(Command::ChapterOpen,3,0);render();assert(at_stable());command(Command::Open,unsigned(Panel::Roster),0);render();assert(find(g.root,Command::SelectMonster,0)&&!find(g.root,Command::SelectMonster,2));command(Command::Back,0,0);command(Command::ChapterBoard,1,0);render();tap(find(g.root,Command::ChapterPassenger,1));render();tap(find(g.root,Command::ChapterAction,unsigned(ChapterOp::Return)));assert(!s.chapter.region&&s.partyCount==1&&s.party[0]==1&&s.inventory.gold==gold);assert(s.chapter.residentWorld[0]==branch&&s.chapter.residentWorld[1]==0&&s.chapter.residentWorld[2]==0);assert(validateState(s));assert(!presses);
  // An actual second crossing reaches the same parked vessel while offline.
  const State beforeRepeatCrossing=s;g.hooks.chapter_artwork_ready=[](){return false;};command(Command::ChapterBoard,0,0);render();tap(find(g.root,Command::ChapterPassenger,1));render();tap(find(g.root,Command::ChapterAction,unsigned(ChapterOp::Travel)));command(Command::Back,0,0);render();assert(chapterAtBase(s)&&find(g.scene,Command::ChapterBoard,1));shot(display,pixels,"route"+std::to_string(branch)+"-landing-reentry");tap(find(g.scene,Command::ChapterBoard,1));render();assert(g.panel==Panel::ChapterPassenger&&g.chapterReturning);tap(find(g.root,Command::ChapterPassenger,1));render();tap(find(g.root,Command::ChapterAction,unsigned(ChapterOp::Return)));command(Command::Back,0,0);render();assert(!std::memcmp(&s,&beforeRepeatCrossing,sizeof(s)));g.hooks.chapter_artwork_ready=nullptr;
  // Missing artwork blocks only first boarding; B always exits its panel.
  command(Command::Back,0,0);g.hooks.chapter_artwork_ready=[](){return false;};command(Command::ChapterOpen,0,0);render();assert(find(g.root,Command::ChapterBoard)&&!find(g.root,Command::ArtworkRepair));command(Command::ChapterBoard,0,0);render();assert(g.panel==Panel::ChapterPassenger);command(Command::Back,0,0);
  s.chapter.initializedWorlds&=~(1u<<branch);sealState(s);command(Command::ChapterOpen,0,0);render();assert(find(g.root,Command::ArtworkRepair));command(Command::ChapterBoard,0,0);assert(!s.chapter.region);command(Command::Back,0,0);s.chapter.initializedWorlds|=1u<<branch;sealState(s);g.hooks.chapter_artwork_ready=nullptr;
  // All branch story pages fit the same touch layout on phone and watch.
  lv_display_set_resolution(display,368,448);hw_ui_init(&s,hooks);command(Command::ChapterOpen,0,0);render();buttons_fit();lv_display_set_resolution(display,410,502);
 }
 assert(landingLayouts==8&&landingTaps==16);std::printf("PASS landing: %u route/stable/resolution layouts, %u ship and caption taps, three-party spacing, ready art, B/re-entry and unchanged synthetic state\n",landingLayouts,landingTaps);
 std::printf("PASS Chapter Two: both routes, six salvage searches/installs, one passenger, 10 authored story/survey arcs, no-touch haptics, Magic Stable transfer/local roster, anytime return, missing-artwork gate and %u large nonoverlapping controls\n",checked);
}
