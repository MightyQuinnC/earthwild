#!/usr/bin/env python3
"""Standard-library-only freshness check for the one-page quick-start PDF."""
import hashlib,json,re
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
HERE=Path(__file__).resolve().parent
FW=ROOT/'hardware/esp32/firmware'
NAMES=('adventure','map','stats')
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def current_version():return re.search(r'set\(PROJECT_VER "([^"]+)"\)',(FW/'CMakeLists.txt').read_text())[1]
def game_inputs():
    paths=[FW/'CMakeLists.txt',FW/'dependencies.lock']
    for directory in ['core','runtime','ui','web','board','main']:
        paths.extend(p for p in (FW/directory).iterdir() if p.is_file() and p.suffix in ('.cpp','.hpp','.h','.inc','.html','.js'))
    paths.extend(p for p in (FW/'vendor').rglob('*') if p.is_file() and p.suffix in ('.c','.cpp','.h','.hpp'))
    paths.extend(p for p in (FW/'ui/generated').iterdir() if p.suffix in ('.cpp','.h','.inc'))
    paths.extend(p for p in (ROOT/'assets/players/mounted-v3').rglob('*') if p.is_file())
    paths.extend(p for p in (FW/'ui/generated').iterdir() if p.is_file() and p.suffix in ('.hpp','.json'))
    paths.extend(p for p in (FW/'ui/tools').glob('*mounted*') if p.is_file())
    return {str(p.relative_to(ROOT)):digest(p) for p in sorted(set(paths))}
def game_digest():return hashlib.sha256(json.dumps(game_inputs(),sort_keys=True).encode()).hexdigest()
def validate_screenshots():
    p=HERE/'screenshots/capture.json'
    if not p.exists():raise SystemExit('Screenshot record missing. Run docs/quick-start/capture.py.')
    record=json.loads(p.read_text())
    if record['game_sha256']!=game_digest() or record['version']!=current_version():raise SystemExit('Game changed: refresh screenshots with docs/quick-start/capture.py, review prose, then rebuild.')
    for n in NAMES:
        if record['images_sha256'][n]!=digest(HERE/'screenshots'/(n+'.png')):raise SystemExit('Screenshot changed: recapture before building.')
def current_inputs():
    paths=[HERE/p for p in ['build.py','check.py','capture.py','capture.cpp','screenshots/capture.json']]
    paths.extend(HERE/'screenshots'/(n+'.png') for n in NAMES)
    return {**game_inputs(),**{str(p.relative_to(ROOT)):digest(p) for p in paths}}
def main():
    validate_screenshots()
    p=HERE/'quick-start-validation.json';pdf=HERE/'EarthWild-Chapter-One-Quick-Start.pdf'
    if not p.exists() or not pdf.exists():raise SystemExit('Quick start missing. Run docs/quick-start/build.py.')
    r=json.loads(p.read_text())
    if r['version']!=current_version() or r['inputs_sha256']!=current_inputs():raise SystemExit('Quick start is stale: review text/screenshots and run docs/quick-start/build.py.')
    if r['pdf_sha256']!=digest(pdf) or r['pages']!=1 or r['page_points']!=[612,792]:raise SystemExit('Quick-start PDF checksum or one-page Letter validation differs. Rebuild and inspect.')
    print('PASS current one-page Letter quick start, screenshots, source fingerprints and PDF checksum: '+current_version())
if __name__=='__main__':main()
