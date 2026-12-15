#pragma once
#include "platform_clock.hpp"
#include <cstdio>
namespace hw {
// Unused high bits of the existing persisted knowledge word. Older profiles
// decode unchanged, and old readers safely ignore these bits (no layout bump).
constexpr std::uint64_t openingMask=0xffull<<56;
inline unsigned openingPhase(const PlatformProfile& p){const auto tag=unsigned(p.learnedHints>>56);return (tag&0xf0)==0xa0?(tag&15):0;}
inline bool openingPending(const PlatformProfile& p){const auto phase=openingPhase(p);return phase>=1&&phase<=8;}
inline unsigned openingAnswer(const PlatformProfile& p,unsigned phase){const unsigned shift=phase==5?52:54;const unsigned value=(p.learnedHints>>shift)&3;return value==2?1:0;}
inline void beginOpening(PlatformProfile& p){p.learnedHints=(p.learnedHints&~(openingMask|(15ull<<52)))|(0xa1ull<<56);}
inline hearthwild::Result advanceOpening(hearthwild::State& s,PlatformProfile& p,unsigned expected,const char* name){
 using namespace hearthwild;Result r{};
 if(!openingPending(p)||openingPhase(p)!=expected||!atHome(s)){r.error=Error::Invalid;std::snprintf(r.message,sizeof(r.message),"The opening could not advance. Your game is preserved.");return r;}
 if(expected==5||expected==6){
  if(!name||!(*name=='0'||*name=='1')||name[1]){r.error=Error::Invalid;std::snprintf(r.message,sizeof(r.message),"Choose one of the two replies.");return r;}
  const unsigned shift=expected==5?52:54;
  p.learnedHints=(p.learnedHints&~(3ull<<shift))|(std::uint64_t(1+(*name-'0'))<<shift);
 }
 if(expected==3){r=renameMonster(s,s.monsters[s.party[0]].id,name);if(!r)return r;}
 if(expected==1){for(unsigned slot=0;slot<s.partyCount;++slot)if(s.monsters[s.party[slot]].sleeping){r=act(s,{ActionKind::Wake,s.party[slot]});if(!r)return r;}}
 const unsigned next=expected>=7?9:expected+1;
 p.learnedHints=(p.learnedHints&~openingMask)|(std::uint64_t(0xa0|next)<<56);
 sealState(s);r.events|=Changed;return r;
}
}
