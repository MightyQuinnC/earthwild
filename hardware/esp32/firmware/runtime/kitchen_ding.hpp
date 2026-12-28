#pragma once
#include "pcm_wave.hpp"
#include <algorithm>
namespace hw {
// One appliance-style bell strike, not a melody. Streamed from tiny modal
// parameters: no recorded sample, allocation or per-sample transcendental work.
class KitchenDing {
public:
 static constexpr unsigned rate=16000,total=10400;
 unsigned samples()const{return total;}
 std::int16_t sample(unsigned n)const{
  if(n>=total)return 0;
  const auto left=total-1-n;
  const auto env=unsigned(std::uint64_t(left)*left*1024/(std::uint64_t(total-1)*(total-1)));
  const auto e2=env*env/1024,e3=e2*env/1024;
  const auto phase=[n](unsigned hz){return std::uint32_t(std::uint64_t(n)*hz*(1ull<<32)/rate);};
  const auto tone=(std::int64_t(pcm::wave(phase(1400)))*2100*env+std::int64_t(pcm::wave(phase(2940)))*650*e2+std::int64_t(pcm::wave(phase(4480)))*200*e3)/(32768ll*1024);
  return std::int16_t(tone*std::min(64u,n)/64);
 }
};
}
