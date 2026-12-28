#define main previous_touch_cases
#include "touch_controls_ui_tests.cpp"
#undef main
void screenshot(lv_display_t* display,const std::vector<unsigned char>& pixels,const char* path){lv_refr_now(display);auto* file=std::fopen(path,"wb");assert(file);std::fwrite(pixels.data(),1,pixels.size(),file);std::fclose(file);}
int main(){
 lv_init();auto* display=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(display,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(display,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(display,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto* input=lv_indev_create();lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(input,[](lv_indev_t*,lv_indev_data_t* data){data->point={px,py};data->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 auto state=createGame(17,21*60+49);state.settings.setupComplete=1;state.world.x=4;state.world.y=1;state.world.inTown=1;state.monsters[0].growthShownStage=state.monsters[0].stage;sealState(state);
 UiHooks hooks{};hooks.dispatch=[](Action action){return act(*g.s,action);};hw_ui_init(&state,hooks);g.innRoom=true;g.homeTown=false;open(Panel::Inn);render();
 assert(find(g.root,Command::InnRest,0)&&find(g.root,Command::InnRest,1));screenshot(display,pixels,"/tmp/ew101-inn-day.bgra");
 assert(rebaseCalendar(state,21*60+50,0));hw_ui_tick();assert(!find(g.root,Command::InnRest,0)&&find(g.root,Command::InnRest,1));screenshot(display,pixels,"/tmp/ew101-inn-night-menu.bgra");
 const auto gold=state.inventory.gold;tap(find(g.root,Command::InnRest,1));assert(g.panel==Panel::None&&g.innRoom&&innOvernightResting(state)&&!innSecondsRemaining(state)&&state.inventory.gold==gold-10&&g.sleepSceneActive&&!g.innTimerLabel);screenshot(display,pixels,"/tmp/ew101-inn-night.bgra");
 const auto saved=state;hw_ui_init(&state,hooks);render();assert(g.innRoom&&g.sleepSceneActive&&!std::memcmp(&state,&saved,sizeof(state)));
 puts("PASS real watch-pointer inn options, live bedtime cutoff, overnight purchase/sleep scene, no ten-minute timer, persisted inn-bed room and unchanged reload payload");
}
