#!/usr/bin/env python3
"""Check guide freshness without installing PDF build dependencies."""
from pathlib import Path
import hashlib
import json
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent
PDF = HERE / 'EarthWild-Chapter-One-Strategy-Guide.pdf'
RECORD = HERE / 'earthwild-guide-validation.json'

def current_version():
    cmake = (ROOT / 'hardware/esp32/firmware/CMakeLists.txt').read_text()
    return re.search(r'set\(PROJECT_VER\s+"([^"]+)"\)', cmake).group(1)

def current_inputs():
    fw = ROOT / 'hardware/esp32/firmware'
    paths = [fw / 'CMakeLists.txt', HERE / 'build.py', HERE / 'check.py',
             ROOT / 'assets/title/earthwild-cover-chapter-1.png',
             ROOT / 'assets/travelers/trail-travelers.png',
             fw / 'ui/tools/export_travelers.py', fw / 'ui/generated/travelers.inc',
             fw / 'ui/tools/export_nythera.py', fw / 'ui/generated/nythera-assets.cpp',
             fw / 'ui/generated/nythera-assets.h']
    paths.extend((fw / 'art/nythera').glob('*'))
    paths.extend((ROOT / 'assets/towns').glob('*'))
    paths.extend((ROOT / 'assets/items').glob('*.png'))
    paths.extend((ROOT / 'assets/effects').glob('*.png'))
    paths.extend(p for p in (ROOT / 'assets/chapter-two').rglob('*') if p.is_file())
    paths.extend(p for p in (ROOT / 'assets/desert').rglob('*') if p.is_file())
    paths.extend(p for p in (ROOT / 'docs/design/chapter-two').glob('*.md') if p.is_file())
    # Mounted source art, lookup metadata and converter must trigger review,
    # even when the gameplay rules and top-level UI source are unchanged.
    paths.extend(p for p in (ROOT / 'assets/players/mounted-v3').rglob('*') if p.is_file())
    paths.extend(p for p in (fw / 'ui/generated').iterdir()
                 if p.is_file() and p.suffix in ('.cpp', '.h', '.hpp', '.inc', '.json'))
    paths.extend(p for p in (fw / 'ui/tools').glob('*mounted*') if p.is_file())
    paths.extend((HERE / 'screenshots').glob('*.png'))
    paths.extend([fw / 'ui/generated/town-assets.cpp',fw / 'ui/generated/town-assets.h',fw / 'ui/tools/export_towns.py'])
    for directory in ['core', 'runtime', 'ui', 'web', 'board', 'main']:
        paths.extend(p for p in (fw / directory).iterdir()
                     if p.is_file() and p.suffix in ('.cpp', '.hpp', '.h', '.inc', '.html', '.js'))
    paths.extend(p for p in (fw / 'vendor').rglob('*')
                 if p.is_file() and p.suffix in ('.c', '.cpp', '.h', '.hpp'))
    return {str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(set(paths))}

def main():
    if not RECORD.exists() or not PDF.exists():
        raise SystemExit('Guide or validation record missing. Run docs/strategy-guide/build.py.')
    record = json.loads(RECORD.read_text())
    expected, actual = record.get('inputs_sha256', {}), current_inputs()
    changed = sorted(k for k in set(expected) | set(actual) if expected.get(k) != actual.get(k))
    if changed or record.get('version') != current_version():
        raise SystemExit('Guide needs review/rebuild for current game sources:\n' + '\n'.join(changed[:12]))
    if record.get('pdf_sha256') != hashlib.sha256(PDF.read_bytes()).hexdigest():
        raise SystemExit('Guide PDF checksum differs from its validation record. Rebuild and inspect it.')
    print('PASS guide source fingerprints, release version and PDF checksum: ' + current_version())

if __name__ == '__main__':
    main()
