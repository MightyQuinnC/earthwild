#pragma once
#include "home_supplies.hpp"
namespace hw {
inline std::uint32_t bondCycle(const hearthwild::State& s){return static_cast<std::uint32_t>((s.wallMinute+1440-s.settings.wakeMinute)/1440+1);}
inline bool bondTimeAvailable(const PlatformProfile& p,const hearthwild::State& s){return bondCycle(s)>p.lastBondCycle;}
// Operates on the caller's private state/profile candidate; publish both atomically.
inline hearthwild::Result completeBondTime(hearthwild::State& s,PlatformProfile& p,const hearthwild::EntityId* ids,unsigned count,const hearthwild::FamilyArchive* archive=nullptr){
 using namespace hearthwild;
 if(!bondTimeAvailable(p,s))return homeFailure(Error::Locked,"Bond Time returns at the next normal morning wake-up.");
 if(!ids||count<1||count>kPartySize)return homeFailure(Error::Invalid,"Choose your party companions.");
 unsigned short indices[3]={kNoIndex,kNoIndex,kNoIndex};
 for(unsigned i=0;i<count;++i){bool found=false;for(unsigned j=0;j<s.monsterCount;++j)if(s.monsters[j].id==ids[i]){indices[i]=j;found=true;break;}if(!found)return homeFailure(Error::NoParty,"Your companions have changed. Try again.");}
 auto result=act(s,{ActionKind::BondTime,indices[0],indices[1],indices[2]},archive);
 if(result)p.lastBondCycle=bondCycle(s);
 return result;
}
}
