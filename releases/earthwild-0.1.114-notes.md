# EarthWild 0.1.114 — SD towns built together

SD track only. The public card-free 0.1.113 firmware, default manifest, alias and release details are unchanged.

- Lanternford festival buildings and cobblestones; Copperbell mountain workshops and flagstones; Mossmarket coastal nursery, paving and dock edges. Existing services, NPCs, districts, arenas, shrine and world coordinates remain available.
- Tapping a hero’s broken wreck flashes it, walks over, then opens inspection. Boys see only Copperbell’s spaceship; girls see only Mossmarket’s submarine. Other-hero journeys are NPC rumors. Ship construction and travel start in a future Chapter Two release.
- Hearth’s north/east/west passages open from Lanternford/Copperbell/Mossmarket lantern progress. Residents and cottages occupy separate neighborhoods. B walks to the return gate automatically.
- Daily town-goal totals drive visible repair stages at 1, 7 and 14 completions. Mixed human/monster workers, debris clearance, patched buildings and a new community hall make the changes visible. Counts continue beyond these first milestones. No weekly timer or new save field.
- All nineteen new art frames are stored on SD. Lazy town-image metadata and decoded pixels use PSRAM; the mutable internal metadata pointer is four bytes in the linked ESP32 image.
- No save ABI, monster, ancestry, inventory, hero-choice or Wi-Fi reset. State remains 13,888 bytes. Existing lantern and daily-goal progress applies immediately.

Validation: native SD build and signed package; full host/save migration suite; real 410x502 pointer routes, hero visibility, all eight lantern combinations, shop/inn/board and goal milestones; 76 panels/628 actions layout audit; all 718 embedded-vs-SD image pixel hashes; interrupted artwork provisioning and recovery; 18-page strategy guide and one-page Letter quick start regenerated and visually inspected.

No physical 0.1.114 watch installation has yet been confirmed; the published OTA is ready for owner testing.
