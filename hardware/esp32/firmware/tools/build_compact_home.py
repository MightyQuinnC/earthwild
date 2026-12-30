#!/usr/bin/env python3
"""Losslessly encode the original home bitmap using the existing pixel RLE."""
from pathlib import Path
import re,sys
src=Path(__file__).resolve().parents[1]/'ui/generated/home-room.inc'
a=src.read_text().split('{',1)[1].split('}',1)[0]
data=bytes(int(x,0) for x in re.findall(r'0x[0-9a-fA-F]+|\b\d+\b',a))
pixels=[data[i:i+2] for i in range(0,len(data),2)];out=bytearray();i=0
while i<len(pixels):
 run=1
 while i+run<len(pixels) and pixels[i+run]==pixels[i] and run<127:run+=1
 if run>=3:out.append(128|run);out.extend(pixels[i]);i+=run;continue
 start=i;i+=run
 while i<len(pixels) and i-start<127:
  if i+2<len(pixels) and pixels[i]==pixels[i+1]==pixels[i+2]:break
  i+=1
 out.append(i-start);out.extend(b''.join(pixels[start:i]))
# Verify byte-identical round trip before generating a build input.
check=bytearray();i=0
while i<len(out):
 tag=out[i];i+=1;n=tag&127
 if tag&128:check.extend(out[i:i+2]*n);i+=2
 else:check.extend(out[i:i+n*2]);i+=n*2
assert check==data
Path(sys.argv[1]).write_text('#include "asset_codec.hpp"\nstatic const unsigned char compactHomePixels[]={'+','.join(map(str,out))+'};\nstatic hearthwild::art::codec::Asset compactHome{compactHomePixels,sizeof(compactHomePixels),368,320,false};\n#define homeRoomImage (*hearthwild::art::codec::image(compactHome))\n')
print('Lossless home bitmap:',len(data),'->',len(out),'bytes')
# The inn keeps its original exterior; only its room is losslessly compressed.
inn=(src.parent/'inn-art.inc').read_text()
pattern=re.compile(r'(?:alignas\(4\)\s*)?(?:static\s+)?const\s+(?:unsigned char|uint8_t)\s+innRoomImagePixels\[\]\s*=\s*\{([0-9a-fA-FxX,\s]+)\};')
m=pattern.search(inn);assert m
data=bytes(int(x,0) for x in re.findall(r'0x[0-9a-fA-F]+|\b\d+\b',m[1]));pixels=[data[i:i+2] for i in range(0,len(data),2)];out=bytearray();i=0
while i<len(pixels):
 run=1
 while i+run<len(pixels) and pixels[i+run]==pixels[i] and run<127:run+=1
 if run>=3:out.append(128|run);out.extend(pixels[i]);i+=run;continue
 start=i;i+=run
 while i<len(pixels) and i-start<127:
  if i+2<len(pixels) and pixels[i]==pixels[i+1]==pixels[i+2]:break
  i+=1
 out.append(i-start);out.extend(b''.join(pixels[start:i]))
check=bytearray();i=0
while i<len(out):
 tag=out[i];i+=1;n=tag&127
 if tag&128:check.extend(out[i:i+2]*n);i+=2
 else:check.extend(out[i:i+n*2]);i+=n*2
assert check==data
inn=inn[:m.start()]+'static const unsigned char compactInnPixels[]={'+','.join(map(str,out))+'};'+inn[m.end():]
inn=re.sub(r'static const lv_image_dsc_t innRoomImage=.*?\(\);','static hearthwild::art::codec::Asset compactInn{compactInnPixels,sizeof(compactInnPixels),368,320,false};\n#define innRoomImage (*hearthwild::art::codec::image(compactInn))',inn)
Path(sys.argv[1]).with_name('compact-inn.inc').write_text(inn)
print('Lossless inn bitmap:',len(data),'->',len(out),'bytes')
