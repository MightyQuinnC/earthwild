#define main touch_scenario_main
#include "touch_controls_ui_tests.cpp"
#undef main
#include "../runtime/archive_transaction.hpp"
#include "../runtime/archive_transaction.cpp"
#include <map>
struct Blobs:hw::ArchiveBlobStore{std::map<std::uint64_t,std::vector<std::uint8_t>> records;std::uint64_t last=0;hw::BlobStatus read(std::uint64_t n,std::vector<std::uint8_t>& v)override{if(!records.count(n))return hw::BlobStatus::Missing;v=records[n];return hw::BlobStatus::Ok;}hw::BlobStatus reserveSequence(std::uint64_t& n)override{n=++last;return hw::BlobStatus::Ok;}hw::BlobStatus writeNew(std::uint64_t n,const std::vector<std::uint8_t>& v)override{records[n]=v;return hw::BlobStatus::Ok;}};
static void delta(const State& before,State& after,FamilyArchive& archive){ArchiveBatch scratch{};bool appended=false;assert(hw::stageFamilyDelta(before,after,archive,scratch,appended)==ArchiveStatus::Ok);assert(validateState(after)&&validateFamilyState(after,archive)==ArchiveStatus::Ok);}
static State parents(unsigned seed){auto s=createGame(seed,720);s.world.x=2;s.world.y=7;s.world.inTown=1;s.world.revealed[65]=s.world.visited[65]=1;s.breederUnlocked=1;for(unsigned t=0;t<2;++t)s.world.guardianDefeated[t]=s.world.townDiscovered[t]=1;s.monsterCount=s.lineageCount=s.partyCount=2;s.nextMonsterId=3;s.monsters[0].sex=0;s.monsters[1]=s.monsters[0];auto& m=s.monsters[1];m.id=m.lineageId=2;m.sex=1;m.species=1;m.activeCount=0;m.spellHistory=m.naturalHistory=m.pendingSpells=m.naturalSpells=0;std::uint8_t plan[3];naturalSpellPlan(1,plan);for(unsigned n=0;n<3;++n)m.naturalLearnLevels[n]=spellDefinition(plan[n]).maxLearnLevel;m.hp=m.sleepStartHp=stats(m).hp;m.mp=m.sleepStartMp=stats(m).mp;s.catalog[1]=s.ownedSpecies[1]=1;s.lineage[1]={2,0,0,1};s.party[1]=1;s.affectionCount=1;s.affection[0]={1,2,100,0,0};sealState(s);assert(validateState(s));return s;}

FamilyArchive* activeArchive=nullptr;bool failCommit=true;
int main(){lv_init();auto*d=lv_display_create(410,502);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);std::vector<unsigned char>pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto*in=lv_indev_create();lv_indev_set_type(in,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(in,[](lv_indev_t*,lv_indev_data_t*v){v->point={px,py};v->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 Blobs blobs;FamilyArchive archive(blobs);ArchiveBatch scratch{};State s{};bool laid=false;
 for(unsigned seed=1;seed<=100&&!laid;++seed){s=parents(seed);s.settings.setupComplete=1;sealState(s);assert(hw::stageInitialFamily(s,archive,scratch)==ArchiveStatus::Ok);const auto before=s;Inheritance inheritance{};inheritance.confirmed=true;const auto r=breed(s,0,1,inheritance,&archive);assert(r);if(r.quantity){laid=true;delta(before,s,archive);}}
 assert(laid);const auto pending=s;activeArchive=&archive;UiHooks h{};h.dispatch=[](Action a){if(failCommit){Result r{};r.error=Error::ArchiveUnavailable;std::snprintf(r.message,sizeof(r.message),"Family records temporarily unavailable. Try again.");return r;}auto next=*g.s;auto r=act(next,a,activeArchive);if(r){delta(*g.s,next,*activeArchive);*g.s=next;}return r;};
 hw_ui_init(&s,h);render();assert(g.goodbyeId==s.pendingRecruitId&&!g.goodbyeReady);auto* original=lv_obj_get_child(g.root,0);
 for(unsigned i=0;i<100;++i)pump();assert(lv_obj_get_child(g.root,0)==original&&!g.goodbyeReady&&!std::memcmp(&s,&pending,sizeof(s)));
 // Restart from exactly the pending save; no parents or egg may be lost.
 hw_ui_init(&s,h);render();original=lv_obj_get_child(g.root,0);for(unsigned i=0;i<330;++i)pump();assert(g.goodbyeReady&&find(g.root,Command::AckRecruit)&&!std::memcmp(&s,&pending,sizeof(s)));assert(lv_obj_get_child(g.root,0)!=original);
 tap(find(g.root,Command::AckRecruit));assert(g.goodbyeReady&&s.pendingRecruitId&&g.goodbyeError[0]&&!std::memcmp(&s,&pending,sizeof(s)));
 lv_refr_now(d);auto*f=std::fopen("/tmp/ew193-goodbye-retry.bgra","wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);
 failCommit=false;tap(find(g.root,Command::AckRecruit));assert(!s.pendingRecruitId&&g.panel==Panel::Eggs&&s.partyCount==0&&s.monsterCount>=1&&isEgg(s.monsters[0])&&validateFamilyState(s,archive)==ArchiveStatus::Ok);const auto done=s;
 render();command(Command::Back,0,0);render();assert(!s.pendingRecruitId&&!std::memcmp(&s,&done,sizeof(s)));
 // A/B can also finish a resumed goodbye, without a second offspring/reward.
 auto recovery=pending;hw_ui_init(&recovery,{});render();lv_tick_inc(6600);hw_ui_tick();command(Command::Back,0,0);assert(!recovery.pendingRecruitId&&validateState(recovery));
 puts("PASS stable goodbye object tree, saved-pending reload, timed Continue via real pointer, retry after failed family commit unchanged, exact-once archived parent departure, intact eggs/ancestry, B recovery and no completed-scene back loop");return 0;}
