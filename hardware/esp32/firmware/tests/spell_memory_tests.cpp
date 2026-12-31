#include "../core/hearthwild.hpp"
#include "../runtime/link_battle.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
static void maxLevel(Monster& m){m.level=100;m.stage=m.growthShownStage=3;m.growth=100;m.hp=m.sleepStartHp=stats(m).hp;m.mp=m.sleepStartMp=stats(m).mp;}
int main(){static_assert(sizeof(State)==13888&&sizeof(Monster)==128,"existing save and passport ABI");auto s=createGame(91,720);auto& m=s.monsters[0];maxLevel(m);m.activeCount=3;m.activeSpells[0]=0;m.activeSpells[1]=1;m.activeSpells[2]=2;m.spellHistory=0x4000000f;m.pendingSpells=8;m.naturalHistory=m.naturalSpells=0;sealState(s);assert(validateState(s));
 assert(act(s,{ActionKind::DeclineSpell,0,3}));assert(!m.pendingSpells&&(m.spellHistory&8));assert(act(s,{ActionKind::LearnSpell,0,3,1}));assert(m.activeSpells[1]==3&&m.spellHistory==0x4000000f);assert(act(s,{ActionKind::LearnSpell,0,1,1}));assert(m.activeSpells[1]==1&&m.activeCount==3);assert(act(s,{ActionKind::SelectSpellLoadout,0,3,0x4000}));assert(m.activeCount==3&&(m.spellHistory&8));State loaded{};assert(importStatePayload(&s,sizeof(s),loaded)&&!std::memcmp(&s,&loaded,sizeof(s)));
 // Inherited high-tier spells are remembered at birth but cannot be equipped/cast early.
 auto parent=m;parent.spellHistory=(1u<<0)|(1u<<8)|(1u<<15)|(1u<<30)|(1u<<22);auto mate=parent;mate.sex^=1;Monster egg{};assert(makeLinkEgg(egg,parent,mate,1,17,0,720,0,0,false));assert((egg.spellHistory&((1u<<8)|(1u<<15)|(1u<<30)))==((1u<<8)|(1u<<15)|(1u<<30)));assert(!(egg.spellHistory&(1u<<22)));assert(spellUnlocked(egg,0)&&!spellUnlocked(egg,8)&&!spellUnlocked(egg,30));egg.level=11;egg.stage=2;egg.growth=40;assert(spellUnlocked(egg,8)&&!spellUnlocked(egg,30));egg.level=21;egg.stage=3;egg.growth=100;assert(spellUnlocked(egg,30));
 // Memory, rather than equipped slots, passes across several generations.
 for(unsigned generation=0;generation<8;++generation){auto grown=egg;maxLevel(grown);grown.activeCount=1;grown.activeSpells[0]=0;grown.spellHistory|=1u<<29;Monster next{};assert(makeLinkEgg(next,grown,mate,1,generation+44,0,720,0,0,false));assert((next.spellHistory&grown.spellHistory)==(grown.spellHistory&~(1u<<22)));assert(next.activeCount<=3);egg=next;}
 // Locked spells remain intact when a request is rejected.
 m.level=1;m.stage=m.growthShownStage=1;m.growth=0;m.hp=m.sleepStartHp=stats(m).hp;m.mp=m.sleepStartMp=stats(m).mp;m.activeCount=1;m.activeSpells[0]=0;m.spellHistory|=1u<<30;sealState(s);auto before=s;assert(!act(s,{ActionKind::LearnSpell,0,30,kNoIndex})&&!std::memcmp(&s,&before,sizeof(s)));assert(!act(s,{ActionKind::SelectSpellLoadout,0,0,0x4000})&&!std::memcmp(&s,&before,sizeof(s)));
 puts("PASS permanent memory, Store/reequip, 3-slot cap, save ABI/roundtrip, baby/young/adult locks, eight generations retain unequipped ancestral memory, signatures restricted");}
