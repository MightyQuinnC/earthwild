#include "../runtime/discovery_hints.hpp"
#include "../runtime/home_supplies.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;using namespace hw;
int main(){auto s=createGame(17,720);PlatformProfile p{};const auto original=s;
 assert(claimDiscovery(p,s,0)==0);s.world.guardianDefeated[0]=1;assert(claimDiscovery(p,s,0)==0);s.wallMinute+=1440;assert(claimDiscovery(p,s,0)==1);s.world.guardianDefeated[1]=1;s.wallMinute+=1440;assert(claimDiscovery(p,s,0)==2);s.world.guardianDefeated[2]=1;s.wallMinute+=1440;assert(claimDiscovery(p,s,0)==3);
 for(unsigned n=0;n<4;++n){const auto*text=discoveryHint(n).text;assert(!std::strstr(text,"Gondwanaland")&&!std::strstr(text,"breed")&&!std::strstr(text,"catch"));}
 assert(!std::memcmp(original.monsters,s.monsters,sizeof(s.monsters)));std::vector<std::uint8_t> bytes;assert(encodePlatformProfile(p,bytes));PlatformProfile copy{};assert(decodePlatformProfile(bytes.data(),bytes.size(),copy)&&copy.dailyHints[0]==3);
 auto food=original;learnHomeRecipe(p,2);learnHomeRecipe(p,3);food.inventory.treats[0]=6;food.inventory.dust=10;food.inventory.wood=10;sealState(food);assert(cookHome(food,p,2)&&food.inventory.treats[1]==2);assert(cookHome(food,p,3)&&food.inventory.treats[1]==0&&food.inventory.treats[2]==1&&food.inventory.dust==4&&food.inventory.wood==5);assert(validateState(food));assert(!std::memcmp(food.monsters,original.monsters,sizeof(food.monsters))&&!std::memcmp(food.lineage,original.lineage,sizeof(food.lineage)));
 auto missing=food;const auto before=missing;assert(!cookHome(missing,p,3)&&!std::memcmp(&before,&missing,sizeof(before)));
 PlatformProfile trader{};auto traveler=original;auto hint=claimDiscovery(trader,traveler,5);assert(hint>=20&&hint<24&&!homeRecipeKnown(trader,2));assert(claimDiscovery(trader,traveler,5)==hint);traveler.wallMinute+=1440;claimDiscovery(trader,traveler,5);assert(!homeRecipeKnown(trader,2)&&!homeRecipeKnown(trader,3));
 for(unsigned t=0;t<3;++t){const auto*clue=guardianFoodClue(t);assert(std::strstr(clue,t==0?"Glazed Meat":"Star Roast")&&!std::strstr(clue,"recruit")&&!std::strstr(clue,"guarantee"));}
 puts("PASS Pip progression directions and daily lock, no plot/breeding/capture spoilers, profile compatibility; cooked Glazed Meat to Star Roast, exact ingredients, insufficient-resource atomicity and unchanged monsters/lineage; guardian food clues");}
