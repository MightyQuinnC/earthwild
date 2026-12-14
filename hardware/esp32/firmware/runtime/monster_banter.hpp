#pragma once
#include "pet_conversation.hpp"
#include <cmath>
namespace hw {
// Small streaming synthesizer: species-specific pitch/timbre, voiced syllables,
// little pauses and changing inflection. No words, recordings or audio assets.
struct MonsterBanter {
 static constexpr unsigned rate=16000;
 unsigned species,stage,variation;PetMood mood;
 unsigned milliseconds()const{return mood==PetMood::NotHappy?430: mood==PetMood::Angry?650:mood==PetMood::Sleeping?900:850;}
 unsigned samples()const{return milliseconds()*rate/1000;}
 float pitch()const{
   const float family[]={540,210,370,650};
   return (family[static_cast<unsigned>(hearthwild::kSpecies[species%hearthwild::kSpeciesCount].family)]+(species*37%127))*(stage<=1?1.15f:stage==2?1.f:.87f);
 }
 std::int16_t sample(unsigned n)const{
   if(n>=samples())return 0;
   constexpr float pi=3.14159265359f;
   const float t=float(n)/rate;
   const unsigned family=static_cast<unsigned>(hearthwild::kSpecies[species%hearthwild::kSpeciesCount].family);
   const float syllable=mood==PetMood::Angry?.11f:mood==PetMood::Sleeping?.26f:.15f+(variation%3)*.012f;
   const unsigned word=unsigned(t/syllable);
   const float u=std::fmod(t,syllable)/syllable;
   if(u>.82f)return 0;
   const float env=std::sin(pi*u/.82f)*std::min(1.f,float(samples()-n)/300.f);
   const float direction=mood==PetMood::Happy?1.f:mood==PetMood::Sad||mood==PetMood::Sleeping?-.5f:-1.f;
   const float attitude=mood==PetMood::Angry?.7f:mood==PetMood::Sad?.8f:mood==PetMood::Sleeping?.55f:1.f;
   const float identity=1.f+float((word*7+variation*3+species)%5)*.045f;
   const float phase=2*pi*pitch()*attitude*identity*syllable*(u+direction*.14f*u*u);
   const float vibrato=.12f*std::sin(2*pi*(family==0?17.f:9.f)*t);
   float voice=std::sin(phase+vibrato)+.25f*std::sin(phase*2)+.12f*std::sin(phase*3);
   if(family==1)voice+=.19f*std::sin(phase*.5f); // Low dragon/ember rumble.
   if(family==2)voice=.65f*voice+.18f*(std::sin(phase*2)>0?1.f:-1.f); // Little mechanical chatter.
   if(family==3)voice+=.12f*std::sin(phase*4); // Goofy bright squeaks.
   const float syllables=.70f+.30f*std::sin(2*pi*(650.f+(word%3)*280.f)*t);
   return static_cast<std::int16_t>(voice*env*syllables*(mood==PetMood::Angry?2400.f:1900.f));
 }
};
}
