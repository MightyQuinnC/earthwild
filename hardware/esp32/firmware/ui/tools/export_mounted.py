#!/usr/bin/env python3
"""Convert approved mounted RGBA atlases into SD-only, body-anchored frames.

This is format conversion only. PNG masters and their alpha are never rewritten.
Disconnected ornament components belong to their nominal cell, but the source
crop follows their complete bounds across cell seams, not a fixed 512px crop.
The monster-only body rectangle sets scale and baseline independently of the
rider's total height. Generated files do not enter card-free firmware.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct

import export_assets as assets

WIDTH, HEIGHT = 128, 176
ORIGIN_X, ORIGIN_Y = 16, 80
PIVOT_X, PIVOT_Y = ORIGIN_X + 48, ORIGIN_Y + 48
EXPECTED = {(sp, sex, avatar, stage)
            for sp in range(2, 22)
            for sex in (range(2) if sp == 20 else range(1))
            for avatar in range(2) for stage in range(1, 4)}


def atlas_groups(image):
    w, h, channels, rows = image
    if channels != 4 or w % 3 or h % 2:
        raise ValueError('Mounted atlas must be RGBA with a 3-column/2-row grid')
    border = [(x, y) for y in (0, h - 1) for x in range(w)]
    border += [(x, y) for x in (0, w - 1) for y in range(h)]
    if any(assets.pixel(image, x, y)[3] >= 16 for x, y in border):
        raise ValueError('Mounted atlas has visible edge/background alpha')
    zeros = sum(a == 0 for row in rows for a in row[3::4])
    if zeros < w * h // 5:
        raise ValueError('Mounted atlas has no clean transparent background')
    labels, components = assets.alpha_components(image)
    counts = Counter(labels)
    groups = [set() for _ in range(6)]
    for label, cx, cy in components:
        column = min(2, int(cx * 3 / w))
        row = min(1, int(cy * 2 / h))
        groups[row * 3 + column].add(label)
    for group in groups:
        if not group or sum(counts[n] for n in group) < w * h // 500:
            raise ValueError('Mounted atlas is missing one of its six pairs')
    return labels, groups


def convert_frame(image, labels, allowed, body, target):
    """Nearest-neighbor RGB565A8; scale from monster, anchor original baseline."""
    if len(body) != 4 or len(target) != 4 or min(body[2:]) <= 0 or min(target[2:]) <= 0:
        raise ValueError('Expected nonempty source and target monster rectangles')
    bx, by, bw, bh = body
    tx, ty, tw, th = target
    if min(tx, ty) < 0 or tx + tw > 96 or ty + th > 96:
        raise ValueError('Target body bounds must describe the original 96px frame')
    scale = tw / bw
    dx = ORIGIN_X + tx - bx * scale
    dy = ORIGIN_Y + ty + th - (by + bh) * scale
    crop = assets.component_bounds(image, labels, allowed)
    x, y, w, h = crop
    # A complete pair has to fit with padding; never silently shrink the monster
    # or clip a rider's hair in order to satisfy the canvas height.
    if dx + x * scale < 2 or dy + y * scale < 2 or dx + (x + w) * scale > WIDTH - 2 or dy + (y + h) * scale > HEIGHT - 2:
        raise ValueError('Complete mounted pair exceeds body-preserving canvas')
    colors, alpha = bytearray(), bytearray()
    for py in range(HEIGHT):
        for px in range(WIDTH):
            sx, sy = int((px + 0.5 - dx) / scale), int((py + 0.5 - dy) / scale)
            r = g = b = a = 0
            if x <= sx < x + w and y <= sy < y + h:
                r, g, b, a = assets.pixel(image, sx, sy)
                if a and labels[sy * image[0] + sx] not in allowed:
                    own_edge = any(labels[yy * image[0] + xx] in allowed
                                   for yy in range(max(0, sy - 1), min(image[1], sy + 2))
                                   for xx in range(max(0, sx - 1), min(image[0], sx + 2)))
                    if not own_edge:
                        a = 0
                if not a:
                    r = g = b = 0
            colors.extend(struct.pack('<H', ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)))
            alpha.append(a)
    if not any(a >= 128 for a in alpha):
        raise ValueError('Mounted conversion produced an empty frame')
    for py in range(HEIGHT):
        for px in range(WIDTH):
            if (px < 2 or px >= WIDTH - 2 or py < 2 or py >= HEIGHT - 2) and alpha[py * WIDTH + px]:
                raise ValueError('Mounted conversion lost required transparent padding')
    visible = [(i % WIDTH, i // WIDTH) for i, a in enumerate(alpha) if a >= 16]
    bounds = [min(x for x, y in visible), min(y for x, y in visible),
              max(x for x, y in visible) + 1, max(y for x, y in visible) + 1]
    return bytes(colors + alpha), dict(scale=scale, translation=[dx, dy], crop=list(crop), alpha_bounds=bounds)


def build(source, output, species=None):
    source, output = Path(source), Path(output)
    specification = json.loads((source / 'index.json').read_text())
    selected = set(range(2, 22)) if species is None else set(species)
    if not selected or not selected.issubset(range(2, 22)):
        raise ValueError('Select rideable species IDs2..21')
    records, seen = [], set()
    if species is not None:
        previous = json.loads((output / 'mounted-manifest.json').read_text())
        if previous['schema'] != 1 or len(previous['frames']) != 126:
            raise ValueError('Partial export requires a complete existing126-frame manifest')
        for frame in previous['frames']:
            if frame['species'] in selected:
                continue
            data = (output / frame['file']).read_bytes()
            if len(data) != frame['bytes'] or hashlib.sha256(data).hexdigest() != frame['sha256']:
                raise ValueError('Unselected mounted bitmap is invalid: ' + frame['file'])
            records.append(frame)
            seen.add((frame['species'], frame['sex'], frame['avatar'], frame['stage']))
    pixels = output / 'mounted-pixels'
    pixels.mkdir(parents=True, exist_ok=True)
    for sheet in specification['sheets']:
        if sheet['species'] not in selected:
            continue
        path = source / sheet['file']
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        if digest != sheet['sha256']:
            raise ValueError('Mounted master changed; review its anchors before export: ' + sheet['file'])
        image = assets.png(path)
        labels, groups = atlas_groups(image)
        for frame in sheet['frames']:
            key = (sheet['species'], sheet.get('sex', 0), frame['avatar'], frame['stage'])
            if key not in EXPECTED or key in seen:
                raise ValueError('Duplicate or invalid mounted frame: ' + str(key))
            seen.add(key)
            group = groups[frame['avatar'] * 3 + frame['stage'] - 1]
            bitmap, conversion = convert_frame(image, labels, group, frame['body_bounds'], frame['target_body_bounds'])
            name = '%02d-%d-%d-%d' % key
            filename = name + '.rgb565a8'
            (pixels / filename).write_bytes(bitmap)
            records.append(dict(species=key[0], sex=key[1], avatar=key[2], stage=key[3],
                                key='mounted-v3::' + name, file='mounted-pixels/' + filename,
                                source='assets/players/mounted-v3/' + sheet['file'], source_sha256=digest,
                                source_body_bounds=frame['body_bounds'], target_body_bounds=frame['target_body_bounds'],
                                width=WIDTH, height=HEIGHT, origin=[ORIGIN_X, ORIGIN_Y], pivot=[PIVOT_X, PIVOT_Y],
                                bytes=len(bitmap), sha256=hashlib.sha256(bitmap).hexdigest(), **conversion))
    if seen != EXPECTED:
        raise ValueError('Mounted roster is incomplete: ' + str(sorted(EXPECTED - seen)))
    records.sort(key=lambda r: (r['species'], r['sex'], r['avatar'], r['stage']))
    result = dict(schema=1, storage='SD only', format='LVGL9 RGB565A8', append_after=608,
                  conversion='nearest neighbor; original A8; component-isolated crops; monster-width scale; original monster baseline',
                  frames=records, total_bitmap_bytes=sum(r['bytes'] for r in records))
    (output / 'mounted-manifest.json').write_text(json.dumps(result, indent=2) + '\n')
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path)
    parser.add_argument('--output', type=Path)
    parser.add_argument('--species', type=int, nargs='+', help='Re-export selected species while preserving all other files and IDs')
    args = parser.parse_args()
    ui = Path(__file__).resolve().parents[1]
    result = build(args.source or ui.parents[3] / 'assets/players/mounted-v3', args.output or ui / 'generated', args.species)
    print(json.dumps(dict(frames=len(result['frames']), bitmap_bytes=result['total_bitmap_bytes'])))
