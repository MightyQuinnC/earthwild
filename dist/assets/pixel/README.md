# Hearthwild v5 pixel art

These are the detailed raster masters used by the browser game and bundled
iPhone project. All nine PNGs were made with the **built-in image_gen tool**,
not the fallback CLI. The selected generated PNGs are saved unchanged; the
renderer selects frames without rewriting the image pixels. Monster, town,
and care sheets retain their transparent backgrounds. The room and terrain
backgrounds are opaque.

The art uses visible pixel clusters, charcoal outlines, warm cream and amber,
and moss, mint, and teal accents. The handheld interface keeps one game scene
visible with five touch menus and bounded overlays. Its borders, local fonts,
and pixel rendering live in [handheld.css](../../handheld.css).

## Saved PNGs and provenance

Paths are relative to this `dist/assets/pixel/` directory. The linked JSON files
contain the exact final prompts, generated source paths, dimensions, and hashes;
the world/town record also preserves its built-in layout-edit prompt.

| Saved PNG | Dimensions | Contents | Exact prompts and provenance |
| --- | --- | --- | --- |
| [slime-atlas.png](slime-atlas.png) | 1086 × 1448 | Dewdrop: three growth columns and four pose rows. | [pet-generation.json](pet-generation.json) |
| [pet-room.png](pet-room.png) | 1086 × 1448 | Warm, plant-filled pet room and wooden floor. | [pet-generation.json](pet-generation.json) |
| [monsters-grove.png](monsters-grove.png) | 1254 × 1254 | Spriggle, Mossmellow, and Bellibloom; three growth stages each. | [monster-generation.json](monster-generation.json) |
| [monsters-ember.png](monsters-ember.png) | 1254 × 1254 | Bramblebuck, Wickwyrm, and Coalcoat; three growth stages each. | [monster-generation.json](monster-generation.json) |
| [monsters-gear.png](monsters-gear.png) | 1254 × 1254 | Kilnram, Abacrab, and Bytebat; three growth stages each. | [monster-generation.json](monster-generation.json) |
| [monsters-odd.png](monsters-odd.png) | 1254 × 1254 | Socktopus, Turnipunk, and Jellyjester; three growth stages each. | [monster-generation.json](monster-generation.json) |
| [terrain-atlas.png](terrain-atlas.png) | 2048 × 768 | Eight terrain/fog columns and three restoration rows. | [world-town-generation.json](world-town-generation.json) |
| [town-atlas.png](town-atlas.png) | 1254 × 1254 | Sixteen building, landmark, hero, and villager frames. | [world-town-generation.json](world-town-generation.json) |
| [care-atlas.png](care-atlas.png) | 1448 × 1086 | Twelve egg, food, toy, care, and supply frames. | [care-generation.json](care-generation.json) |

## Growth and frame selection

Dewdrop's columns are **Baby, Young, Adult**. Its pose rows provide idle,
blink/happy, jiggle, and sleepy expressions. The twelve other species each have
Baby, Young, and Adult artwork, giving 36 additional monster frames. Atlas
packing names do not replace the species' gameplay families.

Use [pixel-frames.mjs](../../pixel-frames.mjs) for the other monsters' explicit
source rectangles. Their visual arrangement is three species by three stages,
but equal-third crops would cut some antlers, hats, or wings. The saved metadata
includes modest transparent padding and preserves each frame's aspect ratio.
[pixel-art.mjs](../../pixel-art.mjs) maps species, stages, poses, and tile/item
slots to the selected raster frame.

Terrain rows progress from dark and worn through partial recovery to lush,
relit scenery. The town sheet has a physical 4 × 4 layout; the renderer maps its
sixteen frames to the building and character slots. The care sheet is 4 × 3:

| Row | Column 1 | Column 2 | Column 3 | Column 4 |
| --- | --- | --- | --- | --- |
| 1 | Closed egg | Cracked egg | Trail meal | Sunberry |
| 2 | Hearty stew | Toy ball | Cloud soap | Growth treat |
| 3 | Training charm | Zoom Feather | Gold | Emberseed |

Art and animation do not change care, growth, battles, inventory, or walking
rules. Tapping still jiggles the pet and uses the saved, bounded secret-find
rule; deliberate care stays in its own menu. Reduced-motion settings stop
nonessential movement and expression cycling.

## Future hardware use

These large PNGs are browser/native-iPhone source art, not ESP32-ready textures.
The [hardware plan](../../../hardware/README.md) and
[ESP32 architecture draft](../../../hardware/esp32/ARCHITECTURE.md) describe a
future native renderer and a build-time asset conversion pipeline. ESP32
firmware, onboard step collection, and nearby-device BLE features are planned
and have not been implemented or tested on physical Hearthwild hardware.
