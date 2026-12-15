# EarthWild 0.1.53 — Camp and Zoom travel repair

- Zoom now packs up camp before moving to any destination. Arrival no longer leaves a hidden camp flag that counts steps without allowing travel.
- Existing saves with a camp flag in a town, inside a town/home, or at the restricted castle/water-edge locations repair that flag during normal clock synchronization. Coordinates, monsters, health, sleep state, inventory, quests, family archive and legitimate outdoor camps remain intact.
- Zoom clears the transient home-room/town scene, walking path and rest presentation so the old location does not cover the new destination.
- Camping review covered confirmation/cancel, awake B departure, sleeping B safety, display-only wake, restricted locations, pending encounters, failed Zoom atomicity, real camp reload, six-hour rest revival and recovery, and single-step travel after Zoom.
- Corrected an invalid Link-paused-travel test fixture (its relocated cell had not been marked visited); no Link gameplay policy change.

Validation: full host suite including save migration, family/archive and profile checks; focused camping/Zoom/recovery regression; native LVGL camping/Zoom/sleep/companion/Link interaction tests; watch206 and shared WebAssembly builds. Hardware OTA installation and owner walking confirmation remain pending. No USB flash, save reset, backup or partition change.
