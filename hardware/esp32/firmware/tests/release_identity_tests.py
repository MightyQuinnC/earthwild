from pathlib import Path
from contextlib import redirect_stderr
from io import StringIO
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from check_release_identity import check_release_identity
import package_release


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


class DiagnosticReleaseTests(unittest.TestCase):
    def test_local_diagnostic_image_cannot_be_packaged(self):
        # Exercise the real package entry point without opening any signing key
        # or publishing a fixture. The identity/key checks are independent of
        # the non-publishable image guard under test.
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            firmware = root / 'local.bin'
            output = root / 'release'
            firmware.write_bytes(b'\xe9' + b'\0' * 255 + b'EARTHWILD_USB_DIAGNOSTICS_ENABLED')
            argv = ['package_release.py', '--firmware', str(firmware), '--key', str(root / 'unused.pem'),
                    '--version', '0.1.130', '--build', '130', '--firmware-url',
                    'https://example.invalid/local.bin', '--output', str(output)]
            error = StringIO()
            with patch.object(sys, 'argv', argv), patch.object(package_release, 'check_release_identity'), \
                    patch.object(package_release, 'command', return_value=b'public-key-fixture'), \
                    redirect_stderr(error), self.assertRaises(SystemExit) as stopped:
                package_release.main()
            self.assertEqual(stopped.exception.code, 2)
            self.assertIn('Diagnostic firmware must not be published', error.getvalue())
            self.assertFalse(output.exists())

    def test_default_build_excludes_usb_console(self):
        root = Path(__file__).resolve().parents[1]
        self.assertIn('HEARTHWILD_USB_DIAGNOSTICS "Local USB qualification console; never publish" OFF',
                      (root / 'CMakeLists.txt').read_text())
        # The whole console translation unit must compile to no symbols when
        # the opt-in definition is absent, without needing USB/SDK headers.
        with tempfile.TemporaryDirectory() as directory:
            object_file = Path(directory) / 'production-console.o'
            subprocess.run(['clang++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-c',
                            str(root / 'runtime/usb_diagnostics.cpp'), '-o', str(object_file)], check=True)
            symbols = subprocess.run(['nm', '-g', str(object_file)], check=True,
                                     capture_output=True, text=True).stdout
            self.assertNotIn('usb_diagnostics_start', symbols)
            self.assertNotIn(b'EARTHWILD_USB_DIAGNOSTICS_ENABLED', object_file.read_bytes())


if __name__ == '__main__':
    unittest.main()
