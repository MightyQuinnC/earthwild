#pragma once
#include <atomic>
#include <cstdint>
namespace hw {
// One sensor producer and one transactional gameplay consumer. New sensor
// credits arriving during a game/save operation remain in the inbox.
class StepInbox {
 std::atomic<std::uint32_t> count_{0};
public:
 void credit(){auto n=count_.load();while(n<1000000&&!count_.compare_exchange_weak(n,n+1)){} }
 std::uint32_t pending()const{return count_.load();}
 void accept(std::uint32_t count){count_.fetch_sub(count);}
};
}
