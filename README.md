# EarthWild

**New watch? Start here:** [Watch, battery, microSD and installation guide](docs/installation/README.md) · [Download the 0.1.146 SD first-install package](releases/EarthWild-0.1.146-watch206-sd-first-install.zip?raw=true). Existing players should update through **Settings → Updates**.

SD firmware **0.1.146** marks blocked revealed map tiles with X, renames the toxic travel ability Toxic Walk, gives Talk clear electronic ready/release beeps, adds the desert scorpion Sandsting, and restores toxic-ground scenery with background image recovery. Each of the six random travelers now has a 3% chance per encounter. Pickpocket adds 10% normal wild-battle gold; XP Incense and XP Dust replace the old Tea/Biscuit names without changing existing stock. Shared party XP and all current monsters and saves are retained.

The previous map update adds the tracking traveler’s clean square-tile style to the world map, discovered landmark markers to his destination picker, and a restored Chapter One desert with ship components for both hero routes. Existing zoom, panning, direction, waypoints and exploration are preserved. See the [map and desert verification](docs/audits/0.1.140-maps-and-desert.md).

Chapter Two includes the boy’s Wayfarer voyage to the moon and the girl’s Lanternwake voyage beneath the sea. Each route has three map-based ship repairs, five connected regions, 18 new species and a catchable four-star final guardian. A shared five-star species requires qualified cross-route Link breeding. Existing monsters, ancestry, saves, settings, Wi-Fi and Chapter One exploration migrate without resetting. The card-free OTA stays at **0.1.113**. The restored ship stands on its round landing pad and is tappable for return travel. The touch footer provides Clock, Tent, Map and full-screen Showcase; right-edge A/B tabs identify the physical keys with a wider vertical gap. Accessories remain greyed out. Talk starts with a ready cue after the two-second hold. See [the Chapter Two verification](docs/audits/0.1.136-chapter-two.md) and [the controls and Talk fix](docs/audits/0.1.138-controls.md).

[One-page Quick Start & Controls (PDF)](docs/quick-start/EarthWild-Chapter-One-Quick-Start.pdf) — printable US Letter sheet with current-game screenshots. [Quick-start maintenance](docs/quick-start/README.md).

[Chapter One + Two Strategy Guide (PDF)](docs/strategy-guide/EarthWild-Chapter-One-Strategy-Guide.pdf) — ship quests, both voyages, items, cooking, breeding, monsters, spells and story. **Contains spoilers.** [Guide maintenance](docs/strategy-guide/README.md).

[Quick Breeding Guide (PDF)](docs/breeding-guide/EarthWild-Quick-Breeding-Guide.pdf) — illustrated parent pairs and locations for both chapters, Link and Silverdrop, plus skill explanations and all 59 natural loadouts. Breed-only monsters are grey silhouettes; catchable monsters stay in full color. **Recipe spoilers.**

[Phone demo](https://hearthwild-pocket-trail.blond-ibex-8586.chatgpt.site/play) · [Handheld browser preview](https://hearthwild-pocket-trail.blond-ibex-8586.chatgpt.site/handheld.html) · [Signed watch firmware downloads](https://hearthwild-device-updates.blond-ibex-8586.chatgpt.site)

The watch firmware and browser adapter share the C++17 game core and LVGL interface in [hardware/esp32/firmware](hardware/esp32/firmware). Browser and OTA deployments are published separately; check each displayed version or signed update offer for its installed release.

## Chapter One

Start at home, meet and name your slime, and follow the search for Gondwanaland. Pip lives inside Hearth. The three neighboring towns have separated human and monster districts, distinct guardians and stories, and shared rebuilding goals. Successful breeding and the permanent Link open the hero’s ship-restoration project.

Chapter One includes 23 species, 15 special breeding formulas, an Adult Lv 30 starter, mixed-age wild encounters, a three-monster party, care games, cooking, exploration, town requests and the northern arena. Monsters grow from Baby through Young to Adult and can reach level 100. Each species has two passive skills. Monsters remember learned and inherited spells and equip three unlocked spells from the 31-spell catalog; changing the equipped set does not discard remembered spells.

Tap a companion to open care. Monster Info provides stats, care meters and a separate actions page for renaming, skills, compatibility and family history. The desk at home holds the Monster Dex and cookbook. The stable keeper manages the full roster, party swaps and deep sleep. Family records retain parents, partners, descendants and generation counts; archived companions keep their saved data and ancestry.

The permanent Link is already part of Chapter One. A bred adult Hushmallow teaches Mindlink; Neri helps build the device. Create Link shares a three-digit code, Join Link uses a number pad, and the host accepts the joining player. Link supports friendly battles, trading and breeding. PvP has no items. Trades require both confirmations, retain monster data and ancestry, and use saved interruption recovery. Bluetooth closes when a session completes, is cancelled or expires. Two-watch behavior requires compatible firmware and its own hardware testing.

First-start setup asks for Wi-Fi, hero appearance, player name, date/time/region, daylight saving, bedtime/wake time, birthday and sound. Birthday is month/day only; leaving it blank uses the original setup date. Birthday cards remain displayed until closed and are stored at the home desk afterward. Settings offers individual name/clock/schedule options, brightness and sound, Wi-Fi, updates, device information and a confirmed **Reset Game** action. It does not expose the old full-setup, appearance or birthday editors.

## Chapter Two

Restore the boy’s spaceship at Copperbell or the girl’s submarine at Mossmarket. Complete exactly three repair quests by walking to guaranteed salvage squares on the original map; the journal and map track the parts. Existing breeding and Link achievements count. Ordinary town rebuilding goals remain separate.

Each crossing carries your hero and **one chosen companion**. The rest stay safe at their base. Keep your shared bag and gold, explore a new fog-covered map and build a local party. Return to Chapter One anytime from the fixed landing base. Clearing the first settlement’s main quest earns the permanent **Magic Stable**: install it at the landing for cross-world transfers, breeding, nursery and the free daily egg-blessing attempt. Transfers move the original monster, including its full history.

Each route adds six one-star, six two-star, four three-star and two four-star species. New non-boss three- and four-star species require exact recipes using a direct Chapter One parent. Orrastra and Thaloryn are catchable four-star guardian exceptions, with rematches until they join. **Nightsail + Aurellume**, raised on opposite hero routes and contributed by different compatible Link players, creates two five-star Asterune eggs, one per player. Both parents leave permanently; perfect IVs remain a separate chance.

The SD catalog appends new graphics without changing the 734 released artwork IDs. The expanded pack downloads from a separate public artwork host; files are content-addressed and checked against the signed application. Chapter One opens from its cache while missing artwork repairs in the background. Prepare the new pack before the first Chapter Two boarding. Saves, Wi-Fi, family records and audio remain internal. No card formatting or partition change is required.

## Controls

The exploration interface keeps eight touch buttons, left to right. The small right-edge A/B tabs identify the physical side keys; they are not touch buttons:

| Row | 1 | 2 | 3 | 4 |
| --- | --- | --- | --- | --- |
| Top | Team: Monster Info | Bag: item categories | Quests and journal | Gear: settings |
| Bottom | Clock: date and time | Tent: camping | Globe: world map | Showcase: one companion at a time |

Swipe left/right to change pages. Monster Info also uses up/down swipes to change party companions. The world map opens at your location and supports panning, zoom and direction selection. The journal keeps adventure, breeding and gameplay information in separate chapters.

Tap people, buildings and passages to walk to them and interact on arrival. In town, **B walks to the exit and leaves automatically**. A enters an available location and advances dialogue; B closes it. Camping is disabled in towns and other restricted locations. The map handles navigation; the adventure screen shows your traveling companions.

**Side A / TALK (BOOT):** tap for A; hold for **two seconds**, wait for the start beep, speak, then release for the stop beep. **Side B / PWR:** tap for B / Back; hold to power down. Short presses wake a dark screen without taking a game action. Normal screen sleep supports tap wake and continued step sensing. Overnight deep sleep uses PWR to wake. Charge before a long walk or outing. Gameplay milestones, including tile changes and completed battles, own autosaves.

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

The [touch-startup follow-up](docs/audits/0.1.135-touch-startup.md) and [verification receipt](docs/audits/0.1.135-verification.json) record rendering, input, graphics, save-compatibility and build checks, and distinguish host testing from physical-watch evidence. The earlier [TALK and rider-anchor verification](docs/audits/0.1.133-talk-and-riding.md) remains documented. Production firmware excludes the local diagnostic console. Source masters and exact artwork prompts are retained in [mounted companions](assets/players/mounted-v3/README.md).

## Browser and legacy reference

The phone demo supplies simulated walking through More and pet phrases through Talk. Its save belongs to that browser/profile/site, shared with the handheld preview on the same site; there is no cross-device cloud save synchronization. Locked-phone physical walking and native Bluetooth sessions require the watch hardware.

The previous JavaScript game, tests and iPhone wrapper remain as legacy reference. [The archived browser guide](README.browser-reference.md) describes that implementation. Legacy save keys are retained rather than silently converted. The current player uses the shared C++/LVGL sources; older release notes in component documents are historical context, not the current feature list.
