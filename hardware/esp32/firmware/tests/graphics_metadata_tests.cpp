#include "../runtime/graphics_device.cpp"
#include <cassert>
#include <thread>
#include <cstdio>
bool hw_dma_fail=false;FakeSdCard fakeCard;FakeSdCard* bsp_sdcard=nullptr;int bsp_sdcard_mount(){return -1;}
int main(){using namespace hw::graphics;enableOffline();std::atomic<bool> aDone{false},bDone{false};
 std::thread failures([&](){for(unsigned i=0;i<100000;++i)missing(0);aDone=true;});
 std::thread repairs([&](){for(unsigned i=0;i<100000;++i){repaired(0,true);finishPack();}bDone=true;});
 while(!aDone||!bDone){std::lock_guard<std::mutex> guard(metadata);assert(missingFiles<=1);assert(!fullPack||(!missingFiles&&!repairNeeded));assert(!missingFiles||(!fullPack&&repairNeeded));assert(active.load());}
 failures.join();repairs.join();repaired(0,true);finishPack();assert(!missingCount()&&complete()&&!needsRepair());
 unsigned old;{std::lock_guard<std::mutex> guard(metadata);old=repairEpoch;}repaired(0,true);missing(0,old);assert(!isKnownMissing(1)&&!missingCount()&&ready());
 puts("PASS 200000 concurrent missing/verified-repair transitions: bounded counter, coherent completeness/repair flags, cached rendering stays active and pre-repair failed reads cannot poison a newly arrived file");}
