#!/usr/bin/env python3
"""Build the same LVGL UI for headless screenshots, then render review fixtures."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
from pathlib import Path
import struct
import subprocess
import zlib


def image(raw, target):
    data = raw.read_bytes()
    if len(data) != 368 * 448 * 4:
        raise ValueError('Unexpected framebuffer size')
    rows = bytearray()
    for y in range(448):
        rows.append(0)
        for x in range(368):
            off = (y * 368 + x) * 4
            rows.extend((data[off + 2], data[off + 1], data[off], 255))
    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body) & 0xffffffff)
    target.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 368, 448, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(rows)) + chunk(b'IEND', b''))


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--lvgl', required=True, type=Path)
    p.add_argument('--output', required=True, type=Path)
    p.add_argument('--jobs', default=4, type=int)
    a = p.parse_args()
    tools = Path(__file__).resolve().parent
    fw = tools.parents[1]
    a.output.mkdir(parents=True, exist_ok=True)
    objects = a.output / 'objects'
    objects.mkdir(exist_ok=True)
    common = ['-O1', '-DLV_CONF_INCLUDE_SIMPLE', '-I'+str(tools), '-I'+str(fw/'core'), '-I'+str(a.lvgl), '-I'+str(fw/'ui')]
    sources = sorted((a.lvgl/'src').rglob('*.c'))
    sources += [fw/'core'/'hearthwild.cpp', fw/'core'/'chapter_two.cpp', fw/'core'/'family_archive.cpp', fw/'ui'/'hearthwild_ui.cpp', fw/'ui'/'generated'/'assets.cpp', fw/'ui'/'generated'/'mood-assets.cpp', fw/'ui'/'generated'/'player-assets.cpp', fw/'ui'/'generated'/'nythera-assets.cpp', fw/'ui'/'generated'/'town-assets.cpp', tools/'preview.cpp']
    def compile_one(src):
        obj = objects/(src.stem+'-'+hashlib.sha256(str(src).encode()).hexdigest()[:10]+'.o')
        dependency = max(src.stat().st_mtime, (tools/'lv_conf.h').stat().st_mtime)
        if src.suffix == '.cpp':
            dependency = max(dependency, (fw/'core'/'hearthwild.hpp').stat().st_mtime,
                             (fw/'core'/'family_archive.hpp').stat().st_mtime,
                             (tools/'family_fixture.hpp').stat().st_mtime,
                             (tools/'player_fixture.hpp').stat().st_mtime,
                             (fw/'ui'/'hearthwild_ui.hpp').stat().st_mtime,
                             (fw/'ui'/'adventure_scene.inc').stat().st_mtime,
                             (fw/'ui'/'battle_effects.inc').stat().st_mtime,
                             (fw/'ui'/'asset_codec.hpp').stat().st_mtime,
                             (fw/'ui'/'generated'/'assets.h').stat().st_mtime,
                             (fw/'ui'/'generated'/'player-assets.h').stat().st_mtime)
        if obj.exists() and obj.stat().st_mtime > dependency:
            return obj
        cmd = ['clang++', '-std=c++17'] if src.suffix == '.cpp' else ['clang', '-std=c11']
        result = subprocess.run(cmd+common+['-c', str(src), '-o', str(obj)], capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(str(src)+'\n'+result.stderr)
        return obj
    with ThreadPoolExecutor(max_workers=a.jobs) as pool:
        objs = list(pool.map(compile_one, sources))
    executable = a.output/'hearthwild-preview'
    subprocess.run(['clang++']+[str(o) for o in objs]+['-o', str(executable)], check=True)
    interaction = a.output/'hearthwild-ui-checks'
    test_obj = compile_one(tools/'interaction_test.cpp')
    subprocess.run(['clang++']+[str(o) for o in objs[:-1]]+[str(test_obj), '-o', str(interaction)], check=True)
    subprocess.run([str(interaction)], check=True)
    modes = ['camp', 'world', 'town', 'battle', 'battle-party', 'victory', 'welcome', 'book', 'breeding-art', 'care', 'roster', 'settings', 'memory', 'berry', 'reaction', 'reaction-care', 'reaction-neutral', 'reaction-sad', 'map', 'map-min', 'map-max', 'quests', 'quests-story', 'stats', 'hearth', 'hearth-shop', 'companion', 'spells', 'battle-spells', 'inheritance', 'inheritance-none', 'spell-locked', 'battle-empty', 'wishmane', 'wishmane-stats', 'wishmane-spells', 'family', 'family-founder', 'family-deep', 'cold-stable', 'cold-stable-away', 'intro', 'home-story', 'clue', 'merchant', 'story-lantern-dark', 'story-lantern-lit', 'story-lantern-rebuilt', 'story-copper-dark', 'story-copper-lit', 'story-copper-rebuilt', 'story-moss-dark', 'story-moss-lit', 'story-moss-rebuilt', 'request-lantern', 'request-copper', 'request-moss', 'wifi-native', 'wifi-phone', 'setup-wifi', 'setup-phone-wifi', 'setup-profile', 'setup-profile-girl', 'setup-clock', 'setup-sleep', 'setup-birthday', 'setup-ready', 'setup-phone-ready', 'birthday-3', 'birthday-20', 'birthday-40', 'birthday-40-last', 'avatar-girl-town']
    for mode in modes:
        raw = a.output/(mode+'.bgra')
        subprocess.run([str(executable), str(raw), mode], check=True)
        image(raw, a.output/(mode+'.png'))
    print('Built '+str(executable)+' and '+str(len(modes))+' 368x448 review screenshots.')


if __name__ == '__main__':
    main()
