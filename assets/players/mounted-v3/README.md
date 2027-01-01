# Mounted companions: approved source masters

Twenty rideable species, including both existing Nythera visual forms, provide 21 RGBA sheets and 126 complete mounted poses. Each sheet has nominal 512×512 cells: Baby, Young and Adult from left to right; boy above girl. The full sheet is 1536×1024.

The owner approved the visual previews. These source masters are for integration; this directory alone does not indicate that firmware or OTA has been released. `source-catalog.json` identifies the selected files and their exact checksums. Native exports must preserve the established monster body scale and baseline, rather than normalizing the entire rider-plus-monster alpha bounds.

The nominal grid locates poses; it is not a safe crop boundary. Several full sprites cross the nominal row or column divisions while remaining separate from neighboring sprites. Use connected components and explicit measured crop/isolation metadata, as in the existing asset exporter, to preserve all hair, tails, wings, horns and beads. Do not clip at 512-pixel cell boundaries.

All artwork was made with the built-in `image_gen` tool using current game growth-stage sprites and the existing boy/girl heroes as references. The exact prompts, references and revision history are in `provenance/`. All source PNGs are unchanged copies of selected outputs: no procedural repainting, background masking or alpha threshold edits.

Twenty original sheets already contain genuine transparency. Some image viewers display brown RGB values underneath alpha zero; normal RGBA compositing shows a clear backdrop. The selected Cogglefin direction-v3 preview was the exception: it contained actual brown fog in the alpha plane. One built-in background-extraction edit produced `14-cogglefin-direction-v4-alpha.png`, retaining the correct supported poses and directions: Baby/Young face right, Adult faces left. This alpha-only revision is the production source, not the foggy v3 preview.

These masters do not change player monsters, save schema, gameplay state, ancestry, settings or Wi-Fi. Integration validation and release documentation are maintained by the firmware build and release process.
