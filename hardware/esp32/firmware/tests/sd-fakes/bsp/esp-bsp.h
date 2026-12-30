#pragma once
#define ESP_OK 0
#define BSP_SD_MOUNT_POINT "/tmp/earthwild-sd-device-synthetic"
struct FakeSdHost{void* dma_aligned_buffer=nullptr;};
struct FakeSdCard{FakeSdHost host;};
extern FakeSdCard* bsp_sdcard;
int bsp_sdcard_mount();
