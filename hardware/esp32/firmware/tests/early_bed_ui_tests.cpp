#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <vector>
#include <cstdio>
using namespace hearthwild;
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>p(410*502*4);lv_display_set_buffers(d,p.data(),nullptr,p.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto home=createGame(17,20*60);home.settings.setupComplete=1;home.world.inTown=1;home.monsters[0].wakeLockedUntilMinute=22*60;home.monsters[0].hp=1;sealState(home);hw_ui_init(&home,{});g.player={1,3};interact();assert(home.monsters[0].sleeping&&home.monsters[0].hp==1&&!home.monsters[0].wakeLockedUntilMinute&&validateState(home));
 auto camp=createGame(17,20*60);camp.settings.setupComplete=1;camp.world.x=3;camp.world.y=4;camp.world.revealed[39]=camp.world.visited[39]=1;camp.monsters[0].wakeLockedUntilMinute=22*60;camp.monsters[0].hp=1;sealState(camp);hw_ui_init(&camp,{});command(Command::Camp,1,0);render();assert(g.restConfirm);while(g.noticeMore){command(Command::Interact,0,0);render();}command(Command::Interact,0,0);assert(camp.world.camp&&camp.monsters[0].sleeping&&camp.monsters[0].hp==1&&!camp.monsters[0].wakeLockedUntilMinute&&validateState(camp));
 puts("PASS home bed and confirmed camp permit early bedtime despite a saved wake lock; no instant healing or save corruption");}
