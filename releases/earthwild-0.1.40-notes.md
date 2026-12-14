# EarthWild 0.1.40 — OTA memory repair

The installed0.1.38 showed Wi-Fi connected yet Updates stayed Offline. Diagnostic boot showed the largest internal free block7680 bytes, smaller than the8192-byte update-check task stack (download requires12288). FreeRTOS allocates ordinary task stacks in internal memory; the failed create returned silently. TLS was also configured for internal-only heap.

For the watch206 target, prefer PSRAM for Wi-Fi/LWIP allocations and mbedTLS buffers. Reduce static RX buffers10→4 and dynamic RX/TX32→16. OTA tasks keep internal stacks so flash writes do not run from a PSRAM stack. Failed check/download task creation now displays a memory error and logs allocation sizes. Signed feed checks, verified release and completed staged image log milestones. Signatures, board/build/size/SHA256 validation, inactive-slot writes, current-save activation gate and rollback trial confirmation remain.

Includes the0.1.39 pixel-art cottage. No game, monster, player profile or archive format change. Builds pass for watch206 with unchanged partitions and96-byte UI init stack. Native home/cooking/stable and save-preserving UI regressions from0.1.39 remain unchanged by this networking-only repair.

Owner explicitly approved one-time application-only USB bootstrap0.1.38-ota with the same networking repair and release counter38. That keeps signed build40 eligible for the actual OTA test. No erase, reset or new backup. Normal release delivery remains OTA. Device startup, update discovery and successful OTA installation must be recorded from diagnostic logs/owner observation separately; publication is not installation.
