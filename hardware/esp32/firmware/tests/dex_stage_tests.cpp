#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
int main(){static_assert(sizeof(State)==13888&&sizeof(Monster)==128,"Save layout retained");
 auto s=createGame(17,720);assert(dexStageCollected(s,0,3)&&!dexStageCollected(s,0,1)&&!dexStageCollected(s,0,2));
 s.catalog[0]=1;auto& m=s.monsters[0];m.activeCount=0;m.naturalSpells=m.naturalHistory=m.spellHistory=m.pendingSpells=0;m.level=1;m.growth=0;m.stage=m.growthShownStage=1;m.hp=m.sleepStartHp=stats(m).hp;m.mp=m.sleepStartMp=stats(m).mp;sealState(s);assert(validateState(s)&&dexStageCollected(s,0,1)&&!dexStageCollected(s,0,2)&&!dexStageCollected(s,0,3));
 m.level=10;m.stage=m.growthShownStage=2;m.growth=40;sealState(s);assert(dexStageCollected(s,0,1)&&dexStageCollected(s,0,2)&&!dexStageCollected(s,0,3));
 State reload{};assert(importStatePayload(&s,sizeof(s),reload)&&!std::memcmp(&s,&reload,sizeof(s)));s=reload;s.monsters[0].level=20;s.monsters[0].stage=s.monsters[0].growthShownStage=3;s.monsters[0].growth=100;sealState(s);for(unsigned stage=1;stage<=3;++stage)assert(dexStageCollected(s,0,stage));
 s.monsters[0].species=1;s.ownedSpecies[0]=0;s.ownedSpecies[1]=1;s.catalog[1]=1;std::uint8_t plan[3];naturalSpellPlan(1,plan);for(unsigned n=0;n<3;++n)s.monsters[0].naturalLearnLevels[n]=spellDefinition(plan[n]).minLearnLevel;sealState(s);assert(validateState(s));for(unsigned stage=1;stage<=3;++stage)assert(dexStageCollected(s,0,stage));assert(importStatePayload(&s,sizeof(s),reload));
 auto egg=createGame(19,720);egg.catalog[0]=1;auto& e=egg.monsters[0];e.activeCount=0;e.naturalSpells=e.naturalHistory=e.spellHistory=e.pendingSpells=0;e.level=e.stage=e.growthShownStage=1;e.growth=0;e.hibernating=1;e.conditionTag=0xe6;e.persistentShield=0xe661;e.persistentShieldTurns=0;egg.partyCount=0;e.hp=e.sleepStartHp=stats(e).hp;e.mp=e.sleepStartMp=stats(e).mp;sealState(egg);assert(isEgg(e)&&validateState(egg));for(unsigned stage=1;stage<=3;++stage)assert(!dexStageCollected(egg,0,stage));
 auto invalid=s;invalid.catalog[1]=16;sealState(invalid);assert(!validateState(invalid));assert(!dexStageCollected(s,kNoIndex,1)&&!dexStageCollected(s,0,0)&&!dexStageCollected(s,0,4));
 puts("PASS stage-specific Dex, adult-only starter, baby/young growth, persistent departed stages, egg secrecy, save roundtrip, invalid flags and unchanged save ABI");}
