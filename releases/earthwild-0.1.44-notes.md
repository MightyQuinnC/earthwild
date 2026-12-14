# EarthWild 0.1.44 — companion names, restful nights and town feedback

This is an OTA application update for the Waveshare ESP32-S3 Touch AMOLED 2.06 watch. It uses the existing application slots; it does not flash USB, reset the game, erase storage or change the partition table.

## Player changes

- Name a recruited or bred baby from its welcome screen. Rename any resident companion from either monster stats page using the large Caps/Symbols keyboard. Names are trimmed, limited to 19 ASCII characters, and saved through the existing durable candidate/checkpoint transaction. Cancel leaves the name unchanged. Entity IDs, stats and lineage remain intact; cold/departed family records retain the latest name.
- A fully sleeping party enters a quiet resting scene. At home, the human settles into bed and companions settle on the rug. Camps/trail rest uses sleeping companion artwork. Travel pauses while actual steps continue to count. A/Wake party explicitly wakes them; waking only the display does not wake companions or dismantle camp. Existing six-hour recovery, eight-hour maximum sleep and schedule rules remain.
- Town and home walking use 85ms position tweens at 95ms steps instead of redrawing the whole scene every 150ms. Tapped NPCs bounce; tapped buildings shake briefly before walking begins. Walking to them still requires A to talk/enter. B remains the exit control.
- Medicine and Ether work on eligible party members outside battle anywhere, including after a fight. Full/KO/nonparty targets cannot consume them. Revival remains separate.
- Remove Test Walk from watch Device Information. Nearby stays secret: no Settings entry or startup advertising/greetings before Link ownership. Link is a permanent bag key, with no discard/chest action. A hidden five-tap version-button entry opens session-only cosmetic BLE testing; turn Nearby ON there on both devices. This neither grants the story item nor implements battles/trades. Actual Link story acquisition and multiplayer combat/trade protocols remain future work.
- Shorter impact/spell sounds use an integer lookup oscillator. Combat effects use fewer particles, localized flashes, damped shakes and elapsed-time animation recovery. Counter-hit/victory cues are delayed so they do not pile up. Commands cannot double-submit during impact animation.
- OTA downloads refresh the signed release offer, report more specific failures and refresh percentage/detail text. Sequential erase, a short scheduler yield and temporary Wi-Fi power-save disable replace the old upfront erase path. The existing signed manifest/SHA256/target/rollback and confirmed-save activation gate remain.

## Compatibility and validation

Raw game State3 remains 13,848 bytes. Existing profiles continue to encode as v4; a future owned Link uses an optional v5 profile understood by this build. No current story path grants it. This keeps existing unowned profiles compatible with the prior release. No player save data was copied, backed up or reset while preparing this update.

Host regression tests cover game/save migrations, family archive transactions, calendar/profile CRC, recovery items and rename persistence/rejection/current-name archival. Native LVGL tests cover the actual 410×502 watch layout, naming/cancel, smooth town movement without scene rebuilds, home sleep/display wake, keeper services, hidden Link controls and battle effect timing. Watch firmware build checks both compiled 32-bit flash mapping flags, bootloader fit, exact board BSP and UI stack budget. Home sleep and full-size naming keyboard were rendered and visually inspected.

Publication verification checks the anonymous signed manifest and exact firmware size/SHA256. Physical installation, audio quality, touch feel and the new downloader's speed still need owner testing. Downloading this release uses the updater already on the watch; downloader improvements take effect on subsequent updates. Both watches need their own OTA installation. No claim is made that Bluetooth battles or trading work yet.
