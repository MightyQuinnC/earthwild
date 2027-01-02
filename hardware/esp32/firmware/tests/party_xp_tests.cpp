#include "../core/hearthwild.hpp"
#include "../runtime/item_catalog.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace hearthwild;

static State team(unsigned count){
 auto s=createGame(17,720);s.settings.setupComplete=1;
 s.monsterCount=s.lineageCount=count+1;s.partyCount=count;s.nextMonsterId=count+2;s.ownedSpecies[0]=count+1;
 const auto starter=s.monsters[0];
 for(unsigned i=0;i<=count;++i){s.monsters[i]=starter;auto& m=s.monsters[i];m.id=m.lineageId=i+1;m.grade=0;m.xp=0;s.lineage[i]={i+1,0,0,1};if(i<count)s.party[i]=i;}
 sealState(s);assert(validateState(s));return s;
}
static unsigned earned(const Monster& before,const Monster& after){
 unsigned xp=after.xp;for(unsigned level=before.level;level<after.level;++level)xp+=20+10*level;
 assert(xp>=before.xp);return xp-before.xp;
}
// Real battle action and reward dispatch, with a one-hit synthetic opponent.
static void prepare(State& s,unsigned id,unsigned kind=0){
 s.battle={};s.event={};s.pendingRecruitId=0;s.encounterTickets=60;s.completedEncounters=0;s.world.guardianState=0;s.world.guardianDefeated[0]=0;
 sealState(s);assert(act(s,{ActionKind::StartEncounter}));
 auto& b=s.battle;b.id=id;s.nextBattleId=std::max(s.nextBattleId,id+1);b.phase=BattlePhase::Manual;
 b.enemySpecies=kind==2?kSilverdrop:1;b.recruitEligible=1;b.enemyLevel=1;b.enemyMaxHp=b.enemyHp=1;b.enemyMp=0;b.enemyDrowsy=1;b.benchCount=0;
 if(kind==1){b.guardian=1;b.guardianIndex=0;s.world.townDiscovered[0]=1;}
 if(kind>=3){b.arena=1;b.recruitEligible=0;b.guardianIndex=kind-3;}
 sealState(s);if(!validateState(s))std::fprintf(stderr,"fixture invalid: party=%u kind=%u\n",s.partyCount,kind);assert(validateState(s));
}
static Result finish(State& s){
 Result r{};
 for(unsigned n=0;n<50&&s.battle.phase==BattlePhase::Manual;++n){s.battle.enemyDrowsy=1;sealState(s);r=act(s,{ActionKind::Attack,static_cast<std::uint16_t>(activeBattleSlot(s))});assert(r);}
 if(s.battle.phase!=BattlePhase::Won||!validateState(s))std::fprintf(stderr,"fixture outcome: party=%u species=%u guardian=%u arena=%u phase=%u valid=%u\n",s.partyCount,s.battle.enemySpecies,s.battle.guardian,s.battle.arena,unsigned(s.battle.phase),unsigned(validateState(s)));
 assert(s.battle.phase==BattlePhase::Won&&validateState(s));return r;
}
static void tile(State& s){s.battle={};s.event={};s.pendingRecruitId=0;s.interactUntilSecond=0;s.encounterPacing=0xb000|600;sealState(s);assert(addSteps(s,300));assert(validateState(s));}
int main(){
 for(unsigned count=1;count<=3;++count){
  auto walking=team(count);const auto start=walking;
  tile(walking);unsigned total=0;for(unsigned i=0;i<count;++i){assert(earned(start.monsters[i],walking.monsters[i])==6/count);total+=earned(start.monsters[i],walking.monsters[i]);}assert(total==6);
  for(unsigned i=1;i<10;++i)tile(walking);assert(earned(start.monsters[count],walking.monsters[count])==6&&walking.monsters[count].bond==start.monsters[count].bond);
  State loaded{};assert(importStatePayload(&walking,sizeof(walking),loaded)&&!std::memcmp(&walking,&loaded,sizeof(walking)));
  unsigned slotTotals[3]{};
  for(unsigned id=1;id<=count;++id){auto fight=team(count);prepare(fight,id);const auto before=fight;finish(fight);total=0;
   for(unsigned i=0;i<count;++i){const auto xp=earned(before.monsters[i],fight.monsters[i]);assert(xp==25/count||xp==25/count+1);slotTotals[i]+=xp;total+=xp;}assert(total==25);
   assert(earned(before.monsters[count],fight.monsters[count])==2&&fight.monsters[count].bond==before.monsters[count].bond);
  }
  for(unsigned i=0;i<count;++i)assert(slotTotals[i]==25);
  for(unsigned kind=1;kind<=5;++kind){
   auto fight=team(count);prepare(fight,1,kind);const auto before=fight;finish(fight);total=0;
   for(unsigned i=0;i<count;++i)total+=earned(before.monsters[i],fight.monsters[i]);
   const auto pool=kind==1?35u:kind==2?2500u:kTownArenas[kind-3].xp;assert(total==pool);
   if(kind>=3)assert(std::strstr(fight.reports[0].text,"Arena"));
  }
  auto boosted=team(count);prepare(boosted,1);const auto before=boosted;auto r=finish(boosted);assert(r.battleXpBase==25&&r.battleXpMultiplier==1);hw::PlatformProfile profile{};profile.xpSteps=1200;profile.boostSeen=4;
  unsigned shares[4]{};for(unsigned i=0;i<=count;++i)shares[i]=earned(before.monsters[i],boosted.monsters[i]);
  hw::applyCatalogProgress(before,boosted,profile,r);assert(r.battleXpBase==25&&r.battleXpMultiplier==2);for(unsigned i=0;i<=count;++i)assert(earned(before.monsters[i],boosted.monsters[i])==shares[i]*2);
  const auto once=boosted;hw::applyCatalogProgress(before,boosted,profile,r);assert(!std::memcmp(&once,&boosted,sizeof(boosted)));
  auto walkBoost=team(count);const auto walkBefore=walkBoost;tile(walkBoost);r={};r.events=Changed;profile={};profile.xpSteps=1200;profile.boostSeen=4;hw::applyCatalogProgress(walkBefore,walkBoost,profile,r);for(unsigned i=0;i<count;++i)assert(earned(walkBefore.monsters[i],walkBoost.monsters[i])==12/count);
 }
 // Carried companions still count toward the split; KO cannot funnel XP to the lead.
 auto ko=team(3);ko.monsters[1].hp=0;prepare(ko,1);const auto before=ko;finish(ko);unsigned total=0;for(unsigned i=0;i<3;++i)total+=earned(before.monsters[i],ko.monsters[i]);assert(total==25&&ko.monsters[1].hp==0);
 auto paused=team(3);paused.world.inTown=1;sealState(paused);const auto old=paused;assert(addSteps(paused,300));for(unsigned i=0;i<paused.monsterCount;++i)assert(earned(old.monsters[i],paused.monsters[i])==0);
 puts("PASS solo/duo/trio walking and victory XP pools, rotating exact remainders, guardians/Silverdrop/all arena cups, unchanged stable allowance and affection, save roundtrip, double XP/idempotency, KO and paused travel");
}
