#include "../runtime/device_memory.hpp"
#include <cassert>
#include <cstring>
int main(){
 hw::DeviceMemory m{};m.flash=32u<<20;m.appCapacity=13u<<20;m.appUsed=6u<<20;m.psramTotal=8u<<20;m.psramFree=5u<<20;m.ramTotal=320u<<10;m.ramFree=18u<<10;char s[128];
 hw::memoryRow(m,0,s,sizeof(s));assert(std::strstr(s,"32 MiB")&&std::strstr(s,"Built-in"));
 hw::memoryRow(m,1,s,sizeof(s));assert(std::strstr(s,"6.00 / 13.00")&&std::strstr(s,"7.00 MiB free"));
 hw::memoryRow(m,2,s,sizeof(s));assert(std::strstr(s,"5.00 MiB free")&&std::strstr(s,"8.00 MiB total"));
 hw::memoryRow(m,3,s,sizeof(s));assert(std::strstr(s,"18 KiB free"));
 hw::memoryRow(m,4,s,sizeof(s));assert(std::strstr(s,"not mounted"));
 m.sdGraphics=m.cardMounted=true;hw::memoryRow(m,0,s,sizeof(s));assert(std::strstr(s,"microSD"));hw::memoryRow(m,4,s,sizeof(s));assert(std::strstr(s,"Space unavailable"));
 m.cardSpaceKnown=true;m.cardTotal=32ull<<30;m.cardFree=30ull<<30;hw::memoryRow(m,4,s,sizeof(s));assert(std::strstr(s,"30.00 GiB free")&&std::strstr(s,"32.00 GiB usable"));
 m.appUsed=m.appCapacity+1;hw::memoryRow(m,1,s,sizeof(s));assert(std::strstr(s,"unavailable"));char tiny[2];hw::memoryRow(m,0,tiny,sizeof(tiny));assert(!tiny[1]);
 hw::memoryRow(m,99,s,sizeof(s));assert(!s[0]);
 puts("PASS memory figures, binary units, safe missing-card/unknown-size states, bounded formatting and app-space underflow protection");
}
