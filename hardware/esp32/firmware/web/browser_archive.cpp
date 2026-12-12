#include "browser_archive.hpp"
#include <emscripten.h>
#include <limits>

EM_JS(int, browser_archive_open, (char* key), {
  try {
    var result=globalThis.EarthwildArchiveBlobs.highWater();
    if(result.status===0) stringToUTF8(result.key,key,16);
    return result.status;
  } catch(e) { return 4; }
});
EM_JS(int, browser_archive_read, (const char* key,unsigned char* out,unsigned int* size), {
  try {
    var result=globalThis.EarthwildArchiveBlobs.read(UTF8ToString(key));
    if(result.status===0) {
      if(!result.bytes.length||result.bytes.length>4096) return 3;
      HEAPU8.set(result.bytes,out);HEAPU32[size>>2]=result.bytes.length;
    }
    return result.status;
  } catch(e) { return 4; }
});
EM_JS(int, browser_archive_reserve, (const char* key), {
  try{return globalThis.EarthwildArchiveBlobs.reserve(UTF8ToString(key)).status;}catch(e){return 4;}
});
EM_JS(int, browser_archive_write, (const char* key,const unsigned char* bytes,int size), {
  try{return globalThis.EarthwildArchiveBlobs.writeNew(UTF8ToString(key),HEAPU8.slice(bytes,bytes+size)).status;}catch(e){return 4;}
});
namespace hw {
namespace {
BlobStatus bridgeStatus(int status) {
  return status>=0&&status<=static_cast<int>(BlobStatus::Invalid)?static_cast<BlobStatus>(status):BlobStatus::IoError;
}
}
BlobStatus BrowserArchiveBlobStore::open() {
  if(ready_) return BlobStatus::Invalid;
  char key[16]{};const auto result=bridgeStatus(browser_archive_open(key));
  if(result!=BlobStatus::Ok) return result;
  if(key[0]&&!parseArchiveBlobKey(key,highWater_)) return BlobStatus::Corrupt;
  ready_=true;return BlobStatus::Ok;
}
BlobStatus BrowserArchiveBlobStore::read(std::uint64_t sequence,std::vector<std::uint8_t>& bytes) {
  bytes.clear();char key[16];
  if(!ready_||!archiveBlobKey(sequence,key)) return BlobStatus::Invalid;
  bytes.resize(kArchiveBlobBytes);unsigned int size=0;
  const auto result=bridgeStatus(browser_archive_read(key,bytes.data(),&size));
  if(result!=BlobStatus::Ok||!size||size>bytes.size()) {
    bytes.clear();return result==BlobStatus::Ok?BlobStatus::Corrupt:result;
  }
  bytes.resize(size);return BlobStatus::Ok;
}
BlobStatus BrowserArchiveBlobStore::reserveSequence(std::uint64_t& sequence) {
  sequence=0;
  if(!ready_) return BlobStatus::Invalid;
  if(highWater_==std::numeric_limits<std::uint64_t>::max()) return BlobStatus::Full;
  const auto next=++highWater_;char key[16];archiveBlobKey(next,key);
  const auto result=bridgeStatus(browser_archive_reserve(key));
  if(result==BlobStatus::Ok) sequence=next;
  return result;
}
BlobStatus BrowserArchiveBlobStore::writeNew(std::uint64_t sequence,const std::vector<std::uint8_t>& bytes) {
  char key[16];
  if(!ready_||!archiveBlobKey(sequence,key)||sequence>highWater_||bytes.empty()||bytes.size()>kArchiveBlobBytes)
    return BlobStatus::Invalid;
  return bridgeStatus(browser_archive_write(key,bytes.data(),bytes.size()));
}
}
