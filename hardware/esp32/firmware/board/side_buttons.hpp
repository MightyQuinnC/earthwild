#pragma once
#include <cstdint>
namespace hw::buttons {
constexpr std::uint64_t talkHoldUs=2000000;
enum class Action : unsigned char { None,Tap,TalkStart,TalkEnd,Wake };
// The board supplies debounced edges and the original edge timestamps. A hold
// consumes its tap, fires once, and never starts capture after the user releases.
class SideA {
 bool down_=false,started_=false;
 std::uint64_t since_=0;
public:
 Action press(std::uint64_t now,bool awake=true){if(!awake){cancel();return Action::Wake;}if(!down_){down_=true;started_=false;since_=now;}return Action::None;}
 Action held(std::uint64_t now){if(down_&&!started_&&now-since_>=talkHoldUs){started_=true;return Action::TalkStart;}return Action::None;}
 Action release(std::uint64_t now){if(!down_)return Action::None;const auto result=started_?Action::TalkEnd:now-since_<talkHoldUs?Action::Tap:Action::None;cancel();return result;}
 void cancel(){down_=started_=false;since_=0;}
};
}
