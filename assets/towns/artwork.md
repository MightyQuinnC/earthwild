# EarthWild 0.1.114 SD town artwork

Generated with the built-in image_gen tool, using the approved EarthWild town-layout preview as a style reference. Original PNG masters are retained. No CLI/API fallback or borrowed game assets.

## Prompt set

Buildings: a genuine-alpha 4-by-4 sheet of sixteen complete, isolated, readable pixel-art building sprites, front entrances facing down in an elevated JRPG camera. Row 1: Lanternford shop, inn, arena, cottage. Row 2: Copperbell forge, inn, arena, workshop. Row 3: Mossmarket shop, inn, arena, nursery. Row 4: broken silver spaceship with cracked cockpit and detached wing, broken teal/copper submarine with damaged propeller and open hull, Hearth resident cottage, empty monster stable. No characters, text, grid lines or painted transparency.

Grounds: three equally spaced overhead ground panels, left to right Lanternford, Copperbell, Mossmarket. Broad vertical and horizontal walkable lanes, empty corner building plots, no buildings or characters. Detailed warm cobblestones and flowers; mountain flagstones/gravel and cliff edging; coastal paving, timber edges and narrow outer water. No horizon, lettering, UI or visible tile grid.

## Conversion and presentation

`hardware/esp32/firmware/ui/tools/export_towns.py` deterministically crops, fits and converts the masters to RGB565(+alpha) pixel RLE. Building frames are 72 by 72; ground frames are 184 by 160. The manifest records master hashes, crop bounds and decoded pixel hashes. Masters are never edited by this conversion.

The SD pack stores all nineteen new art frames as content-addressed files. Runtime image metadata and decoded pixels use PSRAM; only the lazy metadata pointer is mutable internal storage. The card-free 0.1.113 firmware/feed are unchanged by this release.

Town collision/service positions come from `runtime/town_layout.hpp`. Relit-town daily-request totals, not elapsed weeks, select repair stages at 1, 7 and 14 goals. No monster/save ABI changes. Both human and monster districts remain playable. The opposite hero's wreck is never rendered: boys inspect Copperbell's spaceship, girls inspect Mossmarket's submarine. Other journeys are NPC rumors; ship construction/travel begins in a future Chapter Two release.
