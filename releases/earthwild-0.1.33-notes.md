# EarthWild 0.1.33 — full-area world map

The world map opens directly between the existing header and footer, at logical x0/y64, width368/height320, without a modal sheet, inset frame or title row. The companion scenery is not rendered behind this map. Pan, zoom, current location, towns, checkpoints, discovered territory, direction selection and step totals remain available. A larger default map scale uses the wider area; zoom remains adjustable.

Nearby is now a large button opening the existing local-monster page. No species row takes space on the main map; the nearby page retains catalog silhouettes and Back returns to the map. Daily/lifetime steps are text overlays and navigation buttons sit at the bottom of the map area.

No State, profile, lineage, inventory or step-counter formats changed. Existing saves/settings are retained. The 16 KiB internal LVGL stack introduced for the map overflow remains enabled. Update only the application at 0x20000 on an existing Waveshare ESP32-S3-Touch-AMOLED-2.06; do not erase flash or initialize OTA metadata.

Native tests verify exact full-area bounds, fully explored map refresh/zoom, Nearby/Back navigation, retained counters, item/Settings paging, party monster cycling, Wi-Fi pages and unchanged saved-game bytes. Physical install/startup is recorded separately.
