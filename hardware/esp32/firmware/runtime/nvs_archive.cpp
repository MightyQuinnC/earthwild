#include "nvs_archive.hpp"
#include "esp_partition.h"
#include "nvs_flash.h"
#include <algorithm>
#include <cstring>
#include <limits>

namespace hw {
namespace {
constexpr const char* partitionName="family_archive";
constexpr const char* namespaceName="archive_v3";
BlobStatus status(esp_err_t error) {
  if(error==ESP_OK) return BlobStatus::Ok;
  if(error==ESP_ERR_NVS_NOT_FOUND) return BlobStatus::Missing;
  if(error==ESP_ERR_NVS_NOT_ENOUGH_SPACE||error==ESP_ERR_NVS_NO_FREE_PAGES)
    return BlobStatus::Full;
  if(error==ESP_ERR_NVS_TYPE_MISMATCH||error==ESP_ERR_NVS_NEW_VERSION_FOUND)
    return BlobStatus::Corrupt;
  return BlobStatus::IoError;
}
}
NvsArchiveBlobStore::~NvsArchiveBlobStore() { if(handle_) nvs_close(handle_); }
BlobStatus NvsArchiveBlobStore::open() {
  if(handle_) return BlobStatus::Invalid;
  if(!esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_NVS,partitionName))
    return BlobStatus::Unsupported;
  auto error=nvs_flash_init_partition(partitionName);
  if(error!=ESP_OK) return status(error);
  error=nvs_open_from_partition(partitionName,namespaceName,NVS_READWRITE,&handle_);
  if(error!=ESP_OK) {handle_=0;return status(error);}
  std::uint64_t hint=0;
  error=nvs_get_u64(handle_,"seq_hi",&hint);
  if(error!=ESP_OK&&error!=ESP_ERR_NVS_NOT_FOUND) return status(error);
  highWater_=hint;
  nvs_iterator_t iterator=nullptr;
  error=nvs_entry_find(partitionName,namespaceName,NVS_TYPE_ANY,&iterator);
  while(error==ESP_OK) {
    nvs_entry_info_t info{};
    const auto infoError=nvs_entry_info(iterator,&info);
    if(infoError!=ESP_OK) {nvs_release_iterator(iterator);return status(infoError);}
    if(info.key[0]=='b') {
      std::uint64_t sequence=0;
      if(info.type!=NVS_TYPE_BLOB||!parseArchiveBlobKey(info.key,sequence)) {
        nvs_release_iterator(iterator);return BlobStatus::Corrupt;
      }
      highWater_=std::max(highWater_,sequence);
    }
    error=nvs_entry_next(&iterator);
  }
  nvs_release_iterator(iterator);
  if(error!=ESP_ERR_NVS_NOT_FOUND) return status(error);
  ready_=true;return BlobStatus::Ok;
}
BlobStatus NvsArchiveBlobStore::read(std::uint64_t sequence,std::vector<std::uint8_t>& bytes) {
  bytes.clear();char key[16];
  if(!ready_||!archiveBlobKey(sequence,key)) return BlobStatus::Invalid;
  std::size_t size=0;auto error=nvs_get_blob(handle_,key,nullptr,&size);
  if(error!=ESP_OK) return status(error);
  if(!size||size>kArchiveBlobBytes) return BlobStatus::Corrupt;
  bytes.resize(size);
  error=nvs_get_blob(handle_,key,bytes.data(),&size);
  if(error!=ESP_OK||size!=bytes.size()) {bytes.clear();return error==ESP_OK?BlobStatus::Corrupt:status(error);}
  return BlobStatus::Ok;
}
BlobStatus NvsArchiveBlobStore::reserveSequence(std::uint64_t& sequence) {
  sequence=0;
  if(!ready_) return BlobStatus::Invalid;
  if(highWater_==std::numeric_limits<std::uint64_t>::max()) return BlobStatus::Full;
  // Consume a sequence even if commit/readback fails. Gaps are harmless and
  // avoiding reuse protects committed and uncertain writes in this process.
  const auto next=++highWater_;
  auto error=nvs_set_u64(handle_,"seq_hi",next);
  if(error==ESP_OK) error=nvs_commit(handle_);
  if(error!=ESP_OK) return status(error);
  std::uint64_t verified=0;error=nvs_get_u64(handle_,"seq_hi",&verified);
  if(error!=ESP_OK||verified!=next) return error==ESP_OK?BlobStatus::Corrupt:status(error);
  sequence=next;return BlobStatus::Ok;
}
BlobStatus NvsArchiveBlobStore::writeNew(std::uint64_t sequence,const std::vector<std::uint8_t>& bytes) {
  char key[16];
  if(!ready_||!archiveBlobKey(sequence,key)||sequence>highWater_||bytes.empty()||bytes.size()>kArchiveBlobBytes)
    return BlobStatus::Invalid;
  std::size_t existing=0;auto error=nvs_get_blob(handle_,key,nullptr,&existing);
  if(error==ESP_OK) return BlobStatus::Exists;
  if(error!=ESP_ERR_NVS_NOT_FOUND) return status(error);
  error=nvs_set_blob(handle_,key,bytes.data(),bytes.size());
  if(error==ESP_OK) error=nvs_commit(handle_);
  if(error!=ESP_OK) return status(error);
  std::vector<std::uint8_t> verify;
  const auto result=read(sequence,verify);
  if(result!=BlobStatus::Ok) return result;
  return verify==bytes?BlobStatus::Ok:BlobStatus::Corrupt;
}
}
