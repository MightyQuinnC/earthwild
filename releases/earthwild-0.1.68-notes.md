# EarthWild 0.1.68

- Display-off automatic light sleep with QMI8658 buffered acceleration. Walking and shake detection replay every buffered sample with ordered timestamps; unhealthy or unsupported buffering holds a safety lock and returns to live polling. Voice, audio, Link and updates retain performance locks.
- Settings → Brightness & sound has large controls, 10–100% live brightness preview, Save persistence, and B to cancel. Existing 15-second dim and 30-second screen-off timing stays intact.
- Monster information now has separate Stats, Care, and Menu pages. Rename, Skills, Family and Compatibility live on Menu. Up/down compares party monsters; left/right changes pages.
- Compatibility lists opposite-sex monsters with a positive recorded bond, highest to lowest. All ages can appear; an asterisk marks a pair not ready to breed. Actual breeding remains adult-only.
- Care has labeled steak Food and controller Play buttons. Sleep and the old training star shortcut are removed. Bath is available at inns and through Pip's Bathe party service.
- Playtime opens a six-second park scene with the player's hero and awake, healthy party monsters running around. Completion grants normal play care; B cancels without rewards. Completed scenes cannot reappear through Back.

Existing save and monster formats remain unchanged. Brightness is a separate display preference; no save reset or device flash is performed. OTA preserves monsters, inventory, lineage, settings and progress.

Validation: full host/save/migration/archive suite; buffered motion protocol and step replay tests; power-lock/fallback tests; native LVGL info, compatibility, brightness, care/park, notifications and inn interaction tests; native Waveshare 2.06 and shared WebAssembly builds. Physical watch step accuracy and battery runtime still require measurement after installation; no 8–12 hour runtime claim is made.
