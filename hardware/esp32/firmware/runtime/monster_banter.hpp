#pragma once
#include "pet_conversation.hpp"
#include "pcm_wave.hpp"
#include <algorithm>
namespace hw {
// Streaming, bounded nonverbal voices. Smooth syllable edges and interpolated
// harmonics replace hard square waves and audio-rate amplitude chopping.
struct MonsterBanter {
 static constexpr unsigned rate=16000;
 unsigned species,stage,variation;PetMood mood;
 unsigned milliseconds()const{return mood==PetMood::NotHappy?430:mood==PetMood::Angry?650:mood==PetMood::Sleeping?900:850;}
 unsigned samples()const{return milliseconds()*rate/1000;}
 float pitch()const{return float(pitchHz());}
 unsigned pitchHz()const{const unsigned family[]={540,210,370,650};return (family[static_cast<unsigned>(hearthwild::kSpecies[species%hearthwild::kSpeciesCount].family)]+species*37%127)*(stage<=1?115:stage==2?100:87)/100;}
 std::int16_t sample(unsigned n)const{
  if(n>=samples())return 0;
  const unsigned family=static_cast<unsigned>(hearthwild::kSpecies[species%hearthwild::kSpeciesCount].family);
  const unsigned syllable=mood==PetMood::Angry?1760:mood==PetMood::Sleeping?4160:2400+(variation%3)*192;
  const unsigned word=n/syllable,at=n%syllable,voiced=syllable*82/100;
  if(at>=voiced)return 0;
  const unsigned attitude=mood==PetMood::Angry?70:mood==PetMood::Sad?80:mood==PetMood::Sleeping?55:100;
  const unsigned hz=pitchHz()*attitude*(100+((word*7+variation*3+species)%5)*4)/10000;
  std::int64_t phase16=std::int64_t(hz)*at*65536/rate;
  const auto glide=phase16*at/(voiced*7);
  phase16+=mood==PetMood::Happy?glide:mood==PetMood::Sad||mood==PetMood::Sleeping?-glide/2:-glide;
  const std::int64_t phaseWide=phase16*65536+pcm::wave(std::uint32_t(std::uint64_t(n)*(family==0?17:9)*(1ull<<32)/rate))*2048;
  const auto phase=std::uint32_t(phaseWide);
  int voice=pcm::wave(phase)+pcm::wave(phase*2u)/5+pcm::wave(phase*3u)/10;
  if(family==1)voice+=pcm::wave(std::uint32_t(phaseWide/2))/7;
  if(family==2)voice+=pcm::wave(phase*2u)/8;
  if(family==3)voice+=pcm::wave(phase*4u)/12;
  unsigned envelope=std::min(1024u,std::min(at*1024/288,std::min((voiced-1-at)*1024/480,(samples()-1-n)*1024/480)));
  envelope=std::uint64_t(envelope)*envelope*(3072-2*envelope)/(1024*1024);
  const int vowel=900+pcm::wave(std::uint32_t(std::uint64_t(n)*(2+word%3)*(1ull<<32)/rate))*124/32768;
  const int amplitude=mood==PetMood::Angry?2400:1900;
  return std::int16_t(std::int64_t(voice)*envelope*vowel*amplitude/(32768ll*1024*1024));
 }
};
}
