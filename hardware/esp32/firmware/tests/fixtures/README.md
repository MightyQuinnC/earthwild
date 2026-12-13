# Frozen save fixture

`state-v1-earthwild-0.1.6.bin` is a synthetic, non-user game created and validated by the unmodified version-1 `core/hearthwild.cpp` and `core/hearthwild.hpp` extracted from `output/hearthwild/Earthwild-0.1.6-source.zip`. It is a raw State payload, not an NVS image or journal envelope. The tests create actual journal envelopes with `SaveJournal`.

The fixture is 9,536 bytes. SHA-256: `606aad6bbd24568f530be591d3cecddb36270a3622040e94656f80f092b7ef9f`.

Source ZIP SHA-256: `c1550041e096fb0d37183b48447e3be1926a36bc807563a1ba02f19b045ea29c`.

The generator used the released engine's `createGame(0x12345678, 20000 * 1440 + 12 * 60 + 17)`, camped, and credited 12,345 steps. It then populated two unrelated companions (Adult Dewdrop “Mochi” and Young Wickwyrm “Cinder”), four selected spells each, learned and pending spells, affection, town and quest progress, one journal report, and an unacknowledged adopted companion. It set the elapsed checkpoint to 1,823 seconds and RTC checkpoint to wall-minute plus 23 seconds. An Arena battle was started with the released actions, and only the first of the two companions' commands was selected. The released `sealState` and `validateState` authenticated the final payload before writing it.

Keep this fixture frozen. Regenerating it through the current engine would no longer independently test the released version-1 byte layout. It contains no credentials, personal data, or actual player save.

`save_migration_tests.cpp` exercises the real portable converter and journal with separate in-memory legacy/current banks. Production NVS marker durability and the boot bank-selection policy require separate integration checks; this test does not simulate ESP-IDF NVS.

## Frozen format-2 family fixture

`state-v2-earthwild-0.1.7.bin` is a synthetic 10,568-byte format-2 payload made
with the unmodified released 0.1.7 core/header/legacy importer extracted from
`Earthwild-0.1.7-source.zip` (SHA-256
`3e3756c258f9b459198eb4430e0152979b7a04c863dcc838f9eaad487eab8159`).
The producer imported that release's authenticated `v1-spells-state.bin`, set
the first pet to HP1/MP4, and sealed/validated it with the released engine.
It retains three family members, paired parents and their child, legacy spell
provenance, pending ceremonies, and an in-progress battle. No actual player
data is included. Its SHA-256 is
`4f6e209240b902f9f0e37b7a1caa47c9f474acc31669ca47b1eef4d8906a3f79`.

The independent producer and released sources are retained in
`output/hearthwild/lineage-v2-fixture-producer` in the parent workspace.
Do not regenerate this fixture with the current engine. `core/legacy_v2.hpp`
freezes the released byte layout separately from the evolving current format.

`state-v3-earthwild-0.1.18.bin` was produced with the original 0.1.18 core at c89bc9c. It has three owned companions, 345 gold, 12,345 steps and a partially submitted team battle, and tests byte-exact loading plus safe adoption of the one-on-one rules. No real player save was used.
