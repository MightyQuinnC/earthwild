"""Exercise real SD storage and metadata with synthetic files, never a watch."""
from pathlib import Path
import os,subprocess,tempfile
root=Path(__file__).resolve().parents[1]
assets=root/'build-sd-assets'
if not (assets/'sd-generated/graphics-index.hpp').is_file():
 raise SystemExit('Prepare the SD assets with tools/build_graphics_store.py first.')
env=dict(os.environ,EARTHWILD_SD_BLOBS=str(assets/'blobs'))
with tempfile.TemporaryDirectory(prefix='earthwild-art-retry-') as temp:
 for name in ['graphics_device','cached_art_boot','graphics_metadata']:
  exe=Path(temp)/name
  sources=[root/f'tests/{name}_tests.cpp',root/'runtime/graphics_store.cpp',root/'runtime/save_journal.cpp']
  if name!='graphics_metadata':sources.append(root/'runtime/graphics_device.cpp')
  subprocess.run(['clang++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-fsanitize=undefined','-pthread','-I'+str(root/'runtime'),'-I'+str(root/'tests/sd-fakes'),'-I'+str(assets),*map(str,sources),'-o',str(exe)],check=True)
  subprocess.run([str(exe)],check=True,env=env)
