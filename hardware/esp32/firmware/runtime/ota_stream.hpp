#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace hw {
// Called only by the internal-stack flash writer. One flash page in DRAM
// avoids the driver's 32-byte slow path for buffers received into PSRAM.
template<class Writer> bool writeOtaChunk(const std::uint8_t* input,std::size_t size,Writer&& write){
 if(!input&&size)return false;
 alignas(4) std::uint8_t page[256];
 for(std::size_t offset=0;offset<size;){const auto n=size-offset<sizeof(page)?size-offset:sizeof(page);std::memcpy(page,input+offset,n);if(!write(page,n))return false;offset+=n;}
 return true;
}
}
