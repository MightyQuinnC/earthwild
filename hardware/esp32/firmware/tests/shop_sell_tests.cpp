#include "../runtime/item_catalog.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
int main(){
 State base=createGame(17,720);base.world.x=4;base.world.y=1;base.world.inTown=1;base.world.guardianDefeated[0]=1;base.world.townDiscovered[0]=1;base.world.visited[13]=base.world.revealed[13]=1;base.inventory.gold=100000;sealState(base);
 assert(validateState(base));hw::PlatformProfile profile{};
 for(unsigned item=0;item<15+hw::kCatalogItems;++item){auto s=base;auto p=profile;
  if(item==11){s.event={EncounterType::Merchant,s.nextBattleId++,0};sealState(s);assert(act(s,{ActionKind::BuyRevival,0,2}));}else *hw::shopSellStock(s,p,item)=2;
  const auto old=s.inventory.gold;assert(hw::shopSell(s,p,item,2));assert(!*hw::shopSellStock(s,p,item));assert(s.inventory.gold==old+2*hw::shopSellPrice(item));if(!validateState(s))std::fprintf(stderr,"invalid sale fixture item%u\n",item);assert(validateState(s));
  const auto saved=s;const auto pp=p;assert(!hw::shopSell(s,p,item,1));assert(!std::memcmp(&s,&saved,sizeof s)&&!std::memcmp(&p,&pp,sizeof p));
 }
 auto s=base;auto p=profile;for(unsigned item:{30u,100u,200u,65535u}){auto before=s;assert(!hw::shopSell(s,p,item,1));assert(!std::memcmp(&s,&before,sizeof s));}
 s.inventory.food=3;s.inventory.gold=UINT32_MAX-1;auto before=s;assert(!hw::shopSell(s,p,0,1));assert(!std::memcmp(&s,&before,sizeof s));s=base;s.inventory.food=3;s.world.inTown=0;before=s;assert(!hw::shopSell(s,p,0,1));assert(!std::memcmp(&s,&before,sizeof s));
 s.event.type=EncounterType::Merchant;assert(hw::shopSell(s,p,0,1));assert(s.inventory.food==2);
 puts("PASS resale all30 supply IDs, quantities, no mutation on rejected sales, overflow, outside-shop rejection, merchant, Story-ID rejection and save validation");
}
