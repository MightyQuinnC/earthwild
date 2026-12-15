#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <vector>
#include <cstdio>
using namespace hearthwild;
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);hw_ui_init(&s,{});
 command(Command::Camp,1,0);assert(g.restConfirm&&!s.world.camp);command(Command::Back,0,0);assert(!g.restConfirm&&!s.world.camp);
 command(Command::Camp,1,0);command(Command::Interact,0,0);assert(s.world.camp&&s.monsters[0].sleeping);command(Command::Back,0,0);assert(s.world.camp&&s.monsters[0].sleeping);command(Command::WakeParty,0,0);assert(!s.monsters[0].sleeping);command(Command::Back,0,0);assert(!s.world.camp);
 // Zoom must drop both persistent camp and transient home/town scene/path state.
 s.world.guardianDefeated[0]=s.world.townDiscovered[0]=1;s.world.visited[13]=s.world.revealed[13]=1;s.world.camp=1;sealState(s);g.homeTown=g.homeRoom=true;g.pathCount=2;g.pathCursor=1;g.overnightRest=true;
 command(Command::Zoom,13,0);assert(!s.world.camp&&!s.world.inTown&&!g.homeTown&&!g.homeRoom&&!g.pathCount&&!g.overnightRest&&g.panel==Panel::None);assert(validateState(s));
 assert(act(s,{ActionKind::SetDirection,2}));for(unsigned n=0;n<300;++n){assert(addSteps(s,1));}assert(s.world.y==2&&validateState(s));
 // Towns cannot open a campsite confirmation, including after Zoom.
 s.world.x=4;s.world.y=1;sealState(s);command(Command::Camp,1,0);assert(!g.restConfirm&&!s.world.camp);
 puts("PASS camp confirm/cancel, sleep/B safety, awake B exit, Zoom leaves home/camp UI and resumes real-step travel, town camp restriction");
}
