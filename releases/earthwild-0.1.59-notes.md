# EarthWild 0.1.59 — Naming input and grounded Pip scene

The mandatory opening now defers screen reconstruction until the touch pointer is released, matching the normal gameplay guard. Redrawing the naming screen retains its current keyboard mode and text cursor as well as the typed name. This repairs a reproduced refresh regression that discarded Caps and cursor placement and could replace a keyboard beneath a held finger. Both initial naming and later renaming use the same preserved input state.

Pip's opening uses Hearth's actual town scene, paths, stable, home and grounded character positions instead of placing actors over the adventure cottage panorama. The camera focuses on the stable path. Town labels do not escape the cinematic viewport and overlap dialogue or choices. The two-response dialogue and free room exploration remain unchanged.

Validation: native LVGL pointer press/held refresh/release, typed letter, Caps and cursor retention; both opening branches and sexes; free exploration and exit; Wi-Fi keyboard and full setup regressions; watch206 and shared WebAssembly builds; watch-sized narrative frame inspection. Save layouts, profiles, monsters and progression are unchanged. Real watch touch confirmation is still required after OTA installation; no watch was flashed or reset during development.
