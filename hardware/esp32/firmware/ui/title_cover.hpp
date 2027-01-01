#pragma once
#include "asset_codec.hpp"
namespace hearthwild::art {
#ifdef HW_SD_GRAPHICS
#include "sd-generated/title-cover.inc"
#include "sd-generated/chapter-title-covers.inc"
#else
#include "generated/title-cover.inc"
static constexpr unsigned titleCoverEncodedSize=sizeof(titleCoverEncoded);
#endif
inline unsigned char* titleData=nullptr;
inline lv_image_dsc_t titleDescriptor{};
inline const lv_image_dsc_t* title_cover(unsigned route=0){
#ifdef HW_SD_GRAPHICS
 if(route==1||route==2)return codec::image(chapterTitleAssets[route-1]);
#else
 (void)route;
#endif
 if(titleData)return &titleDescriptor;
 constexpr unsigned bytes=368*448*2;
 codec::SourceBytes source(titleCoverEncoded,titleCoverEncodedSize);if(!source.data)return nullptr;
#ifdef ESP_PLATFORM
 auto* data=static_cast<unsigned char*>(heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
#else
 auto* data=static_cast<unsigned char*>(std::malloc(bytes));
#endif
 if(!data)return nullptr;
 unsigned at=0,out=0;bool valid=true;
 while(out<bytes&&at<titleCoverEncodedSize&&valid){const unsigned flags=source.data[at++];for(unsigned bit=0;bit<8&&out<bytes;++bit){if(flags&(1u<<bit)){if(at+2>titleCoverEncodedSize){valid=false;break;}const unsigned code=source.data[at]|(unsigned(source.data[at+1])<<8),distance=code>>4,count=(code&15)+3;at+=2;if(!distance||distance>out||count>bytes-out){valid=false;break;}for(unsigned i=0;i<count;++i){data[out]=data[out-distance];++out;}}else{if(at>=titleCoverEncodedSize){valid=false;break;}data[out++]=source.data[at++];}}}
 if(!valid||out!=bytes||at!=titleCoverEncodedSize){
#ifdef ESP_PLATFORM
 heap_caps_free(data);
#else
 std::free(data);
#endif
 return nullptr;}
 titleData=data;auto& d=titleDescriptor;d.header.magic=LV_IMAGE_HEADER_MAGIC;d.header.cf=LV_COLOR_FORMAT_RGB565;d.header.w=368;d.header.h=448;d.header.stride=736;d.data_size=bytes;d.data=data;return &d;
}
inline void release_title(){
#ifdef HW_SD_GRAPHICS
 codec::trim(chapterTitleAssets,0);
#endif
 if(!titleData){return;}
 lv_image_cache_drop(&titleDescriptor);
#ifdef ESP_PLATFORM
 heap_caps_free(titleData);
#else
 std::free(titleData);
#endif
 titleData=nullptr;titleDescriptor={};}
}
