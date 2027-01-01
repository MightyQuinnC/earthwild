#include "../board/side_buttons.hpp"
#include <cassert>
#include <cstdio>
#include <cstdint>
using hw::buttons::Action;using hw::buttons::SideA;
int main(){
 SideA key;assert(key.press(0,false)==Action::Wake);assert(key.held(3000000)==Action::None&&key.release(3000001)==Action::None);assert(key.release(0)==Action::None);key.press(10);
 assert(key.held(2000009)==Action::None);assert(key.release(2000009)==Action::Tap);assert(key.release(2000010)==Action::None);
 key.press(4000000);assert(key.held(5999999)==Action::None);assert(key.held(6000000)==Action::TalkStart);assert(key.held(9000000)==Action::None);assert(key.release(9000001)==Action::TalkEnd);assert(key.release(9000010)==Action::None);
 // A delayed consumer cannot reinterpret a long hold as an A tap on release.
 key.press(10000000);assert(key.release(12000000)==Action::None);key.press(13000000);key.press(14000000);assert(key.held(15000000)==Action::TalkStart);key.cancel();assert(key.release(16000000)==Action::None);
 const auto nearWrap=UINT64_MAX-1000000;key.press(nearWrap);assert(key.held(999998)==Action::None);assert(key.held(999999)==Action::TalkStart);assert(key.release(1000000)==Action::TalkEnd);
 for(unsigned i=0;i<10000;++i){const std::uint64_t t=20000000ull+i*4000000ull;key.press(t);assert(key.held(t+1999999)==Action::None);if(i&1){assert(key.held(t+2000000)==Action::TalkStart);assert(key.release(t+3000000)==Action::TalkEnd);}else assert(key.release(t+50000)==Action::Tap);}
 puts("PASS side A: exact2s talk threshold, short A, one begin/end per hold, no tap after long/cancel/delayed release, clock wrap and10000 repeated gestures");
}
