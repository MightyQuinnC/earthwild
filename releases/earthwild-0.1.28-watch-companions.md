# Earthwild 0.1.28 — expressive companions and responsive input

Recognized questions use the matching need: hunger for food, activity for
walk/play, cleanliness for baths, missing HP/MP for rest and bond for praise.
A first offer addressing an unmet need gets an eager happy reply; a satisfied
need gets a flat, unimpressed reply. A second immediate repeat is unimpressed,
and the third becomes angry, even when the original need remains unmet.
Synonymous phrases share their intent counter. Counters decay one step per
quiet minute. A material improvement from actual care resets that question's
counter. Memory is per-monster and transient: questions never change needs,
loyalty, growth, inventory or family records. Sleeping and incapacitated
companions retain appropriate sleeping/sad reactions.

Each species gets a distinct synthesized, nonverbal voice, with family timbre,
age-dependent pitch and several variations. Happy chatter, unimpressed
mumbles, sad murmurs, sharp angry babbling and sleepy sounds share the same
mood selection as the existing per-species expression artwork. Replies apply
to the monster addressed, with a bounce, grumpy shake or subdued movement.
Species form, sprite footprint and relative scale remain unchanged. Tapping
a monster also uses its current mood for both its face and wordless reply.

BOOT release clears Listening immediately and shows Thinking while decoding
finishes. Successful replies dismiss only their own voice notice, restoring
the previous menu; NPC text is preserved. Cancellation clears stale voice
messages. Speech decoding yields between frames so buffered microphone reads
cannot starve lower-priority input/UI work, and finishing has an eight-second
UI timeout. Diagnostic logs contain button/session events, aggregate PCM
levels and recognition IDs, never recordings or recognized text transcripts.
Physical microphone accuracy still needs an on-watch retest.

The falling-berry game moves its existing 72×72 touch target instead of
rebuilding the entire screen every 100 ms. Motion pauses while touching the
screen; UI reconstruction waits for release. This keeps catches and held B
presses intact. Three catches still grant the normal play reward, once. Finished berry and
memory boards are removed from navigation history, so Back after a win cannot
reopen a completed board. Failed berry rounds also return to a clean menu.
Footer A/B now use large code-native pixel glyphs, matching the 16×16 icon
system's exact 2× rendering. Eight-button placement is unchanged.

All save/profile formats remain unchanged. The application-only installation
preserves game_save, family_archive, player setup, Wi-Fi credentials and
preferences. Fresh devices still run setup; updates do not reset it. No new
backup or fresh-game reset is part of this release. The OTA build counter now
matches release 28; publishing/testing the watch-specific feed remains a
separate step. The hosted browser demo is unchanged; browser source shares the
new reaction rules and supplies corresponding mood sounds for future builds.

Validation: full host suite; pure conversation/cooldown/care tests; bounded PCM
and distinct voice checks for all 20 species and five moods; native LVGL tests
for real scaled berry taps, held B exits, one reward, matching artwork, voice
notice ownership, setup, Wi-Fi, notifications and inverse-mapped watch touch.
The game State remains 13,848 bytes and UI init retains a 96-byte frame.

The final application checksum matched on-device. A fresh startup reached
Earthwild 0.1.28 UI ready with setupComplete=1 and healthy saves, archive,
IMU, audio and offline speech initialization. Existing setup was retained.
A live diagnostic monitor was attached for owner testing; no successful
physical spoken recognition is claimed by startup checks alone.
