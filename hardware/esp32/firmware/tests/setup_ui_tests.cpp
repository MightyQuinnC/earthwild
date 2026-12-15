#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <vector>
using namespace hearthwild;
unsigned commits=0;bool finish=false;UiPlayerSettings saved{};
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=0;sealState(s);auto before=s;
 UiHooks h{};h.player_settings=[](UiPlayerSettings& p){p=UiPlayerSettings{};p.year=2026;p.month=12;p.day=13;return true;};h.preview_player_settings=[](UiPlayerSettings&){return true;};h.time_zone_count=[]()->unsigned char{return 2;};h.time_zone_name=[](unsigned char i){return i?"Pacific":"UTC";};
 // Function hooks cannot capture: use the UI's state pointer for finish only.
 h.save_player_settings=[](const UiPlayerSettings& p,bool completing){saved=p;++commits;finish=completing;if(completing){g.s->settings.setupComplete=1;sealState(*g.s);}Result r{};return r;};
 auto capture=[&](const char* path){lv_refr_now(d);auto*f=std::fopen(path,"wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);};
 hw_ui_init(&s,h);begin_setup();render();command(Command::SetupNext,0,0);render();assert(g.setupStep==SetupStep::Profile&&!g.playerNameInput);capture("/tmp/ew127-character.bgra");
 auto*card=lv_obj_get_child(g.root,3);lv_obj_update_layout(card);assert(lv_obj_get_width(card)==172&&lv_obj_get_height(card)==272);
 command(Command::SetupAvatar,1,0);render();assert(g.setupStep==SetupStep::Name&&g.setupDraft.avatar==1&&!*lv_textarea_get_text(g.playerNameInput));lv_obj_update_layout(g.playerNameInput);assert(lv_obj_get_height(g.playerNameInput)==56);
 auto* nameKb=lv_obj_get_child(g.root,4);assert(lv_obj_check_type(nameKb,&lv_keyboard_class));lv_obj_update_layout(nameKb);assert(lv_obj_get_y(nameKb)==68&&lv_obj_get_height(nameKb)==376);capture("/tmp/ew127-name.bgra");lv_textarea_set_text(g.playerNameInput,"Quinn");command(Command::SetupNext,0,0);render();assert(g.setupStep==SetupStep::Date&&!std::strcmp(g.setupDraft.playerName,"Quinn"));
 capture("/tmp/ew127-date.bgra");g.setupDraft.year=2024;g.setupDraft.month=2;g.setupDraft.day=29;command(Command::SetupAdjust,static_cast<int>(SetupField::Year),1);assert(g.setupDraft.day==28&&g.setupDraft.year==2025);
 command(Command::SetupNext,0,0);render();assert(g.setupStep==SetupStep::Time);g.setupDraft.hour=0;g.setupDraft.minute=59;command(Command::SetupAdjust,static_cast<int>(SetupField::Period),1);assert(g.setupDraft.hour==12);command(Command::SetupAdjust,static_cast<int>(SetupField::Minute),1);assert(g.setupDraft.minute==0&&g.setupDraft.hour==12);
 const SetupStep steps[]={SetupStep::Zone,SetupStep::Dst,SetupStep::Sleep,SetupStep::Wake,SetupStep::Birthday,SetupStep::Sound,SetupStep::Ready};
 for(auto step:steps){command(Command::SetupNext,0,0);render();assert(g.setupStep==step);}
 assert(commits==0);command(Command::SetupNext,0,0);assert(commits==1&&finish&&!g.setupActive&&s.settings.setupComplete);assert(!std::memcmp(s.monsters,before.monsters,sizeof(s.monsters)));
 command(Command::SetupEdit,static_cast<int>(SetupStep::Time),0);render();assert(g.setupSingle&&g.setupStep==SetupStep::Time);command(Command::SetupAdjust,static_cast<int>(SetupField::Period),1);command(Command::SetupNext,0,0);assert(commits==2&&!finish&&!g.setupActive&&g.panel==Panel::Settings);
 command(Command::SetupEdit,static_cast<int>(SetupStep::Name),0);render();lv_textarea_set_text(g.playerNameInput,"Discard");command(Command::Back,0,0);assert(commits==2&&!g.setupActive&&g.panel==Panel::Settings);
 std::puts("PASS separate avatar/name/date/time/zone/DST/bed/wake/birthday/sound screens, large controls, leap-day clamping, AM/PM, independent Settings Save/Cancel and preserved monsters");
}
