#include "../../tests/baby_fixture.hpp"
#include <initializer_list>

#include "hearthwild.hpp"
#include "chapter_two.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace hearthwild;
namespace {
unsigned checks=0;
void check(bool value){++checks;assert(value);}
State nursery(){
  auto s=createBabyFixture(1,720);s.settings.setupComplete=1;s.world.x=2;s.world.y=7;s.world.inTown=1;
  for(int i=0;i<3;++i)s.world.townDiscovered[i]=1;
  s.world.guardianDefeated[0]=s.world.guardianDefeated[1]=1;s.world.visited[65]=s.world.revealed[65]=1;s.breederUnlocked=1;
  s.inventory.food=100;return s;
}
unsigned founder(State& s,unsigned species,Sex sex){
  const auto index=s.monsterCount++;auto& m=s.monsters[index];m={};m.id=s.nextMonsterId++;m.lineageId=m.id;++s.lineageCount;++s.ownedSpecies[species];
  s.lineage[s.lineageCount-1]={m.lineageId,0,0,1};m.species=species;m.sex=static_cast<unsigned char>(sex);
  m.stage=3;m.growth=100;m.level=1;m.bond=80;m.cleanliness=80;m.activeCount=1;m.activeSpells[0]=static_cast<unsigned char>(kSpecies[species].spell);
  m.spellHistory=1u<<m.activeSpells[0];m.naturalSpells=m.naturalHistory=m.spellHistory;std::uint8_t plan[3];naturalSpellPlan(species,plan);for(unsigned i=0;i<3;++i)m.naturalLearnLevels[i]=spellDefinition(plan[i]).minLearnLevel;std::snprintf(m.nickname,sizeof(m.nickname),"%s",kSpecies[species].name);
  m.hp=stats(m).hp;m.mp=stats(m).mp;s.catalog[species]=1;return index;
}
}
int main(){
  check(kRecipeCount==15);
  bool accessible[kSpeciesCount]{},families[4]{};accessible[0]=true;
  bool foundDewdrop=false;
  auto s=createBabyFixture(42,720);
  for(unsigned phase=0;phase<2;++phase){
    if(phase){s.monsters[0].stage=2;s.monsters[0].growth=40;s.monsters[0].bond=80;s.completedEncounters=3;}
    for(unsigned hour: {8u,14u,22u})for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x){s.wallMinute=hour*60;
      s.world.x=x;s.world.y=y;unsigned char pool[3];const auto count=nearbySpecies(s,pool);check(count>=2&&count<=3);
      for(unsigned i=0;i<count;++i)if(const auto sp=pool[i];true){check(sp<kSpeciesCount);check(!kSpecies[sp].breedOnly);
        if(sp==0)foundDewdrop=true;
        accessible[sp]=true;families[static_cast<unsigned>(kSpecies[sp].family)]=true;
      }
    }
  }
  check(foundDewdrop);for(bool family:families)check(family);
  for(unsigned pass=0;pass<kSpeciesCount;++pass)for(const auto& recipe:kRecipes){
    check(recipe.parentA<kSpeciesCount&&recipe.parentB<kSpeciesCount&&recipe.child<kSpeciesCount);
    if(accessible[recipe.parentA]&&accessible[recipe.parentB])accessible[recipe.child]=true;
  }
  // Chapter Two wild pools are route-local, with explicit catchable bosses.
  for(unsigned route=1;route<=2;++route){s.chapter.region=s.chapter.branch=route;
    for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x){s.world.x=x;s.world.y=y;unsigned char pool[3];const auto count=chapterNearbySpecies(s,pool);check(count==3);for(unsigned i=0;i<count;++i){check(pool[i]>=22&&pool[i]<58&&!kSpecies[pool[i]].breedOnly);accessible[pool[i]]=true;}}
  }
  accessible[39]=accessible[57]=true;
  for(unsigned pass=0;pass<kSpeciesCount;++pass)for(unsigned recipe=0;recipe<10;++recipe){const auto* r=chapterRecipe(recipe);check(r&&((r->parentA<22)^(r->parentB<22)));if(accessible[r->parentA]&&accessible[r->parentB])accessible[r->child]=true;}
  // Qualified cross-route Link is covered separately by the wire/session tests.
  accessible[58]=accessible[38]&&accessible[56];
  for(bool available:accessible)check(available);
  const unsigned pairs[3][3]={{0,1,2},{5,8,9},{6,10,11}};
  for(const auto& recipe:pairs){
    auto n=nursery();const auto a=founder(n,recipe[0],Sex::Female),b=founder(n,recipe[1],Sex::Male);
    n.party[0]=a;n.party[1]=b;n.partyCount=2;n.affectionCount=1;
    n.affection[0]={n.monsters[a].id,n.monsters[b].id,100,0,0};n.rng=1;sealState(n);
    check(validateState(n));const auto count=n.monsterCount;const auto r=breed(n,a,b,Inheritance{});
    check(bool(r)&&r.quantity==1&&n.monsters[count].species==recipe[2]);check(n.monsters[a].bred&&n.monsters[b].bred);
    check(validateState(n));
  }
  std::printf("Hearthwild catalog: %u checks passed; habitat/time pools exclude breed-only forms and all species remain obtainable\n",checks);
}
