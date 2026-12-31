#include "../core/hearthwild.hpp"
#include "../runtime/autosave_policy.hpp"
#include <cassert>
#include <cstdio>
using namespace hearthwild;
State wild(unsigned seed){auto s=createGame(seed,720);s.settings.setupComplete=1;s.world.x=0;s.world.y=0;s.world.revealed[0]=s.world.visited[0]=1;sealState(s);assert(act(s,{ActionKind::StartEncounter}));s.battle.enemySpecies=kSilverdrop;s.battle.enemyHp=s.battle.enemyMaxHp=3;s.battle.enemyMp=0;s.battle.phase=BattlePhase::Manual;sealState(s);assert(validateState(s));return s;}
unsigned earned(const Monster& old,const Monster& next){unsigned xp=next.xp-old.xp;for(unsigned level=old.level;level<next.level;++level)xp+=20+10*level;return xp;}
int main(){auto initial=createGame(17,720);for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x){initial.world.x=x;initial.world.y=y;std::uint8_t pool[3];unsigned count=nearbySpecies(initial,pool);bool found=false;for(unsigned i=0;i<count;++i)found|=pool[i]==kSilverdrop;assert(found==(trailLand(x,y)==TrailLand::Toxic));}unsigned misses=0,hits=0,fled=0,wins=0;
 constexpr unsigned samples=4000;
 for(unsigned seed=1;seed<=samples;++seed){auto s=wild(seed);const auto before=s;const auto old=s.monsters[0];s.battle.enemyHp=1;sealState(s);const auto r=act(s,{ActionKind::Attack,0});assert(r&&validateState(s));if(r.battleFeedback&8){++misses;assert(s.battle.enemyHp==1&&earned(old,s.monsters[0])==0);}if(r.battleFeedback&1){++hits;assert(r.damageDealt==1);}if(s.battle.phase==BattlePhase::Won){++wins;assert(earned(old,s.monsters[0])==2500&&hw::checkpointBoundary(before,s,r));const auto once=s.monsters[0].xp;assert(!act(s,{ActionKind::Attack,0})&&s.monsters[0].xp==once);}if(s.battle.phase==BattlePhase::EnemyFled){++fled;assert(earned(old,s.monsters[0])==0&&s.inventory.gold==before.inventory.gold&&s.completedEncounters==before.completedEncounters+1&&hw::checkpointBoundary(before,s,r));assert(act(s,{ActionKind::DeclineRecruit})&&s.battle.phase==BattlePhase::None);}}
 // Its unchanged high Speed can let it flee before a physical attack starts.
 // Accuracy is measured among attacks actually attempted, without counting
 // that separate20% flight mechanic as an additional miss.
 const unsigned attempted=hits+misses;assert(hits*100>attempted*63&&hits*100<attempted*67&&attempted+fled==samples&&fled>100&&wins==hits);
 unsigned spellHits=0,spellMisses=0;
 for(unsigned seed=1;seed<=samples;++seed){auto s=wild(seed);const auto old=s.monsters[0];const auto r=act(s,{ActionKind::CastSpell,0,static_cast<std::uint16_t>(Spell::Pounce)});assert(r&&validateState(s));if(r.battleFeedback&1){++spellHits;assert(r.damageDealt==1);}if(r.battleFeedback&8)++spellMisses;assert(earned(old,s.monsters[0])==0);}
 const unsigned spellAttempts=spellHits+spellMisses;assert(spellHits*100>spellAttempts*48&&spellHits*100<spellAttempts*52);
 unsigned catches=0;for(unsigned seed=1;seed<=2000;++seed){auto s=wild(seed);s.battle.phase=BattlePhase::Won;s.battle.enemyHp=0;s.battle.treatBonus=300;s.rng=seed;sealState(s);assert(act(s,{ActionKind::Recruit}));unsigned next=seed;next^=next<<13;next^=next>>17;next^=next<<5;assert(bool(s.pendingRecruitId)==(next%1000<5));catches+=s.pendingRecruitId!=0;assert(validateState(s));}assert(catches>0&&catches<25);puts("PASS toxic-only Silverdrop,4000-seed65% physical/50% spell hit distributions, unchanged1damage cap/wild HP, no XP/gold on flee, exact-once2500 XP wins and unchanged5/1000 meat-assisted capture cap");}
