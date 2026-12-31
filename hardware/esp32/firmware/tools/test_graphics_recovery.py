#!/usr/bin/env python3
"""Canonical synthetic SD-cache/recovery tests; no device or player files."""
from pathlib import Path
import os,subprocess,sys,tempfile
fw=Path(__file__).resolve().parents[1]
assets=fw/'build-sd-assets'
subprocess.run([sys.executable,str(fw/'tools/build_graphics_store.py'),'--output',str(assets)],check=True)
env=dict(os.environ,EARTHWILD_SD_BLOBS=str(assets/'blobs'))
with tempfile.TemporaryDirectory(prefix='earthwild-graphics-tests-')as temp:
 for name in ['cached_art_boot','graphics_metadata','graphics_device']:
  sources=[fw/'tests'/f'{name}_tests.cpp',fw/'runtime/graphics_store.cpp',fw/'runtime/save_journal.cpp']
  if name!='graphics_metadata':sources.append(fw/'runtime/graphics_device.cpp')
  target=Path(temp)/name
  cmd=['clang++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-fsanitize=undefined','-pthread']+['-I'+str(p) for p in [fw/'tests/sd-fakes',fw/'runtime',assets]]+[str(p)for p in sources]+['-o',str(target)]
  subprocess.run(cmd,check=True);subprocess.run([str(target)],check=True,env=env)
print('PASS canonical cached-art boot, bounded cancellation, metadata concurrency and SD recovery tests')
