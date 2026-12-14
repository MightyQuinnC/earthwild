# Earthwild 0.1.27 — one task per screen and gameplay autosaves

Setup now walks through Wi-Fi, large character cards, a full-screen name
keyboard, today's date, 12-hour time with AM/PM, time zone, daylight saving,
bedtime, wake time, birthday, sound and a final confirmation. Date, time and
sleep controls use large 56-pixel buttons; character cards are 172×272 logical
pixels with 160-pixel artwork. Names reuse the spacious Wi-Fi keyboard with
Caps, Symbols, compact Space and a checkmark. The rounded-screen safe area
is retained, and the entire keyboard fits within it.

Settings lists these choices individually. Selecting a choice opens its own
full-screen editor; Save commits it and returns to Settings, while Back
cancels. Full setup remains available. Birthday left blank still uses the
original setup date. AM/PM, minute changes and hour changes operate separately;
changing a year or month clamps the day to a valid date.

Town entry/exit, world-grid movement, camp changes, encounter/battle state
transitions, recruitment, breeding, growth, discoveries, quest rewards and
other meaningful results now require a confirmed journal/profile checkpoint
before their candidate state is published. Care, shopping, inventory and
settings actions also request immediate checkpoints. Individual footsteps,
ordinary combat turns and cosmetic blocked-terrain warnings can still be
coalesced by the existing background autosaver to limit flash churn.

Long PWR no longer invokes a final save. It stops accepting further sensor
steps and waits for the ordinary autosaver to drain already-pending progress;
power-off is allowed only when saved/current revisions match and storage is
healthy, under the UI lock. A storage failure prevents firmware-requested
power-off. Short PWR continues screen sleep/wake and motion sensing, without
introducing a special save trigger. Hardware emergency power removal cannot
be made transactional by firmware.

The State3 save layout, game_save and family_archive partition locations,
archive format and profile format are unchanged. This update writes only the
application at 0x20000; it does not reset the game or create a new backup.
The browser-hosted demo is unchanged.

Validation: the full host suite passed, including new autosave boundary and
power-off gating cases; native LVGL tests cover the complete setup flow,
large keyboard placement, independent Settings Save/Back, leap days, AM/PM,
Wi-Fi scanning, inverse-mapped watch touch, notifications and town departure.
410×502 character, name and date screen renders were inspected. Existing
monster data remains byte-identical in the setup tests. Native compilation
retains a 96-byte UI-init frame and fits the watch's application partition.

Installation: device hash verified, restarted, and serial startup reached
Earthwild 0.1.27 UI ready with setupComplete=0, saves/archive/IMU/audio healthy
and offline voice ESP_OK. No startup panic was observed. Owner testing of the
new screens and physical power behavior remains separate from these checks.
