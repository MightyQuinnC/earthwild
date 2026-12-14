#include "../runtime/pet_conversation.hpp"
#include "../runtime/monster_banter.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <set>
using namespace hearthwild;using hw::PetMood;
int main(){
 auto state=createGame(17,720);auto& m=state.monsters[0];m.hp=stats(m).hp;m.mp=stats(m).mp;m.hunger=90;m.playNeed=90;m.cleanliness=10;m.bond=15;
 auto original=state;hw::PetConversation chat;
 assert(chat.ask(m,2,10).mood==PetMood::Happy);assert(chat.ask(m,2,11).mood==PetMood::NotHappy);assert(chat.ask(m,2,12).mood==PetMood::Angry);
 assert(chat.ask(m,3,13).mood==PetMood::Happy);assert(chat.ask(m,4,14).mood==PetMood::Happy);
 assert(!std::memcmp(&state,&original,sizeof(state))); // Talking neither feeds nor penalizes loyalty.
 assert(chat.ask(m,2,200).mood==PetMood::Happy); // Irritation fades over three quiet minutes.
 m.hunger=0;assert(chat.ask(m,2,201).mood==PetMood::NotHappy); // Actually feeding resets repetition.
 assert(chat.ask(m,2,202).mood==PetMood::NotHappy);assert(chat.ask(m,2,203).mood==PetMood::Angry);
 auto other=m;other.id+=100;other.hunger=90;assert(chat.ask(other,2,203).mood==PetMood::Happy);
 hw::PetConversation atZero;assert(atZero.ask(m,2,0).mood==PetMood::NotHappy);atZero.ask(other,2,0);atZero.ask(m,2,1);assert(atZero.ask(m,2,2).mood==PetMood::Angry);
 m.sleeping=1;assert(chat.ask(m,2,204).mood==PetMood::Sleeping);m.sleeping=0;m.hp=0;assert(chat.ask(m,5,205).mood==PetMood::Sad);
 m.hp=stats(m).hp;m.mp=0;assert(hw::PetConversation::unmetNeed(m,5)>0);
 hw::PetConversation rest;assert(rest.ask(m,5,206).mood==PetMood::Happy);
 std::set<std::uint64_t> voices;
 for(unsigned species=0;species<kSpeciesCount;++species){
  std::uint64_t identity=1469598103934665603ull;
  for(unsigned mood=0;mood<5;++mood){
   hw::MonsterBanter talk{species,2,0,static_cast<PetMood>(mood)};assert(talk.samples()<=16000&&talk.samples()>6000);unsigned audible=0;
   for(unsigned n=0;n<talk.samples();++n){const auto sample=talk.sample(n);assert(sample>-8000&&sample<8000);if(sample)++audible;identity=(identity^static_cast<std::uint16_t>(sample))*1099511628211ull;}
   assert(audible>talk.samples()/2);assert(talk.sample(talk.samples())==0);
  }
  assert(voices.insert(identity).second);
 }
 std::puts("PASS need-aware/repeated-question reactions, cooldown, care reset, independent monsters, no save mutation; 20 distinct bounded nonverbal voices across five moods");
}
