#!/usr/bin/env python3
"""Compile approved Earthwild PNG crops into bounded LVGL 9 RGB565/A8 assets.

This is a deterministic format conversion, not a source-art editor. It uses only
Python's standard library and never rewrites a master image. Run from anywhere:
    python3 hardware/esp32/firmware/ui/tools/export_assets.py
"""
import argparse
from array import array
from collections import deque
import hashlib
import json
from pathlib import Path
import re
import struct
import zlib


def png(path):
    blob = path.read_bytes()
    if blob[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError('Not a PNG: ' + str(path))
    p, compressed, header = 8, bytearray(), None
    while p < len(blob):
        n = struct.unpack('>I', blob[p:p + 4])[0]
        kind, data = blob[p + 4:p + 8], blob[p + 8:p + 8 + n]
        expected = struct.unpack('>I', blob[p + 8 + n:p + 12 + n])[0]
        if zlib.crc32(kind + data) & 0xffffffff != expected:
            raise ValueError('PNG CRC failure: ' + str(path))
        if kind == b'IHDR':
            header = struct.unpack('>IIBBBBB', data)
        elif kind == b'IDAT':
            compressed.extend(data)
        p += n + 12
        if kind == b'IEND':
            break
    w, h, depth, color, compression, filtering, interlace = header
    if depth != 8 or color not in (2, 6) or compression or filtering or interlace:
        raise ValueError('Expected noninterlaced 8-bit RGB/RGBA PNG: ' + str(path))
    channels = 4 if color == 6 else 3
    row_bytes = w * channels
    raw = zlib.decompress(compressed)
    if len(raw) != h * (row_bytes + 1):
        raise ValueError('PNG data length mismatch')
    rows, previous = [], bytearray(row_bytes)
    for y in range(h):
        off = y * (row_bytes + 1)
        mode, row = raw[off], bytearray(raw[off + 1:off + row_bytes + 1])
        for x in range(row_bytes):
            a = row[x - channels] if x >= channels else 0
            b = previous[x]
            c = previous[x - channels] if x >= channels else 0
            if mode == 1:
                predictor = a
            elif mode == 2:
                predictor = b
            elif mode == 3:
                predictor = (a + b) // 2
            elif mode == 4:
                v = a + b - c
                da, db, dc = abs(v - a), abs(v - b), abs(v - c)
                predictor = a if da <= db and da <= dc else b if db <= dc else c
            elif mode == 0:
                predictor = 0
            else:
                raise ValueError('Unsupported PNG filter')
            row[x] = (row[x] + predictor) & 255
        rows.append(row)
        previous = row
    return w, h, channels, rows


def pixel(img, x, y):
    w, h, channels, rows = img
    off = x * channels
    row = rows[y]
    return row[off], row[off + 1], row[off + 2], row[off + 3] if channels == 4 else 255


def alpha_bounds(img, rect):
    x, y, w, h = rect
    points = [(cx, cy) for cy in range(y, y + h) for cx in range(x, x + w)
              if pixel(img, cx, cy)[3] >= 16]
    if not points:
        return rect
    lx, rx = min(v[0] for v in points), max(v[0] for v in points)
    ty, by = min(v[1] for v in points), max(v[1] for v in points)
    return lx, ty, rx - lx + 1, by - ty + 1


def alpha_components(img):
    """Label sprite components for nonrectangular crop isolation at atlas seams."""
    w, h, channels, rows = img
    labels = array('I', [0]) * (w * h)
    opaque = bytearray(value >= 128 for row in rows for value in row[3::4])
    components, queue = [], deque()
    component = 0
    for start in range(w * h):
        if not opaque[start] or labels[start]:
            continue
        component += 1
        labels[start] = component
        queue.append(start)
        lx = rx = start % w
        ty = by = start // w
        while queue:
            p = queue.popleft()
            x, y = p % w, p // w
            lx, rx, ty, by = min(lx, x), max(rx, x), min(ty, y), max(by, y)
            neighbors = (p - w if y else -1, p + w if y + 1 < h else -1,
                         p - 1 if x else -1, p + 1 if x + 1 < w else -1)
            for n in neighbors:
                if n >= 0 and opaque[n] and not labels[n]:
                    labels[n] = component
                    queue.append(n)
        components.append((component, (lx + rx) / 2, (ty + by) / 2))
    return labels, components


def component_bounds(img, labels, allowed):
    """Fit a selected sprite, including its one-pixel antialias border.

    Atlas cells identify the sprite by its center; they are not crop edges.
    Some slime poses overlap those nominal edges without touching each other.
    """
    w, h = img[:2]
    points = [(p % w, p // w) for p, label in enumerate(labels) if label in allowed]
    if not points:
        raise ValueError('No sprite component selected')
    lx = max(0, min(p[0] for p in points) - 1)
    ty = max(0, min(p[1] for p in points) - 1)
    rx = min(w - 1, max(p[0] for p in points) + 1)
    by = min(h - 1, max(p[1] for p in points) + 1)
    return lx, ty, rx - lx + 1, by - ty + 1


def convert(img, rect, width, height, alpha, fit, isolation=None):
    x, y, w, h = rect
    if min(x, y, w, h) < 0 or w == 0 or h == 0 or x + w > img[0] or y + h > img[1]:
        raise ValueError('Crop out of bounds: ' + str(rect))
    if fit:
        scale = min((width - 8) / w, (height - 8) / h)
        dw, dh = max(1, round(w * scale)), max(1, round(h * scale))
        dx, dy = (width - dw) // 2, height - dh - 4
    else:
        dw, dh, dx, dy = width, height, 0, 0
    colors, transparency = bytearray(), bytearray()
    for py in range(height):
        for px in range(width):
            if dx <= px < dx + dw and dy <= py < dy + dh:
                sx = x + min(w - 1, int((px - dx) * w / dw))
                sy = y + min(h - 1, int((py - dy) * h / dh))
                r, g, b, a = pixel(img, sx, sy)
                if isolation is not None and a:
                    labels, allowed = isolation
                    if labels[sy * img[0] + sx] not in allowed:
                        # Keep the one-pixel antialias fringe around this sprite,
                        # while clipping a neighboring sprite crossing the crop.
                        own_edge = any(labels[yy * img[0] + xx] in allowed
                                       for yy in range(max(0, sy - 1), min(img[1], sy + 2))
                                       for xx in range(max(0, sx - 1), min(img[0], sx + 2)))
                        if not own_edge:
                            a = 0
            else:
                r, g, b, a = 0, 0, 0, 0
            if not a:
                # Invisible RGB has no rendering meaning. Canonical zero makes
                # transparent runs compact without changing a displayed pixel.
                r = g = b = 0
            value = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
            colors.extend(struct.pack('<H', value))
            transparency.append(a)
    # LVGL 9 RGB565A8 stores a complete RGB565 plane, followed by its A8 plane.
    return bytes(colors + transparency if alpha else colors)


def rle_pixels(data, alpha):
    channels = 3 if alpha else 2
    count = len(data) // channels
    units = [data[i * 2:i * 2 + 2] + (data[count * 2 + i:count * 2 + i + 1] if alpha else b'')
             for i in range(count)]
    encoded = bytearray()
    at = 0
    while at < count:
        repeat = 1
        while at + repeat < count and repeat < 127 and units[at + repeat] == units[at]:
            repeat += 1
        if repeat >= 2:
            encoded.append(128 | repeat)
            encoded.extend(units[at])
            at += repeat
            continue
        start = at
        at += 1
        while at < count and at - start < 127:
            if at + 1 < count and units[at] == units[at + 1]:
                break
            at += 1
        encoded.append(at - start)
        for unit in units[start:at]:
            encoded.extend(unit)
    # Validate the serialized representation against the exact native bitmap.
    decoded, cursor = [], 0
    while cursor < len(encoded):
        tag = encoded[cursor]
        cursor += 1
        n = tag & 127
        if tag & 128:
            decoded.extend([bytes(encoded[cursor:cursor + channels])] * n)
            cursor += channels
        else:
            decoded.extend(bytes(encoded[cursor + i * channels:cursor + (i + 1) * channels]) for i in range(n))
            cursor += n * channels
    restored = b''.join(u[:2] for u in decoded) + (bytes(u[2] for u in decoded) if alpha else b'')
    if restored != data:
        raise ValueError('Pixel RLE round trip failed')
    return bytes(encoded)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--output', type=Path)
    opts = parser.parse_args()
    ui = Path(__file__).resolve().parents[1]
    root = ui.parents[3]
    source = root / 'dist' / 'assets' / 'pixel'
    output = opts.output or ui / 'generated'
    output.mkdir(parents=True, exist_ok=True)
    metadata = (root / 'dist' / 'pixel-frames.mjs').read_text()
    frames = json.loads(re.search(r'export const MONSTER_FRAMES=(\{.*\});', metadata, re.S).group(1))
    images, artifacts, records = {}, [], []

    def source_path(file):
        return source / file if (source / file).exists() else ui.parent / 'art' / file

    def add(name, file, rect, size, alpha=True, fit=False, isolation=None):
        if file not in images:
            images[file] = png(source_path(file))
        data = convert(images[file], rect, size[0], size[1], alpha, fit, isolation)
        artifacts.append((name, data, size[0], size[1], alpha))
        records.append(dict(name=name, source=file, crop=list(rect), width=size[0], height=size[1],
                            format='RGB565A8' if alpha else 'RGB565', bytes=len(data),
                            component_crop=bool(isolation),
                            sha256=hashlib.sha256(data).hexdigest()))

    sheets = {'GR01': 'grove', 'GR02': 'grove', 'GR03': 'grove', 'GR04': 'ember',
              'EM01': 'ember', 'EM02': 'ember', 'EM03': 'gear', 'GE01': 'gear', 'GE02': 'gear',
              'OD01': 'odd', 'OD02': 'odd', 'OD03': 'odd'}
    monster_rows = []
    for species, sheet in sheets.items():
        for stage, rect in enumerate(frames[species], 1):
            name = '%s_%d_0' % (species, stage)
            add(name, 'monsters-' + sheet + '.png',
                (rect['x'], rect['y'], rect['width'], rect['height']), (96, 96), fit=True)
            monster_rows.append((species, stage, 0, name))
    images['slime-atlas.png'] = png(source / 'slime-atlas.png')
    sw, sh = images['slime-atlas.png'][:2]
    slime_labels, slime_components = alpha_components(images['slime-atlas.png'])
    for stage in range(1, 4):
        for pose in range(4):
            x, y = (stage - 1) * sw // 3, pose * sh // 4
            allowed = {n for n, cx, cy in slime_components
                       if x <= cx < x + sw // 3 and y <= cy < y + sh // 4}
            if len(allowed) != 1:
                raise ValueError('Expected exactly one slime per stage/pose cell')
            rect = component_bounds(images['slime-atlas.png'], slime_labels, allowed)
            name = 'GR05_%d_%d' % (stage, pose)
            add(name, 'slime-atlas.png', rect, (96, 96), fit=True,
                isolation=(slime_labels, allowed))
            monster_rows.append(('GR05', stage, pose, name))
    breeding = 'breeding-atlas-v1.png'
    if source_path(breeding).exists():
        images[breeding] = png(source_path(breeding))
        labels, components = alpha_components(images[breeding])
        # Exact visual/alpha crop metadata: the generated atlas is deliberately
        # treated as artwork, not assumed to have mathematically uniform cells.
        breeding_frames = [
            [(74, 110, 186, 157), (338, 48, 225, 219), (617, 0, 362, 265)],
            [(80, 338, 169, 137), (330, 298, 244, 184), (635, 263, 343, 227)],
            [(68, 560, 202, 152), (330, 513, 245, 201), (617, 473, 380, 237)],
            [(91, 792, 152, 173), (356, 738, 185, 228), (620, 698, 320, 270)],
            [(84, 1038, 165, 165), (340, 987, 224, 217), (608, 952, 368, 252)],
            [(72, 1299, 175, 184), (306, 1255, 261, 234), (584, 1199, 406, 303)]
        ]
        for row in range(6):
            species = 'HY%02d' % (row + 1)
            for stage in range(1, 4):
                rect = breeding_frames[row][stage - 1]
                x, y, w, h = rect
                allowed = {n for n, cx, cy in components if x <= cx < x + w and y <= cy < y + h}
                name = '%s_%d_0' % (species, stage)
                add(name, breeding, rect, (96, 96), fit=True, isolation=(labels, allowed))
                monster_rows.append((species, stage, 0, name))
    wishmane = 'wishmane-atlas-v1.png'
    if source_path(wishmane).exists():
        images[wishmane] = png(source_path(wishmane))
        labels, components = alpha_components(images[wishmane])
        width = images[wishmane][0]
        for stage in range(1, 4):
            left, right = (stage - 1) * width // 3, stage * width // 3
            allowed = {n for n, cx, cy in components if left <= cx < right}
            if len(allowed) != 1:
                raise ValueError('Expected one Wishmane per growth cell')
            rect = component_bounds(images[wishmane], labels, allowed)
            name = 'HY07_%d_0' % stage
            add(name, wishmane, rect, (96, 96), fit=True, isolation=(labels, allowed))
            monster_rows.append(('HY07', stage, 0, name))
    tile_rows = []
    for category, file, cols, rows in [('terrain', 'terrain-atlas.png', 8, 3),
                                       ('town', 'town-atlas.png', 4, 4),
                                       ('care', 'care-atlas.png', 4, 3)]:
        images[file] = png(source / file)
        w, h = images[file][:2]
        for index in range(cols * rows):
            x, y = index % cols, index // cols
            rect = (x * w // cols, y * h // rows,
                    (x + 1) * w // cols - x * w // cols,
                    (y + 1) * h // rows - y * h // rows)
            name = '%s_%d' % (category, index)
            add(name, file, rect, (48, 48), category != 'terrain')
            tile_rows.append((category, index, name))
    total_bytes = sum(len(a[1]) for a in artifacts)
    output.joinpath('assets.h').write_text('''// Generated by ui/tools/export_assets.py. Master images remain unchanged.
#pragma once
#include "lvgl.h"
namespace hearthwild::art {
const lv_image_dsc_t* monster(const char* species_id, int stage, int pose = 0);
const lv_image_dsc_t* tile(const char* category, int index);
constexpr unsigned monster_frame_size = 96;
constexpr unsigned tile_frame_size = 48;
constexpr unsigned frame_count = %d;
constexpr unsigned total_bitmap_bytes = %d;
}
''' % (len(artifacts), total_bytes))
    total_encoded = 0
    with output.joinpath('assets.cpp').open('w') as out:
        out.write('// Generated deterministic compressed RGB565/A8 assets; do not hand edit.\n#include "assets.h"\n#include "../asset_codec.hpp"\n#include <cstring>\n#include "nythera-assets.h"\n#include "../silverdrop.hpp"\nnamespace hearthwild::art {\n')
        for name, data, w, h, alpha in artifacts:
            data = rle_pixels(data, alpha)
            total_encoded += len(data)
            next(r for r in records if r['name'] == name)['encoded_bytes'] = len(data)
            out.write('alignas(4) static const uint8_t pixels_%s[] = {\n' % name)
            for p in range(0, len(data), 32):
                out.write(','.join('0x%02x' % b for b in data[p:p + 32]) + ',\n')
            out.write('};\nstatic codec::Asset image_%s{pixels_%s,sizeof(pixels_%s),%d,%d,%s};\n'
                      % (name, name, name, w, h, 'true' if alpha else 'false'))
        out.write('const lv_image_dsc_t* monster(const char* id,int stage,int pose) {\n if(id&&!std::strcmp(id,"GE03"))return silverdrop(stage,Mood::Happy);\n if(id&&!std::strcmp(id,"HY08"))return nythera(stage,1,Mood::Happy);\n if(!id) {id="GR05";} if(stage<1) {stage=1;} if(stage>3) {stage=3;} if(pose<0||pose>3) {pose=0;}\n')
        for species, stage, pose, name in monster_rows:
            out.write('if(!std::strcmp(id,"%s")&&stage==%d&&%s)return codec::image(image_%s);\n'
                      % (species, stage, 'pose==%d' % pose if species == 'GR05' else 'true', name))
        out.write('return codec::image(image_GR05_1_0); }\nconst lv_image_dsc_t* tile(const char* category,int index) {\n if(!category)return nullptr;\n')
        for category, index, name in tile_rows:
            out.write('if(!std::strcmp(category,"%s")&&index==%d)return codec::image(image_%s);\n' % (category, index, name))
        out.write('return nullptr; }\n}\n')
    manifest = dict(schema=2, converter='LVGL9 RGB565 plane + A8 plane; pixel-RLE; nearest-neighbor bounded crops',
                    total_bitmap_bytes=total_bytes,total_encoded_bytes=total_encoded,
                    sources={file: hashlib.sha256(source_path(file).read_bytes()).hexdigest() for file in sorted(images)},
                    frames=records)
    output.joinpath('manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    print('%d frames; %d decoded bytes; %d compressed flash bytes; %s' % (len(artifacts), total_bytes, total_encoded, output))


if __name__ == '__main__':
    main()
