#include "../board/side_buttons.hpp"
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <initializer_list>
using hw::buttons::Action;using hw::buttons::SideA;
int main(){
 SideA key;assert(key.press(0,false)==Action::Wake);assert(key.held(1999000)==Action::None&&key.release(1999001)==Action::None);assert(key.release(2000000)==Action::None);
 key.press(3000000,false);assert(key.held(4999999)==Action::None&&key.held(5000000)==Action::TalkStart);assert(key.release(5005000)==Action::TalkEnd);key.press(10);
 assert(key.held(2000009)==Action::None);assert(key.release(2000009)==Action::Tap);assert(key.release(2000010)==Action::None);
 key.press(4000000);assert(key.held(5999999)==Action::None);assert(key.held(6000000)==Action::TalkStart);assert(key.held(9000000)==Action::None);assert(key.release(9000001)==Action::TalkEnd);assert(key.release(9000010)==Action::None);
 // A delayed consumer cannot reinterpret a long hold as an A tap on release.
 key.press(10000000);assert(key.release(12000000)==Action::TalkEnd);key.press(13000000);key.press(14000000);assert(key.held(15000000)==Action::TalkStart);key.cancel();assert(key.release(16000000)==Action::None);
 // Edges at1999/2000/2005ms can precede the next held poll. A long release
 // reports only its finished intent, never a late capture or accidental A tap.
 for(bool awake:{false,true})for(unsigned ms:{1999u,2000u,2005u}){assert(key.press(20000000,awake)==(awake?Action::None:Action::Wake));assert(key.held(21990000)==Action::None);assert(key.release(20000000ull+ms*1000)==(ms<2000?(awake?Action::Tap:Action::None):Action::TalkEnd));assert(key.held(23000000)==Action::None&&key.release(23000001)==Action::None);}
 const auto nearWrap=UINT64_MAX-1000000;key.press(nearWrap);assert(key.held(999998)==Action::None);assert(key.held(999999)==Action::TalkStart);assert(key.release(1000000)==Action::TalkEnd);
 for(unsigned i=0;i<10000;++i){const std::uint64_t t=20000000ull+i*4000000ull;const bool awake=i%3!=0;assert(key.press(t,awake)==(awake?Action::None:Action::Wake));assert(key.held(t+1999999)==Action::None);if(i&1){assert(key.held(t+2000000)==Action::TalkStart);assert(key.release(t+3000000)==Action::TalkEnd);}else assert(key.release(t+50000)==(awake?Action::Tap:Action::None));}
 puts("PASS side A: awake/dark exact2s talk threshold, wake-only short release, short A, one begin/end per hold, no tap after long/cancel/delayed release, clock wrap and10000 repeated gestures");
}
