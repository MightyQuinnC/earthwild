# Earthwild standalone architecture

Status: native implementation and cross-builds exist; physical acceptance is
pending. The Waveshare ESP32-S3-Touch-AMOLED-1.8 hardware has been ordered and is
expected today or tomorrow at the latest user update. The delivered revision,
battery bundle, and operation have not been verified. No board has been flashed
or physically tested by this project.

## Implemented boundaries

```mermaid
flowchart TD
  Controls[Touch and side controls] --> Input[Native input controller]
  Sensor[QMI8658 samples] --> Steps[Software step detector]
  Input --> Core[Portable C++ game core]
  Steps --> Core
  Core --> Save[Validated complete checkpoint]
  Save --> NVS[Active v3 root and preserved v1/v2 banks]
  Save --> Archive[Immutable paged family archive]
  Core --> UI[LVGL game screen]
  Voice[Held English voice session] --> Reply[Cosmetic intent response]
  Reply --> UI
  BLE[Nearby BLE advertisements] --> Greetings[Bounded cosmetic greeting queue]
  Greetings --> UI
  Assets[Bundled device textures] --> UI
```

One runtime owns game mutations and durable saves. Display work uses the board's
LVGL lock. Sensor, voice, and radio adapters do not mint rewards or change
ownership independently. The actual source is in [firmware/](firmware/README.md):

| Component | Current responsibility |
| --- | --- |
| `core/hearthwild.*` | Deterministic C++17 state/actions, twenty species, care/sleep, combat, family-aware breeding, region/towns, quests, and journals |
| `board/` | Pinned Waveshare BSP, display/touch, checked PMU key/status access, RTC, IMU samples, screen darkness, and power-off request |
| `runtime/step_detector.*` | Timestamped acceleration filtering/detection and discontinuity handling |
| `runtime/save_journal.*`, `nvs_store.*` | Sequenced root records, physical-slot recovery, readback, read-only legacy banks, and format activation |
| `core/family_archive.*`, `runtime/archive_*`, `nvs_archive.*` | Immutable exact-head family records, paged ancestry/cold roster, and archive-before-root transactions |
| `ui/` | LVGL 9 one-screen game interface, overlays, input, and presentation-only animation |
| `ui/tools/`, `ui/generated/` | Build-time native pixel export; 96×96 monster frames and 48×48 tiles |
| `runtime/network.*` | Wi-Fi, signed manifest verification, HTTPS image download/hash, and inactive-slot activation |
| `runtime/audio.*`, `voice/` | Shared ES8311 capture/playback and held offline English MultiNet recognition |
| `nearby/` | Non-connectable cosmetic BLE presence; no GATT, ownership, or game rewards |

The current browser playtest compiles the same C++ core and LVGL renderer to
WebAssembly, with a small JavaScript canvas/storage adapter. The earlier
JavaScript-engine game and iPhone wrapper are historical prototypes. Browser
step overrides do not validate the physical detector. Internal `hearthwild`
namespaces/paths, catalog IDs, service UUIDs, and configured release origins
retain their compatibility names after the visible Earthwild rename.

## Portable core and saves

The actual [header](firmware/core/hearthwild.hpp) exports `createGame`, `act`,
`addSteps`, `advanceTime`, bounded inheritance/breeding helpers, views, sealing,
and semantic validation. The trail team has three slots. A 64-companion resident
care cache is separate from the owned collection: hibernating companions can move
to the cold stable and return at Home. Family records grow in persistent storage
without a game-imposed generation or ancestry-depth limit. The pointer-free
resident state remains below 16 KiB; catalog strings, paged archive records, and
drawing/hardware handles live outside it.

| Native rule | Current behavior |
| --- | --- |
| Starter/growth | One Baby Dewdrop; Young at 40 growth, Adult at 100; battle levels 1–100 are separate |
| Care | Explicit food/items/play/wash, daily growth limits, separate hunger/play needs, and scheduled or early sleep/wake |
| Breeding | Adult male/female, unrelated full ancestry, affection-based fertility; one successful lifetime event; retained parents/permanent partners; rare twins; three natural plus three inherited active spells, two passives |
| Recruitment | Hidden willingness/stat/treat/duplicate odds; new companions begin as Babies; catalog fills only through ownership |
| Combat | Every awake living companion chooses a command, then one speed-ordered round; 23 fixed-effect spell definitions, four passive types, items, and probabilistic retreat |
| Natural learning | Three stored random level thresholds per monster; growth stages do not unlock spells. New babies can begin with Attack alone; eligible inherited spells are available separately |
| Spell progression | Later spell definitions provide stronger effects and higher fixed MP costs; effects/MP costs do not grow with the caster's level or Magic stat. Inheritance keeps the selected move's definition; signature spells are natural-only |
| World | One fogged 9×9 region; 300-step tiles; family gates; three towns; first two guardians open the third-town breeder route |
| Progression | Three guardians/restoration projects, manual Arena, daily requests, merchant/cache/clue encounters, and bounded reports |
| Team/stable | Changes at Home only; cold hibernating pets remain owned and pageable, count for ancestry/duplicates, and preserve full stats/spells/partners |
| Family Tree | Available from Stats; navigate parents and children through the committed archive without deleting old generations |

The rules deliberately differ from the old browser's parent-retirement breeding.
Parents remain owned. The C++ chapter does not claim parity with all 24 old web
spells, web egg incubation, or connected trading. Tests cover complete native
chapter progression and feasible unrelated recipe chains; browser-state equality
is not the acceptance criterion for these changed rules.

The bounded POD state has its own format version, byte count, and CRC inside a
sequenced, readback-checked two-record root journal. Format 3 is 13,848 bytes and
contains the resident care cache, 64-bit entity IDs, game UUID, owned-species
counts, and an exact archive head. The family archive contains permanent birth
and partnership records plus full cold-pet snapshots. The frozen format-1
9,536-byte and format-2 10,568-byte layouts each have an exact authenticated
field-by-field importer; never infer a format from size alone or reinterpret old
bytes as the new struct.

| Bank | Native namespace | Browser record prefix | Policy |
| --- | --- | --- | --- |
| Current v3 | `hearthwild_v3` | `earthwild-current-game-v3-*` | Two-record root journal after activation |
| Frozen v2 | `hearthwild_v2` | `earthwild-current-game-v2-*` | Read-only pre-upgrade snapshot |
| Frozen v1 | `hearthwild` | `earthwild-current-game-v1-*` | Read-only pre-upgrade snapshot |

The archive uses immutable batches of at most 4 KiB. Each has a game UUID,
sequence, checksum, previous exact head, and typed birth/couple/cold records.
Native batches use NVS in the separate `family_archive` partition; browser batches
use separate localStorage keys. The root journal is the sole activation point:
append, commit and read back every new batch, validate the resulting family,
then commit/read back the candidate root before publishing births, partnerships,
cold transfers, costs, or RNG changes. Both retained root slots still reference
unchanged archive records. A failed transaction's unreferenced batches stay
invisible. No existing batch or old generation is rewritten or trimmed.

Startup validates the current root and its linked archive before enabling play.
It checks canonical parents, generation, identity, lifelong partnership, and exact
owned-species counts; current care/stats/nickname/stage can differ from frozen
snapshots. Only family-changing transactions repeat this bounded-memory streamed
check. Ordinary care/countdowns reuse the already-validated genealogy. Tree and
kinship queries are iterative and paged, never depth-truncated. Missing or corrupt
ancestors block unsafe breeding instead of being treated as unrelated founders.

With no v3 activation marker, authentic v2, or eligible v1, records can be imported
and split into bounded initial archive batches. Their wall/elapsed/RNG anchors,
known spells, stats, ownership, and partnerships stay intact. Only after the
archive and root verify is native `format_ready=3` (or browser `...-v3-ready`)
committed. A torn first migration can retry from the untouched older bank. A new
starter is allowed only when all three banks are empty. An already-activated
empty/corrupt v3 bank never silently falls back to old v2/v1 progress; the older
v2 activation policy is respected too. Unknown markers and I/O errors preserve
records and disable unsafe play.

The retained banks are pre-upgrade snapshots, not mirrors of later progress.
Old-firmware play after rollback is not merged into an activated v3 game.
A root write whose completion cannot be verified stops that live branch until
recovery, because the write may actually have committed. An archive-full failure
before root commitment leaves the previous family unchanged. Physical flash and
browser quotas remain finite; the game fails safely when storage is exhausted
rather than deleting parents or imposing a generation count. See [rollback
boundaries](OTA.md#save-preservation-and-migrations).

A same-origin exclusive Web Lock admits one browser v3 writer. Another tab or a
browser without the required lock support opens read-only. This protects the
multi-key localStorage transaction from concurrent-tab writers. Native NVS cache
metadata and boot-only translation/candidate scratch use PSRAM; active UI and
archive caches stay bounded. RAM placement, runtime heap and physical power-cut
behavior still require the combined checks described in the release reports.
[ESP-IDF NVS limits](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/api-reference/storage/nvs_flash.html),
[Web Locks semantics](https://www.w3.org/TR/web-locks/).

## Buttons, rendering, and physical power

The implemented mapping is **PWR short: display sleep/wake; PWR long: save then
power off; BOOT hold/release: one push-to-talk session**. A dark display disables
touch but leaves the runtime and IMU processing active. It is not ESP32 deep
sleep. The PMU's independent emergency power hold remains available even if
firmware cannot complete a save. BOOT-at-startup keeps its ROM download role.
Key-event interpretation and real timing still require the delivered board.
[Waveshare controls](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8#onboard-resources).

The board adapter uses the pinned BSP's V1/V2 panel handling. LVGL owns touch and
display scheduling; external drawing takes the GUI lock. Native textures are
exported at build time and linked into the application, rather than decoding the
entire browser PNG collection on the gadget. Pixel animation cannot feed a pet,
advance a turn, or award steps. A full RGB565 368×448 frame is 329,728 bytes; buffer,
cache, DMA, model, radio, and UI memory must be measured together. PSRAM is working
memory, not spare persistent OTA capacity. [External RAM constraints](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/api-guides/external-ram.html).

## Hardware steps and clock

The implemented board adapter samples the QMI8658 accelerometer at 62.5 Hz, ±4 g,
with the gyroscope off; the runtime polls about 20 ms and feeds a software detector.
Read failures/gaps reset continuity rather than invent steps. This is not an
on-sensor autonomous counter, FIFO history importer, or deep-sleep pedometer.
[Board adapter and primary references](firmware/board/README.md).

Accepted new deltas alone credit rewards. Supply thresholds use cumulative
crossings, so small sensor batches earn the same materials as one large batch.
Outdoors, new steps follow the last heading automatically; camp, town interiors,
encounters, all-asleep parties, and brief pet interactions pause virtual movement
while eligible credits still bank. Manual town controls grant no physical steps.
Fully powered-off hardware records no new walking.

The PCF85063 adapter validates oscillator-stop/clock mode and requires explicit
setup. Valid RTC elapsed time can drive bounded pet-care catch-up after return;
unknown/backwards time is not fabricated into walking or rewards. Physical RTC
retention and the saved-clock high-water behavior need power-loss testing.
Screen darkness, MCU sleep, and radio scheduling are distinct controls. Deep
sleep does not provide continuously running software detection or BLE scans.
[ESP-IDF sleep modes](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/api-reference/system/sleep_modes.html).

## Current OTA layout

The [checked-in partition table](firmware/partitions.csv) reserves two 7 MiB app
slots in 16 MiB flash, OTA metadata, system NVS/PHY, separate 256 KiB game-save
NVS, and a 1.625 MiB family archive at the previously unallocated flash tail.
Existing app and game-save offsets are unchanged. The initial USB package includes
the new table. An older table without `family_archive` cannot be extended by an
ordinary app-only OTA: the new runtime preserves its saves and reports a recovery
error rather than formatting, resetting, or inventing empty family history. Code, rules, device art, and the English model travel in one authenticated
release image. There are **no mutable asset banks**. The earlier 3 MiB app plus
3.5 MiB content-bank envelope was a design draft and is superseded.

The current client verifies a publisher-signed manifest and the downloaded
application hash over HTTPS, writes the inactive slot, and activates only after
the game task saves successfully. First-boot checks, explicit v1/v2-to-v3 bank
migration, and ESP-IDF rollback hooks are implemented. General future migrations,
resumable downloads, measured battery policy, and cross-version progress
reconciliation remain hardening work; no physical OTA acceptance has occurred.
[Current implementation and future contract](OTA.md).

## Nearby pet behavior

The implemented [nearby component](firmware/nearby/README.md) uses NimBLE observer
and broadcaster roles only. A 28-byte legacy advertisement contains the preserved
service UUID, protocol version, species/stage, and a temporary random boot token.
It uses a private random address, passive five-second scans every thirty seconds,
an eight-peer cache, two sightings, and sixty-second peer cooldowns. A global
spacing/expiry policy bounds the cosmetic queue. The component writes no game
reward or ownership state.

The runtime displays greetings only in safe awake contexts, outside fights,
encounters, and growth ceremonies. Nearby can be switched off. The compiled
component and host parser/cooldown tests are not proof of real range, two-device
discovery, power use, or coexistence with voice/Wi-Fi. Advertising is not identity
authentication. No GATT session, trade, friend battle, shared breeding, or online
messaging is implemented. [Pinned NimBLE API](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/api-reference/bluetooth/nimble/index.html).

## Peer protocol v1 draft

This connected ownership protocol remains a design, separate from the implemented connection-free greeting component. It is not implemented trading/battle networking or a guarantee of atomic exchange under every failure.

Advertisement: service identifier, protocol major version, small pet appearance/status fields, and a short-lived discovery nonce. Transfer full pet data only after connecting. Negotiate version, capabilities, content hash, and maximum payload; incompatible rules can greet but cannot battle or exchange monsters.

Connected message envelope: protocol version, message type, session ID, sender identity, monotonically increasing session sequence, acknowledged sequence, bounded payload length, and payload hash. Generate a fresh random session ID. Authenticate a connected peer using the selected BLE security/pairing procedure and an on-screen code check before valuable actions; advertisements are untrusted hints. Fragment to the negotiated transport size, cap reassembly memory/time, and reject duplicate/conflicting or malformed frames. Radio callbacks never mutate game state directly.

| Flow | Proposed messages and behavior |
| --- | --- |
| Presence | `HELLO → HELLO_ACK`; choose one session initiator deterministically to avoid two simultaneous connections. `GREET(eventId)` may produce one animation, with no greeting-triggered replies/rewards. |
| Play | `PLAY_OFFER → PLAY_ACCEPT → PLAY_RESULT`; automatic cosmetic play is allowed under Nearby preferences. State-changing game modes still need explicit choices. |
| Battle | `BATTLE_OFFER → ACCEPT_BOTH → SNAPSHOT_AGREE → ROUND_COMMANDS → ROUND_RESULT → CLOSE`. Freeze the agreed teams/rules and persist battle ID, round, and result receipt. Retries cannot apply the same round or reward twice. Disconnect pauses; it never fabricates a win or makes a monster switch teams. |
| Trade | `OFFER → ACCEPT_BOTH → PREPARE → READY_BOTH → COMMIT → APPLIED_BOTH`. Both players see exact monster IDs, versions, and destinations. See the recovery rules below. |
| Shared breeding | Negotiate exact parents, permanent partnership/bred flags, inherited skills, costs, and child recipient(s) before acceptance. Use the ownership transaction protocol; do not silently reuse a local breeding action across two devices. |

### Ownership commits and interrupted sessions

Use globally unique monster IDs and versions; local numeric IDs alone cannot identify a traded pet. Derive one transaction ID and canonical offer hash including both device identities, source monster versions, destinations, and any agreed result. Persist that same offer on both gadgets. Lock offered monsters against all gameplay mutations while prepared, including care, training, battle, local breeding, and other trades; cosmetic animation can continue.

Choose one coordinator. Each side persists `PREPARED` and its locked offer before sending `READY`. Only after both are ready does the coordinator persist an immutable `COMMIT` decision. It then retransmits that decision until both sides have durably applied it. Each side atomically saves its complete resulting ownership state, transaction receipt, and status before `APPLIED`. A COMMIT is applicable only to its matching persisted PREPARED record and exact source versions; a standalone or stale COMMIT cannot create ownership. Repeated COMMIT messages return the saved receipt and never add/remove a second monster.

Keep the one unresolved transaction and its decision until recovery/finalization completes. A proposed 32-entry recent-history ring is for display and recent replies, not the sole duplicate defense. Compaction must retain the source/version and transaction-state checks; an expired message cannot recreate PREPARED without fresh approval from both players. Test replay after history eviction rather than keeping an ever-growing in-memory set of packet IDs.

An explicit `ABORT` before commitment unlocks the offer. Once a participant has sent READY, **a timeout alone must not unlock or restore its offered monster**: the other device may already have committed. After a reboot, query the coordinator's saved decision using the same transaction ID and offer hash. A prepared participant whose coordinator is unavailable remains visibly pending until recovery; do not guess whether it owns both monsters. After commitment, recovery completes that decision rather than rolling back just one side.

This design can protect ordinary message loss and recoverable reboots when both saved journals remain available. It cannot promise both instant cancellation and atomic ownership when a prepared peer disappears permanently. Deliberately cloned/edited saves and erased devices need a separate trust/recovery design. Keep trading and cross-device breeding disabled until those product policies and the failure tests below are accepted and implemented.

Peer acceptance tests must inject loss, duplication, reordering, disconnect, and power cuts before/after every durable transition; cover simultaneous offers, version mismatch, full inventory, stale monster versions, and save failures. Prove no infinite greeting echo, no repeatable rewards, no double-applied ownership, and a clear recoverable pending state. Test many nearby advertisements against the queue/peer caps. None of these radio or transaction tests have run on hardware yet.


## Timed encounters and local town movement

A newly earned walking threshold may open one map encounter; remaining tickets
bank. A wild fight waits 15 seconds for commands, then untouched fights resolve
with the same bounded turn rules. Choosing commands claims manual control without
advancing a round. Guardian and Arena fights stay manual. An all-sleeping party
queues an automatic fight until awake; force-wake remains available. Merchant,
cache, and clue choices never auto-spend. Stable IDs and saved results prevent
replaying the same collection action.

The native town scene is local presentation. Master/follower movement, pet taps,
and mini-game graphics do not fabricate physical steps. The interface and game
can run on a development computer for software review, but delivered-board
rendering, real inputs, speaker volume, sensor accuracy, and current remain
separate acceptance work.
