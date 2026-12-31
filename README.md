# Earthwild

SD watch release **0.1.128** pauses step collection, movement and walking encounters throughout update checks/downloads, discards update-period buffered steps and resumes cleanly on failure or completion. It improves Wi-Fi joining with strongest-access-point selection, bounded retries and visible login/address errors. It retains permanent spell memory with three equipped spells, tactical skills and passives, intelligent wild/arena battles with an Auto option, animated spell effects, complete item artwork, Dex rarity stars and timed post-battle rewards. Trail Lure and Scholar Biscuit last 1,200 physical steps; Companion Feast restores all living-companion care, HP and MP while affection stays earned. Existing monsters and saves are preserved; update both Link watches for the new battle rules. The card-free OTA remains 0.1.113. Wireless artwork repair, the loading bar and Help page are retained.

[One-page Quick Start & Controls (PDF)](docs/quick-start/EarthWild-Chapter-One-Quick-Start.pdf) - printable US Letter sheet with screenshots. [Quick-start maintenance](docs/quick-start/README.md).

[Chapter One Strategy Guide (PDF)](docs/strategy-guide/EarthWild-Chapter-One-Strategy-Guide.pdf) - items, cooking, breeding, monsters, spells and story. **Contains spoilers.** [Guide maintenance](docs/strategy-guide/README.md).

Play the phone demo: https://hearthwild-pocket-trail.blond-ibex-8586.chatgpt.site/play?build=0.1.23

ESP32 handheld preview: https://hearthwild-pocket-trail.blond-ibex-8586.chatgpt.site/handheld.html?build=0.1.23

The current game uses the shared C++17 core and LVGL touchscreen in
[hardware/esp32/firmware](hardware/esp32/firmware/README.md). ESP32 firmware and the
browser playtest compile the same rules, art, and interface. There are 22 species,
15 special breeding recipes, an Adult Lv 30 slime starter, three towns, walking
encounters, care games, sleep schedules and lifelong breeding families. Monsters
reach level 100 and learn natural spells at saved, randomized levels; breeding
lets you choose inherited spells. All 26 spells have fixed base power and MP costs.
Species and spells carry one-to-four-star rarity ranks, including a secret
unicorn and its exclusive spell.

Every monster's Stats page opens a permanent Family Tree with parents, partner,
children and the true generation count. The tree has no gameplay depth limit.
Hibernating pets can move to the hometown's frozen roster to free resident care
slots while preserving full monster data, family links and ownership. Saved
history grows with available storage; full or failed writes never trim ancestors.

The first region's intro, townspeople, guardian stories, trail notes and recurring
requests follow the search for Gondwanaland. Human and monster neighbors rebuild
trust through shared work; conflicting maps and unfinished inventions point
beyond the current region. Existing saves keep their progress and hear the story
through updated NPC conversations. The final mystery remains for later chapters.

First-start setup introduces the story, native Wi-Fi, a cute anime-inspired Boy/Girl character and
player name, date/time/region and automatic daylight saving, bedtime/wake time,
player birthday, and sound. Leaving birthday blank uses the original setup
month/day; no birth year is collected. Settings → Setup revisits these choices
without restarting an existing game. Birthday parties show every currently owned
monster, including the frozen stable, with the player in the center. Browser
players can save the complete card as a PNG; larger collections extend the card.

The exploration controls stay in eight fixed positions (left to right):

| Row | 1 | 2 | 3 | 4 |
| --- | --- | --- | --- | --- |
| Top | Slime: team, stats, care | Bag: all items/materials | Quests | Wrench: settings |
| Bottom | A: local interaction | Tent: pitch/pack camp | World map | B: back/exit |

Swipe quests left for completed and right for active; both lists also have tap tabs.
Completed town milestones and repeat-request counts come from the existing save.
Use the map's Direction button to choose your heading. The in-scene house button
has been removed: A enters the town or Hearth only when standing at that location.
B returns through nested panels; in town it walks to the exit, then exits on the
next press, and at camp it packs up. It never teleports home. Camping is disabled
in towns, on town tiles, and during encounters, battles, or pending recruitment.
Food and play remain in monster care. Battle and first-start setup retain their
specialized screens and explicit actions.

The phone demo presents that same game in a single-screen touch layout. More
contains simulated walking controls; Talk offers pet phrases without requiring
a microphone. Progress stays in that browser/profile, shared with the handheld
preview on the same site; there is no cross-device cloud sync. The real handheld
provides physical step sensing and nearby device greetings. Connected trading,
friend battles/chat, invention gameplay, and later regions remain future work.

- `hardware/esp32/firmware/core`: deterministic game rules and family/quest state.
- `hardware/esp32/firmware/ui`: the current eight-icon game and native touch tests.
- `hardware/esp32/firmware/web`: browser adapter and player page template.
- `hardware/esp32/firmware/runtime`: autosave journal, detector, audio, Wi-Fi/OTA.
- `hardware/esp32/firmware/board`, `voice`, `nearby`: native device integrations.
- `dist/index.html`, `dist/handheld.html`, `dist/earthwild.{js,wasm}`: current playtest.

Build the browser with `bash hardware/esp32/firmware/scripts/build-browser.sh`.
Run native rule/storage checks with
`bash hardware/esp32/firmware/tools/test_host.sh`; native UI and BLE checks are
documented in their component READMEs. Build ESP32 firmware with the firmware
bootstrap/build scripts. Hardware has been ordered; real board behavior remains
to be validated. No device has been flashed by this development session.

The current browser has a separate persistent save and labeled walking overrides.
The previous JavaScript game, its tests, and the iPhone wrapper remain as legacy
reference material; [the archived browser guide](README.browser-reference.md)
describes that older implementation. Those files do not power the current player
page. Existing legacy save keys are retained rather than silently converted.

The current deployment source is also retained in the adjacent
`earthwild-web-rename` Site checkout. Its published commit and matching source
fingerprint are recorded in `output/hearthwild/earthwild-v21-deployment.json` in
the parent workspace. Keep browser distribution files synchronized from the
shared native sources before publishing updates.


Watch OTA release: **0.1.110** — [signed firmware downloads](https://hearthwild-device-updates.blond-ibex-8586.chatgpt.site).

The permanent Link is built with Neri after a bred adult Hushmallow teaches Mindlink. Create Link displays a three-digit code; Join Link uses a large number pad, and the host accepts the joining player. Friendly battles prohibit items. Trades require both confirmations and retain names, spells, stats and family history, with saved interruption recovery.

Saved Wi-Fi stays connected on external power and turns off after unplugging. Automatic signed updates run while plugged in during bedtime; manual update checks remain available on battery. Food and Affection stay in fixed positions across the care, feeding and game screens.

0.1.110 fixes Wizzle’s blessing/growth/level/spell handoff, legacy growth-marker loops, duplicate completion during slow saves, and adds tap/A/B growth exits. Failed confirmations show an error rather than restarting the animation. It retains 0.1.109’s change of the level-up/growth sound to two quick beeps (250 ms total), retaining the level-up screen. It retains 0.1.108’s two-monster-per-page Dex with Baby/Young/Adult columns, mixed wild growth stages, about 25% more encounters, 10% stable XP sharing and slower overall affection that improves perfect-IV breeding odds. Both guides are current. Existing monsters, affection and saves are retained without a reset or partition change. All graphics remain built in; SD expansion is separate and not released.


### Graphics storage options (0.1.112)

The standard OTA keeps artwork built in and requires no card. In Settings → Updates,
choose **microSD**, insert a FAT32 card and keep the charger attached to migrate.
The SD build downloads original, hash-verified graphics over saved Wi-Fi before
starting the game. Saves, monsters, Wi-Fi and ancestry remain internal. Automatic
updates remain on the installed storage track. On SD installations, **Built-in**
is disabled to prevent switching to older card-free software. Existing 0.1.110 watches first install the standard update to
receive the selector. Never remove the card during gameplay. The game never
formats cards. Missing or damaged artwork opens recovery instead of resetting saves.

Build the SD option with `-DHEARTHWILD_SD_GRAPHICS=ON`; omit it or use `OFF` for
standard. Both use the unchanged watch partition map. Sound and voice remain built in.

The 0.1.112 updater repair reduces internal artwork metadata and downloader stack use, retaining both OTA tracks and unchanged saves.
