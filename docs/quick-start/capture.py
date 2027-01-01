#!/usr/bin/env python3
"""Capture synthetic current-game LVGL screenshots, never real player saves."""
import argparse,hashlib,json,subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from PIL import Image
from check import HERE,FW,NAMES,digest,current_version,game_digest
p=argparse.ArgumentParser();p.add_argument('--lvgl',type=Path,default=FW/'managed_components/lvgl__lvgl');p.add_argument('--jobs',type=int,default=4);a=p.parse_args()
lvgl=a.lvgl.resolve();cache=HERE/'.capture-cache';objects=cache/'objects';objects.mkdir(parents=True,exist_ok=True)
if not (lvgl/'src/lv_init.c').exists():raise SystemExit('Supply the pinned LVGL source with --lvgl PATH (or bootstrap the firmware dependencies).')
config=FW/'ui/tools/lv_conf.h'
headers=hashlib.sha256(config.read_bytes()+b''.join(p.read_bytes() for p in sorted((lvgl/'src').rglob('*.h')))).digest()
common=['-O1','-DLV_CONF_INCLUDE_SIMPLE','-I'+str(config.parent),'-I'+str(FW/'core'),'-I'+str(FW/'ui'),'-I'+str(lvgl)]
sources=list(sorted((lvgl/'src').rglob('*.c')))+[FW/p for p in ['core/hearthwild.cpp','core/chapter_two.cpp','core/family_archive.cpp','runtime/archive_blobs.cpp','runtime/save_journal.cpp','runtime/platform_clock.cpp','ui/generated/assets.cpp','ui/generated/mood-assets.cpp','ui/generated/player-assets.cpp','ui/generated/nythera-assets.cpp','ui/generated/town-assets.cpp']]+[HERE/'capture.cpp']
game_stamp=game_digest().encode()
def compile_one(src):
    deps=headers+(game_stamp+(HERE/'capture.cpp').read_bytes() if src.suffix=='.cpp' else b'')
    key=hashlib.sha256(str(src).encode()+src.read_bytes()+deps).hexdigest()[:16];obj=objects/(src.stem+'-'+key+'.o')
    if not obj.exists():
        command=['clang++','-std=c++17'] if src.suffix=='.cpp' else ['clang','-std=c11']
        subprocess.run(command+common+['-c',str(src),'-o',str(obj)],check=True,capture_output=True)
    return str(obj)
with ThreadPoolExecutor(max_workers=max(1,a.jobs)) as pool:compiled=list(pool.map(compile_one,sources))
exe=cache/'capture';subprocess.run(['clang++',*compiled,'-o',str(exe)],check=True);subprocess.run([str(exe),str(cache)],check=True)
screens=HERE/'screenshots';screens.mkdir(exist_ok=True)
for n in NAMES:
    Image.frombytes('RGBA',(410,502),(cache/(n+'.bgra')).read_bytes(),'raw','BGRA').convert('RGB').save(screens/(n+'.png'))
record={'version':current_version(),'game_sha256':game_digest(),'size_pixels':[410,502],'fixture':'Synthetic current-game UI; no player files, hardware or game saves accessed.','images_sha256':{n:digest(screens/(n+'.png')) for n in NAMES}}
(screens/'capture.json').write_text(json.dumps(record,indent=2)+'\n')
print('Captured three current game screenshots. Review them before building the quick start.')
