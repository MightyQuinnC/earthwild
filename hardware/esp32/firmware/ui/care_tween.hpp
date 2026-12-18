#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
namespace hw {
using CareValues=std::array<unsigned,4>; // Food, Play, Affection, Talk, in thousandths.
struct CareTween {
 std::uint64_t id=0;std::uint32_t start=0,duration=0;CareValues from{},to{};bool valid=false;
 CareValues sample(std::uint32_t now)const{const auto elapsed=std::min<std::uint32_t>(now-start,duration);CareValues result=to;if(duration)for(unsigned i=0;i<4;++i)result[i]=static_cast<unsigned>(std::int64_t(from[i])+(std::int64_t(to[i])-from[i])*elapsed/duration);return result;}
 void begin(std::uint64_t pet,std::uint32_t now,unsigned ms,CareValues a,CareValues b){id=pet;start=now;duration=ms;from=a;to=b;valid=true;}
 bool moving(std::uint32_t now)const{return valid&&std::uint32_t(now-start)<duration;}
};
}
