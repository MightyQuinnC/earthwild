#pragma once
#include <cmath>
#include <cstdint>
namespace hw {
// A deliberate pair of opposing, strong wrist impulses. Routine gait and
// sensor gaps must not repeatedly wake a dark watch. Inputs are acceleration in g.
class ShakeWake {
 float px_=0,py_=0,pz_=0,ix_=0,iy_=0,iz_=0;
 std::uint64_t previous_=0,impulse_=0,lastWake_=0;
 bool started_=false,armed_=false;
public:
 void reset(){started_=armed_=false;}
 bool sample(float x,float y,float z,std::uint64_t ms){
  if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)){reset();return false;}
  if(!started_||ms<=previous_||ms-previous_>250){px_=x;py_=y;pz_=z;previous_=ms;started_=true;armed_=false;return false;}
  float dx=x-px_,dy=y-py_,dz=z-pz_;px_=x;py_=y;pz_=z;previous_=ms;
  if(ms-lastWake_<1500)return false;
  const float power=dx*dx+dy*dy+dz*dz;if(power<4.0f)return false;
  if(armed_&&ms-impulse_>=80&&ms-impulse_<=650&&dx*ix_+dy*iy_+dz*iz_<-2.0f){lastWake_=ms;armed_=false;return true;}
  if(!armed_||ms-impulse_>650){ix_=dx;iy_=dy;iz_=dz;impulse_=ms;armed_=true;}
  return false;
 }
};
constexpr std::uint32_t screenDimMilliseconds=15000;
constexpr std::uint32_t screenIdleMilliseconds=30000;
enum class ScreenIdleMode { Bright, Dim, Sleep };
inline ScreenIdleMode screenIdleMode(std::uint32_t idle,bool busy){
 if(busy||idle<screenDimMilliseconds)return ScreenIdleMode::Bright;
 return idle<screenIdleMilliseconds?ScreenIdleMode::Dim:ScreenIdleMode::Sleep;
}
}
