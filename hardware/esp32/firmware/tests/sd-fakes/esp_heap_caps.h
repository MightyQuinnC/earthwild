#pragma once
#include <cstdlib>
constexpr int MALLOC_CAP_DMA=1,MALLOC_CAP_INTERNAL=2;
extern bool hw_dma_fail;
inline void* heap_caps_malloc(unsigned n,int){return hw_dma_fail?nullptr:std::malloc(n);}
