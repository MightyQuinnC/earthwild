#pragma once
#include "qmi_fifo.hpp"
namespace hw {
// Acceleration-only fallback: gyro/temperature failures must not discard steps.
class LiveAccel {
 std::uint32_t timestamp_=0;bool seen_=false,gap_=true;
public:
 void reset(){timestamp_=0;seen_=false;gap_=true;}
 bool sample(MotionIo io,BufferedAccel& out){
  std::uint8_t ready=0,t[3]{},a[6]{};
  if(!io.read(io.context,0x2e,&ready,1)){gap_=true;return false;}
  if(!(ready&1))return false;
  if(!io.read(io.context,0x30,t,3)||!io.read(io.context,0x35,a,6)){gap_=true;return false;}
  const auto stamp=std::uint32_t(t[0])|(std::uint32_t(t[1])<<8)|(std::uint32_t(t[2])<<16);
  if(seen_&&stamp==timestamp_)return false;
  auto word=[&](unsigned i){return static_cast<std::int16_t>(unsigned(a[i])|(unsigned(a[i+1])<<8));};
  const auto x=word(0),y=word(2),z=word(4);const auto m=std::int64_t(x)*x+std::int64_t(y)*y+std::int64_t(z)*z;
  if(m<671088||m>1073741824ll){gap_=true;return false;}
  out={x,y,z,io.now(io.context),gap_};timestamp_=stamp;seen_=true;gap_=false;return true;
 }
};
// Retry missing/stalled acquisition, never merely because a person is still.
class MotionRecovery {
 std::int64_t last_=0,next_=0;
public:
 void started(std::int64_t now){last_=now;next_=now+5000000;}
 void received(std::int64_t now){last_=now;}
 bool due(std::int64_t now,bool paused)const{return !paused&&now>=next_&&now-last_>=5000000;}
 void attempted(std::int64_t now){next_=now+30000000;}
 bool fresh(std::int64_t now)const{return now-last_<5000000;}
};
}
