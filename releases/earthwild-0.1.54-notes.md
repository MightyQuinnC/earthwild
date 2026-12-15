# EarthWild 0.1.54 — Correct installed OTA build identity

0.1.53 displayed and embedded version 0.1.53, but mistakenly retained installed OTA build 52. Its signed feed correctly advertised build 53, so the checker offered the same firmware again. 0.1.54 reports installed build 54 and is published as a new immutable release rather than replacing the existing 0.1.53 download.

Native build and signed packaging now reject mismatches between the project version, installed OTA build, browser version and requested manifest version/build. Regression tests explicitly reject the shipped 0.1.53/build52 mismatch, stale browser labels and mislabeled package arguments.

No gameplay, save schema, partition, monster, Wi-Fi, profile or family changes. All 0.1.53 camp/Zoom fixes are retained. Hardware confirmation of the owner's OTA install remains pending.
