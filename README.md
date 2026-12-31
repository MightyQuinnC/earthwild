# EarthWild

SD firmware **0.1.130** opens cached artwork without requiring a full-pack download or internet connection. Missing optional artwork repairs in the background, with clean cached-frame fallbacks and a Repair action. This version includes the stability audit: a centralized six-network Wi-Fi manager, charger/manual radio control, consistent tap/swipe handling, update-time motion pause, safer audio/microphone cancellation and lower graphics memory peaks. Existing monsters, save formats, art quality and gameplay remain compatible. The card-free OTA stays at **0.1.113**. See [the stability audit](docs/audits/0.1.130-stability-audit.md) for tests, measurements and hardware limits.

[One-page Quick Start & Controls (PDF)](docs/quick-start/EarthWild-Chapter-One-Quick-Start.pdf) — printable US Letter sheet with current-game screenshots. [Quick-start maintenance](docs/quick-start/README.md).

[Chapter One Strategy Guide (PDF)](docs/strategy-guide/EarthWild-Chapter-One-Strategy-Guide.pdf) — items, cooking, breeding, monsters, spells and story. **Contains spoilers.** [Guide maintenance](docs/strategy-guide/README.md).

[Phone demo](https://hearthwild-pocket-trail.blond-ibex-8586.chatgpt.site/play) · [Handheld browser preview](https://hearthwild-pocket-trail.blond-ibex-8586.chatgpt.site/handheld.html) · [Signed watch firmware downloads](https://hearthwild-device-updates.blond-ibex-8586.chatgpt.site)

The watch firmware and browser adapter share the C++17 game core and LVGL interface in [hardware/esp32/firmware](hardware/esp32/firmware). Browser and OTA deployments are published separately; check each displayed version or signed update offer for its installed release.

## Chapter One

Start at home, meet and name your slime, and follow the search for Gondwanaland. Pip lives inside Hearth. The three neighboring towns have separated human and monster districts, distinct guardians and stories, and shared rebuilding goals. Later regions and the ship journeys belong to future chapters.

The current game includes 22 species, 15 special breeding formulas, an Adult Lv 30 starter, mixed-age wild encounters, a three-monster party, care games, cooking, exploration, town requests and the northern arena. Monsters grow from Baby through Young to Adult and can reach level 100. Each species has two passive skills. Monsters remember learned and inherited spells and equip three unlocked spells from the 31-spell catalog; changing the equipped set does not discard remembered spells.

Tap a companion to open care. Monster Info provides stats, care meters and a separate actions page for renaming, skills, compatibility and family history. The desk at home holds the Monster Dex and cookbook. The stable keeper manages the full roster, party swaps and deep sleep. Family records retain parents, partners, descendants and generation counts; archived companions keep their saved data and ancestry.

The permanent Link is already part of Chapter One. A bred adult Hushmallow teaches Mindlink; Neri helps build the device. Create Link shares a three-digit code, Join Link uses a number pad, and the host accepts the joining player. Link supports friendly battles, trading and breeding. PvP has no items. Trades require both confirmations, retain monster data and ancestry, and use saved interruption recovery. Bluetooth closes when a session completes, is cancelled or expires. Two-watch behavior requires compatible firmware and its own hardware testing.

First-start setup asks for Wi-Fi, hero appearance, player name, date/time/region, daylight saving, bedtime/wake time, birthday and sound. Birthday is month/day only; leaving it blank uses the original setup date. Birthday cards remain displayed until closed and are stored at the home desk afterward. Settings offers individual name/clock/schedule options, brightness and sound, Wi-Fi, updates, device information and a confirmed **Reset Game** action. It does not expose the old full-setup, appearance or birthday editors.

## Controls

The exploration interface keeps eight fixed buttons, left to right:

| Row | 1 | 2 | 3 | 4 |
| --- | --- | --- | --- | --- |
| Top | Team: Monster Info | Bag: item categories | Quests and journal | Gear: settings |
| Bottom | A: interact / continue | Tent: camping | Globe: world map | B: back / close |

Swipe left/right to change pages. Monster Info also uses up/down swipes to change party companions. The world map opens at your location and supports panning, zoom and direction selection. The journal keeps adventure, breeding and gameplay information in separate chapters.

Tap people, buildings and passages to walk to them and interact on arrival. In town, **B walks to the exit and leaves automatically**. A enters an available location and advances dialogue; B closes it. Camping is disabled in towns and other restricted locations. The map handles navigation; the adventure screen shows your traveling companions.

**PWR:** short press sleeps/wakes the screen; long press powers down. **TALK / BOOT:** hold to speak, then release. Normal screen sleep supports tap wake and continued step sensing. Overnight deep sleep uses PWR to wake. Charge before a long walk or outing. Gameplay milestones, including tile changes and completed battles, own autosaves.

## Wi-Fi, updates and artwork

Settings → Wi-Fi provides ON/OFF, current connection and signal, available networks, up to six saved networks, preference, password editing, hidden-network entry and confirmed forgetting. Selecting a known network reuses its saved password. Temporary failures keep saved credentials. Saved passwords are not returned to the UI or written to logs; the current development configuration does not enable flash/NVS encryption against physical flash access.

Connecting external power enables Wi-Fi and attempts an available saved network. The manager prefers the chosen network when available, falls back to other saved networks and uses controlled retry intervals. Wi-Fi can be switched off while charging. Unplugging switches it off; on battery, manually enabling it keeps it active until switched off or the next charger-disconnection event. Power management uses the external-power signal rather than battery percentage.

Manual firmware checks/downloads work on battery, with charging recommended. Plugged-in bedtime updates check periodically while the display sleeps and install when gameplay is safe. Firmware checks, downloads and verified-restart preparation pause walking progress and new walking encounters; update-period steps are discarded rather than replayed. Saves are confirmed before firmware activation.

The **microSD** build uses a FAT32 card for original graphics. Cached files open offline immediately. Requested artwork is validated before decoding; missing optional frames use detailed cached frames or a clean fallback. Settings → Updates → **Repair artwork** repairs missing content using an already connected network, and connected external power can trigger background repair. Optional artwork repair does not pause play. Verified files survive interrupted downloads.

Keep the card inserted during play. Game saves, monsters, ancestry, settings and Wi-Fi remain internal; the game never formats the card. SD installations disable the older Built-in update track to prevent accidental downgrade. Sound and offline voice remain internal. Both storage builds use the existing watch partition map; compile the SD option with `HEARTHWILD_SD_GRAPHICS=ON`.

## Source, builds and verification

- `hardware/esp32/firmware/core`: game rules, battles, family and quest state.
- `hardware/esp32/firmware/ui`: the shared interface, artwork and native UI tests.
- `hardware/esp32/firmware/runtime`: save journals, motion, audio, connectivity and OTA.
- `hardware/esp32/firmware/board`, `voice`, `nearby`: physical device integrations.
- `hardware/esp32/firmware/web`: browser adapter and page template.
- `dist`: checked-in browser build output; rebuild before publishing browser changes.

The main watch application is [main/app_main.cpp](hardware/esp32/firmware/main/app_main.cpp), built with the pinned ESP-IDF toolchain. Bootstrap and build scripts live in [firmware/scripts](hardware/esp32/firmware/scripts). They do not flash a watch merely by building it. Application-only update procedures must preserve the partition table, bootloader and saved-data regions.

From the repository root:

```sh
bash hardware/esp32/firmware/tools/test_host.sh
python3 docs/quick-start/capture.py
python3 hardware/esp32/firmware/ui/tools/test_touch_controls.py
python3 docs/strategy-guide/check.py
python3 docs/quick-start/check.py
```

The UI runner uses the pinned LVGL sources and capture cache; the guide READMEs describe Python dependencies. Build the browser with `bash hardware/esp32/firmware/scripts/build-browser.sh`.

Automated tests use synthetic saves and cover rule/storage recovery, input bursts and gestures, screen layouts, cached-art startup, missing-resource fallback, Wi-Fi policies, cancellation and transaction regressions. The connected watch's final 0.1.130 image passed application-write verification, reached its interface in 4.106 seconds and loaded the existing collection. Internal DMA headroom is restored, but the current saved network still fails its four-way handshake; **public OTA is held at SD 0.1.127 / Built-in 0.1.113**. See the audit and verification receipt for exact results. Router compatibility, physical touch/audio feel, battery endurance and two-watch radio have separate test limits.

## Browser and legacy reference

The phone demo supplies simulated walking through More and pet phrases through Talk. Its save belongs to that browser/profile/site, shared with the handheld preview on the same site; there is no cross-device cloud save synchronization. Locked-phone physical walking and native Bluetooth sessions require the watch hardware.

The previous JavaScript game, tests and iPhone wrapper remain as legacy reference. [The archived browser guide](README.browser-reference.md) describes that implementation. Legacy save keys are retained rather than silently converted. The current player uses the shared C++/LVGL sources; older release notes in component documents are historical context, not the current feature list.
