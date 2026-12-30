#pragma once
#include "esp_app_desc.h"
struct esp_partition_t{};
const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t*);
int esp_ota_get_partition_description(const esp_partition_t*,esp_app_desc_t*);
int esp_ota_set_boot_partition(const esp_partition_t*);
