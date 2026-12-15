#pragma once
#include "platform_clock.hpp"
#include <cstdio>
namespace hw {
// Unused high bits of the existing persisted knowledge word. Older profiles
// decode unchanged, and old readers safely ignore these bits (no layout bump).
constexpr std::uint64_t openingMask=0xffull<<56;
inline unsigned openingPhase(const PlatformProfile& p){const auto tag=unsigned(p.learnedHints>>56);return (tag&0xf0)==0xa0?(tag&15):0;}
inline bool openingPending(const PlatformProfile& p){const auto phase=openingPhase(p);return phase>=1&&phase<=8;}
inline void beginOpening(PlatformProfile& p){p.learnedHints=(p.learnedHints&~openingMask)|(0xa1ull<<56);}
inline hearthwild::Result advanceOpening(hearthwild::State& s,PlatformProfile& p,unsigned expected,const char* name){
 using namespace hearthwild;Result r{};
 if(!openingPending(p)||openingPhase(p)!=expected||!atHome(s)){r.error=Error::Invalid;std::snprintf(r.message,sizeof(r.message),"The opening could not advance. Your game is preserved.");return r;}
 if(expected==3){r=renameMonster(s,s.monsters[s.party[0]].id,name);if(!r)return r;}
 if(expected==1){for(unsigned slot=0;slot<s.partyCount;++slot)if(s.monsters[s.party[slot]].sleeping){r=act(s,{ActionKind::Wake,s.party[slot]});if(!r)return r;}}
 if(expected==8){r=act(s,{ActionKind::SetDirection,0});if(!r)return r;r=act(s,{ActionKind::LeaveTown});if(!r)return r;}
 p.learnedHints=(p.learnedHints&~openingMask)|(std::uint64_t(0xa0|(expected+1))<<56);
 sealState(s);r.events|=Changed;return r;
}
}
