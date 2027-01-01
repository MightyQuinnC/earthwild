#include "../core/hearthwild.hpp"
#include "../core/chapter_two.hpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace hearthwild;
int main(){
 static_assert(sizeof(Monster)==128&&sizeof(State)<16384&&kSaveVersion==6,"State6 migration; Monster ABI unchanged");
 bool available[kSpeciesCount]{};const unsigned minutes[]={420,720,1260};
 for(unsigned period=0;period<3;++period)for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x){
  auto state=createGame(17,minutes[period]);state.world.x=x;state.world.y=y;std::uint8_t pool[3]{};const unsigned count=nearbySpecies(state,pool);assert(count>=2&&count<=3);
  unsigned total=0;for(unsigned i=0;i<count;++i){const unsigned species=pool[i];assert(species<kSpeciesCount&&!kSpecies[species].breedOnly);for(unsigned j=0;j<i;++j)assert(pool[j]!=species);available[species]=true;const unsigned weight=wildEncounterWeight(state,species);assert(weight);total+=weight;
   const auto guide=speciesFieldGuide(species);const unsigned habitat=isTrailShore(x,y)?kShoreHabitat:1u<<unsigned(trailLand(x,y));assert((guide.habitats&habitat)&&(guide.periods&(1u<<period)));
   if(species==8||species==10)assert(isTrailShore(x,y)||trailLand(x,y)==TrailLand::Water);
   if(trailLand(x,y)==TrailLand::Toxic)assert(species==0||species==kSilverdrop);
   if(trailLand(x,y)==TrailLand::Forest)assert(species==1||species==2||species==11);
   if(trailLand(x,y)==TrailLand::Mountain&&!isTrailShore(x,y)){assert(species==1||species==6||species==9);if(species==9)assert(period==2);}
  }
  assert(total==(trailLand(x,y)==TrailLand::Toxic?13u:100u));
  if(trailLand(x,y)==TrailLand::Toxic)assert(wildEncounterWeight(state,0)==12&&wildEncounterWeight(state,kSilverdrop)==1);
  if(isTrailShore(x,y))assert(wildEncounterWeight(state,8)==16&&wildEncounterWeight(state,10)>=54);
 }
 for(unsigned species=0;species<22;++species){assert(available[species]==!kSpecies[species].breedOnly);const auto guide=speciesFieldGuide(species);assert(bool(guide.habitats)==available[species]);}
 // The new wilds belong to their own maps, rather than leaking into Hearth.
 for(unsigned route=1;route<=2;++route)for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x){auto state=createGame(17,720);state.chapter.region=state.chapter.branch=route;state.world.x=x;state.world.y=y;unsigned char pool[3];assert(nearbySpecies(state,pool)==3);for(auto species:pool){assert(species>=(route==1?22:40)&&species<(route==1?34:52));assert(!kSpecies[species].breedOnly&&speciesStars(species)<=2&&wildEncounterWeight(state,species));available[species]=true;}}
 for(unsigned species=22;species<kSpeciesCount;++species)assert(available[species]==(speciesStars(species)<=2));
 const auto crab=speciesFieldGuide(8),aquatic=speciesFieldGuide(10);assert(crab.habitats==(kShoreHabitat|(1u<<unsigned(TrailLand::Water)))&&crab.periods==7);assert(aquatic.habitats==crab.habitats&&aquatic.periods==7);
 auto starter=createGame(17,720);assert(canEnterTile(starter,4,7)&&!tileRideSkill(4,7)&&!canEnterTile(starter,4,8));starter.world.x=4;starter.world.y=7;assert(wildEncounterWeight(starter,10)>=54&&speciesTravelSkills(10)&unsigned(RideSkill::Surf));assert(canEnterTile(starter,5,4));starter.world.x=5;starter.world.y=4;assert(wildEncounterWeight(starter,5)>=35&&!tileRideSkill(5,4));
 // Real encounter selection must use local weights, rather than the generic
 // rarity weights that would accidentally turn a16% crab into a tiny chance.
 for(unsigned minute:minutes){unsigned crabs=0,waterMonsters=0;constexpr unsigned samples=4000;for(unsigned seed=1;seed<=samples;++seed){auto state=createGame(seed,minute);state.world.x=4;state.world.y=7;state.world.revealed[67]=state.world.visited[67]=1;sealState(state);assert(act(state,{ActionKind::StartEncounter}));crabs+=state.battle.enemySpecies==8;waterMonsters+=state.battle.enemySpecies==10;assert(state.battle.enemySpecies!=kSilverdrop);}assert(crabs>samples*14/100&&crabs<samples*18/100&&waterMonsters>samples/2);}
 unsigned matched=0;for(unsigned seed=1;seed<=1000;++seed){auto day=createGame(seed,720);day.world.x=8;day.world.y=2;day.world.visited[26]=day.world.revealed[26]=1;day.monsters[0].level=100;day.monsters[0].hp=stats(day.monsters[0]).hp;day.monsters[0].mp=stats(day.monsters[0]).mp;auto night=day;night.wallMinute=1260;sealState(day);sealState(night);assert(act(day,{ActionKind::StartEncounter})&&act(night,{ActionKind::StartEncounter}));if(day.battle.enemySpecies==night.battle.enemySpecies){++matched;assert(day.battle.enemyLevel==night.battle.enemyLevel);}}assert(matched>100);
 puts("PASS all81 tiles/three periods: species-specific land/time pools,16% all-day coastal Abacrab, accessible pre-Surf Socktopus and dry-edge Wickwyrm, toxic12:1 old Silverdrop odds, no breed-only leaks, complete Dex habitats and no night level bonus");
}
