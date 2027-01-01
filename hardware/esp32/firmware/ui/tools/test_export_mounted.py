#!/usr/bin/env python3
"""Body anchoring, complete atlas ownership, clean alpha and roster integrity."""
import hashlib
import json
from pathlib import Path
import struct
import unittest

import export_mounted as mounted


def fixture():
    rows = [bytearray(30 * 4) for _ in range(20)]
    for row in range(2):
        for column in range(3):
            for y in range(row * 10 + 2, row * 10 + 6):
                for x in range(column * 10 + 3, column * 10 + 7):
                    rows[y][x * 4:x * 4 + 4] = bytes((40 + column, 80 + row, 120, 253))
    return 30, 20, 4, rows


class MountedExport(unittest.TestCase):
    def test_transparency_is_required_not_inferred_from_rgb(self):
        image = fixture()
        labels, groups = mounted.atlas_groups(image)
        self.assertEqual(len(groups), 6)
        self.assertTrue(all(groups))
        image[3][0][3] = 16
        with self.assertRaisesRegex(ValueError, 'background alpha'):
            mounted.atlas_groups(image)

    def test_no_fog_background_or_missing_pose(self):
        image = fixture()
        for row in image[3]:
            for x in range(30):
                row[x * 4 + 3] = 200
        with self.assertRaises(ValueError):
            mounted.atlas_groups(image)
        image = fixture()
        for y in range(2, 6):
            for x in range(3, 7):
                image[3][y][x * 4 + 3] = 0
        with self.assertRaisesRegex(ValueError, 'missing'):
            mounted.atlas_groups(image)

    def test_scale_comes_from_monster_width_and_original_baseline(self):
        image = fixture()
        labels, groups = mounted.atlas_groups(image)
        body, target = [3, 2, 4, 4], [40, 80, 4, 4]
        bitmap, info = mounted.convert_frame(image, labels, groups[0], body, target)
        self.assertEqual(len(bitmap), 128 * 176 * 3)
        self.assertEqual(info['scale'], 1)
        alpha = bitmap[128 * 176 * 2:]
        points = [(x, y) for y in range(176) for x in range(128) if alpha[y * 128 + x]]
        self.assertEqual((min(x for x, y in points), min(y for x, y in points)), (56, 160))
        self.assertEqual(max(y for x, y in points) + 1, 80 + target[1] + target[3])
        self.assertTrue(all(alpha[y * 128 + x] == 253 for x, y in points))

    def test_never_shrinks_or_crops_a_too_tall_rider(self):
        image = fixture()
        labels, groups = mounted.atlas_groups(image)
        with self.assertRaisesRegex(ValueError, 'exceeds'):
            mounted.convert_frame(image, labels, groups[0], [3, 1000, 4, 4], [40, 80, 4, 4])

    def test_all_126_generated_frames_and_source_masters_are_intact(self):
        ui = Path(__file__).resolve().parents[1]
        root = ui.parents[3]
        manifest = json.loads((ui / 'generated/mounted-manifest.json').read_text())
        frames = manifest['frames']
        self.assertEqual(len(frames), 126)
        self.assertEqual({(r['species'], r['sex'], r['avatar'], r['stage']) for r in frames}, mounted.EXPECTED)
        self.assertEqual(manifest['append_after'], 608)
        source_hashes = {}
        for frame in frames:
            with self.subTest(key=frame['key']):
                path = ui / 'generated' / frame['file']
                bitmap = path.read_bytes()
                self.assertEqual(len(bitmap), 128 * 176 * 3)
                self.assertEqual(hashlib.sha256(bitmap).hexdigest(), frame['sha256'])
                source_hashes.setdefault(frame['source'], hashlib.sha256((root / frame['source']).read_bytes()).hexdigest())
                self.assertEqual(source_hashes[frame['source']], frame['source_sha256'])
                self.assertEqual(frame['origin'], [16, 80])
                self.assertEqual(frame['pivot'], [64, 128])
                self.assertAlmostEqual(frame['source_body_bounds'][2] * frame['scale'], frame['target_body_bounds'][2])
                expected = 80 + frame['target_body_bounds'][1] + frame['target_body_bounds'][3]
                self.assertAlmostEqual((frame['source_body_bounds'][1] + frame['source_body_bounds'][3]) * frame['scale'] + frame['translation'][1], expected)
                alpha = bitmap[128 * 176 * 2:]
                self.assertTrue(any(a >= 128 for a in alpha))
                for y in range(176):
                    for x in range(128):
                        if x < 2 or x >= 126 or y < 2 or y >= 174:
                            self.assertEqual(alpha[y * 128 + x], 0)

    def test_released_sd_ids_and_bytes_are_unchanged(self):
        fw = Path(__file__).resolve().parents[2]
        generated = fw / 'build-sd-assets/graphics-manifest.json'
        data = json.loads(generated.read_text())
        self.assertEqual(len(data['entries']), 734)
        old = data['entries'][:608]
        binary = b'EWGI' + struct.pack('<III', 1, 608, 40)
        binary += b''.join(struct.pack('<II', row['id'], row['size']) + bytes.fromhex(row['sha256']) for row in old)
        # Published0.1.133 graphics index, before the126 append-only poses.
        self.assertEqual(hashlib.sha256(binary).hexdigest(), '5fb66969b889e20e8af187a560661b9651b07f5efa8f5844c653b8adb1458970')
        self.assertTrue(all(row['id'] == 609 + index and row['key'].startswith('mounted-v3::')
                            for index, row in enumerate(data['entries'][608:])))


if __name__ == '__main__':
    unittest.main()
