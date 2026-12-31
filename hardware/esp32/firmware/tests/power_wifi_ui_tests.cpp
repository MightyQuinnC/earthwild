#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hearthwild;
UiBattery battery{};unsigned reconnects=0,joins=0;UiWifiScan scan{};bool connected=false;const char* joinStatus="Connecting Wi-Fi, attempt 2...";
bool text(lv_obj_t*o,const char*t){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),t))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(text(lv_obj_get_child(o,i),t))return true;return false;}
void snap(lv_display_t*d,std::vector<unsigned char>&p,const char*path){lv_obj_update_layout(g.root);lv_refr_now(d);auto*f=std::fopen(path,"wb");assert(f);std::fwrite(p.data(),1,p.size(),f);std::fclose(f);}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);const auto original=s;
 UiHooks h{};h.battery_status=[](){return battery;};h.wifi_setup_available=true;h.wifi_saved_ssid=[](){return "Home network";};h.wifi_reconnect=[](){++reconnects;return true;};h.wifi_connect=[](const char*,const char*){++joins;};h.wifi_connected=[](){return connected;};h.network_status=[](){return joinStatus;};h.wifi_join=[](const char*,const char*){return false;};h.wifi_scan=[](){return true;};h.wifi_scan_status=[](){return scan;};
 battery={true,false,76};hw_ui_init(&s,h);render();assert(g.batteryLabel&&text(g.batteryLabel,"76%"));snap(d,pixels,"/tmp/ew148-battery.bgra");
 battery={true,true,76};lv_tick_inc(5001);hw_ui_tick();render();assert(!g.batteryLabel&&!text(g.root,"76%"));snap(d,pixels,"/tmp/ew148-charging.bgra");
 battery={true,false,100};lv_tick_inc(5001);hw_ui_tick();render();assert(g.batteryLabel&&text(g.batteryLabel,"100%"));battery={false,false,-1};lv_tick_inc(5001);hw_ui_tick();render();assert(g.batteryLabel&&text(g.batteryLabel,"--%"));
 command(Command::Open,static_cast<int>(Panel::Wifi),0);render();assert(text(g.root,"Password saved")&&text(g.root,"attempt 2")&&!g.wifiPassword&&!g.wifiSsid);command(Command::WifiReconnect,0,0);assert(reconnects==1&&!joins);snap(d,pixels,"/tmp/ew148-saved-wifi.bgra");
 command(Command::WifiScan,0,0);scan.count=1;std::strcpy(scan.rows[0].ssid,"Home network");scan.rows[0].secured=true;render();command(Command::WifiChoose,0,0);render();assert(reconnects==2&&!joins&&!g.wifiPassword&&!g.wifiTyping&&text(g.root,"Password saved"));
 command(Command::WifiPasswordEdit,0,0);render();assert(g.wifiTyping&&g.wifiChosen&&g.wifiPassword&&!g.wifiSsid&&std::strlen(lv_textarea_get_text(g.wifiPassword))==0);auto* input=g.wifiPassword;lv_textarea_set_text(input,"Typing stays");command(Command::WifiConnect,0,0);assert(g.wifiPassword==input&&g.wifiTyping&&!std::strcmp(lv_textarea_get_text(input),"Typing stays"));battery={true,false,75};lv_tick_inc(5001);hw_ui_tick();assert(g.wifiPassword==input&&!std::strcmp(lv_textarea_get_text(input),"Typing stays"));command(Command::WifiBack,0,0);render();assert(!joins);
 command(Command::Open,static_cast<int>(Panel::Wifi),0);render();command(Command::WifiScan,0,0);command(Command::WifiManual,0,0);render();assert(g.wifiSsid&&g.wifiPassword&&g.wifiUseManual);
 assert(!std::memcmp(&s,&original,sizeof(s)));puts("PASS saved-network view/reconnect without password entry or replacement, explicit password edit/cancel, manual other network; real percentage, charging icon and unknown readings; five-second updates and unchanged saves");}
