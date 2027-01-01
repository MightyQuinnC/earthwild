#include "../ui/companion_motion.hpp"
#include "../runtime/screen_policy.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){
 using namespace hw;assert(screenIdleMode(14999,false)==ScreenIdleMode::Bright);assert(screenIdleMode(15000,false)==ScreenIdleMode::Dim);assert(screenIdleMode(29999,false)==ScreenIdleMode::Dim);assert(screenIdleMode(30000,false)==ScreenIdleMode::Sleep);assert(screenIdleMode(360000,true)==ScreenIdleMode::Bright);assert(screenIdleMode(0,false)==ScreenIdleMode::Bright);
 for(unsigned slot=0;slot<3;++slot)for(unsigned t=0;t<600000;t+=17){const auto p=hearthwild::companionIdleMotion(t,slot);assert(p.angle==0&&p.lift==0&&p.scale==1&&!p.jiggle);}
 puts("PASS stationary companion idle poses over ten minutes; 15-second dim, 30-second sleep, interaction restore and busy/update inhibition");
}
