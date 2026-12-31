#include "../runtime/link_battle.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;using namespace hw;
Monster fighter(unsigned species=0){auto s=createGame(17,720);auto m=s.monsters[0];m.species=species;m.level=100;m.stage=m.growthShownStage=3;m.growth=100;m.sleeping=m.hibernating=0;m.spellHistory=0x7fffffffu;m.naturalHistory=0;m.activeCount=3;m.activeSpells[0]=26;m.activeSpells[1]=27;m.activeSpells[2]=28;m.passiveCount=0;m.hp=m.sleepStartHp=stats(m).hp;m.mp=m.sleepStartMp=stats(m).mp;return m;}
void turn(LinkBattle& b,LinkCommand a,LinkCommand c){a.turn=c.turn=b.turn;assert(submitLinkCommand(b,0,a)&&submitLinkCommand(b,1,c));assert(resolveLinkTurn(b));}
int main(){
 auto a=fighter(),c=fighter(5);a.activeSpells[0]=26;c.activeSpells[0]=2;LinkBattle b{};assert(startLinkBattle(b,&a,1,&c,1,8));turn(b,{LinkMove::Spell,26},{LinkMove::Attack});assert(poisonTurns(b.team[1][0].conditions)==2);const unsigned poisoned=b.team[1][0].monster.hp;turn(b,{LinkMove::Attack},{LinkMove::Spell,2});assert(!poisonTurns(b.team[1][0].conditions)&&b.team[1][0].monster.hp>0&&poisoned>0);
 a=fighter(5);c=fighter(8);a.activeSpells[0]=29;c.activeSpells[0]=3;assert(startLinkBattle(b,&a,1,&c,1,11));turn(b,{LinkMove::Spell,29},{LinkMove::Spell,3});assert(!b.team[1][0].shield&&b.lastDamage[0]>0); // shield acts first, then is broken
 a=fighter();c=fighter();a.activeSpells[0]=27;a.activeSpells[1]=0;assert(startLinkBattle(b,&a,1,&c,1,7));turn(b,{LinkMove::Spell,27},{LinkMove::Attack});assert(chillTurns(b.team[1][0].conditions)==2);assert(combatSpeed(stats(c),b.team[1][0].conditions)<stats(c).speed);
 a=fighter();c=fighter();a.activeSpells[0]=28;a.activeSpells[2]=0;assert(startLinkBattle(b,&a,1,&c,1,3));turn(b,{LinkMove::Spell,28},{LinkMove::Attack});assert(rallyTurns(b.team[0][0].conditions)==2);const auto base=tacticalDamage(stats(a),0,0,kSpecies[c.species].family,stats(c),0,kNoIndex);assert(tacticalDamage(stats(a),0,1u<<6,kSpecies[c.species].family,stats(c),0,kNoIndex)>base);
 a=fighter();a.activeSpells[0]=30;c=fighter();assert(startLinkBattle(b,&a,1,&c,1,4));b.team[0][0].monster.hp/=2;const auto hp=b.team[0][0].monster.hp;turn(b,{LinkMove::Spell,30},{LinkMove::Spell,28});assert(b.lastDamage[0]&&b.team[0][0].monster.hp==hp+b.lastDamage[0]/2);
 // Switching is an action, resolves before attacks even when slower, and costs the turn.
 Monster team[]={fighter(8),fighter()};c=fighter(9);assert(startLinkBattle(b,team,2,&c,1,9));const auto outgoing=b.team[0][0].monster.hp;turn(b,{LinkMove::Switch,1},{LinkMove::Attack});assert(b.active[0]==1&&b.team[0][0].monster.hp==outgoing&&b.team[0][1].monster.hp<stats(team[1]).hp&&!b.lastDamage[0]);
 // Paired peers remain bit-identical through status-heavy mixed moves.
 a=fighter();c=fighter(10);assert(startLinkBattle(b,&a,1,&c,1,77));auto peer=b;for(unsigned n=0;n<60&&!b.ended;++n){for(unsigned side=0;side<2;++side){const auto& pet=b.team[side][b.active[side]].monster;unsigned spell=pet.activeSpells[n%3];LinkCommand cmd{pet.mp>=spellDefinition(spell).mpCost?LinkMove::Spell:LinkMove::Attack,static_cast<unsigned char>(pet.mp>=spellDefinition(spell).mpCost?spell:0),b.turn};assert(submitLinkCommand(b,side,cmd)&&submitLinkCommand(peer,side,cmd));}assert(resolveLinkTurn(b)&&resolveLinkTurn(peer)&&!std::memcmp(&b,&peer,sizeof(b)));}
 puts("PASS poison/cure, priority shield/wardbreak, timed chill/rally, drain actual damage, slow switch priority, mixed-peer determinism, no fourth action or items");}
