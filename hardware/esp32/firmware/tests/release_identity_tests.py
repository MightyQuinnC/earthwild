from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from check_release_identity import check_release_identity


class ReleaseIdentityTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        (self.root / 'runtime').mkdir()
        (self.root / 'web').mkdir()
        (self.root / 'CMakeLists.txt').write_text('set(PROJECT_VER "0.1.54")')
        (self.root / 'runtime/network.hpp').write_text('constexpr std::uint32_t kReleaseBuild=54;')
        (self.root / 'web/wasm_main.cpp').write_text('version="0.1.54";')

    def test_consistent_release(self):
        self.assertEqual(check_release_identity(self.root, '0.1.54', 54), ('0.1.54', 54))

    def test_rejects_shipped_153_build_52_bug(self):
        (self.root / 'CMakeLists.txt').write_text('set(PROJECT_VER "0.1.53")')
        (self.root / 'runtime/network.hpp').write_text('constexpr std::uint32_t kReleaseBuild=52;')
        (self.root / 'web/wasm_main.cpp').write_text('version="0.1.53";')
        with self.assertRaisesRegex(ValueError, 'installed OTA build disagree'):
            check_release_identity(self.root, '0.1.53', 53)

    def test_rejects_old_browser_label(self):
        (self.root / 'web/wasm_main.cpp').write_text('version="0.1.53";')
        with self.assertRaisesRegex(ValueError, 'Browser labels'):
            check_release_identity(self.root)

    def test_rejects_mislabeled_package(self):
        for version, build in [('0.1.53', 54), ('0.1.54', 53)]:
            with self.assertRaises(ValueError):
                check_release_identity(self.root, version, build)


if __name__ == '__main__':
    unittest.main()
