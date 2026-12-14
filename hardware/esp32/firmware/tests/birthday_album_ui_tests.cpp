#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace hearthwild;
bool due=true,failClose=false;unsigned closes=0;hw::BirthdayMemory card{};
bool text(lv_obj_t*o,const char*t){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),t))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(text(lv_obj_get_child(o,i),t))return true;return false;}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(37,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);const auto original=s;
 card.game=s.gameUuid;card.year=2026;card.avatar=1;std::snprintf(card.playerName,20,"Birthday Quinn");card.total=20;card.counts[0]=12;card.counts[8]=8;
 UiHooks h{};h.player_settings=[](UiPlayerSettings&p){p.avatar=0;std::snprintf(p.playerName,20,"Current Quinn");return true;};h.birthday_due=[](){return due;};h.birthday_card=[](unsigned y,hw::BirthdayMemory&out){if(y&&y!=2026)return false;out=card;return true;};h.birthday_years=[](std::uint16_t*y,unsigned n){if(!n)return 0u;y[0]=2026;return 1u;};h.acknowledge_birthday=[](){Result r{};if(failClose){r.error=Error::Busy;return r;}++closes;due=false;return r;};
 hw_ui_init(&s,h);hw_ui_tick();render();assert(g.panel==Panel::Birthday&&g.birthdayStored&&g.birthdayCount==20&&g.birthdayRenderOk&&text(g.root,"2026")&&closes==0);
 // Midnight, bedtime, encounters, and notices cannot dismiss the card.
 due=false;s.wallMinute+=1440;s.monsters[0].sleeping=1;sealState(s);lv_tick_inc(120000);hw_ui_tick();assert(g.panel==Panel::Birthday);Result encounter{};encounter.events=Encounter;hw_ui_result(encounter);hw_ui_notice("Other event","Deferred");open(Panel::Settings);hw_ui_tick();assert(g.panel==Panel::Birthday&&g.birthdayCount==20&&g.birthdayRenderOk&&closes==0);
 failClose=true;command(Command::Back,0,0);assert(g.panel==Panel::Birthday);failClose=false;command(Command::Back,0,0);render();assert(g.panel==Panel::None&&closes==1&&g.playerProfile.avatar==0&&!std::strcmp(g.playerProfile.playerName,"Current Quinn"));
 s=original;hw_ui_init(&s,h);g.homeTown=g.homeRoom=true;g.player={5,3};command(Command::Interact,0,0);render();assert(g.panel==Panel::Desk);command(Command::Open,static_cast<int>(Panel::BirthdayAlbum),0);render();assert(text(g.root,"2026  -  20 monsters"));command(Command::BirthdayOpen,2026,0);render();assert(g.panel==Panel::Birthday&&!g.birthdayAuto&&g.birthdayCount==20);command(Command::Back,0,0);render();assert(g.panel==Panel::BirthdayAlbum&&closes==1);command(Command::Back,0,0);render();assert(g.panel==Panel::Desk);command(Command::Back,0,0);render();assert(g.panel==Panel::None);hw_ui_tick();assert(g.panel==Panel::None&&!std::memcmp(&s,&original,sizeof(s)));
 puts("PASS birthday-only auto display; stays past midnight/sleep/events; B-only durable dismissal; frozen 20-monster card with year at desk; profile restore and safe history; no game mutations");}
