# EarthWild 0.1.47 — guardians, a special home and pixel-art landscapes

Each of the three town guardians now has its own adult sprite in the town square, separate from NPCs and the breeder. Tap the guardian to get its reaction and walk over, then A opens its dialogue. Defeat it once to relight the town. If you decline or it refuses to join, it remains in town and offers a deliberate Rematch guardian action on later visits. Another victory allows another normal treat/invitation attempt. Once that individual guardian joins, its town sprite disappears and further challenges are locked. Breeding or owning another member of the same species does not substitute for recruiting the guardian.

Only the first victory grants the liberation gold/XP/growth/bond rewards, TownLit/ChapterComplete events and restoration cutscene. Rematches preserve all town restoration, quests and breeder progression. They still use ordinary combat, consume offered treats and require winning before inviting. A loss retains the town's liberation and guardian eligibility, with the existing home recovery flow.

## Save compatibility

State3 remains 13,848 bytes; World remains 342 bytes. The former alignment byte at World offset5 now stores a tagged three-guardian recruitment mask and current-rematch bit; the step-remainder offset6, every other existing field, all partitions and archive/profile formats remain unchanged. Untagged old saves load unchanged and mean no recorded individual guardian recruitment. Older saves did not distinguish a caught town guardian from a wild/bred member of the same species, so guardians remain available for recruitment again rather than guessing from catalog ownership. No existing monster, lineage, gold, inventory, location or town progress is discarded or rebuilt. Recruitment flags survive autosave, restart and a guardian later leaving through breeding.

## Validation

Core tests cover all three guardians, first-victory versus rematch rewards/events, declined and unsuccessful invitations, successful recruitment, save/reload and recruited lockout. The host core regression is updated to require reward-free rematches rather than locking an uncaught guardian. Native 410×502 LVGL tests cover the actual visible guardian, tap/path/A dialogue flow, large paginated dialogue, explicit rematch action, skipped repeat cutscene and sprite/collision removal after recruitment. Home/stable and notification tests also pass. Existing save migration and archive/profile tests are run as part of the full host suite; the watch206 build validates the original board, partition and 32-bit flash mapping requirements.

Signed OTA publication and anonymous full-download hash verification are recorded separately. No USB flashing or save reset is performed. Physical installation and watch interaction testing need owner confirmation.

## Campsite scenery correction

Camp scenery no longer inherits buildings from the hometown tile. At a town-like overworld location it shows open outskirts ground; other terrain keeps its local landscape. The tent and fire sit on the clearing ground behind the large companions. Night sky, lighting and existing weather remain driven by game time and location. Resting while camped stays outdoors even at the home coordinate; it does not switch to the home bedroom. Camping inside towns remains disabled. No map coordinate, step counter or save is changed by drawing this scene.

Native awake/asleep camp tests and 410×502 night renders verify the tent/fire, absence of the home bedroom, and unchanged saved game while rendering. The actual rendered layouts were visually inspected.

## Final artwork and home layout correction

This release replaces geometric adventure scenery with a shared original pixel-art atlas for all Landscape kinds. Runtime sky/time, weather and corruption lighting remain dynamic. The transparent tent/fire equipment layers over the land's own backdrop, rather than imposing forest scenery; a town-like tile uses open outskirts ground. Home has a distinctive green-roofed cottage with a slime crest in both adventure and hometown views. Generated raw RGB565/A8 descriptors are immutable flash data. The legacy camp sprite RAM buffers are removed.

A resolved-layout conversion bug put bottom-right building artwork outside its slot. Resolve child coordinates before converting them to local coordinates; this restores the actual home and notice board. Regression tests now assert their real local positions, not just image/object presence. The actual home-entry → walk to cottage → room → sleep flow is tested with its saved camp/travel-pause flag set, and bedroom sleep now explicitly takes priority over that flag. Camp sleep remains outdoors. Room furniture and save semantics are preserved.

Artwork masters, references, final prompt briefs and exporter are in assets/artwork-0.1.47.md. Built-in image generation was used, followed only by deterministic crop/format conversion. Native renders are inspected at the watch's 410×502 layout. Background images are excluded from the existing enemy-only sprite count test, which still rejects extra monster sprites in battle.

## Hearth and Pip

Hearth now has just the special cottage, stable and Pip, the caretaker/first guide. The old shop and inn are removed, and supplies come from actual liberated-town shops and encountered merchants. Pip offers introductions, seven repeatable swipeable lessons, party grooming and one specialist hint per day. NPC speech balloons are centered, contained pixel bubbles with white ellipses or pink quest exclamations. Clicking a person approaches from a safe side and remembers the target so A talks instead of entering the adjacent inn. New setup completes inside the home; the existing inTown flag persists indoor home visits without changing portable State size. Existing games resume their current location.

## Birthday memories at the desk

Birthday cards are triggered only on the configured player birthday (or setup-date fallback). A displayed card remains pending until explicitly closed with B, including after midnight, sleep, encounters and restart. The card is durably stored before presentation and marked delivered only on a successful close. Each year's player portrait/name and collected-monster species/growth portraits are frozen, including cold stable residents, without altering the monsters. The desk now offers Monster Dex and Birthday cards; past cards show their year and collected count, and reopen without triggering another delivery. Settings retains birthday-date editing but no arbitrary new-card button.

Cards use independently CRC-protected 544-byte records in the existing platform storage, keyed to game UUID/year, with readback verification and a persistent pending record. Existing year records never change as monsters grow, breed or leave. Failed storage writes do not dismiss the card or discard the game. Older acknowledged birthdays without stored cards are not reconstructed from today's roster. No portable State/profile/archive format or flash partition changes are required.

Final checks: full host suite (including 99 save-migration, 1364 archive-transaction, 1017 sidecar, 441 player-platform, 191 settings, 51 native-platform-NVS checks), native LVGL birthday/desk/history, Pip, speech balloons, home/stable, scenery, battle effects, notification, guardian and dialogue tests. Native firmware and shared browser WebAssembly build successfully as 0.1.47. The birthday suite exercises corruption, immutable retries, missing cold archive, write failure, UUID isolation and pending/dismissal across simulated restart; UI tests cover midnight/sleep/encounters and explicit B-only dismissal. Watch physical OTA installation remains an owner test.
