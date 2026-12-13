#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hearthwild;
unsigned beeps=0;
int main(){
 lv_init();auto*d=lv_display_create(368,448);std::vector<unsigned char> pixels(368*448*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);UiHooks hooks{};hooks.cue=[](UiCue c,unsigned char){if(c==UiCue::Error)++beeps;};hw_ui_init(&s,hooks);command(Command::HomeTown,0,0);assert(g.homeTown&&s.world.camp);g.player={3,6};const auto before=s;command(Command::TownExit,0,0);assert(!g.homeTown&&!s.world.camp&&!s.world.inTown);assert(!std::memcmp(s.monsters,before.monsters,sizeof(s.monsters))&&!std::memcmp(&s.inventory,&before.inventory,sizeof(s.inventory)));auto r=addSteps(s,300);hw_ui_result(r);assert(s.world.y==3);
 // A at the hometown gate uses the same safe departure as B.
 s.battle={};s.event={};s.world.x=s.world.y=4;sealState(s);command(Command::HomeTown,0,0);g.player={3,6};interact();assert(!g.homeTown&&!s.world.camp);
 s.world.x=4;s.world.y=0;s.world.direction=0;s.world.visited[4]=s.world.revealed[4]=1;sealState(s);beeps=0;
 for(unsigned step=1;step<=45;++step){r=addSteps(s,1);assert(r);hw_ui_result(r);assert(beeps==step/15);}assert(s.world.y==0&&g.panel==Panel::None);
 g.displayAwake=false;r=addSteps(s,15);hw_ui_result(r);assert(beeps==4);s.settings.soundEnabled=0;r=addSteps(s,15);hw_ui_result(r);assert(beeps==4);assert(validateState(s));
 std::puts("PASS hometown A/B exits resume travel without changing monsters/items; warning sound every 15 sensor steps, no modal, screen-off feedback and mute respected");
}
