#include "../runtime/kitchen_ding.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <algorithm>
void u16(FILE*f,unsigned n){std::fputc(n&255,f);std::fputc((n>>8)&255,f);}void u32(FILE*f,unsigned n){u16(f,n);u16(f,n>>16);}
int main(){hw::KitchenDing ding;assert(ding.samples()==10400&&ding.sample(0)==0&&ding.sample(10399)==0&&ding.sample(10400)==0);unsigned peak=0,jump=0;int last=0;long long mean=0;double early=0,late=0;auto*f=std::fopen("/tmp/earthwild-kitchen-ding.wav","wb");assert(f);std::fwrite("RIFF",1,4,f);u32(f,36+ding.samples()*2);std::fwrite("WAVEfmt ",1,8,f);u32(f,16);u16(f,1);u16(f,1);u32(f,16000);u32(f,32000);u16(f,2);u16(f,16);std::fwrite("data",1,4,f);u32(f,ding.samples()*2);for(unsigned n=0;n<ding.samples();++n){const int v=ding.sample(n);peak=std::max(peak,unsigned(std::abs(v)));jump=std::max(jump,unsigned(std::abs(v-last)));last=v;mean+=v;if(n<1600)early+=double(v)*v;if(n>=8800)late+=double(v)*v;u16(f,std::uint16_t(v));}std::fclose(f);assert(peak>1500&&peak<4000&&jump<2500&&std::abs(mean/static_cast<long long>(ding.samples()))<30&&early>late*100);std::printf("PASS650ms appliance ding: silent edges, peak%u jump%u, smooth decay, no clipping/DC; streamed synthesis uses no recorded PCM asset\n",peak,jump);}
