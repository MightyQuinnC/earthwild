#define main prior_touch_cases
#include "touch_controls_ui_tests.cpp"
#undef main
#include "../runtime/encounter_contact.hpp"
#include "../runtime/autosave_policy.hpp"
unsigned entryWrites=0;std::uint64_t clockTarget=0;
State wildStart(){auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;s.world.y=3;s.world.revealed[31]=s.world.visited[31]=1;sealState(s);assert(act(s,{ActionKind::StartEncounter})&&s.battle.phase==BattlePhase::Waiting);return s;}
void startBattleUi(State& s){entryWrites=0;clockTarget=s.elapsedSecond;UiHooks h{};h.responsive_input=true;h.dispatch=[](Action a){const auto before=*g.s;auto next=before;auto claimed=hw::protectBattleContact(next,a.kind==ActionKind::ChooseCommands||hw_ui_battle_contact_pending(next.battle.id));assert(claimed);auto clock=advanceTime(next,next.wallMinute,std::max(next.elapsedSecond,clockTarget));assert(clock);auto result=act(next,a);if(result){result.events|=clock.events|claimed.events;if(hw::checkpointAction(a.kind)||hw::checkpointBoundary(before,next,result))++entryWrites;*g.s=next;}return result;};hw_ui_init(&s,h);render();unsigned listeners=0;for(auto* input=lv_indev_get_next(nullptr);input;input=lv_indev_get_next(input))for(unsigned n=0;n<lv_indev_get_event_count(input);++n)listeners+=lv_event_dsc_get_cb(lv_indev_get_event_dsc(input,n))==battle_screen_contact;assert(listeners==1);}
void pointAt(lv_obj_t* o,lv_area_t& area){assert(o);lv_obj_update_layout(g.root);lv_obj_get_coords(o,&area);lv_obj_get_transformed_area(o,&area,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);px=(area.x1+area.x2)/2;py=(area.y1+area.y2)/2;}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto* in=lv_indev_create();lv_indev_set_type(in,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(in,[](lv_indev_t*,lv_indev_data_t*v){v->point={px,py};v->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 auto s=wildStart();startBattleUi(s);auto* action=find(g.root,Command::BattleChoose);auto* timer=g.battleTimerLabel;const auto generation=g.renderGeneration;
 for(unsigned n=0;n<6;++n){const auto moved=addSteps(s,1);assert(moved);hw_ui_result(moved);assert(advanceTime(s,s.wallMinute,s.elapsedSecond+1));hw_ui_tick();assert(action==find(g.root,Command::BattleChoose)&&timer==g.battleTimerLabel&&g.renderGeneration==generation&&s.battle.phase==BattlePhase::Waiting);}
 // First press wins over delayed native clock catch-up without a turn or save.
 s.elapsedSecond=14;sealState(s);const auto own=s.monsters[0];const auto enemyHp=s.battle.enemyHp;clockTarget=20;lv_area_t area;pointAt(action,area);down=true;lv_tick_inc(40);lv_timer_handler();assert(hw_ui_battle_contact_pending(s.battle.id));hw_ui_process_input();assert(s.battle.phase==BattlePhase::Manual&&s.battle.round==1&&s.battle.enemyHp==enemyHp&&!std::memcmp(&own,&s.monsters[0],sizeof(own))&&entryWrites==0);
 hw_ui_tick();assert(std::strstr(lv_label_get_text(g.battleTimerLabel),"Manual control"));
 py+=18;lv_tick_inc(40);lv_timer_handler();down=false;lv_tick_inc(40);lv_timer_handler();assert(g.inputPending);render();hw_ui_process_input();hw_ui_tick();assert(find(g.root,Command::BattleAttack)&&s.battle.round==1&&s.battle.enemyHp==enemyHp&&g.panel==Panel::None);
 // The large A surface works across its whole visible interior.
 for(unsigned corner=0;corner<5;++corner){s=wildStart();startBattleUi(s);action=find(g.root,Command::BattleChoose);pointAt(action,area);if(corner<4){px=(corner&1)?area.x2-7:area.x1+7;py=(corner&2)?area.y2-7:area.y1+7;}down=true;pump();down=false;pump();assert(s.battle.phase==BattlePhase::Manual&&s.battle.round==1&&find(g.root,Command::BattleAttack)&&entryWrites==0);}
 // Touching the enemy also takes command, never attacks automatically.
 s=wildStart();startBattleUi(s);tap(g.enemySprite);assert(s.battle.phase==BattlePhase::Manual&&s.battle.round==1&&find(g.root,Command::BattleAttack));
 // ANY contact counts, including status text, blank command space and the
 // physical margins outside the scaled battle canvas.
 const int points[][2]={{205,6},{205,495},{6,251},{403,251},{100,80},{200,360}};
 for(const auto& point:points){s=wildStart();startBattleUi(s);const auto hp=s.battle.enemyHp;px=point[0];py=point[1];down=true;pump();assert(s.battle.phase==BattlePhase::Manual&&s.battle.round==1&&s.battle.enemyHp==hp&&entryWrites==0);down=false;pump();assert(find(g.root,Command::BattleAttack));}
 // A queued press/release can never take over a different battle.
 s=wildStart();startBattleUi(s);pointAt(find(g.root,Command::BattleChoose),area);down=true;lv_tick_inc(40);lv_timer_handler();down=false;lv_tick_inc(40);lv_timer_handler();assert(g.inputPending);s.battle.id=s.nextBattleId++;sealState(s);const auto replacement=s;render();hw_ui_process_input();assert(s.battle.phase==BattlePhase::Waiting&&!std::memcmp(&replacement,&s,sizeof(s)));
 // Untouched openings preserve the existing automatic outcome.
 auto unattended=wildStart();assert(advanceTime(unattended,unattended.wallMinute,20));assert(unattended.battle.phase!=BattlePhase::Waiting);
 puts("PASS wild battle opening: stable opening action during steps/countdown, deadline catch-up, no turn/save on contact, queued release after redraw, center/four corners, enemy/status/blank/margin contacts and unattended auto-battle retained");}
