#pragma once
#include "platform_clock.hpp"
#include "hearthwild.hpp"
namespace hw {
struct DiscoveryHint { const char* speaker; const char* text; };
inline DiscoveryHint discoveryHint(unsigned id) {
 static const DiscoveryHint hints[]={
 {"Pip the keeper","Care builds trust. Fighting and walking earn experience."},
 {"Pip the keeper","Stay on the northern road toward Lanternford before braving the rocky east."},
 {"Pip the keeper","A baby grows young at level 10, then becomes an adult at level 20."},
 {"Pip the keeper","Gondwanaland may be closer whenever neighbors learn to trust each other."},
 {"Pip the keeper","Try asking: Are you hungry? Your companion answers in its own voice."},
 {"Pip the keeper","Ask: Want to play? Even a grumpy conversation is time spent together."},
 {"Pip the keeper","A full belly does not mean your companion wants another meal."},
 {"Pip the keeper","Try: Want to go on a walk? Watch its face as well as listening."},
 {"Fern the ranger","Spriggle prefers the morning. Return after sunrise to look for one."},
 {"Fern the ranger","Wickwyrm appears during the day. A habitat can change after sunset."},
 {"Fern the ranger","Socktopus comes out at night. Abacrab is less particular about the hour."},
 {"Fern the ranger","Rough ground away from the road hides more dangerous encounters."},
 {"Mara the innkeeper","Six hours of sleep fully restores health and magic. Breakfast is separate."},
 {"Mara the innkeeper","A campsite or inn is a better bed than the cold roadside."},
 {"Mara the innkeeper","Ordinary medicine cannot wake a knocked-out companion. Bring revival supplies."},
 {"Mara the innkeeper","Your companions need play and attention even after a good night of sleep."},
 {"Neri the inventor","Humans build the mechanism; monster abilities make forgotten machines work."},
 {"Neri the inventor","A telepathic monster might help two distant voices find each other."},
 {"Neri the inventor","A flying machine needs more than wings of metal. A dragon may know what is missing."},
 {"Neri the inventor","A spell can be useful outside a fight. Keep unusual talents in the family."},
 {"Tobin the trader","Treats spend a battle turn. Better food helps recruitment, but willingness still matters."},
 {"Tobin the trader","More treats help less each time. A strong team can also impress a wild monster."},
 {"Tobin the trader","Owning many of one species makes another harder to recruit."},
 {"Tobin the trader","Distant towns stock different supplies. Visit old shops as your journey grows."},
 {"Iona the breeder","Only unrelated adult males and females can become parents."},
 {"Iona the breeder","Time together builds Team Bond. Any companions can become friends."},
 {"Iona the breeder","Breeding strengthens the next generation. Even a humble family can become formidable."},
 {"Iona the breeder","A gold star marks perfect potential. Closely bonded parents improve those rare odds."},
 {"Orrin the keeper","Play fights build friendship without hurting either companion."},
 {"Orrin the keeper","A bonded teammate may cheer a friend during battle."},
 {"Orrin the keeper","Separate companions slowly drift apart. Hibernation preserves their bonds."},
 {"Orrin the keeper","A monster learns three natural spells and can inherit up to three more."},
};
 if(id<32)return hints[id];
 if(id<46)return {"Wandering breeder",hearthwild::kRecipes[id-32].hint};
 return {"Traveler","The trail keeps its secrets."};
}
// Selection is derived from the local day and saved clock nonce, never the
// combat RNG. Returning to the same NPC cannot reroll a daily clue.
inline unsigned claimDiscovery(PlatformProfile& p,hearthwild::State& s,unsigned source,unsigned detail=0) {
 unsigned id=0;
 if(source<8){
  const auto day=static_cast<std::uint16_t>((s.wallMinute/1440)%65534+1);
  if(p.hintDays[source]==day)return p.dailyHints[source];
  const unsigned seed=static_cast<unsigned>(p.clockNonce)^(day*2654435761u)^(source*2246822519u);
  const unsigned pool=source==0?8:4,base=source*4;
  id=base+(seed%pool);
  // Hearth's one caretaker owns both care and speech knowledge; still one saved hint per day.
  for(unsigned i=0;i<pool;++i){const unsigned pick=base+(seed+i)%pool;if(!(p.learnedHints&(1ull<<pick))){id=pick;break;}}
  if(source==6&&s.breederUnlocked){
   const unsigned pick=32+seed%hearthwild::kRecipeCount;
   if(!(p.learnedHints&(1ull<<pick)))id=pick;
  }
  p.hintDays[source]=day;p.dailyHints[source]=id;
 }else id=32+detail%hearthwild::kRecipeCount;
 p.learnedHints|=1ull<<id;
 if(id>=32)s.knownRecipeHints|=1u<<(id-32);
 return id;
}
}
