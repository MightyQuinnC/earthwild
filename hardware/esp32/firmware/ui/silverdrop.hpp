#pragma once
#include "generated/mood-assets.h"
#include "asset_codec.hpp"
#include <array>
#include <algorithm>
namespace hearthwild::art {
// Silverdrop reuses Dewdrop's exact growth/mood pixels. Only a RAM palette
// conversion is cached; there are no additional flash sprite sheets.
struct SilverFrame{unsigned char* data=nullptr;lv_image_dsc_t image{};unsigned used=0;};
inline std::array<SilverFrame,15> silverFrames{};
inline unsigned silverAccess=0;
inline const lv_image_dsc_t* silverdrop(int stage,Mood mood=Mood::Happy){
 const unsigned row=stage<1?0:stage>3?2:stage-1,column=unsigned(mood)>4?4:unsigned(mood);auto& frame=silverFrames[row*5+column];frame.used=++silverAccess;if(frame.data)return &frame.image;
 const auto* source=monster_mood("GR05",row+1,Mood(column));if(!source||source->header.cf!=LV_COLOR_FORMAT_RGB565A8)return nullptr;
 const unsigned pixels=source->header.w*source->header.h,bytes=source->data_size;if(bytes>codec::runtime_bitmap_budget||codec::cached_bytes>codec::runtime_bitmap_budget-bytes)return nullptr;
#ifdef ESP_PLATFORM
 auto* data=static_cast<unsigned char*>(heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
#else
 auto* data=static_cast<unsigned char*>(std::malloc(bytes));
#endif
 if(!data){return nullptr;}
 std::memcpy(data,source->data,bytes);
 for(unsigned i=0;i<pixels;++i){const unsigned color=source->data[i*2]|(unsigned(source->data[i*2+1])<<8);const unsigned r=(color>>11)*255/31,g=((color>>5)&63)*255/63,b=(color&31)*255/31,light=(30*r+59*g+11*b)/100;const unsigned red=light*96/100,blue=std::min(255u,light+(light>60?7u:0u));const unsigned silver=((red>>3)<<11)|((light>>2)<<5)|(blue>>3);data[i*2]=silver&255;data[i*2+1]=silver>>8;}
 frame.data=data;frame.image=*source;frame.image.data=data;codec::cached_bytes+=bytes;return &frame.image;
}
inline void trim_silver_cache(unsigned keep){unsigned count=0;for(const auto& frame:silverFrames)count+=frame.data!=nullptr;while(count>keep){SilverFrame* oldest=nullptr;for(auto& frame:silverFrames)if(frame.data&&(!oldest||frame.used<oldest->used))oldest=&frame;if(!oldest)break;lv_image_cache_drop(&oldest->image);
#ifdef ESP_PLATFORM
 heap_caps_free(oldest->data);
#else
 std::free(oldest->data);
#endif
 codec::cached_bytes-=oldest->image.data_size;*oldest={};--count;}}
}
