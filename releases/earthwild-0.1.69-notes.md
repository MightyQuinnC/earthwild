# EarthWild 0.1.69

- Sleep and Wake now apply to all non-hibernating companions together, including those waiting at the stable. Calendar transitions align existing mixed sleep states to the party's common cycle. Deep-sleep storage stays separate.
- Inn recovery still heals the party after its paid ten-minute stay; stable companions share the sleep/wake cycle without receiving the inn's party healing. Waking early cannot revive a KO companion.
- KO portraits always use X eyes, taking priority over sleeping, mood and temporary reactions. Per-species/per-stage face anchors preserve the existing sprite silhouettes and proportions. The shared draw path covers adventure, care/stats, roster, items, compatibility, family/deep-storage portraits, battle replacement and defeated enemies. Historical birthday snapshots retain their recorded celebration artwork.
- KO companions cannot play, start mini-games or join park playtime. Sleeping companions also stay out of playtime. Rest/revival removes X eyes as soon as health returns.

Existing save, Monster and archive formats stay unchanged. No player data reset or device flash is performed.

Validation: full native host/save/migration/archive/calendar suite; group sleep/wake, stable synchronization, KO play rejection, no early revival and full-night recovery tests; actual LVGL X-eye/priority, live and archived portrait routing, park exclusions, mini-game rejection, mood/cache regressions; watch206 and shared WebAssembly builds. Hardware installation remains an owner OTA action.
