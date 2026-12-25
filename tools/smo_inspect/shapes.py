"""shapes.py <object>...: every shape with its material, vertex layout, counts and textures"""
import struct, sys; from pathlib import Path; sys.path.insert(0, str(Path(__file__).parent)); from bfres import *
def attrs(f, v):
    a, n = f.q(v + 0x10), f.b[v + 0x54]
    return [(f.st(f.q(a + 16 * i)), struct.unpack_from('>H', f.b, a + 16 * i + 8)[0], f.h(a + 16 * i + 12), f.h(a + 16 * i + 14)) for i in range(n)]
def strides(f, v): n = f.b[v + 0x55]; return [f.u(f.q(v + 0x40) + 16 * i) for i in range(n)], [f.u(f.q(v + 0x38) + 16 * i) for i in range(n)]
if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    for n in sys.argv[1:]:
        s = oead.Sarc(oead.yaz0.decompress((R / f'{n}.szs').read_bytes())); x = s.get_file(n + '.bfres')
        if not x: print(n, 'no model'); continue
        f = F(bytes(x.data)); b = f.b; print('=====', n, 'buffers at', hex(f.q(f.buf + 8)), 'info', hex(f.buf), words(f, f.buf, 8))
        for i in range(f.ns):
            p = f.shp + 0x70 * i; v = f.q(p + 0x18); m = f.q(p + 0x20); lods = b[p + 0x5E] if 0 else None
            mi = f.h(p + 0x5E); mat = f.mat + 0xB8 * mi
            tn = f.h(mat + 0xA8 + 0) ; print(f.st(f.q(p + 0x10)), '| mat', mi, f.st(f.q(mat + 0x10)), '| verts', f.u(v + 0x58), 'buf', hex(f.u(v + 0x50)), 'skin', b[v + 0x5C], 'strides/sizes', *strides(f, v), '| faces off', hex(f.u(m + 0x20)), 'prim', f.u(m + 0x24), 'fmt', f.u(m + 0x28), 'n', f.u(m + 0x2C), 'first', f.u(m + 0x30), 'sub', f.h(m + 0x34))
            print('    ', [(a, hex(t), o, bi) for a, t, o, bi in attrs(f, v)]); 
            print('     shp', words(f, p + 0x50, 8), '| mat', words(f, mat + 0x10, 42))
