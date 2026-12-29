#pragma once
#include "platform_clock.hpp"
#include <cstdio>
namespace hw {
inline const char* bondGiftName(unsigned tier){static const char* names[]={"No gift","Bond Gift","Fine Bond Gift","Rare Bond Gift","Mythic Bond Gift"};return names[tier<=4?tier:0];}
inline unsigned bondGiftCount(const hearthwild::State& s,const PlatformProfile& p,unsigned tier){return tier==1?s.inventory.gifts:tier>=2&&tier<=4?p.rareBondGifts[tier-2]:0;}
inline hearthwild::ShopOffer bondGiftOffer(const hearthwild::State& s,unsigned tier){
 using namespace hearthwild;
 if(tier==1)return shopOffer(s,ShopItem::Gift);
 const bool shop=shopOffer(s,ShopItem::Food).available;
 const unsigned prices[]={0,15,120,600,2400};bool available=false;
 if(shop&&tier==2)available=s.event.type==EncounterType::Merchant?s.world.guardianDefeated[0]:(currentTown(s)>=1);
 if(shop&&tier==3)available=s.event.type==EncounterType::Merchant&&s.world.guardianDefeated[2];
 if(shop&&tier==4)available=s.event.type==EncounterType::Merchant&&s.world.guardianDefeated[0]&&s.world.guardianDefeated[1]&&s.world.guardianDefeated[2]&&s.event.id%20==0;
 return {bondGiftName(tier),static_cast<std::uint16_t>(tier<=4?prices[tier]:0),available};
}
inline hearthwild::Result buyBondGift(hearthwild::State& s,PlatformProfile& p,unsigned tier,unsigned quantity){
 using namespace hearthwild;Result r{};const auto offer=bondGiftOffer(s,tier);
 if(tier<2||tier>4||!quantity||quantity>60000){r.error=Error::Invalid;std::snprintf(r.message,sizeof(r.message),"Choose a valid quantity.");return r;}
 if(!offer.available){r.error=Error::Locked;std::snprintf(r.message,sizeof(r.message),"This shop does not stock that rarity.");return r;}
 auto& stock=p.rareBondGifts[tier-2];if(quantity>60000u-stock){r.error=Error::Capacity;std::snprintf(r.message,sizeof(r.message),"Your bag cannot hold that many gifts.");return r;}
 if(std::uint64_t(offer.price)*quantity>s.inventory.gold){r.error=Error::NotEnoughGold;std::snprintf(r.message,sizeof(r.message),"Not enough gold.");return r;}
 stock+=quantity;s.inventory.gold-=offer.price*quantity;r.events=Changed;std::snprintf(r.message,sizeof(r.message),"Bought %u %s.",quantity,offer.name);sealState(s);return r;
}
inline hearthwild::Result breedWithGift(hearthwild::State& s,PlatformProfile& p,std::uint8_t a,std::uint8_t b,const hearthwild::Inheritance& choices,const hearthwild::FamilyArchive* archive){
 using namespace hearthwild;
 if(choices.giftTier>4||(choices.giftTier&& !bondGiftCount(s,p,choices.giftTier))){Result r{};r.error=Error::NeedItem;std::snprintf(r.message,sizeof(r.message),"That Bond Gift is unavailable. Choose another or no gift.");return r;}
 auto r=breed(s,a,b,choices,archive);
 if(r&&(r.events&Born)&&choices.giftTier>=2)--p.rareBondGifts[choices.giftTier-2];
 return r;
}
}
