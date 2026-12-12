# Earthwild breeding species art

Generated with the built-in imagegen tool for this project, using the existing
Grove atlas as a style reference. The original and background-cleanup PNGs are
retained unchanged alongside this file. Native crop rectangles, masks, bitmap
hashes, and lossless RLE metadata live in ui/generated/manifest.json and the
asset exporter. The18 original generated sprites represent six species at
Baby, Young, Adult stages. No Python edits were made to either image master;
the asset exporter performs deterministic texture conversion for the device.

Generation prompt: production transparent pixel-art atlas, three columns
(Baby/Young/Adult) and six rows. Match the original game's crisp dark outlines,
expressive eyes, warm shading and readable96px silhouettes. Row1 Lanternoodle:
mint jelly dragon with warm lantern core, winglets and curling tail. Row2
Cogglefin: goofy brass fish with counting-bead fins, spectacles and clockwork
scales. Row3 Hushmallow: dusky cloud sheep with bat wings and star fleece. Row4
Prismantler: lavender jelly fawn growing into a stained-glass-antlered stag.
Row5 Orbitoad: moon-round teal toad with floating pebble moons and a stone halo.
Row6 Aurorook: teal/white rook-like guardian with aurora feathers and glowing
crown, mature emerald-violet-gold celestial guardian. Full bodies, transparent
gutters, no text, labels, scenery, overlap, UI, or frames.

Cleanup prompt: remove all backdrop/haze/shadows outside actual silhouettes;
keep all18 creatures, colors, edges, layout, canvas, lanterns, wings and moons;
retain alpha in translucent bodies and alpha0 in empty gutters. This was a
separate built-in imagegen edit, saved without replacing the original.

## Wishmane secret unicorn (2026-12-11)

Mode: built-in imagegen generation, followed by one built-in imagegen edit for
complete framing. No CLI generation or manual raster editing was used. The
initial and final transparent PNG masters are retained in this directory.

- Initial: `wishmane-atlas-initial-v1.png`, SHA-256
  `6140bb5a18b77377a7a99df73cd36d9a8b5efeff4c8c0b30792ff7d814d3b9f1`.
- Final device source: `wishmane-atlas-v1.png`, SHA-256
  `118bc55ca9ef252d66904d9f74bfe12ea8f7f369883ad6ab21a195d1aa3823a0`.
- One horizontal row: Baby, Young, Adult. The deterministic device exporter
  isolates and converts each form to its native sprite.

Exact generation prompt:

> Use case: stylized-concept. Asset type: transparent monster growth sprite atlas for Earthwild, a cute standalone pocket-pet RPG with crisp high-definition 16-bit pixel art. Create ONE new original secret unicorn species named Wishmane in exactly THREE full-body growth forms arranged in a single horizontal row: Baby on the left, Young in the middle, Adult on the right. Each form belongs to the same creature and faces three-quarter toward the viewer. Genuine transparent background across the whole canvas. Baby: tiny round foal, stubby legs, one small golden horn bud, enormous shiny dark eyes, rose cheeks, cream-white coat, short mint and blush-pink mane, little leaf-shaped tail tip. Young: longer-legged playful pony, a single small spiral gold horn, flowing mint-and-rose mane, small golden star-shaped forehead marking. Adult: elegant but still adorable unicorn with exactly ONE long luminous spiral gold horn, pearly cream-white coat, graceful compact proportions, lush flowing mint-and-blush mane and tail, tiny gold star accents attached to the mane. Make the adult majestic and special, clearly distinct from a deer: no antlers and no wings. Style: chunky readable pixel clusters, dark brown outlines, warm cream highlights, soft pastel shading built from visible pixels, glossy expressive eyes, the cozy cute pixel-monster look of a polished SNES-era pet game. Three separate isolated silhouettes with generous transparent gutters; no overlaps, no floor shadows, no environment, no text, no labels, no borders, no detached particles or floating accessories. Each entire creature including horn, hooves and tail must fit comfortably inside its own equal-width cell with transparent space around it. Intended to be extracted and downsampled to 96x96 game sprites, so prioritize clear silhouettes and readable faces over fine detail. Landscape composition.

Exact framing-edit prompt (reference: initial master above):

> Edit this growth atlas only for spacing and complete framing. Keep the exact three Wishmane unicorn designs, their Baby/Young/Adult stages, pixel-art style, faces, cream/mint/pink/gold palette and silhouettes. Make a wide transparent sprite sheet with three equal-width cells in one row, Baby left, Young middle, Adult right. Shrink and reposition the creatures within their cells so that EVERY horn tip, hoof, mane and tail is fully visible with at least 40 pixels of transparent padding around every creature. In particular the adult horn tip and far right tail must not touch or be cut by the image edges. Preserve exactly one horn per unicorn and no wings. No background, shadows, text, labels, dividers or extra effects. Genuine alpha transparency. Do not change the character designs; change framing and whitespace only.
