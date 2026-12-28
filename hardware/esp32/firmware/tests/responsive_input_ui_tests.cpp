#define main previous_touch_scenarios
#include "touch_controls_ui_tests.cpp"
#undef main
#include "../runtime/gui_storage_yield.hpp"
#include "../runtime/confirmed_checkpoint.hpp"
#include "../ui/asset_codec.hpp"
#include <chrono>
#include <thread>
#include <array>
bool guiLocked=true;unsigned releases=0,relocks=0,transactions=0,vibrations=0;bool writesEnabled=true;lv_obj_t* staleButton=nullptr;
void fakeUnlock(){assert(guiLocked&&g.ioBusy);guiLocked=false;++releases;}
void fakeLock(){assert(!guiLocked&&g.ioBusy);guiLocked=true;++relocks;}
struct Records:hw::RecordStore{std::array<std::vector<std::uint8_t>,2> slots;bool observe=false,fail=false;
 hw::ReadStatus read(unsigned i,std::vector<std::uint8_t>&out)override{if(slots[i].empty())return hw::ReadStatus::Missing;out=slots[i];return hw::ReadStatus::Ok;}
 bool write(unsigned i,const std::vector<std::uint8_t>&bytes)override{
  if(observe){assert(!guiLocked&&g.ioBusy);const auto visibleObjects=lv_obj_get_child_count(g.root);const auto accepted=g.performance.accepted;for(unsigned n=0;n<6;++n){lv_tick_inc(20);lv_timer_handler();if(staleButton)lv_obj_send_event(staleButton,LV_EVENT_CLICKED,nullptr);std::this_thread::sleep_for(std::chrono::milliseconds(20));}assert(!g.inputPending&&g.performance.accepted==accepted&&lv_obj_get_child_count(g.root)==visibleObjects);}
  if(fail)return false;slots[i]=bytes;return true;
 }};
hw::SaveJournal* activeJournal=nullptr;
Result transaction(Action a){++transactions;State next=*g.s;auto result=act(next,a);if(!result)return result;bool saved=false;{
 hw::GuiStorageYield yield(hw_ui_begin_io,fakeUnlock,fakeLock,hw_ui_end_io);assert(!guiLocked&&g.ioBusy);
 saved=hw::saveConfirmedCheckpoint(*activeJournal,writesEnabled,&next,sizeof(next));
 }assert(guiLocked&&!g.ioBusy);
 if(!saved){result.error=Error::Locked;std::snprintf(result.message,sizeof(result.message),"Save was not confirmed");return result;}*g.s=next;return result;}
void rawReleaseTap(lv_obj_t*o){assert(o);lv_obj_update_layout(g.root);lv_area_t a;lv_obj_get_coords(o,&a);lv_obj_get_transformed_area(o,&a,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);px=(a.x1+a.x2)/2;py=(a.y1+a.y2)/2;down=true;lv_tick_inc(20);lv_timer_handler();assert(lv_obj_has_state(o,LV_STATE_PRESSED));down=false;lv_tick_inc(20);lv_timer_handler();}
int battery=85;
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto*in=lv_indev_create();lv_indev_set_type(in,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(in,[](lv_indev_t*,lv_indev_data_t*v){v->point={px,py};v->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);const auto original=s;Records records;hw::SaveJournal journal(records,3);assert(journal.save(&s,sizeof(s)));activeJournal=&journal;UiHooks h{};h.responsive_input=true;h.monotonic_us=[]()->std::uint64_t{return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();};h.dispatch=transaction;h.touch_feedback=[](){++vibrations;};h.battery_status=[](){return UiBattery{true,false,battery};};hw_ui_init(&s,h);render();records.observe=true;
 auto* sound=button(g.root,"Sound",100,150,160,64,Command::Sound);staleButton=sound;rawReleaseTap(sound);assert(g.inputPending&&transactions==0&&!std::memcmp(&s,&original,sizeof(s)));hw_ui_process_input();assert(transactions==1&&s.settings.soundEnabled!=original.settings.soundEnabled&&releases==1&&relocks==1&&!vibrations);
 const auto confirmed=s;records.fail=true;rawReleaseTap(sound);hw_ui_process_input();assert(!writesEnabled&&transactions==2&&releases==2&&relocks==2&&!std::memcmp(&s,&confirmed,sizeof(s)));State loaded{};std::size_t size=0;hw::SaveJournal reload(records,3);assert(reload.load(&loaded,sizeof(loaded),size)==hw::LoadStatus::Loaded&&!std::memcmp(&loaded,&confirmed,sizeof(s)));
 staleButton=nullptr;records.observe=false;render();const auto callbackUs=g.performance.maxCallbackUs,commandUs=g.performance.maxCommandUs;assert(callbackUs<10000&&commandUs>=100000);
 // No whole-screen recreation for battery percentage or quantity changes.
 const auto* rootChild=lv_obj_get_child(g.root,0);const auto renders=g.performance.renders;auto* batteryLabel=g.batteryLabel;battery=84;lv_tick_inc(5001);hw_ui_tick();assert(g.batteryLabel==batteryLabel&&g.performance.renders==renders&&lv_obj_get_child(g.root,0)==rootChild&&!std::strcmp(lv_label_get_text(batteryLabel),"84%"));
 s.world.x=4;s.world.y=1;s.world.inTown=1;s.world.guardianDefeated[0]=1;s.inventory.gold=100;sealState(s);g.shopItem=0;g.shopQuantity=1;open(Panel::ShopAmount);render();auto* quantity=g.quantityLabel;const auto shopRenders=g.performance.renders;tap(find(g.root,Command::ShopQuantity,1));assert(g.shopQuantity==2&&g.quantityLabel==quantity&&g.performance.renders==shopRenders);
 // Repeated screens reuse the exact decoded artwork instead of decoding it again.
 g.panel=Panel::None;s.world.inTown=0;sealState(s);render();const auto decoded=art::codec::decode_count;for(unsigned n=0;n<20;++n)render();assert(art::codec::decode_count==decoded&&art::mood_cache_frames()<=64);
 // A render invalidates queued actions so an old target cannot hit a new panel.
 auto* bag=button(g.root,"Bag",100,150,160,64,Command::Open,int(Panel::Bag));rawReleaseTap(bag);assert(g.inputPending);render();hw_ui_process_input();assert(g.panel==Panel::None&&g.performance.stale==1&&!vibrations);
 auto* oldAction=button(g.root,"Old screen",100,150,160,64,Command::Open,int(Panel::Settings));g.panel=Panel::Bag;rawReleaseTap(oldAction);hw_ui_process_input();assert(g.panel==Panel::Bag&&g.performance.stale==2);
 std::printf("PASS native queued input: callback%uus; slow confirmed action%uus; GUI yielded on success/failure, blocked reentry, preserved confirmed journal, no vibration, battery/quantity objects retained,20 redraws without new decoding, stale-target rejection\n",callbackUs,commandUs);
}
