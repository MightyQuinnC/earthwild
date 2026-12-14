# Earthwild 0.1.25 — verified watch display

The physical watch's white screen was caused by repeated SPI private TX
buffer-allocation failures. The registry BSP registered this QSPI panel through
an RGB display helper and supplied non-DMA drawing memory; transferring a
40-row chunk required a late contiguous DMA bounce buffer the device could
not allocate.

The pinned Waveshare 2.0.1 BSP is now vendored with its original license and
notices. The small documented patch uses the generic SPI LVGL port, panel-IO
flush completion, two preallocated DMA-capable drawing buffers, no unused
software display rotation, and a 12-row draw height. Panel pins, initialization,
touch and brightness remain the vendor implementations. The board component
still selects only the 2.06-inch BSP, and build-time checks reject mixed drivers.
Startup retries the display mutex rather than silently omitting UI creation.

The 0.1.24 stack and memory fixes remain: 96-byte UI-init stack usage through
in-place Context construction, normal allocations and NimBLE host buffers in
PSRAM, reserved internal hardware memory, and no save-format changes. The
watch reported 33,655 bytes free internal memory and over 5 MB free PSRAM after
radio initialization with the new preallocated display buffers.

The 0.1.25 application was written to 0x20000 and checksum-verified on the watch.
A fresh serial capture reached `Earthwild UI ready: setupComplete=0`, with
healthy saves/archive, IMU, audio and offline speech initialization, and no
panic or display-transfer errors. The owner answered yes when asked whether
the setup screen was visible and light button feedback could be felt.

Power behavior is preserved: short PWR sleeps/wakes the display while motion
sensing continues; long PWR requests a confirmed autosave before power-off.
Emergency hardware long-off remains available independently of firmware.
No separate physical PWR/step-accuracy/battery-duration test is claimed.

All application repairs preserved game_save and family_archive. The complete
private 32 MB factory backup remains local and is excluded from GitHub. The
new recovery ZIP contains only distributable application/boot artifacts and
dependency notices. The faulty 0.1.24 ZIP is removed from the current branch;
its source/history and failed visual-verification record remain for traceability.
The signed 2.06-specific OTA package is prepared locally, not yet published to
its update host. The phone web demo remains unchanged at 0.1.23.
