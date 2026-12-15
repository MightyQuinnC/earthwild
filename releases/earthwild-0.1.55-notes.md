# EarthWild 0.1.55 — Encounters follow time of day

Fresh random eligible-step targets are inclusive: day 06:00–16:59 150–600; dusk 17:00–19:59 150–500; night 20:00–05:59 150–300. The game's existing local clock and landscape time bands are used.

Each target is saved and counted down; restarting, opening menus or crossing a time band does not reroll an existing target. The next target is rolled using the time when the encounter starts. Old 300–900-step countdowns switch once on the first eligible walking credit after installing this version. The countdown reuses existing State3 bytes with a new policy marker; no save or partition layout changes.

Town/camp, sleeping or knocked-out party, blocked terrain, current encounters, pending recruitment and Link pauses retain their existing behavior. Walking still credits supplies and steps; map tiles still take 300 eligible steps. Standing still and banked tickets do not generate fights.

Validation: period boundary hours, randomized ranges across seeds, fresh next targets, interrupted/save-reload continuity, legacy countdown transition, camp/blocked/Link pause and no encounter backlog; host regression suite; native watch206 and shared WebAssembly builds. Version and installed OTA identity both 55. Actual owner OTA/walking test pending. No device reset, USB flash or save backup.
