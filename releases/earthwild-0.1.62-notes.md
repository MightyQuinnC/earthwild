# EarthWild 0.1.62 — Wild battles outside Hearth

Hearth's exterior adventure screen is now eligible for wild encounters. Inside town, the house, camping and other existing travel pauses stay safe. Actual departure steps count toward the configured encounter interval even before 300 steps move the marker into a new tile. At night a new interval remains 150–300 steps; dusk and day ranges remain 150–500 and 150–600.

Reproduced the previous failure with one-step watch-style credits north from Hearth: at 400 total steps the marker reached 4,3 but had only about 100 steps counted toward encounters; sample first fights occurred at 461, 482 and 579 steps. A batched test credit produced a different outcome. The home-coordinate exclusion has been removed; inTown and camp retain the actual safe boundaries. All real steps still count toward daily/lifetime totals and walking supplies, with no chain of backlog encounters.

Wild monsters can now be invited after the very first victory, without starter age, affection or completed-encounter requirements. Normal willingness, food/team-strength bonuses and duplicate penalties remain. Easier early-fight HP remains unchanged. Saved pending wild battles and unattempted victories gain eligibility without changing health, combat progress, monsters or previous attempts. Arena opponents remain ineligible.

Existing in-flight encounter countdowns, monsters, saves, inventory, settings and lineage are preserved. No automatic reset or forced immediate fight is performed. Version and installed OTA build are both 62.

Validation: 96 night starts outside Hearth with individual sensor-sized credits versus an equivalent batch, safe interior and camp checks, existing saved 4,3 countdown continuation, random interval/day-boundary/blocked-path/pause regressions; native LVGL northbound first encounter and map interruption plus 24 map/adventure comparisons; full host/save/profile/archive checks; watch206 and shared WebAssembly builds. Physical-watch walk confirmation remains pending after OTA installation.
