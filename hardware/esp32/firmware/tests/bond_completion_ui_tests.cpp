#define main prior_touch_cases
#include "touch_controls_ui_tests.cpp"
#undef main
#include "../runtime/daily_bond.hpp"
#include "../runtime/gui_storage_yield.hpp"
#include "../runtime/confirmed_checkpoint.hpp"
#include <array>
hw::PlatformProfile profile{};unsigned completions=0;bool failWrite=false,reenter=false,guiLocked=true;unsigned unlocked=0,relocked=0;
bool textContains(lv_obj_t* o,const char* words){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),words))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(textContains(lv_obj_get_child(o,i),words))return true;return false;}
struct Records:hw::RecordStore{
 std::array<std::vector<std::uint8_t>,2> slots;unsigned writes=0;bool observe=false;
 hw::ReadStatus read(unsigned i,std::vector<std::uint8_t>& out)override{out=slots[i];return out.empty()?hw::ReadStatus::Missing:hw::ReadStatus::Ok;}
 bool write(unsigned i,const std::vector<std::uint8_t>& bytes)override{if(observe){assert(!guiLocked&&g.ioBusy);for(unsigned n=0;n<8;++n){lv_tick_inc(20);lv_timer_handler();hw_ui_tick();}assert(completions==1);}if(failWrite)return false;slots[i]=bytes;++writes;return true;}
};
Records records;hw::SaveJournal journal(records,3);bool writable=true;
State fixture(){auto state=createGame(17,100*1440+720);state.settings.setupComplete=1;state.monsterCount=state.partyCount=state.lineageCount=3;state.nextMonsterId=4;state.ownedSpecies[0]=3;for(unsigned i=0;i<3;++i){state.monsters[i]=state.monsters[0];state.monsters[i].id=state.monsters[i].lineageId=i+1;state.monsters[i].sex=i==1?1:0;state.monsters[i].growthShownStage=state.monsters[i].stage;state.monsters[i].playNeed=65;state.party[i]=i;state.lineage[i]={i+1,0,0,1};}sealState(state);assert(validateState(state));return state;}
Result finish(const EntityId* ids,unsigned count){
 if(++completions>1){Result result{};result.error=Error::Busy;std::snprintf(result.message,sizeof(result.message),"Repeated completion");return result;}
 if(reenter)hw_ui_tick();
 auto next=*g.s;auto nextProfile=profile;auto result=hw::completeBondTime(next,nextProfile,ids,count);if(!result)return result;
 bool saved=false;{hw::GuiStorageYield yield(hw_ui_begin_io,[](){assert(guiLocked&&g.ioBusy);guiLocked=false;++unlocked;},[](){assert(!guiLocked);guiLocked=true;++relocked;},hw_ui_end_io);saved=hw::saveConfirmedCheckpoint(journal,writable,&next,sizeof(next));}
 if(!saved){result.error=Error::Locked;std::snprintf(result.message,sizeof(result.message),"Save could not be confirmed. Restart to recover.");return result;}
 *g.s=next;profile=nextProfile;return result;
}
void start(State& state){profile={};completions=unlocked=relocked=0;failWrite=reenter=false;writable=guiLocked=true;records=Records{};assert(journal.save(&state,sizeof(state)));records.observe=true;UiHooks hooks{};hooks.responsive_input=true;hooks.bond_time_available=[](){return hw::bondTimeAvailable(profile,*g.s);};hooks.pair_compatibility=[](EntityId a,EntityId b)->unsigned{return affection(*g.s,a,b);};hooks.complete_bond_time=finish;hw_ui_init(&state,hooks);command(Command::PetMenu,0,0);render();tap(find(g.root,Command::PlaytimeStart));assert(g.panel==Panel::Playtime);}
int main(){
 lv_init();auto* display=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(display,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(display,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto* input=lv_indev_create();lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(input,[](lv_indev_t*,lv_indev_data_t* data){data->point={px,py};data->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 auto state=fixture();start(state);const auto before=state;
 // Simulate a delayed game task: LVGL continues animating on its own thread.
 for(unsigned n=0;n<350;++n){lv_tick_inc(20);lv_timer_handler();if(n==200)render();}
 unsigned stillRunning=0;for(unsigned i=0;i<lv_obj_get_child_count(g.body);++i){auto* park=lv_obj_get_child(g.body,i);if(lv_obj_get_width(park)!=320||lv_obj_get_height(park)!=208)continue;for(unsigned j=0;j<lv_obj_get_child_count(park);++j){auto* object=lv_obj_get_child(park,j);if(lv_obj_check_type(object,&lv_image_class)&&lv_anim_delete(object,nullptr))++stillRunning;}}
 assert(stillRunning==0);assert(completions==0&&!std::memcmp(&state,&before,sizeof(state)));
 hw_ui_tick();assert(g.panel==Panel::Care&&completions==1&&unlocked==1&&relocked==1&&!g.ioBusy&&profile.lastBondCycle&&affection(state,1,2)==6);const auto complete=state;for(unsigned n=0;n<400;++n)pump();assert(completions==1&&!std::memcmp(&state,&complete,sizeof(state)));tap(find(g.root,Command::Back));assert(g.panel!=Panel::Playtime);
 state=fixture();start(state);reenter=true;lv_tick_inc(6001);hw_ui_tick();assert(completions==1&&g.panel==Panel::Care&&profile.lastBondCycle&&affection(state,1,2)==6);
 state=fixture();start(state);const auto unchanged=state;failWrite=true;lv_tick_inc(6001);hw_ui_tick();assert(completions==1&&g.panel==Panel::Dialogue&&textContains(g.root,"Save could not be confirmed")&&!profile.lastBondCycle&&!std::memcmp(&state,&unchanged,sizeof(state))&&!g.ioBusy);for(unsigned n=0;n<100;++n)pump();assert(completions==1);tap(find(g.root,Command::Back));assert(g.panel==Panel::Care);State loaded{};std::size_t size=0;hw::SaveJournal reboot(records,3);assert(reboot.load(&loaded,sizeof(loaded),size)==hw::LoadStatus::Loaded&&!std::memcmp(&loaded,&unchanged,sizeof(state)));
 state=fixture();start(state);const auto cancelled=state;for(unsigned n=0;n<100;++n)pump();tap(find(g.root,Command::Back));for(unsigned n=0;n<400;++n)pump();assert(g.panel==Panel::Care&&!completions&&!profile.lastBondCycle&&!std::memcmp(&state,&cancelled,sizeof(state)));
 // Reinitializing a watch screen must cancel the previous scene's timer.
 state=fixture();start(state);for(unsigned n=0;n<100;++n)pump();start(state);for(unsigned n=0;n<210;++n)pump();assert(g.panel==Panel::Playtime&&!completions);for(unsigned n=0;n<110;++n)pump();assert(g.panel==Panel::Care&&completions==1);
 state=fixture();start(state);state.monsters[1].hp=0;sealState(state);const auto changedParty=state;lv_tick_inc(6001);hw_ui_tick();assert(g.panel==Panel::Dialogue&&!profile.lastBondCycle&&!std::memcmp(&state,&changedParty,sizeof(state))&&textContains(g.root,"awake"));tap(find(g.root,Command::Back));assert(g.panel==Panel::Care);
 puts("PASS finite Bond Time animations with delayed game task, exact-once completion under reentry/slow confirmed storage, visible failed-save recovery, unchanged old root/daily lock on failure, B cancellation and no completed-screen Back loop");
}
