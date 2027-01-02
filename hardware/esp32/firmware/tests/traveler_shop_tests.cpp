#include "baby_fixture.hpp"
#include <algorithm>

#include "../core/hearthwild.hpp"
#include "../runtime/away_trail.hpp"
#include "../runtime/autosave_policy.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
static State ready(){auto s=createBabyFixture(17,720);s.world.x=3;s.world.y=4;s.world.revealed[39]=s.world.visited[39]=1;s.completedEncounters=3;s.settings.setupComplete=1;sealState(s);return s;}
static void event(State& s,unsigned who){s.event={EncounterType::Clue,s.nextBattleId++,static_cast<unsigned char>(who)};s.interactUntilSecond=s.elapsedSecond+15;sealState(s);}
static unsigned rng(unsigned v){v^=v<<13;v^=v>>17;v^=v<<5;return v;}
int main(){
 static_assert(sizeof(State)<16384,"Preserve save ABI");
 unsigned kinds[3]{};
 for(unsigned roll=0;roll<100;++roll){
  auto s=ready();unsigned seed=1;while(rng(seed)%100!=roll)++seed;s.rng=seed;sealState(s);
  assert(act(s,{ActionKind::StartEncounter}));
  if(roll<72){assert(s.battle.phase==BattlePhase::Waiting);++kinds[0];}
  else if(roll<82){assert(s.event.type==EncounterType::Cache);++kinds[1];}
  else{const auto visitor=rng(rng(seed))%6;assert(s.event.type==(visitor==5?EncounterType::Merchant:EncounterType::Clue));assert(s.event.detail==(visitor==5?0:visitor));++kinds[2];}
  assert(validateState(s));
 }
 assert(kinds[0]==72&&kinds[1]==10&&kinds[2]==18);
 // Every one of the 18 traveler-roll slots can select all six people. Merchant
 // has one slot in that second draw, exactly like each named traveler.
 unsigned visitors[6]{};
 for(unsigned roll=82;roll<100;++roll)for(unsigned who=0;who<6;++who){
  auto s=ready();unsigned seed=1;while(rng(seed)%100!=roll||rng(rng(seed))%6!=who)++seed;
  s.rng=seed;sealState(s);assert(act(s,{ActionKind::StartEncounter}));
  const auto visitor=s.event.type==EncounterType::Merchant?5u:unsigned(s.event.detail);
  assert(visitor==who&&s.battle.phase==BattlePhase::None&&validateState(s));++visitors[visitor];
 }
 for(auto count:visitors)assert(count==18);

 for(unsigned who=0;who<5;++who){auto s=ready();event(s,who);const auto old=s;assert(!hw::continue_away_trail(s).events&&!std::memcmp(&s,&old,sizeof(s)));assert(advanceTime(s,s.wallMinute,14)&&s.event.type!=EncounterType::None);assert(advanceTime(s,s.wallMinute,15)&&s.event.type==EncounterType::None&&s.completedEncounters==old.completedEncounters+1&&s.reportCount==0&&s.knownRecipeHints==old.knownRecipeHints);assert(s.monsters[0].level==old.monsters[0].level&&!std::memcmp(&s.inventory,&old.inventory,sizeof(s.inventory)));const auto once=s;assert(advanceTime(s,s.wallMinute,20));assert(s.inventory.food==once.inventory.food&&s.monsters[0].level==once.monsters[0].level&&s.reportCount==0);assert(validateState(s));}
 auto s=ready();event(s,4);s.monsters[0].hp=1;s.monsters[0].mp=0;sealState(s);assert(act(s,{ActionKind::InteractEvent}));assert(s.monsters[0].level==2&&s.monsters[0].hp==stats(s.monsters[0]).hp&&s.monsters[0].mp==stats(s.monsters[0]).mp);
 auto ko=ready();event(ko,4);ko.monsters[0].hp=ko.monsters[0].mp=0;sealState(ko);assert(act(ko,{ActionKind::InteractEvent})&&ko.monsters[0].level==2&&!ko.monsters[0].hp&&!ko.monsters[0].mp);
 auto grown=ready();grown.monsters[0].level=9;event(grown,4);const auto spells=grown.monsters[0].spellHistory;assert(act(grown,{ActionKind::InteractEvent})&&grown.monsters[0].level==10&&grown.monsters[0].stage==2&&grown.monsters[0].spellHistory==spells&&validateState(grown));
 auto max=ready();max.monsters[0].level=100;max.monsters[0].stage=3;max.monsters[0].growth=100;max.monsters[0].hp=1;event(max,4);assert(act(max,{ActionKind::InteractEvent})&&max.monsters[0].level==100&&max.monsters[0].hp==1);
 auto fight=ready();fight.completedEncounters=0;fight.monsters[0].hp=1;fight.monsters[0].mp=0;fight.monsters[0].xp=29;sealState(fight);assert(act(fight,{ActionKind::StartEncounter}));assert(act(fight,{ActionKind::ChooseCommands}));fight.battle.enemyHp=1;fight.battle.enemySpecies=1;fight.battle.enemyLevel=1;fight.monsters[0].hp=stats(fight.monsters[0]).hp-1;sealState(fight);assert(act(fight,{ActionKind::Attack,0})&&fight.battle.phase==BattlePhase::Won&&fight.monsters[0].level==2&&fight.monsters[0].hp==stats(fight.monsters[0]).hp&&fight.monsters[0].mp==stats(fight.monsters[0]).mp);
 auto expired=ready();event(expired,4);const auto pending=expired;const auto timeout=advanceTime(expired,expired.wallMinute,15);assert(timeout&&hw::checkpointBoundary(pending,expired,timeout));
 auto walked=ready();walked.completedEncounters=0;walked.encounterPacing=0xb000|600;walked.monsters[0].xp=29;walked.monsters[0].hp=1;walked.monsters[0].mp=0;sealState(walked);assert(addSteps(walked,300)&&walked.monsters[0].level==2&&walked.monsters[0].hp==stats(walked.monsters[0]).hp&&walked.monsters[0].mp==stats(walked.monsters[0]).mp);
 auto lark=ready();event(lark,3);assert(act(lark,{ActionKind::EngageEvent}));assert(advanceTime(lark,lark.wallMinute,40)&&lark.event.type==EncounterType::Clue);bool checked=false;for(unsigned cell=0;cell<81;++cell)if(!canEnterTile(lark,cell%9,cell/9)){const auto prior=lark;assert(!act(lark,{ActionKind::LarkTravel,static_cast<unsigned short>(cell)})&&!std::memcmp(&lark,&prior,sizeof(lark)));checked=true;break;}assert(checked);assert(act(lark,{ActionKind::LarkTravel,4*9+4})&&lark.world.x==4&&lark.world.y==4&&!lark.world.inTown&&!lark.world.camp&&!lark.event.id&&validateState(lark));const auto transported=lark;assert(!act(lark,{ActionKind::LarkTravel,13})&&!std::memcmp(&lark,&transported,sizeof(lark)));
 auto shop=ready();shop.event={EncounterType::Merchant,shop.nextBattleId++,0};shop.interactUntilSecond=15;shop.inventory.gold=100;sealState(shop);const auto stock=shop.inventory.food;assert(shopBuyLimit(shop,ShopItem::Food)==12);assert(act(shop,{ActionKind::BuyFood,0,5})&&shop.inventory.food==stock+5&&shop.inventory.gold==60);const auto poor=shop;assert(!act(shop,{ActionKind::BuyFood,0,8})&&!std::memcmp(&shop,&poor,sizeof(shop)));assert(act(shop,{ActionKind::EngageEvent})&&advanceTime(shop,shop.wallMinute,100)&&shop.event.type==EncounterType::Merchant);assert(act(shop,{ActionKind::EngageEvent,1})&&advanceTime(shop,shop.wallMinute,115)&&shop.event.type==EncounterType::None&&shop.inventory.gold==60);
 auto full=ready();full.event={EncounterType::Merchant,1,0};full.inventory.food=59999;full.inventory.gold=100;sealState(full);const auto prior=full;assert(!act(full,{ActionKind::BuyFood,0,2})&&!std::memcmp(&full,&prior,sizeof(full)));assert(act(full,{ActionKind::BuyFood,0,1})&&full.inventory.food==60000);
 puts("PASS 72/10/18 encounter mix and all108 traveler selections equally weighted across six people, persisted 15s deadlines/skipped rewards forfeited/exactly-once accepted rewards, no wild hints, healthy level-up HP/MP and KO rules, growth/cap, Lark terrain guards/pause/arrival/no replay, atomic quantity purchases and no unattended spending; unchanged State ABI");
}
