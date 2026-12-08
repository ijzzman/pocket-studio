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
            # Original abstract waveform / four sample-pad icon.
            if .08 <= a < .92 and .14 <= b < .64:
                bar = int((a-.08)/.84*24)
                height = .04 + .19 * abs(((bar*37)%19)-9)/9
                if abs(b-.39) <= height and ((a-.08)/.84*24)%1 < .65:
                    c = accent
            if .1 <= a < .9 and .72 <= b < .88:
                xx=(a-.1)/.8*4
                if .08<xx%1<.92:
                    c=gold if int(xx)==0 else inactive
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
