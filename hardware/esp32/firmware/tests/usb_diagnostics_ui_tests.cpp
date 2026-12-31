#define HW_USB_DIAGNOSTICS 1
#define main previous_touch_scenarios
#include "touch_controls_ui_tests.cpp"
#undef main

unsigned forbiddenActions=0,openingPhase=0;
int main(){
  lv_init();auto* display=lv_display_create(410,502);
  std::vector<unsigned char> pixels(410*502*4);
  lv_display_set_buffers(display,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);
  lv_display_set_flush_cb(display,[](lv_display_t* d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
  auto* pointer=lv_indev_create();lv_indev_set_type(pointer,LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(pointer,[](lv_indev_t*,lv_indev_data_t* out){out->point={px,py};out->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
  auto state=createGame(17,720);state.settings.setupComplete=1;state.world.inTown=1;
  state.monsters[0].growthShownStage=state.monsters[0].stage;sealState(state);const auto original=state;
  UiHooks hooks{};hooks.responsive_input=true;
  hooks.dispatch=[](Action){++forbiddenActions;return Result{};};
  hooks.opening_phase=[](){return openingPhase;};
  hw_ui_init(&state,hooks);assert(hw_ui_usb_diagnostic_safe()&&!hw_ui_usb_diagnostic_blocks());
  assert(!std::strcmp(hw_ui_usb_diagnostic_panel(),"adventure"));
  assert(!hw_ui_usb_diagnostic_nav(nullptr)&&!hw_ui_usb_diagnostic_nav("reset")&&!hw_ui_usb_diagnostic_nav("wifi"));
  assert(!hw_ui_usb_diagnostic_nav("back")&&!g.pathCount&&g.arrival==Context::Arrival::None);
  auto navigate=[&](const char* name,const char* expected){
    const auto accepted=hw_ui_performance().accepted;
    const auto previous=g.panel;
    assert(hw_ui_usb_diagnostic_nav(name)&&g.inputPending&&g.panel==previous);
    assert(!hw_ui_usb_diagnostic_safe()&&!hw_ui_usb_diagnostic_nav("bag"));
    hw_ui_process_input();assert(!g.inputPending&&hw_ui_performance().accepted==accepted+1);
    render();assert(!std::strcmp(hw_ui_usb_diagnostic_panel(),expected)&&hw_ui_usb_diagnostic_safe());
  };
  for(unsigned n=0;n<25;++n){
    navigate("team","team");navigate("back","adventure");
    navigate("bag","bag");navigate("back","adventure");
    navigate("settings","settings");navigate("back","adventure");
    navigate("map","map");navigate("back","adventure");
  }
  assert(hw_ui_performance().accepted==200&&!forbiddenActions&&!std::memcmp(&state,&original,sizeof(state)));
  auto* bag=find(g.root,Command::Navigate,1);assert(bag);
  lv_obj_add_state(bag,LV_STATE_DISABLED);assert(!hw_ui_usb_diagnostic_nav("bag"));lv_obj_remove_state(bag,LV_STATE_DISABLED);
  lv_obj_add_flag(bag,LV_OBJ_FLAG_HIDDEN);assert(!hw_ui_usb_diagnostic_nav("bag"));lv_obj_remove_flag(bag,LV_OBJ_FLAG_HIDDEN);
  // Debug intent uses the normal generation fence, never an immediate command.
  assert(hw_ui_usb_diagnostic_nav("bag"));render();hw_ui_process_input();
  assert(g.panel==Panel::None&&hw_ui_performance().stale==1&&!forbiddenActions);
  auto blocked=[&](unsigned mask=0){assert((hw_ui_usb_diagnostic_blocks()&mask)==mask&&!hw_ui_usb_diagnostic_safe()&&!hw_ui_usb_diagnostic_nav("bag")&&!hw_ui_usb_diagnostic_nav("back")&&!g.inputPending);};
  g.ioBusy=true;blocked(UiUsbIo);g.ioBusy=false;
  g.setupActive=true;blocked(UiUsbSetupStory);g.setupActive=false;
  g.listening=true;blocked(UiUsbNoticeVoice);g.listening=false;
  g.noticeOpen=true;blocked(UiUsbNoticeVoice);g.noticeOpen=false;
  g.restConfirm=true;blocked(UiUsbNoticeVoice);g.restConfirm=false;
  g.resetConfirm=true;blocked(UiUsbNoticeVoice);g.resetConfirm=false;
  g.growthUntil=123;blocked(UiUsbGrowthRewards);g.growthUntil=0;
  g.levels.count=1;blocked(UiUsbGrowthRewards);g.levels.count=0;
  g.postBattleId=123;blocked(UiUsbGrowthRewards);g.postBattleId=0;
  g.gestureClaimed=true;blocked(UiUsbInput);g.gestureClaimed=false;
  g.petGestureLatched=true;blocked(UiUsbInput);g.petGestureLatched=false;
  g.encounterTouchId=123;blocked(UiUsbInput);g.encounterTouchId=0;
  g.battleTouchId=123;blocked(UiUsbInput);g.battleTouchId=0;
  g.inputPending=true;assert(hw_ui_usb_diagnostic_blocks()==UiUsbInput&&!hw_ui_usb_diagnostic_nav("bag"));g.inputPending=false;
  g.pathCount=1;blocked(UiUsbPath);g.pathCount=0;
  g.arrival=Context::Arrival::ExitTown;blocked(UiUsbPath);g.arrival=Context::Arrival::None;
  state.battle.phase=BattlePhase::Waiting;blocked(UiUsbBattleEvent);state.battle=original.battle;
  state.event.type=EncounterType::Clue;blocked(UiUsbBattleEvent);state.event=original.event;
  state.pendingRecruitId=state.monsters[0].id;blocked(UiUsbGrowthRewards);state.pendingRecruitId=original.pendingRecruitId;
  state.settings.setupComplete=0;blocked(UiUsbSetupStory);state.settings.setupComplete=1;
  state.sleepy=1;blocked(UiUsbSleeping);state.sleepy=original.sleepy;
  openingPhase=4;blocked(UiUsbSetupStory);openingPhase=0;
  g.displayAwake=false;blocked(UiUsbDisplay);g.displayAwake=true;
  g.dirty=true;blocked(UiUsbRender);g.dirty=false;
  g.renderedPanel=Panel::Bag;blocked(UiUsbRender);g.renderedPanel=g.panel;
  g.hooks.responsive_input=false;blocked(UiUsbNotQueued);g.hooks.responsive_input=true;
  auto* root=g.root;g.root=nullptr;blocked(UiUsbSurface);g.root=root;
  g.s=nullptr;blocked(UiUsbSurface);g.s=&state;
  g.ioBusy=g.listening=g.dirty=true;assert(hw_ui_usb_diagnostic_blocks()==(UiUsbIo|UiUsbNoticeVoice|UiUsbRender));g.ioBusy=g.listening=g.dirty=false;
  down=true;lv_indev_read(pointer);blocked(UiUsbInput);down=false;lv_indev_read(pointer);
  open(Panel::Dialogue);render();blocked();assert(!std::strcmp(hw_ui_usb_diagnostic_panel(),"Dialogue"));close();render();
  // Even an allowed page cannot close into a non-test navigation history.
  navigate("bag","bag");g.history[0].panel=Panel::Journal;assert(!hw_ui_usb_diagnostic_nav("back"));g.history[0].panel=Panel::None;navigate("back","adventure");
  auto* foreign=lv_obj_create(nullptr);lv_screen_load(foreign);blocked(UiUsbSurface);lv_screen_load(lv_obj_get_screen(g.root));lv_obj_delete(foreign);
  // Cover start is permitted only for an existing fully initialized game.
  hooks.show_title=true;hw_ui_init(&state,hooks);
  assert(!hw_ui_usb_diagnostic_safe()&&!hw_ui_usb_diagnostic_blocks()&&!std::strcmp(hw_ui_usb_diagnostic_panel(),"title"));
  assert(!hw_ui_usb_diagnostic_nav("bag")&&hw_ui_usb_diagnostic_nav("start")&&!g.titleDismissed);
  hw_ui_process_input();render();assert(g.titleDismissed&&!g.setupActive&&hw_ui_usb_diagnostic_safe());
  state.settings.setupComplete=0;hw_ui_init(&state,hooks);assert(!hw_ui_usb_diagnostic_nav("start")&&!g.titleDismissed&&!g.setupActive);
  state=original;openingPhase=1;hw_ui_init(&state,hooks);assert(!hw_ui_usb_diagnostic_nav("start"));openingPhase=0;
  assert(!forbiddenActions&&!std::memcmp(&state,&original,sizeof(state)));
  puts("PASS compile-only USB GUI checks:200 queued real-control transitions, normal generation rejection, safe B never exits town, blocked modals/setup/story/battle/encounter/growth/IO/held-touch/foreign-screen, existing-game cover only; zero gameplay Actions and unchanged save");
}
