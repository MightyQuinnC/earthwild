#include "../core/hearthwild.hpp"
#include "../core/combat_rules.hpp"
#include "../runtime/link_battle.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
static State ready(unsigned carriers=1){
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsterCount=s.lineageCount=3;s.partyCount=2;s.nextMonsterId=4;s.ownedSpecies[0]=3;
 const auto first=s.monsters[0];
 for(unsigned i=0;i<3;++i){s.monsters[i]=first;auto& m=s.monsters[i];m.id=m.lineageId=i+1;s.lineage[i]={i+1,0,0,1};m.passives[1]=i<carriers?unsigned(Passive::Pickpocket):unsigned(Passive::Kindheart);if(i<2)s.party[i]=i;}
 sealState(s);assert(validateState(s));assert(act(s,{ActionKind::StartEncounter}));return s;
}
static Result win(State& s,unsigned level=10){
 auto& b=s.battle;b.phase=BattlePhase::Manual;b.enemySpecies=1;b.enemyMaxHp=b.enemyHp=1;b.enemyLevel=level;b.enemyMp=0;b.enemyDrowsy=1;b.benchCount=0;sealState(s);if(!validateState(s))std::fprintf(stderr,"bad fixture level=%u guardian=%u arena=%u sleeping=%u/%u stable=%u/%u gold=%u\n",level,b.guardian,b.arena,s.monsters[0].sleeping,s.monsters[1].sleeping,s.monsters[0].hibernating,s.monsters[1].hibernating,s.inventory.gold);assert(validateState(s));
 Result r{};for(unsigned i=0;i<20&&b.phase==BattlePhase::Manual;++i){b.enemyDrowsy=1;sealState(s);r=act(s,{ActionKind::Attack,static_cast<std::uint16_t>(activeBattleSlot(s))});assert(r);}
 if(b.phase!=BattlePhase::Won||!validateState(s))std::fprintf(stderr,"outcome level=%u phase=%u valid=%u guardian=%u arena=%u gold=%u sleeping=%u\n",level,unsigned(b.phase),unsigned(validateState(s)),b.guardian,b.arena,s.inventory.gold,s.monsters[1].sleeping);assert(b.phase==BattlePhase::Won&&validateState(s));return r;
}
int main(){
 static_assert(sizeof(State)==15408&&unsigned(Passive::Pickpocket)==8,"Append only, preserve save layout");
 std::uint8_t p[2];for(unsigned species:{9u,22u,52u}){naturalPassivePlan(species,p);assert(p[1]==8);}
 for(unsigned level=1;level<=100;++level)for(unsigned carriers=0;carriers<=2;++carriers){
  auto s=ready(carriers);const auto gold=s.inventory.gold;auto r=win(s,level);const auto base=12+2*level;
  assert(s.inventory.gold-gold==base+(carriers?base/10:0));
  assert(bool(std::strstr(r.message,"Pickpocket"))==bool(carriers));
  assert(bool(std::strstr(s.reports[0].text,"Pickpocket"))==bool(carriers));
  const auto once=s;assert(!act(s,{ActionKind::Attack,0})&&!std::memcmp(&s,&once,sizeof(s)));
  State loaded{};assert(importStatePayload(&s,sizeof(s),loaded)&&!std::memcmp(&s,&loaded,sizeof(s)));
 }
 for(unsigned mode=0;mode<4;++mode){auto s=ready(0);auto& m=s.monsters[mode>=2?2:1];m.passives[1]=8;if(mode==0)m.hp=0;if(mode==1)m.sleeping=1;if(mode==3)m.hibernating=1;const auto gold=s.inventory.gold;win(s);assert(s.inventory.gold-gold==32);}
 auto guardian=ready();guardian.battle.guardian=1;guardian.battle.guardianIndex=0;guardian.world.townDiscovered[0]=1;const auto g=guardian.inventory.gold;win(guardian);assert(guardian.inventory.gold-g==30);
 auto arena=ready();arena.battle.arena=1;arena.battle.recruitEligible=0;arena.battle.guardianIndex=0;const auto a=arena.inventory.gold;win(arena);assert(arena.inventory.gold==a);
 auto cap=ready();cap.inventory.gold=999999999;sealState(cap);auto r=win(cap);assert(cap.inventory.gold==1000000000&&!std::strstr(r.message,"Pickpocket"));
 // The new passive contributes no PvP combat modifier or award mechanism.
 auto m=createGame(17,720).monsters[0];m.passiveCount=1;m.passives[0]=8;const auto st=stats(m);const auto with=passiveMask(m);m.passiveCount=0;const auto without=stats(m);assert(!std::memcmp(&st,&without,sizeof(st)));assert(combatSpeed(st,0)==combatSpeed(stats(m),0));
 assert(tacticalDamage(st,with,0,Family::Grove,st,0,kNoIndex,true)==tacticalDamage(st,0,0,Family::Grove,st,0,kNoIndex,true));
 puts("PASS Pickpocket +10% rounded normal gold at every level, no chance/stacking/duplicate awards, no KO/sleep/stable carriers, guardian/arena exclusions, saturation, reports and byte-identical save roundtrip; no PvP combat bonus");
}
