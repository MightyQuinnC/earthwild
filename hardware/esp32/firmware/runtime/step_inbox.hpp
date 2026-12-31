#pragma once
#include <atomic>
#include <algorithm>
#include <cstdint>
namespace hw {
// The epoch invalidates old consumer tickets when an update pauses/resumes.
// Concurrent fresh credits survive acceptance of an earlier ticket.
class StepInbox {
 static constexpr std::uint64_t countMask=0xffffffffull,pausedBit=1ull<<63,epochStep=1ull<<32;
 std::atomic<std::uint64_t> state_{0};
public:
 struct Ticket {std::uint64_t state;std::uint32_t count()const{return state&countMask;}};
 void credit(){auto n=state_.load();while(!(n&pausedBit)&&(n&countMask)<1000000&&!state_.compare_exchange_weak(n,n+1)){} }
 Ticket snapshot()const{return {state_.load()};}
 std::uint32_t pending()const{return snapshot().count();}
 void accept(Ticket ticket){auto n=state_.load();while((n&~countMask)==(ticket.state&~countMask)){const auto amount=std::min<std::uint64_t>(n&countMask,ticket.count());if(state_.compare_exchange_weak(n,n-amount))return;}}
 void accept(std::uint32_t count){auto ticket=snapshot();ticket.state=(ticket.state&~countMask)|count;accept(ticket);}
 void setPaused(bool paused){auto n=state_.load();for(;;){if(bool(n&pausedBit)==paused)return;const auto next=((n+epochStep)&~(countMask|pausedBit))|(paused?pausedBit:0);if(state_.compare_exchange_weak(n,next))return;}}
};
}
