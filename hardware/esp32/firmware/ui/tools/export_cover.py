#!/usr/bin/env python3
"""Convert the approved title PNG to a proportion-preserving watch bitmap."""
from pathlib import Path
from export_assets import png,convert
from pack_lz import pack,unpack
import hashlib,json,zlib
root=Path(__file__).resolve().parents[5]
image=png(root/'assets/title/earthwild-cover-chapter-1.png');width,height=image[:2]
if width*448>height*368:
 cropw=height*368//448;croph=height
else:
 cropw=width;croph=width*448//368
raw=convert(image,((width-cropw)//2,(height-croph)//2,cropw,croph),368,448,False,False)
assert len(raw)==368*448*2
out=Path(__file__).resolve().parents[1]/'generated/title-cover.inc'
encoded=pack(raw)
assert unpack(encoded,len(raw))==raw
lines=['// Generated lossless LZSS by export_cover.py. Decodes to the exact approved RGB565 pixels.','alignas(4) static const uint8_t titleCoverEncoded[]={']
lines += [','.join(str(v) for v in encoded[i:i+40])+',' for i in range(0,len(encoded),40)]
lines+=['};',f'static constexpr unsigned titleCoverChecksum={zlib.crc32(raw)}u;']
out.write_text('\n'.join(lines)+'\n')
(out.parent/'title-cover-manifest.json').write_text(json.dumps({'decoded_bytes':len(raw),'encoded_bytes':len(encoded),'decoded_sha256':hashlib.sha256(raw).hexdigest()},indent=2)+'\n')
print('Lossless title bitmap:',len(raw),'->',len(encoded),'bytes')
