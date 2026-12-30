#pragma once
#include <cstdint>
#include <cstdio>
namespace hw {
struct DeviceMemory {
 std::uint64_t flash=0,appUsed=0,appCapacity=0,psramTotal=0,psramFree=0,ramTotal=0,ramFree=0,cardTotal=0,cardFree=0;
 bool sdGraphics=false,cardMounted=false,cardSpaceKnown=false;
};
inline void memoryRow(const DeviceMemory& m,unsigned row,char* text,unsigned size){
 constexpr double mib=1024.*1024.,gib=mib*1024.;
 switch(row){
 case 0:std::snprintf(text,size,"Flash %.0f MiB\nGraphics: %s",m.flash/mib,m.sdGraphics?"microSD":"Built-in");break;
 case 1:
  if(m.appUsed&&m.appCapacity>=m.appUsed)std::snprintf(text,size,"App %.2f / %.2f MiB\nUpdate slot: %.2f MiB free",m.appUsed/mib,m.appCapacity/mib,(m.appCapacity-m.appUsed)/mib);
  else {std::snprintf(text,size,"App size unavailable");}
  break;
 case 2:std::snprintf(text,size,"PSRAM %.2f MiB free\n%.2f MiB total",m.psramFree/mib,m.psramTotal/mib);break;
 case 3:std::snprintf(text,size,"Internal RAM %.0f KiB free\n%.0f KiB total",m.ramFree/1024.,m.ramTotal/1024.);break;
 case 4:
  if(m.cardMounted&&m.cardSpaceKnown)std::snprintf(text,size,"microSD %.2f GiB free\n%.2f GiB usable",m.cardFree/gib,m.cardTotal/gib);
  else {std::snprintf(text,size,m.cardMounted?"microSD mounted\nSpace unavailable":"microSD not mounted");}
  break;
 default:if(size)text[0]=0;
 }
}
}
