# EarthWild quick breeding guide

[Open the illustrated PDF](EarthWild-Quick-Breeding-Guide.pdf)

Thirteen printable US Letter pages cover 14 ordinary Chapter One pairings, ten Chapter Two cross-chapter pairings, Nythera's Link recipe, the qualified cross-route Asterune pairing and the pure-Dewdrop path to Silverdrop. Two location pages include every catchable species, time bands, guardian towns, breeding services and the new-world encounter zones. A skills appendix explains all four travel abilities, nine combat passives and 31 spells with MP costs, power, learning windows and effects. Three illustrated loadout pages list the natural spells, passives and travel abilities of all 60 species. This is a breeding and skills reference with spoilers, not the full gameplay guide.

Breed-only species use the game's actual grey Dex silhouettes, including when shown as parents. Catchable species use full-color adult portraits. Mossmellow, Bytebat, Turnipunk and the very rare wild Silverdrop remain full-color. Orrastra and Thaloryn are catchable bosses. The Chapter Two locations page includes labelled sprites for all 26 catchable species, including both guardians. Stars show species rarity, not a guarantee of perfect IVs.

All successful pairings need eligible, unrelated adult parents of opposite genders. The listed special formulas are not every possible pairing: other allowed Chapter One combinations can follow the first selected parent's family. Always check the in-game preview. Existing Silverdrops can also follow the legacy first-parent fallback; the ten-generation requirement describes transforming Dewdrop families into Silverdrop.

Read the [complete strategy guide](../strategy-guide/EarthWild-Chapter-One-Strategy-Guide.pdf) for compatibility, affection, inheritance, eggs, blessings, recruitment and town progression.

In the game, navigable menus and maps use a four-arrow footer; grey directions are unavailable. Left/right change pages or Showcase portraits, while up/down switch monsters in Monster Info or pan/scroll where supported. Swipes still work, physical B backs out, and the physical A/B and typing controls remain unchanged.

The original world's northern dunes occupy x=1–3, y=1–2. Dune is needed for each route's second ship component: the navigation lens at (2,1) or pump assembly at (3,2). Wickwyrm can be caught at the reachable warm meadow edge (5,4) before entering the desert. Collected and installed parts remain completed; older survey sites are retained with the same Dune requirement.

## Keep it current

Keep the PDF at its stable filename. The builder reads the current C++ catalog, exact recipe tables and rarity rules. Portraits were captured using the production SD/LVGL Dex helper with its real silhouette mode; original artwork and player data are never edited. The `profiles` manifest and provenance record identify source files, hashes and display modes. The independent rule audit exercised the compiled core and Link helpers, actual habitat/time pools and recruit-eligible boss actions.

To re-capture profiles, first prepare the SD generated assets and content-addressed blobs (`hardware/esp32/firmware/build-sd-assets`) using the native SD build, and LVGL 9.3 sources. Run `python3 docs/quick-start/capture.py` once to prepare its LVGL object cache. Then run:

```sh
python3 docs/breeding-guide/capture.py
```

Optional `--lvgl /path/to/lvgl` and `--assets /path/to/prepared-sd-assets` select equivalent prepared directories. Use the same LVGL sources when preparing the quick-start cache. The launcher compiles `capture.cpp`, which calls the real production `picture()` helper. Intermediate objects/framebuffers stay in ignored `.capture-cache/`. Pillow converts framebuffer channels to transparent PNGs without repainting or resampling artwork. This is an advanced documentation workflow; ordinary players only need the PDF.

Use the project's Python PDF environment or install `../quick-start/requirements.txt` in a virtual environment, then run from the repository root:

```sh
python3 docs/breeding-guide/build.py
python3 docs/breeding-guide/check.py
```

The builder renders all thirteen pages into `.preview/`. Visually inspect every page before committing. The checker rejects changed game sources, profiles, version, formulas, classification or PDF checksum. The builder also checks actual PDF image resources: the Chapter Two locations page must embed all 26 distinct catchable portraits, and the complete guide must draw all 60 species. Re-capture portraits after artwork changes; do not merely update hashes to silence the check. Keep breed-only silhouettes consistent with actual catchability rather than a player's personal Dex completion.

Guide creation does not install firmware, access a physical watch or open player saves.

Sandsting is a catchable two-star Chapter One desert scorpion, with all three growth stages, Dune travel, Shell / Venom Mist / Ravage, and Ironhide / Fierce. Toxic Walk is the current name of the toxic-ground travel ability.
