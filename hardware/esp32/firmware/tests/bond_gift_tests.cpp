#include "../runtime/breeding_gifts.hpp"
#include "../runtime/hearth_residents.hpp"
#include "../ui/care_tween.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
int main(){
 auto s=createGame(17,720);hw::PlatformProfile p{};std::vector<std::uint8_t> bytes;
 assert(hw::encodePlatformProfile(p,bytes)&&bytes.size()==192);hw::PlatformProfile restored{};assert(hw::decodePlatformProfile(bytes.data(),bytes.size(),restored));
 p.rareBondGifts[0]=7;p.rareBondGifts[1]=60000;p.rareBondGifts[2]=1;
 assert(hw::encodePlatformProfile(p,bytes)&&bytes.size()==200);assert(hw::decodePlatformProfile(bytes.data(),bytes.size(),restored));assert(!std::memcmp(p.rareBondGifts,restored.rareBondGifts,sizeof(p.rareBondGifts)));
 for(unsigned i=0;i<bytes.size();++i){auto broken=bytes;broken[i]^=1;assert(!hw::decodePlatformProfile(broken.data(),broken.size(),restored));}assert(!hw::decodePlatformProfile(bytes.data(),199,restored));
 const auto original=s;assert(act(s,{ActionKind::CourtshipGift,0,0}).error==Error::Locked);assert(!std::memcmp(&s,&original,sizeof(s)));
 auto a=s.monsters[0],b=a;for(unsigned tier=1;tier<=4;++tier){assert(bondGiftBonus(tier)>bondGiftBonus(tier-1));assert(perfectBreedChance(a,b,100,tier)<10000);}assert(perfectBreedChance(a,b,0,0,true)>perfectBreedChance(a,b,0));
 for(unsigned x=0;x<=4;++x)for(unsigned y=0;y<=4;++y)assert(perfectBreedChance(a,b,0,x,true,y)==perfectBreedChance(b,a,0,y,true,x));
 a.bond=b.bond=0;const auto base=perfectBreedChance(a,b,0);a.bond=100;assert(perfectBreedChance(a,b,0)==base+100);b.bond=100;assert(perfectBreedChance(a,b,0)==base+200);assert(perfectBreedChance(a,b,100)==base+250);assert(perfectBreedChance(a,b,100,4)<10000);assert(perfectBreedChance(a,b,0,4,true,4)<10000);
 for(unsigned id=0;id<6;++id)assert(!hw::hearthResidentPresent(s,id));for(unsigned town=0;town<3;++town){s.world.guardianDefeated[town]=1;a.bond=b.bond=0;const auto base=perfectBreedChance(a,b,0);a.bond=100;assert(perfectBreedChance(a,b,0)==base+100);b.bond=100;assert(perfectBreedChance(a,b,0)==base+200);assert(perfectBreedChance(a,b,100)==base+250);assert(perfectBreedChance(a,b,100,4)<10000);assert(perfectBreedChance(a,b,0,4,true,4)<10000);
 for(unsigned id=0;id<6;++id)assert(hw::hearthResidentPresent(s,id)==(id/2<=town));}
 hw::CareTween tween;tween.begin(1,0xfffffff0u,3200,{40000,30000,60000,50000},{75000,65000,63000,70000});unsigned prior=40000;for(unsigned ms=0;ms<=3200;ms+=50){auto value=tween.sample(0xfffffff0u+ms);assert(value[0]>=prior&&value[0]<=75000);prior=value[0];}assert(prior==75000&&!tween.moving(0xfffffff0u+3200));
 static_assert(sizeof(State)==13888&&sizeof(Monster)==128,"save ABI");puts("PASS rare gift profile migration/CRC/torn data, breeding-only gift use, increasing non-guaranteed symmetric Link odds, progressive Hearth residents and monotonic wrap-safe care tween; save ABI unchanged");
}
