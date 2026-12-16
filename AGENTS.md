# EarthWild project instructions

## Keep the strategy guide current

The owner requires the Chapter One PDF strategy guide to remain current when the game changes.

- Keep `docs/strategy-guide/EarthWild-Chapter-One-Strategy-Guide.pdf` at its stable path and link it from the main README.
- For changes to game rules, items, recipes, breeding, monsters, progression, story, controls, artwork or release version, review and update `docs/strategy-guide/build.py` alongside the game. Tables generated from code do not update the explanatory prose automatically; check that prose against the implementation.
- Separate playable content from future story plans. Keep spoiler warnings. Do not describe planned features as already playable.
- Before pushing a game update or publishing OTA, regenerate the PDF and its validation record, run `python3 docs/strategy-guide/check.py`, and render/inspect the affected pages. Inspect every page after pagination or layout changes. Follow the PDF skill when available.
- Commit the refreshed guide and source with the update. Preserve all current monsters and saves; producing the guide must never alter player data.
