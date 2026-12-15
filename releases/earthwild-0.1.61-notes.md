# EarthWild 0.1.61 — Step tracking independent of the screen

Motion sampling now runs in a dedicated 20 ms task rather than sharing the game/render loop. Adventure artwork and full-screen redraws can no longer delay that loop's accelerometer reads and repeatedly reset the detector's warm-up after a sample gap. The same sensor task runs on the adventure screen, map and with the screen asleep; shake-to-wake remains in that task. Sensor rates, thresholds, gyro-off configuration and travel rules are unchanged.

An atomic, bounded inbox hands detected steps to the existing transactional game/save path. Steps arriving during a transaction stay queued; failed credits retry without double-counting. Pending counts still gate power-off and OTA activation. Task-creation failure logs an error and retains the previous main-loop sampling fallback. No save layout or stored progress is changed.

The adventure view also shows today's step count opposite the direction/coordinates so walking progress can be checked without opening the map. The map retains both daily and lifetime totals.

Validation: continuous synthetic walking with gameplay consumption withheld for seconds, arrivals during transactions, failed-credit retry and 100,000 concurrent producer/consumer credits; complete host/save/profile/archive suites; native LVGL adventure count refresh and map/team/battle regressions; watch206 and shared WebAssembly builds. Real walking accuracy and improvement on the physical watch remain to be confirmed after OTA installation. No connected watch was reset or flashed during development.
