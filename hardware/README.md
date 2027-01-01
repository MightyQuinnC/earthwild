> **Historical hardware overview.** For the supported 2.06-inch watch, current battery/card requirements and release installation, use the [current EarthWild setup guide](../docs/installation/README.md). The root README and current strategy guide describe released features. Older board sizes, controls and feature limitations below are historical.

# Earthwild pocket pet

Earthwild is a standalone monster-pet adventure for the **Waveshare
ESP32-S3-Touch-AMOLED-1.8** with a rechargeable battery. Hardware has been ordered
and, at the latest user update, is expected today or tomorrow. Delivery, exact
board revision, battery bundle, and physical operation have not been verified.
No device has been flashed or physically tested by this project yet.

The project now contains native C++ game rules, an LVGL interface, board adapters,
local saves, an OTA client, offline English pet commands, and cosmetic nearby-pet
BLE greetings. Host tests and ESP32 cross-builds establish software behavior and
API compatibility; they do not establish real walking accuracy, microphone
recognition, battery life, or safe power recovery. The old browser game is a
historical prototype, not the current native game or a board emulator.

See the [native firmware guide](esp32/firmware/README.md),
[architecture](esp32/ARCHITECTURE.md), [update contract](esp32/OTA.md), and
[voice implementation notes](esp32/VOICE.md). Existing internal `hearthwild`
identifiers, catalog IDs, service UUIDs, save names, and release origins remain
stable despite the visible Earthwild name.

## What exists now

| Area | Implemented software | Physical verification still required |
| --- | --- | --- |
| Game | One Baby Dewdrop; 19 species; three growth stages; care, sleep, family-aware breeding, turn-based battles, recruiting, a fogged region, three guardians, restoration, Arena, and repeating town requests | Playability and readability on the delivered 368×448 screen |
| Display/input | LVGL 9, pixel assets, touch, BOOT hold/release, checked PMU short/long PWR events | Correct V1/V2 panel/touch coordinates, button behavior, wake, and case access |
| Walking | Onboard QMI8658 sampling and a software step detector; accepted-step credits feed the game | Counted walks, stillness/handling false positives, sensor gaps, and screen-dark current |
| Saving | Bounded native state, validation, CRC, and a two-record NVS journal with readback/recovery | Brownouts, full/corrupt NVS, reboot, and repeated step-credit behavior |
| Voice/audio | ES8311 adapter, speaker cues, ESP-SR 2.6.2 English MultiNet7 model, six held-session intents | Capture format/gain, all phrases, noise, speaker feedback, and memory coexistence |
| Nearby | Non-connectable BLE advertisements, passive scans, bounded peer cache and cosmetic greeting queue | Two gadgets, discovery delays, radio coexistence, and current |
| Updates | HTTPS client, publisher-signed manifest/image hash, inactive-slot write, save-before-activation, and first-boot rollback hooks | Interrupted download/activation, actual rollback, trust configuration, and save continuity |
| Multiplayer | Recovery/consent protocol documented for future battles, trades, and shared breeding | Not implemented; cosmetic greetings do not exchange ownership |

## Delivered board checks

Use the [official Waveshare documentation](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8)
for this exact 1.8-inch AMOLED board. It documents a 368×448 display, 8 MB PSRAM,
16 MB flash, QMI8658 IMU, PCF85063 RTC, AXP2101 power management, and ES8311 audio.
These are manufacturer specifications, not measurements of the ordered unit.

Confirm its rear revision label and package contents. The existing board adapter
supports V1 SH8601/FT3168 and V2 CO5300/CST820 through the pinned Waveshare BSP;
revision-specific builds check the detected panel against the selected profile.
The [store options](https://www.waveshare.com/esp32-s3-touch-amoled-1.8.htm)
distinguish packages with and without a battery. Check connector polarity,
protected cell, enclosure fit, charger configuration, and the actual included
battery before powering it. No runtime-hours promise has been made.

## Side controls and walking

| Gesture | Current native behavior |
| --- | --- |
| Quick PWR press | Darken/wake the display. Touch is disabled while dark; MCU/IMU processing continues so accepted steps can still count. |
| Long PWR press | Save successfully, then request power off. The PMU's independent emergency power hold remains available. |
| Hold BOOT during normal play | Start one bounded push-to-talk session when the selected companion/context allows it. |
| Release BOOT | Stop capture and finish at most one recognized pet phrase. |
| Hold BOOT during power-on | Preserve the ESP32 download-mode role. |

The mapping is implemented from PMU key-status events and the documented BOOT
input; a browser's simulated hold duration is not a vendor hardware threshold.
Real key timing, bounce, release behavior, and emergency shutdown still need
checking. [Waveshare control descriptions](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8#onboard-resources).

Screen darkness is not ESP32 deep sleep. The current adapter leaves the CPU,
input task, and accelerometer active. Software samples the onboard sensor rather
than reading an autonomous persistent step counter. Missing sensor samples are
not reconstructed from elapsed time. Fully powered-off or empty-battery hardware
cannot record new walking. [Board implementation](esp32/firmware/board/README.md).

Outdoors, the team follows its last chosen virtual direction unless camp, town,
an encounter, sleeping companions, or a brief pet interaction pauses travel.
Physical steps still bank eligible supplies while movement is paused. The map is
imaginary; there is no GPS requirement. Manual town movement grants no steps.

## Talking and nearby companions

Hold BOOT, speak one short English phrase, then release. Walk, hungry, play,
wash, rest, and praise produce a scripted response and expression; recognition
does not feed, spend, breed, or award walking. The packed MultiNet model runs
locally. This first native path uses direct PCM decoding, not an AFE/wake-word
loop; its real microphone performance is unverified. Touch phrase controls remain
available. [Voice details](esp32/VOICE.md).

Nearby mode advertises species/stage and a temporary boot token, then passively
looks for compatible Earthwild pets. Two sightings, per-peer cooldowns, and a
small queue limit repeated greetings. The runtime waits for safe, awake UI time;
no greeting interrupts a fight or growth ceremony, changes ownership, or grants
items/Bond/growth. Nearby can be switched off. Internet is not needed for this
cosmetic mode. Trading, friend battles, shared breeding, and unlimited messaging
remain future features. [Nearby component](esp32/firmware/nearby/README.md).

## Updates and save preservation

Current releases bundle code, device art, rules, and the English model in one
application image. The checked-in 16 MiB partition layout has **two 7 MiB OTA app
slots** plus separate save NVS; it has no independently writable asset banks.
A publisher-signed manifest authenticates the image's length/hash, and HTTPS
verifies the server. The application writes the inactive slot and activates it
only after the game task successfully saves. Initial rollback checks are compiled;
no physical update or power-loss test has passed yet.

Manual Wi-Fi check/install is available in the native interface. Prefer charging.
Persistent download resumption, release channels, general save migrations, and a
measured low-battery installation policy remain hardening work. A successful build
is not proof that every interrupted update can recover. [Current OTA behavior
and remaining acceptance](esp32/OTA.md).

## First physical bring-up

1. Record the delivered revision, flash/PSRAM, battery package, and manufacturer schematic.
2. Use the matching compiled board profile; verify display, touch, PWR sleep/wake/off, and BOOT hold/release before judging game behavior.
3. Check RTC setup/retention, save recovery, and a reboot with the same pet and inventory.
4. Compare manually counted walks with the detector, including display-dark walking, stillness, and ordinary handling.
5. Test all six voice intents and speaker cues, then two-device greetings with Wi-Fi/audio/steps active.
6. Measure current and temperature in each supported mode; establish battery and charging limits from the delivered unit.
7. Install a signed test update into the inactive slot; inject failures and verify rollback/save continuity using the [OTA acceptance matrix](esp32/OTA.md#acceptance-before-shipping).

Native game development and cross-compilation are underway; physical acceptance
starts when the hardware arrives. Optional phone backup, broader regions,
connected player ownership features, and hands-free speech are later work.
