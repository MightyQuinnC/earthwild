# Potion gameplay requirements

Status: approved design, implementation pending. Do not ship as functional until shared core, native UI, browser build and save migration tests pass.

## Items

- Speed Potion (2 stars): double travel distance for 1,200 actual walking steps; no extra pedometer credit, gold or material rewards.
- Lure Potion (2 stars): 1.5x wild encounter frequency for 1,200 actual walking steps; no extra walking rewards. Respect encounter locks and do not increase merchant/cache frequency.
- Repel Potion (3 stars): for 1,200 actual walking steps, exclude 1-star species from random wild attacks. If no naturally eligible species of at least 2 stars exists locally, suppress the wild encounter. Do not unlock breeder-exclusive, guardian or secret species.
- Love Potion (4 stars, extremely rare): select one male and one female, confirm, then increase pair affection by 50 points, capped at 100. Enforce existing adult, unrelated, awake, available partner and archive validation rules. Consume only on successful application. Does not trigger breeding or override lifetime pair restrictions.

## UI

List owned potions in the scrolling item bag with quantity and icon. Select Use or Delete; delete requires quantity and confirmation. Love Potion opens male selection, then eligible female selection, then confirmation. Cancel never consumes an item. Display active walking effects as compact transparent text/icon overlays with remaining actual steps. Wing opens the world map and spends one only upon confirmed successful travel.

## Implementation and migration

The current State3 save payload has fixed-size inventory and no potion counters or effect timers. Add explicit versioned persistent fields with a backward-compatible State3 migration, including journal, browser archive, paired sidecar and native recovery paths. Preserve all existing monster data, family archive roots, inventory and player profile. Do not repurpose unrelated flags or padding. Validate quantities and timers, persist effects across restart, and apply step-based duration consistently across batched steps and save boundaries. Define acquisition rates and stacking policy before release; do not silently substitute courtship gifts for love potions.

## Acceptance tests

- Old saves migrate without losing progress or archive references; failed writes leave committed state unchanged.
- Potion counts decrease only on successful use; invalid targets and cancel do not spend items.
- Speed changes travel only, Lure increases encounter frequency by 1.5x, Repel never selects a 1-star wild attacker, and all step effects expire at their exact limits.
- Love Potion only accepts eligible opposite-sex pairs, respects relatedness and partners, caps affection at 100, and does not breed automatically.
- Browser and ESP32 share identical rules; verify restart persistence, no fabricated steps, and no reward inflation.
