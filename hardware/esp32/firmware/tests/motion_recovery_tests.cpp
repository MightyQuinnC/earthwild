#include "../board/motion_recovery.hpp"
#include "../runtime/step_detector.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
struct Sensor {unsigned stamp=1,reads=0;std::int64_t now=0;bool fail=false,ready=true;int x=0,y=0,z=8192;};
hw::MotionIo io(Sensor&s){return {&s,[](void*c,std::uint8_t r,std::uint8_t*p,std::size_t n){auto&s=*static_cast<Sensor*>(c);++s.reads;if(s.fail)return false;
 if(r==0x2e){assert(n==1);*p=s.ready?1:2;return true;}
 if(r==0x30){assert(n==3);p[0]=s.stamp;p[1]=s.stamp>>8;p[2]=s.stamp>>16;return true;}
 assert(r==0x35&&n==6);int i=0;for(int v:{s.x,s.y,s.z}){p[i++]=v&255;p[i++]=(v>>8)&255;}return true;
 },[](void*,std::uint8_t,std::uint8_t){assert(false);return false;},[](void*,unsigned){},[](void*c){return static_cast<Sensor*>(c)->now;}};}
int main(){
 hw::MotionRecovery recovery;recovery.started(100);assert(!recovery.due(4999999,false));assert(recovery.due(5000100,false));assert(!recovery.due(5000100,true));recovery.attempted(5000100);assert(!recovery.due(6000100,false));assert(recovery.due(35000100,false));
 for(std::int64_t t=0;t<120000000;t+=16000){recovery.received(t);assert(!recovery.due(t,false));}
 recovery.started(200000000);assert(!recovery.due(200000001,false));
 Sensor s;hw::LiveAccel live;hw::BufferedAccel out;assert(live.sample(io(s),out)&&out.gap&&out.z==8192);assert(!live.sample(io(s),out));++s.stamp;s.ready=false;assert(!live.sample(io(s),out));s.ready=true;s.fail=true;assert(!live.sample(io(s),out));s.fail=false;assert(live.sample(io(s),out)&&out.gap);
 ++s.stamp;s.z=0;assert(!live.sample(io(s),out));s.z=8192;assert(live.sample(io(s),out)&&out.gap);s.stamp=0xffffff;assert(live.sample(io(s),out));s.stamp=0;assert(live.sample(io(s),out));
 live.reset();hw::StepDetector detector;unsigned steps=0;
 for(unsigned ms=0;ms<120000;ms+=20){s.now=ms*1000;s.stamp++;s.z=int(8192*(1+.25*std::sin(ms*6.283185307/500)));assert(live.sample(io(s),out));if(out.gap)detector.reset();if(detector.sample(out.x/8192.f,out.y/8192.f,out.z/8192.f,out.us/1000))++steps;}
 assert(steps>220&&steps<245);puts("PASS acceleration-only live fallback walking without gyro/temp; missing/stalled sensor bounded retry, healthy stillness, paused sleep, invalid samples, duplicate/wrapped timestamps and read failures");
}
