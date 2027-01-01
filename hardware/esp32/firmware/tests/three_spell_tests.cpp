#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
int main(){static_assert(sizeof(State)<16384&&sizeof(Monster)==128,"State6 migration; Monster layout unchanged");auto s=createGame(17,720);auto&m=s.monsters[0];m.activeCount=3;m.activeSpells[0]=0;m.activeSpells[1]=1;m.activeSpells[2]=2;m.naturalHistory=m.naturalSpells=0;m.spellHistory=15;m.pendingSpells=8;sealState(s);assert(validateState(s));const auto before=s;
 assert(!act(s,{ActionKind::LearnSpell,0,3,kNoIndex})&&!std::memcmp(&s,&before,sizeof(s)));assert(act(s,{ActionKind::LearnSpell,0,3,1}));assert(m.activeCount==3&&m.activeSpells[1]==3&&!m.pendingSpells&&m.spellHistory==15&&validateState(s));
 m.spellHistory|=16;m.naturalHistory|=16;m.pendingSpells=16;sealState(s);const auto current=m;assert(act(s,{ActionKind::DeclineSpell,0,4}));assert(!m.pendingSpells&&!std::memcmp(m.activeSpells,current.activeSpells,sizeof(m.activeSpells))&&m.activeCount==3&&validateState(s));assert(act(s,{ActionKind::LearnSpell,0,4,0})&&(m.spellHistory&1));auto resolved=s;assert(!act(s,{ActionKind::DeclineSpell,0,4})&&!std::memcmp(&s,&resolved,sizeof(s)));
 // Existing six-slot saves load unchanged until an explicit three-slot choice.
 m.activeCount=6;for(unsigned i=0;i<6;++i)m.activeSpells[i]=i;m.spellHistory=63;m.pendingSpells=0;m.naturalHistory=m.naturalSpells=7;sealState(s);assert(validateState(s));State loaded{};assert(importStatePayload(&s,sizeof(s),loaded)&&!std::memcmp(&s,&loaded,sizeof(s)));assert(equippedSpellCount(m)==3);
 assert(!act(s,{ActionKind::SelectSpellLoadout,0,15,0}));assert(act(s,{ActionKind::SelectSpellLoadout,0,42,0}));assert(m.activeCount==3&&m.activeSpells[0]==1&&m.activeSpells[1]==3&&m.activeSpells[2]==5&&m.spellHistory==63&&m.naturalSpells==2&&validateState(s));assert(importStatePayload(&s,sizeof(s),loaded));
 puts("PASS three equipped slots, explicit full-slot replacement across spell categories, Dump preserves active spells/clears notice once, six-slot save imports unchanged, chosen-three confirmation and retained history/ABI");}
