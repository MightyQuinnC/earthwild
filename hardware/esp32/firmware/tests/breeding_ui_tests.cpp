// Regression for archived family checks in the actual compatibility renderer.
#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
using namespace hearthwild;
namespace { bool kin=false;ArchiveStatus outcome=ArchiveStatus::Ok;unsigned calls=0;
ArchiveStatus relation(EntityId a,EntityId b,bool& value){assert(a==(EntityId{1}<<44));assert(b==a+1);++calls;value=kin;return outcome;}
bool text(lv_obj_t* o,const char* wanted){if(lv_obj_check_type(o,&lv_label_class)&&!std::strcmp(lv_label_get_text(o),wanted))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(text(lv_obj_get_child(o,i),wanted))return true;return false;}
}
int main(){lv_init();auto*d=lv_display_create(368,448);std::vector<unsigned char> pixels(368*448*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);
auto s=createGame(17,720);s.monsterCount=2;s.monsters[1]=s.monsters[0];s.monsters[0].id=EntityId{1}<<44;s.monsters[1].id=s.monsters[0].id+1;s.monsters[0].sex=static_cast<unsigned char>(Sex::Male);s.monsters[1].sex=static_cast<unsigned char>(Sex::Female);s.partyCount=2;s.party[1]=1;s.archiveHead.sequence=1;s.world.x=2;s.world.y=7;s.world.inTown=1;s.breederUnlocked=1;
UiHooks h{};h.family_related=relation;
for(unsigned mode=0;mode<4;++mode){kin=mode==1;outcome=mode==2?ArchiveStatus::IoError:ArchiveStatus::Ok;h.family_related=mode==3?nullptr:relation;hw_ui_init(&s,h);g.parentA=0;g.parentB=1;g.panel=Panel::Pair;const auto before=s;render();assert(!std::memcmp(&s,&before,sizeof(s)));assert(text(lv_screen_active(),LV_SYMBOL_PLUS)==(mode==0));assert(text(lv_screen_active(),"Family records unavailable. Try again.")==(mode>=2));}
assert(calls>=3);
 s.monsterCount=s.lineageCount=4;s.archiveHead={};s.partyCount=3;s.party[0]=0;s.party[1]=1;s.party[2]=2;
 for(unsigned i=0;i<4;++i){s.monsters[i]=s.monsters[0];s.monsters[i].stage=i==3?2:3;s.monsters[i].sex=i==0?static_cast<unsigned char>(Sex::Male):static_cast<unsigned char>(Sex::Female);s.monsters[i].id=s.monsters[i].lineageId=(EntityId{1}<<44)+i;s.lineage[i]={s.monsters[i].id,0,0,1};std::snprintf(s.monsters[i].nickname,20,"Pet%u",i);}
 hw_ui_init(&s,h);const auto pickerBefore=s;
 command(Command::PairChoose,0,0);render();assert(text(lv_screen_active(),"Select a monster to breed"));assert(text(lv_screen_active(),"Pet0")&&text(lv_screen_active(),"Pet1")&&!text(lv_screen_active(),"Pet3"));
 command(Command::Pair,0,0);render();assert(text(lv_screen_active(),"Select a mate"));assert(!text(lv_screen_active(),"Pet0")&&text(lv_screen_active(),"Pet1")&&!text(lv_screen_active(),"Pet3"));
 command(Command::Back,0,0);command(Command::Pair,1,0);render();assert(text(lv_screen_active(),"Pet0")&&!text(lv_screen_active(),"Pet2"));assert(!std::memcmp(&s,&pickerBefore,sizeof(s)));

 s.world.x=3;s.world.y=10;s.world.inTown=1;s.partyCount=1;s.party[0]=1;
 hw_ui_init(&s,h);g.panel=Panel::BagGive;g.bagItem=0;render();
 assert(text(lv_screen_active(),"Pet1")&&!text(lv_screen_active(),"Pet0")&&!text(lv_screen_active(),"Pet2"));
 const auto bagBefore=s;command(Command::BagTarget,0,0);assert(!std::memcmp(&s,&bagBefore,sizeof(s)));
 s.party[0]=2;render();assert(text(lv_screen_active(),"Pet2")&&!text(lv_screen_active(),"Pet1"));
 const auto staleBefore=s;command(Command::BagTarget,1,0);assert(!std::memcmp(&s,&staleBefore,sizeof(s)));
 s.party[0]=0;
 s.monsterCount=3;s.monsters[2]=s.monsters[0];s.monsters[2].id=s.monsters[0].id+2;
 s.lineage[2]={s.monsters[2].id,s.monsters[0].id,s.monsters[1].id,2};s.pendingRecruitId=s.monsters[2].id;
 s.monsters[0].bred=s.monsters[1].bred=1;
 hw_ui_init(&s,h);const auto before=s;render();
 assert(text(lv_screen_active(),"A new beginning")&&!text(lv_screen_active(),"Goodbye"));
 lv_tick_inc(7000);render();lv_refr_now(d);if(auto*f=std::fopen("/tmp/earthwild-goodbye.bgra","wb")){std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);}assert(text(lv_screen_active(),"Continue"));assert(!std::memcmp(&s,&before,sizeof(s)));
 g.dirty=false;auto* stableRootChild=lv_obj_get_child(g.root,0);
 for(unsigned i=0;i<30;++i){lv_tick_inc(16);hw_ui_tick();}
 assert(g.goodbyeReady&&lv_obj_get_child(g.root,0)==stableRootChild);
 lv_obj_t* goodbyeButton=nullptr;
 for(unsigned i=0;i<lv_obj_get_child_count(g.root);++i){auto* child=lv_obj_get_child(g.root,i);if(text(child,"Continue"))goodbyeButton=child;}
 assert(goodbyeButton);lv_obj_send_event(goodbyeButton,LV_EVENT_CLICKED,nullptr);assert(!s.pendingRecruitId);render();assert(!text(lv_screen_active(),"A new beginning"));
std::puts("PASS archived compatibility: unrelated enabled, relatives blocked, missing/error unavailable, 64-bit IDs and State untouched");}
