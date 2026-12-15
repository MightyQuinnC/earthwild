#pragma once
#include "hearthwild.hpp"
#include <array>
#include <algorithm>
namespace hw {
enum class PetMood : unsigned char { Happy, NotHappy, Sad, Angry, Sleeping };
struct PetReply { PetMood mood=PetMood::NotHappy; unsigned char variation=0; };
// Conversation memory is deliberately transient. Questions never change the
// saved needs, loyalty, progress, RNG, family graph or setup/profile formats.
class PetConversation {
 struct Memory { hearthwild::EntityId id=0;std::uint64_t used=0,asked[6]{};unsigned char repeats[6]{},need[6]{};unsigned char variation=0; };
 std::array<Memory,16> memory_{};
 public:
 static unsigned unmetNeed(const hearthwild::Monster& m,unsigned intent) {
   switch(intent){
    case 1:return m.playNeed;
    case 3:return 100u-hearthwild::careMeters(m).walking;
    case 2:return m.hunger; // Hunger counts UP; fullness is its inverse.
    case 4:return 100u-std::min(100u,unsigned(m.cleanliness));
    case 5:{const auto s=hearthwild::stats(m);return std::max(s.hp?100u-std::min(100u,unsigned(m.hp)*100u/s.hp):0u,s.mp?100u-std::min(100u,unsigned(m.mp)*100u/s.mp):0u);}
    case 6:return 100u-std::min(100u,unsigned(m.bond));
    default:return 0;
   }
 }
 PetReply ask(const hearthwild::Monster& m,unsigned intent,std::uint64_t now) {
   if(intent<1||intent>6||!m.id)return {};
   Memory* slot=nullptr;
   for(auto& item:memory_)if(item.id==m.id){slot=&item;break;}
   if(!slot)for(auto& item:memory_)if(!item.id){slot=&item;break;}
   if(!slot){slot=&*std::min_element(memory_.begin(),memory_.end(),[](const auto&a,const auto&b){return a.used<b.used;});*slot=Memory{};slot->id=m.id;}
   if(!slot->id)slot->id=m.id;
   auto& r=*slot;const unsigned i=intent-1,need=unmetNeed(m,intent);
   if(now<r.asked[i]||(r.repeats[i]&&need+15<=r.need[i]))r.repeats[i]=0; // Real care cools this question down.
   if(r.repeats[i]&&now>=r.asked[i]){const auto decay=(now-r.asked[i])/60;r.repeats[i]=decay>=r.repeats[i]?0:r.repeats[i]-decay;}
   r.repeats[i]=std::min(3u,unsigned(r.repeats[i])+1);r.asked[i]=r.used=now;r.need[i]=need;
   PetReply reply{};reply.variation=r.variation++%4;
   if(m.sleeping||m.hibernating)reply.mood=PetMood::Sleeping;
   else if(!m.hp||m.hp*4<hearthwild::stats(m).hp)reply.mood=PetMood::Sad;
   else if(r.repeats[i]>=3)reply.mood=PetMood::Angry;
   else if(r.repeats[i]==1&&need>=40)reply.mood=PetMood::Happy;
   else reply.mood=PetMood::NotHappy;
   return reply;
 }
};
}
