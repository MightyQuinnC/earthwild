# Chapter One strategy guide

[Open or download the PDF](EarthWild-Chapter-One-Strategy-Guide.pdf)

For a compact illustrated reference, use the [Quick Breeding Guide](../breeding-guide/EarthWild-Quick-Breeding-Guide.pdf): breed-only portraits are grey and catchable monsters stay full-color.

This illustrated guide keeps the full Chapter One reference and adds the Chapter Two expansion appendix: both routes, three ship-repair quests, separate worlds and bases, Magic Stable services, all 60 species and their natural spell/passive plans, ten rare cross-chapter recipes and the qualified cross-route five-star SSR. It contains story and breeding spoilers.

Navigable menus and maps replace the normal adventure footer with four arrows. Left/right change pages or cycle Showcase portraits; up/down change the selected monster in Info, or pan/scroll where shown. Showcase has only horizontal controls. Grey arrows are unavailable, and gestures remain supported. Physical B backs out; the top toolbar and typing keyboard keep their controls.

The restored northern desert requires Dune; the ship-preparation tables identify the navigation lens at (2,1) and pump assembly at (3,2). Catch Wickwyrm on the reachable warm edge at (5,4) first. The main map and Lark's destination map use large squares and show discovered locations in the current world. Refresh their screenshots after map changes rather than carrying forward an earlier UI capture.

The owner requires this PDF to be updated with future game changes. The project instructions in `../../AGENTS.md` make guide maintenance part of the game release workflow.

## Update the guide

Use Python 3.9 or later. Install the packages in `requirements.txt` in a virtual environment, then run from the repository root:

```sh
python3 docs/strategy-guide/build.py
python3 docs/strategy-guide/check.py
```

Run those commands from the repository root, or use absolute script paths. The builder locates the repository relative to itself and writes the PDF and validation JSON into this directory. It derives the current release version and source revision from the repository. Species, spells and special breeding combinations come from the C++ catalog; review the manually written story, item, cooking, balance and control explanations after relevant changes.

The checker uses only Python's standard library. It verifies the recorded source fingerprints, release version and PDF checksum, and rejects a stale or altered guide. Mounted source art, selection metadata, native generated assets and the mounted converter are included, so artwork-only updates also require review. It does not prove the prose is accurate; that requires review.

Render the result with `pdftoppm -png EarthWild-Chapter-One-Strategy-Guide.pdf /tmp/earthwild-guide` and inspect the pages before committing. Keep this filename so existing GitHub links continue to work. The validation JSON is a freshness record, not a player-save backup.

Sandsting is a catchable two-star Chapter One desert scorpion, with all three growth stages, Dune travel, Shell / Venom Mist / Ravage, and Ironhide / Fierce. Toxic Walk is the current name of the toxic-ground travel ability.
