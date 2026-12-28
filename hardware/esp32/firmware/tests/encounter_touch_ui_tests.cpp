#define main prior_touch_cases
#include "touch_controls_ui_tests.cpp"
#undef main
unsigned actionCalls=0;
State encounter(EncounterType type,unsigned detail){auto state=createGame(17,720);state.settings.setupComplete=1;state.monsters[0].growthShownStage=state.monsters[0].stage;state.world.y=3;state.world.revealed[31]=state.world.visited[31]=1;state.event={type,state.nextBattleId++,static_cast<unsigned char>(detail)};state.interactUntilSecond=state.elapsedSecond+15;sealState(state);assert(validateState(state));return state;}
void start(State& state){actionCalls=0;UiHooks hooks{};hooks.responsive_input=true;hooks.dispatch=[](Action action){++actionCalls;return act(*g.s,action);};hw_ui_init(&state,hooks);render();assert(g.panel==Panel::Event);}
int main(){
 lv_init();auto* display=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(display,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(display,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto* input=lv_indev_create();lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(input,[](lv_indev_t*,lv_indev_data_t* data){data->point={px,py};data->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 auto state=encounter(EncounterType::Clue,3);start(state);auto* accept=find(g.root,Command::TravelerAccept);auto* timer=g.eventTimerLabel;const auto generation=g.renderGeneration;
 // Continue walking as the encounter timer runs: no target replacement or decoding.
 for(unsigned n=0;n<6;++n){auto step=addSteps(state,1);assert(step);hw_ui_result(step);assert(advanceTime(state,state.wallMinute,state.elapsedSecond+1));hw_ui_tick();assert(g.panel==Panel::Event&&find(g.root,Command::TravelerAccept)==accept&&g.eventTimerLabel==timer&&g.renderGeneration==generation);}
 assert(state.totalSteps==6&&actionCalls==0);
 tap(g.body);assert(state.interactUntilSecond==0&&state.event.type==EncounterType::Clue);const auto pausedCalls=actionCalls;tap(g.body);assert(actionCalls==pausedCalls);assert(advanceTime(state,state.wallMinute+1,state.elapsedSecond+60));hw_ui_tick();assert(state.event.type==EncounterType::Clue&&accept==find(g.root,Command::TravelerAccept));tap(accept,10);assert(g.panel==Panel::LarkMap);
 for(unsigned detail:{0u,1u,2u,4u}){state=encounter(EncounterType::Clue,detail);start(state);const auto completed=state.completedEncounters;tap(find(g.root,Command::TravelerAccept),10);if(detail==0||detail==4){assert(g.panel==Panel::TravelerShow&&!state.interactUntilSecond);lv_tick_inc(3001);hw_ui_tick();}assert(state.event.type==EncounterType::None&&state.completedEncounters==completed+1);}
 state=encounter(EncounterType::Merchant,0);start(state);tap(find(g.root,Command::Open,int(Panel::Shop)),10);assert(g.panel==Panel::Shop&&!state.interactUntilSecond);
 state=encounter(EncounterType::Cache,0);start(state);const auto gold=state.inventory.gold;tap(find(g.root,Command::InteractEvent),10);assert(state.event.type==EncounterType::None&&state.inventory.gold==gold+15);
 // Unattended encounters still expire; pausing never claims a free reward.
 state=encounter(EncounterType::Cache,0);start(state);const auto beforeGold=state.inventory.gold;assert(advanceTime(state,state.wallMinute,state.elapsedSecond+15));hw_ui_result(Result{});hw_ui_tick();assert(state.event.type==EncounterType::None&&state.inventory.gold==beforeGold);
 puts("PASS walking/countdown keep encounter button and timer identities stable; background tap pauses once without reward, actual queued pointer accepts all five travelers/cache/shop, unattended rewards still expire");
}
