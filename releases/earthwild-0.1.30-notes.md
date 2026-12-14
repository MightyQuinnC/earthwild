# EarthWild 0.1.30 — watch update

Waveshare ESP32-S3-Touch-AMOLED-2.06 only. Update the application at 0x20000; never use a merged image, erase flash, reset NVS, or initialize OTA metadata for an existing player.

Combat gives HP more weight within species potential so ordinary companions survive meaningful exchanges. Chapter guardians use levels 8/14/20 and encounter-only health/attack tuning. Recovery items act before retaliation; attacks and spells retain speed-based ordering. The Chapter One campaign regression earns its team and levels, buys medicine with earned money, uses spells and rests at towns, then unlocks the breeder after restoring the first two towns. The third guardian remains an optional harder fight.

Includes species/lineage potential, Magic scaling, walking/fighting XP, care separated from XP, and morning/day/night species pools. Existing legacy progression converts only after the paired player profile loads; monster IDs, collection, lineage, inventory, XP, settings and health fractions are retained. Active encounters defer this conversion. Ordinary stats stop at 99, perfect potential at 100. Family ancestry remains independent of the bounded progression depth.

NPCs have individual subject-specific hint pools and at most one saved hint per local day. Repeated conversation and restart do not reroll it. Encounter recipe clues and learned NPC hints appear in swipeable Adventure Log, Breeding Notes and Gameplay Tips pages. Knowledge is learned rather than exposed all at once. Quest access remains available independently of optional NPC hints.

Watch UI uses more of the rounded display during ordinary play and keeps setup/cutscenes inset. Listening/Thinking text overlays the companion scene. No saved-game reset or new device backup is part of this update.

Save State3/Monster byte layouts remain unchanged. Player profile codec v2 uses reserved bytes for hints and reads v1 profiles. Older firmware cannot safely interpret new progression/profile metadata; do not downgrade an updated save to 0.1.29 or earlier. OTA feed publication and full OTA validation are separate work; this release is installed by USB.

## Future chapter plan (not unlocked by this release)

Chapter One leads to breeding. Future downloadable events introduce cooperative inventions made with monster abilities. Selected girl hero: water route from the coastal town; selected boy hero: air route from the mountain town. Preserve the chosen hero and all existing progress when expanding the world. New routes/devices are not implemented or advertised as playable in 0.1.30.
