"""Release audit: stable old cache IDs, complete new art, bounded native cache."""
from pathlib import Path
import hashlib,json,struct,sys,tempfile
FW=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(FW/'tools'))
from build_graphics_store import build
sha=lambda b:hashlib.sha256(b).hexdigest()
old=(FW/'tests/fixtures/graphics-index-0135.bin').read_bytes()
assert sha(old)=='539f2630af2c1af2f43a5b0d6eda6b0bdf8e9c19dfb4e793b1175cd8d0756881'
assert len(old)==29376 and struct.unpack_from('<I',old,8)[0]==734
manifest=json.loads((FW/'ui/generated/chapter-two-manifest.json').read_text())
entries=manifest['entries'];assert manifest['schema']==1 and manifest['append_after']==734 and len(entries)==645
keys=set()
for e in entries:
 assert e['key'] not in keys;keys.add(e['key'])
 relative=Path(e['file']);assert not relative.is_absolute() and '..' not in relative.parts
 data=(FW/'ui/generated'/relative).read_bytes()
 assert len(data)==e['bytes']==e['width']*e['height']*(3 if e['alpha'] else 2)
 assert sha(data)==e['sha256'] and 0<len(data)<=1048576
 if e['alpha']:
  alpha=data[e['width']*e['height']*2:]
  assert any(alpha) and any(a==0 for a in alpha),'No genuine visible/transparent pixels'
with tempfile.TemporaryDirectory(prefix='earthwild-ch2-art-audit-') as temp:
 first=build(Path(temp));index=(Path(temp)/'graphics-index.bin').read_bytes()
 assert len(first['entries'])==1381 and index[:8]==old[:8] and index[12:len(old)]==old[12:]
 previous=(FW/'tests/fixtures/graphics-index-0142.bin').read_bytes()
 assert index[16:len(previous)]==previous[16:]
 for item in first['entries']:
  data=(Path(temp)/'blobs'/(item['sha256']+'.bin')).read_bytes()
  assert len(data)==item['size'] and sha(data)==item['sha256']
 second=build(Path(temp));assert first==second and index==(Path(temp)/'graphics-index.bin').read_bytes()
 cpp=(FW/'ui/generated/chapter-two-assets.cpp').read_text()
 assert 'static constexpr Meta catalog[]' in cpp
 assert 'codec::Asset chapterTwoAssets[' not in cpp,'No catalog-sized mutable RAM array'
 codec=(FW/'ui/asset_codec.hpp').read_text();assert 'runtime_bitmap_budget = 2801664u' in codec
print('PASS all645 appended art files, alpha/native encoding/hash checks, deterministic full1381 index and immutable released IDs1..734; fixed2.8MB pixel budget')
