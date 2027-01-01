# EarthWild SD 0.1.143

- Chapter Two has separate boy/space and girl/undersea covers. The original cover stays before the voyage. Successful travel reveals the matching cover; startup follows the current region, and returning to Chapter One restores the original. Missing artwork shows a readable chapter title and refreshes when repair finishes. Tap to continue and the normal sleep timeout remain intact.
- The location pin is centered on its tile in both the world map and Lark's picker, at every zoom level. It remains decorative and cannot intercept tile taps.
- Every existing shop has a Sell items option, including wandering suppliers. Only owned supplies appear. Quantity, owned count, unit price, current gold and total proceeds are visible before confirmation. Permanent Story items, Link, ship parts and monsters have no resale ID. Invalid quantities, unavailable shops, insufficient stock and gold overflow are rejected without changing either inventory or currency.

Sales use the same durable game/profile candidate transaction as purchases, including readback and interrupted-save recovery. No game, monster, ancestry, profile or partition format changes. No resets or edits to player saves were performed.

Two native 368x448 covers add 659,456 bytes to SD. Artwork IDs1–1379 remain byte-identical; IDs1380–1381 are appended. Only one cover is displayed at a time, with decoded memory released after leaving it; the existing2.8MB shared bitmap ceiling stays fixed. The card-free release remains0.1.113.

Qualification: native and actual-SD cover/reveal/cache tests, shop pointer/quantity/confirmation/duplicate-submit tests, centered-pin checks at four zoom levels in both maps, all30 resale supply IDs and rejection/overflow tests, immutable-art-index tests, both Chapter Two routes, 60,562 randomized progression/archive/recovery checks, 84-panel geometry audit (868 actions, zero issues), ESP32 production and WebAssembly builds. All three guides were rebuilt, checked and visually reviewed (1/33/13 pages). Production diagnostics are off and UI initialization remains144bytes.

These are automated tests and rendered-layout checks. This release has not been physically installed or touch-tested on a watch during publication. Existing watches update through Settings / Updates; the first-install ZIP is for new watches only.

[Verified live signed firmware and artwork indexes](../docs/audits/0.1.143-verification.json).
