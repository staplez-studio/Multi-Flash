#!/usr/bin/env python3
"""Joins launcher + adapter + USBi (+ the Staplez Studio OS, optional) into one flash image and checks it.
Usage: merge.py launcher.bin adapter.bin usbi.bin outdir [os.bin]
The OS image must be linked at 0x08010000 (64 KB region) with its vector table offset set to 0x10000."""
import struct, sys, os
L, A, U, out = sys.argv[1:5]
OSBIN = sys.argv[5] if len(sys.argv) > 5 else None
BASE = 0x08000000
REG = {"launcher": (0x08000000, 0x1000), "adapter": (0x08001000, 0x4000), "usbi": (0x08005000, 0xAC00), "os": (0x08010000, 0x10000)}
MODE_PAGE = 0x0800FC00
img = bytearray(b"\xFF" * ((0x08020000 if OSBIN else MODE_PAGE) - BASE))   # the mode page (0x0800FC00..0x0800FFFF) is never written
parts = {"launcher": open(L, "rb").read(), "adapter": open(A, "rb").read(), "usbi": open(U, "rb").read()}
if OSBIN: parts["os"] = open(OSBIN, "rb").read()
for name, data in parts.items():
    addr, size = REG[name]
    assert len(data) <= size, f"{name} is {len(data)} bytes, region holds {size}"
    sp, pc = struct.unpack_from("<II", data, 0)
    assert 0x20000000 <= sp <= 0x20005000, f"{name}: bad stack pointer {sp:#x}"
    assert addr <= pc < addr + size and pc & 1, f"{name}: bad reset vector {pc:#x}"
    assert addr % 0x200 == 0, f"{name}: vector table not 512-byte aligned"
    assert not (name != "os" and addr + len(data) > MODE_PAGE), f"{name} runs into the mode page"
    img[addr - BASE: addr - BASE + len(data)] = data
    print(f"{name:9s} {addr:#010x}  {len(data):6d} bytes of {size:6d}  SP={sp:#x} reset={pc:#x}")
# trim trailing padding
end = len(img)
while end > 0 and img[end - 1] == 0xFF: end -= 1
end = (end + 15) & ~15
img = img[:end]
os.makedirs(out, exist_ok=True)
tag = "pj26_all" if OSBIN else "pj26_dual"
open(os.path.join(out, tag + ".bin"), "wb").write(img)
def ihex(data, base):
    lines = []; ext = -1
    for off in range(0, len(data), 16):
        chunk = data[off:off + 16]
        if all(b == 0xFF for b in chunk): continue
        a = base + off
        if (a >> 16) != ext:
            ext = a >> 16
            r = bytes([2, 0, 0, 4, ext >> 8, ext & 255]); lines.append(":" + r.hex().upper() + "%02X" % ((-sum(r)) & 255))
        r = bytes([len(chunk), (a >> 8) & 255, a & 255, 0]) + bytes(chunk)
        lines.append(":" + r.hex().upper() + "%02X" % ((-sum(r)) & 255))
    r = bytes([4, 0, 0, 5]) + struct.pack(">I", BASE + 1)[0:0] + struct.pack(">I", struct.unpack_from("<I", data, 4)[0] & ~1)
    lines.append(":" + r.hex().upper() + "%02X" % ((-sum(r)) & 255))
    lines.append(":00000001FF")
    return "\n".join(lines) + "\n"
open(os.path.join(out, tag + ".hex"), "w").write(ihex(img, BASE))
print(f"image: {len(img)} bytes, ends at {BASE + len(img):#010x}; mode page {MODE_PAGE:#x} left untouched")
