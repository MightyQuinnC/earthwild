#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
bool text(lv_obj_t*o,const char*s){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),s))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(text(lv_obj_get_child(o,i),s))return true;return false;}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 const unsigned xy[][2]={{4,1},{7,4},{2,7}};for(const auto& cell:xy){auto s=createGame(17,12*60);s.settings.setupComplete=1;s.world.x=cell[0];s.world.y=cell[1];s.world.inTown=1;s.world.revealed[cell[1]*9+cell[0]]=s.world.visited[cell[1]*9+cell[0]]=1;s.monsters[0].hp=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);UiHooks h{};h.dispatch=[](Action a){return act(*g.s,a);};hw_ui_init(&s,h);g.homeTown=g.homeRoom=false;render();g.player={5,3};const auto before=s;command(Command::Interact,0,0);render();assert(g.innRoom&&g.panel==Panel::None);command(Command::InnService,0,0);render();assert(g.panel==Panel::Inn&&text(g.root,"Rest for a while?")&&text(g.root,"Not now")&&g.contentPages==1);assert(!std::memcmp(&before,&s,sizeof(s)));command(Command::Back,0,0);render();assert(g.panel==Panel::None&&!std::memcmp(&before,&s,sizeof(s)));command(Command::InnService,0,0);render();command(Command::InnRest,0,0);render();assert(s.monsters[0].sleeping&&s.monsters[0].earlySleep&&s.monsters[0].hp==1&&s.world.inTown&&s.inventory.gold==before.inventory.gold-kInnPrice&&innSecondsRemaining(s)==600&&validateState(s));}
 puts("PASS all three inns ask before sleeping; Not now/B preserve entire state; Rest starts actual-time recovery without immediate healing or leaving town");}
