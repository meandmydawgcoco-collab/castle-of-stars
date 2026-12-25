"""check.py <build folder>: reads the converted objects back like the inspection tools read the game's own"""
import sys; from pathlib import Path; import numpy as np, oead, struct
R = Path(__file__).resolve().parents[2]; sys.path[:0] = [str(R / 'tools/smo_inspect'), str(R / 'tools/converters')]
from shapes import F, attrs, strides, words; import kcl
for z in sorted((R / 'build' / sys.argv[1] / 'romfs/ObjectData').glob('*.szs')):
    s = oead.Sarc(oead.yaz0.decompress(z.read_bytes())); f = F(bytes(s.get_file(z.stem + '.bfres').data)); b = f.b; buf = f.q(f.buf + 8); size = f.u(f.buf + 4); r = f.rlt
    assert b[r:r + 4] == b'_RLT' and f.u(r + 4) == r and f.u(0x1C) == len(b), 'end'
    secs = [struct.unpack_from('<QIIII', b, r + 16 + 24 * i) for i in range(5)]; ents = 16 + 24 * 5 + r; bad = 0
    for ptr, o, n, first, count in secs:
        for i in range(first, first + count):
            pos, sc, oc, pad = struct.unpack_from('<IHBB', b, ents + 8 * i)
            for a in range(sc):
                for c in range(oc): v = f.q(pos + 8 * (a * (oc + pad) + c)); bad += not (v == 0 or v < len(b))
    t = b.find(b'BNTX'); assert t % 4096 == 0 and b[t + f.u(t + 0x18):][:4] == b'_RLT' and secs[4][1] == t
    print(z.stem, len(b), 'sections', [(hex(o), hex(n)) for _, o, n, _, _ in secs], 'bad pointers', bad, 'files', [x.name for x in s.get_files()][:12])
    for i in range(f.ns):
        p = f.shp + 0x70 * i; v = f.q(p + 0x18); m = f.q(p + 0x20); n = f.u(v + 0x58); st, sz = strides(f, v); o = buf + f.u(v + 0x50)
        ix = np.frombuffer(b[buf + f.u(m + 0x20):][:2 * f.u(m + 0x2C)], '<u2'); assert ix.max() < n and o + sum(sz) <= buf + size and st[0] == 12
        P = np.frombuffer(b[o:o + sz[0]], '<f4').reshape(-1, 3); assert len(P) == n
        if n > 3: print('  ', f.st(f.q(p + 0x10)), n // 3, 'tris', P.min(0).round(), P.max(0).round())
