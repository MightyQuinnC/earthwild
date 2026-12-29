#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace hearthwild;
void ok(State& s,Action a){auto r=act(s,a);if(!r)std::fprintf(stderr,"%s\n",r.message);assert(r&&validateState(s));}
State battle(unsigned mode){auto s=createGame(937,720);s.settings.setupComplete=1;s.inventory.medicine=5;s.inventory.ether=5;s.inventory.treats[0]=5;s.inventory.revivals=5;
 if(mode){s.world.x=4;s.world.y=1;s.world.inTown=1;s.world.visited[13]=s.world.revealed[13]=1;s.world.townDiscovered[0]=1;s.world.guardianDefeated[0]=1;}sealState(s);
 ok(s,{mode==2?ActionKind::Arena:mode==1?ActionKind::ChallengeGuardian:ActionKind::StartEncounter});ok(s,{ActionKind::ChooseCommands});
 s.battle.enemyHp=s.battle.enemyMaxHp=100;s.battle.enemyLevel=1;s.battle.enemyDrowsy=1;s.monsters[0].hp=1;s.monsters[0].mp=0;sealState(s);return s;}
int main(){for(unsigned mode=0;mode<2;++mode){auto s=battle(mode);const auto before=s;ok(s,{ActionKind::BattleMedicine,0,0});assert(s.monsters[0].hp>before.monsters[0].hp&&s.battle.enemyHp==before.battle.enemyHp&&s.battle.round==before.battle.round&&battleItemUsed(s)&&s.inventory.medicine+1==before.inventory.medicine);
 const auto used=s;for(auto action:{Action{ActionKind::BattleMedicine,0,0},Action{ActionKind::BattleEther,0,0},Action{ActionKind::BattleTreat,0,0}}){const auto r=act(s,action);assert(r.error==Error::Locked&&!std::memcmp(&s,&used,sizeof(s)));}
 State reload{};assert(importStatePayload(&s,sizeof(s),reload)&&!std::memcmp(&s,&reload,sizeof(s))&&battleItemUsed(reload));assert(!act(reload,{ActionKind::BattleTreat,0,0}));ok(reload,{ActionKind::Attack,0});assert(reload.battle.round==before.battle.round+1&&!battleItemUsed(reload));ok(reload,{ActionKind::BattleEther,0,0});assert(battleItemUsed(reload)&&reload.monsters[0].mp>0);}
 auto arena=battle(2);const auto arenaBefore=arena;for(auto kind:{ActionKind::BattleMedicine,ActionKind::BattleEther,ActionKind::BattleTreat,ActionKind::BattleRevival}){assert(act(arena,{kind,0,0}).error==Error::Locked&&!std::memcmp(&arena,&arenaBefore,sizeof(arena)));}
 ok(arena,{ActionKind::Attack,0});assert(arena.battle.round==arenaBefore.battle.round+1);
 auto treat=battle(0);ok(treat,{ActionKind::BattleTreat,0,0});assert(treat.battle.treatsUsed==1&&treat.battle.round==1);const auto snapshot=treat;assert(!act(treat,{ActionKind::CastSpell,0,treat.monsters[0].activeSpells[0]})&&!std::memcmp(&treat,&snapshot,sizeof(treat)));ok(treat,{ActionKind::Attack,0});assert(!battleItemUsed(treat));
 puts("PASS one item plus attack/spell, duplicate rejection, reload and next-turn refresh across wild/guardian; arena items forbidden without spending");}
