#include "../runtime/graphics_device.hpp"
#include "bsp/esp-bsp.h"
#include "sd-generated/graphics-index.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace hw::graphics;namespace fs=std::filesystem;
static bool permitRepair=true;
bool hw_dma_fail=false;FakeSdCard fakeCard;FakeSdCard* bsp_sdcard=nullptr;int bsp_sdcard_mount(){bsp_sdcard=&fakeCard;return 0;}
std::vector<unsigned char> blob(const Entry& e){std::ifstream f(std::string(std::getenv("EARTHWILD_SD_BLOBS"))+"/"+hex(e.sha)+".bin",std::ios::binary);return {(std::istreambuf_iterator<char>(f)),{}};}
struct Transfer:Fetch{unsigned calls=0;bool fetch(const Entry&e,Sink& sink)override{++calls;const auto data=blob(e);return sink.write(data.data(),data.size());}};
int main(){const fs::path root=BSP_SD_MOUNT_POINT;fs::remove_all(root);const auto gfx=root/"earthwild/gfx";fs::create_directories(gfx);
 // An older, compatible 566-file pack lacks 40 optional new item/effect files.
 for(unsigned i=0;i<entry_count;++i){if(i>=451&&i<491)continue;const auto data=blob(entries[i]);assert(data.size()==entries[i].size);std::ofstream f(gfx/(hex(entries[i].sha)+".bin"),std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());}
 assert(mount());enableOffline();assert(ready()&&!complete()&&!needsRepair());Transfer transfer;
 std::vector<unsigned char> core(entries[0].size);assert(read(1,core.data(),core.size())&&core==blob(entries[0]));std::vector<unsigned char> home(entries[583].size);assert(read(584,home.data(),home.size()));
 std::vector<unsigned char> optional(entries[451].size);assert(!read(452,optional.data(),optional.size())&&ready()&&!faulted()&&needsRepair()&&missingCount()==1);assert(!read(452,optional.data(),optional.size())&&missingCount()==1&&!transfer.calls);
 fs::remove(gfx/(hex(entries[0].sha)+".bin"));assert(!read(1,core.data(),core.size())&&ready()&&missingCount()==2);const auto corruptFile=gfx/(hex(entries[1].sha)+".bin");std::ofstream damage(corruptFile,std::ios::binary);std::vector<unsigned char> corrupt(entries[1].size,0);damage.write(reinterpret_cast<const char*>(corrupt.data()),corrupt.size());damage.close();assert(!read(2,corrupt.data(),corrupt.size())&&ready()&&missingCount()==3);assert(!read(0,core.data(),core.size())&&missingCount()==3);
 // The card can return after a transient read failure. Retry the exact failed
 // image in the background without fetching or rebooting, and invalidate UI once.
 const auto revision=contentRevision();const auto recoveredData=blob(entries[0]);
 {std::ofstream restored(gfx/(hex(entries[0].sha)+".bin"),std::ios::binary);restored.write(reinterpret_cast<const char*>(recoveredData.data()),recoveredData.size());}
 assert(recheckMissing([](){return false;})==0&&contentRevision()==revision);
 assert(recheckMissing()==1&&contentRevision()==revision+1&&missingCount()==2&&!transfer.calls);
 assert(read(1,core.data(),core.size())&&core==recoveredData);
 assert(recheckMissing()==0&&contentRevision()==revision+1&&missingCount()==2&&!transfer.calls);
 // Corruption is never accepted as recovered; online repair still validates it.
 assert(!read(2,corrupt.data(),corrupt.size())&&missingCount()==2);
 assert(installCurrent(transfer,nullptr)&&transfer.calls==41&&ready()&&complete()&&!needsRepair()&&!missingCount());assert(read(452,optional.data(),optional.size())&&optional==blob(entries[451]));assert(read(1,core.data(),core.size())&&core==blob(entries[0]));const auto beforeCancel=transfer.calls;static unsigned cachedDone=0;permitRepair=true;
 assert(!installCurrent(transfer,[](unsigned done,unsigned){cachedDone=done;if(done==3)permitRepair=false;},[](){return permitRepair;})&&cachedDone==3&&transfer.calls==beforeCancel&&ready()&&!missingCount());
 assert(installCurrent(transfer,nullptr)&&transfer.calls==beforeCancel&&complete());
 Store scratch((root/"scratch").string());assert(scratch.open());Entry extra{};const unsigned char seed[]={1,2,3,4,5};extra.size=sizeof(seed);const auto extraHash=hw::payloadDigest(seed,sizeof(seed));std::memcpy(extra.sha,extraHash.data(),32);
 struct CancelTransfer:Fetch{unsigned calls=0;bool fetch(const Entry&,Sink&)override{++calls;permitRepair=false;return false;}} cancelled;
 permitRepair=true;assert(!scratch.install(extra,cancelled,[](){return permitRepair;})&&cancelled.calls==1&&!std::strcmp(scratch.error(),"Artwork repair paused"));
 unsigned stopped=0;static unsigned* steps;steps=&stopped;assert(!verifyCurrent([](unsigned done,unsigned){*steps=done;if(done==2)cancelVerification();})&&stopped==2&&ready());fs::remove_all(root);
 puts("PASS cached566-file pack enters offline rendering without download/full-pack prerequisite; optional missing/corrupt files stay nonfatal and negative-cached; all cached valid pixels preserved; repair downloads only41 absent/damaged files and clears negative cache; all-cached loop cancels after3 files withzero networkfetches and fetch retry cancels afterone attempt");}
