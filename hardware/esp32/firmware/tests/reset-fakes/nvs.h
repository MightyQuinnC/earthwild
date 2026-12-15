#pragma once
using esp_err_t=int;using nvs_handle_t=unsigned;
constexpr int ESP_OK=0,ESP_ERR_NVS_NOT_FOUND=1,ESP_ERR_NOT_FOUND=2,NVS_READWRITE=1,NVS_READONLY=0;
esp_err_t nvs_open(const char*,int,nvs_handle_t*);
esp_err_t nvs_set_u8(nvs_handle_t,const char*,unsigned char);
esp_err_t nvs_get_u8(nvs_handle_t,const char*,unsigned char*);
esp_err_t nvs_commit(nvs_handle_t);
void nvs_close(nvs_handle_t);
