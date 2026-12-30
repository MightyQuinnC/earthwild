#define main prior_touch_cases
#include "touch_controls_ui_tests.cpp"
#undef main
#include "../runtime/gui_storage_yield.hpp"
#include "../runtime/confirmed_checkpoint.hpp"
#include <array>
std::vector<unsigned char>* capturePixels=nullptr;unsigned blessings=0;bool reenter=false,failWrite=false;
struct Records:hw::RecordStore{
 std::array<std::vector<std::uint8_t>,2> slots;
 hw::ReadStatus read(unsigned slot,std::vector<std::uint8_t>& bytes)override{bytes=slots[slot];return bytes.empty()?hw::ReadStatus::Missing:hw::ReadStatus::Ok;}
 bool write(unsigned slot,const std::vector<std::uint8_t>& bytes)override{for(unsigned i=0;i<8;++i){lv_tick_inc(20);lv_timer_handler();hw_ui_tick();}if(failWrite)return false;slots[slot]=bytes;return true;}
} records;
hw::SaveJournal journal(records,3);bool writable=true;
Result apply(Action a){
 if(a.kind==ActionKind::InteractEvent){if(++blessings>1&&reenter){Result r{};r.error=Error::Busy;return r;}if(reenter)hw_ui_tick();}
 auto next=*g.s;auto r=act(next,a);if(!r)return r;bool saved=false;
 {hw::GuiStorageYield yield(hw_ui_begin_io,[](){},[](){},hw_ui_end_io);saved=hw::saveConfirmedCheckpoint(journal,writable,&next,sizeof(next));}
 if(!saved){r.error=Error::Locked;std::snprintf(r.message,sizeof(r.message),"Save could not be confirmed. Your monsters are preserved.");return r;}
 *g.s=next;return r;
}
State fixture(bool legacy=false){auto s=createGame(17,720);s.settings.setupComplete=1;s.monsterCount=s.lineageCount=s.partyCount=3;s.nextMonsterId=4;s.ownedSpecies[0]=3;
 const unsigned levels[]={9,19,65};for(unsigned i=0;i<3;++i){s.monsters[i]=s.monsters[0];auto&m=s.monsters[i];m.id=m.lineageId=i+1;m.level=levels[i];m.stage=i+1;m.growth=i==0?0:i==1?40:100;m.growthShownStage=legacy?0:m.stage;m.activeCount=0;m.spellHistory=m.pendingSpells=m.naturalHistory=m.naturalSpells=0;m.naturalLearnLevels[0]=3;m.naturalLearnLevels[1]=16;m.naturalLearnLevels[2]=66;m.hp=m.sleepStartHp=stats(m).hp;m.mp=m.sleepStartMp=stats(m).mp;s.party[i]=i;s.lineage[i]={i+1,0,0,1};}
 s.event={EncounterType::Clue,s.nextBattleId++,4};s.interactUntilSecond=s.elapsedSecond+15;sealState(s);assert(validateState(s));return s;
}
void start(State& s){blessings=0;failWrite=reenter=false;records.slots={};writable=true;assert(journal.save(&s,sizeof(s)));UiHooks h{};h.responsive_input=true;h.dispatch=apply;hw_ui_init(&s,h);render();assert(g.panel==Panel::Event);tap(find(g.root,Command::TravelerAccept));assert(g.panel==Panel::TravelerShow);}
void finish(){for(unsigned i=0;i<32;++i){pump();if(g.growthUntil){if(i==0&&capturePixels){lv_refr_now(lv_display_get_default());auto*f=std::fopen("/tmp/ew110-growth.bgra","wb");std::fwrite(capturePixels->data(),1,capturePixels->size(),f);std::fclose(f);}tap(find(g.root,i%3==0?Command::Interact:i%3==1?Command::Back:Command::TextNext));}else if(g.panel==Panel::LevelUp)tap(find(g.root,Command::Interact));else if(g.panel==Panel::SpellDecision||g.panel==Panel::Abilities||g.panel==Panel::Dialogue)tap(find(g.root,Command::Back));else if(g.panel==Panel::None&&!g.levels.count)return;}assert(false&&"Wizard sequence must finish");}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);capturePixels=&pixels;lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto* input=lv_indev_create();lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(input,[](lv_indev_t*,lv_indev_data_t* p){p->point={px,py};p->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 auto s=fixture();start(s);reenter=true;lv_tick_inc(3001);hw_ui_tick();assert(blessings==1);assert(s.event.type==EncounterType::None&&s.monsters[0].level==10&&s.monsters[1].level==20&&s.monsters[2].level==66);finish();assert(!g.growthUntil&&!g.levels.count&&g.panel==Panel::None&&!g.ioBusy&&validateState(s));const auto done=s;for(unsigned i=0;i<40;++i)pump();assert(blessings==1&&!std::memcmp(&done,&s,sizeof(s)));State loaded{};std::size_t count=0;assert(journal.load(&loaded,sizeof(loaded),count)==hw::LoadStatus::Loaded&&loaded.monsters[0].level==10&&loaded.monsters[1].level==20&&loaded.monsters[2].level==66);
 s=fixture(true);start(s);lv_tick_inc(3001);hw_ui_tick();finish();assert(blessings==1&&s.monsters[0].growthShownStage==2&&s.monsters[1].growthShownStage==3&&s.monsters[2].growthShownStage==3&&validateState(s));
 s=fixture();start(s);const auto before=s;failWrite=true;lv_tick_inc(3001);hw_ui_tick();assert(g.panel==Panel::Dialogue&&blessings==1&&!std::memcmp(&before,&s,sizeof(s))&&!g.ioBusy);tap(find(g.root,Command::Back));assert(g.panel==Panel::Event);assert(journal.load(&loaded,sizeof(loaded),count)==hw::LoadStatus::Loaded&&!std::memcmp(&loaded,&before,sizeof(before)));s=loaded;start(s);tap(find(g.root,Command::Interact));finish();assert(s.monsters[0].level==10&&validateState(s));
 // A growth-marker save failure must show an error, not replay forever.
 s=fixture();start(s);lv_tick_inc(3001);hw_ui_tick();const auto blessed=s;failWrite=true;finish();for(unsigned i=0;i<50;++i)pump();assert(!g.growthUntil&&g.panel==Panel::None&&!std::memcmp(&blessed,&s,sizeof(s)));
 // A replaced offer cannot receive the old animation's reward.
 s=fixture();start(s);s.event={EncounterType::Merchant,s.nextBattleId++,0};sealState(s);lv_tick_inc(3001);hw_ui_tick();assert(blessings==0&&s.monsters[0].level==9&&g.panel==Panel::Event);
 puts("PASS Wizzle: three-member growth/level/spell handoff, reentrant and slow storage exact-once blessing, tap/A/B exits, legacy growth flags, failed-save recovery and persisted party levels");
}
