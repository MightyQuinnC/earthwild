#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hearthwild;
static int pointerX=0,pointerY=0;static bool pointerDown=false;
static unsigned dispatched=0;static lv_indev_t* pointer=nullptr;
static void sample(unsigned ms=10,bool logic=true){lv_tick_inc(ms);lv_timer_handler();if(logic)hw_ui_tick();}
static lv_obj_t* target(lv_obj_t* o,Command command,int argument=-999){for(unsigned i=0;i<lv_obj_get_event_count(o);++i){auto* e=lv_obj_get_event_dsc(o,i);if(lv_event_dsc_get_cb(e)!=event)continue;const auto* b=static_cast<Binding*>(lv_event_dsc_get_user_data(e));if(b->command==command&&(argument==-999||b->a==argument))return o;}for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(auto* found=target(lv_obj_get_child(o,i),command,argument))return found;return nullptr;}
static void point(lv_obj_t* o){assert(o);lv_obj_update_layout(g.root);lv_area_t a;lv_obj_get_coords(o,&a);lv_obj_get_transformed_area(o,&a,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);pointerX=(a.x1+a.x2)/2;pointerY=(a.y1+a.y2)/2;}
static void tap(lv_obj_t* o,bool drain=true,int drift=0){point(o);pointerDown=true;sample(20,false);pointerX+=drift;sample(10,false);pointerDown=false;sample(20,false);if(drain)hw_ui_tick();}
static void drag(lv_obj_t* o,int delta,unsigned samples,bool pauses=false){point(o);pointerDown=true;sample();for(unsigned n=0;n<samples;++n){if(!pauses||n%3)pointerX+=delta;sample();}pointerDown=false;sample();sample();}
static State fresh(){auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;for(unsigned i=1;i<3;++i){s.monsters[i]=s.monsters[0];s.monsters[i].id=s.monsters[i].lineageId=s.nextMonsterId++;s.lineage[i]={s.monsters[i].id,0,0,1};s.party[i]=i;}s.monsterCount=s.lineageCount=s.partyCount=3;s.ownedSpecies[0]=3;sealState(s);assert(validateState(s));return s;}
static UiHooks hooks(){UiHooks h{};h.responsive_input=true;h.dispatch=[](Action a){++dispatched;return act(*g.s,a);};return h;}
static void reset(State& s){pointerDown=false;s=fresh();hw_ui_init(&s,hooks());render();sample();assert(!g.ioBusy&&!g.inputPending&&g.panel==Panel::None);}
static void noChange(const State& before,const State& after){assert(!std::memcmp(&before,&after,sizeof before));}
static lv_obj_t* monsterImage(unsigned resident){for(unsigned i=0;i<g.petCount;++i)if(g.petIndices[i]==resident)return g.petImages[i];return nullptr;}
static void visibleEdge(lv_obj_t* image,lv_obj_t* hit){
 lv_obj_update_layout(g.root);const auto* frame=static_cast<const lv_image_dsc_t*>(lv_image_get_src(image));assert(frame&&frame->data);
 lv_area_t box;lv_obj_get_coords(image,&box);lv_point_t pivot{};lv_image_get_pivot(image,&pivot);bool found=false;lv_point_t edge{};
 const double a=lv_image_get_rotation(image)*3.141592653589793/1800.0;
 for(unsigned y=0;y<frame->header.h;++y)for(unsigned x=0;x<frame->header.w;++x){
  if(frame->header.cf==LV_COLOR_FORMAT_RGB565A8&&frame->data[frame->header.stride*frame->header.h+y*frame->header.w+x]<200)continue;
  const double dx=(int(x)-pivot.x)*lv_image_get_scale_x(image)/256.0,dy=(int(y)-pivot.y)*lv_image_get_scale_y(image)/256.0;
  lv_point_t p{int(std::lround(box.x1+pivot.x+dx*std::cos(a)-dy*std::sin(a))),int(std::lround(box.y1+pivot.y+dx*std::sin(a)+dy*std::cos(a)))};
  lv_obj_transform_point(lv_obj_get_parent(image),&p,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);
  if((!found||p.x<edge.x)&&lv_indev_search_obj(lv_screen_active(),&p)==hit){found=true;edge=p;}
 }
 assert(found);pointerX=edge.x;pointerY=edge.y;
}
int main(){
 lv_init();auto* display=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(display,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(display,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(display,[](lv_display_t* d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});pointer=lv_indev_create();lv_indev_set_type(pointer,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(pointer,[](lv_indev_t*,lv_indev_data_t* d){d->point={pointerX,pointerY};d->state=pointerDown?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});State s{};reset(s);
 // Slow motion, including pauses, must page rather than click the setting below.
 open(Panel::Settings);render();const auto initial=g.settingsPage;drag(target(g.root,Command::SetupEdit,int(SetupStep::Time)),-2,35);assert(g.panel==Panel::Settings&&g.settingsPage==(initial+1)%3&&!g.setupActive);drag(target(g.root,Command::SetupEdit),2,36,true);assert(g.panel==Panel::Settings&&g.settingsPage==initial&&!g.setupActive);puts("PASS gentle70px and paused48px Settings swipes without accidental setting activation");
 const auto accepted=g.performance.accepted;tap(target(g.root,Command::Navigate,1),true,12);assert(g.panel==Panel::Bag&&g.performance.accepted==accepted+1);sample();sample();assert(g.performance.accepted==accepted+1);
 reset(s);const auto before=s;const auto actions=dispatched;const auto count=g.performance.accepted;assert(hw_ui_begin_io());auto* bag=target(g.root,Command::Navigate,1);tap(bag,false);assert(g.inputPending&&g.panel==Panel::None);tap(bag,false);tap(target(g.root,Command::Navigate,3),false);hw_ui_process_input();assert(g.inputPending&&g.panel==Panel::None&&dispatched==actions);hw_ui_end_io();hw_ui_process_input();assert(!g.inputPending&&g.panel==Panel::Bag&&g.performance.accepted==count+1&&dispatched==actions);hw_ui_process_input();assert(g.performance.accepted==count+1);noChange(before,s);puts("PASS one safe header intent waits through storage and drains once, without replacement or duplicates");
 // Physical B and arrow paging are navigation, not game mutations.
 render();assert(hw_ui_begin_io());assert(hw_ui_side_button(false)&&g.inputPending);hw_ui_process_input();assert(g.panel==Panel::Bag);hw_ui_end_io();hw_ui_process_input();assert(g.panel==Panel::None);noChange(before,s);
 open(Panel::Settings);render();const auto page=g.settingsPage;assert(arrow_enabled(1));assert(hw_ui_begin_io());tap(target(g.root,Command::ArrowNavigate,1),false);assert(g.inputPending&&g.settingsPage==page);hw_ui_end_io();hw_ui_process_input();assert(g.settingsPage==(page+1)%3);noChange(before,s);puts("PASS Back and visible arrows defer read-only navigation during storage");
 // Stateful and index-sensitive commands must never be queued through storage.
 reset(s);const auto unchanged=s;const auto mutations=dispatched;const Command unsafe[]={Command::Sound,Command::ShopBuy,Command::Party,Command::Hibernate,Command::BreedConfirm,Command::RenameSave,Command::Interact,Command::ChapterAction};
 for(auto command:unsafe){auto* action=button(g.root,"mutating action",90,160,170,60,command,0,0);assert(hw_ui_begin_io());tap(action,false);assert(!g.inputPending);hw_ui_end_io();hw_ui_process_input();assert(dispatched==mutations);noChange(unchanged,s);lv_obj_delete(action);}puts("PASS game/settings/buy/breed/roster mutation intents remain blocked during storage");auto* sound=button(g.root,"Sound",90,160,170,60,Command::Sound);tap(sound);assert(dispatched==mutations+1&&s.settings.soundEnabled!=unchanged.settings.soundEnabled);
 // A replacement popup owns the screen, even after accepting a header intent.
 reset(s);assert(hw_ui_begin_io());tap(target(g.root,Command::Navigate,1),false);assert(g.inputPending);hw_ui_notice("Storage message","A different modal now owns the screen.");hw_ui_end_io();const auto stale=g.performance.stale;hw_ui_process_input();assert(g.panel==Panel::Dialogue&&!g.inputPending&&g.performance.stale==stale+1);noChange(unchanged,s);
 // Rebuilding objects keeps the old generation's input from hitting the new tree.
 reset(s);assert(hw_ui_begin_io());tap(target(g.root,Command::Navigate,1),false);assert(g.inputPending);hw_ui_end_io();render();const auto rebuilt=g.performance.stale;hw_ui_process_input();assert(g.panel==Panel::None&&!g.inputPending&&g.performance.stale==rebuilt+1);noChange(unchanged,s);
 reset(s);hw_ui_notice("Reset Game","Confirm before all data is erased.");g.resetConfirm=true;render();assert(hw_ui_begin_io());tap(target(g.root,Command::Navigate,1),false);assert(!g.inputPending);hw_ui_end_io();hw_ui_process_input();assert(g.panel==Panel::Dialogue&&g.resetConfirm);noChange(unchanged,s);puts("PASS owner/generation/popup/reset guards prevent stale or through-modal navigation");
 // A published newborn during IO must not reinterpret a queued UI Back as AckRecruit.
 reset(s);open(Panel::Bag);render();assert(hw_ui_begin_io());assert(hw_ui_side_button(false)&&g.inputPending);s.pendingRecruitId=s.monsters[2].id;sealState(s);const auto newborn=s;const auto newbornActions=dispatched;hw_ui_end_io();hw_ui_process_input();assert(s.pendingRecruitId==newborn.pendingRecruitId&&dispatched==newbornActions&&!g.inputPending);noChange(newborn,s);puts("PASS storage publication cannot turn deferred navigation into newborn acknowledgement");
 // A newly published event or battle also invalidates the old noncritical header intent.
 for(unsigned context=0;context<2;++context){reset(s);auto published=s;if(context){assert(act(published,{ActionKind::StartEncounter}));}else{published.event={EncounterType::Cache,published.nextBattleId++,0};published.interactUntilSecond=published.elapsedSecond+15;sealState(published);}assert(validateState(published));assert(hw_ui_begin_io());tap(target(g.root,Command::Navigate,1),false);assert(g.inputPending);s=published;const auto originalActions=dispatched;hw_ui_end_io();hw_ui_process_input();assert(!g.inputPending&&g.panel==Panel::None&&dispatched==originalActions);noChange(published,s);}puts("PASS deferred headers cannot hide newly published encounter/battle contexts");
 // The ordinary main-loop tick drains release intent before model-only redraws.
 reset(s);tap(target(g.root,Command::Navigate,1),false);assert(g.inputPending);g.dirty=true;++s.elapsedSecond;sealState(s);const auto modelStale=g.performance.stale;hw_ui_tick();assert(g.panel==Panel::Bag&&g.performance.stale==modelStale);
 // Explicit tap motion freezes while touched, then resumes after release.
 reset(s);assert(g.petCount==3);auto* pet=target(g.root,Command::PetTap,0);auto* heldImage=monsterImage(0);assert(heldImage);visibleEdge(heldImage,pet);g.jiggleUntil=lv_tick_get()+1000;const int angle=lv_image_get_rotation(heldImage),scale=lv_image_get_scale_x(heldImage),lift=lv_obj_get_style_translate_y(heldImage,LV_PART_MAIN);const auto portraitActions=dispatched,portraitAccepted=g.performance.accepted;const auto portraitSteps=s.totalSteps;const auto portraitTaps=s.world.tileTaps[40];pointerDown=true;for(unsigned n=0;n<15;++n){sample(20);assert(lv_image_get_rotation(heldImage)==angle&&lv_image_get_scale_x(heldImage)==scale&&lv_obj_get_style_translate_y(heldImage,LV_PART_MAIN)==lift);}pointerDown=false;sample(20);assert(g.panel==Panel::Care&&dispatched==portraitActions+1&&g.performance.accepted==portraitAccepted+1&&s.world.tileTaps[40]==portraitTaps+1&&s.totalSteps==portraitSteps);g.petPressMoved=true;tap(target(g.root,Command::Navigate,1));assert(g.panel==Panel::Bag);
 reset(s);g.jiggleUntil=lv_tick_get()+700;auto* active=monsterImage(0);assert(active);bool moved=false;for(unsigned n=0;n<12;++n){sample(40);moved|=lv_image_get_rotation(active)!=0;}assert(moved);
 puts("PASS stable held portrait under3-companion animation, brief tap reaction, next static-button press works");
 reset(s);g.walkingUntil=lv_tick_get()+12000;hw_ui_pet_reaction(UiPetExpression::Happy,0);
 for(unsigned frame=0;frame<240;++frame){sample(50);for(unsigned i=0;i<g.petCount;++i){assert(lv_image_get_rotation(g.petImages[i])==0);assert(lv_image_get_scale_x(g.petImages[i])==int(g.petScales[i]));assert(lv_obj_get_style_translate_y(g.petImages[i],LV_PART_MAIN)==0);}}
 tap(target(g.root,Command::PetTap,0));assert(g.panel==Panel::Care);bool tappedMotion=false;for(unsigned frame=0;frame<10;++frame){sample(40);auto* image=monsterImage(0);if(image)tappedMotion|=lv_image_get_rotation(image)!=0;}assert(tappedMotion);
 sample(1000);for(unsigned i=0;i<g.petCount;++i){assert(lv_image_get_rotation(g.petImages[i])==0&&lv_image_get_scale_x(g.petImages[i])==int(g.petScales[i])&&lv_obj_get_style_translate_y(g.petImages[i],LV_PART_MAIN)==0);}
 reset(s);puts("PASS automatic walking/reactions stay stationary; real tap moves briefly then returns to rest");
 noChange(unchanged,s);puts("PASS actual pointer priority regression: queued hardware-style input, no player saves or physical hardware");return 0;
}
