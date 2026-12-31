#pragma once
#include "hearthwild.hpp"
#include "../core/combat_rules.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
namespace hw {
// Live PvP operates on copies only. No inventory field or item command exists.
enum class LinkMove:std::uint8_t {Attack,Spell,Switch,Surrender};
struct LinkCommand {LinkMove kind=LinkMove::Attack;std::uint8_t value=0;std::uint32_t turn=0;};
struct LinkFighter {hearthwild::Monster monster{};std::uint16_t shield=0;std::uint8_t shieldTurns=0,sleep=0,immunity=0,conditions=0;};
struct LinkBattle {
 std::array<LinkFighter,3> team[2]{};std::uint8_t count[2]{},active[2]{};bool replacing[2]{},chosen[2]{};LinkCommand commands[2]{};
 std::uint32_t turn=1,rng=1;std::int8_t winner=-1;bool ended=false;
 std::uint16_t lastDamage[2]{};std::uint8_t lastSpell[2]{255,255};
};
inline bool validLinkMonster(const hearthwild::Monster& m){using namespace hearthwild;
 if(m.species>=kSpeciesCount||m.sex>1||m.level<1||m.level>100||m.stage<1||m.stage>3||m.growth>100||m.stage!=(m.growth>=100?3:m.growth>=40?2:1)||m.activeCount>kMaxActiveSpells||m.passiveCount>2||isEgg(m)||!std::memchr(m.nickname,0,sizeof(m.nickname)))return false;
 const auto st=stats(m);if(m.hp>st.hp||m.mp>st.mp)return false;
 SpellMask seen=0;for(unsigned i=0;i<m.activeCount;++i){if(m.activeSpells[i]>=kSpellCount||(seen&(1u<<m.activeSpells[i])))return false;seen|=1u<<m.activeSpells[i];}for(unsigned i=0;i<m.passiveCount;++i)if(m.passives[i]>=kPassiveCount)return false;
 return true;
}
inline bool startLinkBattle(LinkBattle& b,const hearthwild::Monster* a,unsigned na,const hearthwild::Monster* c,unsigned nc,std::uint32_t seed){
 if(!a||!c||!na||!nc||na>3||nc>3)return false;
 LinkBattle next{};next.rng=seed?seed:1;
 for(unsigned side=0;side<2;++side){const auto* source=side?c:a;const unsigned n=side?nc:na;for(unsigned i=0;i<n;++i){const auto& m=source[i];if(!validLinkMonster(m)||!m.hp||m.sleeping||m.hibernating)return false;next.team[side][i].monster=m;auto& copy=next.team[side][i].monster;const auto st=hearthwild::stats(copy);copy.hp=st.hp;copy.mp=st.mp;copy.persistentShield=0;copy.persistentShieldTurns=0;}next.count[side]=n;}
 b=next;return true;
}
inline unsigned linkRandom(LinkBattle& b){auto& n=b.rng;n^=n<<13;n^=n>>17;n^=n<<5;return n;}
inline bool validLinkCommand(const LinkBattle& b,unsigned side,const LinkCommand& c){
 if(side>1||b.ended||c.turn!=b.turn||b.replacing[0]||b.replacing[1]||b.chosen[side]||unsigned(c.kind)>unsigned(LinkMove::Surrender))return false;
 const auto& m=b.team[side][b.active[side]].monster;if(!m.hp)return false;
 switch(c.kind){case LinkMove::Attack:return c.value==0;case LinkMove::Surrender:return c.value==0;case LinkMove::Switch:return c.value<b.count[side]&&c.value!=b.active[side]&&b.team[side][c.value].monster.hp;
 case LinkMove::Spell:if(c.value>=hearthwild::kSpellCount||!hearthwild::spellUnlocked(m,c.value)||m.mp<hearthwild::spellDefinition(c.value).mpCost)return false;for(unsigned i=0;i<equippedSpellCount(m);++i)if(m.activeSpells[i]==c.value)return true;return false;}return false;
}
inline bool submitLinkCommand(LinkBattle& b,unsigned side,const LinkCommand& c){if(!validLinkCommand(b,side,c))return false;b.commands[side]=c;b.chosen[side]=true;return true;}
inline unsigned linkPriority(const LinkCommand& c){using namespace hearthwild;if(c.kind==LinkMove::Surrender)return 4;if(c.kind==LinkMove::Switch)return 3;if(c.kind==LinkMove::Spell&&c.value<kSpellCount&&(spellDefinition(c.value).effect==SpellEffect::Shield||c.value==0))return 2;return 1;}
inline void linkAttack(LinkBattle& b,unsigned side){using namespace hearthwild;
 const auto command=b.commands[side];auto& fighter=b.team[side][b.active[side]];auto& m=fighter.monster;auto& enemy=b.team[1-side][b.active[1-side]];
 if(command.kind==LinkMove::Surrender){b.ended=true;b.winner=1-side;return;}
 if(command.kind==LinkMove::Switch){b.active[side]=command.value;return;}
 if(!m.hp||!enemy.monster.hp)return;
 if(fighter.sleep){--fighter.sleep;return;}
 const auto mine=stats(m),theirs=stats(enemy.monster);const auto ownPass=passiveMask(m),otherPass=passiveMask(enemy.monster);
 unsigned spellId=kNoIndex;
 if(command.kind==LinkMove::Spell){
  spellId=command.value;const auto& spell=spellDefinition(spellId);if(!spellUnlocked(m,spellId)||m.mp<spell.mpCost)return;
  m.mp-=spell.mpCost;b.lastSpell[side]=spellId;
  if(spell.effect==SpellEffect::Heal||spell.effect==SpellEffect::PartyHeal){
   for(unsigned i=0;i<b.count[side];++i){auto& target=b.team[side][i];if((i==b.active[side]||spell.effect==SpellEffect::PartyHeal)&&target.monster.hp){const auto maximum=stats(target.monster).hp;target.monster.hp=std::min<unsigned>(maximum,target.monster.hp+tacticalHealing(spell.power,mine.magic,ownPass,maximum,true));target.conditions=withCondition(target.conditions,2,0);}}return;
  }
  if(spell.effect==SpellEffect::Shield){fighter.shield=std::min<unsigned>(std::max(1u,unsigned(mine.hp)*40/100),magicPower(m,spell.power));fighter.shieldTurns=spell.duration;return;}
  if(spell.effect==SpellEffect::Poison){enemy.conditions=withCondition(enemy.conditions,2,3);return;}
  if(spell.effect==SpellEffect::Rally){fighter.conditions=withCondition(fighter.conditions,6,3);return;}
  if(spell.effect==SpellEffect::Chill)enemy.conditions=withCondition(enemy.conditions,4,frostDuration(otherPass));
  if(spell.effect==SpellEffect::Sleep&&!enemy.immunity){enemy.sleep=1;enemy.immunity=sleepResistance(otherPass);}
  if(breaksShield(spellId)){enemy.shield=0;enemy.shieldTurns=0;}
 }
 unsigned damage=tacticalDamage(mine,ownPass,fighter.conditions,kSpecies[enemy.monster.species].family,theirs,otherPass,spellId,true);
 if(enemy.shield){const auto absorbed=std::min<unsigned>(enemy.shield,damage);enemy.shield-=absorbed;damage-=absorbed;}
 const unsigned actual=std::min<unsigned>(damage,enemy.monster.hp);b.lastDamage[side]=actual;enemy.monster.hp-=actual;
 if(spellId==30)m.hp=std::min<unsigned>(mine.hp,m.hp+actual/2);
 if(spellId==12&&actual)m.hp=std::max(1,int(m.hp)-int(actual/4));
}
inline bool resolveLinkTurn(LinkBattle& b){using namespace hearthwild;if(b.ended||!b.chosen[0]||!b.chosen[1]||b.replacing[0]||b.replacing[1])return false;
 b.lastDamage[0]=b.lastDamage[1]=0;b.lastSpell[0]=b.lastSpell[1]=255;
 const auto& a=b.team[0][b.active[0]];const auto& c=b.team[1][b.active[1]];
 const unsigned p0=linkPriority(b.commands[0]),p1=linkPriority(b.commands[1]);
 const unsigned speed0=combatSpeed(stats(a.monster),a.conditions),speed1=combatSpeed(stats(c.monster),c.conditions);
 unsigned first=p1>p0?1:p0>p1?0:speed1>speed0?1:speed0>speed1?0:linkRandom(b)&1;
 for(unsigned pass=0;pass<2&&!b.ended;++pass)linkAttack(b,pass?1-first:first);
 if(b.ended)return true;
 bool alive[2]{};
 for(unsigned side=0;side<2;++side){
  for(unsigned i=0;i<b.count[side];++i){auto& f=b.team[side][i];if(f.monster.hp&&poisonTurns(f.conditions)){const unsigned n=poisonDamage(stats(f.monster).hp,passiveMask(f.monster));f.monster.hp=n>=f.monster.hp?0:f.monster.hp-n;}f.conditions=tickConditions(f.conditions);if(f.immunity)--f.immunity;if(f.shieldTurns&&!--f.shieldTurns)f.shield=0;alive[side]|=f.monster.hp!=0;}
  b.replacing[side]=!b.team[side][b.active[side]].monster.hp;b.chosen[side]=false;
 }
 if(!alive[0]||!alive[1]){b.ended=true;b.winner=alive[0]?0:alive[1]?1:-1;}
 ++b.turn;if(b.turn>100&&!b.ended){b.ended=true;b.winner=-1;}return true;
}
inline bool replaceLinkMonster(LinkBattle& b,unsigned side,unsigned slot,std::uint32_t turn){if(side>1||b.ended||turn!=b.turn||!b.replacing[side]||slot>=b.count[side]||!b.team[side][slot].monster.hp)return false;b.active[side]=slot;b.replacing[side]=false;return true;}
}
