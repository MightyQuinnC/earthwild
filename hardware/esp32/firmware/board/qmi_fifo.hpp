#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
namespace hw {
// QMI8658 FIFO/CTRL9 sequence follows QST's datasheet and Waveshare SensorLib.
// A register adapter makes the real protocol and failure cleanup host-testable.
struct MotionIo {void* context;bool(*read)(void*,std::uint8_t,std::uint8_t*,std::size_t);bool(*write)(void*,std::uint8_t,std::uint8_t);void(*delay)(void*,unsigned);std::int64_t(*now)(void*);};
struct BufferedAccel {std::int16_t x,y,z;std::int64_t us;bool gap;};
class MotionFifo {
 MotionIo io_{};std::uint8_t bytes_[1536]{},old8_=0;unsigned count_=0,next_=0,errors_=0;bool enabled_=false,healthy_=false,gap_=true;std::int64_t first_=0,last_=0,received_=0;
 bool read(std::uint8_t reg,std::uint8_t* data,std::size_t n){return io_.read(io_.context,reg,data,n);}
 bool write(std::uint8_t reg,std::uint8_t value){return io_.write(io_.context,reg,value);}
 bool command(std::uint8_t value){
  if(!write(0x0a,value))return false;
  bool done=false;for(unsigned n=0;n<25;++n){std::uint8_t v=0;if(!read(0x2d,&v,1))break;if(v&0x80){done=true;break;}io_.delay(io_.context,1);}
  // Always attempt ACK, even if the completion flag timed out.
  if(!write(0x0a,0))return false;
  bool clear=false;for(unsigned n=0;n<25;++n){std::uint8_t v=0;if(!read(0x2d,&v,1))break;if(!(v&0x80)){clear=true;break;}io_.delay(io_.context,1);}
  return done&&clear;
 }
 void failure(){healthy_=false;gap_=true;count_=next_=0;if(++errors_>=3)stop();}
 bool fetch(){
  std::uint8_t status[2]{};if(!read(0x15,status,2)){failure();return false;}
  if(!(status[1]&0x10)){if(io_.now(io_.context)-received_>500000){received_=io_.now(io_.context);failure();}return false;}
  const bool overflow=status[1]&0x20;
  if(!command(0x05)){write(0x14,0x0e);failure();return false;}
  // Freeze before reading the count, so a new sample cannot split the batch.
  bool ok=read(0x15,status,2);const unsigned n=2u*(unsigned(status[0])|((status[1]&3u)<<8));
  ok=ok&&n&&n<=sizeof(bytes_)&&n%6==0;if(ok)ok=read(0x17,bytes_,n);
  const bool resumed=write(0x14,0x0e);if(!ok||!resumed){failure();return false;}
  const auto now=io_.now(io_.context);count_=n/6;next_=0;
  const auto expected=last_+std::int64_t(count_)*16000;
  const bool lost=overflow||!last_||now-expected>100000||expected-now>32000;
  first_=lost?now-std::int64_t(count_-1)*16000:last_+16000;
  if(last_&&first_<=last_){failure();return false;}
  gap_=gap_||lost;received_=now;return true;
 }
public:
 bool begin(MotionIo io){io_=io;enabled_=healthy_=false;count_=next_=errors_=0;last_=0;gap_=true;received_=io_.now(io_.context);
  if(!read(0x09,&old8_,1)||!write(0x09,old8_|0x80)||!command(0x04)||!write(0x14,0x0e)||!write(0x13,16)){stop();return false;}
  std::uint8_t mode=0;if(!read(0x14,&mode,1)||(mode&0x0f)!=0x0e){stop();return false;}enabled_=true;return true;
 }
 void stop(){write(0x14,0);write(0x09,old8_);enabled_=healthy_=false;count_=next_=0;gap_=true;}
 bool enabled()const{return enabled_;}bool healthy()const{return enabled_&&healthy_;}
 unsigned drain(BufferedAccel* out,unsigned capacity){if(!enabled_||!out||!capacity)return 0;if(next_>=count_&&!fetch())return 0;unsigned used=0;
  while(next_<count_&&used<capacity){const unsigned index=next_++,o=index*6;auto word=[&](unsigned p){return static_cast<std::int16_t>(unsigned(bytes_[p])|(unsigned(bytes_[p+1])<<8));};const auto x=word(o),y=word(o+2),z=word(o+4);const auto at=first_+std::int64_t(index)*16000;
   const auto magnitude=std::int64_t(x)*x+std::int64_t(y)*y+std::int64_t(z)*z;
   if(magnitude<671088||magnitude>1073741824ll||(x==INT16_MIN&&y==INT16_MIN&&z==INT16_MIN)){gap_=true;continue;}
   if(at<=last_){gap_=true;continue;}out[used++]={x,y,z,at,gap_};gap_=false;last_=at;healthy_=true;errors_=0;
  }if(!used&&next_>=count_)failure();return used;
 }
};
}
