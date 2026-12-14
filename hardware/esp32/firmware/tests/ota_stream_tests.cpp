#include "../runtime/ota_stream.hpp"
#include <cassert>
#include <vector>
#include <cstdio>
int main(){
 for(unsigned size:{0u,1u,3u,255u,256u,257u,4095u,4096u}){std::vector<unsigned char> input(size),out;for(unsigned i=0;i<size;++i)input[i]=(i*73+19)%256;unsigned calls=0;assert(hw::writeOtaChunk(input.data(),input.size(),[&](const unsigned char* page,std::size_t n){assert(page!=input.data()&&n&&n<=256);assert((reinterpret_cast<std::uintptr_t>(page)&3)==0);out.insert(out.end(),page,page+n);++calls;return true;}));assert(out==input&&calls==(size+255)/256);}
 unsigned char input[4096]{};unsigned calls=0;assert(!hw::writeOtaChunk(input,sizeof(input),[&](const unsigned char*,std::size_t){return ++calls<3;}));assert(calls==3);assert(!hw::writeOtaChunk(nullptr,1,[](const unsigned char*,std::size_t){return true;}));
 puts("PASS aligned page writes preserve payload for partial/full chunks; failed writes stop, invalid input rejected");
}
