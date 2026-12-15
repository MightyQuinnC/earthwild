#include "../ui/sky_light.hpp"
#include <cassert>
#include <cstdio>
using namespace hearthwild;
unsigned luminance(unsigned rgb){return (((rgb>>16)&255)*3+((rgb>>8)&255)*6+(rgb&255))/10;}
int main(){const auto night=skyLighting(4*60,false,false),dawn=skyLighting(6*60,false,false),morning=skyLighting(7*60,false,false);assert(night.night&&!dawn.night&&!morning.night);assert(luminance(night.sky)<luminance(dawn.sky)&&luminance(dawn.sky)<luminance(morning.sky));assert(morning.tint==0&&morning.sky==skyLighting(12*60,false,false).sky);const auto rain=skyLighting(7*60,true,true);assert(!rain.night&&rain.tint<=40&&luminance(rain.sky)>120&&luminance(rain.sky)>luminance(night.sky)*3);assert(skyLighting(20*60,false,false).night&&skyLighting(18*60,false,false).dusk);for(unsigned t=301;t<420;++t){const auto a=skyLighting(t,false,false),b=skyLighting(t-1,false,false);assert(a.tint<=b.tint&&b.tint-a.tint<=2);}puts("PASS smooth dawn, full daylight by 7am, bright overcast/corrupted morning, dusk/night and minute-level transitions");}
