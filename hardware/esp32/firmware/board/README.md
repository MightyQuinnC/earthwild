# Earthwild · Waveshare 1.8 board adapter

`hw_board.h` is the hardware boundary. The application owns game mutations,
durable saves, audio sessions, and the decision to shut down. Hardware input
arrives through a 24-entry queue; overflow produces `HW_BOARD_INPUT_CANCEL`.
The application should cancel any held voice session on that event.

The pinned Waveshare BSP starts LVGL 9 and touch. Call `hw_board_gui_lock()` /
`hw_board_gui_unlock()` around LVGL calls outside its worker. Game mutations
share that recursive display lock; durable game-save I/O runs after releasing it.
Both official display revisions use the BSP's touch-address detection and
panel offset handling. `build.sh v1` / `v2` additionally reject a board whose
detected revision differs from that selected expectation. The automatic build
accepts either. No physical panel test has been performed.

After 15 seconds without input the awake AMOLED dims from 70% to 25%;
touch activity restores 70%. At 30 seconds it sleeps unless an update download,
held voice input or growth animation is active.

`hw_board_set_screen_awake(false)` sets AMOLED brightness to zero and disables
touch input. It leaves the MCU, input task, and accelerometer running so the
application can continue processing steps. This is screen darkness, not ESP32
light/deep sleep. PWR short and long events come from the AXP2101 key-status
registers; no guessed power-button GPIO or press duration is used. BOOT uses
the published GPIO0 input, with 40 ms debounce. Startup download behavior is
still controlled by the ESP32 boot ROM. Save successfully before calling
`hw_board_power_off()`; hardware long-hold behavior is retained as an emergency
power path and can still cut power independently of firmware.

The PMU adapter uses checked I²C operations. It preserves charger current,
charging voltage, temperature monitoring, regulator rails, and existing key
timing. It enables only short/long key IRQ bits and acknowledges observed key
flags. Battery values come from actual PMU status; unavailable values are
reported as unavailable. No battery life or charging-current claim follows
from a successful compilation.

Acceleration is sampled from the onboard QMI8658 through the vendor component.
The accelerometer runs at 62.5 Hz with ±4 g range; the gyroscope is disabled.
A dedicated motion task polls approximately every 20 ms, independently of
GUI rendering and save transactions. Accepted steps are transferred through
an atomic inbox; failed game credits remain pending for retry. Values are m/s² plus a
monotonic timestamp and sensor counter. A read failure or processing gap over
100 ms marks a discontinuity for the detector. There is no autonomous hardware
step counter, FIFO-history import, or deep-sleep counting implemented here.
Accuracy and power must be measured with real walks and ordinary handling.

RTC setup is explicit. Unknown clocks, oscillator-stop, stopped clocks, and
12-hour mode are reported invalid. This adapter stores years relative to 2000
and a marker in the RTC's one-byte RAM after a verified explicit time write.
It does not silently trust the vendor library's 1970 year encoding, which
does not align with the chip's leap-year rule. RTC initialization does not
rewrite the crystal configuration or apply a guessed calibration. The first
setup requires a valid network/manual time source supplied by the application.

Sources used for this adapter:

- [Waveshare board documentation and revision notes](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8)
- [Published board schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.8/ESP32-S3-Touch-AMOLED-1.8.pdf)
- [Waveshare BSP 2.0.3](https://components.espressif.com/components/waveshare/esp32_s3_touch_amoled_1_8/versions/2.0.3/readme)
- [Official BSP/source components](https://github.com/waveshareteam/Waveshare-ESP32-components)
- [Official board examples](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8), reviewed at commit `01fd3200370a4417b257e8a4c185a04ef931342a`
- [AXP2101 datasheet](https://files.waveshare.com/wiki/common/X-power-AXP2101_SWcharge_V1.0.pdf) and the official example's XPowers register definitions
- [NXP PCF85063A datasheet](https://www.nxp.com/docs/en/data-sheet/PCF85063A.pdf), especially calendar access, oscillator stop, and leap-year behavior

Compilation verifies API compatibility, not delivered-board operation. First
hardware checks must include version label, screen/touch coordinates, PWR and
BOOT, battery status, RTC power loss, real steps with the screen dark, save
recovery, audio, and measured current. No hardware was flashed by this task.


## 2.06-inch watch target (0.1.24)

Use `bash scripts/build.sh watch206` for ESP32-S3-Touch-AMOLED-2.06.
The connected watch was identified by its factory startup log, user confirmation,
and esptool (ESP32-S3R8, 32 MiB flash, 8 MiB PSRAM). This target pins Waveshare
BSP 2.0.1 and retains LVGL 9.3.0. The 410×502 screen uniformly fits the existing
368×448 logical game canvas; LVGL transforms touch coordinates back to it.
Use CLIB allocation so transformed rendering can allocate in available PSRAM.

The vendor schematic routes MOTOR through GPIO18 and powers it from AXP2101
ALDO3. This target configures that supply to 3.0 V, leaves charger settings
unchanged, and initializes the transistor control low. Pulses are nonblocking,
processed by the input task, limited to 200 ms, and forced off before power-off.
Touch buttons and PWR/BOOT use 25 ms; encounters 140 ms; blocked travel 45 ms;
discovery 70 ms; growth 180 ms; startup ready 90 ms. Button haptics are separate
from sound. Blocked travel uses the shared 15-step event; the former native
per-sensor-batch error beep was removed. The browser has no hardware haptic hook.

Audio playback uses this watch's ES8311 DAC; hold-to-talk capture selects MIC1
on its separate ES7210 ADC through standard mono I2S. It does not treat ES8311
as the watch's microphone ADC. The speech model remains embedded in the app.

The watch partition map has two 13 MiB application slots. Game-save and family
archive partition offsets remain 0xe20000 and 0xe60000. Its updater accepts only
signed manifests for `waveshare-esp32-s3-touch-amoled-2.06`, so 1.8 firmware is
rejected. Publishing future native updates requires a matching watch manifest.
The 1.8 target and its partition map remain separate.

Reference: official Waveshare `ESP32-S3-Touch-AMOLED-2.06` repository at
`3de8684cc3b27a8b6aa920157ecf399287528181`, its schematic, and the managed BSP
2.0.1. First-install logs and validation are recorded separately in releases.
A factory dump may contain private settings; it stays outside the repository.

The verified 0.1.25 watch build uses the documented local QSPI/DMA patch in `vendor/waveshare__esp32_s3_touch_amoled_2_06/EARTHWILD-PATCH.md`; startup reached UI ready and the owner confirmed the screen and button haptics. See the release receipt for validation limits.

## Overnight deep sleep (0.1.86)
All sleeping party companions, except timed inn naps, stop motion credits. After
an 8-second scene and a confirmed save, the MCU enters deep sleep with IMU,
audio, screen and radios stopped. Daytime screen-off remains step tracking.
PWR wake uses the published SYS_OUT inverter on RTC GPIO10 (high when pressed),
not the PMIC IRQ net. PWR provides a 90-second inspection window without waking
companions; shake/touch do not wake overnight. An RTC timer wakes at morning.
A <=5-minute timer probe initializes only I2C, reads the RTC and charger, then
immediately sleeps again on battery. A plugged-in probe may load the app for
one automatic check/install, then return to deep sleep. Sleep never interrupts
an active OTA, pending Link transaction, failed save or untrusted RTC.
Hardware reference: https://files.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-2.06/ESP32-S3-Touch-AMOLED-2.06.pdf

Bedtime has a 30-minute grace period. Forced sleep also pauses an active battle
without resolving turns; it resumes manually after waking. The sleep marker
uses existing wake-lock storage (no State/Monster size change): proper home-bed
rest wakes care at75, outdoor/camp rest at0. Affection is unchanged.

## Tap wake and smoother companion voices (0.1.88)

Normal dark-screen sleep can wake on the existing GPIO38 touch interrupt. The
board wraps the LVGL callback without replacing its context. The ISR only latches
a wake request; there is no new touch I2C polling loop while asleep. GPIO light
sleep wake is armed while the display is dark. The first held touch is read in
timer mode and suppressed until release, then the usual event-driven input resumes.
It cannot select a hidden button. PWR and shake wake retain their existing behavior.
GPIO38 is not RTC-capable on ESP32-S3, so overnight CPU deep sleep still needs PWR
(or its scheduled RTC/charger wake); it is not replaced with light sleep.

Monster voices use interpolated sine harmonics and smooth syllable edges, with no
per-sample transcendental math, hard square-wave chatter or audio-rate chopping.
Banter alone gets muted zero pre-roll and a full DMA-ring silent tail before codec
shutdown. Interrupted banter fades to zero. The 100% output-volume setting and
level-up melody/timings are unchanged; audio still closes when idle. Rapid taps do
not queue chatter behind a currently playing sound. Host waveform/lifecycle checks
cannot prove the physical speaker is pop-free: an on-watch listening test is needed.


## Original title tune (0.1.89)

The cover plays the original 25-second bell theme "A Trail of Stars" once per
application start while visible, awake and sound-enabled. It uses small streaming
note data rather than a recording. Continue, screen sleep, mute or speech capture
cancels playback with a fade and codec shutdown. The title is not an idle-policy
exception: the existing 15-second dim / 30-second screen-off rule remains; music
never loops, resets inactivity, or plays during dark overnight maintenance. Level-up
notes and the 0.1.88 companion voices are unchanged. Browser audio obeys autoplay
restrictions and requires an already unlocked AudioContext.

## Touch contact completion (0.1.96)

Compared with Waveshare's official 2.06 factory source at b69801e9f059a4ee1a7b7871e56bd6b99ebfe4fe (`examples/common/amoled_display/amoled_display.c`): keep the vendor controller probe/coordinates, FT/CST drivers and `lvgl_port_add_touch` registration. No controller sensitivity registers are guessed. EarthWild's wrapper now uses the existing 10 ms input timer only during an active contact, returning to factory-style interrupt-driven input after release. A missing release interrupt therefore cannot leave an ordinary tap held indefinitely. Dark-screen input remains disabled; wake contact is still swallowed until lift-off.

UI scroll starts after 20 logical pixels instead of 12; page gestures require 32 pixels and velocity 3. Monster tap guard allows 24 pixels of drift. Actions lock to the originally pressed target, cancel when released outside it, and cannot slide into a neighboring action. Deliberate map drags and page swipes still cancel clicks. Regression tests exercise missing-release IRQs and real LVGL pointer jitter, swipe, drag and exact-once actions. Physical feel still needs owner testing; no watch was available for this release.

## Consistent touch feedback and reading views (0.1.97)

All bound touch actions and the setup/Wi-Fi keyboard share the same 25 ms feedback hook. GPIO18 switches on immediately and a one-shot ESP timer ends the pulse independently of PMU/I2C polling. A serialized deadline protects overlapping pulses and explicit power/sleep cancellation; no periodic motor work runs while idle. Ordinary buttons pulse once on accepted release; off-target release, disabled targets, swipes and holds do not pulse or repeat. The catch minigame's press-down action still pulses once when caught. Keyboard keys use CLICK_TRIG and NO_REPEAT, including mode switches and Backspace. Independent battle/discovery/growth notification patterns remain event cues.

Watch header/footer corners are inset with equal four-pixel logical gaps. A/B are 96x56 logical pixels with larger lettering. Skills now have read-only spell/passive detail pages. Home-desk Dex cards open only for historically collected species; all 21 have original flavor text, and habitats/activity periods derive from the unchanged wild encounter pools. No save, archive, profile or monster-layout change is required.

## Responsive input without vibration (0.1.98)

Gameplay, touch/keyboard, PWR/TALK and startup vibration calls are removed. The hardware safety driver stays available but is not armed by the game. Sound and existing audio cues remain unchanged. The CPU remains240MHz during awake play.

Native touch callbacks enqueue one action and return without storage work. The game task processes that action before background motion/clock work. Both render generation and originating panel identify the target; duplicate pending taps and stale targets are rejected. Press styling is immediate, activation remains on release and swipes still cancel clicks.

Periodic noncritical flushes prefer a200ms input-idle gap, with a5s upper bound; urgent actions, tile/town/fight checkpoints, power-off and OTA activation keep their confirmed-save requirements. Confirmed candidate publication and journal read-marker writes yield the display lock while keeping state changes blocked. An unobtrusive Saving notice appears only after100ms; game state is published after confirmed storage success and after regaining the GUI lock. Early failures regain the lock and preserve the existing root-recovery semantics. This is not an optimistic/background-unconfirmed save.

Battery percentages and shop/delete quantities update existing labels. Existing care bars/timers continue updating in place. Screen transitions retain up to24 recent mood frames and6 recent Nythera frames before loading the next screen; frames are evicted only after the old objects have been deleted, under the GUI lock, within the existing bitmap budget. No artwork is rescaled or replaced.

UI timing counters record callback, queue, action and render high-water times, redraw count and storage-yield count; the native log reports them at most once per minute. Measurements contain no player text/data. Synthetic slow-write and failed-write tests verify callback isolation, lock reacquisition, old-root preservation, exact-once activation, zero feedback callbacks, partial updates and warm-cache reuse. Physical timing still needs watch testing.


## Direct map pan and quiet controls (0.1.99)

Event vibrations return for encounters, recovery, discovery, cooking, growth and normal startup, with existing night-rest guards. Raw touch, keyboard and PWR/BOOT button presses remain silent; no feedback hook is bound. This supersedes the all-vibration removal in 0.1.98.

The Saving overlay and its delayed timer are removed entirely. Confirmed writes still yield the display lock and gate state-changing input; no save is published before storage confirmation. All existing save, profile, archive and partition layouts are unchanged.

The whole world-map viewport is touchable. Map-only direct two-axis panning replaces LVGL's axis-locked gesture; eight physical pixels distinguish a drag, then position tracks the contact without inertia or animation. Marker drags suppress marker activation, while taps and the separate controls remain available. Real LVGL pointer regressions cover blank terrain, a town marker, reverse/diagonal movement, edge clamping, no inertia, and unchanged player coordinates/discoveries/state. Other screens retain their existing scroll threshold.

Successful cooking plays a 650 ms appliance-style single bell strike, streamed from a tiny integer synthesizer on the audio task (not in the UI callback). No recorded asset is added; browser previews use the same partial frequencies and envelope. Other audio cues remain unchanged. Physical watch response still needs owner testing.


## Milestone autosaves (0.1.100)

Ordinary play has no two-second/five-second dirty-state save timer and no urgent flush after every attack or spell. The shared policy commits tile changes, town/camp transitions, encounter creation/resolution, battle completion (win/loss/flee), monster level/growth changes and natural spell offers. An intra-stage level-up is detected directly; it need not emit Grew. Choosing commands and ongoing round damage do not force saves. Direction changes, featured-monster selection and pet taps accumulate until the next checkpoint.

Important transactions still commit before success: item use/purchases, breeding/catches, roster changes, skills, settings, cooking, opening progress, family archive changes, and Link transactions. Overnight deep sleep, firmware acceptance/update restart and explicit power-down finish pending progress. The only background drain is gated by an explicit power-down request, with retry spacing; elapsed time alone never requests it. Short screen sleep does not force a save. Browser footsteps and calendar minutes share the same milestone policy instead of writing after every change.

This intentionally permits unsaved footsteps, care drift and an unfinished battle since the last checkpoint to roll back after sudden power loss or a crash. Existing confirmed roots, failed-readback freeze/recovery, sidecars, partitions and every State/Monster/archive/profile format remain unchanged. Tests use real engine single steps and SaveJournal: no writes for299 steps, one checkpoint at tile300, reload of the prior/current confirmed milestone, protected transactions, non-growth level/spell milestones, win/loss/flee boundaries, quiet ongoing turns, failed checkpoint preservation and shutdown guards.


## Tent care, overnight inn and Dex forms (0.1.101)

After at least six hours of sleep, the common wake path restores Food, Play, Talk, Walking and Bath to75% for a home/inn bed,50% for a pitched tent, or0% without shelter. Affection/Team Bond stay earned. Short naps preserve care. Camp location and existing persisted bed markers are reused: no save, profile, monster or archive layout changes; ongoing saved tent nights receive the new50% outcome on wake.

Town inns offer either the existing600-real-second recovery or an overnight bed, each10 gold. The short stay is hidden and rejected by the engine starting exactly ten minutes before configured bedtime, throughout the night, until wake time; the deadline handles midnight wrapping. The UI updates if that boundary passes while the menu is open. Overnight stays persist the existing bed marker, preserve duplicate-charge and insufficient-funds guards, restore the inn sleep scene on an asleep reload and use normal overnight deep sleep/OTA behavior. KO health recovery still needs a full safe night; no instant heal. Short stays retain their independent timer and care-preservation rules.

Caught-only Monster Dex records now show96px Baby and Young grey silhouettes beside the normal Adult sprite, using existing stage artwork. No extra art assets or stage-collection tracking are introduced; uncollected species details remain hidden. Tests cover tent50/bed75/unsheltered0 care through bulk, minute and saved reload paths; paid overnight recovery and short-stay cutoff; real watch-pointer inn options, dynamic boundary and restart; three correctly staged Dex sprites with exactly two grey forms; preserved save bytes and UI geometry.


## Bond completion and stable encounters (0.1.102)

Two host regressions reproduced0.1.101 problems: Bond Time kept native LVGL running/hopping animations alive indefinitely when the game task did not tick, and ordinary walking steps recreated a waiting traveler's button and countdown objects. Physical-watch task starvation has not been measured; these tests establish the problematic timing dependencies rather than a device log diagnosis.

Bond Time now has finite animation repeats plus an independent one-shot six-second LVGL deadline that only stops animations and marks completion ready. It never calls gameplay or storage. Redraws use remaining time and cannot restart an expired scene. B, completion and screen reinitialization cancel the old timer and animations. The gameplay task disarms completion before a hook can yield/re-enter, passes a copied participant list and awards through the same confirmed State/profile transaction. Completion/failure cannot run twice. Error dialogue is shown after scene cleanup rather than being overwritten; B returns to Care without a completed scene in history. Unconfirmed writes preserve the prior root and daily use; genuine readback failures still require restart recovery.

A waiting encounter retains its existing controls across footsteps, elapsed/minute changes and care drift while updating its countdown label in place. Recorded steps/state continue normally. Larger72px primary actions replace64px ones. A background tap uses existing EngageEvent to pause the deadline once, without collecting rewards; untouched offers still expire in15seconds and B still skips unclaimed rewards. Traveler/merchant engagement failures are visible rather than silently ignored. Current event identity and ordinary queued-input owner/generation guards remain intact.

New real-pointer tests cover all five travelers, merchant/cache actions, walking plus countdown, background pause/no duplicate pause and unattended expiry. Bond tests delay the game task while LVGL runs, redraw mid-session, inject reentry and slow/failed confirmed storage, verify the prior root and daily lock, cancel with B, reinitialize during a pending timer and invalidate a participant. Save/Monster/profile/archive/partition formats, tent50/bed75 rest and milestone autosaves remain unchanged.

## Monster-side town arenas (0.1.103)

Lanternford, Copperbell and Mossmarket each have a clickable arena on the monster
side of town. Tap the building to walk there and open the cup; the local lantern
must be relit. Festival, Makers and Harbor Cups use levels 25, 40 and 60, and
award 25, 40 and 60 XP to each party companion on every win. Three opponents
fight sequentially. Arena items are prohibited in both the command UI and core;
attacks, spells and retreat retain normal rules. Wild and guardian item use is
unchanged. Arena wins do not award gold or captures.

The existing arena town-index byte identifies the cup; State3 remains 13,864
bytes and Monster remains 128 bytes. No save format, partition, credentials or
player data is reset. Existing pending arenas remain playable. Core regression
tests cover item rejection without spending, reward timing, repeat wins beyond
the old daily cap, save roundtrips and three town tiers. Real 410x502 LVGL
pointer tests cover town approach, lantern lock, cup entry and item-menu bypass.

## Stage-specific Monster Dex (0.1.104)

Baby, Young and Adult each unlock their own colored Dex artwork only after
being owned in that stage. The species list uses a collected form rather than
always showing Adult. Eggs do not unlock any growth artwork. Collected forms
remain recorded after growth, breeding departures and trading. Existing saves
retain ownership and recognize currently owned stages; stages that old releases
never recorded are not guessed. The existing catalog byte retains ownership in
bit 0 and uses bits 1-3 for stage history, with unknown bits rejected. Species
completion milestones still count species once. State/Monster sizes, partitions
and inventory are unchanged. Both guides and synthetic watch-layout tests are
refreshed.

## Encounter contact and clock race (0.1.105)

First contact on a waiting offer queues a pause, independently of its release
action. No inventory/reward/game write runs in the LVGL callback. The native
and browser clock adapters protect the matching queued contact before clock
catch-up, preventing the 15-second deadline from deleting an offer while its
accepted press waits. Rewards remain release-only; A is the alternate action,
and B skips. Pause/resume coalesces in RAM rather than forcing a flash save;
rewards, purchases and encounter completion retain durable saves. Primary offer controls are 80px tall with bounded 10px hit slop.

Copied release commands may survive a harmless redraw only for the exact same
encounter ID and a limited set of offer actions; replacement offers and other
panels retain stale-input rejection. Actual pointer tests cover an 18px drift,
press-to-clock scheduling, queued release across redraw, drag-off cancellation,
all travelers, cache/shop, stale replacement and unattended expiry. This patch
retains the stage-specific Dex fix from 0.1.104, unchanged saves and milestones.

## Any-touch battle takeover (0.1.106)

Any pointer contact on the displayed wild-battle countdown queues manual control,
including status cards, scenery, blank command space and scaled screen margins.
The input-device callback queues intent only. Native/browser clock synchronization
claims the same battle ID before catch-up can start auto-battle. ChooseCommands
spends no attack, spell, item, turn or pause-save; unattended openings retain the
existing automatic outcome. An in-place Manual control label acknowledges touch
while held, without replacing objects under the finger.

Waiting-battle buttons and the timer remain stable across footsteps and countdown
ticks. The Commands action is 80px tall. A copied opening action survives harmless
redraws only for the same active battle. Failures stay visible instead of being
hidden by closing the panel. Offer-touch fixes, Dex collection, arena rules and
save layouts remain unchanged. Tests use real 410x502 pointer input, all action
corners and screen regions, delayed clock catch-up and no-turn/no-save checks.
