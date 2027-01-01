#pragma once
#include <cstdint>
namespace hw::buttons {
constexpr std::uint64_t talkHoldUs=2000000;
enum class Action : unsigned char { None,Tap,TalkStart,TalkEnd,Wake };
// The board supplies debounced edges and the original edge timestamps. A hold
// consumes its tap, fires once, and never starts capture after the user releases.
// A dark-screen press wakes immediately while retaining its hold timer. Its
// short release is wake-only; continuing for two seconds remains a Talk intent.
class SideA {
 bool down_=false,started_=false,wakeOnlyTap_=false;
 std::uint64_t since_=0;
public:
 Action press(std::uint64_t now,bool awake=true){if(down_)return Action::None;down_=true;started_=false;wakeOnlyTap_=!awake;since_=now;return awake?Action::None:Action::Wake;}
 Action held(std::uint64_t now){if(down_&&!started_&&now-since_>=talkHoldUs){started_=true;return Action::TalkStart;}return Action::None;}
 // An edge can arrive between the threshold and the next held() poll. Report
 // that long intent as an end, never a tap or a new capture after release. The
 // application explains that the user must hold until its actual ready cue.
 Action release(std::uint64_t now){if(!down_)return Action::None;const auto result=started_||now-since_>=talkHoldUs?Action::TalkEnd:wakeOnlyTap_?Action::None:Action::Tap;cancel();return result;}
 void cancel(){down_=started_=wakeOnlyTap_=false;since_=0;}
};
}
