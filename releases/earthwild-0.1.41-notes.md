# EarthWild 0.1.41 — bounded Wi-Fi DMA pool

Follow-up to the OTA memory repair. Enabling PSRAM-preferred Wi-Fi in IDF selects static TX buffers automatically. Its default16×1.6KB DMA pool exhausted internal memory during Bluetooth controller initialization; the first bootstrap hit BLE allocation assertion/watchdog before the UI. Build40 was published but no successful owner OTA installation was claimed.

The watch206 configuration now explicitly limits static TX to2 buffers with8 cached TX packets, alongside4 static RX and16 dynamic RX buffers. TLS/Wi-Fi payloads use PSRAM while OTA task stacks remain internal. This removes the unintended unbounded default DMA reservation while preserving Wi-Fi/Bluetooth coexistence and signed OTA validation. The updater reports task-start memory failures and logs check/download/verified-image milestones.

One-time corrective bootstrap0.1.38-ota2 uses release counter38, so build41 remains eligible for the OTA test. Existing save, profile, monsters, settings and archive partitions are unchanged; no erase, reset or backup is included. The owner approved the one-time USB repair. The0.1.39 cottage art is retained. Record boot/startup, live feed hash verification and actual OTA activation separately; no hosted publication alone proves installation.
