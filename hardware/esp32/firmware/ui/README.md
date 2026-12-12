# Native Earthwild screen

`hearthwild_ui.cpp` renders the portable game state with LVGL 9 at 368×448.
The board runtime owns the clock, step sensor, audio, networking, and autosave.
All UI calls and hooks execute under the board's LVGL lock. UI animation never
creates steps, items, affection, or combat turns.

The opening introduces the search for Gondwanaland with one baby slime. Existing
players hear the legend on returning to the Hearth without resetting or replaying
setup. Town dialogue follows the already-saved guardian and rebuilding milestones:
fear and misunderstanding, listening, then specific shared repairs. Discovery
notes keep their breeding hints and add fragments about conflicting maps and the
old shared technology. Neri's Wildlink and the dragon-assisted skyship remain
future plans in dialogue; neither grants an unavailable feature or reveals the
larger story's ending.

First launch continues from the story into six fitted setup pages: Wi-Fi,
Boy/Girl avatar and name, local date/time and time zone, sleep schedule, birthday,
and sound/controls. Wi-Fi is optional. Native boards show the actual connection
status beside a masked-password keyboard; submitted credentials never count as
connection success. Browser builds show a phone-internet explanation and create
no router credential fields. Live connection updates preserve typed input.

Character, calendar, sleep, birthday and sound edits stay in a local UI draft
until the runtime's final validated save succeeds. Wi-Fi Join applies the entered
network configuration immediately so setup can use that connection. Returning
players can replay Setup or edit the clock from Settings; Cancel preserves the
game and the drafted player preferences. Zone/DST-only changes
use a read-only runtime preview of the same UTC instant; manual clock entries
stay local. Birthday is month/day only. Leaving it blank uses the original setup
date, or the chosen local setup date on first launch. Player preferences live
beside the game save rather than changing State3. The selected pixel avatar
also follows the player's town movements.

Settings includes a Birthday card preview. Automatic delivery waits for an idle,
visible, setup-complete moment and acknowledges only after the full party opens.
The card uses actual owned residents plus paged cold-stable companions, never
historical ancestors. Three and twenty companions fit around the player on one
368×400 pixel card; larger parties use a vertical panorama with bounded visible
rendering. A pixel garland, confetti, and cake remain outside portrait/name slots.
The optional Save PNG callback exports that full panorama in ≤400px tiles,
keeping controls out of the image. `hw_ui_birthday_size`,
`hw_ui_birthday_render_tile`, and `hw_ui_birthday_export_end` do not change game
state or read receipts. Runtime freezes mutations during capture; unavailable
records, a changed roster, or finite output limits fail explicitly rather than
silently dropping companions. The native UI adds no birthday items or rewards.

The four top icons on the trail open care, ongoing quests, camp, and settings.
Settings is always the top-right cog wherever the icon bars are shown. In town
and camp, the satchel takes the camp icon's place. The Monster List is a slime
book in the walking footer and is also available inside the satchel. The four
bottom icons change with context:

| Scene | Bottom actions |
| --- | --- |
| Trail | Monster List, satchel, map, direction |
| Camp | Feed, play, sleep/wake, leave |
| Town | Talk, interact, map, exit |

The envelope opens a read-only quest log with accepted objectives and live
progress, plus unresolved guardian and rebuilding goals for discovered towns.
Quest dots mark unfinished work independently of Journal read receipts. Requests
are accepted and rewards claimed at their town's NPC or noticeboard.

The Monster List starts with a Stable entry. Roster inspection works away from
home, while the core keeps party swaps and hibernation at the home stable. Care
attention propagates through Book and Stable icons, including the satchel's Book.

The top pet icon opens the active team's Care page. Swipe right for a fitted
Stats page and left to return; swipe up/down to cycle only the active companions
while retaining the current page. Browsing does not change the party or save.
Care drags suppress button clicks; deliberate taps still feed or play normally.
Stats uses matching pink bars on a shared 0–100 scale, so swiping between team
members preserves a meaningful comparison. HP/MP display current/max values,
current fill, and a muted maximum extent on that same scale. Combat, bond,
growth, hunger, play need, and cleanliness bars fit on one non-scrolling page;
grade, XP, passives, and Spells remain available. Hunger and play-need bars show
the need itself, so higher values call for attention. Stable inspection shares
the performance bars while retaining its home-only controls and scrollable detail.

Every Stats and Companion page has a direct Family Tree button beside Spells.
The tree shows the selected monster, both parents, its permanent partner, and
paged children, with portraits, names, and the recorded generation. Tap any
relative to continue browsing, or the home symbol to return to the selected
monster. Browsing has no generation/depth stop and never changes care, the party,
or the save. Page-local callback indices keep complete 64-bit entity identities
out of LVGL pointer userdata. Runtime providers resolve the exact game's UUID
and committed archive head; unavailable records are shown honestly.

The Stable's pinned moon tab opens paged hibernating companions from the cold
archive. They remain inspectable away from home, including their family trees;
Wake is available only at the physical home stable. Explicit hibernation uses
the runtime's archive transaction, and successful restoration opens that exact
companion. The 64 resident care slots are a working cache, not a family-tree
limit. Permanent archive growth is bounded by actual device/browser storage,
with failures reported by the runtime rather than deleting old relatives.

Combat hides both bars and puts up to three named party HP/MP cards across the
top. The enemy sprite appears beneath them, with its name directly below its
HP bar. Attack / Spells / Items / Run stay in the bottom command box.
Each living companion submits a command before
the core resolves the round. Battle items provide an ally target chooser.
The waiting encounter displays its remaining response time. A sleeping party
can be explicitly awakened from the battle screen. Finished wild encounters
show their result for 1.6 seconds, then automatically resolve recruitment and
return to the trail. Only an actual new recruit pauses at a welcome screen;
its pending monster ID is saved in the game state until Continue is selected.
Reloading cannot re-roll the invitation. Guardians and Arena results remain
explicit choices, and this timer never advances an active combat round.

Town taps find a walkable path to ground, a building entrance, or a place beside
an NPC. Movement animates one tile at a time; the monsters follow the Master's
actual previous positions. Entering a building or talking still requires a
separate footer action. Town animation grants no walking credit.
The Hearth's house enters a small home town with the same navigation. Its shop
requires walking to the entrance and Interact; the satchel has no shop shortcut.
Stock and prices come from the core's shared shop query: the Hearth sells basics,
and farther relit towns and wandering merchants offer progression-gated stock.

The world view has a fixed scale. Its bottom-right direction icon shows four
arrows, with the selected saved heading highlighted in gold. Tapping its 84×44
target opens the direction choices; selecting a heading creates no steps or moves.
The separate map has plus/minus zoom and a
draggable viewport. A hollow coral pixel pin marks the current tile, with its
tip anchored to the tile center as the map zooms and pans. It never intercepts
town or checkpoint taps. Tapping a discovered town opens its travel choice; a feather
is consumed only by the explicit Zoom button. The Monster List colors species
recorded by ownership and leaves all other entries shaded.

Compatibility compares two individual monsters. The breeding screen selects up
to three inherited spells and one passive from the core's eligible parent union.
The player explicitly confirms selected spells, or chooses "Keep no spells";
opening the page and making picks never starts a breeding attempt. A companion's
spell screen separates up to three Natural and three Inherited spells. Waiting
spells show a steady dot; a full category permits replacing only that category's
slots. Previously learned spells remain available. All six active battle spells
fit in a two-column command grid. The explicit selection flow handles larger
parent candidate pools without
silently truncating them. Natural cards show each monster's stored, randomized
unlock levels up to level 100. These schedules stay fixed after birth; care growth
and the three age stages do not teach spells. New babies may know no spells and
can always use Attack. Known spell damage, healing, shields, durations, and MP
come from the shared fixed spell definitions, never a monster's level or Magic.
Unaffordable battle cards show their MP cost and are disabled without spending
a turn. All 23 spell types and monster ranks use matching pixel star badges.
Premium spells remain exclusive Natural abilities and never appear in inherited
choices. The four-star secret species stays out of the Monster List until its
recipe clue or ownership unlocks the entry.

The two care games are Berry Catch (catch three moving berries within six drops)
and Memory (four pairs). Only completing a game submits a Play reward action.
The core enforces daily limits. Growth uses an unskippable 6.5-second visual
ceremony and its musical cue. Each stage is persistently acknowledged only after
the player has watched it. Screen-off growth queues until wake, and interrupting
a ceremony by sleeping the display restarts it in full on wake. Baby → Adult
progress made while away presents Young and Adult as two separate celebrations.

Nearby greetings are cosmetic and can be deferred while a menu, encounter,
sleep, voice session, or growth event is active. An accepted guest appears for
up to four seconds. There is no ownership or reward mutation from a greeting.

## Assets

The master PNGs in `dist/assets/pixel` remain unchanged. Both generated versions
of the new six-species atlas are preserved in `../art`; the cleaned version is
used for export. The exporter records source SHA-256 hashes and exact crop
metadata in `generated/manifest.json`. It does not assume the new atlas has a
uniform grid: its sprite rectangles and component crop masks exclude neighboring
creatures at uneven seams.

Run the deterministic standard-library exporter from the firmware directory:

```sh
python3 ui/tools/export_assets.py
```

It produces 121 frames: 96×96 monster frames including all three Wishmane stages,
additional slime poses, and 48×48 terrain, town, and item tiles. RGB565/A8 data
totals **2,211,840 bytes**. Pixel RLE stores **1,107,948 bytes** in flash. Only
compressed arrays are linked. The native
decoder validates bounds and lazily caches each image once in PSRAM, with a
hard limit equal to the known decoded total. Descriptors stay valid for LVGL.
Host builds use malloc for this same bounded cache.

The converter verifies every compressed frame against its complete native
bitmap. A headless before/after comparison of twelve native screens produced
identical PNG hashes when the codec was introduced.

The Boy/Girl player art uses two additional **64×80 RGB565A8** sprites from
unchanged original anime-inspired chibi masters:
`dist/assets/pixel/player-boy-anime-v1.png` and
`dist/assets/pixel/player-girl-anime-v1.png`. Exact built-in image-generation
prompts, source paths, transparency, and hashes are retained in
`player-anime-generation.json` beside them. The converter preserves their aspect
ratio and alpha, with four pixels of transparent padding. They retain the same
32×40 town and 48×60 profile/birthday footprints and existing player-name slots.

```sh
python3 ui/tools/export_players.py
python3 ui/tools/test_export_players.py
```

`generated/player-assets.{h,cpp}` provide `art::player(avatar)` independently of
the monster atlas. The two pixel planes total **30,720 bytes in const flash**;
read-only LVGL descriptors stay stable without allocation or decoded RAM. The
actual Xtensa object has zero `.bss`/`.data` bytes and 30,776 `.rodata` bytes.
`generated/player-manifest.json` records exact crop and native hashes. These two
frames do not change the original 121-frame compressed cache or its bound.

## Native host review

The preview uses the same UI, the same portable core, and LVGL 9.3.0. It is a
headless native render, and does not access a device or the player's save.

```sh
git clone --depth 1 --branch v9.3.0 https://github.com/lvgl/lvgl.git /tmp/hearthwild-lvgl
python3 ui/tools/build_preview.py --lvgl /tmp/hearthwild-lvgl --output /tmp/hearthwild-ui-review
```

The script runs touch-input checks for feeding, three-command battle rounds,
explicit Zoom spending, walk-then-interact shops, stable swapping/hibernation,
spell replacement/history, safe nearby greetings, persistent growth, automatic
wild results, durable recruit welcomes, header camping, and the full 121-frame
cache budget. It also writes fourteen 368×448 PNG review fixtures. Host screenshot and
compiler results do not establish delivered-board touch calibration, battery
life, audio quality, speech accuracy, or sensor accuracy.

Walking overrides are inside **Settings → Walking test**, clearly marked as
simulated. The `add_test_steps` hook keeps that bench input separate from the
board's real sensor collection.
