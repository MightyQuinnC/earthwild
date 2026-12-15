#include "../runtime/step_inbox.hpp"
#include "../runtime/step_detector.hpp"
#include <cassert>
#include <cmath>
#include <thread>
#include <cstdio>
int main(){
 hw::StepDetector detector;hw::StepInbox inbox;unsigned detected=0,accepted=0;
 // Continuous sensor data while a simulated renderer withholds gameplay
 // consumption for seconds at a time. Rendering must not own sampling.
 for(unsigned ms=0;ms<20000;ms+=20){
  if(detector.sample(0,0,1.0f+0.25f*std::sin(ms*6.2831853f/600.0f),ms)){inbox.credit();++detected;}
  if(ms&&ms%5000==0){const auto batch=inbox.pending();assert(batch>0);inbox.credit();++detected;inbox.accept(batch);accepted+=batch;assert(inbox.pending()==1);}
 }
 assert(detected>25);accepted+=inbox.pending();inbox.accept(inbox.pending());assert(accepted==detected&&!inbox.pending());
 inbox.credit();const auto retry=inbox.pending();assert(retry==1);inbox.credit();assert(inbox.pending()==2);inbox.accept(retry);assert(inbox.pending()==1);inbox.accept(1);
 std::atomic<bool> done{false};std::thread producer([&](){for(unsigned i=0;i<100000;++i)inbox.credit();done=true;});unsigned drained=0;
 while(!done||inbox.pending()){const auto batch=inbox.pending();if(batch){inbox.accept(batch);drained+=batch;}}
 producer.join();assert(drained==100000&&!inbox.pending());
 puts("PASS continuous motion during stalled GUI, failed-credit retry, arrivals during transactions and concurrent exact-count handoff");
}
