#include "baby_fixture.hpp"
#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
using namespace hearthwild;
unsigned receipt=0,readWrites=0;bool update=false;
bool dotVisible(lv_obj_t* o){if(lv_obj_get_width(o)==7&&lv_obj_get_height(o)==7&&(lv_color_to_u32(lv_obj_get_style_bg_color(o,0))&0xffffff)==0xf07475)return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(dotVisible(lv_obj_get_child(o,i)))return true;return false;}
lv_obj_t* header(unsigned i){return lv_obj_get_child(g.headerBar,i);}
lv_obj_t* at(lv_obj_t* p,int x,int y){for(unsigned i=0;i<lv_obj_get_child_count(p);++i){auto* o=lv_obj_get_child(p,i);if(lv_obj_get_x(o)==x&&lv_obj_get_y(o)==y)return o;}assert(false);return nullptr;}
void redraw(){render();lv_obj_update_layout(g.root);}
int main(){lv_init();auto* d=lv_display_create(368,448);std::vector<unsigned char> pixels(368*448*4);lv_display_set_flush_cb(d,[](lv_display_t* d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);
 auto s=createBabyFixture(17,720);s.settings.setupComplete=1;s.reportCount=1;std::snprintf(s.reports[0].text,80,"A visitor left a message.");s.reports[0].outcome=5;s.reports[0].battleId=9;sealState(s);
 UiHooks h{};h.journal_read_receipt=[](){return receipt;};h.journal_mark_read=[](unsigned value){receipt=value;++readWrites;};h.update_available=[](){return update;};h.install_update=[](){update=false;};
 hw_ui_init(&s,h);redraw();assert(dotVisible(header(2))&&!dotVisible(header(0)));const auto original=s;
 command(Command::Open,static_cast<int>(Panel::Journal),0);redraw();assert(!dotVisible(header(2))&&readWrites==1&&!std::memcmp(&s,&original,sizeof(s)));
 hw_ui_init(&s,h);redraw();assert(!dotVisible(header(2)));auto elapsed=advanceTime(s,s.wallMinute+1,60);assert(elapsed);hw_ui_result(elapsed);redraw();assert(!dotVisible(header(2)));
 update=true;s.monsters[0].hunger=70;s.monsters[0].playNeed=70;sealState(s);command(Command::Navigate,0,0);redraw();assert(g.panel==Panel::Monster);command(Command::PetMenu,0,0);redraw();assert(dotVisible(header(0))&&!dotVisible(header(2))&&dotVisible(header(3)));assert(dotVisible(at(g.body,5,94))&&dotVisible(at(g.body,173,94)));
 command(Command::CareAction,static_cast<int>(ActionKind::Feed),0);command(Command::Back,0,0);redraw();assert(!dotVisible(at(g.body,5,94))&&dotVisible(at(g.body,173,94))&&dotVisible(header(0)));
 auto play=act(s,{ActionKind::Play,0});assert(play);hw_ui_result(play);redraw();assert(!dotVisible(header(0))&&!dotVisible(header(2))&&dotVisible(header(3)));
 s.world.inTown=1;g.innRoom=true;s.monsters[0].cleanliness=20;sealState(s);redraw();assert(dotVisible(at(g.body,173,174)));command(Command::CareAction,static_cast<int>(ActionKind::Wash),0);redraw();assert(!dotVisible(header(0))&&!dotVisible(at(g.body,173,174)));
 s.monsters[0].bond=23;sealState(s);redraw();assert(dotVisible(at(g.body,173,94)));play=act(s,{ActionKind::Play,0});assert(play);hw_ui_result(play);redraw();assert(s.monsters[0].bond==25&&!dotVisible(header(0)));
 auto& m=s.monsters[0];m.pendingSpells=m.spellHistory=m.naturalHistory=1;sealState(s);redraw();assert(dotVisible(header(0))&&!dotVisible(at(g.body,5,174)));auto learn=act(s,{ActionKind::LearnSpell,0,0,kNoIndex});assert(learn);hw_ui_result(learn);redraw();assert(!dotVisible(header(0))&&!dotVisible(at(g.body,5,174)));
 command(Command::Navigate,3,0);redraw();g.settingsPage=2;hw_ui_refresh();redraw();assert(dotVisible(at(g.body,3,88)));command(Command::Open,static_cast<int>(Panel::Updates),0);redraw();assert(dotVisible(at(g.body,173,160)));command(Command::UpdateInstall,0,0);redraw();assert(!dotVisible(header(3))&&!dotVisible(header(2)));
 s.monsters[1]=m;s.monsters[1].id=s.monsters[1].lineageId=s.nextMonsterId++;s.lineage[1]={s.monsters[1].id,0,0,1};s.monsterCount=s.lineageCount=2;++s.ownedSpecies[0];s.monsters[1].cleanliness=20;sealState(s);
 command(Command::Navigate,0,0);redraw();assert(!dotVisible(header(0))&&!stable_needs_care()&&!dotVisible(header(2)));auto freeze=act(s,{ActionKind::SetHibernation,1,1});assert(freeze);hw_ui_result(freeze);redraw();assert(!dotVisible(header(0))&&!stable_needs_care());
 s.world.x=4;s.world.y=1;s.world.inTown=1;s.world.revealed[13]=s.world.visited[13]=1;s.world.townDiscovered[0]=s.world.guardianDefeated[0]=s.world.townRestored[0]=1;s.inventory.wood=3;s.inventory.stone=2;sealState(s);
 command(Command::Navigate,2,0);redraw();assert(dotVisible(header(2)));auto accept=act(s,{ActionKind::AcceptQuest,0});assert(accept);hw_ui_result(accept);redraw();assert(dotVisible(header(2)));auto claim=act(s,{ActionKind::ClaimQuest,0});assert(claim);hw_ui_result(claim);redraw();assert(dotVisible(header(2))&&!dotVisible(header(1)));
 command(Command::Open,static_cast<int>(Panel::Journal),0);redraw();assert(!dotVisible(header(2)));assert(validateState(s));
 std::puts("PASS notifications: read/reload, separate icon ownership, nested care/bond/spell dots, partial vs full resolution, hibernation, completed update and quest claim clear their own badges; no save changes from reading");
}
