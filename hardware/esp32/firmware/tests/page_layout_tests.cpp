#include "../ui/hearthwild_ui.cpp"
#include <vector>
#include <cstdio>
#include <cstring>
#include <cassert>
using namespace hearthwild;
static unsigned issues=0,views=0;
static bool isButton(lv_obj_t* o){return lv_obj_has_flag(o,LV_OBJ_FLAG_CLICKABLE)&&lv_obj_get_style_border_width(o,0)==1&&(lv_color_to_u32(lv_obj_get_style_bg_color(o,0))&0xffffff)==0x314d4c;}
static void audit(lv_obj_t* p,unsigned panel){
 for(unsigned i=0;i<lv_obj_get_child_count(p);++i){auto* a=lv_obj_get_child(p,i);if(lv_obj_has_flag(a,LV_OBJ_FLAG_HIDDEN))continue;
  if(isButton(a)){const int ax=lv_obj_get_x(a),ay=lv_obj_get_y(a),aw=lv_obj_get_width(a),ah=lv_obj_get_height(a);
   if(ah<40||aw<36){std::printf("SMALL panel %u %dx%d\n",panel,aw,ah);++issues;}
   if(p==g.body&&(ax<0||ax+aw>lv_obj_get_width(p)+2)){std::printf("WIDTH panel %u x=%d w=%d body=%d\n",panel,ax,aw,lv_obj_get_width(p));++issues;}
   for(unsigned j=i+1;j<lv_obj_get_child_count(p);++j){auto* b=lv_obj_get_child(p,j);if(!isButton(b)||lv_obj_has_flag(b,LV_OBJ_FLAG_HIDDEN))continue;const int bx=lv_obj_get_x(b),by=lv_obj_get_y(b),bw=lv_obj_get_width(b),bh=lv_obj_get_height(b);if(ax<bx+bw&&bx<ax+aw&&ay<by+bh&&by<ay+ah){std::printf("OVERLAP panel %u (%d,%d %dx%d) (%d,%d %dx%d)\n",panel,ax,ay,aw,ah,bx,by,bw,bh);++issues;}}
  }
  audit(a,panel);
 }
}
struct Control{lv_obj_t* object;lv_area_t area;};
static std::vector<Control> controls;
static void gather(lv_obj_t* p,lv_area_t clip){
 if(lv_obj_has_flag(p,LV_OBJ_FLAG_HIDDEN))return;
 lv_area_t a{};lv_obj_get_coords(p,&a);a.x1=std::max(a.x1,clip.x1);a.x2=std::min(a.x2,clip.x2);a.y1=std::max(a.y1,clip.y1);a.y2=std::min(a.y2,clip.y2);if(a.x2<a.x1||a.y2<a.y1)return;
 if(isButton(p))controls.push_back({p,a});
 for(unsigned i=0;i<lv_obj_get_child_count(p);++i)gather(lv_obj_get_child(p,i),a);
}
static bool ancestor(lv_obj_t* a,lv_obj_t* b){for(auto* p=lv_obj_get_parent(b);p;p=lv_obj_get_parent(p))if(p==a)return true;return false;}
static void crossAudit(unsigned panel){controls.clear();lv_area_t clip{};lv_obj_get_coords(g.root,&clip);gather(g.root,clip);for(unsigned i=0;i<controls.size();++i)for(unsigned j=i+1;j<controls.size();++j){const auto& a=controls[i];const auto& b=controls[j];if(ancestor(a.object,b.object)||ancestor(b.object,a.object))continue;const int dx=std::min(a.area.x2,b.area.x2)-std::max(a.area.x1,b.area.x1)+1,dy=std::min(a.area.y2,b.area.y2)-std::max(a.area.y1,b.area.y1)+1;if(dx>0&&dy>0){std::printf("VISIBLE OVERLAP panel %u size %d %d\n",panel,dx,dy);++issues;}}}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=1;s.world.inTown=1;s.world.x=2;s.world.y=7;s.world.revealed[65]=s.world.visited[65]=1;s.monsterCount=s.lineageCount=12;s.partyCount=3;s.nextMonsterId=13;for(unsigned i=0;i<12;++i){s.monsters[i]=s.monsters[0];s.monsters[i].id=s.monsters[i].lineageId=i+1;s.lineage[i]={i+1,0,0,1};s.monsters[i].sex=i%2;s.monsters[i].stage=s.monsters[i].growthShownStage=3;s.monsters[i].growth=100;s.monsters[i].level=30;s.monsters[i].activeCount=3;for(unsigned j=0;j<3;++j)s.monsters[i].activeSpells[j]=j;s.monsters[i].activeSpells[3]=0;s.monsters[i].spellHistory=7;s.monsters[i].naturalHistory=s.monsters[i].naturalSpells=7;s.monsters[i].hp=stats(s.monsters[i]).hp;s.monsters[i].mp=stats(s.monsters[i]).mp;}s.ownedSpecies[0]=12;for(unsigned i=0;i<3;++i){s.party[i]=i;s.world.guardianDefeated[i]=s.world.townDiscovered[i]=1;}s.breederUnlocked=1;s.inventory.gold=9999;s.inventory.food=20;s.inventory.treats[0]=s.inventory.treats[1]=s.inventory.treats[2]=20;s.inventory.wood=s.inventory.stone=s.inventory.dust=30;sealState(s);UiHooks hooks{};hooks.cook_home=[](unsigned){return Result{};};hooks.recipe_known=[](unsigned){return true;};hooks.chest_count=[](unsigned){return 10u;};hooks.learned_hints=[](){return (1ull<<46)-1;};hw_ui_init(&s,hooks);g.homeTown=g.homeRoom=false;g.innRoom=true;g.selected=0;g.parentA=0;g.parentB=1;g.familyFocus=1;g.chestItem=0;g.chestQuantity=1;g.bagQuantity=1;g.larkDestination=40;
 for(unsigned panel=1;panel<=unsigned(Panel::TravelerShow);++panel){std::printf("PAGE %u\n",panel);std::fflush(stdout);hw_ui_init(&s,hooks);g.homeTown=g.homeRoom=false;g.innRoom=true;g.parentA=0;g.parentB=1;g.panel=Panel(panel);g.bodyScroll=0;g.body=nullptr;g.petCount=0;g.historyCount=0;render();lv_obj_update_layout(g.root);audit(g.root,panel);crossAudit(panel);++views;
 if(g.panel==Panel::Bag||g.panel==Panel::Settings||g.panel==Panel::Clock||g.panel==Panel::Inheritance||g.panel==Panel::Monster){lv_refr_now(d);char path[100];std::snprintf(path,sizeof(path),"/tmp/ew187-panel-%u.bgra",panel);auto* f=std::fopen(path,"wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);}for(unsigned page=1;page<g.contentPages;++page){g.bodyScroll=page*g.contentStride;g.body=nullptr;render();lv_obj_update_layout(g.root);crossAudit(panel);++views;}lv_obj_clean(g.root);g.body=nullptr;}
 for(unsigned page=0;page<3;++page){g.panel=Panel::Monster;g.monsterInfoPage=page;g.bodyScroll=0;draw_bars();draw_panel();lv_obj_update_layout(g.root);audit(g.root,100+page);++views;lv_obj_clean(g.root);g.body=nullptr;}
 // Audit the actual battle layer with every submenu, and all initial setup steps.
 s.world.inTown=0;s.world.x=3;s.world.y=4;s.event={};s.battle={};sealState(s);assert(act(s,{ActionKind::StartEncounter}));assert(act(s,{ActionKind::ChooseCommands}));
 for(auto panel:{Panel::None,Panel::Items,Panel::Spells,Panel::Targets,Panel::Dialogue}){hw_ui_init(&s,hooks);g.panel=panel;g.pendingItem=3;render();lv_obj_update_layout(g.root);crossAudit(200+unsigned(panel));if(panel!=Panel::None){const auto before=s;command(Command::BattleRun,0,0);assert(!std::memcmp(&s,&before,sizeof(s)));}++views;}
 s.battle={};sealState(s);for(unsigned step=0;step<=unsigned(SetupStep::Ready);++step){hw_ui_init(&s,hooks);begin_setup(SetupStep(step));render();lv_obj_update_layout(g.root);crossAudit(300+step);++views;}
 std::printf("Audited %u panel states: %u issues\n",views,issues);return issues?1:0;}
