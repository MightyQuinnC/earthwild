#include "../core/hearthwild.hpp"
#include "baby_fixture.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace hearthwild;
State stable(){auto s=createBabyFixture(17,720);s.monsterCount=s.lineageCount=6;s.nextMonsterId=7;s.ownedSpecies[0]=6;for(unsigned i=1;i<6;++i){s.monsters[i]=s.monsters[0];s.monsters[i].id=s.monsters[i].lineageId=i+1;s.lineage[i]={i+1,0,0,1};}s.monsters[2].hibernating=1;s.monsters[3].sleeping=1;s.monsters[4].hp=0;s.monsters[5].hibernating=1;s.monsters[5].conditionTag=0xe6;s.monsters[5].persistentShield=0xe661;sealState(s);assert(validateState(s));return s;}
void walkTile(State& s){s.battle={};s.event={};s.encounterPacing=0xb000|600;s.interactUntilSecond=0;sealState(s);assert(addSteps(s,300));assert(validateState(s));}
void win(State& s){s.battle={};s.event={};s.pendingRecruitId=0;s.encounterTickets=60;s.completedEncounters=0;sealState(s);assert(act(s,{ActionKind::StartEncounter}));s.battle.enemySpecies=1;s.battle.enemyLevel=1;s.battle.enemyMaxHp=s.battle.enemyHp=1;s.battle.enemyMp=0;s.battle.enemyDrowsy=1;s.battle.phase=BattlePhase::Manual;sealState(s);assert(act(s,{ActionKind::Attack,0}));assert(s.battle.phase==BattlePhase::Won&&validateState(s));}
int main(){
 auto s=stable();const auto before=s;for(unsigned i=0;i<10;++i)walkTile(s);assert(s.monsters[1].xp==6&&s.monsters[1].bond==before.monsters[1].bond);for(unsigned i=2;i<6;++i)assert(!std::memcmp(&s.monsters[i],&before.monsters[i],sizeof(Monster)));
 State reload{};assert(importStatePayload(&s,sizeof(s),reload)&&!std::memcmp(&s,&reload,sizeof(s)));win(reload);assert(reload.monsters[1].xp==8);win(reload);assert(reload.monsters[1].xp==11&&reload.monsters[1].bond==before.monsters[1].bond);
 auto fractional=stable();walkTile(fractional);State restored{};assert(importStatePayload(&fractional,sizeof(fractional),restored));assert(advanceTime(restored,restored.wallMinute+1,restored.elapsedSecond+60));assert(advanceCalendarMinute(restored,restored.wallMinute,restored.wallMinute+1440,restored.elapsedSecond+60));walkTile(restored);assert(restored.monsters[1].xp==1);
 auto grow=stable();grow.monsters[1].level=9;grow.monsters[1].xp=109;grow.monsters[1].hp=grow.monsters[1].sleepStartHp=stats(grow.monsters[1]).hp;grow.monsters[1].mp=grow.monsters[1].sleepStartMp=stats(grow.monsters[1]).mp;sealState(grow);walkTile(grow);walkTile(grow);assert(grow.monsters[1].level==10&&grow.monsters[1].stage==2&&grow.monsters[1].bond==60&&validateState(grow));
 auto paused=stable();const auto no=paused.monsters[1];paused.world.inTown=1;sealState(paused);assert(addSteps(paused,3000));assert(!std::memcmp(&paused.monsters[1],&no,sizeof(Monster)));paused.world.inTown=0;sealState(paused);assert(addSteps(paused,3000,nullptr,true));assert(!std::memcmp(&paused.monsters[1],&no,sizeof(Monster)));
 puts("PASS stable 10% walking/victory XP, persistent fractional credit, save/reload, growth; affection unchanged; party/KO/sleep/egg/deep-sleep exclusions and paused travel no XP");
}
