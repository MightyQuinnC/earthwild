# EarthWild SD 0.1.144

Companion sprites stay in a fixed pose during normal exploration, walking and sleep. Only a direct tap permits a brief reaction (700 ms), then the sprite returns to its resting pose. Automatic care, voice and discovery reactions may still change facial artwork without moving the companion. Explicit featured-monster selection, battles, Bond Time and story animations retain their purposeful motion.

The idle transform loop is skipped after the final neutral pose has been applied. Touch input still takes priority over rendering: held gestures and queued input prevent cosmetic transform updates.

No game, monster, ancestry, profile or partition formats changed. The existing 1,381-entry SD artwork pack is unchanged. The card-free release remains 0.1.113. No player saves were opened, reset or edited.

Validation: native and actual-SD touch-priority tests; 10 minutes of stationary idle samples for three slots; automatic walking/reaction remains still; a real pointer tap reacts and returns to rest; 32 actual-artwork scenes covering 617,161 visible pixels with zero missed, wrong or contour targets; battle entry and finite Bond Time completion; production ESP32 firmware and WebAssembly builds. All three guides were rebuilt, checked and visually reviewed (1/33/13 pages). First-install packaging checks passed.

These are automated tests and rendered guide checks. This release was not physically installed or tested on a watch during publication. Existing players should use Settings → Updates. The first-install ZIP is for new watches only.

[Live signed-download verification](../docs/audits/0.1.144-verification.json).
