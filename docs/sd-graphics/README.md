> **Historical original SD migration notes.** For the supported 2.06-inch watch, current battery/card requirements and release installation, use the [current EarthWild setup guide](../installation/README.md). The root README and current strategy guide describe released features. Older board sizes, controls and feature limitations below are historical.

# Graphics storage tracks — 0.1.112

Standard and microSD are explicit OTA choices, not hardware auto-detection switches.
Existing watches receive the standard manifest first. Settings → Updates then
provides Built-in and microSD choices, including a same-version switch in either
direction. Automatic checks always use the compiled, installed track.

## Player installation

1. Install the standard update to obtain the selector.
2. Insert a formatted FAT32 microSD card and attach the charger.
3. Select microSD, Check, then Download in Settings → Updates.
4. The updater rejects an unmountable card before writing firmware. On first SD
   boot, artwork downloads over saved Wi-Fi before game/save initialization.
5. Leave the card inserted during gameplay. Missing/corrupt artwork opens recovery;
   Retry, Wi-Fi setup and a valid previous-firmware return are available.

The watch **never formats cards**. Only `/earthwild/gfx` is used. Monster saves,
settings, Wi-Fi and family history remain internal and use the unchanged partition
map and save formats. Audio and offline voice remain internal in this release.

## Integrity and recovery

The signed application pins all 474 original artwork hashes. Graphics are unchanged
in quality and take 7,790,041 bytes. The binary index is hash-pinned in signed SD
release metadata. Future SD updates verify missing/changed artwork before staging
firmware. Standard-to-SD first migration installs artwork during bootstrap.

Files use content-addressed SHA-256 names. Partial writes are verified, flushed and
renamed before use. Completed files survive interruption and are reused. Earlier
artwork is retained for rollback. HTTP responses are fully consumed before TLS
connection reuse; closed connections retry before any file bytes are written.

SDMMC reserves a 2 KiB internal DMA bounce buffer before voice/audio/UI startup.
All subsequent PSRAM image transfers reuse that bounded buffer rather than
allocating scarce DMA memory while the game is running.

## Builds

Run from `hardware/esp32/firmware` with the project's ESP-IDF environment:

- Standard: `idf.py -B build-watch206 -DSDKCONFIG=build-watch206/sdkconfig -DHEARTHWILD_WATCH_206=ON -DHEARTHWILD_SD_GRAPHICS=OFF build`
- SD: `idf.py -B build-watch206-sd -DSDKCONFIG=build-watch206-sd/sdkconfig -DHEARTHWILD_WATCH_206=ON -DHEARTHWILD_SD_GRAPHICS=ON build`

Use the 2.06 board defaults and heap long-filename support. Never enable
`CONFIG_BSP_SD_FORMAT_ON_MOUNT_FAIL`. Native standard builds losslessly encode the
original home and inn room pixels with the existing RLE decoder to fit the slot.
Browser/host original artwork remains embedded.

Package with `tools/package_release.py --storage internal` or `--storage sd` plus
`--graphics-dir build-watch206-sd/sd-assets`. The default `manifest.json` is internal;
`manifest-sd.json` is opt-in. Keep both binaries and all referenced graphics hosted.
Packaging validates all blobs and index metadata before signing or creating output.
Never include signing keys, credentials or player data in public downloads.

## Validation

- `tests/graphics_store_tests.cpp`: hashes, exact lengths, interruption/reuse and
  verified replacement without deleting unrelated files.
- `tests/graphics_device_tests.cpp`: all real assets, card absence, interrupted
  download, corruption, recovery and unchanged-index reuse (synthetic card only).
- `tests/graphics_http_tests.py`: actual fetcher TLS reuse, stale connections, short
  bodies, unplug cancellation and cleanup.
- `tests/update_track_tests.cpp`: automatic track isolation and explicit crossgrade.
- `ui/tools/test_sd_graphics.py graphics_bootstrap_ui_tests`: actual pointer input,
  Wi-Fi pagination, Caps/symbols, safe button bounds, dim/sleep and unchanged state.
- `graphics_equivalence_ui_tests`: 699 pixel/format/dimension records identical for
  embedded, compact-standard and SD renderers.
- `graphics_fault_ui_tests`: missing external artwork never resets saved fields.

Release also requires physical blank-card provisioning and retained-save checks.

0.1.112 stores each image source in one pointer-sized word and packs its format flag into existing padding. The download worker retains the signed release outside its stack and uses a bounded 7 KiB internal stack; flash calls remain on internal memory.
