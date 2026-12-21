#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include "../runtime/screen_policy.hpp"
#include <cstdio>
#include <vector>
#include <cstring>
using namespace hearthwild;
unsigned starts=0,stops=0;
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);const auto original=s;UiHooks h{};h.show_title=true;h.cue=[](UiCue c,unsigned char){if(c==UiCue::Title)++starts;else if(c==UiCue::Stop)++stops;else assert(false);};hw_ui_init(&s,h);hw_ui_set_display_awake(false);for(unsigned i=0;i<20;++i){lv_tick_inc(20);hw_ui_tick();}assert(!starts);hw_ui_set_display_awake(true);hw_ui_tick();assert(starts==1);for(unsigned i=0;i<1600;++i){lv_tick_inc(20);hw_ui_tick();}assert(starts==1&&!stops&&!g.titleDismissed);assert(hw::screenIdleMode(lv_display_get_inactive_time(d),false)==hw::ScreenIdleMode::Sleep);hw_ui_set_display_awake(false);hw_ui_tick();hw_ui_set_display_awake(true);hw_ui_tick();assert(starts==1);command(Command::TitleContinue,0,0);hw_ui_tick();assert(stops==1&&g.titleDismissed&&!std::memcmp(&original,&s,sizeof(s)));hw_ui_set_display_awake(false);hw_ui_set_display_awake(true);hw_ui_tick();assert(starts==1);s.settings.soundEnabled=0;sealState(s);hw_ui_init(&s,h);hw_ui_tick();assert(starts==1);command(Command::TitleContinue,0,0);assert(stops==1);puts("PASS title music once only when visible/awake, tap stop, no replay after wake, mute respected, no save mutation");}
