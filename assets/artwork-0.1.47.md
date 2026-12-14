# EarthWild 0.1.47 artwork

Created with the built-in `image_gen` tool; no API/CLI fallback. PNG masters are preserved. `hardware/esp32/firmware/ui/tools/export_scenery.py` deterministically crops/resamples them into flash-resident RGB565/A8 descriptors, without rewriting the masters.

## Final sources

- [Monster master's cottage](home/masters-cottage.png): special green-roofed home with a golden slime crest, warm windows, ivy and flower pots. Used in the hometown and adventure view.
- [Camp props](camp/campsite-props.png): transparent tent/equipment and fire/logs/lantern overlay. Drawn over the current land's backdrop. [Original campsite reference](camp/woodland-clearing.png) is retained, but its forest background is not forced onto other lands.
- [World atlas with real sky alpha](world/landscapes-atlas-alpha.png): meadow, forest, mountain, desert, shore, village, castle, cave and dungeon panels. The [original atlas](world/landscapes-atlas.png) is retained as the edit reference. Castle/cave/dungeon artwork does not add new explorable locations or map markers.

## Prompt set

Home: Create one production-ready original pixel-art building sprite for EarthWild, a cute high-detail monster-raising JRPG on a tiny watch screen. A special welcoming monster master's compact two-story storybook cottage, curved moss-green/teal tiled roof, honey-colored timber and pale stone, warm golden windows, centered arched door, golden slime crest, ivy, flower pots and chimney. Classic top-down JRPG three-quarter elevation, front door facing down. Crisp pixel clusters, dark colored outlines and luminous highlights matching cute creature sprites. Readable at 88×88; whole building centered on genuine transparency. No ground tile, background, characters, text or UI.

World: One aligned 3×3 pixel-art world-background spritesheet, reading order meadow, woodland, mountains, desert, shore, village, castle, cave, dungeon. Consistent camera, palette, pixel density and composition. Premium 16-bit JRPG pixel clusters and shading, with scenery mainly behind open lower ground for one large central monster and two companions. Open sky transparent for runtime sun/moon/night. No characters, text, UI or watermarks. Follow-up edit: remove only the painted checkerboard sky, replace with genuine alpha transparency and preserve scene contents. Exact cell crop bounds are recorded in the exporter to omit atlas divider lines.

Camp final edit: Convert the generated campsite scene into a reusable transparent GAME PROP OVERLAY for grassland, desert, mountain, shore or forest. Keep ONLY the existing canvas tent with poles/ropes/bedroll/backpack on the left and the small campfire with stones/logs and lantern post on the right. Preserve pixel-art appearance, scale and approximate full-canvas positions. Remove trees, foliage, flowers, unrelated rocks, ground, grass, sky and background to true alpha=0. Do not add a ground rectangle or scenery. Keep open lower space for monsters. No characters, text or UI.

## Runtime presentation

The sky, sun/moon, weather and night/corruption tint remain dynamic. Camp overlays share the current terrain; town-like tiles use open outskirts ground. Navigation maps retain their clean colored tiles and icons. The new home does not alter the bed, rug, pet bed, desk/Dex, kitchen, chest or stable service rules.
