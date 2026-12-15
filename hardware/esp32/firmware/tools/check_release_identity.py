"""Reject inconsistent 0.1.x app labels, OTA build numbers and browser labels."""
from pathlib import Path
import re


def check_release_identity(root, version=None, build=None):
    root = Path(root)
    configured = re.search(r'set\(PROJECT_VER "([^"]+)"\)', (root / 'CMakeLists.txt').read_text())
    current = re.search(r'kReleaseBuild\s*=\s*(\d+)', (root / 'runtime/network.hpp').read_text())
    if not configured or not current:
        raise ValueError('Missing app version or installed OTA build identity')
    label = configured[1]
    series = re.fullmatch(r'0\.1\.(\d+)', label)
    if not series or int(series[1]) != int(current[1]):
        raise ValueError('App version and installed OTA build disagree: ' + label + ' / ' + current[1])
    labels = set(re.findall(r'0\.1\.\d+', (root / 'web/wasm_main.cpp').read_text()))
    if labels != {label}:
        raise ValueError('Browser labels do not match app version: ' + str(labels))
    if version is not None and version != label:
        raise ValueError('Package version does not match app version')
    if build is not None and build != int(current[1]):
        raise ValueError('Package build does not match installed OTA build')
    return label, int(current[1])


if __name__ == '__main__':
    label, build = check_release_identity(Path(__file__).resolve().parents[1])
    print('PASS consistent app/browser/installed OTA identity: ' + label + ' / ' + str(build))
