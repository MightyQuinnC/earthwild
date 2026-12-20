#include "../core/hearthwild.hpp"
#include "../runtime/away_trail.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
using namespace hearthwild;
int main(){
 for(unsigned minute:{0u,359u,360u,1019u,1020u,1199u,1200u,1439u}){
 const unsigned maximum=minute<360||minute>=1200?300:minute>=1020?500:600;
 std::set<unsigned> intervals;
 for(unsigned seed=1;seed<=96;++seed){auto s=createGame(seed,minute);s.world.x=3;s.world.y=4;s.monsters[0].sleeping=0;s.encounterTickets=60;s.world.revealed[4*9+3]=s.world.visited[4*9+3]=1;sealState(s);const auto wood=s.inventory.wood;
 assert(addSteps(s,1)&&s.battle.phase==BattlePhase::None);const unsigned goal=1+(s.encounterPacing&0x3ff);assert(goal>=150&&goal<=maximum);intervals.insert(goal);assert((s.encounterPacing&0xfc00)==0xb000&&validateState(s));
 auto reloaded=s;assert(validateState(reloaded));assert(addSteps(s,goal-2)&&s.battle.phase==BattlePhase::None);assert(addSteps(reloaded,goal-2)&&reloaded.encounterPacing==s.encounterPacing&&reloaded.rng==s.rng);assert(addSteps(s,1)&&s.battle.phase==BattlePhase::Waiting&&s.battle.autoAtSecond==s.elapsedSecond+15);assert(s.inventory.wood==wood+goal/300);assert((s.encounterPacing&0x3ff)>=150&&(s.encounterPacing&0x3ff)<=maximum);
 s.battle={};sealState(s);const auto idle=s;for(unsigned n=0;n<10;++n){auto r=hw::continue_away_trail(s);assert(!(r.events&Encounter));}assert(!std::memcmp(&idle,&s,sizeof(s)));auto bad=s;bad.encounterPacing=0xb000|601;sealState(bad);assert(validateState(bad));assert(addSteps(bad,1)&&(bad.encounterPacing&0x3ff)<=maximum);
 }
 assert(intervals.size()>40);
 }
 // Hearth's exterior is wilderness: one-step sensor credits must trigger
 // the same first battle as a batch, before crossing another tile if due.
 for(unsigned seed=1;seed<=96;++seed){
  auto single=createGame(seed,21*60);single.settings.setupComplete=1;auto batch=single;unsigned first=0;
  for(unsigned n=1;n<=300;++n){const auto r=addSteps(single,1);assert(r&&validateState(single));if(r.events&Encounter){assert(!first);first=n;assert(n>=150&&n<=300);if(n<300)assert(atHome(single));}}
  assert(first&&single.battle.phase==BattlePhase::Waiting&&single.battle.recruitEligible);
  assert(addSteps(batch,300)&&batch.battle.phase==BattlePhase::Waiting&&single.totalSteps==batch.totalSteps&&single.encounterPacing==batch.encounterPacing&&single.battle.enemySpecies==batch.battle.enemySpecies&&validateState(batch));
  auto interior=createGame(seed,21*60);interior.settings.setupComplete=1;interior.world.inTown=1;sealState(interior);assert(addSteps(interior,600)&&!interior.encounterPacing&&interior.battle.phase==BattlePhase::None&&atHome(interior));
 }
 // Existing saved countdowns continue without resetting their progress.
 auto saved=createGame(17,21*60);saved.world.y=3;saved.world.stepRemainder=100;saved.totalSteps=400;saved.encounterPacing=0xb000|82;saved.world.visited[31]=saved.world.revealed[31]=1;sealState(saved);
 assert(addSteps(saved,81)&&saved.battle.phase==BattlePhase::None&&(saved.encounterPacing&1023)==1);assert(addSteps(saved,1)&&saved.battle.phase==BattlePhase::Waiting&&validateState(saved));
 auto transition=createGame(17,1199);transition.world.x=3;transition.world.y=4;transition.world.revealed[39]=transition.world.visited[39]=1;transition.encounterPacing=0xb000|450;transition.wallMinute=1200;sealState(transition);assert(addSteps(transition,1)&&(transition.encounterPacing&0x3ff)==449);
 auto legacy=transition;legacy.encounterPacing=0xa000|800;sealState(legacy);assert(addSteps(legacy,1)&&(legacy.encounterPacing&0xfc00)==0xb000&&(legacy.encounterPacing&0x3ff)>=149&&(legacy.encounterPacing&0x3ff)<=299&&validateState(legacy));
 auto camp=createGame(18,720);assert(act(camp,{ActionKind::SetCamp,1}));assert(addSteps(camp,900)&&camp.encounterTickets==2&&camp.world.x==4&&camp.world.y==4&&!camp.encounterPacing&&camp.battle.phase==BattlePhase::None);assert(camp.inventory.wood==3&&camp.inventory.dust==1);
 auto blocked=createGame(19,720);blocked.world.x=3;blocked.world.y=0;blocked.encounterPacing=0xb000|450;sealState(blocked);assert(addSteps(blocked,1000)&&blocked.encounterPacing!=(0xb000|450)&&blocked.battle.phase==BattlePhase::Waiting&&validateState(blocked));
 auto linked=createGame(20,720);linked.world.x=3;linked.world.y=4;linked.world.visited[39]=linked.world.revealed[39]=1;linked.encounterPacing=0xb000|450;sealState(linked);const auto steps=linked.totalSteps;assert(addSteps(linked,900,nullptr,true)&&linked.totalSteps==steps+900&&linked.world.x==3&&linked.world.y==4&&linked.encounterPacing==(0xb000|450)&&linked.battle.phase==BattlePhase::None&&validateState(linked));
 puts("PASS day150-600/dusk150-500/night150-300 random intervals, boundary hours, legacy migration, stable in-flight target;, fresh next interval, save/reload without rerolls, 300-step movement/supplies, old saves, camp countdown pause, quiet wall detours retain encounters and no backlog fights");}
