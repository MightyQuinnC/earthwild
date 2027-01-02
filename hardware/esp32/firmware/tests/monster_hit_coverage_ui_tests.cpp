#ifndef HW_MONSTER_HIT_UI
#define HW_MONSTER_HIT_UI "../ui/hearthwild_ui.cpp"
#endif
#include HW_MONSTER_HIT_UI
#include <cassert>
#include <cstdio>
#include <vector>
using namespace hearthwild;
static int px=0,py=0;static bool down=false;
#include <string>
static EntityId chosenRide=0;
static unsigned chosenAvatar=0;
static int observedPet=-1;
struct HitCase {const char* name;unsigned species[3],stage[3],featured;int rider;};
static const HitCase cases[]={
 {"slimes",{0,0,0},{3,3,3},0,-1},
 {"mixed-mount",{8,20,14},{3,3,3},2,2},
 {"tall-baby",{0,12,8},{3,1,3},0,1},
 {"new-world",{27,42,51},{3,3,3},1,1},
 {"sandsting-boy",{59,59,59},{1,2,3},0,0},
 {"sandsting-girl",{59,59,59},{1,2,3},1,1}
};
// Representative visible-body points that routed to the wrong teammate on
// frozen141. Replay them when the current raster still shows the same actor.
struct Witness {int x,y,actor;};
static const Witness oldWitness[2][4][4]={{
 {{108,259,1},{108,259,1},{108,257,1},{176,249,0}},
 {{108,255,0},{108,255,0},{108,261,0},{260,223,1}},
 {{108,227,1},{108,227,1},{108,227,1},{194,327,0}},
 {{114,293,0},{114,293,0},{114,291,0},{240,309,1}}
},
{
 {{96,228,1},{96,228,1},{96,224,1},{136,210,0}},
 {{96,228,0},{96,228,0},{96,228,0},{232,198,1}},
 {{96,202,1},{96,202,1},{96,202,1},{174,292,0}},
 {{100,260,0},{100,260,0},{100,260,0},{214,274,1}}
}};
static State fixture(const HitCase& test){
 auto s=createGame(17,720);s.settings.setupComplete=1;s.world.x=4;s.world.y=3;s.world.inTown=s.world.camp=0;s.world.revealed[31]=s.world.visited[31]=1;
 s.monsterCount=s.partyCount=s.lineageCount=3;s.nextMonsterId=4;s.featuredSlot=test.featured;
 for(auto& n:s.catalog)n=0;for(auto& n:s.ownedSpecies)n=0;
 for(unsigned i=0;i<3;++i){auto& m=s.monsters[i];m={};m.id=m.lineageId=i+1;m.species=test.species[i];m.stage=m.growthShownStage=test.stage[i];m.growth=m.stage==3?100:m.stage==2?40:0;m.level=m.stage==3?30:m.stage==2?15:5;m.grade=0x80;m.hunger=m.playNeed=20;m.cleanliness=m.bond=80;m.careDay=s.wallMinute/1440;
  std::snprintf(m.nickname,sizeof m.nickname,"%s",kSpecies[m.species].name);std::uint8_t plan[3];naturalSpellPlan(m.species,plan);for(unsigned n=0;n<3;++n)m.naturalLearnLevels[n]=spellDefinition(plan[n]).minLearnLevel;
  m.hp=m.sleepStartHp=stats(m).hp;m.mp=m.sleepStartMp=stats(m).mp;s.party[i]=i;s.lineage[i]={i+1,0,0,1};s.catalog[m.species]|=1;++s.ownedSpecies[m.species];
 }
 sealState(s);if(!validateState(s))std::fprintf(stderr,"Invalid synthetic fixture %s\n",test.name);assert(validateState(s));return s;
}
static int pet_target(lv_obj_t* o){
 for(auto* p=o;p;p=lv_obj_get_parent(p))for(unsigned n=0;n<lv_obj_get_event_count(p);++n){auto* d=lv_obj_get_event_dsc(p,n);if(lv_event_dsc_get_cb(d)!=event)continue;const auto* b=static_cast<const Binding*>(lv_event_dsc_get_user_data(d));if(b&&b->command==Command::PetTap)return b->a;}return -1;
}
static void actual_tap(lv_point_t p){
 px=p.x;py=p.y;down=true;lv_tick_inc(10);lv_timer_handler();hw_ui_tick();lv_tick_inc(20);lv_timer_handler();hw_ui_tick();down=false;lv_tick_inc(10);lv_timer_handler();hw_ui_tick();
}
int main(){
 lv_init();auto* display=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(display,LV_COLOR_FORMAT_ARGB8888);
 lv_display_set_flush_cb(display,[](lv_display_t* d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto* pointer=lv_indev_create();lv_indev_set_type(pointer,LV_INDEV_TYPE_POINTER);
 lv_indev_set_read_cb(pointer,[](lv_indev_t*,lv_indev_data_t* out){out->point={px,py};out->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 UiHooks h{};h.responsive_input=true;h.ride_monster=[](){return chosenRide;};h.player_settings=[](UiPlayerSettings& p){p.avatar=chosenAvatar;p.year=2026;p.month=12;p.day=11;return true;};h.dispatch=[](Action a){if(a.kind==ActionKind::PetTap)observedPet=a.a;return Result{};};
 const char* folder=std::getenv("EARTHWILD_MONSTER_HIT_OUTPUT");FILE* csv=nullptr;
 if(folder){csv=std::fopen((std::string(folder)+"/coverage.csv").c_str(),"w");assert(csv);std::fputs("width,case,pose,resident,visible,edges,correct,wrong,miss,wrong_edges,missed_edges,bad_x,bad_y,bad_target\n",csv);}
 static const char* poses[]={"idle","jiggle","walk","focus"};unsigned total=0,wrong=0,missed=0,edgeWrong=0,edgeMissed=0,scenes=0,contacts=0,badContacts=0,replayed=0;
 for(unsigned width:{410u,368u})for(unsigned testIndex=0;testIndex<sizeof(cases)/sizeof(cases[0]);++testIndex)for(unsigned pose=0;pose<4;++pose){
  const auto& test=cases[testIndex];auto state=fixture(test);if(pose==3)state.featuredSlot=(test.featured+1)%3;sealState(state);const State untouched=state;
  const unsigned height=width==410?502:448;lv_display_set_resolution(display,width,height);lv_display_set_buffers(display,pixels.data(),nullptr,width*height*4,LV_DISPLAY_RENDER_MODE_FULL);
  chosenAvatar=testIndex%2;chosenRide=test.rider<0?0:state.monsters[test.rider].id;observedPet=-1;down=false;hw_ui_init(&state,h);g.selected=state.party[featuredPartySlot(state)];
  if(pose==1)g.jiggleUntil=lv_tick_get()+650;if(pose==2)g.walkingUntil=lv_tick_get()+650;if(pose==3){g.previousFeaturedSlot=test.featured;g.featureTransitionUntil=lv_tick_get()+430;}
  render();lv_tick_inc(pose==3?130:90);lv_timer_handler();hw_ui_tick();lv_obj_update_layout(g.root);assert(g.petCount==3);
  lv_area_t scene{};lv_obj_get_coords(g.scene,&scene);lv_obj_get_transformed_area(g.scene,&scene,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);lv_point_t contact{};int wanted=-1,predicted=-1,contactClass=0;
  // Render exact owner IDs through the real LVGL rasterizer, then restore
  // image styles before querying input. Source art and geometry are untouched.
  struct Paint{lv_obj_t* object;lv_color_t color;lv_opa_t opacity;};std::vector<Paint> paint;
  static constexpr unsigned ownerColors[]={0xff0000,0x00ff00,0x0000ff};
  const auto colorOwner=[&](lv_obj_t* image,unsigned actor){if(!image)return;for(const auto& old:paint)if(old.object==image)return;paint.push_back({image,lv_obj_get_style_image_recolor(image,0),lv_obj_get_style_image_recolor_opa(image,0)});lv_obj_set_style_image_recolor(image,lv_color_hex(ownerColors[actor]),0);lv_obj_set_style_image_recolor_opa(image,LV_OPA_COVER,0);};
  for(unsigned i=0;i<g.petCount;++i)colorOwner(g.petImages[i],g.petIndices[i]);if(g.riderImage)colorOwner(g.riderImage,g.riderIndex);
  lv_obj_invalidate(lv_screen_active());lv_refr_now(display);std::vector<int> owner(width*height,-1);
  for(unsigned n=0;n<width*height;++n){const auto* pixel=&pixels[n*4];const unsigned color=(unsigned(pixel[2])<<16)|(unsigned(pixel[1])<<8)|pixel[0];for(unsigned actor=0;actor<3;++actor)if(color==ownerColors[actor])owner[n]=actor;}
  for(const auto& old:paint){lv_obj_set_style_image_recolor(old.object,old.color,0);lv_obj_set_style_image_recolor_opa(old.object,old.opacity,0);}
  for(unsigned i=0;i<g.petCount;++i){const int expected=g.petIndices[i];unsigned visible=0,edges=0,correct=0,bad=0,miss=0,badEdge=0,missEdge=0;lv_point_t first{-1,-1};int firstTarget=-1;
   for(int y=std::max(2,int(scene.y1));y<=std::min(int(height)-3,int(scene.y2));++y)for(int x=std::max(2,int(scene.x1));x<=std::min(int(width)-3,int(scene.x2));++x){
    if(owner[y*width+x]!=expected)continue;lv_point_t p{x,y};const bool edge=owner[y*width+x-2]!=expected||owner[y*width+x+2]!=expected||owner[(y-2)*width+x]!=expected||owner[(y+2)*width+x]!=expected;
    const int found=pet_target(lv_indev_search_obj(lv_screen_active(),&p));
    if(found!=expected&&width==368&&(testIndex==0||testIndex==4)&&pose==3){
     std::printf("FOCUS_BAD point%d,%d raster_actor%d hit_actor%d\n",x,y,expected,found);
     for(unsigned debug=0;debug<g.petCount;++debug){auto* im=g.petImages[debug];lv_area_t c{};lv_obj_get_coords(im,&c);lv_point_t pivot{};lv_image_get_pivot(im,&pivot);const auto* f=static_cast<const lv_image_dsc_t*>(lv_image_get_src(im));
      const double a=lv_image_get_rotation(im)*3.14159265358979323846/1800.0,dx=x-c.x1-pivot.x,dy=y-c.y1-pivot.y;
      const double sx=pivot.x+(dx*std::cos(a)+dy*std::sin(a))*256/lv_image_get_scale_x(im),sy=pivot.y+(-dx*std::sin(a)+dy*std::cos(a))*256/lv_image_get_scale_y(im);
      const auto at=[&](int xx,int yy){return xx<0||yy<0||xx>=f->header.w||yy>=f->header.h?-1:int(f->data[f->header.stride*f->header.h+yy*f->header.w+xx]);};
      std::printf("  IMAGE actor%u coords%d,%d..%d,%d pivot%d,%d rot%d scale%d,%d shiftY%ld source%.12f,%.12f flooralpha%d roundalpha%d frame%ux%u\n",g.petIndices[debug],c.x1,c.y1,c.x2,c.y2,pivot.x,pivot.y,lv_image_get_rotation(im),lv_image_get_scale_x(im),lv_image_get_scale_y(im),long(lv_obj_get_style_translate_y(im,0)),sx,sy,at(int(std::floor(sx)),int(std::floor(sy))),at(int(std::lround(sx)),int(std::lround(sy))),f->header.w,f->header.h);
     }
    }
    ++visible;edges+=edge;if(found==expected)++correct;else{if(found<0){++miss;missEdge+=edge;}else{++bad;badEdge+=edge;}if(first.x<0){first=p;firstTarget=found;}}
    const int issue=found==expected?0:found<0?1:2;if(wanted<0||issue>contactClass){contact=p;wanted=expected;predicted=found;contactClass=issue;}
   }
   if(csv)std::fprintf(csv,"%u,%s,%s,%u,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d\n",width,test.name,poses[pose],g.petIndices[i],visible,edges,correct,bad,miss,badEdge,missEdge,first.x,first.y,firstTarget);
   total+=visible;wrong+=bad;missed+=miss;edgeWrong+=badEdge;edgeMissed+=missEdge;
  }
  if(testIndex<4){const auto& witness=oldWitness[width==410?0:1][testIndex][pose];
  if(!contactClass&&owner[witness.y*width+witness.x]==witness.actor){contact={witness.x,witness.y};wanted=witness.actor;predicted=pet_target(lv_indev_search_obj(lv_screen_active(),&contact));++replayed;}}
  assert(!std::memcmp(&state,&untouched,sizeof state));
  if(folder){lv_obj_invalidate(lv_screen_active());lv_refr_now(display);auto* out=std::fopen((std::string(folder)+"/"+test.name+"-"+poses[pose]+"-"+std::to_string(width)+".bgra").c_str(),"wb");assert(out);assert(std::fwrite(pixels.data(),1,width*height*4,out)==width*height*4);std::fclose(out);}
  if(wanted>=0){actual_tap(contact);++contacts;badContacts+=observedPet!=wanted;std::printf("CONTACT %u %s %s at%d,%d expected%d search%d actual%d panel%d\n",width,test.name,poses[pose],contact.x,contact.y,wanted,predicted,observedPet,int(g.panel));assert(!std::memcmp(&state,&untouched,sizeof state));}++scenes;
 }
 if(csv){std::fclose(csv);csv=nullptr;}
 // Generous sprite targets must still cancel a drag and respect a new modal.
 auto controls=fixture(cases[0]);const State controlsBefore=controls;chosenRide=0;chosenAvatar=0;observedPet=-1;down=false;hw_ui_init(&controls,h);render();lv_obj_update_layout(g.root);
 const auto center=[&](){lv_area_t a;lv_obj_get_coords(g.petImage,&a);lv_point_t p{(a.x1+a.x2)/2,(a.y1+a.y2)/2};lv_obj_transform_point(lv_obj_get_parent(g.petImage),&p,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);return p;};
 auto p=center();px=p.x;py=p.y;down=true;lv_tick_inc(10);lv_timer_handler();hw_ui_tick();for(unsigned n=0;n<7;++n){px+=10;lv_tick_inc(10);lv_timer_handler();hw_ui_tick();}down=false;lv_tick_inc(10);lv_timer_handler();hw_ui_tick();if(!std::getenv("EARTHWILD_MONSTER_HIT_AUDIT"))assert(observedPet<0&&g.panel==Panel::None);assert(!std::memcmp(&controls,&controlsBefore,sizeof controls));
 observedPet=-1;hw_ui_init(&controls,h);render();lv_obj_update_layout(g.root);p=center();px=p.x;py=p.y;down=true;lv_tick_inc(10);lv_timer_handler();down=false;lv_tick_inc(10);lv_timer_handler();assert(g.inputPending);hw_ui_notice("Modal guard","This modal owns the next action.");render();hw_ui_process_input();if(!std::getenv("EARTHWILD_MONSTER_HIT_AUDIT"))assert(observedPet<0&&g.panel==Panel::Dialogue);assert(!std::memcmp(&controls,&controlsBefore,sizeof controls));
 if(!std::getenv("EARTHWILD_MONSTER_HIT_AUDIT"))std::puts("PASS generous sprite targets cancel deliberate drags and stale through-modal contacts; synthetic State unchanged");
 if(csv)std::fclose(csv);std::printf("HIT_AUDIT scenes%u visible%u wrong%u missed%u edge_wrong%u edge_missed%u contacts%u bad_contacts%u; synthetic-only/no hardware or player saves\n",scenes,total,wrong,missed,edgeWrong,edgeMissed,contacts,badContacts);
 std::printf("FROZEN141_WITNESS_REPLAY %u / 32\n",replayed);std::fflush(stdout);if(!std::getenv("EARTHWILD_MONSTER_HIT_AUDIT"))assert(!wrong&&!missed&&!badContacts);
}
