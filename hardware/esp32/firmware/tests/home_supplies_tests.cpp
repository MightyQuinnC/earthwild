#include "../runtime/home_supplies.hpp"
#include "../runtime/opening_story.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hw;using namespace hearthwild;
int main(){
 auto s=createGame(17,720);PlatformProfile p{};learnHomeRecipe(p,2);learnHomeRecipe(p,3);for(unsigned i=0;i<12;++i)*homeItem(s,i)=10+i;sealState(s);assert(validateState(s));const auto before=s;const auto originalProfile=p;
 for(unsigned i=0;i<12;++i){const auto owned=homeItemCount(s,i);assert(transferHome(s,p,i,3,true));assert(homeItemCount(s,i)+p.chestItems[i]==owned);assert(transferHome(s,p,i,3,false));}
 assert(!std::memcmp(&before,&s,sizeof(s))&&!std::memcmp(&p,&originalProfile,sizeof(p)));
 assert(transferHome(s,p,0,5,true));std::vector<std::uint8_t> encoded;assert(encodePlatformProfile(p,encoded));PlatformProfile loaded{};assert(decodePlatformProfile(encoded.data(),encoded.size(),loaded)&&loaded.chestItems[0]==5);assert(transferHome(s,loaded,0,5,false));assert(!std::memcmp(&before,&s,sizeof(s)));
 auto unchanged=s;auto savedProfile=p;assert(!transferHome(s,p,0,60000,true));assert(!std::memcmp(&unchanged,&s,sizeof(s))&&!std::memcmp(&p,&savedProfile,sizeof(p)));
 p.chestItems[0]=60000;savedProfile=p;assert(!transferHome(s,p,0,1,true)&&!std::memcmp(&s,&unchanged,sizeof(s))&&!std::memcmp(&p,&savedProfile,sizeof(p)));
 auto meals=s;const auto recipe0=cookHome(meals,p,0);assert(recipe0&&validateState(meals));assert(meals.inventory.food==s.inventory.food+3&&meals.inventory.treats[0]==s.inventory.treats[0]-1&&meals.inventory.wood==s.inventory.wood-1);assert(!std::memcmp(meals.monsters,s.monsters,sizeof(s.monsters))&&!std::memcmp(meals.lineage,s.lineage,sizeof(s.lineage))&&meals.inventory.gold==s.inventory.gold&&meals.totalSteps==s.totalSteps);
 auto bread=s;assert(cookHome(bread,p,1)&&bread.inventory.food==s.inventory.food+1);auto treats=s;assert(cookHome(treats,p,2)&&treats.inventory.treats[1]==s.inventory.treats[1]+1&&treats.inventory.dust==s.inventory.dust-2);
 // Recovery recipes are discovered, consume exact materials and preserve intro choices.
 auto medical=s;PlatformProfile medProfile{};beginOpening(medProfile);const auto storyBits=medProfile.learnedHints&(0xfffull<<52);
 for(unsigned recipe=4;recipe<kHomeRecipeCount;++recipe){const auto locked=medical;assert(!cookHome(medical,medProfile,recipe)&&!std::memcmp(&medical,&locked,sizeof(medical)));learnHomeRecipe(medProfile,recipe);const auto beforeMed=medical;assert(cookHome(medical,medProfile,recipe));const auto& def=homeRecipes[recipe];assert(homeItemCount(medical,def.output)==homeItemCount(beforeMed,def.output)+1);for(unsigned n=0;n<3;++n)assert(homeItemCount(medical,def.item[n])==homeItemCount(beforeMed,def.item[n])-def.amount[n]);assert(validateState(medical));}
 assert((medProfile.learnedHints&(0xfffull<<52))==storyBits);assert(encodePlatformProfile(medProfile,encoded));PlatformProfile medReload{};assert(decodePlatformProfile(encoded.data(),encoded.size(),medReload));for(unsigned recipe=4;recipe<kHomeRecipeCount;++recipe)assert(homeRecipeKnown(medReload,recipe));assert(!std::memcmp(medical.monsters,s.monsters,sizeof(s.monsters)));
 auto missing=s;missing.inventory.wood=0;sealState(missing);const auto noWood=missing;assert(!cookHome(missing,p,0)&&!std::memcmp(&missing,&noWood,sizeof(missing)));
 auto full=s;full.inventory.food=60000;sealState(full);const auto fullBefore=full;assert(!cookHome(full,p,0)&&!std::memcmp(&full,&fullBefore,sizeof(full)));
 auto away=s;away.world.x=5;sealState(away);const auto awayBefore=away;assert(!cookHome(away,p,0)&&!transferHome(away,p,0,1,true)&&!std::memcmp(&away,&awayBefore,sizeof(away)));
 auto damaged=encoded;damaged[161]^=1;assert(!decodePlatformProfile(damaged.data(),damaged.size(),loaded));
 // A pre-chest v3 profile remains readable and initializes storage empty.
 p={};assert(encodePlatformProfile(p,encoded));encoded[4]=3;unsigned crc=0xffffffffu;for(unsigned i=0;i<188;++i){crc^=encoded[i];for(unsigned j=0;j<8;++j)crc=(crc>>1)^(0xedb88320u&-(crc&1));}crc=~crc;for(unsigned i=0;i<4;++i)encoded[188+i]=crc>>(8*i);assert(decodePlatformProfile(encoded.data(),encoded.size(),loaded));for(auto count:loaded.chestItems)assert(!count);
 puts("PASS persisted chest round trip/conservation, profile v3 compatibility, CRC, capacity and failure atomicity; recipes consume exact resources without changing money, XP, monsters or lineage");
}
