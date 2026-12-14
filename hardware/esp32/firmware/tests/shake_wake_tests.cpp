#include "../runtime/screen_policy.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){hw::ShakeWake s;
 for(unsigned t=2000;t<20000;t+=20){const float phase=t*0.012f;assert(!s.sample(.3f*std::sin(phase),.2f*std::cos(phase),1+.6f*std::sin(phase),t));}
 s.reset();assert(!s.sample(0,0,1,22000));assert(!s.sample(3,0,1,22020));assert(!s.sample(3,0,1,22060));assert(s.sample(-3,0,1,22120));assert(!s.sample(3,0,1,22220));
 s.reset();assert(!s.sample(0,0,1,25000));assert(!s.sample(3,0,1,25020));assert(!s.sample(-3,0,1,25040));
 assert(!s.sample(0,0,1,27000));assert(!s.sample(NAN,0,1,27020));assert(!s.sample(3,0,1,27040));assert(!s.sample(-3,0,1,27030));
 puts("PASS ordinary gait, deliberate opposing shake, debounce, single short jolt, gap and invalid sensor samples");}
