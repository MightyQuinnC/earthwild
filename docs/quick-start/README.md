# One-page EarthWild quick start

[Open or download the printable PDF](EarthWild-Chapter-One-Quick-Start.pdf)

Exactly one US Letter page (8.5 x 11 inches), with Adventure, World Map and Monster Info screenshots; eight screen controls, swipes/taps, side buttons, first steps, care and a charging reminder for the Chapters One + Two SD edition. Print at 100% scale. The full [strategy guide](../strategy-guide/EarthWild-Chapter-One-Strategy-Guide.pdf) is separate and includes spoilers.

## Keep it current

The owner requires updates alongside future game changes; `../../AGENTS.md` makes this part of every game/OTA release. Review the prose against the actual controls and rules. Keep it short, preserve the charging and side-button reminders, and omit automatic turn-right details.

Install Python dependencies from `requirements.txt` in a virtual environment. Screenshot generation also needs clang/clang++ and the firmware's pinned LVGL 9.3 sources (normally installed by the firmware bootstrap).

From the repository root:

```sh
python3 docs/quick-start/capture.py
python3 docs/quick-start/build.py
python3 docs/quick-start/check.py
```

If LVGL is elsewhere, pass `--lvgl /path/to/lvgl` to `capture.py`. The helper compiles the actual shared LVGL game into an ignored `.capture-cache`, then renders synthetic fixtures. It never loads player files or accesses a watch. The three PNGs and their source fingerprint record belong in Git.

The builder derives the release version from the firmware, validates the screenshot source record, rebuilds the PDF, checks that it has one 612 x 792-point page, renders `.capture-cache/EarthWild-Quick-Start-preview.png`, and writes a validation record. Inspect that complete rendered page before committing; ensure nothing overlaps or clips. Commit the PDF, build/capture source, screenshots and validation JSON together. Keep the PDF filename stable for GitHub links.

`check.py` requires only Python's standard library. It rejects stale game sources, mounted source art/lookup metadata, screenshot hashes, version, build inputs and PDF checksum. It cannot verify prose or visual quality; those still require human/agent review. No scheduled task or automatic game deployment is created by this workflow.
