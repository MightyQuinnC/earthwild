#pragma once
#include "hearthwild.hpp"
namespace hw {
inline bool hearthResidentPresent(const hearthwild::State& s,unsigned id){return id<6&&s.world.guardianDefeated[id/2];}
inline const char* hearthResidentName(unsigned id){static const char* names[]={"Wren","Bud","Ada","Clink","Finn","Ripple"};return names[id<6?id:0];}
inline unsigned hearthResidentSpecies(unsigned id){static const unsigned species[]={0,1,0,8,0,10};return species[id<6?id:0];}
inline const char* hearthResidentDialogue(const hearthwild::State& s,unsigned id){
 static const char* first[]={
 "Fern said you had room for new neighbours. Bud and I thought we'd try a garden without a fence between us. Hope you like flowers.",
 "Wren needs my expertise with these seedlings. Humans can carry the water. You're welcome to help; I hear you're quite trainable.",
 "Copperbell's workshop is busy again. I brought a spare bench here. Clink has already inspected it twice. We'll find useful work.",
 "I checked your stable hinges. Adequate. Ada insists that's a compliment. It is, but please don't let it go to your head.",
 "Ruckus cheered so loudly when we left that half the dock came to wave. I'd like a quiet seat here, and someone to tell the road stories to.",
 "Finn starts the stories; I do the exciting parts. Your neighbours actually wave to me here. Next we'll teach them a proper waterfront race."
 };
 static const char* settled[]={
 "Ada fixed our watering can. Bud calls it human engineering. I call it not carrying buckets all afternoon. This garden's coming along.",
 "Clink suggested straight flower beds. I suggested flowers. Wren settled it by planting both. A tolerable human decision.",
 "Finn brought a broken map press. Clink and I have it almost working. A busy village ought to have somewhere to put its stories.",
 "Bud claims flowers improve a workshop. I measured no improvement. Ada says I should try looking at them instead. Further tests are needed.",
 "Wren's garden is a good place to listen. Some of the best stories here start with a human and a monster disagreeing about something small.",
 "Finn says I interrupt. I say his stories need better splashes. He saved me a seat anyway. Your village has excellent taste in neighbours."
 };
 return (s.world.townRestored[id<6?id/2:0]?settled:first)[id<6?id:0];
}
}
