# EarthWild 0.1.115 — winding towns (SD only)

Lanternford's cobbled creek lanes, Copperbell's angular workshop courts, and Mossmarket's curved coastal streets replace the old cross layout. Monster quarters have root dens, copper domes and shell/reed homes. Streets, collisions and interaction approaches use one shared geometry source.

Existing daily town goals drive physical repair: damaged buildings at zero, cleanup/scaffolding at one, restored roofs and walls at seven, gardens and community halls at fourteen. Human and monster workers share the building sites. Counts remain open-ended. Ships remain broken for future Chapter Two: only the boy sees Copperbell's spaceship and only the girl sees Mossmarket's submarine.

Touch a building or person to react, walk over and interact. B walks out through the district passage and town entrance. Hearth's lantern-gated neighborhoods remain available. No save format, monster, inventory, hero selection or progression changes. The card-free 0.1.113 downloads are unchanged.

Validation: native ESP32-S3 SD build; full host and existing watch UI suites; all pairs of walkable street nodes (maximum 33 steps, within the 49-step path buffer); actual 410×502 pointer tests for every building/NPC/hall at 0/1/7/14 goals in all six districts; all eight Hearth lantern combinations; byte-exact saved payload checks; 770 matching built-in/SD image records; blank-card provisioning and corrupt/missing-asset recovery. Town metadata and the 58 KB street buffer live in PSRAM, with only their pointers in internal RAM. No physical watch installation is claimed for this release.

Strategy guide and one-page quick start regenerated with current game screenshots before publication.
