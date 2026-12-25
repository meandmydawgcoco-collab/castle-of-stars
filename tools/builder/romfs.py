"""romfs.py: files out of Odyssey's one big archive, as the PC port keeps it (extracted/romfs.bin)"""
import struct
from pathlib import Path
class Romfs:
    def __init__(s, p):
        s.f = open(p, 'rb'); h = struct.unpack('<10Q', s.f.read(80))
        if h[0] != 80 or h[3] < h[1] or h[8] > 1 << 28: raise ValueError('not an Odyssey archive')
        s.f.seek(h[3]); D = s.f.read(h[4]); s.f.seek(h[7]); F = s.f.read(h[8]); s.files = {}; todo = [(0, '')]
        while todo:
            o, path = todo.pop(); _, _, child, first, _, n = struct.unpack_from('<6I', D, o)
            while child != 0xFFFFFFFF: _, nx, _, _, _, l = struct.unpack_from('<6I', D, child); todo.append((child, path + D[child + 24:child + 24 + l].decode() + '/')); child = nx
            while first != 0xFFFFFFFF: _, nx, at, size, _, l = struct.unpack_from('<2I2Q2I', F, first); s.files[path + F[first + 32:first + 32 + l].decode()] = (h[9] + at, size); first = nx
    def read(s, n): a, z = s.files[n]; s.f.seek(a); return s.f.read(z)
    def unpack(s, out, want):
        n = 0
        for k in s.files:
            if want(k):
                p = Path(out) / k; n += 1
                if not (p.is_file() and p.stat().st_size == s.files[k][1]): p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(s.read(k))
        return n
