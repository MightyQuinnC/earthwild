#!/usr/bin/env python3
"""Regression checks for the approved atlas's overlapping slime crop cells."""
import hashlib
import json
from pathlib import Path
import unittest

import export_assets as assets


class SlimeAtlasCrops(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.ui = Path(__file__).resolve().parents[1]
        cls.root = cls.ui.parents[3]
        cls.source = assets.png(cls.root / 'dist/assets/pixel/slime-atlas.png')
        cls.labels, cls.components = assets.alpha_components(cls.source)
        cls.manifest = json.loads((cls.ui / 'generated/manifest.json').read_text())

    def frame(self, stage, pose):
        sw, sh = self.source[:2]
        selected = {n for n, x, y in self.components
                    if (stage - 1) * sw // 3 <= x < stage * sw // 3
                    and pose * sh // 4 <= y < (pose + 1) * sh // 4}
        self.assertEqual(len(selected), 1)
        rect = assets.component_bounds(self.source, self.labels, selected)
        bitmap = assets.convert(self.source, rect, 96, 96, True, True,
                                (self.labels, selected))
        return rect, bitmap

    def test_each_pose_contains_one_complete_monster_and_no_adjacent_fragment(self):
        self.assertEqual(len(self.components), 12)
        for stage in range(1, 4):
            for pose in range(4):
                with self.subTest(stage=stage, pose=pose):
                    rect, data = self.frame(stage, pose)
                    rows = [bytearray(v for x in range(96)
                                      for v in (0, 0, 0, data[18432 + y * 96 + x]))
                            for y in range(96)]
                    _, rendered = assets.alpha_components((96, 96, 4, rows))
                    self.assertEqual(len(rendered), 1,
                                     'A second alpha island is a neighboring-stage fragment')
                    record = next(r for r in self.manifest['frames']
                                  if r['name'] == f'GR05_{stage}_{pose}')
                    self.assertTrue(record['component_crop'])
                    self.assertEqual(record['crop'], list(rect))
                    self.assertEqual(record['sha256'], hashlib.sha256(data).hexdigest())

    def test_squashed_young_keeps_arm_outside_nominal_cell(self):
        rect, _ = self.frame(2, 2)
        # The young slime's left arm crosses x=362; using its atlas cell as
        # a crop would cut that arm off while admitting the adult's left edge.
        self.assertEqual(rect, (343, 810, 305, 223))
        self.assertLess(rect[0], self.source[0] // 3)
        self.assertLess(rect[0] + rect[2], 688)  # adult's actual left edge


if __name__ == '__main__':
    unittest.main()
