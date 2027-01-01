> **Historical early firmware notes.** For the supported 2.06-inch watch, current battery/card requirements and release installation, use the [current EarthWild setup guide](../../../docs/installation/README.md). The root README and current strategy guide describe released features. Older board sizes, controls and feature limitations below are historical.

# Earthwild handheld · first chapter

Earthwild's current game is the portable C++ core and LVGL interface in this
folder. The browser playtest compiles those same sources to WebAssembly; it is
not the previous JavaScript game. The legacy `hearthwild` code identifiers,
save namespaces, hardware protocol ID, and source paths are retained for
compatibility. The player-facing name is **Earthwild**.

The developing narrative and monster-assisted invention quests are recorded in
[the story direction](story/README.md). That document distinguishes planned
story features from the released game's capabilities.

Version 0.1.9 introduces the search for Gondwanaland through the opening story,
home and town conversations, guardian motives, repeatable requests, trail notes,
and repair reports. Conversations react to the existing dark, relit and rebuilt
town milestones, so saved games receive the story without restarting. The
inventor's psychic communications device and dragon-assisted ships are plans
discovered in the world; connected multiplayer, field talents, and flight still
require future implementation. The later realization stays out of this region.

## Play and test

Open `/play` for the phone demo or `/handheld` for the ESP32 device preview.
Both use the same C++/LVGL game and the same local save on a given browser,
profile and site. On a different phone/browser, progress starts separately;
there is no cloud synchronization. Only one same-site game tab can write at
a time. Closing the other game tab and reloading releases its writer lock.

The phone layout fits portrait and landscape without scrolling the whole page.
Tap More for +300/+1,200 simulated steps. The walking sheet closes so an encounter
is visible. Talk offers the six pet phrases immediately; microphone use starts
only after explicitly holding the optional microphone button. The browser demo
does not count real steps while the phone is locked. Sleep darkens its game
screen; physical IMU walking and screen-off device operation belong to the ESP32.
The separate phone web manifest provides a Home Screen shortcut while leaving
the handheld page and its manifest intact.

The hosted handheld page has the 368×448 touchscreen, simulated PWR/BOOT controls,
and explicitly labeled +300/+1,200-step walking overrides. It has a separate
ongoing autosave journal; it does not erase or import the old browser adventure.
First launch introduces your one Baby Dewdrop and offers native Wi-Fi (or an
offline start), Boy/Girl and player name, date/time/region and automatic daylight
saving, bedtime/wake time, player birthday, and sound. The browser uses the
phone's existing connection and never collects router credentials. Player and
calendar edits remain a draft until the final successful save; pressing Wi-Fi
Join immediately applies that network configuration. Existing adventures can
open Settings → Setup without resetting progress. Player names use 1–19 printable
ASCII characters supported by the handheld font.

The birthday is a month/day only. Blank uses the original local setup month/day;
it can be changed later. February29 is observed on February28 in common years.
An annual birthday party card puts the chosen player in the middle of every
currently owned monster, including hibernating and frozen-stable pets. Three or
20 fit one card; larger rosters extend a vertical panorama. The browser's Save
PNG action renders every panorama tile into a complete local image; if browser
image limits are exceeded, it reports failure instead of silently dropping pets.
Manual card previews do not consume the annual birthday event or grant items.

The region menu covers a bounded catalog of 16 named regions and their supported
DST rules. Sleep and care count actual elapsed minutes; local clock jumps award
no recovery and local bedtime/wake boundaries follow the selected region. Player
profile, annual-card receipts, and clock calibration are stored beside State3,
paired to both retained game roots with content SHA-256 identities. Failure to
read the active pair preserves the latest game read-only rather than silently
rewinding it. Physical RTC, clock transitions and power-loss behavior still need
validation on the actual boards.

Browser speech is optional; its phrase buttons also work without a microphone.
Real step sensing, offline device speech, Wi-Fi provisioning, and nearby BLE
require the physical board.

This chapter includes 20 species, 14 explicit recipes, three towns and guardians,
care games, a three-monster team, earned recruitment, hidden recruitment odds,
stacking treats, family trees, one lifetime breeding event per couple, 1% twins,
relationship decay/hibernation, six-hour sleep recovery, and eight-hour maximum
sleep. Meeting the breeder in the third town requires relighting the first two.
Normal wild results return automatically; an actual recruit pauses for a durable
welcome. Growth ceremonies remain pending until watched.

The native interface uses four touch icons above and four below, with contextual
menus and a Camp header icon on the overworld. Battles use their own full-screen
command menu. The walk-around scene has a fixed scale; the separate map pans and
zooms. Town movement follows tapped destinations and still needs Interact or Talk
at the destination. Monster List entries fill only after recruitment or breeding.

Every monster's Stats/Companion page has a direct Family Tree control. The tree
shows its true generation, parents, lifelong partner and children, with portraits
that navigate through earlier and later generations. Generation is separate
from the capped stat breeding grade. No gameplay generation or tree-depth limit
truncates the pedigree.

The 64 resident care slots are a working set, not a lifetime collection limit.
At the hometown stable, hibernating companions can move to a frozen, pageable
roster and return when there is room. Their full stats, identity, family links
and frozen relationships remain recorded. Cold companions still count toward
ownership and duplicate recruitment odds. Physical storage capacity is finite;
failed/full archive writes preserve the committed history rather than deleting
old generations or spending breeding resources.

## Build

```sh
bash scripts/bootstrap.sh
bash scripts/build.sh auto
```

`auto` supports the original and V2 Waveshare ESP32-S3-Touch-AMOLED-1.8 using the
pinned manufacturer BSP. `v1`/`v2` are diagnostic revision-specific builds.
ESP-IDF 5.5.5, BSP 2.0.3, LVGL 9.3.0 and ESP-SR 2.6.2 are pinned. The delivered
hardware revision and battery option still need checking. No device has been
flashed or physically validated in this workspace.

Builds produce application and merged USB images, metadata, and dependency
notices. Initial installation uses the merged image at address 0x0. OTA uses only
the application image. See the packaged FLASH.md and flash.sh; never run an
unrelated board's firmware or erase flash to recover a game save.

```sh
bash tools/test_host.sh
sh nearby/test.sh
python3 ui/tools/build_preview.py --lvgl /path/to/lvgl-9.3 --output /path/to/review
python3 tools/build_wasm.py --output /path/to/browser-output
```

The browser shell lives in `web/` and the current deployed Site source. The
WebAssembly builder records a source fingerprint and fails if sources change
while compiling. It exports the same UI/core and preserves rapid pointer taps
between LVGL polls.

## Saves, updates, and radios

The resident state is validated by schema, size, semantic checks, and CRC.
Its exact committed family-archive head links immutable bounded history batches
in a dedicated archive partition, without moving the app or game-save offsets.
Archive batches are durable and verified before the candidate state commits.
Earlier save-format banks remain untouched for recovery/rollback; activating the
new format never silently falls back to an older game after corruption.
Two current NVS journal records live in their own `game_save` partition. Meaningful
changes save automatically; cosmetic countdown frames do not wear flash.
Interrupted/corrupt records recover the previous complete valid record; failures
never automatically erase a pet. Accepted sensor steps wait through GUI lock
contention and are committed with the rewards they earned.

PWR short press darkens/wakes the screen and disables touch while the MCU keeps
sampling the IMU. PWR long press requests a final save and board power-off. BOOT
hold gates one offline English utterance; release finalizes it, cancellation
discards it. The microphone RX DMA is stopped outside a held utterance. This is
screen-off operation, not a demonstrated low-power/deep-sleep pedometer.

Nearby mode implements cosmetic BLE greetings only. It does not implement
friend battles, trading, ownership transfers, online chat, or shared breeding.

Wi-Fi stores each player's network and automatically checks the configured
signed HTTPS manifest when connected. Installation remains explicit. The updater
checks the publisher's ECDSA signature, target, version, image size and SHA-256,
writes the inactive app slot, and activates after a current save. Assets and the
offline voice model are bundled with each app so rollback stays coherent.
The 2.06-inch watch has two 13 MiB application slots in 32 MiB flash, alongside separate save/archive space. The 1.8-inch target retains its smaller partition layout.
The signed OTA feed is now public at https://hearthwild-device-updates.blond-ibex-8586.chatgpt.site/manifest.json and targets the 2.06-inch watch. No private signing key, source code, save or credentials are published.

For the2.06-inch32MiB watch, BOTH bootloader and app must enable CONFIG_IDF_EXPERIMENTAL_FEATURES and CONFIG_BOOTLOADER_CACHE_32BIT_ADDR_QUAD_FLASH. The second app slot begins at16MiB; selecting32MiB flash size alone is insufficient. Existing installations missing this require an explicitly approved bootloader+app USB repair, leaving partition table, OTA metadata, saves and family archive untouched. build_report.py rejects watch releases missing either compiled flag.

From 0.1.39 onward, deliver normal watch updates through OTA. Do not silently install by USB as a fallback; discuss a recovery/bootstrap need with the owner first. Publish the application binary plus a matching signed manifest, anonymously fetch both, verify signature/board/build/size/SHA256, then have the owner choose Settings page3 > Updates > Check > Download. Record publication separately from device installation; a hosted artifact alone does not prove a successful watch update. Keep saves/profile/archive formats compatible, preserve existing configured players, and do not reset or create new backups unless requested.

## Validation and remaining work

Core/campaign/catalog, save recovery, synthetic detector, native touch flows,
121-frame codec round trips, screenshot equality, and BLE parsing/cooldown checks
have been run. ESP32 auto/V1/V2 and browser WebAssembly builds compile. Physical
step accuracy, battery life, microphone/speaker behavior, two-device greeting,
charging/power transitions and interrupted OTA still need the delivered boards.
The supported command vocabulary is documented in voice/README.md.

Monsters can reach level 100 and keep three natural spells plus three inherited
spells, with explicit choices when inheritance exceeds those slots. Each of the
23 spells has fixed effects and MP cost; leveling unlocks different spells and
never scales a spell's damage or healing. Three natural learning thresholds are
rolled once per monster and saved, with stronger spells unlocking later.
One- and two-star spells form the normal inheritance pool. Breed-only monsters
can have one three-star natural signature among their three natural spells;
Wishmane has the secret four-star Hearthwish. These signatures are not inherited.
Species use the same star ranks: common, rare, boss/breed-only, and secret.
Four passive types retain a two-passive cap and explicit replacement.

Full alchemy/technology expansion, connected trading, friend battles/defection,
and online chat are future work. The first native breeding event creates Baby
monsters directly; richer egg incubation remains a future presentation feature.

### Breeding departures (0.1.15)
New successful breedings queue a saved goodbye scene. After the scene, Goodbye
permanently removes the parents from ownership and the team; babies fill available
team slots. Failed attempts keep both parents. Existing paired parents are not
removed retroactively. Departed parents retain immutable family-tree records and
cannot return through the stable. State3 layout and save keys remain unchanged.
The departure archive and game/profile root commit before live ownership changes.
