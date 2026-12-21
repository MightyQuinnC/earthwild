#include "../runtime/title_song.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <cmath>
void u16(std::ofstream& f,unsigned n){const char b[]={char(n),char(n>>8)};f.write(b,2);}void u32(std::ofstream& f,unsigned n){u16(f,n);u16(f,n>>16);}
int main(){hw::TitleSong s;unsigned peak=0,jump=0,audible=0;int last=0;std::int64_t mean=0;assert(s.samples()==400000&&s.sample(0)==0&&s.sample(s.samples()-1)==0&&s.sample(s.samples())==0);std::ofstream f("/tmp/EarthWild-A-Trail-of-Stars.wav",std::ios::binary);f.write("RIFF",4);u32(f,36+s.samples()*2);f.write("WAVEfmt ",8);u32(f,16);u16(f,1);u16(f,1);u32(f,16000);u32(f,32000);u16(f,2);u16(f,16);f.write("data",4);u32(f,s.samples()*2);for(unsigned n=0;n<s.samples();++n){const int v=s.sample(n);peak=std::max(peak,unsigned(std::abs(v)));jump=std::max(jump,unsigned(std::abs(v-last)));last=v;mean+=v;audible+=v!=0;u16(f,std::uint16_t(v));}assert(peak<8000&&jump<4000&&audible>s.samples()/2&&std::abs(mean/std::int64_t(s.samples()))<50);std::printf("PASS original 25-second title score: zero edges, peak %u, jump %u, no clipping/DC; WAV preview written\n",peak,jump);}
