# EarthWild 0.1.56 — Simpler Settings and confirmed Reset Game

- Settings now has three swipeable pages. Character, Birthday date, birthday-card explanatory text and Full setup are removed. Player name, date/time, timezone/DST, bedtime/wake time, sound, Wi-Fi, updates and device information remain.
- Reset Game shows a paginated warning that all monsters, progress, family records, birthday cards, player settings and saved Wi-Fi passwords will be lost permanently. B cancels back to Settings. A advances warning pages; the final A requests erasure. Another notice disarms the confirmation.
- Native reset first commits and reads back an explicit reset request, then restarts. Before opening save/network stores, boot erases only game_save, family_archive and default nvs (Wi-Fi/preferences). The request is removed last, allowing interrupted erasure to resume. App, bootloader, OTA metadata and partitions are unchanged. Reset is refused during firmware download/activation.
- Browser reset requires the exclusive save writer, stops writes and clears only EarthWild storage (all legacy/current banks, archive/profile/cards/preferences). It preserves unrelated browser storage, reloads into setup, and can resume an interrupted reset under the save lock.
- First-time character and birthday setup and birthday cards at the desk remain.

Validation: native LVGL Settings/removal/swipe, warning pagination, B cancel, one explicit confirmation and unchanged state; simulated NVS erase allowlist/order/interruption; browser reset scope/interruption; existing onboarding and item/device Settings tests; full host/save-migration suite; watch206 and WebAssembly builds. No real player data was reset, backed up or flashed. Owner OTA/hardware reset verification remains pending.
