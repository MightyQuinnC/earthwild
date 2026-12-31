#define main legacy_touch_scenarios
#include "touch_controls_ui_tests.cpp"
#undef main
unsigned actions=0,hapticCalls=0;
Result countedAction(Action a){++actions;return act(*g.s,a);}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto* in=lv_indev_create();lv_indev_set_type(in,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(in,[](lv_indev_t*,lv_indev_data_t*v){v->point={px,py};v->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);const auto original=s;UiHooks h{};h.responsive_input=true;h.dispatch=countedAction;h.touch_feedback=[](){++hapticCalls;};hw_ui_init(&s,h);
 for(unsigned i=0;i<50;++i){render();auto* b=button(g.root,"Sound",100,150,160,64,Command::Sound);tap(b);assert(actions==i+1);}
 for(unsigned i=0;i<1000;++i){render();auto* b=button(g.root,"Sound",100,150,160,64,Command::Sound);const auto before=actions;for(unsigned n=0;n<12;++n)lv_obj_send_event(b,LV_EVENT_CLICKED,nullptr);assert(actions==before&&g.inputPending);hw_ui_process_input();assert(actions==before+1);hw_ui_process_input();assert(actions==before+1);}
 assert(actions==1050&&!hapticCalls&&!std::memcmp(&s,&original,sizeof(s)));
 render();auto* stale=button(g.root,"Old action",100,150,160,64,Command::Sound);lv_obj_send_event(stale,LV_EVENT_CLICKED,nullptr);open(Panel::Dialogue);std::strcpy(g.noticeText,"Modal");render();hw_ui_process_input();assert(actions==1050&&g.performance.stale);
 open(Panel::Settings);render();g.settingsPage=0;auto* pending=button(g.root,"Old page action",100,150,160,64,Command::Sound);lv_obj_send_event(pending,LV_EVENT_CLICKED,nullptr);assert(g.inputPending);assert(claim_gesture(in)&&!g.inputPending&&!claim_gesture(in));settings_swipe(LV_DIR_LEFT);hw_ui_process_input();assert(actions==1050&&g.settingsPage==1);down=false;hw_ui_tick();assert(!g.gestureClaimed);
 for(unsigned i=0;i<100;++i){open(Panel::Settings);render();open(Panel::Bag);render();close();render();}assert(!hapticCalls&&!std::memcmp(&s,&original,sizeof(s)));std::printf("PASS 50 physical taps,1000 coalesced 12-event bursts,300 transitions,modal/stale-page rejection,one gesture/contact,no button haptics; %u actions and unchanged game state\n",actions);
}
