# EarthWild 0.1.45 — the featured companion gets the pet bed

Includes all 0.1.44 companion naming, sleep, town feedback, recovery-item, Link visibility, battle-effect and OTA improvements. At home, the currently featured monster sleeps in the pet bed; the remaining one or two companions settle on the rug. The human rests in the human bed. The choice follows the saved featured-party slot, rather than assuming roster position zero. Entry animations land at the same coordinates as subsequent redraws.

No game/profile/archive format, partition layout or save reset. A three-monster native LVGL regression selects the middle party member as featured, lets settling animations finish, and checks that it gets the pet bed while the other two get separate rug positions; State validation remains intact. Firmware and signed-package checks also passed. Physical owner installation and interaction testing remain pending.

0.1.44 was published just before this clarification. Its versioned binary is retained unchanged; the manifest advances to 0.1.45 so existing/cached OTA offers remain valid. Users can update directly from 0.1.43 to 0.1.45.
