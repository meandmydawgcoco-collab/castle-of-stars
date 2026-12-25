"""Odyssey models from plain triangles. The template is the game's own Mario 64-style courtyard (PeachWorldCostumeRoom, read
from the player's copy): its materials are one texture times vertex colour. build() puts new triangles, textures, wrapping
and a new 21-letter name in it; its header keeps its layout, the vertex and texture data after it is written anew."""
import struct, sys
from pathlib import Path
import numpy as np, oead
from PIL import Image
ROOT = Path(__file__).resolve().parents[2]; sys.path.insert(0, str(ROOT / 'tools/smo_inspect')); from bfres import F
ROM = (__import__('os').environ.get('SMO_ROMFS') and Path(__import__('os').environ['SMO_ROMFS']) or ROOT / 'external/dumps/smo/romfs'); OLD = 'PeachWorldCostumeRoom'
OPAQUE = ['blue_tile', 'carpet', 'mc_roof', 'mg_grass', 'mg_stucco', 'mg_wall', 'mg_wood', 'tri_tile', 'mg_renga', 'star_plate']; GLASS = ['mg_window']
WRAP = {'wrap': 0, 'mirror': 1, 'clamp': 2}; HEAD = 0x33000

def template(): return oead.Sarc(oead.yaz0.decompress((ROM / f'ObjectData/{OLD}.szs').read_bytes()))
def align(n, a): return -(-n // a) * a

def pack_normals(n):
    q = np.clip(np.round(np.asarray(n) * 511), -511, 511).astype(np.int64) & 0x3FF
    return (q[:, 0] | q[:, 1] << 10 | q[:, 2] << 20).astype('<u4')

def swizzle(img):
    """RGBA8 pixels (h,w,4) -> block linear data, one GOB high blocks"""
    h, w = img.shape[:2]; W, H = align(w * 4, 64), align(h, 8); lin = np.zeros((H, W), np.uint8); lin[:h, :w * 4] = img.reshape(h, w * 4)
    x, y = np.meshgrid(np.arange(W), np.arange(H)); gob = (y // 8) * (W // 64) + x // 64
    at = gob * 512 + ((x % 64) // 32 * 256) + ((y % 8) // 2 * 64) + ((x % 32) // 16 * 32) + (y % 2 * 16) + x % 16
    out = np.zeros(W * H, np.uint8); out[at] = lin; return out.tobytes()

def build(name, parts):
    """parts: [{'glass': bool, 'image': PIL RGBA, 'wrap': (u, v), 'pos','nor','col','uv' arrays, 3 corners a triangle}]"""
    assert len(name) == len(OLD) and all(len(p['pos']) < 65536 for p in parts)
    b = bytearray(template().get_file(OLD + '.bfres').data); f = F(b); p32 = lambda o, *v: struct.pack_into(f'<{len(v)}I', b, o, *v); p64 = lambda o, v: struct.pack_into('<Q', b, o, v)
    mats = {f.st(f.q(f.mat + 0xB8 * k + 0x10)): k for k in range(f.nm)}; shape = {f.h(f.shp + 0x70 * i + 0x5E): f.shp + 0x70 * i for i in range(f.ns)}
    free = {False: list(OPAQUE), True: list(GLASS)}; use = {free[p['glass']].pop(0): p for p in parts}
    t = b.find(b'BNTX'); tex = {}; i = b.find(b'BRTI')
    while i >= 0: tex[f.st(t + struct.unpack_from('<Q', b, i + 0x60)[0])] = i; i = b.find(b'BRTI', i + 4)
    index, vertex, bx, info = b'', b'', [], bytes(b[f.rlt:]); images = {}
    for k, s in ((k, shape[k]) for k in mats.values()):
        part = use.get(next(n for n, v in mats.items() if v == k)); v = f.q(s + 0x18); m = f.q(s + 0x20)
        if part is None: P = np.zeros((3, 3)); N = np.tile([0, 1, 0], (3, 1)); C = np.full((3, 4), 255); U = np.zeros((3, 2))
        else: P, N, C, U = (np.asarray(part[x], float) for x in ('pos', 'nor', 'col', 'uv'))
        n = len(P); bx.append((s, v, m, n, len(index), P)); index += np.arange(n, dtype='<u2').tobytes(); index += b'\0' * (-len(index) % 8)
        data = {'_p0': (P.astype('<f4').tobytes(), 0x518, 12), '_n0': (pack_normals(N).tobytes(), 0x20E, 4), '_c0': (C.astype(np.uint8).tobytes(), 0x10B, 4), '_u0': (U.astype('<f4').tobytes(), 0x517, 8)}
        a = f.q(v + 0x10); start = len(vertex)
        for j in range(b[v + 0x54]):
            what = f.st(f.q(a + 16 * j)); raw, fmt, stride = data[what]; slot = f.h(a + 16 * j + 14); assert slot == j
            struct.pack_into('>H', b, a + 16 * j + 8, fmt); p32(f.q(v + 0x40) + 16 * slot, stride); p32(f.q(v + 0x38) + 16 * slot, len(raw))
            vertex += raw; vertex += b'\0' * (-len(vertex) % 8)
        p32(v + 0x50, start); p32(v + 0x58, n)
        if part is not None: images[k] = part
    index += b'\0' * (-len(index) % 4096)
    for s, v, m, n, at, P in bx:
        p32(v + 0x50, f.u(v + 0x50) + len(index)); p32(m + 0x20, at); p32(m + 0x28, 1, n, 0); sub, count = f.q(m), f.h(m + 0x34)
        for j in range(count): p32(sub + 8 * j, 0, n)
        struct.pack_into('<H', b, m + 0x34, 1)   # (two parts, one of them empty, draw nothing)
        lo, hi = P.min(0), P.max(0); c, e = (lo + hi) / 2, (hi - lo) / 2 + 1
        for j in range(count + 1): struct.pack_into('<6f', b, f.q(s + 0x40) + 24 * j, *c, *e)
        struct.pack_into('<f', b, f.q(s + 0x48), float(np.linalg.norm(P - c, axis=1).max()) + 1)
    # textures: 32 bit colour, the mips the template has or fewer
    data, T = b'', bytearray(b[t:t + 0x4000]); old = struct.unpack_from('<I', b, t + 0x18)[0]
    for n, o in tex.items():
        o -= t; part = next((images[k] for k in images if f.b[f.mat + 0xB8 * k + 0xA8] and f.st(f.q(f.q(f.mat + 0xB8 * k + 0x38))) == n), None); im = (part['image'] if part else Image.new('RGBA', (32, 32), (255, 0, 255, 255))).convert('RGBA')
        if part and part['glass']:                                      # (what is see-through is added to what lies behind: its colour as weak as itself)
            q = np.asarray(im).astype(float).copy(); v = float(np.asarray(part['col'], float)[:, 3].min()) / 255; q[:, :, 3] *= v if np.ptp(np.asarray(part['col'], float)[:, 3]) < 1 else 1; q[:, :, 3] = 255 * (1 - (1 - q[:, :, 3] / 255) ** 2.2); q[:, :, :3] *= (q[:, :, 3:] / 255) ** (1 / 2.2); im = Image.fromarray(q.round().astype(np.uint8), 'RGBA')
        most = struct.unpack_from('<H', T, o + 0x16)[0]; w, h = im.size; lv, at = [], 0; w2, h2 = w, h
        while len(lv) < most and w2 >= 4 and h2 >= 4:
            raw = swizzle(np.asarray(im.resize((w2, h2), Image.BOX) if lv else im)); lv.append((at, raw)); at += len(raw); w2, h2 = w2 // 2, h2 // 2
        ptr = struct.unpack_from('<Q', T, o + 0x70)[0]; base = 0x4000 + len(data); blob = b''.join(r for _, r in lv)
        for j in range(most): struct.pack_into('<Q', T, ptr + 8 * j, base + lv[min(j, len(lv) - 1)][0])
        struct.pack_into('<H', T, o + 0x16, len(lv)); struct.pack_into('<I', T, o + 0x1C, 0x0B06); struct.pack_into('<2I', T, o + 0x24, w, h); struct.pack_into('<I', T, o + 0x34, 0)
        struct.pack_into('<I', T, o + 0x50, len(blob)); struct.pack_into('<I', T, o + 0x54, 512); struct.pack_into('<I', T, o + 0x58, 0x05040302)
        data += blob + b'\0' * (-len(blob) % 512)
    tr = bytearray(b[t + old:t + struct.unpack_from('<I', b, t + 0x1C)[0]]); data += b'\0' * (-len(data) % 4096); rl = 0x4000 + len(data)
    struct.pack_into('<2I', T, 0x18, rl, rl + len(tr)); assert T[0x3FF0:0x3FF4] == b'BRTD'; struct.pack_into('<Q', T, 0x3FF8, 0x10 + len(data))
    struct.pack_into('<I', tr, 4, rl); struct.pack_into('<I', tr, 16 + 24 + 12, 0x10 + len(data)); bntx = bytes(T) + data + bytes(tr)
    return finish(f, b, name, index, vertex, bntx, images)

def finish(f, b, name, index, vertex, bntx, images):
    S = lambda o: bytes(b[o + 2:o + 2 + struct.unpack_from('<H', b, o)[0]]).decode()
    for k, part in images.items():                                     # which see-through thing is drawn first
        if 'order' in part:
            r = f.q(f.mat + 0xB8 * k + 0x18)
            for i in range(24):
                a, v = struct.unpack_from('<QQ', b, r + 24 * i)
                if S(a) == 'draw_priority': struct.pack_into('<i', b, v, part['order'])
    for k, part in images.items():
        s = f.q(f.mat + 0xB8 * k + 0x48); b[s], b[s + 1] = WRAP[part['wrap'][0]], WRAP[part['wrap'][1]]
    rl = bytearray(b[f.rlt:])
    old = 0x3C000; oldmid = bytes(b[0x3B000:0x3C000]); buf = index + vertex; buf += b'\0' * (-len(buf) % 4096)
    mid = HEAD + len(buf); tx = align(mid + 0x1000, 4096); end = align(tx + len(bntx), 4096)
    struct.pack_into('<I', b, f.buf + 4, len(buf))
    for o in range(0x20, HEAD, 8):
        v = f.q(o)
        if v == 0x3B000: struct.pack_into('<Q', b, o, mid)       # the memory pool
        elif v == old: struct.pack_into('<2Q', b, o, tx, len(bntx))   # the textures
    struct.pack_into('<I', b, 0x18, end); struct.pack_into('<I', b, 0x1C, end + len(rl))
    struct.pack_into('<I', rl, 4, end)
    for i, (o, n) in enumerate(((0, None), (HEAD, len(index)), (HEAD + len(index), len(vertex)), (mid, None), (tx, end - tx))):
        struct.pack_into('<I', rl, 16 + 24 * i + 8, o); n is not None and struct.pack_into('<I', rl, 16 + 24 * i + 12, n)
    out = bytes(b[:HEAD]) + buf + oldmid; out += b'\0' * (tx - len(out)) + bntx; out += b'\0' * (end - len(out)) + bytes(rl)
    return out.replace(OLD.encode(), name.encode())
