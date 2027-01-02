#include "graphics_device.hpp"
#include "sd-generated/graphics-index.hpp"
#include "bsp/esp-bsp.h"
#include "esp_heap_caps.h"
#include <atomic>
#include <cstring>
#include <memory>
#include <array>
#include <new>
#include <mutex>
#ifdef CONFIG_BSP_SD_FORMAT_ON_MOUNT_FAIL
#error "EarthWild must never format an SD card after a failed mount."
#endif
namespace hw::graphics {
namespace {
std::unique_ptr<Store> store;std::atomic<Store*> currentStore{nullptr};std::atomic<bool> active{false},verificationCancelled{false};
std::mutex mountLock;
std::mutex metadata;
bool fullPack=false,repairNeeded=false;
std::array<unsigned char,entry_count> available{}; // 0 unchecked,1 good,2 unavailable
unsigned missingFiles=0,repairEpoch=0,contentEpoch=0;std::atomic<const char*> failure{nullptr};
// Metadata only: never retain this lock while accessing SD or the network.
void missing(unsigned index,unsigned observedEpoch=~0u){std::lock_guard<std::mutex> guard(metadata);if(observedEpoch!=~0u&&observedEpoch!=repairEpoch)return;if(available[index]!=2)++missingFiles;available[index]=2;fullPack=false;repairNeeded=true;}
void repaired(unsigned index,bool arrival=false){std::lock_guard<std::mutex> guard(metadata);if(available[index]==2){--missingFiles;++contentEpoch;}available[index]=1;if(arrival)++repairEpoch;}
void repaired(const Entry& entry){for(unsigned i=0;i<entry_count;++i)if(entries[i].size==entry.size&&!std::memcmp(entries[i].sha,entry.sha,32))repaired(i,true);}
void startPack(){std::lock_guard<std::mutex> guard(metadata);fullPack=false;}
bool finishPack(){std::lock_guard<std::mutex> guard(metadata);repairNeeded=missingFiles!=0;fullPack=!repairNeeded;active=true;return fullPack;}

}
bool mount(){std::lock_guard<std::mutex> guard(mountLock);if(currentStore.load())return true;if(!bsp_sdcard&&bsp_sdcard_mount()!=ESP_OK)return false;
 // Reserve SDMMC's PSRAM bounce buffer before audio/UI consume DMA RAM.
 // IDF splits each transfer to this fixed buffer instead of allocating at read time.
 if(!bsp_sdcard->host.dma_aligned_buffer){bsp_sdcard->host.dma_aligned_buffer=heap_caps_malloc(2048,MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL);if(!bsp_sdcard->host.dma_aligned_buffer)return false;}
 std::unique_ptr<Store> next(new(std::nothrow)Store(std::string(BSP_SD_MOUNT_POINT)+"/earthwild"));if(!next||!next->open())return false;store=std::move(next);currentStore=store.get();return true;}
bool mounted(){return currentStore.load()!=nullptr;}
bool ready(){return active;}
void enableOffline(){active=true;}
bool complete(){std::lock_guard<std::mutex> guard(metadata);return fullPack;}
bool needsRepair(){std::lock_guard<std::mutex> guard(metadata);return repairNeeded;}
unsigned missingCount(){std::lock_guard<std::mutex> guard(metadata);return missingFiles;}
unsigned contentRevision(){std::lock_guard<std::mutex> guard(metadata);return contentEpoch;}
unsigned recheckMissing(bool(*continueWork)()){
 auto* storage=currentStore.load();if(!storage)return 0;unsigned recovered=0;
 for(unsigned i=0;i<entry_count;++i){
  if(continueWork&&!continueWork())break;
  bool pending=false;{std::lock_guard<std::mutex> guard(metadata);pending=available[i]==2;}
  if(pending&&storage->valid(entries[i])){repaired(i,true);++recovered;}
 }
 {std::lock_guard<std::mutex> guard(metadata);bool all=true;for(auto status:available)all&=status==1;if(all){fullPack=true;repairNeeded=false;}}
 return recovered;
}
bool isKnownMissing(std::uint16_t id){std::lock_guard<std::mutex> guard(metadata);return id&&id<=entry_count&&available[id-1]==2;}
void cancelVerification(){verificationCancelled=true;}
bool verifyCurrent(void(*progress)(unsigned,unsigned)){
 auto* storage=currentStore.load();
 if(!storage)return false;
 unsigned done=0;startPack();verificationCancelled=false;if(progress)progress(0,entry_count);if(verificationCancelled)return false;
 for(const auto& e:entries){if(!storage->valid(e)){missing(done);return false;}repaired(done++,true);if(progress)progress(done,entry_count);if(verificationCancelled)return false;}
 return finishPack();
}
// Missing artwork is recoverable. It must never send a saved game back into a
// mandatory download loop; the UI keeps a valid cached frame or clean fallback.
bool faulted(){return false;}
const char* lastError(){const auto* error=failure.load();return error?error:"Artwork unavailable; repair can resume online";}
const char* requiredIndexSha(){return index_sha;}
bool read(std::uint16_t id,unsigned char* output,unsigned size){
 if(!active||!output||!id||id>entry_count||entries[id-1].size!=size)return false;
 const unsigned index=id-1;unsigned epoch=0;{std::lock_guard<std::mutex> guard(metadata);if(available[index]==2)return false;epoch=repairEpoch;}
 auto* storage=currentStore.load();if(!storage||!storage->read(entries[index],output,size)){missing(index,epoch);return false;}
 repaired(index);return true;
}
bool install(const std::vector<Entry>& list,Fetch& fetch,void(*progress)(unsigned,unsigned)){
 auto* storage=currentStore.load();if(!storage||list.empty())return false;
 failure=nullptr;unsigned done=0;for(const auto& e:list){if(!storage->install(e,fetch)){failure=storage->error();return false;}repaired(e);if(progress)progress(++done,list.size());}return true;
}
bool installCurrent(Fetch& fetch,void(*progress)(unsigned,unsigned),bool(*continueWork)()){
 auto* storage=currentStore.load();if(!storage){std::lock_guard<std::mutex> guard(metadata);repairNeeded=true;return false;}
 // Existing valid content stays readable throughout an interrupted repair.
 if(continueWork&&!continueWork()){failure="Artwork repair paused";return false;}
 startPack();unsigned done=0;failure=nullptr;
 // Repair requested images first so a late-file background is not held behind
 // verification of the entire catalog. The normal pass still verifies every file.
 for(unsigned i=0;i<entry_count;++i){
  if(continueWork&&!continueWork()){failure="Artwork repair paused";return false;}
  bool pending=false;{std::lock_guard<std::mutex> guard(metadata);pending=available[i]==2;}
  if(!pending)continue;
  if(!storage->install(entries[i],fetch,continueWork)){failure=storage->error();return false;}
  repaired(i,true);
 }
 for(const auto& entry:entries){
  // Even a fully cached pack must yield the worker between bounded SD files.
  if(continueWork&&!continueWork()){failure="Artwork repair paused";return false;}
  if(!storage->install(entry,fetch,continueWork)){if(continueWork&&!continueWork()){failure="Artwork repair paused";return false;}missing(done);failure=storage->error();return false;}
  repaired(done++,true);if(progress)progress(done,entry_count);
 }
 if(continueWork&&!continueWork()){failure="Artwork repair paused";return false;}
 return finishPack();
}
}
