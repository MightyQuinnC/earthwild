#include "../runtime/nvs_archive.hpp"
#include "esp_partition.h"
#include "nvs_flash.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <map>
#include <string>
#include <vector>

namespace {
using hw::BlobStatus;
unsigned checks=0;
void check(bool passed,const char* message) {
  ++checks;if(!passed) {std::fprintf(stderr,"Archive NVS check failed: %s\n",message);std::exit(1);}
}
struct Entry {
  nvs_type_t type=NVS_TYPE_BLOB;
  std::vector<std::uint8_t> bytes;
  std::uint64_t number=0;
  bool operator==(const Entry& other) const {return type==other.type&&bytes==other.bytes&&number==other.number;}
};
struct Handle {std::string space;bool readOnly;};
struct Fake {
  bool partitionPresent=true,corruptBlobOnSet=false,shortBlobRead=false,wrongU64Read=false;
  esp_err_t initError=ESP_OK,openError=ESP_OK,findError=ESP_OK,infoError=ESP_OK,nextError=ESP_OK;
  esp_err_t setU64Error=ESP_OK,setBlobError=ESP_OK,commitError=ESP_OK;
  unsigned initCalls=0,openCalls=0,commits=0,sets=0,erases=0,foreignCalls=0;
  unsigned blobGets=0,u64Gets=0,failBlobGetAt=0,failU64GetAt=0,activeIterators=0;
  nvs_handle_t nextHandle=1;
  std::map<nvs_handle_t,Handle> handles;
  std::map<std::string,std::map<std::string,Entry>> spaces;
} fake;
constexpr const char* archiveSpace="family_archive/archive_v3";
constexpr const char* gameSpace="game_save/hearthwild";
std::map<std::string,Entry>& archive() {return fake.spaces[archiveSpace];}
bool isArchivePartition(const char* name) {
  const bool right=name&&std::strcmp(name,"family_archive")==0;
  if(!right)++fake.foreignCalls;
  return right;
}
Handle& handle(nvs_handle_t id) {
  auto found=fake.handles.find(id);check(found!=fake.handles.end(),"NVS handle remains valid");
  check(found->second.space==archiveSpace,"archive never accesses game-save namespace");return found->second;
}
Entry blob(std::vector<std::uint8_t> bytes) {return {NVS_TYPE_BLOB,std::move(bytes),0};}
Entry u64(std::uint64_t value) {return {NVS_TYPE_U64,{},value};}
void reset() {
  check(fake.handles.empty()&&fake.activeIterators==0,"all old handles and iterators are released");
  fake=Fake{};fake.spaces[gameSpace]["save_a"]=blob({4,3,2,1});
}
void isolated() {
  check(fake.erases==0&&fake.foreignCalls==0,"archive never erases or calls game-save partition");
  check(fake.spaces[gameSpace].size()==1&&fake.spaces[gameSpace].at("save_a")==blob({4,3,2,1}),"game-save records remain byte-identical");
}
void unusable(hw::NvsArchiveBlobStore& store) {
  const auto writes=fake.sets;std::uint64_t sequence=123;std::vector<std::uint8_t> bytes{9};
  check(store.reserveSequence(sequence)==BlobStatus::Invalid&&sequence==0,"incomplete open cannot reserve");
  check(store.writeNew(1,{1})==BlobStatus::Invalid,"incomplete open cannot write");
  check(store.read(1,bytes)==BlobStatus::Invalid&&bytes.empty(),"incomplete open cannot read");
  check(fake.sets==writes,"incomplete open performs no writes");
}
}

struct FakeNvsIterator {std::vector<std::pair<std::string,nvs_type_t>> entries;std::size_t index=0;};
const esp_partition_t* esp_partition_find_first(esp_partition_type_t type,esp_partition_subtype_t subtype,const char* label) {
  check(type==ESP_PARTITION_TYPE_DATA&&subtype==ESP_PARTITION_SUBTYPE_DATA_NVS,"archive locates only NVS data partition");
  static esp_partition_t partition{};
  return isArchivePartition(label)&&fake.partitionPresent?&partition:nullptr;
}
esp_err_t esp_partition_erase_range(const esp_partition_t*,std::size_t,std::size_t) {++fake.erases;return ESP_FAIL;}
esp_err_t nvs_flash_erase_partition(const char*) {++fake.erases;return ESP_FAIL;}
esp_err_t nvs_erase_key(nvs_handle_t,const char*) {++fake.erases;return ESP_FAIL;}
esp_err_t nvs_erase_all(nvs_handle_t) {++fake.erases;return ESP_FAIL;}
esp_err_t nvs_flash_init_partition(const char* name) {++fake.initCalls;return isArchivePartition(name)?fake.initError:ESP_FAIL;}
esp_err_t nvs_open_from_partition(const char* partition,const char* name,nvs_open_mode_t mode,nvs_handle_t* output) {
  ++fake.openCalls;
  if(!isArchivePartition(partition)||!name||std::strcmp(name,"archive_v3")!=0) {++fake.foreignCalls;return ESP_FAIL;}
  if(fake.openError!=ESP_OK)return fake.openError;
  *output=fake.nextHandle++;fake.handles[*output]={archiveSpace,mode==NVS_READONLY};archive();return ESP_OK;
}
void nvs_close(nvs_handle_t id) {check(fake.handles.erase(id)==1,"NVS handle is closed once");}
esp_err_t nvs_get_u64(nvs_handle_t id,const char* key,std::uint64_t* output) {
  auto& space=fake.spaces[handle(id).space];
  if(++fake.u64Gets==fake.failU64GetAt)return ESP_FAIL;
  const auto found=space.find(key);if(found==space.end())return ESP_ERR_NVS_NOT_FOUND;
  if(found->second.type!=NVS_TYPE_U64)return ESP_ERR_NVS_TYPE_MISMATCH;
  *output=found->second.number+(fake.wrongU64Read?1:0);return ESP_OK;
}
esp_err_t nvs_set_u64(nvs_handle_t id,const char* key,std::uint64_t value) {
  const auto& h=handle(id);check(!h.readOnly,"archive handle permits writes");
  check(std::strlen(key)<=15,"u64 key stays inside NVS limit");
  if(fake.setU64Error!=ESP_OK)return fake.setU64Error;
  fake.spaces[h.space][key]=u64(value);++fake.sets;return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t id,const char* key,void* output,std::size_t* size) {
  auto& space=fake.spaces[handle(id).space];
  if(++fake.blobGets==fake.failBlobGetAt)return ESP_FAIL;
  const auto found=space.find(key);if(found==space.end())return ESP_ERR_NVS_NOT_FOUND;
  if(found->second.type!=NVS_TYPE_BLOB)return ESP_ERR_NVS_TYPE_MISMATCH;
  const auto& bytes=found->second.bytes;
  if(!output) {*size=bytes.size();return ESP_OK;}
  if(*size<bytes.size())return ESP_ERR_NVS_INVALID_LENGTH;
  const auto copied=fake.shortBlobRead?bytes.size()/2:bytes.size();
  if(copied)std::memcpy(output,bytes.data(),copied);*size=copied;return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t id,const char* key,const void* data,std::size_t size) {
  const auto& h=handle(id);check(!h.readOnly,"archive blob handle permits writes");
  check(std::strlen(key)<=15,"blob key stays inside NVS limit");
  if(fake.setBlobError!=ESP_OK)return fake.setBlobError;
  const auto* bytes=static_cast<const std::uint8_t*>(data);
  auto value=blob({bytes,bytes+size});
  if(fake.corruptBlobOnSet&&!value.bytes.empty())value.bytes[0]^=0xff;
  fake.spaces[h.space][key]=std::move(value);++fake.sets;return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t id) {handle(id);++fake.commits;return fake.commitError;}
esp_err_t nvs_entry_find(const char* partition,const char* name,nvs_type_t type,nvs_iterator_t* output) {
  *output=nullptr;
  check(isArchivePartition(partition)&&std::strcmp(name,"archive_v3")==0&&type==NVS_TYPE_ANY,"enumeration stays in archive namespace");
  if(fake.findError!=ESP_OK)return fake.findError;
  if(archive().empty())return ESP_ERR_NVS_NOT_FOUND;
  auto* iterator=new FakeNvsIterator;
  for(const auto& entry:archive())iterator->entries.push_back({entry.first,entry.second.type});
  *output=iterator;++fake.activeIterators;return ESP_OK;
}
esp_err_t nvs_entry_info(nvs_iterator_t iterator,nvs_entry_info_t* output) {
  if(fake.infoError!=ESP_OK)return fake.infoError;
  check(iterator&&iterator->index<iterator->entries.size(),"iterator info uses a live entry");
  const auto& entry=iterator->entries[iterator->index];
  std::snprintf(output->namespace_name,sizeof(output->namespace_name),"archive_v3");
  std::snprintf(output->key,sizeof(output->key),"%s",entry.first.c_str());output->type=entry.second;return ESP_OK;
}
void nvs_release_iterator(nvs_iterator_t iterator) {
  if(iterator) {check(fake.activeIterators>0,"iterator is released once");--fake.activeIterators;delete iterator;}
}
esp_err_t nvs_entry_next(nvs_iterator_t* iterator) {
  if(fake.nextError!=ESP_OK)return fake.nextError;
  if(++(*iterator)->index<(*iterator)->entries.size())return ESP_OK;
  nvs_release_iterator(*iterator);*iterator=nullptr;return ESP_ERR_NVS_NOT_FOUND;
}

namespace {
void testKeys() {
  char key[16];std::uint64_t parsed=7;
  check(!hw::archiveBlobKey(0,key)&&key[0]==0,"zero sequence has no key");
  const std::uint64_t values[]={1,9,35,36,1295,1296,1000000000000ull,std::numeric_limits<std::uint64_t>::max()};
  for(const auto value:values) {
    check(hw::archiveBlobKey(value,key)&&std::strlen(key)<=14,"uint64 key fits NVS 15-character maximum");
    check(hw::parseArchiveBlobKey(key,parsed)&&parsed==value,"archive key round-trips exact sequence");
  }
  const char* invalid[]={"","b","b0","b01","B1","bA","b!","x1","b3w5e11264sgsg","b11111111111111"};
  for(const auto* value:invalid)check(!hw::parseArchiveBlobKey(value,parsed)&&parsed==0,"malformed/overflow key is rejected");
  check(!hw::parseArchiveBlobKey(nullptr,parsed)&&parsed==0,"missing key is rejected");
}
void testImmutableAndReopen() {
  reset();
  {
    hw::NvsArchiveBlobStore store;check(store.open()==BlobStatus::Ok,"empty archive opens");
    check(store.open()==BlobStatus::Invalid,"opened store cannot reinitialize allocator");
    std::uint64_t sequence=0;check(store.reserveSequence(sequence)==BlobStatus::Ok&&sequence==1,"first durable reservation starts at one");
    const std::vector<std::uint8_t> bytes(hw::kArchiveBlobBytes,0x5a);
    check(store.writeNew(sequence,bytes)==BlobStatus::Ok,"exactly 4KiB blob commits and verifies");
    const auto before=archive();const auto writes=fake.sets;
    check(store.writeNew(sequence,bytes)==BlobStatus::Exists,"identical duplicate cannot rewrite immutable blob");
    check(store.writeNew(sequence,{8,9})==BlobStatus::Exists,"different duplicate cannot rewrite immutable blob");
    check(archive()==before&&fake.sets==writes,"duplicates preserve bytes and perform no NVS set");
    std::vector<std::uint8_t> read{3};check(store.read(sequence,read)==BlobStatus::Ok&&read==bytes,"complete immutable blob reads back");
    check(store.read(2,read)==BlobStatus::Missing&&read.empty(),"missing blob clears previous output");
    check(store.read(0,read)==BlobStatus::Invalid&&read.empty(),"zero blob reference is invalid");
    check(store.writeNew(1,{})==BlobStatus::Invalid,"empty blob is rejected");
    check(store.writeNew(1,std::vector<std::uint8_t>(4097))==BlobStatus::Invalid,"oversized blob is rejected");
    check(store.writeNew(2,{1})==BlobStatus::Invalid,"unreserved future sequence is rejected");
    check(store.reserveSequence(sequence)==BlobStatus::Ok&&sequence==2,"unused reservation is allowed");
    check(fake.sets==writes+1,"invalid/duplicate blobs add no writes beyond reservation");
  }
  {
    hw::NvsArchiveBlobStore reopened;check(reopened.open()==BlobStatus::Ok,"archive reopens with stored allocator hint");
    std::uint64_t sequence=0;check(reopened.reserveSequence(sequence)==BlobStatus::Ok&&sequence==3,"reserved gaps survive reopen");
  }
  isolated();
}
void testScanAndOverflow() {
  reset();archive()["b1"]=blob({1});archive()["bz"]=blob({9});archive()["seq_hi"]=u64(2);archive()["other"]={NVS_TYPE_U32,{},123};
  {
    hw::NvsArchiveBlobStore store;check(store.open()==BlobStatus::Ok,"scan accepts orphan blobs and unrelated metadata");
    std::uint64_t sequence=0;check(store.reserveSequence(sequence)==BlobStatus::Ok&&sequence==36,"scan prevents reusing orphan sequence above stale hint");
  }
  archive()["seq_hi"]=u64(500);
  {
    hw::NvsArchiveBlobStore store;check(store.open()==BlobStatus::Ok,"higher durable hint opens");
    std::uint64_t sequence=0;check(store.reserveSequence(sequence)==BlobStatus::Ok&&sequence==501,"scan does not rewind larger hint");
  }
  archive().erase("seq_hi");char largest[16];check(hw::archiveBlobKey(std::numeric_limits<std::uint64_t>::max(),largest),"maximum sequence encodes");archive()[largest]=blob({7});
  {
    hw::NvsArchiveBlobStore store;check(store.open()==BlobStatus::Ok,"scan accepts maximum uint64 blob key");
    const auto writes=fake.sets;std::uint64_t sequence=3;
    check(store.reserveSequence(sequence)==BlobStatus::Full&&sequence==0&&fake.sets==writes,"exhausted allocator fails without wrapping or writing");
  }
  isolated();
}
void testOpenFailures() {
  reset();fake.partitionPresent=false;
  {hw::NvsArchiveBlobStore store;check(store.open()==BlobStatus::Unsupported,"missing physical partition is unsupported");unusable(store);check(fake.initCalls==0&&fake.openCalls==0,"missing partition is never initialized or created");}
  isolated();
  const std::pair<esp_err_t,BlobStatus> errors[]={{ESP_FAIL,BlobStatus::IoError},{ESP_ERR_NVS_NOT_ENOUGH_SPACE,BlobStatus::Full},{ESP_ERR_NVS_NO_FREE_PAGES,BlobStatus::Full},{ESP_ERR_NVS_NEW_VERSION_FOUND,BlobStatus::Corrupt}};
  for(const auto& error:errors) {
    reset();fake.initError=error.first;
    {hw::NvsArchiveBlobStore store;check(store.open()==error.second,"partition init error preserves its failure category");unusable(store);}
    isolated();
    reset();fake.openError=error.first;
    {hw::NvsArchiveBlobStore store;check(store.open()==error.second,"namespace open error preserves its failure category");unusable(store);}
    isolated();
  }
  const std::pair<const char*,nvs_type_t> malformed[]={{"b0",NVS_TYPE_BLOB},{"b!",NVS_TYPE_BLOB},{"b3w5e11264sgsg",NVS_TYPE_BLOB},{"b2",NVS_TYPE_U64},{"seq_hi",NVS_TYPE_BLOB}};
  for(const auto& entry:malformed) {
    reset();archive()[entry.first]={entry.second,{1},0};
    {hw::NvsArchiveBlobStore store;check(store.open()==BlobStatus::Corrupt,"malformed archive key or type blocks activation");unusable(store);check(fake.activeIterators==0,"corrupt enumeration releases iterator");}
    isolated();
  }
  for(unsigned point=0;point<4;++point) {
    reset();archive()["b1"]=blob({1});
    if(point==0)fake.findError=ESP_FAIL;
    if(point==1)fake.infoError=ESP_FAIL;
    if(point==2)fake.nextError=ESP_FAIL;
    if(point==3)fake.failU64GetAt=1;
    {hw::NvsArchiveBlobStore store;check(store.open()==BlobStatus::IoError,"failed allocator read/enumeration does not partially open");unusable(store);check(fake.activeIterators==0,"interrupted enumeration leaves no live iterator");}
    isolated();
  }
}
void testReservationFailures() {
  for(unsigned point=0;point<5;++point) {
    reset();
    {
      hw::NvsArchiveBlobStore store;check(store.open()==BlobStatus::Ok,"reservation failure fixture opens");
      if(point==0)fake.setU64Error=ESP_ERR_NVS_NOT_ENOUGH_SPACE;
      if(point==1)fake.commitError=ESP_FAIL;
      if(point==2)fake.failU64GetAt=fake.u64Gets+1;
      if(point==3)fake.wrongU64Read=true;
      if(point==4)fake.setU64Error=ESP_FAIL;
      std::uint64_t sequence=8;
      const auto expected=point==0?BlobStatus::Full:point==3?BlobStatus::Corrupt:BlobStatus::IoError;
      check(store.reserveSequence(sequence)==expected&&sequence==0,"failed reservation never returns a usable sequence");
      fake.setU64Error=ESP_OK;fake.commitError=ESP_OK;fake.failU64GetAt=0;fake.wrongU64Read=false;
      check(store.reserveSequence(sequence)==BlobStatus::Ok&&sequence==2,"uncertain reservation is consumed within the process");
    }
    {hw::NvsArchiveBlobStore reopened;check(reopened.open()==BlobStatus::Ok,"reservation retry can reopen");std::uint64_t sequence=0;check(reopened.reserveSequence(sequence)==BlobStatus::Ok&&sequence==3,"verified reservation remains durable after reopen");}
    isolated();
  }
}
void testBlobFailures() {
  for(unsigned point=0;point<7;++point) {
    reset();
    {
      hw::NvsArchiveBlobStore store;check(store.open()==BlobStatus::Ok,"blob failure fixture opens");std::uint64_t sequence=0;
      check(store.reserveSequence(sequence)==BlobStatus::Ok,"blob failure fixture reserves first sequence");
      if(point==0)fake.setBlobError=ESP_ERR_NVS_NOT_ENOUGH_SPACE;
      if(point==1)fake.setBlobError=ESP_FAIL;
      if(point==2)fake.commitError=ESP_FAIL;
      if(point==3)fake.failBlobGetAt=fake.blobGets+2; // existence probe succeeds, verification size read fails
      if(point==4)fake.failBlobGetAt=fake.blobGets+3; // verification data read fails
      if(point==5)fake.corruptBlobOnSet=true;
      if(point==6)fake.shortBlobRead=true;
      const auto expected=point==0?BlobStatus::Full:point>=5?BlobStatus::Corrupt:BlobStatus::IoError;
      check(store.writeNew(sequence,{1,2,3,4})==expected,"blob set/commit/readback failure is surfaced");
      fake.setBlobError=ESP_OK;fake.commitError=ESP_OK;fake.failBlobGetAt=0;fake.corruptBlobOnSet=false;fake.shortBlobRead=false;
      if(point>=2) {
        const auto existing=archive().at("b1").bytes;const auto writes=fake.sets;
        check(store.writeNew(1,{1,2,3,4})==BlobStatus::Exists,"uncertain/corrupt committed blob is never rewritten");
        check(archive().at("b1").bytes==existing&&fake.sets==writes,"failed verification preserves immutable bytes");
      }
      check(store.reserveSequence(sequence)==BlobStatus::Ok&&sequence==2,"retry allocates a fresh sequence");
      check(store.writeNew(sequence,{5,6})==BlobStatus::Ok,"fresh retry commits independently of uncertain old blob");
    }
    isolated();
  }
  reset();
  {
    hw::NvsArchiveBlobStore store;check(store.open()==BlobStatus::Ok,"invalid stored-blob fixture opens");std::uint64_t sequence=0;
    check(store.reserveSequence(sequence)==BlobStatus::Ok,"invalid stored-blob fixture reserves");
    std::vector<std::uint8_t> bytes{7};archive()["b1"]=blob({});
    check(store.read(1,bytes)==BlobStatus::Corrupt&&bytes.empty(),"zero-length stored blob cannot become an empty archive");
    archive()["b1"]=blob(std::vector<std::uint8_t>(4097));
    check(store.read(1,bytes)==BlobStatus::Corrupt&&bytes.empty(),"oversized stored blob is rejected before allocation");
    archive()["b1"]=u64(99);
    check(store.read(1,bytes)==BlobStatus::Corrupt&&store.writeNew(1,{3})==BlobStatus::Corrupt,"wrong-type key is not treated as absent or overwritten");
    archive()["b1"]=blob({1});fake.failBlobGetAt=fake.blobGets+1;
    check(store.read(1,bytes)==BlobStatus::IoError&&bytes.empty(),"read error clears stale output instead of inventing absence");
  }
  isolated();
}
void testUncertainWriteReopen() {
  for(unsigned point=0;point<3;++point) {
    reset();
    {
      hw::NvsArchiveBlobStore store;check(store.open()==BlobStatus::Ok,"uncertain-write reboot fixture opens");
      std::uint64_t sequence=0;
      if(point==0) {
        fake.commitError=ESP_FAIL;
        check(store.reserveSequence(sequence)==BlobStatus::IoError&&sequence==0,"uncertain reservation is not returned before reboot");
      } else {
        check(store.reserveSequence(sequence)==BlobStatus::Ok&&sequence==1,"uncertain blob fixture reserves one");
        if(point==1)fake.commitError=ESP_FAIL;
        else fake.failBlobGetAt=fake.blobGets+2;
        check(store.writeNew(sequence,{3,2,1})==BlobStatus::IoError,"uncertain blob save reports failure before reboot");
      }
    }
    fake.commitError=ESP_OK;fake.failBlobGetAt=0;
    {
      hw::NvsArchiveBlobStore reboot;check(reboot.open()==BlobStatus::Ok,"uncertain durable state reopens without erase");
      const auto old=archive();std::uint64_t sequence=0;
      check(reboot.reserveSequence(sequence)==BlobStatus::Ok&&sequence==2,"reboot does not reuse potentially committed sequence");
      if(point) {
        const auto writes=fake.sets;
        check(reboot.writeNew(1,{9})==BlobStatus::Exists,"uncertain pre-reboot blob remains immutable");
        check(archive().at("b1")==old.at("b1")&&fake.sets==writes,"reboot cannot replace uncertain old blob");
      }
    }
    isolated();
  }
}
}
int main() {
  testKeys();testImmutableAndReopen();testScanAndOverflow();testOpenFailures();testReservationFailures();testBlobFailures();testUncertainWriteReopen();
  check(fake.handles.empty()&&fake.activeIterators==0,"final handle/iterator cleanup is complete");
  std::printf("archive NVS: %u checks passed (immutability, bounded keys/blobs, allocator scan, storage failures, partition isolation)\n",checks);
}
