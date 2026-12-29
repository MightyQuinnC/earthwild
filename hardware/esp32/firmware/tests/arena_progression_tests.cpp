#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
State town(unsigned t){auto s=createGame(17,720);const unsigned x[]={4,7,2},y[]={1,4,7};s.settings.setupComplete=1;s.world.x=x[t];s.world.y=y[t];s.world.inTown=1;s.world.camp=0;s.world.townDiscovered[t]=1;s.world.visited[y[t]*9+x[t]]=s.world.revealed[y[t]*9+x[t]]=1;s.monsters[0].growthShownStage=s.monsters[0].stage;s.monsters[0].xp=0;sealState(s);assert(validateState(s));return s;}
int main(){static_assert(sizeof(State)==13888&&sizeof(Monster)==128,"Save ABI unchanged");
 for(unsigned t=0;t<3;++t){auto s=town(t);const auto unlit=s;assert(!act(s,{ActionKind::Arena})&&!std::memcmp(&s,&unlit,sizeof(s)));s.world.guardianDefeated[t]=1;s.monsters[0].arenaToday=255;sealState(s);const auto gold=s.inventory.gold;const auto encounters=s.completedEncounters;const auto xp=s.monsters[0].xp;
 assert(act(s,{ActionKind::Arena}));const auto& cup=kTownArenas[t];assert(s.battle.arena&&!s.battle.guardian&&s.battle.guardianIndex==t&&s.battle.enemyLevel==cup.level&&s.battle.enemySpecies==cup.opponents[0]&&s.battle.benchCount==2&&!s.battle.recruitEligible);
 State reload{};assert(importStatePayload(&s,sizeof(s),reload)&&!std::memcmp(&s,&reload,sizeof(s)));s=reload;
 assert(act(s,{ActionKind::ChooseCommands}));for(unsigned enemy=0;enemy<3;++enemy){assert(s.battle.enemySpecies==cup.opponents[enemy]&&s.battle.enemyLevel==cup.level);s.battle.enemyHp=1;s.battle.enemyDrowsy=1;s.monsters[0].hp=stats(s.monsters[0]).hp;sealState(s);assert(act(s,{ActionKind::Attack,0}));if(enemy<2)assert(s.monsters[0].xp==xp&&s.battle.phase==BattlePhase::Manual);}
 assert(s.battle.phase==BattlePhase::Won&&s.monsters[0].xp==xp+cup.xp&&s.monsters[0].arenaToday==255&&s.inventory.gold==gold&&s.completedEncounters==encounters&&validateState(s));const auto won=s;assert(!act(s,{ActionKind::Attack,0})&&!std::memcmp(&s,&won,sizeof(s)));assert(importStatePayload(&s,sizeof(s),reload));
 auto away=town(t);away.world.inTown=0;away.world.guardianDefeated[t]=1;sealState(away);const auto before=away;assert(!act(away,{ActionKind::Arena})&&!std::memcmp(&away,&before,sizeof(away)));
 }
 assert(kTownArenas[0].level<kTownArenas[1].level&&kTownArenas[1].level<kTownArenas[2].level);
 puts("PASS three town arena tiers, lantern lock, three sequential enemies, XP every win beyond daily counter, no gold/capture, save roundtrip and unchanged ABI");}
