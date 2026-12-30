#include "../../tests/baby_fixture.hpp"
#include "hearthwild.hpp"
#include "legacy_v3.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace hearthwild;
State team(){auto s=createBabyFixture(17,720);for(unsigned i=1;i<3;++i){s.monsters[i]=s.monsters[0];s.monsters[i].id=s.monsters[i].lineageId=++s.nextMonsterId-1;s.lineage[i]={s.monsters[i].id,0,0,1};}s.monsterCount=s.partyCount=s.lineageCount=3;s.party[0]=0;s.party[1]=1;s.party[2]=2;s.ownedSpecies[0]=3;sealState(s);assert(validateState(s));return s;}
void ok(State& s,Action a){const auto r=act(s,a);if(!r)std::fprintf(stderr,"action %u: %s\n",unsigned(a.kind),r.message);assert(r);if(!validateState(s))std::fprintf(stderr,"invalid action %u phase%u round%u bench%u hp%u max%u flags%u\n",unsigned(a.kind),unsigned(s.battle.phase),s.battle.round,s.battle.benchCount,s.battle.enemyHp,s.battle.enemyMaxHp,s.battle.reserved[1]);assert(validateState(s));}
int main(){
 legacy_v3::State old{};auto* oldFile=std::fopen("tests/fixtures/state-v3-earthwild-0.1.18.bin","rb");assert(oldFile);assert(std::fread(&old,1,sizeof(old),oldFile)==sizeof(old));std::fclose(oldFile);
 State retained{};assert(importStatePayload(&old,sizeof(old),retained));assert(!std::memcmp(old.monsters,retained.monsters,sizeof(old.monsters))&&retained.monsterCount==3&&retained.inventory.gold==345&&retained.totalSteps==12345&&retained.battle.commandMask==1);
 ok(retained,{ActionKind::Attack,0});assert(retained.monsterCount==3&&retained.totalSteps==12345&&retained.inventory.gold==345&&retained.battle.reserved[1]==0xd1);
 auto s=team();ok(s,{ActionKind::SelectFeatured,1});State loaded{};assert(importStatePayload(&s,sizeof(s),loaded));assert(featuredPartySlot(loaded)==1&&!std::memcmp(&s,&loaded,sizeof(s)));
 ok(s,{ActionKind::StartEncounter});assert(activeBattleSlot(s)==1);const auto bench0=s.monsters[0],bench2=s.monsters[2];const auto before=s;assert(!act(s,{ActionKind::Attack,0})&&!std::memcmp(&s,&before,sizeof(s)));
 s.monsters[1].hp=1;s.battle.enemyLevel=100;s.battle.enemyHp=s.battle.enemyMaxHp=100;sealState(s);ok(s,{ActionKind::Attack,1});assert(!s.monsters[1].hp&&needsReplacement(s));assert(s.monsters[0].hp==bench0.hp&&s.monsters[2].hp==bench2.hp);
 const auto paused=s;assert(advanceTime(s,s.wallMinute,1000));assert(needsReplacement(s)&&s.battle.enemyHp==paused.battle.enemyHp&&s.monsters[2].hp==paused.monsters[2].hp);assert(importStatePayload(&s,sizeof(s),loaded)&&needsReplacement(loaded));
 const auto reject=s;assert(!act(s,{ActionKind::SelectReplacement,1})&&!std::memcmp(&s,&reject,sizeof(s)));ok(s,{ActionKind::SelectReplacement,2});assert(activeBattleSlot(s)==2&&!needsReplacement(s)&&s.battle.phase==BattlePhase::Manual);
 s.monsters[0].hp=0;s.monsters[2].hp=1;sealState(s);ok(s,{ActionKind::Attack,2});assert(s.battle.phase==BattlePhase::Lost);for(unsigned i=0;i<3;++i)assert(!s.monsters[i].hp);ok(s,{ActionKind::DeclineRecruit});assert(addSteps(s,300));for(unsigned i=0;i<3;++i)assert(!s.monsters[i].hp);
 const auto medicine=s;assert(!act(s,{ActionKind::UseMedicine,0})&&!std::memcmp(&s,&medicine,sizeof(s)));s.world.guardianDefeated[0]=s.world.townDiscovered[0]=1;s.inventory.gold=1000;s.event={EncounterType::Merchant,s.nextBattleId++,0};sealState(s);ok(s,{ActionKind::BuyRevival});ok(s,{ActionKind::InteractEvent});assert(revivalCount(s)==1);ok(s,{ActionKind::UseRevival,0});assert(s.monsters[0].hp==stats(s.monsters[0]).hp/3&&revivalCount(s)==0);
 auto rest=team();rest.monsters[0].hp=0;sealState(rest);ok(rest,{ActionKind::Sleep,0});assert(advanceTime(rest,rest.wallMinute+359,359*60));assert(rest.monsters[0].hp==0);assert(advanceTime(rest,rest.wallMinute+1,360*60));assert(rest.monsters[0].hp==stats(rest.monsters[0]).hp);
 auto wild=team();wild.world.x=4;wild.world.y=3;wild.world.camp=0;wild.world.visited[31]=wild.world.revealed[31]=1;wild.monsters[0].hp=0;sealState(wild);ok(wild,{ActionKind::Sleep,0});assert(advanceTime(wild,wild.wallMinute+360,21600));assert(wild.monsters[0].hp==0);
 auto healer=team();healer.monsters[0].activeCount=1;healer.monsters[0].activeSpells[0]=2;healer.monsters[0].spellHistory=4;healer.monsters[0].mp=stats(healer.monsters[0]).mp;healer.monsters[1].hp=1;sealState(healer);ok(healer,{ActionKind::StartEncounter});healer.battle.enemyHp=1;healer.battle.enemyDrowsy=1;sealState(healer);assert(advanceTime(healer,healer.wallMinute,15));assert(healer.battle.phase==BattlePhase::Won&&healer.monsters[0].mp==stats(healer.monsters[0]).mp&&healer.monsters[1].hp==1);
 auto arena=team();arena.world.x=4;arena.world.y=1;arena.world.inTown=1;arena.world.visited[13]=arena.world.revealed[13]=1;arena.world.guardianDefeated[0]=arena.world.townDiscovered[0]=1;arena.monsters[0].level=100;arena.monsters[0].hp=stats(arena.monsters[0]).hp;sealState(arena);ok(arena,{ActionKind::Arena});assert(arena.battle.benchCount==2);
 for(unsigned i=0;i<3;++i){arena.battle.enemyHp=1;arena.battle.enemyLevel=1;arena.battle.enemyMp=0;arena.battle.enemySkillFlags=0;arena.battle.enemyShield=0;sealState(arena);ok(arena,{ActionKind::Attack,0});assert(i==2?arena.battle.phase==BattlePhase::Won:arena.battle.phase==BattlePhase::Manual);}
 std::puts("Duel/save checks passed: featured lead, one active attacker, paused KO/reboot/replacement, persistent KO, revival stock, six-hour safe rest, no trail revival, sequential enemy team; State3 ABI unchanged");
}
