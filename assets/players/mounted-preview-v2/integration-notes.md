# Custom mounted sprite integration notes

These are art-direction previews, not a game update. OTA and source version 0.1.133 remain unchanged.

- Use one coherent mounted frame selected by species, Baby/Young/Adult growth stage and player avatar. Nythera also needs its existing male/female artwork form. Numeric levels within a growth stage do not change the monster body.
- Preserve living companion expressions: Happy, Not happy, Sad and Angry. Sleeping or knocked-out companions use their existing unmounted presentation because they cannot carry the hero. A neutral preview must not replace reactions with one permanently happy face.
- Keep the monster's established body scale, identity and baseline. Use explicit mount-origin/pivot metadata; do not normalize every composite by total alpha bounds or shrink the monster to fit the rider.
- Preview format:96x128 RGB565A8 (36,864 bytes), using the existing monster pixel scale. Base contract: mount originY32 / pivot(48,80). This generated Cogglefin needs originY28 / pivot(48,76) to align its body baseline with the original without retouching the art.
- The whole visible mounted pair should route taps to its monster, including the hero above the old hit box. Preserve featured battle lead, team order and saved IDs. Artwork lookup does not need a gameplay-state migration.
- Animate complete frames or synchronized layers as one unit; preload before display and use a clean cached fallback for missing art. Append SD entries without changing released IDs or touching saves, Wi-Fi or ancestry.
- Before release, refresh the guides and real-game screenshots, and check avatar/growth/form variants, moods, foreground/rear scale, hit bounds, missing-card/memory cases and motion attachment.
