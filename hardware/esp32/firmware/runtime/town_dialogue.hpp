#pragma once
#include "hearthwild.hpp"
namespace hw {
// Existing town milestones drive conversations. No new saved flags or spoilers.
inline const char* townTravelLesson(unsigned source){
 if(source==2)return "Lanternford hosts the arena. The monster-side passage leads there. Entry costs gold; no items are allowed. Each cup win unlocks the next, and its rare first-win prize is only awarded once.";
 if(source==4)return "The eastern mountain approach needs Climb. A wild Abacrab from the southern shore can carry you; breeding is not required. The toxic wastes are northwest, where slimes gather.";
 if(source==7)return "The sea lies south of Mossmarket. Catch a Socktopus on the shore and choose Ride for Surf. You can meet one from dry land; keep your carrier healthy and awake.";
 return "";
}
inline const char* townConversation(const hearthwild::State& s,unsigned source){
 static const char* lines[7][3]={
 {"The stable roof held through the rain. Your little wanderers have a home here. I still wonder what called you north.","Fern sent word: Lanternford opened its gates. I put another bowl out. You never know who might follow you home.","You keep bringing back names instead of frightening stories. Tell me about your companions; the road can wait a moment."},
 {"Mallow was our festival champion. Now every conversation becomes a contest. If you challenge it, please win. I'm tired of hearing about the summer I lost.","You beat Mallow? It'll call that a warm-up. I'll fetch the lantern oil before it challenges me to carry more than it can.","The festival has rules again. Mallow wanted its name on every trophy. I gave it one ribbon and a job setting up."},
 {"Mallow says my supper is fit for a champion. Then it complains the portions are too small. Some things never change.","Fern ordered a victory supper. Mallow ordered one too. Apparently losing with dignity takes a tremendous appetite.","Festival visitors are filling the inn again. Mallow offered to greet them. I've asked it to stop challenging guests before breakfast."},
 {"Ticktock grades my sketches. In red ink. It kept the workshop going alone for years, and now thinks nobody else should touch a screwdriver.","Adequate! It called my design adequate! I may frame that review. First, we need the workshop tools back.","Ticktock and I finished a bell together. It says my half is slightly less elegant. Funny; that's the half that works."},
 {"Ticktock inspected my delivery cart and handed me six corrections. The wheels do turn better now. Please don't tell it I said that.","Neri wants the old tools returned. I've kept them oiled. Ticktock can inspect the invoice all it likes; this delivery is on me.","Two makers, twice the orders. Ticktock insists on counting every screw. Neri slips an extra one in just to watch it count again."},
 {"Ruckus is holding another dock contest. The young monsters adore it. I'd like one afternoon when nobody jumps over my egg baskets.","Your match gave Ruckus fresh stories. I've redirected that energy toward lifting repair beams. The baskets are safe for now.","Ruckus built a fence around the nursery. Called it an obstacle course until I made my opinion clear. It's a very good fence."},
 {"Ruckus once stopped a runaway cargo cart. Ever since, it believes every arrival deserves an audience. I handle the arrivals that need a quiet welcome.","Ruckus asked whether the dock repairs could be a race. I said yes, provided the winner measures everything twice.","The dock's busy again. Ruckus entertains the crowds; I settle their companions. Between us, nobody gets overlooked."}
 };
 if(source<1||source>7)return "The road has brought you back. Stay a moment.";
 unsigned phase=0;
 if(source==1)phase=s.world.guardianDefeated[0]?(s.world.guardianDefeated[1]?2:1):0;
 else {const unsigned town=source<=3?0:source<=5?1:2;phase=s.world.townRestored[town]?2:s.world.guardianDefeated[town]?1:0;}
 return lines[source-1][phase];
}
}
