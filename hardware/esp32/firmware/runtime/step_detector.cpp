#include "step_detector.hpp"
#include <cmath>
namespace hw {
void StepDetector::reset() { baseline_=1;peak_=0;previous_=lastStep_=0;warmup_=0;armed_=started_=false; }
bool StepDetector::sample(float x,float y,float z,std::uint64_t ms) {
  if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)) return false;
  const float magnitude=std::sqrt(x*x+y*y+z*z);
  if(magnitude<0.1f||magnitude>4.0f) return false;
  if(started_ && ms<=previous_) return false;
  if(started_ && ms-previous_>300) { ++gaps_; reset(); }
  previous_=ms; started_=true;
  baseline_=warmup_?baseline_+0.06f*(magnitude-baseline_):magnitude;
  if(warmup_<25) { ++warmup_; return false; }
  const float pulse=magnitude-baseline_;
  if(!armed_ && pulse>0.12f && (!lastStep_||ms-lastStep_>=320)) { armed_=true;peak_=pulse; }
  if(!armed_) return false;
  if(pulse>peak_) peak_=pulse;
  if(pulse<0.015f) {
    armed_=false;
    if(peak_>=0.12f && peak_<1.8f && (!lastStep_||ms-lastStep_>=320)) {lastStep_=ms;return true;}
  }
  return false;
}
}
