#include "../runtime/item_catalog.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hw;using namespace hearthwild;
int main(){auto s=createGame(17,720);s.settings.setupComplete=1;PlatformProfile p{};p.catalogItems[12]=2;p.catalogItems[13]=1;p.catalogItems[14]=1;assert(catalogUse(s,p,12)&&p.lureSteps==1200&&catalogEncounterRate(p,s)==200);assert(catalogUse(s,p,13)&&p.xpSteps==1200&&catalogBoostActive(p,s,2));auto b=s;auto q=p;assert(advanceTime(s,721,60));assert(p.lureSteps==1200&&p.xpSteps==1200);s=b;
 assert(catalogAddSteps(s,p,1200,nullptr,true));for(unsigned i=0;i<1200;++i)assert(catalogAddSteps(b,q,1,nullptr,true));assert(!p.lureSteps&&!p.xpSteps&&!std::memcmp(&s,&b,sizeof(s)));std::vector<unsigned char>x,y;assert(encodePlatformProfile(p,x)&&encodePlatformProfile(q,y)&&x==y);assert(!catalogBoostActive(p,s,2)&&catalogEncounterRate(p,s)==100);
 // Persistence and migration use the existing 280-byte paired sidecar.
 assert(catalogUse(s,p,12));p.xpSteps=517;assert(encodePlatformProfile(p,x)&&x.size()==280);PlatformProfile loaded{};assert(decodePlatformProfile(x.data(),x.size(),loaded)&&loaded.lureSteps==1200&&loaded.xpSteps==517&&loaded.catalogItems[14]==1);x[271]^=1;assert(!decodePlatformProfile(x.data(),x.size(),loaded));
 auto& m=s.monsters[0];m.hp=1;m.mp=0;m.hunger=m.playNeed=90;m.cleanliness=5;m.awakeHungerMinutes=m.awakePlayMinutes=0x8000;auto love=m.bond;sealState(s);assert(catalogUse(s,p,14,0));auto care=careMeters(m);assert(m.hp==stats(m).hp&&m.mp==stats(m).mp&&care.hunger==100&&care.play==100&&care.talking==100&&care.walking==100&&care.bath==100&&m.bond==love&&validateState(s));p.catalogItems[14]=1;auto before=s;assert(!catalogUse(s,p,14,0)&&p.catalogItems[14]==1&&!std::memcmp(&s,&before,sizeof(s)));m.hp=0;sealState(s);assert(!catalogUse(s,p,14,0)&&p.catalogItems[14]==1);
 // Trail Charm gives 2 credited steps but spends only one physical boost step.
 auto doubled=createGame(42,720);PlatformProfile dp{};dp.boostUntil[0]=3600;dp.lureSteps=1200;assert(catalogAddSteps(doubled,dp,1,nullptr,true)&&dp.lureSteps==1199&&doubled.totalSteps==2);
 puts("PASS 1200 physical-step boosts, no idle expiry, batched/single parity, exact final step, paired-profile persistence/CRC, full living-party care recovery, unchanged affection and atomic no-target/KO rejection");}
