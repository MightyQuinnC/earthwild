#!/usr/bin/env python3
"""Convert approved cover masters to native watch pixels; never accesses saves."""
from pathlib import Path
from export_assets import png,convert
import hashlib,json
ROOT=Path(__file__).resolve().parents[5]
OUT=Path(__file__).resolve().parents[1]/'generated'
entries=[]
for route in ('boy','girl'):
 source=ROOT/'assets/title'/f'earthwild-cover-chapter-2-{route}-v1.png'
 image=png(source);w,h=image[:2]
 cw,ch=(h*368//448,h) if w*448>h*368 else (w,w*448//368)
 raw=convert(image,((w-cw)//2,(h-ch)//2,cw,ch),368,448,False,False)
 assert len(raw)==329728
 name=f'chapter-cover-{route}.bin';(OUT/name).write_bytes(raw)
 entries.append(dict(file=name,bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest(),source_sha256=hashlib.sha256(source.read_bytes()).hexdigest()))
(OUT/'chapter-covers-manifest.json').write_text(json.dumps(dict(append_after=1379,entries=entries),indent=2)+'\n')
