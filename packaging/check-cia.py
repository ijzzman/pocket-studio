"""Minimal structural validation; does not establish hardware compatibility."""
import struct
import sys
from pathlib import Path

p = Path(sys.argv[1])
size = p.stat().st_size
with p.open("rb") as f:
    h = f.read(32)
    assert len(h) == 32, "truncated CIA header"
    header, typ, ver, cert, ticket, tmd, meta, content = struct.unpack("<IHHIIIIQ", h)
    assert header == 0x2020, f"unexpected header length {header}"
    assert typ == 0 and ver == 0
    assert cert > 0 and ticket > 0 and tmd > 0 and content > 0
    align = lambda n: (n + 63) & ~63
    off = align(header)
    off = align(off + cert)
    off = align(off + ticket)
    off = align(off + tmd)
    assert off + content <= size, "truncated CIA content"
    f.seek(off+0x100)
    assert f.read(4) == b"NCCH", "expected unencrypted NCCH content"
print(f"CIA header and content bounds passed: {size} bytes")
