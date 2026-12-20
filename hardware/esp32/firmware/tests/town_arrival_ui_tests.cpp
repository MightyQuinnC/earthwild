#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace hearthwild;
void walk(){for(unsigned n=0;n<100&&(g.pathCursor<g.pathCount||g.arrival!=Context::Arrival::None);++n){lv_tick_inc(100);hw_ui_tick();lv_timer_handler();}assert(g.pathCursor==g.pathCount&&g.arrival==Context::Arrival::None);render();}
void quiet(State& s){s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);}
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 for(unsigned town=0;town<3;++town){auto s=createGame(17,720);const unsigned x[]={4,7,2},y[]={1,4,7};s.world.x=x[town];s.world.y=y[town];s.world.inTown=1;s.world.guardianDefeated[0]=s.world.guardianDefeated[1]=1;s.world.townDiscovered[0]=s.world.townDiscovered[1]=1;s.world.townDiscovered[town]=s.world.revealed[y[town]*9+x[town]]=s.world.visited[y[town]*9+x[town]]=1;quiet(s);hw_ui_init(&s,{});render();
  command(Command::TownObjectTap,4,0);assert(g.panel==Panel::None);walk();assert(g.panel==Panel::Dialogue);command(Command::Back,0,0);render();
  command(Command::TownObjectTap,1,0);walk();assert(g.innRoom);command(Command::Back,0,0);render();
  command(Command::Back,0,0);assert(s.world.inTown);walk();assert(!s.world.inTown&&!s.world.camp);
  assert(act(s,{ActionKind::EnterTown}));hw_ui_init(&s,{});render();change_district();render();command(Command::TownObjectTap,6,0);walk();assert(g.panel==Panel::Dialogue);command(Command::Back,0,0);render();
  command(Command::Back,0,0);assert(g.monsterDistrict&&s.world.inTown);walk();assert(!g.monsterDistrict&&!s.world.inTown&&validateState(s));
  assert(act(s,{ActionKind::EnterTown}));hw_ui_init(&s,{});render();g.player={3,1};command(Command::Back,0,0);command(Command::TownTap,3,3);walk();assert(s.world.inTown&&g.player.y==3); // New tap cancels exit.
  command(Command::TownTap,3,6);walk();assert(!s.world.inTown); // Reaching the gate itself also exits.
 }
 auto s=createGame(17,720);quiet(s);assert(act(s,{ActionKind::EnterHome}));hw_ui_init(&s,{});render();command(Command::Back,0,0);render();command(Command::TownObjectTap,4,0);walk();assert(g.panel==Panel::HearthFriend);command(Command::Back,0,0);render();command(Command::TownObjectTap,3,0);walk();assert(g.homeRoom);
 command(Command::TownFurnitureTap,3,2);walk();assert(g.panel==Panel::HomeKitchen);command(Command::Back,0,0);render();command(Command::TownFurnitureTap,5,3);walk();assert(g.panel==Panel::Desk);command(Command::Back,0,0);render();command(Command::Back,0,0);render();command(Command::Back,0,0);walk();assert(!s.world.inTown&&!g.homeTown&&validateState(s));
 puts("PASS arrival auto-interacts with NPCs, guardians, inn, Pip, home and furniture; B walks out through both districts; gate taps exit; retarget cancels pending exit; saves valid");
}
