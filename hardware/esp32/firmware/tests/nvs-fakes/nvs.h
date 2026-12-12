#pragma once
#include <cstddef>
#include <cstdint>
using esp_err_t=int;
using nvs_handle_t=std::uint32_t;
enum nvs_open_mode_t {NVS_READONLY,NVS_READWRITE};
constexpr esp_err_t ESP_OK=0,ESP_ERR_NVS_NOT_FOUND=1,ESP_ERR_NVS_TYPE_MISMATCH=2,ESP_FAIL=3;
esp_err_t nvs_open_from_partition(const char*,const char*,nvs_open_mode_t,nvs_handle_t*);
void nvs_close(nvs_handle_t);
esp_err_t nvs_get_blob(nvs_handle_t,const char*,void*,std::size_t*);
esp_err_t nvs_set_blob(nvs_handle_t,const char*,const void*,std::size_t);
esp_err_t nvs_get_u32(nvs_handle_t,const char*,std::uint32_t*);
esp_err_t nvs_set_u32(nvs_handle_t,const char*,std::uint32_t);
esp_err_t nvs_commit(nvs_handle_t);
