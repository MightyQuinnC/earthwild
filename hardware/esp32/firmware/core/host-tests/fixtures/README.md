# Version-1 spell migration fixture

`v1-spells-state.bin` is a 9,536-byte raw saved `State` generated using the
archived Earthwild 0.1.6 core and header, before the six-slot version-2 layout.
Its original CRC and `validateStateForLoad` were checked by that archived build.
The fixture has three retained family members, a four-spell Adult child, pending
growth ceremonies, a manual guardian battle with a submitted command, and valid
pre-cap HP/MP values. It tests exact version discrimination, graph validation,
spell provenance inference, lossless progress migration, and safe stat clamps.
No player data, credentials, or device identifiers are included.

SHA-256: `1e41522e4eeba9eaa551605a393f153774c177db024da21b1096a0307a163534`
