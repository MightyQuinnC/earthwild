#include "graphics_device.hpp"
#include "sd-generated/graphics-index.hpp"
#include "bsp/esp-bsp.h"
#include "esp_heap_caps.h"
#include <atomic>
#include <cstring>
#include <memory>
#ifdef CONFIG_BSP_SD_FORMAT_ON_MOUNT_FAIL
#error "EarthWild must never format an SD card after a failed mount."
#endif
namespace hw::graphics {
namespace {std::unique_ptr<Store> store;std::atomic<bool> active{false},broken{false};char failure[128]{};}
bool mount(){if(store)return true;if(!bsp_sdcard&&bsp_sdcard_mount()!=ESP_OK)return false;
 // Reserve SDMMC's PSRAM bounce buffer before audio/UI consume DMA RAM.
 // IDF splits each transfer to this fixed buffer instead of allocating at read time.
 if(!bsp_sdcard->host.dma_aligned_buffer){bsp_sdcard->host.dma_aligned_buffer=heap_caps_malloc(2048,MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL);if(!bsp_sdcard->host.dma_aligned_buffer)return false;}
 auto next=std::make_unique<Store>(std::string(BSP_SD_MOUNT_POINT)+"/earthwild");if(!next->open())return false;store=std::move(next);return true;}
bool mounted(){return bool(store);}
bool ready(){return active;}
bool verifyCurrent(void(*progress)(unsigned,unsigned)){active=false;if(!store)return false;unsigned done=0;if(progress)progress(0,entry_count);for(const auto& e:entries){if(!store->valid(e))return false;if(progress)progress(++done,entry_count);}broken=false;active=true;return true;}
bool faulted(){return broken;}
const char* lastError(){return failure[0]?failure:"Artwork unavailable; retry";}
const char* requiredIndexSha(){return index_sha;}
bool read(std::uint16_t id,unsigned char* output,unsigned size){if(!active||!store||!id||id>entry_count||entries[id-1].size!=size||!store->read(entries[id-1],output,size)){broken=true;active=false;return false;}return true;}
bool install(const std::vector<Entry>& list,Fetch& fetch,void(*progress)(unsigned,unsigned)){
 if(!store||list.empty()){return false;}
 failure[0]=0;unsigned done=0;for(const auto& e:list){if(!store->install(e,fetch)){std::snprintf(failure,sizeof(failure),"Artwork %u/%u: %s",done+1,unsigned(list.size()),store->error());return false;}if(progress)progress(++done,list.size());}return true;
}
bool installCurrent(Fetch& fetch,void(*progress)(unsigned,unsigned)){
 active=false;
 if(!store){return false;}
 const std::vector<Entry> list(entries,entries+entry_count);if(!install(list,fetch,progress))return false;broken=false;active=true;return true;
}
}
