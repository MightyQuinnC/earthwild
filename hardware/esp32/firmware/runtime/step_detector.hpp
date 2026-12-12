#pragma once
#include <cstdint>
namespace hw {
// Orientation independent software detector; acceleration input is in g.
// Physical accuracy and thresholds must be measured on the delivered board.
class StepDetector {
public:
  bool sample(float x,float y,float z,std::uint64_t milliseconds);
  void reset();
  std::uint32_t gaps() const { return gaps_; }
private:
  float baseline_=1, peak_=0;
  std::uint64_t previous_=0,lastStep_=0;
  std::uint32_t gaps_=0;
  unsigned warmup_=0;
  bool armed_=false, started_=false;
};
}
