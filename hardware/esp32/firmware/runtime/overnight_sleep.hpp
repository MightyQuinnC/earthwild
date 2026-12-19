#pragma once
#include "hearthwild.hpp"
#include <algorithm>
namespace hw {
inline bool overnightRest(const hearthwild::State& s){
 if(!s.settings.setupComplete||!s.partyCount)return false;
 bool sleeping=false;for(unsigned slot=0;slot<s.partyCount;++slot){const auto& m=s.monsters[s.party[slot]];if(m.hibernating)continue;if(!m.sleeping||hearthwild::innResting(m))return false;sleeping=true;}return sleeping;
}
inline unsigned overnightRemaining(const hearthwild::State& s){
 if(!overnightRest(s))return 0;
 unsigned minutes=(s.settings.wakeMinute+1440-s.wallMinute%1440)%1440;if(!minutes)minutes=1440;
 for(unsigned slot=0;slot<s.partyCount;++slot){const auto& m=s.monsters[s.party[slot]];if(!m.hibernating){minutes=std::min(minutes,480u-std::min(480u,unsigned(m.sleepMinutes)));break;}}
 return std::max(1u,minutes)*60;
}
template<class LocalMinute> unsigned overnightRemainingMapped(const hearthwild::State& s,std::int64_t raw,LocalMinute localMinute){
 if(!overnightRest(s))return 0;
 unsigned maximum=480;for(unsigned slot=0;slot<s.partyCount;++slot){const auto& m=s.monsters[s.party[slot]];if(!m.hibernating){maximum=std::max(1u,480u-std::min(480u,unsigned(m.sleepMinutes)));break;}}
 auto previous=s.wallMinute;for(unsigned n=1;n<=maximum;++n){const auto local=localMinute(raw-raw%60+n*60);const auto wake=previous-previous%1440+s.settings.wakeMinute+(s.settings.wakeMinute<=previous%1440?1440:0);if(local>previous&&local>=wake)return n*60-unsigned(raw%60);previous=local;}
 return maximum*60-unsigned(raw%60);
}
}
