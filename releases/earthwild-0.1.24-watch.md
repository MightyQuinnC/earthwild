# Earthwild 0.1.24 — first 2.06-inch watch build

This native release targets the delivered Waveshare ESP32-S3-Touch-AMOLED-2.06,
confirmed by the factory startup log, user-provided model and esptool detection
(ESP32-S3R8, 32 MB flash, 8 MB PSRAM). It retains the current game, monsters,
lineage, growth, battles, map and save schema. The web demo remains 0.1.23 until
its next separate deployment; no browser storage is touched by a USB install.

The real 410×502 display uniformly scales the existing 368×448 logical game
canvas and correctly maps touch back into it. The game uses CLIB allocation
for transformed drawing buffers. Audio uses the ES8311 DAC and the separate
ES7210 ADC with MIC1 selected for mono offline push-to-talk. The existing model
stays inside the application image.

Haptics use GPIO18 and the 3.0 V ALDO3 motor supply specified in the official
schematic. The driver initializes off, runs nonblocking through the input task,
caps pulses at 200 ms, and turns off before power-off. Feedback: button 25 ms,
encounter 140 ms, blocked path 45 ms, discovery 70 ms, growth 180 ms, ready 90 ms.
Touch feedback is independent of sound; PWR and BOOT also get a short pulse.
Blocked-path warnings retain the 15-step cadence instead of sounding on every
native sensor batch.

The watch has two 13 MiB application slots. Original game-save and family
archive offsets are unchanged, and neither overlaps the firmware. Signed OTA
checks require this exact board model and reject a 1.8-inch image. The packaging
tool supports board-specific size limits and manifests. A signed watch package
was prepared locally; it has not been published to the OTA host. The existing
1.8-inch target remains separate.

Validation passed: complete automated host suite, dedicated watch partition
checks, native 410×502 pointer and layout tests, button-feedback dispatch,
reinitialization, state-preserving renders, native travel and notification
regressions, and ESP-IDF 5.5.5/BSP 2.0.1 compilation. The 10,603,472-byte native
application fits a 13 MiB slot. Happy-companion and item-bag screenshots were
visually inspected. Physical installation results are recorded separately.

Before installation, a full 33,554,432-byte factory flash backup was read and
hashed. It stays in the local output directory, excluded from GitHub and the
USB recovery ZIP because it may contain private factory settings. First-install
initialization is restricted to the newly assigned game/archive areas; no full
flash erase is used. Existing Earthwild devices must preserve those save areas.


During first installation, a mixed-driver build did not reach the game UI.
BSP requirements were being evaluated before Kconfig was available. Selection
now happens before requirement expansion via the explicit watch target and
conditional manifest rules. Build reports reject mixed BSPs and incorrect
board-header include paths. The corrected build contains only the 2.06 BSP.

Physical bring-up also exposed internal-memory pressure and a large UI reset
temporary: `g = {}` consumed 22,032 bytes of a 12,288-byte task stack. Context
initialization now uses placement construction in its static storage and takes
96 bytes of native stack. The build emits stack-usage reports and rejects UI
initialization above 2,048 bytes. NimBLE host allocations and ordinary malloc
prefer PSRAM; 64 KiB is reserved for internal hardware/OS allocations. Before
UI creation, the board reported approximately 54 KiB of free internal memory
and 5 MiB of free PSRAM, with valid heap integrity.

All repairs after initial partition setup write only the application region.
Game-save/archive partitions are preserved. The latest application was written
and verified by the device. Physical screen and vibration confirmation is
recorded separately in the installation receipt; it must not be inferred from
successful flashing alone.
