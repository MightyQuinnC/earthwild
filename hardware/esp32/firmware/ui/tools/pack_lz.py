"""Lossless byte LZSS for the title bitmap: 8-token flag groups, 12-bit distance and 4-bit length minus three. No image resampling or palette changes."""
from collections import defaultdict,deque

def pack(raw):
    positions=defaultdict(deque); out=bytearray(); at=0
    while at<len(raw):
        flag_at=len(out);out.append(0);flags=0
        for bit in range(8):
            if at>=len(raw):break
            key=raw[at:at+3]; best=0;distance=0
            for prior in reversed(positions[key]):
                if at-prior>4095:break
                length=3
                while length<18 and at+length<len(raw) and raw[prior+length]==raw[at+length]:length+=1
                if length>best:best,distance=length,at-prior
                if best==18:break
            consumed=best if best>=3 else 1
            if best>=3:
                flags|=1<<bit;code=(distance<<4)|(best-3);out.extend((code&255,code>>8))
            else:out.append(raw[at])
            for pos in range(at,at+consumed):
                row=positions[raw[pos:pos+3]];row.append(pos)
                if len(row)>64:row.popleft()
            at+=consumed
        out[flag_at]=flags
    return bytes(out)

def unpack(encoded,size):
    out=bytearray();at=0
    while len(out)<size:
        flags=encoded[at];at+=1
        for bit in range(8):
            if len(out)==size:break
            if flags&(1<<bit):
                code=encoded[at]|encoded[at+1]<<8;distance=code>>4;length=(code&15)+3;at+=2
                assert distance and distance<=len(out) and len(out)+length<=size
                for _ in range(length):out.append(out[-distance])
            else:out.append(encoded[at]);at+=1
    assert at==len(encoded)
    return bytes(out)
