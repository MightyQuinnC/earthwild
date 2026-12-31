#pragma once
#include "hearthwild.hpp"
#include <algorithm>
namespace hearthwild {
// Shared deterministic rules: adventure and Link use the same skills/counters.
// Bits 0..1 are shield turns; 2..3 poison; 4..5 chill; 6..7 rally.
inline unsigned poisonTurns(unsigned c){return(c>>2)&3;}
inline unsigned chillTurns(unsigned c){return(c>>4)&3;}
inline unsigned rallyTurns(unsigned c){return(c>>6)&3;}
inline unsigned withCondition(unsigned c,unsigned shift,unsigned turns){return(c&~(3u<<shift))|(std::min(3u,turns)<<shift);}
inline unsigned tickConditions(unsigned c){unsigned out=0;for(unsigned shift=0;shift<8;shift+=2){const unsigned n=(c>>shift)&3;if(n)out|=(n-1)<<shift;}return out;}
inline unsigned passiveMask(const Monster& m){unsigned mask=0;for(unsigned i=0;i<m.passiveCount;++i)if(m.passives[i]<kPassiveCount)mask|=1u<<m.passives[i];return mask;}
inline unsigned naturalPassiveMask(unsigned species){std::uint8_t p[2];naturalPassivePlan(species,p);return(1u<<p[0])|(1u<<p[1]);}
inline bool combatPassive(unsigned mask,Passive p){return(mask&(1u<<unsigned(p)))!=0;}
inline unsigned combatSpeed(const Stats& stats,unsigned conditions){return std::max(1u,unsigned(stats.speed)*(chillTurns(conditions)?75:100)/100);}
inline bool physicalSpell(unsigned spell){return spell==0||spell==6||spell==12;}
inline bool breaksShield(unsigned spell){return spell==4||spell==10||spell==16||spell==29;}
inline unsigned poisonDamage(unsigned maxHp,unsigned passives){return std::max(1u,maxHp*(combatPassive(passives,Passive::Ironhide)?5:8)/100);}
inline unsigned sleepResistance(unsigned passives){return combatPassive(passives,Passive::Focus)?4:3;}
inline unsigned frostDuration(unsigned passives){return combatPassive(passives,Passive::Fleet)?2:3;}
inline unsigned tacticalDamage(const Stats& attacker,unsigned attackerPassives,unsigned conditions,
 Family targetFamily,const Stats& target,unsigned targetPassives,unsigned spell,bool pvp=false){
 const bool physical=spell==kNoIndex||physicalSpell(spell);
 unsigned power=spell==kNoIndex?unsigned(attacker.attack):physical?unsigned(attacker.attack)*((spell==12?125u:80u)+spellDefinition(spell).power)/100:spellDefinition(spell).power*(100u+attacker.magic)/100;
 if(physical)power=power*(pvp?55:80)/100;
 if(physical&&rallyTurns(conditions))power=power*125/100;
 if(physical&&combatPassive(attackerPassives,Passive::Fierce))power=power*110/100;
 if(!physical&&(spell==7||spell==13||spell==19)&&combatPassive(attackerPassives,Passive::Kindle))power=power*110/100;
 unsigned defense=target.defense/(physical?3:6);if(spell==6)defense/=2;
 unsigned damage=power>defense?power-defense:2;
 const bool fire=spell==7||spell==13||spell==19,ice=spell==27,zap=spell==1;
 const bool advantage=(fire&&targetFamily==Family::Grove)||(ice&&targetFamily==Family::Ember)||(zap&&targetFamily==Family::Gear)||(physical&&targetFamily==Family::Odd);
 const bool resist=(fire&&targetFamily==Family::Ember)||(physical&&targetFamily==Family::Gear);
 if(advantage)damage=damage*120/100;else if(resist)damage=damage*80/100;
 if(physical&&combatPassive(targetPassives,Passive::Stout))damage=damage*90/100;
 // No full-health one-shot at equal competitive strength; MP still limits burst/healing.
 if(pvp)damage=std::min(damage,std::max(2u,unsigned(target.hp)*(spell<kSpellCount&&spellDefinition(spell).signature?75:60)/100));
 return std::max(physical&&!pvp?std::max(2u,(unsigned(attacker.attack)*45+99)/100):2u,damage);
}
inline unsigned tacticalHealing(unsigned power,unsigned magic,unsigned passives,unsigned maxHp,bool pvp=false){unsigned n=power*(100+magic)/100;if(combatPassive(passives,Passive::Kindheart))n=n*110/100;return pvp?std::min(n,std::max(1u,maxHp*(30+std::min(30u,power/2))/100)):n;}
struct TacticalView {Stats own{},foe{};Family foeFamily=Family::Grove;unsigned ownHp=0,foeHp=0,ownPassives=0,foePassives=0,conditions=0,foeConditions=0,shield=0,foeShield=0,foeSleepResistance=0;};
inline int tacticalScore(const TacticalView& v,unsigned spell){
 const unsigned raw=tacticalDamage(v.own,v.ownPassives,v.conditions,v.foeFamily,v.foe,v.foePassives,spell);
 unsigned damage=raw>v.foeShield?raw-v.foeShield:0;
 if(spell==kNoIndex)return int(std::min(damage,v.foeHp)+(damage>=v.foeHp?100:0));
 const auto& d=spellDefinition(spell);int score=0;
 switch(d.effect){
 case SpellEffect::Heal:case SpellEffect::PartyHeal:if(v.ownHp*5>=v.own.hp*3&&!poisonTurns(v.conditions))return -1;score=std::min<unsigned>(v.own.hp-v.ownHp,tacticalHealing(d.power,v.own.magic,v.ownPassives,v.own.hp))+(poisonTurns(v.conditions)?15:0)+(v.ownHp*3<=v.own.hp?v.own.hp/4:0);break;
 case SpellEffect::Shield:if(v.shield)return -1;score=std::min<unsigned>(d.power*(100+v.own.magic)/100,v.own.hp/2);if(v.ownHp*2<v.own.hp)score+=8;break;
 case SpellEffect::Poison:if(poisonTurns(v.foeConditions)||v.foeHp<=poisonDamage(v.foe.hp,v.foePassives))return -1;score=std::min(v.foeHp,3*poisonDamage(v.foe.hp,v.foePassives));break;
 case SpellEffect::Rally:if(rallyTurns(v.conditions)||v.ownHp*2<v.own.hp)return -1;score=v.own.attack/2;break;
 default:if(breaksShield(spell))damage=raw;score=std::min(damage,v.foeHp)+(damage>=v.foeHp?100:0);if(d.effect==SpellEffect::Sleep&&!v.foeSleepResistance)score+=v.foe.attack/3;if(d.effect==SpellEffect::Chill&&!chillTurns(v.foeConditions)&&combatSpeed(v.foe,v.foeConditions)>combatSpeed(v.own,v.conditions))score+=v.foe.attack/4;if(d.effect==SpellEffect::Drain)score+=std::min(v.own.hp-v.ownHp,damage/2);break;
 }
 return score-int(d.mpCost/3);
}
inline const char* tacticalDescription(unsigned spell){
 switch(spell){case 0:return "Physical skill: scales with Attack. No elemental bonus.";case 1:return "Lightning: +20% damage against Gear monsters.";case 2:case 8:case 14:case 18:case 22:return "Restores health and removes poison. Cannot revive KO monsters.";case 3:case 9:case 15:case 20:case 24:return "Acts before ordinary attacks. Shield does not stack; wind or Wardbreak removes it.";case 4:case 10:case 16:case 29:return "Removes the enemy shield before dealing magic damage.";case 6:return "Physical skill: uses Attack and ignores half the usual defense reduction.";case 12:return "Strong physical skill. Recoil costs one quarter of damage dealt, leaving at least 1 HP.";case 7:case 13:case 19:return "Fire: +20% damage against Grove; Ember resists 20%.";case 5:case 11:case 17:case 21:return "Skips one enemy action. Temporary resistance prevents repeated sleep locks.";case 26:return "Poisons for 3 turns: 8% max HP each turn. Healing cures it; Ironhide reduces it to 5%.";case 27:return "Ice damage, then Chill: Speed -25% for 2 turns; Fleetfoot limits Chill to 1 turn. +20% vs Ember.";case 28:return "Rally: physical attacks +25% for 2 turns. Reapplying refreshes; never stacks.";case 30:return "Magic damage. Restore half the actual damage dealt; shields reduce the healing too.";default:return "Magic damage: power increases by 1% per point of Magic.";}
}
}
