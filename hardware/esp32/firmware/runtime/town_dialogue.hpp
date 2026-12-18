#pragma once
#include "hearthwild.hpp"
namespace hw {
// Existing town milestones drive conversations. No new saved flags or spoilers.
inline const char* townConversation(const hearthwild::State& s,unsigned source){
 static const char* lines[7][3]={
 {"The stable roof held through the rain. Your little wanderers have a home here. I still wonder what called you north.","Fern sent word: Lanternford opened its gates. I put another bowl out. You never know who might follow you home.","You keep bringing back names instead of frightening stories. Tell me about your companions; the road can wait a moment."},
 {"I shut the gate when Mallow approached. Now it waits beside the lantern every night. I wish I knew whether it remembers me.","Mallow let me pass today. I nearly apologized, then lost my nerve. Tomorrow I'll bring the lantern oil myself.","Mallow waits while I light the lantern now. Neither of us mentions the gate. I leave it open."},
 {"I used to leave supper on the doorstep for late travelers. Since the lantern broke, I've stopped cooking that extra bowl.","Fern asked me to pack two suppers. One for the watch, one for Mallow. She pretended that second bowl was hers.","I set an extra place again. Mallow prefers eating outside, but tonight it stayed until the washing-up was done."},
 {"Ticktock won't let me touch the workshop plans. My grandfather's name is there. So is a monster's name, carefully crossed out.","The missing name was Ticktock's teacher. I can repair a mechanism. Putting that name back felt much harder.","The first repaired bell rang crooked. Ticktock rang it again anyway. I'm keeping both names on every new drawing."},
 {"I sold the workshop tools when orders stopped coming. Neri hasn't asked who bought them. I'm glad, and ashamed of being glad.","I've found the old tools. No charge this time. Tell Neri the brass calipers were always meant to come back.","The workshop ordered supplies for two benches. Human hands at one, monster claws at the other. I'll need wider delivery crates."},
 {"Ruckus brought a family to the dock. We told them there wasn't room. I've made room in the stable, if they'll still come.","The youngest won't leave Ruckus's side. I won't ask again today. A safe place means letting them choose when to enter.","Their first egg arrived this morning. Ruckus stood outside all night. I've never seen such a proud, exhausted guard."},
 {"I kept the empty stalls swept. People called that foolish. Empty doesn't have to mean unwanted.","Iona brought fresh bedding. Ruckus inspected every stall, twice. Fair enough; I'd check too.","The smallest one knows which stall is hers. She marched straight past me. Best welcome I've had all week."}
 };
 if(source<1||source>7)return "The road has brought you back. Stay a moment.";
 unsigned phase=0;
 if(source==1)phase=s.world.guardianDefeated[0]?(s.world.guardianDefeated[1]?2:1):0;
 else {const unsigned town=source<=3?0:source<=5?1:2;phase=s.world.townRestored[town]?2:s.world.guardianDefeated[town]?1:0;}
 return lines[source-1][phase];
}
}
