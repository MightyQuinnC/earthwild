# Earthwild firmware and content updates

Status: a native HTTPS OTA client, signed release packager, two-slot partition
layout, save-before-activation path, and first-boot rollback hooks are implemented
and cross-compiled. No physical update, interrupted-power recovery, delivered
flash-capacity check, or device rollback test has passed yet. The old browser
service worker is unrelated to this updater.

This document distinguishes the current [network implementation](firmware/runtime/network.cpp)
from additional hardening required before shipping. It supersedes the earlier
separate-app/separate-content-bank proposal.

## Current player flow

The native interface lets the player configure Wi-Fi, check the configured HTTPS
manifest endpoint, and choose to install an available higher-build release.
Ordinary pet play is local. A network worker reports check/download stages and
progress without owning game mutations. Installation is deliberate; charging is
recommended. A measured low-battery gate, durable download resumption, explicit
release channels, and a general migration UI are not currently implemented.

The running application stays in its existing slot during download. After the
candidate is completely written and verified, the game task flushes its latest
save before selecting the new boot partition and restarting. A failed save does
not authorize activation. Download failure aborts the inactive candidate; retry
starts a new download rather than claiming a persisted resume offset.

## Current trusted release format

[package_release.py](firmware/tools/package_release.py) validates the application
image, target, version/project identity, maximum slot length, and the supplied
signing key against the embedded public key. It creates a signed envelope:

| Signed payload | Current fields |
| --- | --- |
| Format/target | `format:1`, exact supported board identifier |
| Release | Human version string and monotonic numeric build |
| Image | Direct HTTPS firmware URL, exact byte length, SHA-256 |

The envelope contains base64 payload and signature. The device verifies the
publisher signature with its embedded public key before trusting the image URL,
length, hash, or build. Private signing keys stay off the gadget and outside the
release package. Existing internal project identifiers and configured release
origins retain their `hearthwild` names after the visible Earthwild rename.

The client uses the certificate bundle, disables automatic redirects, bounds the
manifest, rejects unsupported targets/versions, and checks the complete image
length/hash before calling `esp_ota_end`. TLS time uses network UTC; the pet's
local RTC schedule is separate. A signed manifest authenticates who approved the
image hash; HTTPS authenticates the server connection. [ESP-TLS server
verification](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/api-reference/protocols/esp_tls.html#tls-server-verification).

This is application-level release authentication. It is **not** a claim that
hardware Secure Boot, eFuse anti-rollback/key provisioning, or bootloader signed-
image verification has been configured. Those need a separate measured release
and recovery policy; an ordinary content update must not silently burn eFuses.
[ESP-IDF secure OTA distinctions](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/api-reference/system/ota.html#secure-ota-updates-without-secure-boot).

## Flash and content budget

The current [partitions.csv](firmware/partitions.csv) targets 16 MiB flash:

| Partition | Offset | Size |
| --- | --- | --- |
| System NVS | `0x9000` | `0x6000` |
| OTA metadata | `0xf000` | `0x2000` |
| PHY | `0x11000` | `0x1000` |
| `ota_0` | `0x20000` | `0x700000` = 7 MiB |
| `ota_1` | `0x720000` | `0x700000` = 7 MiB |
| Game-save NVS | `0xe20000` | `0x40000` = 256 KiB |

The remaining flash is deliberately unallocated, not extra app-slot space.
Verify the delivered device really has the configured capacity before flashing.
Every installed image must independently fit within 7 MiB, including code, native
textures, rules/catalog, English model, image headers, and alignment. Actual
build reports—not a browser PNG-size total—establish fit. PSRAM is volatile
working memory and cannot make an oversized application fit in flash.

**Code, art, rules, and model are bundled into one application. There are no
independently writable content/model banks in this release.** App rollback also
selects the previous bundled content/model. The old planning envelope of two
3 MiB apps plus two 3.5 MiB content banks is historical and must not be combined
with this layout. Do not add model/content partitions or shrink the recovery
slot to force extra features into the image.

## Current download, activation, and trial boot

1. Verify the bounded signed manifest and higher build, then select the inactive OTA partition.
2. Stream the candidate over verified HTTPS into that partition while hashing its bytes. Check the slot capacity, final length, complete HTTP response, and authorized SHA-256.
3. Finish the application image validation. Keep the current boot selection if download or verification fails.
4. The game task saves its latest complete state successfully, selects the staged partition, then restarts.
5. With rollback enabled, the runtime checks a pending-verification boot after about 30 seconds. It requires usable save state, available IMU, and the configured required voice initialization, and confirms only after the latest revision is saved. Failed checks use the invalidation/rollback path.

ESP-IDF supports safe inactive application writes and pending-verification
rollback when configured. It does not make arbitrary NVS/data/partition-table
rewrites transactional. Initial USB flashing, bootloader replacement, and
partition-table changes have different failure/recovery risks. [Pinned
ESP-IDF OTA and rollback behavior](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/api-reference/system/ota.html).

The current 30-second startup check is not an isolated copied-save trial:
normal runtime initialization and game processing can occur before confirmation.
For the supported v1/v2-to-v3 transition, separate save banks preserve old-firmware
readability even after repeated v3 autosaves. That does not reconcile later play
between different formats or make arbitrary future layout/catalog migrations
safe. An unreadable save remains preserved and blocks unsafe play/confirmation
rather than becoming a new starter.

## Save preservation and migrations

The resident game state has a format/byte-count/CRC inside a sequenced,
readback-checked two-record root journal. Format 3 uses 13,848 bytes and references
an immutable family archive by game UUID and exact head. Old formats are decoded
under their frozen layouts: v1 is 9,536 bytes, v2 is 10,568 bytes. This is not the
old JavaScript game's JSON importer. Application OTA does not erase these banks.

| Bank | Native namespace | Browser record prefix | Write policy |
| --- | --- | --- | --- |
| Current format 3 | `hearthwild_v3` | `earthwild-current-game-v3-*` | Normal root autosaves after activation |
| Frozen format 2 | `hearthwild_v2` | `earthwild-current-game-v2-*` | Read-only in v3 firmware |
| Frozen format 1 | `hearthwild` | `earthwild-current-game-v1-*` | Read-only in v3 firmware |

Transport journals require their exact configured schema. The boot importer
checks the matching inner version, exact size, CRC, spell bounds and graph before
field-wise conversion. It preserves identities, sex/stage, parents, lifelong
partners, known/pending spells, stats/HP/MP, inventory, RNG, clock/care limits,
hibernation, map/towns/quests, walking, growth acknowledgments and reward receipts.
It does not heal, reroll or grant rewards. Old bytes are never modified in place.

Data activation follows this order:

1. Read and validate current v3 roots and their exact archive chain. The latest complete accepted bundle wins.
2. Only with no v3 marker may authentic v2, or eligible v1, progress be imported. An activated damaged v2 bank is not permission to rewind to v1. Create a new game only if all three banks are empty.
3. Append, commit and verify bounded linked archive batches for the imported family. Preserve original wall/elapsed/RNG anchors. Until a root references them, these staged batches are invisible orphans.
4. Validate the complete family/state relationship, write/read back the candidate v3 root, then commit/read back native `format_ready=3` or browser `...-v3-ready` before enabling gameplay. A valid root with a missing marker can complete activation.
5. After v3 activation, missing/corrupt current storage, unknown markers, unavailable archive partitions, and I/O failures require recovery. Never reset or silently restore stale v2/v1 progress.

Normal births, permanent partnerships and cold transfers use the same archive-first,
root-last transaction. No batch is overwritten. The root journal retains its
accepted physical slot and writes the opposite slot, even for unusual sequence
parity. A failed write/readback never advances its accepted sequence. A root may
have committed even when readback fails, so the old live branch stops until reboot
selects a complete verified bundle. Both accepted root slots retain their exact
historical archive references; failed staged branches remain unreachable.

The dedicated archive occupies flash `0xe60000..0x1000000`, leaving both 7 MiB
app slots and the game-save offsets unchanged. The initial USB partition table
includes it. App-only OTA does not create a missing partition on an older layout.
No automated repartitioning/erase fallback is implemented. On missing storage,
existing records remain intact and unsafe play is refused. The new archive has
finite capacity; storage exhaustion must leave the previous family intact.
Browser storage likewise can fill. Browser v3 writes require a same-origin Web
Lock; other tabs or unsupported browsers are read-only.

The retained v1/v2 banks are pre-upgrade snapshots, not current cross-format
backups. They receive no later v3 progress. Changes made after rolling back to
old firmware are not merged into an already-activated v3 game on re-upgrade.
Downgrading is not a way to carry current ownership or family history backward.

Host tests authenticate exact synthetic bytes produced by the unmodified
released v1 and v2 engines. They cover multi-batch migration, torn/uncertain root
writes, ignored orphans, fresh-sequence retry, corruption/full storage, unchanged
rollback banks, cold restoration and preserved partnerships. Native NVS and browser
blob tests inject commit/readback/quota errors. These are software checks, not
physical power-cut acceptance. Future formats still need exact decoders and
activation/recovery tests.
[ESP-IDF NVS guarantees/limits](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/api-reference/storage/nvs_flash.html).

## Future hardening and content delivery

These are requirements/design work, not current features:

- Persisted resumable-download journals, bound to immutable URL/object identity, exact verified offset/hash, target slot, and complete release identity. Current retry restarts.
- Explicit Stable/Preview channels, supported-save ranges, migration/rules hashes, release notes, key IDs/rotation policy, and staged publisher rollout.
- A measured charging/battery policy, bounded cancel/retry behavior, and validation under Wi-Fi, voice, display, radio, and step load.
- General future-format trial activation and explicit recovery across divergent rollback progress; the retained v1/v2 snapshots are not a universal downgrade/merge protocol.
- Broader device diagnostics and tested recovery when no valid fallback remains.

If future content must live outside the app, it needs its own inactive-bank
verification, compatibility manifest, and atomic app/content/save tuple journal
before use. A partially downloaded pack is never live. Power loss must select
one complete compatible tuple. That would require a measured partition redesign;
it is not implemented and must not overwrite the current game's only working
art/model in place. The current bundled application avoids that separate-bank
activation problem by moving the whole set together.

## Future peer ownership and rollback

Current nearby BLE greetings have no ownership transaction or reward; trades,
friend battles, and shared breeding remain unimplemented. Their future protocol
is preserved in [the architecture](ARCHITECTURE.md#peer-protocol-v1-draft).

Do not install during an unresolved future trade/shared-breeding transaction. A
participant that persisted PREPARED and sent READY may not unlock its offered
monster on an update timeout: its peer may already have COMMIT. Migration must
retain the exact transaction ID, offer/source versions, locks, coordinator
decision, and application receipt. A persisted COMMIT stays authoritative across
updates. Repeated delivery cannot apply ownership twice, and update cleanup must
not clear the peer journal.

After confirmation and resumed play, **do not restore an old save merely to roll
back code**. That could resurrect a traded monster or undo a successful lifetime
breeding partnership. A downgrade must read the latest committed state and keep
its ownership/rules semantics, or be refused in favor of a compatible recovery
release. No free-standing old backup is an ownership-recovery protocol.

Updates, reboots, absent samples, and invalid clocks never create walking. A
future updater may keep counting only if measured queues/cadence/ledger remain
sound; unknown gaps are recorded, not fabricated. Content changes cannot reset
daily limits or replay a claimed quest or reward.

## Acceptance before shipping

These are required tests; none has passed on physical hardware yet.

| Condition | Required result |
| --- | --- |
| Wrong publisher/signature/hash/board, unsupported format, oversized image, invalid certificate/time | Reject without changing working app or pet records |
| Wi-Fi loss or incomplete image | Abort inactive candidate; retry safely; retain current release |
| Power cut during download, boot selection, save flush, or pending verification | Boot a complete supported app with preserved state, or expose recovery without erasure |
| New app fails required initialization or cannot validate the save | Pending first-boot rollback; verify the previous image can still read the preserved records |
| NVS full/corrupt, torn record, readback failure | Recover a prior complete record or block unsafe play; never auto-erase |
| Torn first v2 write with no ready marker; activated v2 later becomes unreadable | Retry only from an authenticated v1 during initial migration; after activation block stale fallback |
| Repeated v2 saves followed by an old-v1 rollback reader | Original v1 records remain byte-identical and readable; no claim of merging later v2 progress |
| Pets, ancestry/partners, growth, hibernation, skill choices, quests, step remainders/credits | Supported updates preserve them without duplicate rewards |
| Full image with art/model/BLE, voice/display/radio load, low battery | Stay within measured slot/RAM/power limits; reject unsupported installation conditions |
| Future PREPARED/COMMIT exchange and late duplicate messages | Preserve locks/decision/receipt; no timeout unlock or resurrected ownership |

Record the exact release, ESP-IDF/component versions, board revision, build size,
and physical results. Cross-compilation and a signed manifest are not substitutes
for end-to-end delivered-device OTA acceptance.
