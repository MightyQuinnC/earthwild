# EarthWild 0.1.116 — town exit and readability repair (SD only)

B now follows the current entrance and dispatches LeaveTown after arriving, including from the monster district. The 0.1.115 final exit check still used the old coordinates. A new regression test reproduces the failure on 0.1.115 and verifies the real LeaveTown action, not just completion of walking, in all three towns and both districts.

Town floors retain their pixel textures with lower visual contrast. People, guardians, companions and the hero receive aligned two-pixel outlines using the existing decoded sprites. NPC names use a single readable font on a dark plate, entirely inside their tap areas. Day and night preserve full character contrast. There are no new sprite downloads or repeating effects.

Every district passage, Hearth gate and neighborhood return uses the same 76×80 stone-arch design. Passage targets have at least 12 logical pixels of clearance from other fixed actions; nine physical touch points per arch are tested, including edges and corners. Crowded residents and approaches have been moved with their walking routes. Passing companions cannot cover the arch's touch target.

Human towns retain the shop, inn, story/service building and noticeboard. Monster districts retain the arena and the community hall earned at fourteen goals. Extra decorative houses, duplicate human halls and the alternate building in an unseen ship plot are removed. Town styles, services, guardian encounters, repairs and hero-exclusive broken ships remain.

Existing save/monster formats, monsters, settings, inventory, lineage, completed goals and hero choice are preserved. The card-free 0.1.113 release remains unchanged. The strategy guide and one-page quick start are refreshed before publication. Physical watch installation is not claimed by the automated tests.
