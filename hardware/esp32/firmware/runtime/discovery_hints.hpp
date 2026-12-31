#pragma once
#include "platform_clock.hpp"
#include "hearthwild.hpp"
#include "home_supplies.hpp"
namespace hw {
inline bool isBreedingHint(unsigned id){return id==19||(id>=24&&id<47&&id!=28);}
struct DiscoveryHint { const char* speaker; const char* text; };
inline DiscoveryHint discoveryHint(unsigned id) {
 static const DiscoveryHint hints[]={
 {"Pip the keeper","I have heard of something along the road north of Hearth. Try setting North on your map."},
 {"Pip the keeper","Someone heard a bell east of here. Those rocky paths need Climb. Wild Abacrab roam the southern shore; their claws know the way."},
 {"Pip the keeper","Two town lights are shining again. I have heard curious things about the trail southwest of Hearth."},
 {"Pip the keeper","You have been farther than I have! Keep an ear out near the mountains and the water. Who knows what comes next?"},
 {"Pip the keeper","Try asking: Are you hungry? Your companion answers in its own voice."},
 {"Pip the keeper","Ask: Want to play? Even a grumpy conversation is time spent together."},
 {"Pip the keeper","A full belly does not mean your companion wants another meal."},
 {"Pip the keeper","Try: Want to go on a walk? Watch its face as well as listening."},
 {"Fern the ranger","Spriggle favors morning fields and rocky heights. Mossmellow prefers the forest; nearby habitats have different companions."},
 {"Fern the ranger","Look for Wickwyrm by day on dry trails. In the mountains, night brings Bytebat and dark-furred Coalcoat."},
 {"Fern the ranger","Socktopus swims near the southern shore and knows Surf. Abacrab is rarer, but you can find one there at any hour; its claws know Climb."},
 {"Fern the ranger","Our arena is beyond Lanternford's passage. Pay an entry fee, win three bouts without items, and unlock harder cups. First victories earn rare prizes."},
 {"Mara the innkeeper","Ten gold buys a ten-minute inn stay: full HP, MP and recovery from knockouts."},
 {"Mara the innkeeper","A campsite or inn is a better bed than the cold roadside."},
 {"Mara the innkeeper","Ordinary medicine cannot wake a knocked-out companion. Bring revival supplies."},
 {"Mara the innkeeper","Inn recovery leaves care and affection alone. Food, play and attention still matter."},
 {"Neri the inventor","The Copperbell approach needs Climb. Catch an Abacrab on the southern shore, add it to your party and choose Ride. No breeding or Link is needed."},
 {"Neri the inventor","A telepathic monster might help two distant voices find each other."},
 {"Neri the inventor","A flying machine needs more than wings of metal. A dragon may know what is missing."},
 {"Neri the inventor","A spell can be useful outside a fight. Keep unusual talents in the family."},
 {"Tobin the trader","Treats spend a battle turn. Better food helps recruitment, but willingness still matters."},
 {"Tobin the trader","More treats help less each time. A strong team can also impress a wild monster."},
 {"Tobin the trader","Reveal 15% of the map to earn the Glazed Meat cookbook page."},
 {"Tobin the trader","The Star Roast cookbook page rewards explorers who reveal 30% of the map."},
 {"Iona the breeder","Only unrelated adult males and females can become parents."},
 {"Iona the breeder","Time together builds Team Bond. Any companions can become friends."},
 {"Iona the breeder","Breeding strengthens the next generation. Even a humble family can become formidable."},
 {"Iona the breeder","A gold star marks perfect potential. Closely bonded parents improve those rare odds."},
 {"Orrin the keeper","Socktopus and Abacrab know Surf. Both can be caught on the shore without crossing water first. Keep your carrier awake and healthy."},
 {"Orrin the keeper","A bonded teammate may cheer a friend during battle."},
 {"Orrin the keeper","Separate companions slowly drift apart. Hibernation preserves their bonds."},
 {"Orrin the keeper","A monster learns three natural spells and can inherit up to three more."},
};
 if(id<32)return hints[id];
 if(id<47)return {"Wandering breeder",hearthwild::kRecipes[id-32].hint};
 return {"Traveler","The trail keeps its secrets."};
}
// Selection is derived from the local day and saved clock nonce, never the
// combat RNG. Returning to the same NPC cannot reroll a daily clue.
inline unsigned claimDiscovery(PlatformProfile& p,hearthwild::State& s,unsigned source,unsigned detail=0) {
 unsigned id=0;
 // Essential regional lessons are authored knowledge from this NPC, alongside its daily line.
 if(source==2)p.learnedHints|=1ull<<11;
 if(source==4)p.learnedHints|=1ull<<16;
 if(source==7)p.learnedHints|=1ull<<28;
 if(source<8){
  const auto day=static_cast<std::uint16_t>((s.wallMinute/1440)%65534+1);
  if(p.hintDays[source]==day){
   const unsigned saved=p.dailyHints[source];
   return saved;
  }
  const unsigned seed=static_cast<unsigned>(p.clockNonce)^(day*2654435761u)^(source*2246822519u);
  if(source==0){
   id=!s.world.guardianDefeated[0]?0:!s.world.guardianDefeated[1]?1:!s.world.guardianDefeated[2]?2:3;
   p.hintDays[0]=day;p.dailyHints[0]=id;p.learnedHints|=1ull<<id;return id;
  }
  const unsigned pool=4,base=source*4;
  id=base+(seed%pool);
  // Other NPCs keep their own daily knowledge pools.
  for(unsigned i=0;i<pool;++i){const unsigned pick=base+(seed+i)%pool;if(!(p.learnedHints&(1ull<<pick))){id=pick;break;}}
  p.hintDays[source]=day;p.dailyHints[source]=id;
 }else id=24+detail%4;
 p.learnedHints|=1ull<<id;
 return id;
}
}
