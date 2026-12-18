#include "../runtime/discovery_hints.hpp"
#include "../runtime/town_dialogue.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hw;
int main(){
 auto s=hearthwild::createGame(17,720);const auto old=s;
 PlatformProfile p{};p.clockNonce=42;
 const auto first=claimDiscovery(p,s,0);assert(first<8);
 for(unsigned n=0;n<100;++n)assert(claimDiscovery(p,s,0)==first);
 assert(claimDiscovery(p,s,2)>=8&&claimDiscovery(p,s,2)<12);
 std::vector<std::uint8_t> encoded;assert(encodePlatformProfile(p,encoded));
 PlatformProfile loaded{};assert(decodePlatformProfile(encoded.data(),encoded.size(),loaded));
 assert(loaded.learnedHints==p.learnedHints&&claimDiscovery(loaded,s,0)==first);
 s.wallMinute+=1440;assert(claimDiscovery(loaded,s,0)==first);
 for(unsigned i=0;i<hearthwild::kRecipeCount;++i)assert(claimDiscovery(loaded,s,8,i)==24+i%4);
 assert(!std::memcmp(&old.monsters,&s.monsters,sizeof(s.monsters)));
 // Each resident has a distinct arc reacting to the existing town milestones.
 for(unsigned source=2;source<=7;++source){const unsigned town=source<=3?0:source<=5?1:2;auto story=s;story.world.guardianDefeated[town]=story.world.townRestored[town]=0;const auto* before=townConversation(story,source);story.world.guardianDefeated[town]=1;const auto* listening=townConversation(story,source);story.world.townRestored[town]=1;const auto* restored=townConversation(story,source);assert(std::strcmp(before,listening)&&std::strcmp(listening,restored));}
 // Old profile encoding has an all-zero reserved extension and remains readable.
 PlatformProfile legacy{};assert(encodePlatformProfile(legacy,encoded));
 encoded[4]=1;
 std::uint32_t crc=0xffffffffu;for(unsigned i=0;i<188;++i){crc^=encoded[i];for(unsigned j=0;j<8;++j)crc=(crc>>1)^(0xedb88320u&-(crc&1));}crc=~crc;
 for(unsigned i=0;i<4;++i)encoded[188+i]=crc>>(8*i);
 assert(decodePlatformProfile(encoded.data(),encoded.size(),loaded));assert(!loaded.learnedHints);
 puts("PASS daily NPC ownership, no rerolls, restart persistence, new-day hints, encounter recipes, legacy profiles and monsters preserved");
}
