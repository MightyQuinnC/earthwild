#pragma once
#include <cstddef>
#include <cstdint>
using esp_err_t=int;
using nvs_handle_t=std::uint32_t;
enum nvs_open_mode_t { NVS_READONLY, NVS_READWRITE };
enum nvs_type_t { NVS_TYPE_U32=0x04, NVS_TYPE_U64=0x08, NVS_TYPE_BLOB=0x42, NVS_TYPE_ANY=0xff };
constexpr esp_err_t ESP_OK=0, ESP_FAIL=-1, ESP_ERR_NVS_NOT_FOUND=1,
  ESP_ERR_NVS_TYPE_MISMATCH=2, ESP_ERR_NVS_NOT_ENOUGH_SPACE=3,
  ESP_ERR_NVS_NO_FREE_PAGES=4, ESP_ERR_NVS_NEW_VERSION_FOUND=5,
  ESP_ERR_NVS_INVALID_LENGTH=6;
struct FakeNvsIterator;
using nvs_iterator_t=FakeNvsIterator*;
struct nvs_entry_info_t { char namespace_name[16],key[16]; nvs_type_t type; };
esp_err_t nvs_open_from_partition(const char*,const char*,nvs_open_mode_t,nvs_handle_t*);
void nvs_close(nvs_handle_t);
esp_err_t nvs_get_blob(nvs_handle_t,const char*,void*,std::size_t*);
esp_err_t nvs_set_blob(nvs_handle_t,const char*,const void*,std::size_t);
esp_err_t nvs_get_u64(nvs_handle_t,const char*,std::uint64_t*);
esp_err_t nvs_set_u64(nvs_handle_t,const char*,std::uint64_t);
esp_err_t nvs_commit(nvs_handle_t);
esp_err_t nvs_entry_find(const char*,const char*,nvs_type_t,nvs_iterator_t*);
esp_err_t nvs_entry_info(nvs_iterator_t,nvs_entry_info_t*);
esp_err_t nvs_entry_next(nvs_iterator_t*);
void nvs_release_iterator(nvs_iterator_t);
esp_err_t nvs_erase_key(nvs_handle_t,const char*);
esp_err_t nvs_erase_all(nvs_handle_t);
