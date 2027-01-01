# Native mounted frames

The 21 approved RGBA masters contain 126 poses: 20 rideable species, boy/girl heroes and Baby/Young/Adult, with both existing Nythera forms. They are converted into one indivisible mounted frame per pose. Source PNGs are never rewritten by the exporter.

`index.json` records the approved master hashes, complete component-owned source bounds, explicit monster body width/baseline anchors and actual existing 96px stage bounds. Review these anchors when changing artwork. Nominal 512px cell seams identify poses; they must not crop hair, wings or tails that extend across a seam.

Run from the repository root:

```
python3 hardware/esp32/firmware/ui/tools/export_mounted.py
python3 hardware/esp32/firmware/tools/build_graphics_store.py --output hardware/esp32/firmware/build-sd-assets
python3 hardware/esp32/firmware/ui/tools/test_export_mounted.py
python3 hardware/esp32/firmware/ui/tools/test_sd_graphics.py mounted_assets_tests
```

For a reviewed single-species art revision, use `export_mounted.py --species 12` to replace only Jellyjester's six frames. The partial exporter verifies the other 120 existing files and preserves their bytes, modification times and roster ordering. It requires a complete existing manifest and refuses invalid species IDs.

The converter uses the existing standard-library PNG decoder and nearest-neighbor RGB565A8 conversion. It preserves original A8, rejects visible background/edge alpha, and refuses to crop a complete pose or shrink a monster to accommodate its rider. Invisible RGB under alpha 0 is harmless; it does not become a rendered background.

Each native canvas is 128×176. The original 96×96 monster origin is (16,80), with pivot (64,128). Monster width and baseline follow its existing stage frame; rider height does not determine scale. The extra headroom is required by tall Baby poses. Visible alpha bounds are supplied to the UI so the complete pair can fit inside the scene without changing the monster's pixel scale.

The 126 generated RGB565A8 files live in `ui/generated/mounted-pixels`, described by `mounted-manifest.json`. They total 8,515,584 bytes on SD. `build_graphics_store.py` appends IDs 609–734 after the unchanged 608 released entries and emits the SD lookup implementation. Firmware contains lookup metadata rather than all 126 bitmaps. Only active frames need decoded memory; three cached frames use 202,752 bytes. Cache trimming is legal only after all referencing LVGL objects are deleted.

`ui/mounted_assets.hpp` returns a complete image and its placement metadata. Invalid keys, missing blobs or allocation failures return null for the existing fallback. Card-free firmware returns null without embedding these assets. These neutral mounted frames do not replace existing monster mood expressions or change player saves.
