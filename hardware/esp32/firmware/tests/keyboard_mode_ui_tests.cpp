#define main previous_touch_scenarios
#include "touch_controls_ui_tests.cpp"
#undef main
#include "src/widgets/buttonmatrix/lv_buttonmatrix_private.h"
UiWifiStatus keyboardNet{};unsigned keyboardBattery=82;
void pressKey(lv_obj_t* keyboard,const char* word){
  assert(keyboard);lv_obj_update_layout(g.root);auto* matrix=reinterpret_cast<lv_buttonmatrix_t*>(keyboard);unsigned index=0;
  for(;index<matrix->btn_cnt;++index)if(!std::strcmp(lv_buttonmatrix_get_button_text(keyboard,index),word))break;
  assert(index<matrix->btn_cnt);lv_area_t outer;lv_obj_get_coords(keyboard,&outer);const auto area=matrix->button_areas[index];lv_point_t point{outer.x1+(area.x1+area.x2)/2,outer.y1+(area.y1+area.y2)/2};lv_obj_transform_point(keyboard,&point,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);
  assert(point.x>=24&&point.x<386&&point.y>=24&&point.y<478);px=point.x;py=point.y;down=true;pump();pump();down=false;pump();
}
int main(){
  lv_init();auto* display=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(display,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(display,[](lv_display_t* d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
  auto* pointer=lv_indev_create();lv_indev_set_type(pointer,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(pointer,[](lv_indev_t*,lv_indev_data_t* out){out->point={px,py};out->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
  auto state=createGame(17,720);state.settings.setupComplete=1;state.monsters[0].growthShownStage=state.monsters[0].stage;sealState(state);const auto original=state;
  UiHooks hooks{};hooks.responsive_input=true;hooks.wifi_setup_available=true;hooks.wifi_status=[](){return keyboardNet;};hooks.battery_status=[](){return UiBattery{true,false,int(keyboardBattery)};};hooks.player_settings=[](UiPlayerSettings& out){out.playerName[0]=0;return true;};
  hw_ui_init(&state,hooks);open(Panel::Wifi);render();command(Command::WifiManual,0,0);render();
  auto idle=[&](lv_obj_t* keyboard,lv_obj_t* field,lv_keyboard_mode_t mode){const auto renders=g.performance.renders;for(unsigned i=0;i<80;++i){std::snprintf(keyboardNet.detail,sizeof(keyboardNet.detail),"Status %u",i);keyboardBattery=70+i%10;hw_ui_refresh();lv_tick_inc(100);pump();assert(lv_keyboard_get_mode(keyboard)==mode&&lv_keyboard_get_textarea(keyboard)==field);}assert(g.performance.renders==renders);};
  pressKey(g.wifiKeyboard,"a");pressKey(g.wifiKeyboard,"Symbols");assert(lv_keyboard_get_mode(g.wifiKeyboard)==LV_KEYBOARD_MODE_SPECIAL);idle(g.wifiKeyboard,g.wifiSsid,LV_KEYBOARD_MODE_SPECIAL);pressKey(g.wifiKeyboard,"@");assert(!std::strcmp(lv_textarea_get_text(g.wifiSsid),"a@"));
  pressKey(g.wifiKeyboard,"Symbols");assert(lv_keyboard_get_mode(g.wifiKeyboard)==LV_KEYBOARD_MODE_USER_1);idle(g.wifiKeyboard,g.wifiSsid,LV_KEYBOARD_MODE_USER_1);pressKey(g.wifiKeyboard,"[");assert(!std::strcmp(lv_textarea_get_text(g.wifiSsid),"a@["));
  pressKey(g.wifiKeyboard,"Caps");assert(lv_keyboard_get_mode(g.wifiKeyboard)==LV_KEYBOARD_MODE_TEXT_UPPER);idle(g.wifiKeyboard,g.wifiSsid,LV_KEYBOARD_MODE_TEXT_UPPER);pressKey(g.wifiKeyboard,"A");lv_textarea_set_cursor_pos(g.wifiSsid,1);g.dirty=true;pump();assert(lv_keyboard_get_mode(g.wifiKeyboard)==LV_KEYBOARD_MODE_TEXT_UPPER&&lv_textarea_get_cursor_pos(g.wifiSsid)==1&&!std::strcmp(lv_textarea_get_text(g.wifiSsid),"a@[A"));
  pressKey(g.wifiKeyboard,LV_SYMBOL_OK);assert(g.wifiPassword&&!g.wifiSsid);
  pressKey(g.wifiKeyboard,"Symbols");idle(g.wifiKeyboard,g.wifiPassword,LV_KEYBOARD_MODE_SPECIAL);pressKey(g.wifiKeyboard,"@");pressKey(g.wifiKeyboard,"Caps");pressKey(g.wifiKeyboard,"A");lv_textarea_set_cursor_pos(g.wifiPassword,1);g.dirty=true;pump();assert(lv_keyboard_get_mode(g.wifiKeyboard)==LV_KEYBOARD_MODE_TEXT_UPPER&&lv_textarea_get_cursor_pos(g.wifiPassword)==1&&!std::strcmp(lv_textarea_get_text(g.wifiPassword),"@A"));idle(g.wifiKeyboard,g.wifiPassword,LV_KEYBOARD_MODE_TEXT_UPPER);
  begin_setup(SetupStep::Name);render();pressKey(g.playerNameKeyboard,"Symbols");pressKey(g.playerNameKeyboard,"#");idle(g.playerNameKeyboard,g.playerNameInput,LV_KEYBOARD_MODE_SPECIAL);pressKey(g.playerNameKeyboard,"Caps");pressKey(g.playerNameKeyboard,"A");lv_textarea_set_cursor_pos(g.playerNameInput,1);g.dirty=true;pump();assert(lv_keyboard_get_mode(g.playerNameKeyboard)==LV_KEYBOARD_MODE_TEXT_UPPER&&lv_textarea_get_cursor_pos(g.playerNameInput)==1&&!std::strcmp(lv_textarea_get_text(g.playerNameInput),"#A"));
  g.setupActive=false;g.panel=Panel::Rename;g.renameId=state.monsters[0].id;g.renameDraft[0]=0;render();tap(find(g.root,Command::RenameKey,257));tap(find(g.root,Command::RenameKey,'!'));const auto* petField=g.petNameInput;const auto petRenders=g.performance.renders;for(unsigned i=0;i<80;++i){hw_ui_refresh();pump();assert(g.petNameInput==petField&&g.petKeyboardMode==LV_KEYBOARD_MODE_SPECIAL);}assert(g.performance.renders==petRenders&&!std::strcmp(lv_textarea_get_text(g.petNameInput),"!"));
  assert(!std::memcmp(&state,&original,sizeof(state)));
  puts("PASS actual pointer Caps/Symbols/extra symbols and character entry; Wi-Fi SSID/password/player name preserve mode, cursor and draft across idle/status/cosmetic refresh and forced rebuild; pet rename remains stable; unchanged game save");
}
