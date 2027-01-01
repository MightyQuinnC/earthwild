# EarthWild project instructions

## Keep the illustrated breeding guide current

- Keep `docs/breeding-guide/EarthWild-Quick-Breeding-Guide.pdf` linked from the main README at its stable path.
- When recipes, catchability, rarity, breeding eligibility, skill definitions/natural loadouts, map locations, encounter habitats/times or monster artwork changes, review its builder and re-capture affected portraits with the actual game Dex renderer. Breed-only species use grey silhouettes; catchable species use full-color portraits, including guardians and Silverdrop. Do not use a player's save to prepare the guide.
- Regenerate with `python3 docs/breeding-guide/build.py`, run `python3 docs/breeding-guide/check.py`, render and inspect all pages, then commit the PDF, sources, portraits and validation record with the game update. See its README for the capture and PDF workflow.
- Location pages must show labelled portraits for every catchable monster. Validate actual embedded PDF images and drawn species coverage, not just available PNGs or monster names in extracted text.

## Keep the strategy guide current

The owner requires the Chapter One PDF strategy guide to remain current when the game changes.

- Keep `docs/strategy-guide/EarthWild-Chapter-One-Strategy-Guide.pdf` at its stable path and link it from the main README.
- For changes to game rules, items, recipes, breeding, monsters, progression, story, controls, artwork or release version, review and update `docs/strategy-guide/build.py` alongside the game. Tables generated from code do not update the explanatory prose automatically; check that prose against the implementation.
- Separate playable content from future story plans. Keep spoiler warnings. Do not describe planned features as already playable.
- Before pushing a game update or publishing OTA, regenerate the PDF and its validation record, run `python3 docs/strategy-guide/check.py`, and render/inspect the affected pages. Inspect every page after pagination or layout changes. Follow the PDF skill when available.
- Commit the refreshed guide and source with the update. Preserve all current monsters and saves; producing the guide must never alter player data.

## Keep the one-page quick start current

The owner requires the printable quick start to stay current with future game changes too.

- Keep `docs/quick-start/EarthWild-Chapter-One-Quick-Start.pdf` at this stable path and linked from the main README. It must remain exactly one US Letter page (8.5 x 11 inches) with real current-game screenshots.
- Review the manually written controls, setup, walking, care, charging and side-button instructions whenever the game or release version changes. Derive the version from the firmware; never leave an old label.
- The adventure touch footer is Clock, Tent, World Map and Showcase. Pages with swipe, paging, scrolling or map navigation use a contextual four-arrow footer instead, with unavailable directions visibly disabled; physical B returns/back. Keep the top toolbar and full-size typing keyboards. Right-edge A/B tabs are non-tappable hints for the physical side keys; do not reintroduce on-screen A/B keys. Showcase cycles the party without changing care or battle order; accessories remain disabled until explicitly requested.
- Keep the owner's editorial choices: no explanation of automatic turn-right behavior; include charging before a long walk/outing; clearly label side A/TALK (BOOT): tap A, hold two seconds then speak after the beep, release to stop; side B/PWR: tap Back while awake or wake a dark screen, hold to power down. Distinguish normal tap wake from overnight deep sleep requiring PWR.
- Before pushing game updates or publishing OTA, refresh screenshots with `python3 docs/quick-start/capture.py`, rebuild with `python3 docs/quick-start/build.py`, and run `python3 docs/quick-start/check.py`. See its README for dependencies and LVGL options. The checker rejects stale game sources, screenshots, version and PDF checksums; it does not replace prose review.
- Render and visually inspect the complete single page before committing. Commit the PDF, sources, screenshots and validation records alongside game changes. Use only synthetic screenshot fixtures; never open, reset or change player saves to make the guide.
