#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
unsigned resets=0;
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);UiHooks h{};h.reset_game=[](){++resets;return Result{};};hw_ui_init(&s,h);const auto original=s;
 char message[1000]{};for(unsigned n=0;n<8;++n)std::strcat(message,"Pip remembers the hills beyond Hearth. There is still a lot to discover on the trail. ");hw_ui_notice("Pip",message);render();assert(g.noticeMore);const auto start=g.noticeStart;command(Command::TextNext,0,0);render();assert(g.noticeStart>start);unsigned pages=0;while(g.noticeMore){assert(++pages<20);command(Command::TextNext,0,0);render();}const auto last=g.noticeStart;command(Command::TextNext,0,0);assert(g.panel==Panel::Dialogue&&g.noticeStart==last&&!resets);command(Command::Back,0,0);
 open(Panel::Settings);command(Command::ResetGame,0,0);render();while(g.noticeMore){command(Command::TextNext,0,0);render();}assert(g.resetConfirm&&!resets);command(Command::TextNext,0,0);assert(!resets&&g.resetConfirm);command(Command::Back,0,0);assert(!resets&&!g.resetConfirm&&g.panel==Panel::Settings);
 open(Panel::Journal);render();const auto page=g.journalPage;command(Command::TextNext,0,0);assert(g.journalPage!=(page));g.homeTown=true;open(Panel::HearthGuide);render();command(Command::TextNext,0,0);assert(g.bodyScroll>0);assert(!std::memcmp(&original,&s,sizeof(s)));puts("PASS tappable multi-page dialogue/tutorial/journal, final-page B close, reset pagination never confirms deletion, no gameplay mutation");}
