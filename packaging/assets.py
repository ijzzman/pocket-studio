"""Generate original minimal icon/banner artwork and silent HOME menu audio."""
from pathlib import Path
import struct
import zlib
import wave

out = Path("build/cia")
out.mkdir(parents=True, exist_ok=True)

def png(path, w, h):
    # Mint XOX grid on a dark blue-gray faceplate.
    bg = (20, 27, 33)
    accent = (162, 217, 191)
    inactive = (48, 61, 71)
    gold = (232, 187, 121)
    pixels = []
    for y in range(h):
        row = bytearray([0])
        for x in range(w):
            a, b = x/w, y/h
            c = bg
            if 0.1 <= a < .9 and .2 <= b < .8:
                xx, yy = (a-.1)/.8*8, (b-.2)/.6*4
                i, j = int(xx), int(yy)
                if .12 < xx-i < .88 and .12 < yy-j < .88:
                    c = accent if (i+j*3)%5 in (0,1) else inactive
                    if j == 3 and i%2 == 0:
                        c = gold
            row.extend(c)
        pixels.append(row)
    def chunk(t, data):
        return struct.pack(">I", len(data)) + t + data + struct.pack(">I", zlib.crc32(t+data)&0xffffffff)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR",struct.pack(">IIBBBBB",w,h,8,2,0,0,0)) + chunk(b"IDAT", zlib.compress(b"".join(pixels))) + chunk(b"IEND",b""))

png(out/"icon.png",48,48)
png(out/"banner.png",256,128)
with wave.open(str(out/"banner.wav"),"wb") as w:
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(22050)
    w.writeframes(b"\0"*22050)
