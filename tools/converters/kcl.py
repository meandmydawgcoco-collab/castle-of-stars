"""Odyssey's collision files (.kcl, version 2, little endian): read(bytes) -> triangles, write(triangles) -> bytes.
A file is an octree over models; a model is points, normals, prisms (one a triangle: a corner, its plane, its edges'
planes and a length) and its own octree, whose leaves list the prisms near a cube."""
import struct
import numpy as np

HEAD = struct.Struct('<4sIII3f3f3II'); MODEL = struct.Struct('<4If3f3I3If'); PRISM = np.dtype([('len', '<f4'), ('pos', '<u2'), ('dir', '<u2'), ('n', '<u2', 3), ('attr', '<u2'), ('id', '<u4')])

def read(b):
    magic, octree, models, count, x0, y0, z0, x1, y1, z1, sx, sy, sz, total = HEAD.unpack_from(b)
    assert magic == b'\2\2\0\0', magic
    out = {'octree': octree, 'min': (x0, y0, z0), 'max': (x1, y1, z1), 'shift': (sx, sy, sz), 'total': total, 'models': []}
    for i in range(count):
        o = struct.unpack_from('<I', b, models + 4 * i)[0]
        if not o: out['models'].append(None); continue
        h = MODEL.unpack_from(b, o); p, n, r, t = (o + v for v in h[:4])
        pos = np.frombuffer(b[p:p + (n - p) // 12 * 12], '<f4').reshape(-1, 3); nor = np.frombuffer(b[n:n + (r - n) // 12 * 12], '<f4').reshape(-1, 3)
        pr = np.frombuffer(b[r:r + (t - r) // 20 * 20], PRISM)
        out['models'].append({'at': o, 'thickness': h[4], 'min': h[5:8], 'mask': h[8:11], 'shift': h[11:14], 'sphere': h[14], 'pos': pos, 'nor': nor, 'prisms': pr, 'tree': t, 'offsets': h[:4]})
    return out

def triangles(m):
    """each prism's three corners"""
    p, N, q = m['pos'], m['nor'], m['prisms']; A = p[q['pos']].astype(float)
    f, a, b, c = (N[i].astype(float) for i in (q['dir'], q['n'][:, 0], q['n'][:, 1], q['n'][:, 2])); L = q['len'][:, None].astype(float)
    ca, cb = np.cross(a, f), np.cross(b, f)
    B = A + cb * (L / np.einsum('ij,ij->i', cb, c)[:, None]); C = A + ca * (L / np.einsum('ij,ij->i', ca, c)[:, None])
    return np.stack([A, B, C], 1)

def leaves(b, m):
    """every leaf cube of a model's octree: (corner, size, prism indexes)"""
    sh = m['shift'][0]; size = 1 << sh; dims = [((~k) & 0xFFFFFFFF) + 1 for k in m['mask']]; cells = [max(1, d >> sh) for d in dims]; out = []
    def node(base, i, x, y, z, s):
        v = struct.unpack_from('<I', b, base + 4 * i)[0]
        if v & 0x80000000:
            at = base + (v & 0x7FFFFFFF) + 2; l = []
            while (e := struct.unpack_from('<H', b, at)[0]) != 0xFFFF: l.append(e); at += 2
            out.append(((x, y, z), s, l))
        else:
            for k in range(8): h = s // 2; node(base + v, k, x + (k & 1) * h, y + (k >> 1 & 1) * h, z + (k >> 2) * h, h)
    for z in range(cells[2]):
        for y in range(cells[1]):
            for x in range(cells[0]): node(m['tree'], x + cells[0] * (y + cells[1] * z), x * size, y * size, z * size, size)
    return out

def write(tris, attrs, thickness=40.0, most=24, least=32):
    """tris (n,3,3) with corners anticlockwise seen from the solid side, attrs (n,) attribute numbers. Slivers are left out."""
    from overlap import touch
    T = np.asarray(tris, float); at = np.asarray(attrs)
    cr = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); area = np.linalg.norm(cr, axis=1); keep = area > 1e-3
    T, at, f = T[keep], at[keep], cr[keep] / area[keep, None]; count = len(T); assert 0 < count < 0xFFFF, count
    unit = lambda v: v / np.linalg.norm(v, axis=1)[:, None]
    A, B, C = T[:, 0], T[:, 1], T[:, 2]; a, b, c = (unit(np.cross(e, f)) for e in (A - C, B - A, C - B))
    pos, pi = np.unique(A.astype('<f4'), axis=0, return_inverse=True)
    nor, ni = np.unique(np.concatenate([f, a, b, c]).astype('<f4') + 0.0, axis=0, return_inverse=True); ni = ni.reshape(4, -1); assert len(nor) < 0xFFFF
    P = np.zeros(count, PRISM); P['len'] = np.einsum('ij,ij->i', B - A, c); P['pos'] = pi.reshape(-1); P['dir'] = ni[0]; P['n'] = ni[1:].T; P['attr'] = at; P['id'] = np.arange(count)
    lo, hi = T.reshape(-1, 3).min(0) - thickness, T.reshape(-1, 3).max(0) + thickness
    bits = [max(6, int(np.ceil(np.log2(v)))) for v in hi - lo]; base = min(min(bits), 11); cells = [1 << k - base for k in bits]
    words, lists, fix = [0] * (cells[0] * cells[1] * cells[2]), {}, []
    def fill(slot, group, corner, size, near):
        half = size / 2; near = near[touch(T[near], lo + corner + half, half + thickness)]
        if len(near) <= most or size <= least: fix.append((slot, group, lists.setdefault(tuple(near.tolist()), len(lists)))); return
        g = len(words); words.extend([0] * 8); words[slot] = (g - group) * 4
        for k in range(8): fill(g + k, g, corner + np.array([k & 1, k >> 1 & 1, k >> 2]) * half, size // 2, near)
    everything = np.arange(count); size = 1 << base
    for z in range(cells[2]):
        for y in range(cells[1]):
            for x in range(cells[0]): fill(x + cells[0] * (y + cells[1] * z), 0, np.array([x, y, z], float) * size, size, everything)
    blob, start = b'', []
    for l in lists: start.append(len(blob)); blob += struct.pack(f'<{len(l) + 1}H', *l, 0xFFFF)
    for slot, group, l in fix: words[slot] = 0x80000000 | (4 * len(words) + start[l] - 4 * group - 2)
    tree = struct.pack(f'<{len(words)}I', *words) + blob; tree += b'\0' * (-len(tree) % 4)
    pb, nb, rb = pos.tobytes(), nor.tobytes(), P.tobytes(); o = [60, 60 + len(pb), 60 + len(pb) + len(nb), 60 + len(pb) + len(nb) + len(rb)]
    body = MODEL.pack(*o, thickness, *lo, *(0xFFFFFFFF << k & 0xFFFFFFFF for k in bits), base, bits[0] - base, bits[0] + bits[1] - 2 * base, 0.0) + pb + nb + rb + tree
    return HEAD.pack(b'\2\2\0\0', 56, 88, 1, *lo, *hi, *bits, count) + struct.pack('<8I', *[0x80000000] * 8) + struct.pack('<I', 92) + body

if __name__ == '__main__':
    import sys, oead
    from pathlib import Path
    R = (__import__('os').environ.get('SMO_ROMFS') and Path(__import__('os').environ['SMO_ROMFS']) or Path(__file__).resolve().parents[2] / 'external/dumps/smo/romfs') / 'ObjectData'
    for name in sys.argv[1:]:
        s = oead.Sarc(oead.yaz0.decompress((R / f'{name}.szs').read_bytes()))
        for f in s.get_files():
            if not f.name.endswith('.kcl'): continue
            b = bytes(f.data); k = read(b); print('==', f.name, len(b), {x: k[x] for x in ('octree', 'min', 'max', 'shift', 'total')}, 'top', [hex(v) for v in struct.unpack_from('<8I', b, k['octree'])])
            for m in k['models']:
                if not m: print('  none'); continue
                t = triangles(m); l = leaves(b, m); used = {i for x in l for i in x[2]}
                print('  model', {x: m[x] for x in ('at', 'offsets', 'thickness', 'min', 'shift', 'sphere')}, [hex(v) for v in m['mask']], len(m['prisms']), 'prisms, ids', m['prisms']['id'][:4], 'attr', sorted(set(m['prisms']['attr']))[:12])
                print('   corners', t.reshape(-1, 3).min(0).round(1), t.reshape(-1, 3).max(0).round(1), len(l), 'leaves, longest', max(len(x[2]) for x in l), 'indexes', min(used), max(used), 'smallest cube', min(x[1] for x in l))
