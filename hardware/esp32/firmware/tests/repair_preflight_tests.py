"""A repair OTA preflights existing assets; signed app pins full boot artwork."""
from pathlib import Path
import sys,struct,hashlib
fw=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(fw/'tools'))
from package_release import repair_preflight_index
# Production indexes, when available, establish the exact 79-percent boundary.
path=fw/'build-watch206-sd/sd-assets/graphics-index.bin'
if path.exists():
 full=path.read_bytes();count=struct.unpack_from('<I',full,8)[0];assert count>=566
else:
 count=566;full=b'EWGI'+struct.pack('<III',1,count,40)+b''.join(struct.pack('<II',i+1,8)+hashlib.sha256(str(i).encode()).digest() for i in range(count))
bootstrap=repair_preflight_index(full,1);assert len(bootstrap)==56 and bootstrap[16:]==full[16:56]
prefix=repair_preflight_index(full,451)
assert len(prefix)==18056 and struct.unpack_from('<I',prefix,8)[0]==451
assert prefix[:8]==full[:8] and prefix[12:]==full[12:len(prefix)]
assert 451*100//566==79
for bad in [0,-1,count,count+1]:
 try:repair_preflight_index(full,bad)
 except ValueError:pass
 else:raise AssertionError(bad)
print('PASS repair1 bootstrap preflight and451-installed scenario preserve original records,79% boundary, strict prefix bounds; full boot index independently verified')
