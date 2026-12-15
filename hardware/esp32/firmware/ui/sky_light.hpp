#pragma once
#include <algorithm>
namespace hearthwild {
struct SkyLight {unsigned sky,horizon,tint,sun;bool night,dusk;};
inline unsigned skyBlend(unsigned a,unsigned b,unsigned step,unsigned total){unsigned out=0;for(unsigned shift:{0u,8u,16u})out|=((((a>>shift)&255)*(total-step)+((b>>shift)&255)*step)/total)<<shift;return out;}
inline SkyLight skyLighting(unsigned minute,bool rain,bool corrupted){
 minute%=1440;
 struct Stop{unsigned at,sky,horizon,tint;};
 constexpr Stop stops[]={{0,0x12213d,0x3d5672,88},{300,0x12213d,0x3d5672,88},{360,0x9c86a3,0xefc5a8,35},{420,0x79bfd9,0xc9e6d2,0},{1020,0x79bfd9,0xc9e6d2,0},{1080,0xb77a87,0xedbf95,30},{1200,0x12213d,0x3d5672,88},{1440,0x12213d,0x3d5672,88}};
 unsigned i=0;while(i+1<7&&minute>=stops[i+1].at)++i;const auto a=stops[i],b=stops[i+1];const auto step=minute-a.at,total=b.at-a.at;
 SkyLight light{skyBlend(a.sky,b.sky,step,total),skyBlend(a.horizon,b.horizon,step,total),(a.tint*(total-step)+b.tint*step)/total,0xffe6ae,minute<300||minute>=1200,minute>=1020&&minute<1200};
 if(corrupted){light.sky=skyBlend(light.sky,0x70818b,12,100);light.horizon=skyBlend(light.horizon,0x8f9f94,12,100);light.tint+=12;}
 if(rain&&!light.night){light.sky=skyBlend(light.sky,0x879ba3,40,100);light.horizon=skyBlend(light.horizon,0xb4c2bf,30,100);light.tint+=25;}
 light.tint=std::min(145u,light.tint);light.sun=light.night?0xeee6b8:light.dusk||minute<420?0xf2c184:0xffe6ae;return light;
}
}
