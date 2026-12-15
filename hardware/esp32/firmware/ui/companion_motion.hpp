#pragma once
#include <cmath>
#include <cstdint>
namespace hearthwild {
struct IdleMotion {int angle=0,lift=0;float scale=1;bool jiggle=false;};
// Twice the old idle frequency, then a real pause, a quick jiggle and rest.
// Per-companion offsets keep the team from performing in lockstep.
inline IdleMotion companionIdleMotion(std::uint32_t now,unsigned slot){
 const unsigned phase=(std::uint64_t(now)+slot*997u)%6000u;IdleMotion p;
 if(phase<1200){
  const double envelope=std::sin(phase*3.141592653589793/1200.0);
  p.angle=std::sin(phase*.004+slot)*12*envelope;
  p.scale=1+std::sin(phase*.004+slot)*.014*envelope;
  p.lift=std::sin(phase*.006+slot)*2*envelope;
 }else if(phase>=3200&&phase<3600){
  const unsigned t=phase-3200;const double envelope=std::sin(t*3.141592653589793/400.0);
  p.angle=std::sin(t*.024)*80*envelope;p.jiggle=true;
 }
 return p;
}
}
