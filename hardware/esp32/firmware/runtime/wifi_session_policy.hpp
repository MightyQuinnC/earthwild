#pragma once
#include <cstdint>
namespace hw {
constexpr std::int64_t wifiConnectBudgetMs=30000,wifiSetupWindowMs=120000;
// One check per sleep period, at/after its midpoint while the display sleeps.
// A persisted night key prevents repeated checks after reboot or clock changes.
inline bool automaticUpdateNight(std::uint64_t local,unsigned bed,unsigned wake,bool asleep,std::uint64_t last,std::uint64_t& night){
 if(!asleep||bed>=1440||wake>=1440)return false;
 const unsigned duration=(wake+1440-bed)%1440,offset=(local%1440+1440-bed)%1440;
 if(!duration||offset<duration/2||offset>=duration||local<offset)return false;
 night=(local-offset)/1440;return night!=last;
}
}
