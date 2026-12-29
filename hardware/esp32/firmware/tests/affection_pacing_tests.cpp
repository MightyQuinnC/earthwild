#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace hearthwild;
int main(){
 auto s=createGame(17,720);s.world.inTown=1;sealState(s);const auto before=s;State loaded{};assert(importStatePayload(&s,sizeof(s),loaded)&&!std::memcmp(&before,&loaded,sizeof(s)));
 for(unsigned i=0;i<100;++i)assert(act(s,{ActionKind::TalkCare,0}));assert(s.monsters[0].bond==70&&careMeters(s.monsters[0]).talking==100&&validateState(s));
 assert(importStatePayload(&s,sizeof(s),loaded));for(unsigned i=0;i<20;++i)assert(act(loaded,{ActionKind::TalkCare,0}));assert(loaded.monsters[0].bond==70);
 assert(act(loaded,{ActionKind::Feed,0}));assert(loaded.monsters[0].bond==70&&careMeters(loaded.monsters[0]).hunger>careMeters(s.monsters[0]).hunger);
 assert(rebaseCalendar(loaded,loaded.wallMinute+1440,loaded.elapsedSecond));assert(act(loaded,{ActionKind::TalkCare,0})&&loaded.monsters[0].bond==70);
 assert(advanceCalendarMinute(loaded,loaded.wallMinute,loaded.wallMinute+1440,loaded.elapsedSecond+60));for(unsigned i=0;i<100;++i)assert(act(loaded,{ActionKind::TalkCare,0}));assert(loaded.monsters[0].bond==80);
 for(unsigned day=2;day<4;++day){assert(advanceCalendarMinute(loaded,loaded.wallMinute,loaded.wallMinute+1440,loaded.elapsedSecond+60));for(unsigned i=0;i<100;++i)assert(act(loaded,{ActionKind::TalkCare,0}));assert(loaded.monsters[0].bond==60+10*(day+1));}assert(loaded.monsters[0].bond==100&&validateState(loaded));
 // Clock corruption must be rejected rather than interpreted as a free allowance.
 auto corrupt=s;corrupt.monsters[0].masterAwayAwakeMinutes=0xaf000000;sealState(corrupt);assert(!validateState(corrupt));corrupt=s;corrupt.monsters[0].masterAwayAwakeMinutes=0xa0f00000;sealState(corrupt);assert(!validateState(corrupt));
 puts("PASS existing overall affection: max10/day, spam and reload capped, care bars still fill, clock relabel no refill, true daily renewal, minimum4 days60-to100, existing save preserved, invalid counters rejected");
}
