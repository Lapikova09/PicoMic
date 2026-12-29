import struct
from pathlib import Path
src=Path("PicoMic.bin").read_bytes()
assert len(src)<2097152
stack,pc=struct.unpack_from("<II",src,256)
assert 0x20000000<stack<=0x20042000 and 0x10000100<=pc<0x10000000+len(src) and pc%2
n=(len(src)+255)//256
out=Path("PicoMic-SDK.uf2")
with out.open("wb") as f:
    for i in range(n):
        f.write(struct.pack("<8I",0x0a324655,0x9e5d5157,0x2000,0x10000000+256*i,256,i,n,0xe48bff56))
        f.write(src[i*256:i*256+256].ljust(476,b'\0'))
        f.write(struct.pack("<I",0x0ab16f30))
data=out.read_bytes()
assert b''.join(data[i+32:i+288] for i in range(0,len(data),512))==src.ljust(n*256,b'\0')
print(len(src),len(data),hex(stack),hex(pc))
