#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hearthwild;
UiWifiScan scan{};unsigned scans=0,joins=0;
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);const auto before=s;
 UiHooks hooks{};hooks.wifi_setup_available=true;hooks.wifi_scan=[](){++scans;scan.scanning=true;++scan.revision;return true;};hooks.wifi_scan_status=[](){return scan;};hooks.wifi_connect=[](const char*n,const char*p){assert(!std::strcmp(n,"Test network"));assert(!std::strcmp(p,"test-password"));++joins;};
 hw_ui_init(&s,hooks);command(Command::Open,static_cast<int>(Panel::Wifi),0);render();
 lv_obj_update_layout(g.root);
 assert(lv_obj_get_height(g.wifiSsid)==52&&lv_obj_get_height(g.wifiPassword)==52);
 lv_refr_now(d);auto*f=std::fopen("/tmp/earthwild-watch206-wifi.bgra","wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);
 command(Command::WifiScan,0,0);render();assert(scans==1&&g.wifiPicking&&g.wifiScan.scanning&&!g.wifiSsid);
 scan.scanning=false;scan.count=1;scan.revision++;std::strcpy(scan.rows[0].ssid,"Test network");scan.rows[0].secured=true;scan.rows[0].signal=-45;
 lv_tick_inc(300);hw_ui_tick();render();assert(g.wifiScan.count==1);
 command(Command::WifiChoose,0,0);render();assert(!g.wifiPicking&&g.wifiEditingPassword);assert(!g.wifiSsid&&g.wifiChosen&&!std::strcmp(g.wifiName,"Test network"));
 auto*kb=lv_obj_get_child(lv_obj_get_parent(g.wifiPassword),2);assert(lv_obj_check_type(kb,&lv_keyboard_class));
 lv_buttonmatrix_set_selected_button(kb,27);lv_obj_send_event(kb,LV_EVENT_VALUE_CHANGED,nullptr);assert(lv_keyboard_get_mode(kb)==LV_KEYBOARD_MODE_TEXT_UPPER);
 lv_buttonmatrix_set_selected_button(kb,0);lv_obj_send_event(kb,LV_EVENT_VALUE_CHANGED,nullptr);assert(!std::strcmp(lv_textarea_get_text(g.wifiPassword),"A"));
 lv_buttonmatrix_set_selected_button(kb,28);lv_obj_send_event(kb,LV_EVENT_VALUE_CHANGED,nullptr);assert(lv_keyboard_get_mode(kb)==LV_KEYBOARD_MODE_SPECIAL);
 lv_buttonmatrix_set_selected_button(kb,0);lv_obj_send_event(kb,LV_EVENT_VALUE_CHANGED,nullptr);assert(!std::strcmp(lv_textarea_get_text(g.wifiPassword),"A0"));
 lv_obj_update_layout(kb);assert(lv_obj_get_height(kb)==376&&lv_obj_get_width(kb)==360);
 lv_refr_now(d);f=std::fopen("/tmp/earthwild-watch206-typing.bgra","wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);
 lv_textarea_set_text(g.wifiPassword,"test-password");
 lv_keyboard_set_mode(kb,LV_KEYBOARD_MODE_TEXT_LOWER);lv_buttonmatrix_set_selected_button(kb,30);lv_obj_send_event(kb,LV_EVENT_VALUE_CHANGED,nullptr);assert(!g.wifiTyping);render();assert(g.wifiChosen&&!g.wifiSsid&&!std::strcmp(lv_textarea_get_text(g.wifiPassword),"test-password"));
 command(Command::WifiConnect,0,0);assert(joins==1);
 command(Command::WifiScan,0,0);render();command(Command::Back,0,0);render();assert(!g.wifiPicking&&g.panel==Panel::Wifi);assert(!std::strcmp(lv_textarea_get_text(g.wifiPassword),"test-password"));
 assert(!std::memcmp(&s,&before,sizeof(s)));assert(lv_obj_get_x(g.root)>=24&&lv_obj_get_y(g.root)>=24);
 std::puts("PASS asynchronous Wi-Fi picker, selected SSID, password handoff, rescan/back, enlarged inputs, round-screen safe area and unchanged saves");
}
