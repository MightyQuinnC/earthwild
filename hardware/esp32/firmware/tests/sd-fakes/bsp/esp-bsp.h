#pragma once
#define ESP_OK 0
#define BSP_SD_MOUNT_POINT "/tmp/earthwild-sd-device-synthetic"
extern void* bsp_sdcard;
int bsp_sdcard_mount();
