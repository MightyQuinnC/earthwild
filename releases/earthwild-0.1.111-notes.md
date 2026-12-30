# EarthWild 0.1.111 — Built-in or microSD

- Separate signed OTA tracks. The default remains built-in; SD is an explicit
  choice in Settings → Updates. Same-version migration and return are supported.
- Card mounting is checked before SD firmware installation. The game never
  formats a card. A formatted FAT32 card and charging Wi-Fi install the original
  artwork automatically; no computer is required for players.
- 474 original graphics files, 7,790,041 bytes, unchanged image quality. Audio and
  offline voice remain internal. Monsters, saves and ancestry remain internal.
- Hash-verified atomic files and resumable downloads; earlier artwork is retained.
  Future SD updates prefetch changed artwork before firmware staging.
- Persistent HTTPS transfers avoid repeated connection setup. Short responses,
  wrong lengths, closed connections and unplug cancellation are handled safely.
- The physical first-install test found and fixed a retry-window race: a finished
  installer must not start a second job while handing off to the saved game.
  The regression reproduces after a simulated 97-second transfer and now passes.
- A 2 KiB SDMMC DMA transfer buffer is reserved before voice/audio/UI startup,
  preventing runtime card reads from failing when internal memory is fragmented.
- Existing save/partition formats remain unchanged. Standard builds losslessly
  compress original home/inn room pixels to fit; no visual quality is removed.
- Strategy guide and one-page quick start refreshed for this release.
