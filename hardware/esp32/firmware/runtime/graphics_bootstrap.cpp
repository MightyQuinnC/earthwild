#include "graphics_bootstrap.hpp"
#include "graphics_device.hpp"
#include "network.hpp"
#include "hw_board.h"
#include "hearthwild_ui.hpp"
#include "esp_ota_ops.h"
#include "esp_app_desc.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"
#include <atomic>
#include <algorithm>
#include <cstring>
#include <cstdio>
namespace hw {
namespace {
std::atomic<int> action{0};lv_obj_t* screen=nullptr;lv_obj_t* message=nullptr;lv_obj_t* password=nullptr;
unsigned page=0,wifiPage=0,loadProgress=0;lv_obj_t* loadingBar=nullptr;bool bootAwake=true,recoveryShown=false;lv_obj_t* previousScreen=nullptr;char ssid[33]{},secret[64]{},pickedNetwork[33]{};unsigned scanRevision=~0u;
WifiScan shownScan{};WifiSavedNetworks shownSaved{};bool manualNetwork=false,joinRejected=false,pickedSecured=true;
const esp_partition_t* previousGame=nullptr;
void text(const char* words,int y,int height=60){auto* label=lv_label_create(screen);lv_obj_set_pos(label,40,y);lv_obj_set_size(label,330,height);lv_obj_set_style_text_font(label,&lv_font_montserrat_24,0);lv_label_set_text(label,words);}
void button(const char* words,int y,int value,int x=30,int width=350){auto* b=lv_button_create(screen);lv_obj_set_pos(b,x,y);lv_obj_set_size(b,width,60);lv_obj_set_style_radius(b,12,0);auto* label=lv_label_create(b);lv_label_set_text(label,words);lv_obj_set_style_text_font(label,&lv_font_montserrat_18,0);lv_obj_center(label);lv_obj_add_event_cb(b,[](lv_event_t* e){const int value=int(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));if(value==3&&password)std::snprintf(secret,sizeof(secret),"%s",lv_textarea_get_text(password));if(value==11&&password)std::snprintf(ssid,sizeof(ssid),"%s",lv_textarea_get_text(password));if(value>=100&&value<112&&unsigned(value-100)<shownScan.count){std::snprintf(pickedNetwork,sizeof(pickedNetwork),"%s",shownScan.rows[value-100].ssid);pickedSecured=shownScan.rows[value-100].secured;}if(value>=200&&value<206&&unsigned(value-200)<shownSaved.count)std::snprintf(pickedNetwork,sizeof(pickedNetwork),"%s",shownSaved.rows[value-200].ssid);action=value;},LV_EVENT_CLICKED,reinterpret_cast<void*>(intptr_t(value)));}
void draw(){
 lv_obj_set_style_pad_all(screen,0,0);lv_obj_clean(screen);password=nullptr;message=nullptr;loadingBar=nullptr;
 if(page==0){message=lv_label_create(screen);lv_obj_set_width(message,330);lv_obj_set_style_text_font(message,&lv_font_montserrat_24,0);lv_obj_set_style_text_align(message,LV_TEXT_ALIGN_CENTER,0);lv_label_set_text(message,"EarthWild\nLoading");lv_obj_align(message,LV_ALIGN_CENTER,0,-20);loadingBar=lv_bar_create(screen);lv_obj_set_pos(loadingBar,60,290);lv_obj_set_size(loadingBar,290,14);lv_bar_set_range(loadingBar,0,100);lv_obj_set_style_bg_color(loadingBar,lv_color_hex(0x315351),LV_PART_MAIN);lv_obj_set_style_bg_color(loadingBar,lv_color_hex(0xffedbd),LV_PART_INDICATOR);lv_obj_set_style_radius(loadingBar,7,LV_PART_MAIN);lv_obj_set_style_radius(loadingBar,7,LV_PART_INDICATOR);lv_obj_remove_flag(loadingBar,LV_OBJ_FLAG_CLICKABLE);lv_bar_set_value(loadingBar,loadProgress,LV_ANIM_OFF);button("Help",365,7,120,170);return;}
 if(page==3){text("Loading Help",25);message=lv_label_create(screen);lv_obj_set_pos(message,30,90);lv_obj_set_size(message,350,100);lv_obj_set_style_text_font(message,&lv_font_montserrat_18,0);button("Retry loading",200,1);button("Wi-Fi",265,2);if(previousGame)button("Previous version",330,4);button("B: Play offline",395,6);return;}
 if(page==1){text("Choose Wi-Fi",25,44);shownScan=network_scan_status();unsigned row=0;for(unsigned i=wifiPage*2;i<shownScan.count&&row<2;++i)button(shownScan.rows[i].ssid,80+row++*70,100+i);if(!shownScan.count)text(shownScan.scanning?"Searching...":"No networks found.",90,100);button("Scan again",230,2,35,160);button("Next networks",230,5,215,160);button("Saved networks",310,9,35,160);button("Add hidden",310,8,215,160);button("B: Back",400,6);return;}
 if(page==4){text("Saved Wi-Fi",25,44);shownSaved=network_saved_networks();unsigned row=0;for(unsigned i=wifiPage*3;i<shownSaved.count&&row<3;++i)button(shownSaved.rows[i].ssid,80+row++*70,200+i);if(!shownSaved.count)text("No saved networks.",95,100);button("Next saved",310,10,35,160);button("Other network",310,2,215,160);button("B: Back",400,6);return;}
 const bool nameEntry=page==5;
 text(joinRejected?"Could not submit. Try again.":nameEntry?"Wi-Fi name":ssid,20,40);password=lv_textarea_create(screen);lv_obj_set_pos(password,30,65);lv_obj_set_size(password,350,50);lv_textarea_set_one_line(password,true);lv_textarea_set_password_mode(password,!nameEntry);lv_textarea_set_max_length(password,nameEntry?32:63);lv_textarea_set_text(password,nameEntry?ssid:secret);lv_textarea_set_placeholder_text(password,nameEntry?"Exact network name":"Password");auto* kb=lv_keyboard_create(screen);lv_obj_set_align(kb,LV_ALIGN_TOP_LEFT);lv_obj_set_pos(kb,25,125);lv_obj_set_size(kb,360,260);hearthwild::hw_ui_large_keyboard(kb);lv_keyboard_set_mode(kb,LV_KEYBOARD_MODE_TEXT_LOWER);lv_keyboard_set_textarea(kb,password);button(nameEntry?"Next":"Connect",400,nameEntry?11:3,35,160);button("B: Back",400,6,215,160);
}
// Actions carry the SSID captured from the displayed list, never a fresh
// list index that might have changed while the tap was queued.
int savedNetworkIndex(const char* name){const auto saved=network_saved_networks();for(unsigned i=0;i<saved.count;++i)if(!std::strcmp(saved.rows[i].ssid,name))return int(i);return -1;}
void wifiAction(int pressed,bool busy,bool networkAvailable,std::int64_t now,bool& retry,std::int64_t& nextAuto){
 auto connected=[&](){std::memset(secret,0,sizeof(secret));joinRejected=false;page=0;retry=true;nextAuto=now+2000000;};
 if(pressed==2&&!busy&&networkAvailable){page=1;wifiPage=0;joinRejected=false;network_scan();scanRevision=~0u;}
 if(pressed==5){const auto scan=network_scan_status();wifiPage=(wifiPage+1)%std::max(1u,(unsigned(scan.count)+1)/2);}
 if(pressed==9&&!busy){page=4;wifiPage=0;}
 if(pressed==10){const auto saved=network_saved_networks();wifiPage=(wifiPage+1)%std::max(1u,(unsigned(saved.count)+2)/3);}
 if(pressed==8&&!busy){page=5;manualNetwork=true;joinRejected=false;ssid[0]=0;std::memset(secret,0,sizeof(secret));}
 if(pressed==11&&page==5){if(ssid[0]){page=2;joinRejected=false;}else joinRejected=true;}
 if(pressed==6){page=page==2?(manualNetwork?5:1):page==5||page==4?1:page==1?3:0;joinRejected=false;std::memset(secret,0,sizeof(secret));}
 if(!busy&&((pressed>=100&&pressed<112)||(pressed>=200&&pressed<206))){
  const int saved=savedNetworkIndex(pickedNetwork);
  if(saved>=0){if(network_connect_saved(unsigned(saved)))connected();else joinRejected=true;}
  else if(pressed<200){std::snprintf(ssid,sizeof(ssid),"%s",pickedNetwork);secret[0]=0;manualNetwork=false;joinRejected=false;page=2;if(!pickedSecured){if(network_save_network(ssid,"",false))connected();else joinRejected=true;}}
 }
 if(pressed==3&&!busy&&page==2){if(network_save_network(ssid,secret,manualNetwork))connected();else joinRejected=true;}
}
void controlsBusy(bool busy){for(unsigned i=0;i<lv_obj_get_child_count(screen);++i){auto* object=lv_obj_get_child(screen,i);if(!lv_obj_check_type(object,&lv_button_class))continue;for(unsigned event=0;event<lv_obj_get_event_count(object);++event){const auto value=int(reinterpret_cast<intptr_t>(lv_event_dsc_get_user_data(lv_obj_get_event_dsc(object,event))));if(value!=1&&value!=2&&value!=4)continue;if(busy)lv_obj_add_state(object,LV_STATE_DISABLED);else lv_obj_remove_state(object,LV_STATE_DISABLED);}}}
void show(const char* words){if(page==3&&message&&std::strcmp(lv_label_get_text(message),words))lv_label_set_text(message,words);}
void updateProgress(unsigned value){loadProgress=std::max(loadProgress,std::min(100u,value));if(page==0&&loadingBar)lv_bar_set_value(loadingBar,loadProgress,LV_ANIM_OFF);}
void verifyProgress(unsigned done,unsigned total){
 if(!done||done==total||done%100==0)ESP_LOGI("hw_graphics","Checking artwork %u/%u",done,total);
 hw_board_event_t event{};while(hw_board_poll_event(&event,0)){if(event.type==HW_BOARD_PWR_LONG){hw_board_power_off();}else if(event.type==HW_BOARD_PWR_SHORT||event.type==HW_BOARD_TOUCH_WAKE){bootAwake=event.type==HW_BOARD_TOUCH_WAKE||!bootAwake;hw_board_set_screen_awake(bootAwake);}}
 if(hw_board_gui_lock(100)){const int pressed=action.exchange(0);if(pressed==7){page=3;draw();}else if(pressed==6&&page==3){graphics::cancelVerification();graphics::enableOffline();page=0;action=13;draw();}else if(pressed)action=pressed;char words[160];std::snprintf(words,sizeof(words),"Checking artwork %u%%\n%u of %u files\nYour save stays safe.",total?done*100/total:0,done,total);show(words);updateProgress(total?done*95/total:0);controlsBusy(true);hw_board_gui_unlock();}
 // Verification is active work, not a blank unresponsive startup.
 vTaskDelay(pdMS_TO_TICKS(1));
}

}
void graphics_bootstrap(bool networkAvailable){
 (void)networkAvailable;
 // Local cached files are decoded and hash-checked on demand. Never require
 // Wi-Fi or a complete newer pack before the player can open their save.
 graphics::mount();graphics::enableOffline();
 // Keep the full immutable index pin in the application for release-package
 // validation even when the optional Help routine is removed by the linker.
 ESP_LOGI("hw_graphics","Cached artwork %.12s; files validated on demand",graphics::requiredIndexSha());
}
void graphics_bootstrap_help(bool networkAvailable){
 if(graphics::complete())return;
 ESP_LOGI("hw_graphics","Required artwork index %.12s",graphics::requiredIndexSha());
 while(!hw_board_gui_lock(1000))vTaskDelay(pdMS_TO_TICKS(20));
 previousScreen=lv_screen_active();screen=lv_obj_create(nullptr);lv_obj_set_style_bg_color(screen,lv_color_hex(0x183734),0);lv_obj_set_style_text_color(screen,lv_color_hex(0xffedbd),0);lv_obj_remove_flag(screen,LV_OBJ_FLAG_SCROLLABLE);lv_screen_load(screen);action=0;recoveryShown=false;loadProgress=0;page=0;draw();show("Checking graphics card...\nYour saved game stays internal.");hw_board_gui_unlock();
 // The first migration may return to the previous embedded-art firmware before
 // game/save initialization. A later compatible SD game can use retained blobs.
 previousGame=esp_ota_get_next_update_partition(nullptr);esp_app_desc_t desc{};if(!previousGame||esp_ota_get_partition_description(previousGame,&desc)!=ESP_OK||std::strcmp(desc.project_name,"hearthwild"))previousGame=nullptr;
 if(hw_board_gui_lock(1000)){draw();show("Checking graphics card...");hw_board_gui_unlock();}
 bootAwake=!hw_board_overnight_maintenance_boot();hw_board_set_screen_awake(bootAwake);hw_board_set_screen_dimmed(false);
 bool mounted=graphics::mount();bool verified=mounted&&graphics::verifyCurrent(verifyProgress);bool retry=true,powerDown=false,awake=bootAwake;auto lastTouch=esp_timer_get_time();auto nextAuto=lastTouch;char detail[240]{};
 while(!verified){
  const auto now=esp_timer_get_time();hw_board_battery_t battery{};const bool plugged=hw_board_battery(&battery)==ESP_OK&&battery.usb_present;
  if(networkAvailable)network_tick(720,1320,360,!awake,plugged&&!powerDown,false,false);
  hw_board_event_t input{};while(hw_board_poll_event(&input,0)){
   if(input.type==HW_BOARD_PWR_LONG){powerDown=true;}
   if(input.type==HW_BOARD_TOUCH_WAKE||input.type==HW_BOARD_PWR_SHORT){awake=input.type==HW_BOARD_TOUCH_WAKE||!awake;hw_board_set_screen_awake(awake);bootAwake=awake;lastTouch=now;}
  }
  const int pressed=action.exchange(0);if(pressed){lastTouch=now;if(!awake){awake=true;hw_board_set_screen_awake(true);}}
  if((pressed==6&&page==3)||pressed==13){graphics::enableOffline();break;}
  const auto net=network_status();const bool busy=net.update==UpdateStage::Checking||net.update==UpdateStage::Downloading||net.update==UpdateStage::Ready;
  if(powerDown&&!busy){hw_board_power_off();}
  if(pressed==4&&!busy&&previousGame&&esp_ota_set_boot_partition(previousGame)==ESP_OK)esp_restart();
  if(pressed==1){page=0;retry=true;nextAuto=now;}
  if(pressed==7){page=3;}
  wifiAction(pressed,busy,networkAvailable,now,retry,nextAuto);
  if(!mounted&&retry&&!busy){mounted=graphics::mount();if(mounted){if(hw_board_gui_lock(1000)){page=0;draw();hw_board_gui_unlock();}hw_board_set_screen_awake(true);bootAwake=true;verified=graphics::verifyCurrent(verifyProgress);}retry=false;}
  if((page==0||page==3)&&mounted&&!busy&&!graphics::complete()&&(plugged||!hw_board_overnight_maintenance_boot())&&net.configured&&now>=nextAuto){retry=false;const bool accepted=network_prepare_graphics(hw_board_overnight_maintenance_boot());nextAuto=now+(accepted?60000000:1000000);}
  verified=verified||graphics::complete();
  if(hw_board_gui_lock(50)){
   if(lv_display_get_inactive_time(lv_display_get_default())<1000)lastTouch=now;
   const auto scan=network_scan_status();if(pressed||(page==1&&scan.revision!=scanRevision)){scanRevision=scan.revision;draw();}
   if(page==0||page==3){const bool recovery=!busy&&(!mounted||!networkAvailable||!net.configured||net.update==UpdateStage::Failed);if(!recovery)recoveryShown=false;else if(!recoveryShown&&page==0){recoveryShown=true;page=3;draw();}}
   if(page==0&&net.update==UpdateStage::Downloading)updateProgress(net.percent*95/100);
   if(page==3)controlsBusy(busy);
   if(page==3){if(!mounted)std::snprintf(detail,sizeof(detail),"Insert a FAT32 microSD card, then tap Retry.\nSaves stay internal.");else if(!networkAvailable||!net.configured)std::snprintf(detail,sizeof(detail),"Choose Wi-Fi to download artwork.\nSaves stay internal.");else if(net.update==UpdateStage::Failed)std::snprintf(detail,sizeof(detail),"%.85s\nRetry resumes verified files.",net.detail);else std::snprintf(detail,sizeof(detail),"Wi-Fi: %s\nRetry resumes loading.\nWi-Fi changes your network.",net.connected?"Connected":"Connecting");show(detail);}
   hw_board_gui_unlock();
  }
  if(now-lastTouch>30000000&&awake){awake=false;hw_board_set_screen_awake(false);}else if(awake)hw_board_set_screen_dimmed(now-lastTouch>15000000);
  vTaskDelay(pdMS_TO_TICKS(50));
 }
 while(!hw_board_gui_lock(1000)){vTaskDelay(pdMS_TO_TICKS(20));}
 ESP_LOGI("hw_graphics","%s",graphics::complete()?"All artwork verified; starting saved game":"Returning to cached/offline play; artwork repair can resume later");
 page=0;draw();updateProgress(95);controlsBusy(true);previousGame=nullptr;hw_board_gui_unlock();hw_board_set_screen_awake(!hw_board_overnight_maintenance_boot());hw_board_set_screen_dimmed(false);
}
void graphics_bootstrap_finish(){
 // Called under the GUI lock after the real game screen has taken over.
 updateProgress(100);auto* active=lv_screen_active();if(screen&&screen!=active){lv_obj_delete(screen);}if(previousScreen&&previousScreen!=active&&previousScreen!=screen){lv_obj_delete(previousScreen);}screen=message=password=loadingBar=previousScreen=nullptr;
}
}
