#pragma once
#include "platform_clock.hpp"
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
 {"Trail Charm","2x steps for 1 hour. Refresh, not stack.",2,4,75},
 {"Wildcall","2x encounters for 1 hour. Replaces Quiet Mist.",2,4,60},
 {"Scholar Tea","2x walking and battle XP for 1 hour.",3,4,190},
 {"Quiet Mist","Half encounters for 1 hour. Replaces Wildcall.",2,4,60},
 {"Trail Lure","2x encounters for 1,200 walking steps. Refresh, not stack.",2,4,120},
 {"Scholar Biscuit","2x walking and battle XP for 1,200 walking steps.",3,4,250},
 {"Companion Feast","Fills HP, MP, Food, Play, Talk, Walk and Bath. Living party only; affection stays earned.",4,1,1200}
};
inline constexpr unsigned kCatalogItems=sizeof(catalogItems)/sizeof(*catalogItems);
inline bool catalogBoostActive(const PlatformProfile& p,const hearthwild::State& s,unsigned boost){return boost<4&&(p.boostUntil[boost]>s.elapsedSecond||(boost==1&&p.lureSteps)||(boost==2&&p.xpSteps));}
inline unsigned catalogBoostSeconds(const PlatformProfile& p,const hearthwild::State& s,unsigned boost){return boost<4&&p.boostUntil[boost]>s.elapsedSecond?unsigned(std::min<std::uint64_t>(3600,p.boostUntil[boost]-s.elapsedSecond)):0;}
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
 if(item==12||item==13){if(item==12){p.lureSteps=1200;p.boostUntil[1]=p.boostUntil[3]=0;}else{p.xpSteps=1200;p.boostUntil[2]=0;}--p.catalogItems[item];auto r=catalogError(Error::None,"Boost active for 1,200 walking steps.");r.events=Changed;sealState(s);return r;}
 if(item>=8&&item<12){if(item==9||item==11)p.lureSteps=0;if(item==10)p.xpSteps=0;const unsigned boost=item==8?0:item==9?1:item==10?2:3;if(item==9)p.boostUntil[3]=0;if(item==11)p.boostUntil[1]=0;p.boostUntil[boost]=s.elapsedSecond+3600;--p.catalogItems[item];auto r=catalogError(Error::None,"Boost active for 1 hour.");r.events=Changed;sealState(s);return r;}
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
 if((walking||victory)&&catalogBoostActive(p,after,2))for(unsigned i=0;i<after.monsterCount;++i){auto& next=after.monsters[i];if(next.level>=100)continue;const Monster* old=nullptr;for(unsigned j=0;j<before.monsterCount;++j)if(before.monsters[j].id==next.id){old=&before.monsters[j];break;}if(!old||next.level<old->level)continue;std::uint64_t earned=next.xp;for(unsigned lv=old->level;lv<next.level;++lv)earned+=20+10*lv;if(earned>old->xp)grantBonusExperience(next,std::min<std::uint64_t>(60000,earned-old->xp),r);}
 if(victory)p.itemAwardBattle=after.battle.id;
 const unsigned prizes=(arenaClearedMask(after)&~arenaClearedMask(before))&~p.arenaExtras;
 for(unsigned cup=0;cup<3;++cup)if(prizes&(1u<<cup)){catalogAdd(p,cup==0?2:cup==1?4:7);p.arenaExtras|=1u<<cup;r.events|=Changed|Found;durable=true;}
 if(walking){const auto start=std::max(before.totalSteps,p.itemAwardSteps);p.itemAwardSteps=after.totalSteps;if(!after.world.inTown&&!after.world.camp){const auto land=trailLand(after.world.x,after.world.y);const auto first=start/1200+1,last=after.totalSteps/1200;for(auto milestone=first;milestone<=last;++milestone){const unsigned roll=catalogHash(milestone^after.gameUuid.low^(std::uint64_t(after.world.x+after.world.y*9)<<40))%10000;const int item=catalogWalkingLoot(land,roll);if(item>=0&&catalogAdd(p,item)){r.events|=Changed|Found;durable=true;}}}}
 if(durable||(r.events&Changed)){sealState(after);}
 return durable;
}
}

namespace hw {
// Physical accepted steps spend the new boosts, independently of Trail Charm's
// credited-step multiplier. Per-step progress gives exact expiry and batch parity.
inline hearthwild::Result catalogAddSteps(hearthwild::State& s,PlatformProfile& p,unsigned raw,const hearthwild::FamilyArchive* archive=nullptr,bool paused=false){
 using namespace hearthwild;
 if(!p.lureSteps&&!p.xpSteps)return addSteps(s,catalogStepCredit(p,s,raw),archive,paused,catalogEncounterRate(p,s));
 if(raw>2000000u)return catalogError(Error::Invalid,"Too many steps in one batch.");
 if(!raw)return {};
 std::unique_ptr<State> before(new(std::nothrow) State);if(!before)return catalogError(Error::Capacity,"Not enough memory for walking. Steps remain queued.");Result total{};
 while(raw){*before=s;const bool counted=p.lureSteps||p.xpSteps;const unsigned batch=counted?1:raw;
  auto r=addSteps(s,catalogStepCredit(p,s,batch),archive,paused,catalogEncounterRate(p,s));if(!r)return r;
  applyCatalogProgress(*before,s,p,r);
  if(s.totalSteps>before->totalSteps&&counted){if(p.lureSteps)--p.lureSteps;if(p.xpSteps)--p.xpSteps;}
  total.events|=r.events;if(r.message[0])std::snprintf(total.message,sizeof(total.message),"%s",r.message);raw-=batch;
 }
 sealState(s);return total;
}
}
