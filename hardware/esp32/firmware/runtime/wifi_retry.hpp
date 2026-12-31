#pragma once
#include <cstdint>
namespace hw {
// Called under the network status lock. No credentials or game data here.
enum class WifiJoinAction { Wait, Connect, Reset };
struct WifiRetry {
 std::int64_t nextMs=0,startedMs=0;
 unsigned failures=0;
 bool inFlight=false;
 bool due(std::int64_t now)const{return !inFlight&&now>=nextMs;}
 bool expired(std::int64_t now)const{return inFlight&&now-startedMs>=20000;}
 void started(std::int64_t now){inFlight=true;startedMs=now;}
 void connected(){inFlight=false;failures=0;nextMs=0;}
 void disconnected(std::int64_t now){inFlight=false;if(failures<4)++failures;const unsigned delays[]={5,10,20,30};nextMs=now+1000*delays[failures?failures-1:0];}
 WifiJoinAction poll(std::int64_t now){if(expired(now)){disconnected(now);return WifiJoinAction::Reset;}if(due(now)){started(now);return WifiJoinAction::Connect;}return WifiJoinAction::Wait;}
 void manual(){inFlight=false;nextMs=0;failures=0;}
};
}
