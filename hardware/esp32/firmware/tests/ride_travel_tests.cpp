#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace hearthwild;

static void finishFight(State& state){
 if(state.battle.phase==BattlePhase::Waiting)assert(act(state,{ActionKind::ChooseCommands}));
 for(unsigned turns=0;state.battle.phase==BattlePhase::Manual&&turns<60;++turns){
  if(needsReplacement(state)){unsigned slot=0;while(slot<state.partyCount&&!state.monsters[state.party[slot]].hp)++slot;assert(slot<state.partyCount);assert(act(state,{ActionKind::SelectReplacement,static_cast<std::uint16_t>(slot)}));}
  const unsigned slot=activeBattleSlot(state);const auto& pet=state.monsters[state.party[slot]];
  if(pet.hp<stats(pet).hp/2&&state.inventory.medicine&&!battleItemUsed(state))assert(act(state,{ActionKind::BattleMedicine,static_cast<std::uint16_t>(slot),static_cast<std::uint16_t>(slot)}));
  unsigned choice=kNoIndex,power=0;
  for(unsigned i=0;i<equippedSpellCount(pet);++i){const auto spell=pet.activeSpells[i];const auto& definition=spellDefinition(spell);if(!spellUnlocked(pet,spell)||pet.mp<definition.mpCost)continue;if((definition.effect==SpellEffect::Heal||definition.effect==SpellEffect::PartyHeal)&&pet.hp<stats(pet).hp*2/3){choice=spell;break;}if(definition.effect==SpellEffect::Damage&&definition.power>power){choice=spell;power=definition.power;}}
  assert(choice==kNoIndex?act(state,{ActionKind::Attack,static_cast<std::uint16_t>(slot)}):act(state,{ActionKind::CastSpell,static_cast<std::uint16_t>(slot),static_cast<std::uint16_t>(choice)}));
 }
 assert(state.battle.phase==BattlePhase::Won);
}
static void walkTile(State&,Direction,unsigned,unsigned);
static State caughtAbacrab(){
 // Real starting-area encounter, ordinary combat and ordinary recruitment;
 // no special boss, breeding, inventory injection or edited battle result.
 for(unsigned seed=1;seed<1000;++seed){
  auto state=createGame(seed,720);
  walkTile(state,Direction::South,4,5);walkTile(state,Direction::South,4,6);walkTile(state,Direction::South,4,7);
  assert(act(state,{ActionKind::SetCamp,1}));assert(addSteps(state,900));assert(act(state,{ActionKind::SetCamp,0}));assert(act(state,{ActionKind::StartEncounter}));
  if(state.battle.enemySpecies!=8)continue;
  finishFight(state);assert(act(state,{ActionKind::Recruit}));
  if(state.monsterCount!=2)continue;
  assert(state.monsters[1].species==8&&!kSpecies[8].breedOnly);
  assert(act(state,{ActionKind::AckRecruit}));
  walkTile(state,Direction::North,4,6);walkTile(state,Direction::North,4,5);walkTile(state,Direction::North,4,4);
  assert(act(state,{ActionKind::SetParty,1,1}));assert(validateState(state));
  return state;
 }
 assert(false&&"A coastal base Abacrab must be recruitable before Copperbell");return {};
}
static void walkTile(State& state,Direction direction,unsigned x,unsigned y){
 assert(act(state,{ActionKind::SetDirection,static_cast<std::uint16_t>(direction)}));
 for(unsigned step=0;step<300;++step){
  assert(addSteps(state,1));
  if(state.battle.phase!=BattlePhase::None){finishFight(state);assert(act(state,{ActionKind::DeclineRecruit}));}
  if(state.event.type!=EncounterType::None)assert(act(state,{ActionKind::SkipEvent}));
 }
 assert(state.world.x==x&&state.world.y==y);
 assert(validateState(state));
}
int main(){
 static_assert(sizeof(Monster)==128&&sizeof(State)<16384&&kSaveVersion==6,"Preserve monsters through State6 migration");
 constexpr auto surf=unsigned(RideSkill::Surf),climb=unsigned(RideSkill::Climb),dune=unsigned(RideSkill::Dune),mire=unsigned(RideSkill::Mire);
 for(unsigned species=0;species<kSpeciesCount;++species){
  const auto skills=speciesTravelSkills(species);assert(!(skills&~15u));
  if(species<22&&kSpecies[species].family==Family::Gear)assert((skills&(surf|climb|mire))==(surf|climb|mire));
  if(species<22&&kSpecies[species].family==Family::Ember)assert(skills&dune);
 }
 assert(!speciesTravelSkills(255)&&!speciesTravelSkills(0)&&speciesTravelSkills(10)&surf&&speciesTravelSkills(8)&climb);
 assert(!std::strcmp(rideSkillName(RideSkill::Mire),"Toxic Walk"));
 for(auto skill:{RideSkill::Surf,RideSkill::Climb,RideSkill::Dune,RideSkill::Mire})assert(*rideSkillName(skill)&&*rideSkillDescription(skill));
 for(unsigned minute:{360u,720u,1080u,1260u}){auto starter=createGame(17,minute);starter.world.x=4;starter.world.y=7;std::uint8_t nearby[3]{};const auto count=nearbySpecies(starter,nearby);bool commonClimber=false;for(unsigned i=0;i<count;++i)commonClimber|=nearby[i]==8;assert(commonClimber);}
 auto team=caughtAbacrab();const auto original=team;
 assert(!canRide(team,0)&&canRide(team,1)&&!canRide(team,64));
 assert(tileRideSkill(4,4)==0&&tileRideSkill(0,8)==surf&&tileRideSkill(0,0)==mire&&tileRideSkill(8,2)==climb);
 assert(tileRideSkill(6,4)==climb&&tileRideSkill(7,4)==climb&&!tileRideSkill(4,1));
 assert(rideCarrierForTile(team,4,4)==kNoIndex&&rideCarrierForTile(team,4,4,team.monsters[1].id)==1);
 assert(rideCarrierForTile(team,8,2,team.monsters[0].id)==1&&rideCarrierForTile(team,0,8)==1);
 assert(rideCarrierForTile(team,0,0,9999)==1&&rideCarrierForTile(team,255,0)==kNoIndex);
 assert(!std::memcmp(&team,&original,sizeof(team)));
 for(unsigned stage=1;stage<=3;++stage){auto age=team;auto& pet=age.monsters[1];pet.stage=stage;pet.level=stage==1?1:stage==2?10:20;pet.growth=stage==1?0:stage==2?40:100;pet.hp=stats(pet).hp;assert(canRide(age,1)&&canEnterTile(age,6,4));}
 for(unsigned mode=0;mode<4;++mode){auto unavailable=team;auto& pet=unavailable.monsters[1];if(mode==0)pet.hp=0;if(mode==1)pet.sleeping=1;if(mode==2)pet.hibernating=1;if(mode==3){pet.conditionTag=0xe6;pet.persistentShield=0xe661;}assert(!canRide(unavailable,1)&&rideCarrierForTile(unavailable,8,2)==kNoIndex&&!canEnterTile(unavailable,6,4));}
 auto benched=team;benched.partyCount=1;assert(!canRide(benched,1)&&!canEnterTile(benched,6,4));
 // Carrying never swaps the featured monster or alters its combat passives.
 walkTile(team,Direction::East,5,4);walkTile(team,Direction::East,6,4);walkTile(team,Direction::East,7,4);
 assert(featuredPartySlot(team)==0&&team.monsters[1].passiveCount==original.monsters[1].passiveCount);
 assert(act(team,{ActionKind::EnterTown})&&team.world.inTown&&currentTown(team)==1);
 // Both existing southern story gates still apply, regardless of all travel skills.
 team.world.guardianDefeated[0]=team.world.guardianDefeated[1]=0;assert(!canEnterTile(team,2,7));team.world.guardianDefeated[0]=1;assert(!canEnterTile(team,2,7));team.world.guardianDefeated[1]=1;assert(canEnterTile(team,2,7));
 // Frozen old-save shape: a Dewdrop-only visitor can leave Copperbell west,
 // then needs a caught climber before returning. Town/inn access remains safe.
 auto old=createGame(17,720);old.world.x=7;old.world.y=4;old.world.inTown=1;old.world.visited[43]=old.world.revealed[43]=1;sealState(old);assert(validateState(old));
 assert(act(old,{ActionKind::LeaveTown}));walkTile(old,Direction::West,6,4);walkTile(old,Direction::West,5,4);assert(!canEnterTile(old,6,4));
 old.world.x=7;old.world.y=4;old.world.inTown=0;sealState(old);assert(act(old,{ActionKind::EnterTown}));
 // KO must not grant riding, and cannot strand a party without recovery.
 for(unsigned location=0;location<2;++location){auto stranded=original;stranded.world.x=location?8:0;stranded.world.y=location?8:0;stranded.world.visited[stranded.world.y*9+stranded.world.x]=stranded.world.revealed[stranded.world.y*9+stranded.world.x]=1;for(unsigned slot=0;slot<stranded.partyCount;++slot)stranded.monsters[stranded.party[slot]].hp=0;sealState(stranded);assert(validateState(stranded));assert(rideCarrierForTile(stranded,stranded.world.x,stranded.world.y)==kNoIndex&&canPitchCamp(stranded));assert(act(stranded,{ActionKind::SetCamp,1}));assert(act(stranded,{ActionKind::Sleep,0}));const auto wake=1800u;assert(advanceTime(stranded,wake,(wake-stranded.wallMinute)*60));assert(stranded.monsters[1].hp&&!stranded.monsters[1].sleeping&&canRide(stranded,1));assert(canEnterTile(stranded,stranded.world.x,stranded.world.y));}
 assert(!canEnterTile(original,255,0)&&!canEnterTile(original,0,255));
 puts("PASS derived Ride skills preserve all Gear/Ember travel and save ABI; read-only preference/fallback, every age, KO/sleep/egg/stable rejection; real coastal Abacrab capture and 300-step east-town entry; unchanged boss gates; old-save west escape and stranded-carrier camp recovery");
}
