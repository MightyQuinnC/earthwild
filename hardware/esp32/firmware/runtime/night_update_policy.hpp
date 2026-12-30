#pragma once
#include <cstdint>
#include <algorithm>
namespace hw {
// The completed half-hour slot is persisted only after a successful check.
// Failed checks/downloads remain due and retry with a bounded backoff.
struct NightUpdatePolicy{
 std::uint64_t slot=~std::uint64_t(0),retryAt=0;unsigned failures=0;bool failedState=false;
 void observe(std::uint64_t next){if(slot!=next){slot=next;retryAt=0;failures=0;failedState=false;}}
 void failed(std::uint64_t now){if(failedState)return;static constexpr unsigned seconds[]={60,180,600,1800};retryAt=now+std::uint64_t(seconds[std::min(failures,3u)])*1000;++failures;failedState=true;}
 bool due(std::uint64_t now)const{return now>=retryAt;}
 void started(){failedState=false;}
 void complete(){retryAt=0;failures=0;failedState=false;}
};
}
