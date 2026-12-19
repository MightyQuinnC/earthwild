#include "../../tests/baby_fixture.hpp"
#include "hearthwild.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace hearthwild;
namespace {
unsigned checks=0;
constexpr std::uint64_t day=100*1440;
void check(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"FAIL calendar: %s\n",message);std::exit(1);}}
Result step(State& s,std::uint64_t local){const auto r=advanceCalendarMinute(s,s.wallMinute,local,s.elapsedSecond+60);check(bool(r)&&validateState(s),"one real-minute mapped clock step stays valid");return r;}
void forward(State& s,unsigned minutes){for(unsigned n=0;n<minutes;++n)step(s,s.wallMinute+1);}
State awake(std::uint64_t local){auto s=createBabyFixture(17,local);s.settings.bedMinute=22*60;s.settings.wakeMinute=23*60;s.monsters[0].sleeping=0;s.monsters[0].earlySleep=0;s.monsters[0].wakeLockedUntilMinute=0;sealState(s);return s;}
State asleepAt(std::uint64_t local,unsigned bed=22*60+30,unsigned wake=6*60){auto s=createBabyFixture(19,local);s.settings.bedMinute=bed;s.settings.wakeMinute=wake;auto& m=s.monsters[0];m.sleeping=1;m.earlySleep=0;m.sleepMinutes=0;m.hp=m.mp=m.sleepStartHp=m.sleepStartMp=0;m.wakeLockedUntilMinute=0;sealState(s);return s;}
void testClockLabels(){
 auto spring=awake(day+119);auto& m=spring.monsters[0];m.awakeHungerMinutes=29;m.awakePlayMinutes=44;const auto hunger=m.hunger,play=m.playNeed;sealState(spring);step(spring,day+180);check(m.hunger==hunger+1&&m.playNeed==play+1&&(m.awakeHungerMinutes&255u)==0&&(m.awakePlayMinutes&255u)==0,"spring gap grants one care minute not61");
 auto fall=awake(day+119);step(fall,day+60);forward(fall,119);check(fall.elapsedSecond==7200&&fall.wallMinute==day+179&&(fall.monsters[0].awakeHungerMinutes&255u)==0&&fall.monsters[0].hunger==24,"repeated autumn labels accrue120 real care minutes without freeze");
 const auto snapshot=fall;check(!advanceCalendarMinute(fall,fall.wallMinute+1,fall.wallMinute+2,fall.elapsedSecond+60)&&std::memcmp(&fall,&snapshot,sizeof(fall))==0,"wrong previous local label fails atomically");check(!advanceCalendarMinute(fall,fall.wallMinute,fall.wallMinute+1,fall.elapsedSecond-1)&&std::memcmp(&fall,&snapshot,sizeof(fall))==0,"backwards elapsed time fails atomically");
}
void testActualSleepNights(){
 for(unsigned mode=0;mode<3;++mode){auto s=asleepAt(day+22*60+30);const auto maximum=stats(s.monsters[0]);bool crossed=false;unsigned wakes=0;
  for(unsigned n=1;n<=480;++n){auto local=s.wallMinute+1;if(!crossed&&mode&&local%1440==120){local=mode==1?local+60:local-60;crossed=true;}const auto wasSleeping=s.monsters[0].sleeping;step(s,local);if(wasSleeping&&!s.monsters[0].sleeping)++wakes;
   if(n==359)check(s.monsters[0].hp<maximum.hp&&s.monsters[0].mp<maximum.mp,"359 actual sleep minutes do not fully recover on any DST night");
   if(n==360)check(s.monsters[0].hp==maximum.hp&&s.monsters[0].mp==maximum.mp,"360 actual sleep minutes fully recover on every DST night");
   if(mode==1&&n==390)check(!s.monsters[0].sleeping&&s.wallMinute%1440==360,"spring scheduled06 wake follows390 actual sleep minutes");
   if(mode==0&&n==450)check(!s.monsters[0].sleeping&&s.wallMinute%1440==360,"normal scheduled06 wake follows450 actual sleep minutes");
  }
  check(wakes==1&&!s.monsters[0].sleeping,"each night has one wake event and no repeated-hour restart");
  if(mode==2)check(s.monsters[0].sleepMinutes==480&&s.wallMinute%1440==330,"fall night caps at480 actual minutes and wakes05:30 local");
 }
}
void testBedAndWakeEdges(){
 auto skipped=awake(day+119);skipped.settings.bedMinute=150;skipped.settings.wakeMinute=360;sealState(skipped);step(skipped,day+180);check(skipped.monsters[0].sleeping&&skipped.monsters[0].sleepMinutes==0,"skipped02:30 bedtime starts at first valid03:00 label without free recovery");forward(skipped,1);check(skipped.monsters[0].sleepMinutes==1,"only next real interval earns first sleep minute");
 auto fold=awake(day+119);fold.settings.bedMinute=90;fold.settings.wakeMinute=360;sealState(fold);step(fold,day+120);forward(fold,29);check(fold.monsters[0].sleepMinutes==29,"sleep interval begins at first01:30 bedtime");step(fold,day+60);check(fold.monsters[0].sleeping&&fold.monsters[0].sleepMinutes==30,"falling before bedtime label does not prematurely wake");forward(fold,30);check(fold.monsters[0].sleeping&&fold.monsters[0].sleepMinutes==60,"repeated01:30 does not restart sleep episode");
 auto ambiguous=asleepAt(day+22*60,22*60,90);forward(ambiguous,210);check(!ambiguous.monsters[0].sleeping&&ambiguous.monsters[0].sleepMinutes==210,"first scheduled01:30 wake ends episode");forward(ambiguous,29);step(ambiguous,day+1440+60);forward(ambiguous,30);check(!ambiguous.monsters[0].sleeping&&ambiguous.monsters[0].sleepMinutes==210,"second01:30 never starts another sleep or wake episode");
 auto early=awake(day+30);early.settings.bedMinute=120;early.settings.wakeMinute=360;early.monsters[0].hp=early.monsters[0].mp=0;sealState(early);check(bool(act(early,{ActionKind::Sleep,0})),"manual early sleep begins");forward(early,330);check(!early.monsters[0].sleeping&&!early.monsters[0].earlySleep&&early.monsters[0].sleepMinutes==330&&early.monsters[0].hp<stats(early.monsters[0]).hp,"manual early sleep respects scheduled wake with partial recovery");
 auto earlyCap=awake(day+20*60);earlyCap.settings.bedMinute=22*60+30;earlyCap.settings.wakeMinute=360;sealState(earlyCap);check(bool(act(earlyCap,{ActionKind::Sleep,0})),"early evening sleep begins");forward(earlyCap,480);check(!earlyCap.monsters[0].sleeping&&earlyCap.wallMinute%1440==240&&earlyCap.monsters[0].sleepMinutes==480,"early evening sleep wakes04 after max8 actual hours");forward(earlyCap,1);check(!earlyCap.monsters[0].sleeping,"automatic resleep stays suppressed after max sleep");check(bool(act(earlyCap,{ActionKind::Sleep,0}))&&earlyCap.monsters[0].sleepMinutes==0,"manual early bedtime starts a fresh timed sleep");
 auto legacy=awake(day+30);legacy.settings.bedMinute=120;legacy.settings.wakeMinute=360;sealState(legacy);check(bool(act(legacy,{ActionKind::Sleep,0}))&&bool(advanceTime(legacy,day+360,330*60))&&!legacy.monsters[0].sleeping,"compatible advanceTime also fixes early sleep scheduled wake");
}
void testRebaseAndDailyLimits(){
 auto s=asleepAt(day+23*60);auto& m=s.monsters[0];m.sleepMinutes=125;m.hp=10;m.mp=3;m.mealsToday=2;m.playsToday=3;m.treatsToday=1;m.arenaToday=2;m.careDay=100;
 s.world.guardianDefeated[0]=s.world.townDiscovered[0]=1;s.quests[0].completions=2;s.quests[0].lastClaimDay=100;s.interactUntilSecond=77;sealState(s);const auto before=s;
 check(bool(rebaseCalendar(s,50*1440+12*60,s.elapsedSecond))&&validateState(s),"explicit backwards date rebase stays valid");check(m.sleeping&&m.sleepMinutes==125&&m.hp==10&&m.mp==3&&m.sleepStartHp==0&&m.sleepStartMp==0,"rebase preserves sleep episode and recovery exactly");check(m.careDay==50&&m.mealsToday==2&&m.playsToday==3&&m.treatsToday==1&&m.arenaToday==2&&s.quests[0].lastClaimDay==50&&!questRepeatAvailable(s,0),"date relabeling preserves used daily bonuses and today's quest gate");check(s.rng==before.rng&&std::memcmp(&s.inventory,&before.inventory,sizeof(s.inventory))==0&&std::memcmp(s.lineage,before.lineage,sizeof(s.lineage))==0&&std::memcmp(s.ownedSpecies,before.ownedSpecies,sizeof(s.ownedSpecies))==0&&s.interactUntilSecond==77&&s.gameUuid.low==before.gameUuid.low&&s.archiveHead.sequence==before.archiveHead.sequence,"clock correction changes no rewards RNG timers identity ancestry or ownership");
 check(bool(rebaseCalendar(s,100*1440+23*60,s.elapsedSecond))&&m.mealsToday==2&&!questRepeatAvailable(s,0),"date toggle cannot replay used daily bonuses");
 auto lock=awake(day+12*60);lock.monsters[0].wakeLockedUntilMinute=day+22*60;sealState(lock);check(bool(rebaseCalendar(lock,50*1440+15*60,0))&&lock.monsters[0].wakeLockedUntilMinute==50*1440+22*60+30,"future wake lock follows next preferred local bedtime");
 auto daily=awake(day+1439);daily.monsters[0].mealsToday=3;daily.monsters[0].careDay=100;daily.world.guardianDefeated[0]=daily.world.townDiscovered[0]=1;daily.quests[0].completions=1;daily.quests[0].lastClaimDay=100;sealState(daily);step(daily,day+1440);check(daily.monsters[0].mealsToday==0&&questRepeatAvailable(daily,0),"new local day resets daily care once");daily.monsters[0].mealsToday=2;daily.quests[0].lastClaimDay=101;sealState(daily);step(daily,day+1400);check(daily.monsters[0].mealsToday==2&&!questRepeatAvailable(daily,0)&&validateState(daily),"midnight fold preserves prior daily high-water and quest gate");forward(daily,40);check(daily.monsters[0].mealsToday==2&&!questRepeatAvailable(daily,0),"repeated midnight does not reset a second time");
 auto timer=awake(day+12*60);check(bool(act(timer,{ActionKind::StartEncounter})),"timer fixture starts encounter");const auto rng=timer.rng;const auto deadline=timer.battle.autoAtSecond;const auto phase=timer.battle.phase;check(bool(rebaseCalendar(timer,50*1440+12*60,0))&&timer.rng==rng&&timer.battle.autoAtSecond==deadline&&timer.battle.phase==phase,"rebase does not resolve or shift pending auto battle");check(bool(advanceTime(timer,timer.wallMinute,14))&&timer.battle.phase==phase,"subminute14s deadline remains waiting");check(bool(advanceTime(timer,timer.wallMinute,15))&&(timer.battle.phase==BattlePhase::Won||timer.battle.phase==BattlePhase::Lost),"subminute15s auto battle still resolves without care minute");
 const auto untouched=s;check(!rebaseCalendar(s,1000000000001ull,s.elapsedSecond)&&std::memcmp(&s,&untouched,sizeof(s))==0,"out-of-range rebase is atomic");
}
}
int main(){testClockLabels();testActualSleepNights();testBedAndWakeEdges();testRebaseAndDailyLimits();std::printf("Earthwild calendar: %u checks passed; State=%zu bytes\n",checks,sizeof(State));}
