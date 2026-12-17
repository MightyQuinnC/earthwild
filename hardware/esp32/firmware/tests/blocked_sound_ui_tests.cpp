#include "../ui/hearthwild_ui.cpp"
#include "../runtime/audio.hpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
int main(){static_assert(unsigned(UiCue::Blocked)==unsigned(hw::Sound::Blocked),"Native/UI cue IDs agree");lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto s=createGame(17,720);s.world.x=s.world.y=0;s.world.direction=0;s.world.revealed[0]=s.world.visited[0]=1;sealState(s);UiHooks hooks{};static unsigned warnings=0;hooks.cue=[](UiCue cue,unsigned char){assert(cue==UiCue::Blocked);++warnings;};hw_ui_init(&s,hooks);
 for(unsigned i=1;i<=30;++i){const auto r=addSteps(s,1);assert(r);hw_ui_result(r);assert(warnings==i/15&&s.world.x==0&&s.world.y==0);}
 hw_ui_set_display_awake(false);auto r=addSteps(s,15);hw_ui_result(r);assert(warnings==3);s.settings.soundEnabled=0;sealState(s);r=addSteps(s,15);hw_ui_result(r);assert(warnings==3&&validateState(s));State reload{};assert(importStatePayload(&s,sizeof(s),reload)&&!std::memcmp(&s,&reload,sizeof(s)));
 puts("PASS declined cue every15 blocked steps, no per-step spam, audible with screen asleep, sound-off respected, coordinates/save preserved and native/UI IDs agree");}
