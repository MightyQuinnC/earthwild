#include "../ui/companion_motion.hpp"
#include "../runtime/screen_policy.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){
 using namespace hw;assert(screenIdleMode(14999,false)==ScreenIdleMode::Bright);assert(screenIdleMode(15000,false)==ScreenIdleMode::Dim);assert(screenIdleMode(59999,false)==ScreenIdleMode::Dim);assert(screenIdleMode(60000,false)==ScreenIdleMode::Sleep);assert(screenIdleMode(360000,true)==ScreenIdleMode::Bright);assert(screenIdleMode(0,false)==ScreenIdleMode::Bright);
 for(unsigned t=0;t<6000;++t){const auto p=hearthwild::companionIdleMotion(t,0);assert(std::abs(p.angle)<=80&&std::abs(p.lift)<=2&&p.scale>=.986f&&p.scale<=1.0141f);if((t>=1200&&t<3200)||t>=3600)assert(p.angle==0&&p.lift==0&&p.scale==1&&!p.jiggle);}
 assert(hearthwild::companionIdleMotion(900,0).angle<0);assert(hearthwild::companionIdleMotion(3400,0).jiggle);assert(!hearthwild::companionIdleMotion(2500,0).jiggle&&hearthwild::companionIdleMotion(2500,1).jiggle);
 puts("PASS 2x idle motion timing, bounded sprite transforms, neutral pause windows/staggered jiggle; 15-second dim, 60-second sleep, interaction restore and busy/update inhibition");
}
