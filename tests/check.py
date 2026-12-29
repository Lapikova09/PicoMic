from pathlib import Path
import struct
import sys

src = Path("usb.c").read_text()
raw = src.split("config[]={")[1].split("}")[0]
cfg = bytes(int(x,0) for x in raw.split(","))
assert len(cfg) == int.from_bytes(cfg[2:4],"little") == 108
i = 0
while i < len(cfg):
    assert cfg[i] >= 2
    i += cfg[i]
assert i == 108 and cfg[92:99] == bytes([9,5,129,5,34,0,1])
assert cfg[81:89] == bytes([11,36,2,1,1,2,16,1])
assert int.from_bytes(cfg[89:92],"little") == 16000
print("USB descriptors OK")
if len(sys.argv) > 1:
    path = Path(sys.argv[1])
    data = path.read_bytes()
    assert data and len(data)%512 == 0
    image = bytearray()
    for k in range(len(data)//512):
        block = data[k*512:k*512+512]
        a,b,flags,addr,n,index,total,family = struct.unpack_from("<8I",block)
        assert (a,b)==(0x0a324655,0x9e5d5157)
        assert flags & 0x2000 and family == 0xe48bff56
        assert index == k and total*512 == len(data)
        assert addr == 0x10000000+len(image) and 0<n<=476
        assert block[-4:] == bytes.fromhex("30 6f b1 0a")
        image.extend(block[32:32+n])
    assert cfg in image
    for content in (image, (path.parent/"compile_commands.json").read_bytes()):
        assert b"arduino15" not in content.lower()
    print("RP2040 UF2 OK")
