#pragma once
#include "platform_clock.hpp"
#include <algorithm>
#include <cstdio>
namespace hw {
struct HomeRecipe {const char* name;unsigned item[3],amount[3],output,quantity;};
inline const HomeRecipe homeRecipes[]={
 {"Trail stew",{1,8,0},{1,1,0},0,3},
 {"Travel rations",{0,8,0},{1,1,0},0,2},
 {"Glazed Meat",{1,10,8},{2,2,2},2,1},
 {"Star Roast",{2,10,8},{2,4,3},3,1},
 {"Herb",{0,10,8},{2,1,1},4,1},
 {"Ether",{10,0,8},{3,1,1},5,1},
 {"Revival seed",{10,0,9},{4,2,2},11,1}
};
inline constexpr unsigned kHomeRecipeCount=sizeof(homeRecipes)/sizeof(homeRecipes[0]);
// Bits 52-55 belong to intro choices; do not overlap them with new recipes.
inline constexpr unsigned homeRecipeBits[]={0,0,50,51,46,47,48};
static_assert(hearthwild::kRecipeCount<=15,"Breeding hints must not overlap recovery recipe flags");
inline bool homeRecipeKnown(const PlatformProfile& p,unsigned recipe){return recipe<2||(recipe<kHomeRecipeCount&&(p.learnedHints&(1ull<<homeRecipeBits[recipe])));}
inline void learnHomeRecipe(PlatformProfile& p,unsigned recipe){if(recipe>=2&&recipe<kHomeRecipeCount)p.learnedHints|=1ull<<homeRecipeBits[recipe];}
// Retained for source compatibility: random events no longer award cookbook pages.
inline int claimTrailRecipe(PlatformProfile&,const hearthwild::WorldEvent&){return -1;}
inline constexpr unsigned homeRecipeMapPercent[]={0,0,15,30,45,60,75};
inline constexpr unsigned breedingDexOrder[]={10,11,12,0,2,3,4,5,6,1,7,8,9,13,14};
inline unsigned revealedMapSpaces(const hearthwild::State& s){unsigned n=0;const auto& original=s.chapter.region?s.chapter.worlds[0]:s.world;for(auto v:original.revealed)n+=v!=0;return n;}
inline unsigned revealedMapPercent(const hearthwild::State& s){return revealedMapSpaces(s)*100/sizeof(s.world.revealed);}
// Catalog records species ever collected, including those later retired/bred.
inline unsigned completedDexEntries(const hearthwild::State& s){unsigned n=0;for(unsigned i=0;i<22;++i)n+=s.catalog[i]!=0;return n;}
inline constexpr unsigned breedingHintBit(unsigned recipe){return recipe==14?49:32+recipe;}
inline unsigned breedingDexRequired(unsigned recipe){if(recipe==14)return 20;for(unsigned i=0;i<hearthwild::kRecipeCount;++i)if(breedingDexOrder[i]==recipe)return i+2;return 0;}
inline bool grantDiscoveryMilestones(hearthwild::State& s,PlatformProfile& p){
 const auto before=p.learnedHints;const auto old=s.knownRecipeHints;
 for(unsigned i=2;i<kHomeRecipeCount;++i)if(revealedMapSpaces(s)*100>=homeRecipeMapPercent[i]*sizeof(s.world.revealed))learnHomeRecipe(p,i);
 for(unsigned i=0;i<hearthwild::kRecipeCount;++i){
  if(completedDexEntries(s)>=breedingDexRequired(i)||(s.knownRecipeHints&(1u<<i))||(p.learnedHints&(1ull<<breedingHintBit(i)))){
   s.knownRecipeHints|=1u<<i;p.learnedHints|=1ull<<breedingHintBit(i);
  }
 }
 const bool changed=before!=p.learnedHints||old!=s.knownRecipeHints;if(changed)hearthwild::sealState(s);return changed;
}
inline const char* homeItemNames[]={"Food","Meat","Glazed Meat","Star Roast","Herb","Ether","Wings","Gifts","Wood","Stone","Magic dust","Revival seeds"};
inline std::uint16_t* homeItem(hearthwild::State& s,unsigned i){
 auto& v=s.inventory;switch(i){case 0:return &v.food;case 1:return &v.treats[0];case 2:return &v.treats[1];case 3:return &v.treats[2];case 4:return &v.medicine;case 5:return &v.ether;case 6:return &v.feathers;case 7:return &v.gifts;case 8:return &v.wood;case 9:return &v.stone;case 10:return &v.dust;case 11:return &v.revivals;default:return nullptr;}
}
inline unsigned homeItemCount(const hearthwild::State& s,unsigned i){const auto& v=s.inventory;const unsigned counts[]={v.food,v.treats[0],v.treats[1],v.treats[2],v.medicine,v.ether,v.feathers,v.gifts,v.wood,v.stone,v.dust,hearthwild::revivalCount(s)};return i<12?counts[i]:0;}
inline hearthwild::Result homeFailure(hearthwild::Error error,const char* text){hearthwild::Result r{};r.error=error;std::snprintf(r.message,sizeof(r.message),"%s",text);return r;}
inline bool homeSupplyAvailable(const hearthwild::State& s){return (hearthwild::atHome(s)||(s.world.inTown&&hearthwild::currentTown(s)>=0))&&s.battle.phase==hearthwild::BattlePhase::None&&s.event.type==hearthwild::EncounterType::None;}
inline hearthwild::Result cookHome(hearthwild::State& s,const PlatformProfile& profile,unsigned recipe){
 using namespace hearthwild;
 if(!homeSupplyAvailable(s))return homeFailure(Error::NeedHome,"Cook in your kitchen at home or at an inn.");
 if(recipe>=kHomeRecipeCount){return homeFailure(Error::Invalid,"Choose a recipe.");}
 if(!homeRecipeKnown(profile,recipe))return homeFailure(Error::Locked,"Find this recipe before cooking it.");
 const auto& r=homeRecipes[recipe];
 for(unsigned i=0;i<3;++i)if(r.amount[i]&&homeItemCount(s,r.item[i])<r.amount[i])return homeFailure(Error::NeedItem,"Bring the missing ingredients from your trips.");
 unsigned consumedOutput=0;for(unsigned i=0;i<3;++i)if(r.item[i]==r.output)consumedOutput+=r.amount[i];
 if(homeItemCount(s,r.output)-consumedOutput+r.quantity>60000)return homeFailure(Error::Capacity,"Your bag is full. Store some supplies first.");
 for(unsigned i=0;i<3;++i)if(r.amount[i])*homeItem(s,r.item[i])-=r.amount[i];
 *homeItem(s,r.output)+=r.quantity;sealState(s);Result out{};out.events=Changed|Found;std::snprintf(out.message,sizeof(out.message),"%s is ready! Made %u %s.",r.name,r.quantity,homeItemNames[r.output]);return out;
}
inline hearthwild::Result transferHome(hearthwild::State& s,PlatformProfile& p,unsigned item,unsigned quantity,bool deposit){
 using namespace hearthwild;
 if(!homeSupplyAvailable(s))return homeFailure(Error::NeedHome,"Visit storage at home or at a town inn.");
 if(item>=12||!quantity)return homeFailure(Error::Invalid,"Choose supplies and an amount.");
 const unsigned source=deposit?homeItemCount(s,item):p.chestItems[item],dest=deposit?p.chestItems[item]:homeItemCount(s,item);
 if(quantity>source)return homeFailure(Error::NeedItem,"There are not that many supplies here.");
 if(dest+quantity>60000)return homeFailure(Error::Capacity,"There is not enough space for that amount.");
 auto* bag=homeItem(s,item);if(deposit){*bag-=quantity;p.chestItems[item]+=quantity;}else{*bag+=quantity;p.chestItems[item]-=quantity;}
 sealState(s);Result out{};out.events=Changed;std::snprintf(out.message,sizeof(out.message),"%s %u %s.",deposit?"Stored":"Collected",quantity,homeItemNames[item]);return out;
}
}
