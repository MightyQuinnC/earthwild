#pragma once
#include "hearthwild.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
namespace hw {
// Live PvP operates on copies only. No inventory field or item command exists.
enum class LinkMove:std::uint8_t {Attack,Spell,Switch,Surrender};
struct LinkCommand {LinkMove kind=LinkMove::Attack;std::uint8_t value=0;std::uint32_t turn=0;};
struct LinkFighter {hearthwild::Monster monster{};std::uint16_t shield=0;std::uint8_t shieldTurns=0,sleep=0,immunity=0;};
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
 case LinkMove::Spell:if(c.value>=hearthwild::kSpellCount||m.mp<hearthwild::spellDefinition(c.value).mpCost)return false;for(unsigned i=0;i<equippedSpellCount(m);++i)if(m.activeSpells[i]==c.value)return true;return false;}return false;
}
inline bool submitLinkCommand(LinkBattle& b,unsigned side,const LinkCommand& c){if(!validLinkCommand(b,side,c))return false;b.commands[side]=c;b.chosen[side]=true;return true;}
inline void linkAttack(LinkBattle& b,unsigned side){using namespace hearthwild;const auto command=b.commands[side];auto& fighter=b.team[side][b.active[side]];auto& m=fighter.monster;auto& enemy=b.team[1-side][b.active[1-side]];if(!m.hp||!enemy.monster.hp)return;
 if(command.kind==LinkMove::Surrender){b.ended=true;b.winner=1-side;return;}
 if(command.kind==LinkMove::Switch){b.active[side]=command.value;return;}
 if(fighter.sleep){--fighter.sleep;return;}
 const auto mine=stats(m),theirs=stats(enemy.monster);unsigned damage=std::max(2,int(mine.attack)-int(theirs.defense/3));
 if(command.kind==LinkMove::Spell){const auto& spell=spellDefinition(command.value);if(m.mp<spell.mpCost)return;m.mp-=spell.mpCost;b.lastSpell[side]=command.value;
  if(spell.effect==SpellEffect::Heal){m.hp=std::min<unsigned>(mine.hp,m.hp+magicPower(m,spell.power));return;}
  if(spell.effect==SpellEffect::PartyHeal){for(unsigned i=0;i<b.count[side];++i){auto& target=b.team[side][i].monster;if(target.hp)target.hp=std::min<unsigned>(stats(target).hp,target.hp+magicPower(m,spell.power));}return;}
  if(spell.effect==SpellEffect::Shield){fighter.shield=std::min(100u,magicPower(m,spell.power));fighter.shieldTurns=spell.duration;return;}
  if(spell.effect==SpellEffect::Sleep&&!enemy.immunity){enemy.sleep=1;enemy.immunity=3;}
  damage=magicPower(m,spell.power);damage=std::max(2,int(damage)-int(theirs.defense/4));
 }
 if(enemy.shield){const auto absorbed=std::min<unsigned>(enemy.shield,damage);enemy.shield-=absorbed;damage-=absorbed;}
 b.lastDamage[side]=std::min<unsigned>(damage,enemy.monster.hp);enemy.monster.hp=damage>=enemy.monster.hp?0:enemy.monster.hp-damage;
}
inline bool resolveLinkTurn(LinkBattle& b){if(b.ended||!b.chosen[0]||!b.chosen[1]||b.replacing[0]||b.replacing[1])return false;
 b.lastDamage[0]=b.lastDamage[1]=0;b.lastSpell[0]=b.lastSpell[1]=255;unsigned first=0;
 const auto speed0=hearthwild::stats(b.team[0][b.active[0]].monster).speed,speed1=hearthwild::stats(b.team[1][b.active[1]].monster).speed;
 if(speed1>speed0||(speed1==speed0&&(linkRandom(b)&1)))first=1;
 // Switching and surrender are explicit turn actions and never grant an extra attack.
 for(unsigned pass=0;pass<2&&!b.ended;++pass){unsigned side=pass?1-first:first;linkAttack(b,side);}
 for(unsigned side=0;side<2;++side){auto& f=b.team[side][b.active[side]];if(f.immunity)--f.immunity;if(f.shieldTurns&&!--f.shieldTurns)f.shield=0;bool living=false;for(unsigned i=0;i<b.count[side];++i)living|=b.team[side][i].monster.hp!=0;if(!living){b.ended=true;b.winner=1-side;}else b.replacing[side]=f.monster.hp==0;b.chosen[side]=false;}
 ++b.turn;if(b.turn>200&&!b.ended){b.ended=true;b.winner=-1;}return true;
}
inline bool replaceLinkMonster(LinkBattle& b,unsigned side,unsigned slot,std::uint32_t turn){if(side>1||b.ended||turn!=b.turn||!b.replacing[side]||slot>=b.count[side]||!b.team[side][slot].monster.hp)return false;b.active[side]=slot;b.replacing[side]=false;return true;}
}
