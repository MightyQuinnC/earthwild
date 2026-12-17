# Nearby pet greetings

This optional component broadcasts a pet's species and growth stage and passively
observes other Hearthwild gadgets. After two consistent sightings separated by
at least 750 ms, it can queue one cosmetic greeting. It never accesses the game
core, changes inventory or ownership, awards rewards, or opens a connection.
Battles, trading, shared breeding, online chat, and player identity are outside
this component.

## Runtime integration

Add this directory to the application's `EXTRA_COMPONENT_DIRS` and `nearby` to
the main component's `REQUIRES`. The component owns the NimBLE host configuration;
do not independently initialize another Bluetooth host.

```cpp
#include "hw_nearby.h"

// After save/NVS initialization, on the runtime task:
const bool available = hw_nearby_init(); // Initially disabled.
if (available) {
    hw_nearby_set_pet(leader.species, leader.stage);
    hw_nearby_set_enabled(saved_nearby_preference);
}

// Update the advertised pet only when the leader/species/stage changes.
// Poll only while the UI is awake and safe: no battle, event, or growth ceremony.
hw_nearby_greeting_t greeting;
if (safe_to_greet && hw_nearby_poll(&greeting)) {
    // Queue the UI's short greeting animation using species/stage only.
}
```

The public C API is `hw_nearby_init`, `hw_nearby_set_pet`,
`hw_nearby_set_enabled`, `hw_nearby_enabled`, and `hw_nearby_poll`.
The runtime owns the user's local setting and persistence; the component writes
no preference or peer cache to NVS. A failed NVS initialization never erases it.
When the feature is compiled out, init/enabled/poll return false and the setters
do nothing. When compiled in, disabling stops scans/advertisements and discards
pending greetings while retaining the initialized host task/controller resources.
It is not a promise of zero-power operation.

## ESP-IDF 5.5.5 configuration

This configuration was compiled and linked for ESP32-S3 in a separate scratch
project using the pinned local ESP-IDF. The whole game must independently pass
its application-slot size check and coexistence tests before enabling it.

```ini
CONFIG_BT_ENABLED=y
CONFIG_BT_NIMBLE_ENABLED=y
# CONFIG_BT_BLUEDROID_ENABLED is not set
# CONFIG_BT_NIMBLE_ROLE_CENTRAL is not set
# CONFIG_BT_NIMBLE_ROLE_PERIPHERAL is not set
CONFIG_BT_NIMBLE_ROLE_BROADCASTER=y
CONFIG_BT_NIMBLE_ROLE_OBSERVER=y
# CONFIG_BT_NIMBLE_GATT_CLIENT is not set
# CONFIG_BT_NIMBLE_GATT_SERVER is not set
# CONFIG_BT_NIMBLE_GAP_SERVICE is not set
# CONFIG_BT_NIMBLE_NVS_PERSIST is not set
# CONFIG_BT_NIMBLE_SECURITY_ENABLE is not set
CONFIG_BT_NIMBLE_LOG_LEVEL_ERROR=y
CONFIG_BT_CTRL_BLE_MAX_ACT=2
CONFIG_HW_NEARBY_BLE=y
```

Security-manager support must be off for this connection-free profile: the
5.5.5 observer/broadcaster-only configuration otherwise links an unavailable
`ble_sm_deinit` path. This profile has no pairing or GATT service. Leave
`CONFIG_HW_NEARBY_BLE` off if the complete image cannot fit; its default is off.
Do not reduce game save or rollback partitions to force this optional feature in.

The implementation uses NimBLE's host synchronization callback, a private random
advertising address, non-connectable legacy advertising, passive discovery, and
host-queue events/callouts. All Bluetooth control runs on the host task; runtime
state/queue access uses a short critical section. Task allocation failure disables
the feature instead of claiming it started. The initialization model follows the
[ESP-IDF 5.5.5 NimBLE guide](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/api-reference/bluetooth/nimble/index.html),
with advertising/discovery API usage checked against the pinned first-party
[broadcaster/peripheral example](https://github.com/espressif/esp-idf/blob/v5.5.5/examples/bluetooth/nimble/bleprph/main/main.c)
and [passive-scanning example](https://github.com/espressif/esp-idf/blob/v5.5.5/examples/bluetooth/nimble/blecent/main/main.c).

## Radio payload and bounded policy

The complete legacy advertisement is 28 bytes: BLE flags and 128-bit service data
for UUID `59f18463-c7b2-4b1a-8db0-dcd7e510a6ce`, protocol version 1, species index
0–20, stage 1–3, and a random 32-bit boot token. That RAM-only token supports
self-filtering and deduplication across address changes; it is not a player ID,
never reaches the UI, and changes on restart. The advertising address is also a
session-only non-resolvable private address. These unauthenticated broadcasts
are suitable for cosmetic greetings, not proof of identity or ownership.

Advertising requests 750–1,000 ms intervals. Passive scans run five seconds out
of each thirty, with a 30 ms window per 60 ms scan interval. Pet repaints do not
restart the scan timer. The cache contains eight peers; a recent greeting's
cooldown entry cannot be evicted by a ninth peer. Each peer has a 60-second
cooldown, and a global eight-second spacing limits greeting bursts. Pending
greetings are bounded to eight and expire after sixty seconds. Off clears pending
greetings without resetting existing cooldowns. Unknown UUIDs, versions, species,
stages, malformed fields, and the gadget's own token are ignored.

This is not a distance detector: hearing an advertisement does not prove that a
pet is within a particular number of meters. Range, real microphone/Wi-Fi/BLE
coexistence, power consumption, sleep behavior, and two-device greetings still
need physical tests. No hardware was flashed or run for this component task.

## Checks

```sh
sh hardware/esp32/firmware/nearby/test.sh
```

Host checks cover all 21 species across all three growth stages (including
Wishmane), exact protocol-1 field offsets, every truncated packet length, invalid
fields, bounded malformed-input fuzzing, two-sighting confirmation, self-filtering,
cooldown, off/on behavior, protected-cache churn, global spacing, expiry, growth
stage changes, and the compiled-out adapter. The enabled component additionally
compiled and linked in a standalone ESP-IDF 5.5.5 ESP32-S3 scratch build; its
418,256-byte total image is not the component's incremental size or a whole-game
fit claim.
