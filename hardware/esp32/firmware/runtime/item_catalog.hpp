#pragma once
#include "platform_clock.hpp"
#include "riding.hpp"
#include <algorithm>
#include <cstdio>
#include <limits>
#include <memory>
#include <new>
namespace hw {
struct CatalogItem {const char* name;const char* detail;unsigned stars,category,price;};
inline constexpr CatalogItem catalogItems[]={
 {"Sunberry","Restores 20 food care and 10 HP. Cannot revive.",1,1,8},
 {"Trail Lunch","Restores 60 food care and 20 play care.",2,1,35},
 {"Battle Tonic","Restores 70 HP (84 with Kindheart). Cannot revive.",2,2,60},
 {"Full Tonic","Fully restores one party monster's HP. Cannot revive.",3,2,130},
 {"Moon Ether","Fully restores one living party monster's MP.",3,2,160},
 {"Revival Bloom","Revives one KO party monster at half HP.",3,2,220},
 {"Phoenix Fruit","Revives one KO party monster at full HP.",4,2,750},
 {"Miracle Dew","Fully restores party HP and MP, including KO monsters.",4,2,2500},
 {"Trail Charm","2x steps for 1,200 walking steps. Refresh, not stack.",2,4,75},
 {"Wildcall","2x encounters for 1,200 walking steps. Replaces Quiet Mist.",2,4,60},
 {"XP Incense","2x walking and battle XP for 1,200 walking steps.",3,4,190},
 {"Quiet Mist","Half encounters for 1,200 walking steps. Replaces Wildcall or Trail Lure.",2,4,60},
 {"Trail Lure","2x encounters for 1,200 walking steps. Refresh, not stack.",2,4,120},
 {"XP Dust","2x walking and battle XP for 1,200 walking steps.",3,4,250},
 {"Companion Feast","Fills HP, MP, Food, Play, Talk, Walk and Bath. Living party only; affection stays earned.",4,1,1200}
};
inline constexpr unsigned kCatalogItems=sizeof(catalogItems)/sizeof(*catalogItems);
// Four canonical effect slots: credited steps, extra encounters, XP, quiet.
// Both item variants for encounters/XP refresh the same remaining-step balance.
inline unsigned catalogBoostSteps(const PlatformProfile& p,unsigned boost){
 return boost==0?p.stepCharmSteps:boost==1?p.lureSteps:boost==2?p.xpSteps:boost==3?p.quietMistSteps:0;
}
inline bool catalogBoostSeen(const PlatformProfile& p,unsigned boost){return boost<4&&((p.boostSeen&(1u<<boost))||catalogBoostSteps(p,boost));}
inline bool catalogBoostActive(const PlatformProfile& p,const hearthwild::State&,unsigned boost){return catalogBoostSteps(p,boost)!=0;}
// Compatibility for callers being migrated to the canonical step-count hook.
// There are no clock-based catalog effects, so no seconds are ever reported.
inline unsigned catalogBoostSeconds(const PlatformProfile&,const hearthwild::State&,unsigned){return 0;}
inline unsigned catalogStepCredit(const PlatformProfile& p,const hearthwild::State& s,unsigned raw){return catalogBoostActive(p,s,0)?unsigned(std::min<std::uint64_t>(2000000u,raw*std::uint64_t(2))):raw;}
inline unsigned catalogEncounterRate(const PlatformProfile& p,const hearthwild::State& s){return catalogBoostActive(p,s,1)?200:catalogBoostActive(p,s,3)?50:100;}
inline hearthwild::Result catalogError(hearthwild::Error error,const char* message){hearthwild::Result r{};r.error=error;std::snprintf(r.message,sizeof(r.message),"%s",message);return r;}
inline hearthwild::ShopOffer catalogOffer(const hearthwild::State& s,unsigned item){
 using namespace hearthwild;if(item>=kCatalogItems)return {"",0,false};const auto& entry=catalogItems[item];const int town=currentTown(s);const bool merchant=s.event.type==EncounterType::Merchant;
 const bool shop=s.world.inTown&&town>=0&&s.world.guardianDefeated[town]&&(town>0||entry.stars==1)&&entry.stars<=2;
 return {entry.name,std::uint16_t(entry.price),merchant||shop};
}
inline hearthwild::Result catalogBuy(hearthwild::State& s,PlatformProfile& p,unsigned item,unsigned quantity){
 using namespace hearthwild;const auto offer=catalogOffer(s,item);if(!offer.available||!quantity||quantity>60000)return catalogError(Error::Locked,"That item is not sold here.");if(quantity>60000u-p.catalogItems[item])return catalogError(Error::Capacity,"Your bag is full.");const std::uint64_t price=std::uint64_t(offer.price)*quantity;if(price>s.inventory.gold)return catalogError(Error::NotEnoughGold,"Not enough gold.");s.inventory.gold-=price;p.catalogItems[item]+=quantity;sealState(s);auto r=catalogError(Error::None,"Purchase complete.");r.events=Changed;return r;
}
// Bag IDs0..29 are supplies; permanent Story items have no resale ID.
inline unsigned shopSellPrice(unsigned item){
 static constexpr unsigned prices[]={4,6,15,90,7,9,10,7,3,3,10,125,60,300,1200};
 return item<15?prices[item]:item<15+kCatalogItems?std::max(1u,catalogItems[item-15].price/2):0;
}
inline std::uint16_t* shopSellStock(hearthwild::State& s,PlatformProfile& p,unsigned item){
 auto& v=s.inventory;std::uint16_t* stock[]={&v.food,&v.treats[0],&v.treats[1],&v.treats[2],&v.medicine,&v.ether,&v.feathers,&v.gifts,&v.wood,&v.stone,&v.dust,&v.revivals};
 return item<12?stock[item]:item<15?&p.rareBondGifts[item-12]:item<15+kCatalogItems?&p.catalogItems[item-15]:nullptr;
}
inline hearthwild::Result shopSell(hearthwild::State& s,PlatformProfile& p,unsigned item,unsigned quantity){
 using namespace hearthwild;
 if(!shopOffer(s,ShopItem::Food).available||s.pendingRecruitId)return catalogError(Error::NeedTown,"Visit an open shop to sell supplies.");
 auto* stock=shopSellStock(s,p,item);const unsigned price=shopSellPrice(item);
 if(!stock||!price||!quantity||quantity>60000||quantity>(item==11?revivalCount(s):*stock))return catalogError(Error::NeedItem,"Choose an owned item and quantity.");
 const std::uint64_t gold=std::uint64_t(price)*quantity;
 if(gold>std::numeric_limits<decltype(s.inventory.gold)>::max()-s.inventory.gold)return catalogError(Error::Capacity,"There is no room for more gold.");
 *stock-=quantity;s.inventory.gold+=gold;sealState(s);auto result=catalogError(Error::None,"Sale complete.");result.events=Changed;
 std::snprintf(result.message,sizeof(result.message),"Sold %u for %u gold.",quantity,unsigned(gold));return result;
}
inline int catalogTargetFit(const hearthwild::State& s,unsigned item,unsigned target){
 using namespace hearthwild;if((item>=8&&item!=14)||target>=s.monsterCount)return -1;bool party=false;for(unsigned n=0;n<s.partyCount;++n)party|=s.party[n]==target;if(!party)return -1;const auto&m=s.monsters[target];if(m.hibernating||isEgg(m))return -1;const auto st=stats(m);
 if(item==14){if(!m.hp||m.sleeping)return -1;const auto c=careMeters(m);return m.hp<st.hp||m.mp<st.mp||c.hunger<100||c.play<100||c.talking<100||c.walking<100||c.bath<100?100:-1;}
 if(item==5||item==6)return !m.hp?100:-1;
 if(item==7)return !m.hp?100:m.hp<st.hp||m.mp<st.mp?50:-1;
 if(!m.hp)return -1;
 if(item<2){if(m.sleeping)return -1;return item==0?(m.hunger||m.hp<st.hp?int(std::max(unsigned(m.hunger),m.hp<st.hp?30u:0u)):-1):(m.hunger||m.playNeed?int(std::max(m.hunger,m.playNeed)):-1);}
 if(item==4)return m.mp<st.mp?int((st.mp-m.mp)*100/std::max(1u,unsigned(st.mp))):-1;
 return m.hp<st.hp?int((st.hp-m.hp)*100/std::max(1u,unsigned(st.hp))):-1;
}
inline hearthwild::Result catalogUse(hearthwild::State& s,PlatformProfile& p,unsigned item,unsigned target=255){
 using namespace hearthwild;if(item>=kCatalogItems||!p.catalogItems[item])return catalogError(Error::NeedItem,"You do not have this item.");const bool combat=s.battle.phase==BattlePhase::Manual||s.battle.phase==BattlePhase::Waiting;
 if(combat&&(s.battle.arena||item<2||item>=8))return catalogError(Error::Locked,"That item cannot be used in this battle.");
 if(combat&&(battleItemUsed(s)||needsReplacement(s)||(s.battle.commandMask&7)))return catalogError(Error::Busy,"One item per turn. Choose an available fighter first.");
 if(item>=8&&item<=13){
  migrateLegacyCatalogBoosts(p);
  const unsigned boost=item==8?0:(item==9||item==12)?1:(item==10||item==13)?2:3;
  std::uint16_t* steps[]={&p.stepCharmSteps,&p.lureSteps,&p.xpSteps,&p.quietMistSteps};
  if(boost==1)p.quietMistSteps=0;
  if(boost==3)p.lureSteps=0;
  *steps[boost]=1200;p.boostSeen|=1u<<boost;
  --p.catalogItems[item];auto r=catalogError(Error::None,"Boost active for 1,200 walking steps.");r.events=Changed;sealState(s);return r;
 }
 bool fit=false;if(item==7){for(unsigned i=0;i<s.partyCount;++i)fit|=catalogTargetFit(s,item,s.party[i])>=0;}else fit=catalogTargetFit(s,item,target)>=0;
 if(!fit)return catalogError(Error::NoTarget,"No party monster needs this item.");
 if(combat){auto control=act(s,{ActionKind::ChooseCommands});if(!control)return control;}
 auto use=[&](unsigned index){auto&m=s.monsters[index];const auto st=stats(m);if(item==14){restoreCare(m);}else if(item==0){m.hunger=m.hunger>20?m.hunger-20:0;m.hp=std::min<unsigned>(st.hp,m.hp+10);}else if(item==1){m.hunger=m.hunger>60?m.hunger-60:0;m.playNeed=m.playNeed>20?m.playNeed-20:0;}else if(item==2){bool kind=false;for(unsigned n=0;n<m.passiveCount;++n)kind|=m.passives[n]==unsigned(Passive::Kindheart);m.hp=std::min<unsigned>(st.hp,m.hp+(kind?84:70));}else if(item==3)m.hp=st.hp;else if(item==4)m.mp=st.mp;else if(item==5||item==6){m.hp=item==5?std::max(1u,unsigned(st.hp)/2):st.hp;m.persistentShield=0;m.persistentShieldTurns=0;}else if(item==7){m.hp=st.hp;m.mp=st.mp;m.persistentShield=0;m.persistentShieldTurns=0;}};
 if(item==7){for(unsigned i=0;i<s.partyCount;++i)if(catalogTargetFit(s,item,s.party[i])>=0)use(s.party[i]);}else use(target);
 --p.catalogItems[item];if(combat)s.battle.commandMask|=0x80;sealState(s);auto r=catalogError(Error::None,"Item used.");std::snprintf(r.message,sizeof(r.message),"Used %s.",catalogItems[item].name);r.events=Changed|Recovered;if(combat){r.battleFeedback=4;r.battleSpell=2;}return r;
}
inline hearthwild::Result catalogDiscard(PlatformProfile& p,unsigned item,unsigned quantity){using namespace hearthwild;if(item>=kCatalogItems||!quantity||quantity>p.catalogItems[item])return catalogError(Error::Invalid,"Choose an owned amount.");p.catalogItems[item]-=quantity;auto r=catalogError(Error::None,"Items discarded.");r.events=Changed;return r;}
inline std::uint32_t catalogHash(std::uint64_t value){value^=value>>33;value*=0xff51afd7ed558ccdULL;value^=value>>33;return std::uint32_t(value^(value>>32));}
inline bool catalogAdd(PlatformProfile& p,unsigned item,unsigned amount=1){if(item>=kCatalogItems||!amount||p.catalogItems[item]>=60000)return false;p.catalogItems[item]=std::min(60000u,unsigned(p.catalogItems[item])+amount);return true;}
inline int catalogWalkingLoot(hearthwild::TrailLand land,unsigned roll){using namespace hearthwild;int item=roll==1?14:roll>=1450&&roll<1500?12:roll>=1500&&roll<1525?13:roll==0?7:roll<5?6:roll<30?5:roll<60?3:roll<90?4:roll<170?10:roll<300?8:roll<450?9:roll<600?11:roll<950?2:roll<1450?1:((land==TrailLand::Forest||land==TrailLand::Meadow)&&roll<3500)?0:-1;if(land==TrailLand::Water&&roll>=1450&&roll<1650)item=4;if(land==TrailLand::Toxic&&roll>=1450&&roll<1700)item=10;return item;}
// Called once on a private candidate before the paired save transaction. Cursors
// make retries of the same candidate idempotent and never award old walking.
inline bool applyCatalogProgress(const hearthwild::State& before,hearthwild::State& after,PlatformProfile& p,hearthwild::Result& r){
 using namespace hearthwild;bool durable=false;const bool walking=after.totalSteps>before.totalSteps&&after.totalSteps>p.itemAwardSteps;
 const bool victory=(r.events&Victory)&&before.battle.id==after.battle.id&&after.battle.phase==BattlePhase::Won&&after.battle.id!=p.itemAwardBattle;
 // Snapshot presentation from the same accepted reward transaction, not from
 // the live boost HUD when the later rewards page finally becomes visible.
 if(victory){if(!r.battleXpMultiplier){r.battleXpBase=0;for(unsigned i=0;i<after.partyCount;++i){const auto& m=after.monsters[after.party[i]];for(unsigned j=0;j<before.monsterCount;++j)if(before.monsters[j].id==m.id){r.battleXpBase+=experienceEarned(before.monsters[j],m);break;}}r.battleXpMultiplier=1;}r.battleXpTotal=r.battleXpBase;if(r.battleXpBase&&catalogBoostActive(p,after,2))r.battleXpMultiplier=2;}
 if((walking||victory)&&catalogBoostActive(p,after,2))for(unsigned i=0;i<after.monsterCount;++i){auto& next=after.monsters[i];if(next.level>=100)continue;const Monster* old=nullptr;for(unsigned j=0;j<before.monsterCount;++j)if(before.monsters[j].id==next.id){old=&before.monsters[j];break;}if(!old||next.level<old->level)continue;std::uint64_t earned=next.xp;for(unsigned lv=old->level;lv<next.level;++lv)earned+=20+10*lv;if(earned>old->xp){const auto beforeBonus=next;grantExactBonusExperience(next,std::min<std::uint64_t>(60000,earned-old->xp),r);if(victory){bool party=false;for(unsigned slot=0;slot<after.partyCount;++slot)party|=after.party[slot]==i;if(party)r.battleXpTotal+=experienceEarned(beforeBonus,next);}}}
 if(victory)p.itemAwardBattle=after.battle.id;
 const unsigned prizes=(arenaClearedMask(after)&~arenaClearedMask(before))&~p.arenaExtras;
 for(unsigned cup=0;cup<3;++cup)if(prizes&(1u<<cup)){catalogAdd(p,cup==0?2:cup==1?4:7);p.arenaExtras|=1u<<cup;r.events|=Changed|Found;durable=true;}
 if(walking){const auto start=std::max(before.totalSteps,p.itemAwardSteps);p.itemAwardSteps=after.totalSteps;if(!after.world.inTown&&!after.world.camp){const auto land=trailLand(after.world.x,after.world.y);const auto first=start/1200+1,last=after.totalSteps/1200;for(auto milestone=first;milestone<=last;++milestone){const unsigned roll=catalogHash(milestone^after.gameUuid.low^(std::uint64_t(after.world.x+after.world.y*9)<<40))%10000;const int item=catalogWalkingLoot(land,roll);if(item>=0&&catalogAdd(p,item)){r.events|=Changed|Found;durable=true;}}}}
 if(durable||(r.events&Changed)){sealState(after);}
 return durable;
}
}

namespace hw {
// Physical accepted steps spend every boost, independently of Trail Charm's
// credited-step multiplier. Per-step progress gives exact expiry and batch parity.
inline hearthwild::Result catalogAddSteps(hearthwild::State& s,PlatformProfile& p,unsigned raw,const hearthwild::FamilyArchive* archive=nullptr,bool paused=false){
 using namespace hearthwild;
 if(raw>2000000u)return catalogError(Error::Invalid,"Too many steps in one batch.");
 if(!raw)return {};
 const auto boosted=[&p](){return p.stepCharmSteps||p.lureSteps||p.xpSteps||p.quietMistSteps;};
 bool rideAware=p.rideMonsterId!=0;
 for(unsigned slot=0;slot<std::min<unsigned>(s.partyCount,kPartySize);++slot)rideAware|=canRide(s,s.party[slot]);
 if(!boosted()&&!rideAware)return addSteps(s,raw,archive,paused,100,1);
 // A full-state snapshot is required only for boosted XP/loot calculations.
 // Riding alone tracks a scalar cursor; it does not allocate or clone State.
 std::unique_ptr<State> before;
 if(boosted()){before.reset(new(std::nothrow) State);if(!before)return catalogError(Error::Capacity,"Not enough memory for walking. Steps remain queued.");}
 Result total{};
 while(raw){
  const bool counted=boosted();
  const bool ridingCanChange=rideAware&&!paused&&!s.world.inTown&&!s.world.camp&&s.battle.phase==BattlePhase::None&&s.event.type==EncounterType::None;
  const unsigned batch=(counted||ridingCanChange)?1:raw;
  const auto priorSteps=s.totalSteps;
  if(counted)*before=s;
  const unsigned speed=activeRideSpeed(s,p);
  auto r=addSteps(s,catalogStepCredit(p,s,batch),archive,paused,catalogEncounterRate(p,s),speed);if(!r)return r;
  if(counted)applyCatalogProgress(*before,s,p,r);
  if(s.totalSteps>priorSteps&&counted){
   for(unsigned i=0;i<4;++i)if(catalogBoostSteps(p,i))p.boostSeen|=1u<<i;
   if(p.stepCharmSteps)--p.stepCharmSteps;
   if(p.lureSteps)--p.lureSteps;
   if(p.xpSteps)--p.xpSteps;
   if(p.quietMistSteps)--p.quietMistSteps;
  }
  total.events|=r.events;if(r.message[0])std::snprintf(total.message,sizeof(total.message),"%s",r.message);raw-=batch;
 }
 sealState(s);return total;
}
}
