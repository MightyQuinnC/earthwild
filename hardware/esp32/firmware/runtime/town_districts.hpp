#pragma once
#include "hearthwild.hpp"
namespace hw {
// Reconciliation reuses the saved lantern/guardian milestone. No save migration.
inline bool townAtPeace(const hearthwild::State& s,unsigned town){return town<3&&s.world.guardianDefeated[town];}
inline const char* districtName(unsigned town,bool monsters){
 static const char* names[3][2]={{"Lantern Street","Festival Grove"},{"Market Street","Makers' Yard"},{"Town Street","Waterfront"}};
 return names[town<3?town:0][monsters?1:0];
}
inline const char* monsterResidentName(unsigned town,unsigned resident){
 static const char* names[3][2]={{"Nettle","Puff"},{"Tally","Rivet"},{"Reed","Bramble"}};
 return names[town<3?town:0][resident%2];
}
inline unsigned monsterResidentSpecies(unsigned town,unsigned resident){
 static const unsigned species[3][2]={{1,0},{8,6},{10,11}};
 return species[town<3?town:0][resident%2];
}
inline const char* residentReaction(unsigned town,bool monsters,bool peace,unsigned resident){
 static const char* lines[3][2][2][2]={
  {{{"You're bringing that creature down Lantern Street? Keep it away from my lantern oil.","Monsters at the inn? They'll be wanting a place at the table next."},
    {"Your companion can come closer. Steady paws are welcome when I'm hanging lanterns.","I've set a place for your companion. Mallow will complain if its bowl is bigger."}},
   {{"You let a human lead you? Nettle would never stoop so low.","A human at our festival grounds? Can it even jump?"},
    {"Your human kept up with Mallow. Not bad. For a human.","Come watch the festival practice. Human-sized hurdles are on the left!"}}},
  {{{"Keep your creature away from the plans. Those are skilled hands' work.","Does that monster understand you, or just follow the food?"},
    {"Bring your companion to the bench. We could use another pair of eyes.","Your companion spotted my loose wheel before I did. Sharp little customer."}},
   {{"A human supervisor? Your companions must be very patient.","Human hands in our yard? Try not to bend the good tools."},
    {"Your human may inspect the work. Touching still requires permission. Same rule for everyone.","Neri brought tools that fit our claws. Your side has learned something."}}},
  {{{"Mind your creature around the baskets. This is a town, not a paddock.","You travel with monsters on purpose? I thought you were being chased."},
    {"Your companions can rest beside the nursery. Quietly; some of us are hatching.","Room for you and your companions. Ruckus is saving you a seat at the dock."}},
   {{"Keep your human on the town side. Our dock is for creatures with some strength.","Your companions carry a human everywhere? What a burden."},
    {"Your human can help unload. We'll start with the smaller crates.","Town folk came to cheer our last match. Bring your whole team next time."}}}
 };
 return lines[town<3?town:0][monsters?1:0][peace?1:0][resident%2];
}
inline const char* monsterDistrictStory(unsigned town,unsigned resident,bool peace){
 static const char* lines[3][2][2]={
 {{"Mallow hasn't lost a festival match in years. Humans stopped entering. Obviously they couldn't bear the competition.","Puff used to race Mara's delivery boy. Then the gate stayed shut and the races stopped. Humans are terribly poor sports."},
  {"Fern and Mallow are arguing over the next race. They're both smiling. Don't tell either I noticed.","Mara brought supper through the passage herself. Puff has entered the delivery race. Training is delicious."}},
 {{"Ticktock kept our machines running when the human makers left. We've managed perfectly well. Mostly. Don't examine that belt.","Humans want our inventions but won't share a workbench. Fine. We don't need their clumsy fingers."},
  {"Neri and Ticktock share the plans now. Neither agrees on who draws the tidiest arrows.","Tobin returned the tools. I tried them. They're rather good. I may have been rude about the fingers."}},
 {{"Ruckus stopped a runaway cart once. Now it challenges everything that moves. Nobody from the town dares answer.","The town takes our cargo but won't share its streets. Their loss. Our waterfront has better games."},
  {"Ruckus has started a mixed relay team. Orrin runs the quiet end. There is a quiet end, apparently.","Iona invited the dock families into the nursery. I brought flowers. Ruckus brought a barrel. We're working on it."}}
 };
 return lines[town<3?town:0][peace?1:0][resident%2];
}
}
