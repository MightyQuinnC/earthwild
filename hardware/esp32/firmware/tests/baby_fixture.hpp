#pragma once
#include "../core/hearthwild.hpp"
namespace hearthwild {
// Explicit pre-0.1.76 baby fixture for regressions involving growth and old saves.
inline State createBabyFixture(std::uint32_t seed=742801,std::uint64_t minute=480){
 auto s=createGame(seed,minute);auto& m=s.monsters[0];m.level=1;m.stage=m.growthShownStage=1;m.growth=0;m.xp=0;m.activeCount=0;m.spellHistory=m.pendingSpells=m.naturalSpells=m.naturalHistory=0;
 for(auto& spell:m.activeSpells)spell=0;const auto st=stats(m);m.hp=m.sleepStartHp=st.hp;m.mp=m.sleepStartMp=st.mp;sealState(s);return s;
}
}
