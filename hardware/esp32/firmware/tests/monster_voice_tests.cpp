#include "../runtime/monster_banter.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>
#include <cstdint>
using namespace hw;
void u16(std::ofstream& f,unsigned n){const char b[]={char(n),char(n>>8)};f.write(b,2);}void u32(std::ofstream& f,unsigned n){u16(f,n);u16(f,n>>16);}
int main(){
 unsigned peak=0,jump=0;std::vector<std::int16_t> demo;
 for(unsigned species=0;species<hearthwild::kSpeciesCount;++species)for(unsigned mood=0;mood<5;++mood)for(unsigned stage=1;stage<=3;++stage){
  MonsterBanter voice{species,stage,species%4,PetMood(mood)};int last=0;std::int64_t mean=0;unsigned audible=0;
  assert(voice.sample(0)==0&&voice.sample(voice.samples()-1)==0&&voice.sample(voice.samples())==0);
  for(unsigned n=0;n<voice.samples();++n){const int value=voice.sample(n);peak=std::max(peak,unsigned(std::abs(value)));jump=std::max(jump,unsigned(std::abs(value-last)));mean+=value;audible+=value!=0;last=value;if(species==0&&stage==3){demo.push_back(value);}}
  assert(audible>voice.samples()/2);assert(std::abs(mean/std::int64_t(voice.samples()))<80);
  if(species==0&&stage==3)demo.insert(demo.end(),3200,0);
 }
 assert(peak<8000&&jump<2600);
 std::ofstream f("/tmp/earthwild-0.1.88-monster-voices.wav",std::ios::binary);const unsigned bytes=demo.size()*2;f.write("RIFF",4);u32(f,36+bytes);f.write("WAVEfmt ",8);u32(f,16);u16(f,1);u16(f,1);u32(f,16000);u32(f,32000);u16(f,2);u16(f,16);f.write("data",4);u32(f,bytes);for(auto s:demo)u16(f,std::uint16_t(s));
 std::printf("PASS all species/stages/moods: silent phrase edges, bounded adjacent-sample jumps %u, no clipping (peak %u), near-zero DC, audible voices; WAV preview generated\n",jump,peak);
}
