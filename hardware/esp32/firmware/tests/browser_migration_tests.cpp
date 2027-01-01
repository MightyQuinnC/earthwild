// Execute the production browser adapter with deterministic localStorage/clock
// bridges. Fixtures are frozen synthetic 0.1.135 files, never player saves.
#define EARTHWILD_BROWSER_ADAPTER_TEST
#include "../web/wasm_main.cpp"
#include "../core/legacy_v5.hpp"
#include <array>
#include <map>
#include <fstream>
#include <filesystem>
#include <string>
#include <cstdlib>
using Bytes=std::vector<std::uint8_t>;
static std::map<std::string,Bytes> values;
static std::map<std::string,Bytes> blobs;
static std::map<unsigned,int> ready;
static std::string failPrefix;
static bool writer=true,failActivation=false;
static std::uint64_t hi=0;
static unsigned checks=0;
static void check(bool ok,const char* message){++checks;if(!ok){std::fprintf(stderr,"FAIL browser migration: %s\n",message);std::exit(1);}}
static Bytes fixture(const char* name){std::ifstream f(std::filesystem::path(__FILE__).parent_path()/"fixtures"/name,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
static std::string rootKey(unsigned format,unsigned slot){return "root"+std::to_string(format)+"/"+std::to_string(slot);}
int browser_can_write(){return writer;}
void browser_storage_reason(char*,int){}
int reset_browser_game(){return 0;}
double raw_seconds(){return 1767225600;}
double legacy_local_seconds(){return raw_seconds();}
void browser_time_zone(char* out,int n){std::snprintf(out,n,"Etc/UTC");}
int request_birthday_export(){return 0;}
unsigned int read_journal_receipt(){return 0;}
void write_journal_receipt(unsigned int){}
int read_bank_ready(int format){return ready.count(format)?ready[format]:0;}
int commit_bank_ready(){if(!writer||failActivation)return 0;ready[4]=1;return 1;}
int read_record(int format,int slot,unsigned char* out,int capacity){auto it=values.find(rootKey(format,slot));if(it==values.end())return -1;if(it->second.size()>unsigned(capacity))return -2;std::memcpy(out,it->second.data(),it->second.size());return it->second.size();}
int write_record(int slot,const unsigned char* bytes,int size){if(!writer||failPrefix=="root4")return 0;values[rootKey(4,slot)]={bytes,bytes+size};return 1;}
unsigned browserBrightness(){return 50;}
int setBrowserBrightness(unsigned,int){return 1;}
void paint(const unsigned char*){}
void sound(int,int){}
void screen_state(int){}
double emscripten_get_now(){return 1000;}
void emscripten_set_main_loop(void(*)(),int,int){}
int read_platform_value(const char* prefix,const char* key,unsigned char* out,int capacity){auto it=values.find(std::string(prefix)+key);if(it==values.end())return -1;if(it->second.size()>unsigned(capacity))return -2;std::memcpy(out,it->second.data(),it->second.size());return it->second.size();}
int write_platform_value(const char* prefix,const char* key,const unsigned char* bytes,int size){if(!writer||failPrefix==prefix||failPrefix==std::string(prefix)+key)return 0;values[std::string(prefix)+key]={bytes,bytes+size};return 1;}
int browser_archive_open(char* out){if(hi){char key[16]{};hw::archiveBlobKey(hi,key);std::memcpy(out,key,16);}else out[0]=0;return 0;}
int browser_archive_read(const char* key,unsigned char* out,unsigned* size){auto it=blobs.find(key);if(it==blobs.end())return 1;std::memcpy(out,it->second.data(),it->second.size());*size=it->second.size();return 0;}
int browser_archive_reserve(const char* key){return hw::parseArchiveBlobKey(key,hi)?0:7;}
int browser_archive_write(const char* key,const unsigned char* b,int n){if(blobs.count(key))return 6;blobs[key]={b,b+n};return 0;}
namespace hearthwild {bool hw_ui_encounter_contact_pending(std::uint32_t){return false;}
bool hw_ui_battle_contact_pending(std::uint32_t){return false;}}
struct SeedRoots:hw::RecordStore{std::array<Bytes,3> records;hw::ReadStatus read(unsigned i,Bytes& b)override{if(i>=3)return hw::ReadStatus::Error;b=records[i];return b.empty()?hw::ReadStatus::Missing:hw::ReadStatus::Ok;}bool write(unsigned i,const Bytes& b)override{if(i>=3)return false;records[i]=b;return true;}};
int main(int argc,char** argv){
 const std::string mode=argc>1?argv[1]:"success";
 auto frozen=fixture("state5-0135-portfolio.bin");const auto encoded=fixture("profile11-0135-girl.bin");State imported{};
 check(bool(importStatePayload(frozen.data(),frozen.size(),imported)),"frozen v5 imports");check(imported.archiveHead.sequence==0,"fixture has no external blobs");
 // The independent frozen codec fixture omits external archive files. Bind a
 // synthetic immutable archive, changing only its head and CRC in the old ABI.
 hw::BrowserArchiveBlobStore seededBlobs;check(seededBlobs.open()==hw::BlobStatus::Ok,"open synthetic family store");FamilyArchive seededFamily(seededBlobs);ArchiveBatch scratch{};
 check(hw::stageInitialFamily(imported,seededFamily,scratch)==ArchiveStatus::Ok,"stage matching synthetic immutable genealogy");
 legacy_v5::State released{};std::memcpy(&released,frozen.data(),frozen.size());released.archiveHead=imported.archiveHead;released.crc=hw::crc32(&released,offsetof(legacy_v5::State,crc));std::memcpy(frozen.data(),&released,frozen.size());
 check(bool(importStatePayload(frozen.data(),frozen.size(),imported)),"frozen v5 data and appended family binding validate");
 SeedRoots old;hw::SaveJournal journal(old,3);check(journal.save(frozen.data(),frozen.size()),"seed released v3 record");
 for(unsigned i=0;i<old.records.size();++i)if(!old.records[i].empty())values[rootKey(3,i)]=old.records[i];ready[3]=1;
 hw::PairedSidecar pair(platformStorage);hw::RootIdentity id{imported.gameUuid,journal.sequence(),hw::payloadDigest(frozen.data(),frozen.size())};
 check(pair.stage(id,encoded.data(),encoded.size(),nullptr,0,hw::validatePlatformPayload)==hw::SidecarStatus::Loaded,"seed exact frozen old profile");
 hw::PlayerPlatform seeded(platformStorage);check(seeded.load(imported,journal,{},frozen.data(),frozen.size())==hw::PlatformLoad::Ready,"old profile authenticates");
 values["earthwild-platform-clock-v1-birthday-pending"]={8,9};values["earthwild-platform-clock-v1-link-trade"]={3,4};
 const auto before=values;const auto oldReady=ready;
 if(mode=="profile-fail")failPrefix="earthwild-platform-clock-v4-";
 if(mode=="root-fail")failPrefix="root4";
 if(mode=="confirm-fail")failPrefix="earthwild-platform-clock-v4-clock_ready";
 if(mode=="activation-fail")failActivation=true;
 if(mode=="activated-corrupt"){ready[4]=1;values[rootKey(4,0)]={1,2,3};}
 loadGame();
 const bool success=mode=="success";
 check(storageOk==success,"activation only reports successful complete checkpoint");
 for(const auto& kv:before)check(values[kv.first]==kv.second,"old roots/profile/auxiliary byte-identical");check(ready[3]==oldReady.at(3),"old root activation unchanged");
 if(mode=="activated-corrupt")check(!rootAvailable,"activated corrupt v4 never rewinds to old v3");
 else {check(game.gameUuid.low==imported.gameUuid.low&&game.gameUuid.high==imported.gameUuid.high,"same saved campaign survives");check(game.monsters[0].id==imported.monsters[0].id&&!std::strcmp(game.monsters[0].nickname,imported.monsters[0].nickname),"monster identity and nickname survive");check(playerPlatform.profile().avatar==1&&playerPlatform.profile().linkDevice,"avatar/Link ownership preserved");}
 if(success){check(ready[4]==1&&game.version==6&&game.chapter.branch==2&&game.chapter.linkOwned,"v4 activation and girl Chapter Two history sync");State reload{};std::size_t n=0;BrowserStore roots(4);hw::SaveJournal upgraded(roots,4);check(loadedRecord(upgraded.load(&reload,sizeof(reload),n,validCurrent)),"committed new root reloads");hw::BrowserPlatformStore profiles("earthwild-platform-clock-v4-");hw::PlayerPlatform reboot(profiles);check(reboot.load(reload,upgraded,{})==hw::PlatformLoad::Ready&&reboot.profile().avatar==1,"paired v4 profile reloads");}
 else check(!ready[4]||mode=="activated-corrupt","interrupted activation never publishes ready marker");
 if(mode=="confirm-fail"||mode=="activation-fail") {
   // A committed root with its staged, authenticated profile is recovered on
   // restart even if either activation marker write was interrupted.
   failPrefix.clear();failActivation=false;
   playerPlatform.~PlayerPlatform();new(&playerPlatform)hw::PlayerPlatform(profileStorage);
   releasedPlatform.~PlayerPlatform();new(&releasedPlatform)hw::PlayerPlatform(releasedProfileStorage);
   archiveBlobs=hw::BrowserArchiveBlobStore{};
   loadGame();check(storageOk&&ready[4]==1,"interrupted committed migration completes on reboot");
   check(playerPlatform.profile().avatar==1&&game.monsters[0].id==imported.monsters[0].id,"reboot recovery keeps profile and pet");
   for(const auto& kv:before)check(values[kv.first]==kv.second,"recovery never writes released roots/profile/auxiliary");
 }
 std::printf("PASS browser adapter migration %s %u checks\n",mode.c_str(),checks);
}
