#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
unsigned resets=0;
bool text(lv_obj_t*o,const char*value){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),value))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(text(lv_obj_get_child(o,i),value))return true;return false;}
void all_warning(){render();unsigned pages=0;while(g.noticeMore){assert(++pages<12);command(Command::Interact,0,0);render();assert(!resets);}}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);const auto before=s;UiHooks h{};h.reset_game=[](){++resets;return Result{};};hw_ui_init(&s,h);open(Panel::Settings);
 for(unsigned n=0;n<3;++n){render();assert(!text(g.root,"Character")&&!text(g.root,"Birthday")&&!text(g.root,"Full setup"));settings_swipe(LV_DIR_LEFT);}assert(g.settingsPage==0);settings_swipe(LV_DIR_RIGHT);assert(g.settingsPage==2);render();assert(text(g.root,"Reset Game")&&text(g.root,"Updates")&&text(g.root,"Device information"));
 command(Command::ResetGame,0,0);assert(g.resetConfirm&&!resets);command(Command::Back,0,0);assert(g.panel==Panel::Settings&&!g.resetConfirm&&!resets);
 command(Command::ResetGame,0,0);all_warning();command(Command::Interact,0,0);assert(resets==1&&!g.resetConfirm&&!std::memcmp(&before,&s,sizeof(s)));
 resets=0;open(Panel::Settings);command(Command::ResetGame,0,0);hw_ui_notice("Other notice","Another message.");command(Command::Interact,0,0);assert(!resets&&!g.resetConfirm);
 puts("PASS 3 settings pages, removed character/birthday/full setup, safe reset warning pagination, B cancel, one explicit A confirmation, unrelated notice disarms reset; game unchanged");}
