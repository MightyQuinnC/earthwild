# Chapter Two original artwork

These project-bound masters are generated with the built-in `image_gen` tool.
Exact prompts, reference paths, output receipts and selection records are in
`provenance/` and `source-request-index.json`. A master is not a firmware release;
the release process validates native exports, gameplay, saves and hardware.

The monster roster is 37 new species, IDs 22–58: eighteen sky species, eighteen
undersea species and shared five-star Asterune. Every species has Baby, Young
and Adult forms and five face-art moods: Happy, Not Happy, Sad, Angry, Sleeping.
The first five atlas rows contain these moods; columns are growth stages.
Crumbit, Hitchkin, Orbitusk, Velvetray, Moorf, Ribbonray, Thermutt and Keelback
have two additional rows: boy and girl mounted poses. This provides555 ordinary
growth/mood images and 48 complete rider/monster images.

The approved boy/girl outfits and warm detailed pixel clusters are retained.
Expressions belong to the actual faces, without floating mood emoji or KO X
overlays. Mounted pairs are generated as coherent figures with supported seats,
near/far leg overlap and one pixel scale. Native conversion never fits an entire
mounted pair back into a 96px monster square.

Opaque environment masters have two rows: adventure background above the
matching town ground. `environments/1-0.png` through`1-4.png` are the sky regions;
`2-0.png` through `2-4.png` are the undersea regions. Backgrounds leave room for
separate, large interactive buildings and residents. Facility columns are
landing home, Magic Stable, breeder/nursery and egg shrine; sky above sea. Ship
repair columns show the three completed repair quests, not the pre-quest wreck.
The old broken ship remains visible until the first repair is completed.

`npcs/locals.png` is a 2×4 row-major atlas: Vexa, Jun Vale, Oda, Sella, Pella,
Ma Tavi, Rusk Fenn and Reed. Reed remains a Chapter One coastal contact; local
monster characters use their species art rather than adding hidden species.

The exporter is `hardware/esp32/firmware/ui/tools/export_chapter_two.py`. It samples
source RGBA pixels using the established nearest-neighbor RGB565/A8 conversion,
isolates complete components across nominal seams and adds native transparent
padding. No PNG is procedurally painted, masked, recolored or rewritten. Four
initial masters needed built-in alpha-only repairs; the originals remain here
with versioned selected replacements. Some viewers show invisible colored RGB
under alpha zero: alpha and normal compositing, not that preview, determine
whether an asset is actually transparent.

Native entries append after released SD ID 734. The 645-entry catalog is const
flash metadata; 64 bounded lazy cache slots are allocated in PSRAM, using the
existing shared physical bitmap budget. The lookup returns a clean null result
for invalid inputs, missing/corrupt files, exhausted cache or allocation failure.
Cache eviction is allowed only after the old referencing LVGL objects are gone.

Run native format/integrity/cache checks with:

```
python3 hardware/esp32/firmware/ui/tools/export_chapter_two.py
python3 hardware/esp32/firmware/ui/tools/test_export_chapter_two.py
```

No artwork exporter opens, migrates, resets or writes player saves, settings,
Wi-Fi credentials or ancestry data.

The final native catalog contains 555 growth/mood frames, 48 mounted frames,
20 environment panels, 14 facility/ship frames and eight residents. Its raw
bitmap data totals 23,833,600 bytes on SD. The combined old/new SD store has
1,379 entries and 42,935,820 bitmap bytes. Released IDs 1–734 are unchanged;
the physical decoded-bitmap budget remains 2,801,664 bytes regardless of the
larger on-card catalog.

Native integrity, complete lookup, 40-monster birthday-cache pressure,
64-slot exhaustion, failed/missing reads and recovery tests pass. All 37
Adult Happy frames, all 48 mounted frames and all 42 scene/prop/resident frames
were visually reviewed after native RGB565/A8 conversion. Hardware and gameplay
validation are separate release gates; these art checks do not claim a hardware
test.
