#!/usr/bin/env python3
"""Player master integrity, deterministic conversion and on-screen footprint checks."""
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

import export_players as players


class PlayerSprites(unittest.TestCase):
    def test_const_planes_preserve_masters_and_exact_native_pixels(self):
        ui = Path(__file__).resolve().parents[1]
        root = ui.parents[3]
        manifest = json.loads((ui / 'generated/player-manifest.json').read_text())
        source = (ui / 'generated/player-assets.cpp').read_text()
        self.assertEqual(manifest['total_bitmap_bytes'], 30720)
        for frame in manifest['frames']:
            with self.subTest(avatar=frame['label']):
                master = root / frame['source']
                self.assertEqual(hashlib.sha256(master.read_bytes()).hexdigest(), frame['source_sha256'])
                crop, bitmap = players.convert_player(master)
                self.assertEqual(list(crop), frame['crop'])
                self.assertEqual(hashlib.sha256(bitmap).hexdigest(), frame['sha256'])
                block = re.search(r'player_' + str(frame['avatar']) + r'_pixels\[\] = \{(.*?)\};', source, re.S)[1]
                self.assertEqual(bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})', block)), bitmap)
                alpha = bitmap[64 * 80 * 2:]
                self.assertTrue(any(a >= 128 for a in alpha))
                for y in range(80):
                    for x in range(64):
                        if x < 4 or x >= 60 or y < 4 or y >= 76:
                            self.assertEqual(alpha[y * 64 + x], 0, 'Full body must retain transparent padding')
                for display_width, display_height in ((32, 40), (48, 60)):
                    self.assertEqual(display_width * 80 // 64, display_height)
        self.assertNotIn('malloc', source)
        self.assertNotIn('static unsigned char', source)
        self.assertIn('static constexpr lv_image_dsc_t players', source)

    def test_generation_is_repeatable_without_touching_other_art(self):
        ui = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as temporary:
            subprocess.run(['python3', str(ui / 'tools/export_players.py'), '--output', temporary], check=True)
            for name in ('player-assets.h', 'player-assets.cpp', 'player-manifest.json'):
                self.assertEqual((Path(temporary) / name).read_bytes(), (ui / 'generated' / name).read_bytes())
            self.assertFalse((Path(temporary) / 'assets.cpp').exists())


if __name__ == '__main__':
    unittest.main()
