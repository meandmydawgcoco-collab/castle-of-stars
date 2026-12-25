"""bfres.py <object>: an Odyssey model's shapes, vertex buffers, materials and textures (version 0.8, little endian)"""
import struct, sys
from pathlib import Path
import oead
R = (__import__('os').environ.get('SMO_ROMFS') and Path(__import__('os').environ['SMO_ROMFS']) or Path(__file__).resolve().parents[2] / 'external/dumps/smo/romfs') / 'ObjectData'
FMT = {0x201: 'u8', 0x20B: 'u8x4', 0x10B: 'n8x4', 0x20E: 's10x3', 0x112: 'n16x2', 0x212: 's16x2', 0x50A: 'f16', 0x512: 'f16x2', 0x515: 'f16x4', 0x517: 'f32x2', 0x518: 'f32x3', 0x519: 'f32x4', 0x109: 'n8x2', 0x209: 's8x2', 0x309: 'ui8x2', 0x30B: 'ui8x4', 0x302: 'ui8', 0x115: 'n16x4', 0x215: 's16x4'}
class F:
    def __init__(s, b):
        s.b = b; s.name = s.st(s.q(0x20)); s.rlt = s.u(0x18)
        s.model = s.q(0x28); s.buf = s.q(0x90)   # memory pool, buffer info
        m = s.model; s.vtx, s.shp, s.mat = s.q(m + 0x28), s.q(m + 0x30), s.q(m + 0x40)
        s.nv, s.ns, s.nm = struct.unpack_from('<3H', b, m + 0x68)
    def u(s, o): return struct.unpack_from('<I', s.b, o)[0]
    def h(s, o): return struct.unpack_from('<H', s.b, o)[0]
    def q(s, o): return struct.unpack_from('<Q', s.b, o)[0]
    def st(s, o): return s.b[o + 2:o + 2 + s.h(o)].decode() if o else None
def words(f, o, n): return ' '.join(f'{f.u(o + 4 * i):x}' for i in range(n))
if __name__ == '__main__':
    n = sys.argv[1]; b = bytes(oead.Sarc(oead.yaz0.decompress((R / f'{n}.szs').read_bytes())).get_file(n + '.bfres').data); f = F(b)
    print(f.name, len(b), 'model', hex(f.model), 'head words', words(f, 0x18, 48)); print('model words', words(f, f.model, 32))
    for k, (tag, start, count) in enumerate((('FVTX', f.vtx, f.nv), ('FSHP', f.shp, f.ns), ('FMAT', f.mat, f.nm))):
        i, seen = start, []
        while len(seen) < count: seen.append(i); i = b.find(tag.encode(), i + 4)
        size = seen[1] - seen[0] if count > 1 else 0x60; print(tag, count, 'at', hex(seen[0]), 'size', hex(size))
        for i in seen[:int(sys.argv[2]) if len(sys.argv) > 2 else 2]: print(' ', hex(i), words(f, i, min(size, 0xC0) // 4))
