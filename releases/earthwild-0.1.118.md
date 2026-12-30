# EarthWild 0.1.118 — visible loading and reliable SD updates

Startup shows artwork-check progress and a saved-game loading message rather than leaving the display black during verification. Routine overnight maintenance remains dark.

While charging during overnight rest, OTA checks run in half-hour slots. Failed checks/downloads retry after 1, 3, 10 and then 30 minutes; a failed attempt is not marked completed. A finished image waits for the existing save-and-restart process. Unplugging cancels automatic activation safely. Manifest requests bypass stale cache entries.

SD installations disable Built-in in Updates, and the updater independently rejects forbidden track requests. An absent/unreadable SD card cannot start an SD install. Firmware signatures, hashes and newer-build checks remain required.

No save schema or partition changes: monsters, lineage, settings and Wi-Fi remain intact. Existing artwork is reused. Card-free 0.1.113 is unchanged. Native firmware, host regression, actual pointer/storage selection, startup progress, verification, interrupted-download and overnight retry tests pass. Physical overnight operation still needs user confirmation after OTA.
