#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <vector>
using namespace hearthwild;
bool has(lv_obj_t* o,const char* text){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),text))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(has(lv_obj_get_child(o,i),text))return true;return false;}
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.totalSteps=123456;s.monsters[0].growthShownStage=s.monsters[0].stage;for(auto& v:s.world.revealed)v=1;for(auto& v:s.world.visited)v=1;for(auto& v:s.world.townDiscovered)v=1;for(unsigned i=1;i<3;++i){s.monsters[i]=s.monsters[0];s.monsters[i].id=s.monsters[i].lineageId=s.nextMonsterId++;s.lineage[i]={s.monsters[i].id,0,0,1};s.party[i]=i;}s.monsterCount=s.lineageCount=s.partyCount=3;s.ownedSpecies[0]=3;std::strcpy(s.monsters[1].nickname,"Second");std::strcpy(s.monsters[2].nickname,"Third");sealState(s);assert(validateState(s));const auto before=s;
 UiHooks h{};h.daily_steps=[]()->std::uint64_t{return 456;};hw_ui_init(&s,h);open(Panel::Map);render();assert(lv_obj_get_x(g.body)==0&&lv_obj_get_y(g.body)==TOP&&lv_obj_get_width(g.mapViewport)==W&&lv_obj_get_height(g.mapViewport)==SCENE_H);assert(has(g.root,"Today: 456 steps")&&has(g.root,"Lifetime: 123456 steps")&&has(g.root,"Nearby"));
 for(unsigned n=0;n<12;++n){command(Command::MapScale,n%2?8:-8,0);render();lv_refr_now(d);assert(g.mapViewport&&!lv_obj_has_flag(g.body,LV_OBJ_FLAG_SCROLLABLE));}
 command(Command::Open,static_cast<int>(Panel::MapInfo),0);render();assert(g.panel==Panel::MapInfo&&has(g.root,"Local monsters"));command(Command::Back,0,0);render();assert(g.panel==Panel::Map);
 open(Panel::Settings);render();assert(has(g.root,"Wi-Fi")&&!has(g.root,"Updates")&&!lv_obj_has_flag(g.body,LV_OBJ_FLAG_SCROLLABLE));
 for(unsigned n=1;n<=4;++n){settings_swipe(LV_DIR_LEFT);render();assert(g.settingsPage==n%4);assert(lv_obj_get_scroll_y(g.body)==0);assert(lv_obj_get_scroll_bottom(g.body)<=0);}
 open(Panel::Bag);render();assert(g.contentPages>1&&!lv_obj_has_flag(g.body,LV_OBJ_FLAG_SCROLLABLE));const auto pages=g.contentPages;assert(content_swipe(LV_DIR_LEFT));assert(lv_obj_get_scroll_y(g.body)==g.contentStride&&g.bodyScroll==g.contentStride);
 render();assert(g.contentPages==pages&&lv_obj_get_scroll_y(g.body)==g.contentStride);content_swipe(LV_DIR_RIGHT);assert(!g.bodyScroll&&lv_obj_get_scroll_y(g.body)==0);
 g.teamPetView=true;g.selected=0;open(Panel::Monster);render();assert(cycle_party_monster(LV_DIR_TOP));render();assert(g.selected==1&&has(g.root,"Second"));assert(cycle_party_monster(LV_DIR_BOTTOM));render();assert(g.selected==0);assert(cycle_party_monster(LV_DIR_BOTTOM));render();assert(g.selected==2&&has(g.root,"Third"));
 h.wifi_setup_available=true;h.wifi_scan=[](){return true;};h.wifi_scan_status=[](){UiWifiScan scan{};scan.count=12;for(unsigned i=0;i<12;++i)std::snprintf(scan.rows[i].ssid,sizeof(scan.rows[i].ssid),"AP%u",i);return scan;};hw_ui_init(&s,h);g.wifiPicking=true;g.panel=Panel::Wifi;render();assert(g.wifiPage==0&&has(g.root,"AP0")&&!has(g.root,"AP3"));wifi_swipe(LV_DIR_LEFT);render();assert(g.wifiPage==1&&has(g.root,"AP3")&&!has(g.root,"AP0"));command(Command::WifiChoose,4,0);render();assert(!g.wifiPicking&&g.wifiChosen&&g.wifiTyping&&!std::strcmp(g.wifiName,"AP4"));
 assert(!std::memcmp(&s,&before,sizeof(s)));puts("PASS fully explored map/zoom refresh, counters/nearby, four non-scrolling Settings pages, item page snapping and preservation of all save bytes");
}
