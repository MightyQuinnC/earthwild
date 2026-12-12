#pragma once
#include "nvs.h"
enum esp_partition_type_t { ESP_PARTITION_TYPE_DATA=1 };
enum esp_partition_subtype_t { ESP_PARTITION_SUBTYPE_DATA_NVS=2 };
struct esp_partition_t { unsigned dummy; };
const esp_partition_t* esp_partition_find_first(esp_partition_type_t,esp_partition_subtype_t,const char*);
esp_err_t esp_partition_erase_range(const esp_partition_t*,std::size_t,std::size_t);
