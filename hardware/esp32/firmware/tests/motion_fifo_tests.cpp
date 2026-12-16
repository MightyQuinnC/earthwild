#include "../board/qmi_fifo.hpp"
#include "../runtime/step_detector.hpp"
#include <vector>
#include <cstring>
#include <cassert>
#include <cmath>
#include <cstdio>
struct Fake{std::uint8_t registers[256]{};std::vector<std::uint8_t> bytes;std::int64_t now=1000000;bool readFail=false,timeout=false,overflow=false;unsigned resumes=0;void add(int x,int y,int z){for(int v:{x,y,z}){bytes.push_back(v&255);bytes.push_back((v>>8)&255);}}};
hw::MotionIo ops(Fake&f){return {&f,[](void*c,std::uint8_t reg,std::uint8_t*p,std::size_t n){auto&f=*static_cast<Fake*>(c);if(f.readFail)return false;if(reg==0x15){assert(n==2);const auto count=f.bytes.size()/2;p[0]=count&255;p[1]=((count>>8)&3)|(count?0x10:0)|(f.overflow?0x20:0);return true;}if(reg==0x17){assert(n==f.bytes.size());std::memcpy(p,f.bytes.data(),n);f.bytes.clear();f.overflow=false;return true;}std::memcpy(p,f.registers+reg,n);return true;},[](void*c,std::uint8_t reg,std::uint8_t value){auto&f=*static_cast<Fake*>(c);f.registers[reg]=value;if(reg==0x0a){if(value==4)f.bytes.clear();f.registers[0x2d]=(value&&!f.timeout)?0x80:0;}if(reg==0x14&&value==0x0e)++f.resumes;return true;},[](void*c,unsigned ms){static_cast<Fake*>(c)->now+=ms*1000;},[](void*c){return static_cast<Fake*>(c)->now;}};}
unsigned walk(unsigned interval){Fake f;hw::MotionFifo fifo;assert(fifo.begin(ops(f))&&!fifo.healthy());hw::StepDetector detector;unsigned steps=0,frame=0;hw::BufferedAccel samples[64];for(unsigned ms=interval;ms<=120000;ms+=interval){while((frame+1)*16<=ms){++frame;f.add(0,0,int(8192*(1+.25*std::sin(frame*16*6.283185307/500))));}f.now=1000000+ms*1000;for(;;){unsigned n=fifo.drain(samples,64);for(unsigned i=0;i<n;++i){if(samples[i].gap)detector.reset();if(detector.sample(samples[i].x/8192.f,samples[i].y/8192.f,samples[i].z/8192.f,samples[i].us/1000))++steps;}if(n<64)break;}}assert(fifo.healthy());return steps;}
int main(){const auto fast=walk(20),sleep=walk(200);assert(fast>220&&fast<245&&sleep==fast);
 Fake f;hw::MotionFifo fifo;assert(fifo.begin(ops(f)));f.now+=200000;for(unsigned i=0;i<12;++i)f.add(0,0,8192);hw::BufferedAccel out[64];assert(fifo.drain(out,64)==12&&out[0].gap&&fifo.healthy());for(unsigned i=1;i<12;++i)assert(out[i].us-out[i-1].us==16000);assert(fifo.drain(out,64)==0);
 f.now+=200000;f.overflow=true;for(unsigned i=0;i<12;++i)f.add(0,0,8192);assert(fifo.drain(out,64)==12&&out[0].gap);
 f.readFail=true;for(unsigned i=0;i<3;++i)fifo.drain(out,64);assert(!fifo.enabled()&&!fifo.healthy()&&f.registers[0x14]==0);
 Fake t;assert(fifo.begin(ops(t)));t.timeout=true;t.add(0,0,8192);assert(!fifo.drain(out,64)&&t.registers[0x0a]==0&&t.registers[0x14]==0x0e&&!fifo.healthy());
 Fake invalid;assert(fifo.begin(ops(invalid)));for(unsigned k=0;k<3;++k){invalid.now+=200000;invalid.add(-32768,-32768,-32768);assert(!fifo.drain(out,64));}assert(!fifo.enabled());
 Fake full;assert(fifo.begin(ops(full)));full.now+=2000000;for(unsigned i=0;i<128;++i)full.add(0,0,8192);assert(fifo.drain(out,64)==64);const auto at=out[63].us;assert(fifo.drain(out,64)==64&&out[0].us==at+16000);
 puts("PASS actual FIFO register/CTRL9 protocol, same 120-second walking count awake/batched, ordered 16ms timestamps, overflow gaps, bounded backlog, read/handshake/invalid-data cleanup and safe polling fallback");}
