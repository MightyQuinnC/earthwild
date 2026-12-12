"""Check shell/cache/manifest packaging without compiling or touching live saves."""
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest


spec = importlib.util.spec_from_file_location("earthwild_browser_builder",
    Path(__file__).resolve().parents[1] / "tools/build_wasm.py")
builder = importlib.util.module_from_spec(spec)
spec.loader.exec_module(builder)


class BrowserBuildTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.firmware = self.root / "hardware/esp32/firmware"
        self.web = self.firmware / "web"
        self.web.mkdir(parents=True)
        self.output = self.root / "output"
        (self.web / "index.html").write_text("device @@EARTHWILD_VERSION@@ /earthwild.js?build=@@EARTHWILD_BUILD@@")
        (self.web / "phone.html").write_text("phone @@EARTHWILD_VERSION@@ /earthwild.js?build=@@EARTHWILD_BUILD@@")
        (self.web / "phone.webmanifest").write_text('{"start_url":"/play","scope":"/","name":"Earthwild @@EARTHWILD_VERSION@@"}')
        (self.web / "birthday-export.js").write_text("/* bounded birthday export helper */")
        self.assets = self.root / "dist/assets"
        self.assets.mkdir(parents=True)
        for name in ["icon.svg", "icon-192.png", "icon-512.png"]:
            (self.assets / name).write_bytes(("unchanged " + name).encode())

    def render(self):
        return builder.render_browser_shells(self.firmware, self.output, "0.1.10", "a1b2c3d4e5f67890" + "ff" * 24)

    def test_same_game_version_and_cache_across_both_front_ends(self):
        names = self.render()
        for name in ["index.html", "handheld.html", "play.html"]:
            text = (self.output / name).read_text()
            self.assertIn("0.1.10", text)
            self.assertIn("earthwild.js?build=a1b2c3d4e5f67890", text)
            self.assertNotIn("@@", text)
        self.assertEqual((self.output / "index.html").read_bytes(), (self.output / "handheld.html").read_bytes())
        manifest = json.loads((self.output / "phone.webmanifest").read_text())
        self.assertEqual(manifest["start_url"], "/play")
        self.assertEqual(manifest["scope"], "/")
        self.assertIn("birthday-export.js", names)
        self.assertEqual((self.output / "birthday-export.js").read_bytes(), (self.web / "birthday-export.js").read_bytes())
        for name in ["icon.svg", "icon-192.png", "icon-512.png"]:
            self.assertIn("assets/" + name, names)
            self.assertEqual((self.output / "assets" / name).read_bytes(), (self.assets / name).read_bytes())

    def assert_no_partial_replacement(self, error):
        self.output.mkdir()
        (self.output / "play.html").write_text("previous verified shell")
        with self.assertRaises(error):
            self.render()
        self.assertEqual((self.output / "play.html").read_text(), "previous verified shell")
        self.assertFalse((self.output / "index.html").exists())

    def test_missing_phone_template_does_not_replace_previous_output(self):
        (self.web / "phone.html").unlink()
        self.assert_no_partial_replacement(FileNotFoundError)

    def test_bad_manifest_does_not_replace_previous_output(self):
        (self.web / "phone.webmanifest").write_text("invalid JSON")
        self.assert_no_partial_replacement(json.JSONDecodeError)

    def test_missing_icon_does_not_replace_previous_output(self):
        (self.assets / "icon-512.png").unlink()
        self.assert_no_partial_replacement(FileNotFoundError)

    def test_unresolved_token_does_not_replace_previous_output(self):
        (self.web / "phone.html").write_text("@@EARTHWILD_MISSING@@")
        self.assert_no_partial_replacement(ValueError)


if __name__ == "__main__":
    unittest.main()
