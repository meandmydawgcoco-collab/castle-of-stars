"""title.py: our own title (tools/title/logo.png) in place of Odyssey's, big and small, and our own picture (tools/title/back.png) behind the menu and the loading screens in place of the red map -> build/<mod>/romfs/LayoutData"""
import struct, sys
from pathlib import Path
import numpy as np, oead
from PIL import Image
sys.path.insert(0, str(Path(__file__).parent)); import smomodel, starpics
ROOT = Path(__file__).resolve().parents[2]; ROM = (__import__('os').environ.get('SMO_ROMFS') and Path(__import__('os').environ['SMO_ROMFS']) or ROOT / 'external/dumps/smo/romfs') / 'LayoutData'; BNTX = 'timg/__Combined.bntx'
def sarc(b): b = bytes(b); return oead.Sarc(oead.yaz0.decompress(b) if b[:4] == b'Yaz0' else b)
def picture(b, im, name=None, size=None):
    """a BNTX -> the same with this picture for the one of that name (or its only one), 32 bit colour, its data behind the others'"""
    b = bytearray(b); i = b.find(b'BRTI'); d = b.find(b'BRTD'); base = d + 16
    def called(i): o = struct.unpack_from('<Q', b, i + 0x60)[0]; return b[o + 2:o + 2 + struct.unpack_from('<H', b, o)[0]].decode()
    alone = b.find(b'BRTI', i + 4) < 0; assert alone or name
    while name and called(i) != name: i = b.find(b'BRTI', i + 4); assert i >= 0, name
    w, h = struct.unpack_from('<2I', b, i + 0x24); (w, h) = size or (w, h); struct.pack_into('<2I', b, i + 0x24, w, h); im = im.convert('RGBA'); im = im if im.size == (w, h) else im.resize((w, h), Image.LANCZOS); rl, end = struct.unpack_from('<2I', b, 0x18); ptr = struct.unpack_from('<Q', b, i + 0x70)[0]
    old = b'' if alone else bytes(b[base:rl]); old += b'\0' * (-len(old) % 4096); raw = smomodel.swizzle(np.asarray(im)); raw += b'\0' * (-len(raw) % 512); data = old + raw; data += b'\0' * (-len(data) % 4096)
    struct.pack_into('<Q', b, ptr, base + len(old)); struct.pack_into('<H', b, i + 0x16, 1); struct.pack_into('<I', b, i + 0x1C, 0x0B06); struct.pack_into('<I', b, i + 0x34, 0); struct.pack_into('<I', b, i + 0x50, len(raw)); struct.pack_into('<I', b, i + 0x54, 512); struct.pack_into('<I', b, i + 0x58, 0x05040302)
    tail = bytearray(b[rl:end]); n = base + len(data); struct.pack_into('<2I', b, 0x18, n, n + len(tail)); struct.pack_into('<Q', b, d + 8, 16 + len(data)); struct.pack_into('<I', tail, 4, n); assert struct.unpack_from('<I', tail, 16 + 24 + 8)[0] == d, 'another table'; struct.pack_into('<I', tail, 16 + 24 + 12, 16 + len(data)); return bytes(b[:base]) + data + bytes(tail)
def blocks(b):
    q = 0x14
    while q < len(b) - 8: z = struct.unpack_from('<I', b, q + 4)[0]; yield bytes(b[q:q + 4]), q, z; q += max(z, 8)
MAP = ('PicMapCap', 'PicMapScreen')
def colours(b):
    """the map was grey, painted between two reds: ours has its own colours"""
    b = bytearray(b); n = 0
    for k, q, z in blocks(b):
        if k != b'mat1': continue
        for j in range(struct.unpack_from('<H', b, q + 8)[0]):
            m = q + struct.unpack_from('<I', b, q + 12 + 4 * j)[0]
            if bytes(b[m:m + 28]).split(b'\0')[0] == b'PicLight': b[m + 40:m + 44] = bytes((255, 150, 80, 0x38)); n += 1          # (its glow)
            if bytes(b[m:m + 28]).split(b'\0')[0].decode() in MAP: b[m + 36:m + 39] = b'\0\0\0'; b[m + 40:m + 43] = b'\xff\xff\xff'; n += 1
    return bytes(b), n
def still(b):
    """the map turned about slowly: ours stands"""
    b = bytearray(b); n = 0
    for k, q, z in blocks(b):
        if k != b'pai1': continue
        ne = struct.unpack_from('<H', b, q + 14)[0]; eo = struct.unpack_from('<I', b, q + 16)[0]
        for j in range(ne):
            e = q + struct.unpack_from('<I', b, q + eo + 4 * j)[0]
            if bytes(b[e:e + 28]).split(b'\0')[0].decode() not in MAP: continue
            for g in range(b[e + 28]):
                go = e + struct.unpack_from('<I', b, e + 32 + 4 * g)[0]
                if b[go:go + 4] != b'FLTS': continue
                for c in range(b[go + 4]):
                    co = go + struct.unpack_from('<I', b, go + 8 + 4 * c)[0]
                    if b[co + 1] != 2: continue
                    kn = struct.unpack_from('<H', b, co + 4)[0]; ko = co + struct.unpack_from('<I', b, co + 8)[0]; n += 1
                    for i in range(kn): struct.pack_into('<2f', b, ko + 12 * i + 4, 0, 0)
    return bytes(b), n
def logo_at(b, x, y, k):
    b = bytearray(b)
    for t, q, z in blocks(b):
        if t == b'prt1' and bytes(b[q + 12:q + 36]).split(b'\0')[0] == b'ParLogo': struct.pack_into('<2f', b, q + 0x2c, x, y); struct.pack_into('<2f', b, q + 0x44, k, k)
    return bytes(b)
def change(n, out, pictures={}, size=None, logo=None):
    o = sarc((ROM / f'{n}.szs').read_bytes()); raw = bytes(o.get_file('layout.lyarc').data); l = sarc(raw); w = oead.SarcWriter.from_sarc(l); w.add_alignment_requirement('bntx', 0x1000); did = [0, 0]
    for f in l.get_files():
        if f.name == BNTX and pictures:
            b = bytes(f.data)
            for k, im in pictures.items(): b = picture(b, im, k, size or (n == 'CounterLife' and im.size))
            w.files[f.name] = b
        elif f.name.endswith('.bflyt'): b, c = colours(f.data); did[0] += c; b = logo_at(b, *logo) if logo else looks(b) if n == 'CounterLife' else b; b != bytes(f.data) and w.files.__setitem__(f.name, b)
        elif f.name == 'anim/CounterLife_Gauge.bflan': w.files[f.name] = gauge(f.data)
        elif f.name.endswith('.bflan'): b, c = still(f.data); did[1] += c; c and w.files.__setitem__(f.name, b)
    inner = w.write()[1]; q = oead.SarcWriter.from_sarc(o); q.add_alignment_requirement('lyarc', 0x2000); q.files['layout.lyarc'] = oead.yaz0.compress(inner) if raw[:4] == b'Yaz0' else inner; (out / 'LayoutData' / f'{n}.szs').write_bytes(oead.yaz0.compress(q.write()[1])); print(n, 'materials', did[0], 'stilled', did[1])
def ring(parts=8, n=512):
    """the health ring cut in eight for Mario 64's eight (Odyssey's has three), drawn anew at four times its size: middle of the picture, 40 and 31 of 128 from it, 2.6 between the parts"""
    k = 128 / n; y, x = (np.mgrid[0:n, 0:n] + .5) * k - 64; r = np.hypot(x, y); a = np.clip((40 - r) / k + .5, 0, 1) * np.clip((r - 31) / k + .5, 0, 1); w = 2 * np.pi / parts; t = np.arctan2(x, -y); off = np.abs(np.sin((t + w / 2) % w - w / 2) * r)
    a *= np.clip((off - 1.3) / k + .5, 0, 1); im = np.full((n, n, 4), 255, np.uint8); im[..., 3] = np.round(a * 255); return Image.fromarray(im)
METER = 9                                                                                  # (the health display's two looks are one line of 0 to 17: 0 to 8 Odyssey's ring, 9 to 17 Mario 64's meter with 0 to 8; hook.h says which)
def meter(n=256):
    """Mario 64's power meter from the player's ROM, its nine states in three rows of three"""
    sys.path.insert(0, str(ROOT / 'tools/sm64_extract')); from model import SRC
    parts = ('left_side', 'right_side', 'one_segment', 'two_segments', 'three_segments', 'four_segments', 'five_segments', 'six_segments', 'seven_segments', 'full'); z, all_ = starpics.together([SRC / f'actors/power_meter/power_meter_{k}.rgba16.png' for k in parts]); at = dict(zip(parts, all_)).__getitem__; im = Image.new('RGBA', (3 * n, 3 * n)); base = Image.new('RGBA', (64 * z, 64 * z)); base.paste(at('left_side'), (0, 0)); base.paste(at('right_side'), (32 * z, 0))
    for i, k in enumerate((None, 'one_segment', 'two_segments', 'three_segments', 'four_segments', 'five_segments', 'six_segments', 'seven_segments', 'full')):
        c = base.copy(); k and c.alpha_composite(at(k), (16 * z, 16 * z)); a = np.asarray(c).astype(float); a[..., :3] *= a[..., 3:] / 255          # (made larger with the colours weighed by what is there: no dark rim)
        b = np.stack([np.asarray(Image.fromarray(a[..., j].astype(np.float32)).resize((n - 8, n - 8), Image.BICUBIC)) for j in range(4)], -1); b[..., :3] /= np.maximum(b[..., 3:], 1) / 255; im.paste(Image.fromarray(np.clip(b, 0, 255).astype(np.uint8)), (i % 3 * n + 4, i // 3 * n + 4))
    return im
def looks(b):
    """bflyt: the hidden shadow PicSh becomes the meter; the ring's group gets every pane that comes and goes"""
    b = bytearray(b); out = bytearray(b[:0x14])
    for k, q, z in blocks(bytes(b)):
        s = bytearray(b[q:q + z])
        if k == b'mat1':
            for j in range(struct.unpack_from('<H', s, 8)[0]):
                m = struct.unpack_from('<I', s, 12 + 4 * j)[0]
                if bytes(s[m:m + 28]).split(b'\0')[0] == b'PicSh': s[m + 40:m + 44] = b'\xff' * 4; s[m + 46:m + 48] = bytes((4, 4)); struct.pack_into('<5f', s, m + 48 + 0, 0, 0, 0, 1, 1)
        if k == b'pic1' and bytes(s[12:36]).split(b'\0')[0] == b'PicSh': s[8] |= 1; s[10] = 255; struct.pack_into('<2f', s, 0x4c, 128, 128); struct.pack_into('<8f', s, 0x68, 0, 0, 1 / 3, 0, 0, 1 / 3, 1 / 3, 1 / 3)
        if k == b'grp1' and bytes(s[8:41]).split(b'\0')[0] == b'Gauge': names = ('PicLifeR', 'PicLifeL', 'PicSh', 'PicShTest', 'PicIcon', 'TxtLife'); s = bytearray(b[q:q + 44]); struct.pack_into('<H', s, 42, len(names)); s += b''.join(n.encode().ljust(24, b'\0') for n in names); struct.pack_into('<I', s, 4, len(s))
        out += s
    struct.pack_into('<I', out, 12, len(out)); return bytes(out)
def curves(entries, frames, head):
    """bflan from entries [(pane or material, kind, tag, [(index, target, type, keys)])]"""
    body = bytearray(b'pai1' + struct.pack('<IHBBHHI', 0, frames, 0, 0, 0, len(entries), 20) + bytes(4 * len(entries)))
    for j, (name, kind, tag, cs) in enumerate(entries):
        struct.pack_into('<I', body, 20 + 4 * j, len(body)); c = bytearray(tag + struct.pack('<BBH', len(cs), 0, 0) + bytes(4 * len(cs)))
        for i, (ix, tg, ty, ks) in enumerate(cs): struct.pack_into('<I', c, 8 + 4 * i, len(c)); c += struct.pack('<BBBBHHI', ix, tg, ty, 0, len(ks), 0, 12) + b''.join(struct.pack('<fHH', f, v, 0) if ty == 1 else struct.pack('<3f', f, *v) for f, v in ks)
        body += name.encode().ljust(28, b'\0') + struct.pack('<BBHI', 1, kind, 0, 36) + c
    struct.pack_into('<I', body, 4, len(body)); head = bytearray(head); struct.pack_into('<H', head, 0x14 + 26, 250 + frames); out = head + body; struct.pack_into('<I', out, 12, len(out)); return bytes(out)
def gauge(b):
    """CounterLife_Gauge anew. The game shows frame = length - length * health / most, full first: 100 frames a health, so the meter is at 0 (full) to 800 and the ring at 900 to 1700"""
    H = 100; k = 8 * H / 150; o = METER * H; e = o - H / 2; end = (METER + 8) * H; b = bytes(b); pat = struct.unpack_from('<I', b, 0x14 + 4)[0]; h = lambda *v: [(o + f * k, (a, s / k)) for f, a, s in v]; E = []
    for n in 'LR':
        E.append(('PicLife' + n, 1, b'FLMC', [(0, 4, 2, h((0, 0, 0), (50, 255, 0), (100, 240, 0))), (0, 5, 2, h((50, 255, 0), (100, 0, 0))), (0, 6, 2, h((50, 0, 0), (100, 5, 0)))]))
        E.append(('PicLife' + n, 1, b'FLTS', [(2, 2, 2, h((0, -90, 2.4), (75, 90, 2.4), (75, 90, 0)) if n == 'L' else h((75, 90, 0), (75, 90, 2.4), (150, 270, 2.4)))]))
    def steps(f): return [y for i in range(9) for y in (((i - .5) * H if i else 0., (f(8 - i), 0.)), ((i + .5) * H - .01, (f(8 - i), 0.)))]
    E.append(('PicSh', 1, b'FLTS', [(0, 0, 2, steps(lambda i: i % 3 / 3)), (0, 1, 2, steps(lambda i: i // 3 / 3))]))
    for n in ('PicLifeL', 'PicLifeR', 'PicIcon', 'TxtLife', 'PicShTest', 'PicSh'): E.append((n, 0, b'FLVI', [(0, 0, 1, [(0., int(n == 'PicSh')), (e, int(n != 'PicSh'))])]))
    return curves(E, end, b[:0x14 + pat])
def atlas():
    """for the counter of lives and the star select (starpics.py), first 256x128 of it: Mario's face from the player's ROM on the left, on the right the box behind the talks (white; the layout colours it)"""
    sys.path.insert(0, str(ROOT / 'tools/sm64_extract')); from model import SRC
    f = starpics.picture(SRC / 'textures/segment2/segment2.05A00.rgba16.png').resize((112, 112), Image.BICUBIC); im = Image.new('RGBA', (256, 128)); im.paste(f, (8, 8)); im.paste((255, 255, 255, 255), (130, 2, 254, 126)); from PIL import ImageDraw; a = Image.new('L', (224, 224)); ImageDraw.Draw(a).polygon([(48, 28), (184, 112), (48, 196)], fill=255); b = Image.new('RGBA', (28, 28), (255, 255, 255, 0)); b.putalpha(a.resize((28, 28), Image.LANCZOS)); im.paste(b, (227, 99)); a = Image.new('L', (224, 224)); ImageDraw.Draw(a).polygon([(8, 8), (216, 112), (8, 216)], fill=255); b = Image.new('RGBA', (28, 28), (255, 255, 255, 0)); b.putalpha(a.resize((28, 28), Image.LANCZOS)); im.paste(b, (227, 1)); return starpics.sheet(im)
SELECT_TEXT = [f'TxtSelN{i}' for i in range(6)] + ['TxtSelAct', 'TxtSelCourse', 'TxtSelNo']
def select(pane, pic, text, n0, white):
    """Mario 64's star select as a page of its own (hook.h, page_now, fills and moves it): white, the stars, each one's number, the star's name, the course's sign and name. Places as in the original, three times as large"""
    def txt(n, x, y, wd, ht, size, col):
        s = bytearray(text); s[8] |= 1; s[12:36] = n.encode().ljust(24, b'\0'); struct.pack_into('<10f', s, 0x2c, x, y, 0, 0, 0, 0, 1, 1, wd, ht); struct.pack_into('<2H', s, 0x58, n0 + 3, 2); s[0x5c] = 0; s[0x5d] = 2; s[0x68:0x70] = bytes(col) * 2; k = size / struct.unpack_from('<f', s, 0x70)[0]; w, h = struct.unpack_from('<2f', s, 0x70); struct.pack_into('<2f', s, 0x70, w * k, h * k); return bytes(s)
    A = starpics.AT; O = [pic('PicSelBack', n0 + 1, 0, 0, 1700, 1000, white)]; black = (0, 0, 0, 255)
    for i in range(6): O += [pic(f'PicSelG{i}', n0, 0, 0, 96, 96, starpics.uv(A['gold'])), pic(f'PicSelB{i}', n0, 0, 0, 96, 96, starpics.uv(A['blue'])), txt(f'TxtSelN{i}', 0, 0, 60, 50, 34, black)]
    O += [pic(f'PicSelRG{i}', n0, 0, 0, 96, 96, starpics.uv(A['gold'] + i)) for i in range(starpics.GOLD)] + [pic(f'PicSelRB{i}', n0, 0, 0, 96, 96, starpics.uv(A['blue'] + i)) for i in range(starpics.BLUE)]
    O += [pic(f'PicSelH{i}', n0, 0, 0, 96, 96, starpics.uv(A['gold'] + i)) for i in range(starpics.GOLD)]          # (the star for a hundred coins, small beside the score, once he has it)
    O += [txt('TxtSelAct', 0, 78, 1200, 60, 38, black), pic('PicSelSign', n0, 0, -110, 190, 190, starpics.uv(A['sign'], 5)), txt('TxtSelNo', 0, -122, 120, 70, 52, (255, 255, 255, 255)), txt('TxtSelCourse', 0, -262, 1200, 50, 32, black)]
    return [pane('Select', 0, 0, 30, 40, 0), b'pas1' + struct.pack('<I', 8)] + O + [b'pae1' + struct.pack('<I', 8)]
def aim(pane, pic, n0):
    """the cross in the cannon (render_hud_cannon_reticle; hook.h, aim_now, shows it): four triangles of 8 by 16 points around the middle, dark grey (8: Odyssey counts light evenly, on the screen it is the 50 of the original), three times as large"""
    SW, SH = starpics.SIZE; uv = (228 / SW, 2 / SH, 254 / SW, 28 / SH); O = []          # (atlas(): the triangle in the white box's upper corner)
    for i, (x, y, turn) in enumerate(((-48, 0, 0), (48, 0, 180), (0, -48, 90), (0, 48, -90))): q = bytearray(pic(f'PicAim{i}', n0 + 1, x, y, 24, 48, uv, 180, turn)); q[0x54:0x64] = bytes((8, 8, 8, 255)) * 4; O.append(bytes(q))
    return [pane('Aim', 0, 0, 30, 40, 0), b'pas1' + struct.pack('<I', 8)] + O + [b'pae1' + struct.pack('<I', 8)]
SET_ROWS = 10; SET_TEXT = [f'TxtSet{k}{i}' for i in range(SET_ROWS) for k in 'LR'] + ['TxtSetTitle', 'TxtSetHelp']
def settings(pane, pic, text, n0, white):
    """the player's choices as a page inside the game (hook.h, set_now, fills it; director.c, setting, moves in it): a dark board, a bar behind the chosen line, on every line what it is about and what is chosen"""
    def txt(n, x, y, wd, ht, size, col, side):
        s = bytearray(text); s[8] |= 1; s[12:36] = n.encode().ljust(24, b'\0'); struct.pack_into('<10f', s, 0x2c, x, y, 0, 0, 0, 0, 1, 1, wd, ht); struct.pack_into('<2H', s, 0x58, n0 + 3, 2); s[0x5c] = side; s[0x5d] = (2, 1)[side]; s[0x68:0x70] = bytes(col) * 2; k = size / struct.unpack_from('<f', s, 0x70)[0]; w, h = struct.unpack_from('<2f', s, 0x70); struct.pack_into('<2f', s, 0x70, w * k, h * k); return bytes(s)
    W = (255, 255, 255, 255); gold = (255, 214, 70, 255); O = [pic('PicSetBack', n0 + 2, 0, 0, 1200, 700, white, 235), pic('PicSetBar', n0 + 1, 0, 0, 1170, 50, white, 60), txt('TxtSetTitle', 0, 312, 1000, 56, 40, gold, 0)]
    for i in range(SET_ROWS): O += [txt(f'TxtSetL{i}', -300, 248 - 52 * i, 550, 50, 33, W, 1), txt(f'TxtSetR{i}', 288, 248 - 52 * i, 540, 50, 33, W, 0)]
    SW, SH = starpics.SIZE; A = [pic(n, n0 + 1, 0, 0, 26, 26, (228 / SW, 100 / SH, 254 / SW, 126 / SH)) for n in ('PicSetLess', 'PicSetMore')]          # (atlas(): a small arrow in the white box's corner; the font has none)
    return [pane('Set', 0, 0, 30, 40, 0), b'pas1' + struct.pack('<I', 8)] + O + A + [txt('TxtSetHelp', 0, -304, 1160, 42, 28, (190, 200, 230, 255), 0), b'pae1' + struct.pack('<I', 8)]
def talk(o):
    """CounterCollectCoin, Odyssey's counter of a kingdom's own coins, becomes the counter of Mario's lives and holds the box in which Mario 64's people talk (hook.h fills it)"""
    t = bytes(sarc(bytes(sarc((ROM / 'TalkMessage.szs').read_bytes()).get_file('layout.lyarc').data)).get_file('blyt/TalkMessage.bflyt').data); T = {(k, bytes(t[q + 12:q + 36]).split(b'\0')[0]): bytes(t[q:q + z]) for k, q, z in blocks(t)}; tm = next(bytes(t[q:q + z]) for k, q, z in blocks(t) if k == b'mat1')
    def mats(m): n = struct.unpack_from('<H', m, 8)[0]; at = [struct.unpack_from('<I', m, 12 + 4 * i)[0] for i in range(n)] + [len(m)]; return [bytearray(m[at[i]:at[i + 1]]) for i in range(n)]
    def called(m, n): m = bytearray(m); m[:28] = n.encode().ljust(28, b'\0'); return m
    raw = bytes(o.get_file('layout.lyarc').data); l = sarc(raw); w = oead.SarcWriter.from_sarc(l); w.add_alignment_requirement('bntx', 0x1000); name = 'blyt/CounterCollectCoin.bflyt'; b = bytes(l.get_file(name).data); w.files[BNTX] = picture(bytes(l.get_file(BNTX).data), atlas(), 'CmLineCorner^s', starpics.SIZE); out = bytearray(b[:0x14]); extra = 0; line = None
    def pane(n, x, y, wd, ht, on=1): s = bytearray(first); s[8] = s[8] & ~1 | on; s[12:36] = n.encode().ljust(24, b'\0'); struct.pack_into('<10f', s, 0x2c, x, y, 0, 0, 0, 0, 1, 1, wd, ht); return bytes(s)
    def pic(n, mat, x, y, wd, ht, uv, alpha=255, turn=0):
        s = bytearray(pic0); s[8] |= 1; s[10] = alpha; s[12:36] = n.encode().ljust(24, b'\0'); struct.pack_into('<10f', s, 0x2c, x, y, 0, 0, 0, turn, 1, 1, wd, ht); u0, v0, u1, v1 = uv; s[0x54:0x64] = b'\xff' * 16; struct.pack_into('<H', s, 0x64, mat); struct.pack_into('<8f', s, 0x68, u0, v0, u1, v0, u0, v1, u1, v1); return bytes(s)
    B_ = [(k, bytes(b[q:q + z])) for k, q, z in blocks(b)]; first = next(s for k, s in B_ if k == b'pan1' and s[12:36].split(b'\0')[0] == b'Capture00'); pic0 = next(s for k, s in B_ if k == b'pic1'); skip = 0
    M = mats(next(s for k, s in B_ if k == b'mat1')); n0 = len(M); line = next(m for m in M if bytes(m[:28]).split(b'\0')[0] == b'WinLineLT'); words = mats(tm)[struct.unpack_from('<H', T[b'txt1', b'TxtMessage'], 0x58)[0]]
    face = called(line, 'PicMario'); white = called(line, 'PicWhite'); dark = called(line, 'PicTalk'); dark[36:40] = bytes((10, 12, 30, 0)); dark[40:44] = bytes((10, 12, 30, 255)); M += [face, white, dark, called(words, 'TxtTalk')]          # (black and white: what the picture's black and white become)
    SW, SH = starpics.SIZE; W = (160 / SW, 32 / SH, 224 / SW, 96 / SH); page = aim(pane, pic, n0) + select(pane, pic, T[b'txt1', b'TxtMessage'], n0, W) + settings(pane, pic, T[b'txt1', b'TxtMessage'], n0, W); deep = 0
    for k, s in B_:
        nm = s[12:36].split(b'\0')[0]
        if k == b'mat1': h = bytearray(b'mat1' + bytes(4) + struct.pack('<HH', len(M), 0) + bytes(4 * len(M))); [(struct.pack_into('<I', h, 12 + 4 * i, len(h)), h.extend(m)) for i, m in enumerate(M)]; s = bytes(h)
        if k == b'fnl1': f = [b'NumberFont26.bffnt', b'PictureFont80.bffnt', b'MessageFont38.bffnt']; h = bytearray(b'fnl1' + bytes(4) + struct.pack('<HH', 3, 0)); at = 12; h += b''.join(struct.pack('<I', at + sum(len(x) + 1 for x in f[:i])) for i in range(3)) + b''.join(x + b'\0' for x in f); h += b'\0' * (-len(h) % 4); s = bytes(h)
        if k == b'pic1' and nm in (b'PicCaptureUse00', b'PicCaptureUse01'): s = bytearray(s); s[8] &= ~1; s = bytes(s)          # (the coin of the kingdom and its shadow)
        if k == b'wnd1' and nm == b'WinLine': s = pic('PicWhite', n0 + 1, *struct.unpack_from('<2f', s, 0x2c), 122, 5, W)
        if k == b'pic1' and nm == b'PicCaptureUse00': out += pic('PicMario', n0, 25, 2, 46, 46, (8 / SW, 8 / SH, 120 / SW, 120 / SH)); extra += 1          # (before it: the settings behind a piece belong to it)
        if k == b'pas1': deep += 1
        if k == b'pae1':
            deep -= 1
            if not deep:                                                               # (the root's last child: over the counter)
                for y in page: out += y; extra += 1
        s = bytearray(s); struct.pack_into('<I', s, 4, len(s)); out += s
        if k == b'pas1' and not skip:                                                  # (the root's first child)
            skip = 1; x = bytearray(T[b'txt1', b'TxtMessage']); x[12:36] = b'TxtTalk'.ljust(24, b'\0'); struct.pack_into('<10f', x, 0x2c, 0, 0, 0, 0, 0, 0, 1, 1, 660, 230); struct.pack_into('<2H', x, 0x58, n0 + 3, 2)
            for y in (pane('Talk', 0, -205, 30, 40, 0), b'pas1' + struct.pack('<I', 8), pic('PicTalk', n0 + 2, 0, 0, 700, 270, W, 215), bytes(x), b'pae1' + struct.pack('<I', 8)): out += y; extra += 1
    struct.pack_into('<I', out, 12, len(out)); struct.pack_into('<H', out, 16, struct.unpack_from('<H', b, 16)[0] + extra); w.files[name] = bytes(out); inner = w.write()[1]; q = oead.SarcWriter.from_sarc(o); q.add_alignment_requirement('lyarc', 0x2000); q.files['layout.lyarc'] = oead.yaz0.compress(inner) if raw[:4] == b'Yaz0' else inner
    y = oead.byml.from_binary(bytes(o.get_file('InitTextBoxBuffer.byml').data)); y.append({'PaneName': 'TxtTalk', 'Size': oead.S32(512)}); [y.append({'PaneName': n, 'Size': oead.S32(64)}) for n in SELECT_TEXT + SET_TEXT]; q.files['InitTextBoxBuffer.byml'] = oead.byml.to_binary(y, False, 3); return oead.yaz0.compress(q.write()[1])
def empty(o):
    """a layout whose pictures have no size: Odyssey's ring for the air left under water, as Mario 64's air is his health"""
    raw = bytes(o.get_file('layout.lyarc').data); l = sarc(raw); w = oead.SarcWriter.from_sarc(l); w.add_alignment_requirement('bntx', 0x1000)
    for f in l.get_files():
        if not f.name.endswith('.bflyt'): continue
        b = bytearray(bytes(f.data))
        for k, q, z in blocks(b):
            if k in (b'pic1', b'txt1', b'wnd1'): struct.pack_into('<2f', b, q + 76, 0, 0); b[q + 10] = 0
        w.files[f.name] = bytes(b)
    inner = w.write()[1]; q = oead.SarcWriter.from_sarc(o); q.add_alignment_requirement('lyarc', 0x2000); q.files['layout.lyarc'] = oead.yaz0.compress(inner) if raw[:4] == b'Yaz0' else inner; return oead.yaz0.compress(q.write()[1])
def lines(p):
    """the title's and the pause menu's list without two of Odyssey's lines: a second player with the cap, and the game for its VR goggles (it stands still for good there). The rest closes up; hook.h makes the list itself as short"""
    o = sarc(p.read_bytes()); raw = bytes(o.get_file('layout.lyarc').data); l = sarc(raw); w = oead.SarcWriter.from_sarc(l); w.add_alignment_requirement('bntx', 0x1000)
    Y = {'SelectTitle': {3: -50, 5: -94, 6: 5000}, 'SelectPause': {3: 0, 5: -88, 6: 5000}}; n = 0; b = bytearray(bytes(l.get_file('blyt/Menu.bflyt').data))
    for k, q, z in blocks(b):
        m = bytes(b[q + 12:q + 36]).split(b'\0')[0]
        if k == b'prt1' and m == b'ParList01': b[q + 8] &= ~1; n += 1
        if k == b'prt1' and m in (b'ParList02', b'ParList04'): struct.pack_into('<f', b, q + 48, 0 if m == b'ParList02' else -44); n += 1          # (New Game, title only; Save, pause only)
    w.files['blyt/Menu.bflyt'] = bytes(b)
    for f, T in Y.items():
        b = bytearray(bytes(l.get_file(f'anim/Menu_{f}.bflan').data))
        for part, y in T.items(): e = bytes(b).index(b'ParList0%d' % part); t = e + struct.unpack_from('<I', b, e + 32)[0]; c = t + struct.unpack_from('<I', b, t + 8)[0]; assert b[t:t + 4] == b'FLPA' and b[c + 1] == 1 and b[c + 2] == 2; struct.pack_into('<f', b, c + struct.unpack_from('<I', b, c + 8)[0] + 4, y); n += 1
        w.files[f'anim/Menu_{f}.bflan'] = bytes(b)
    assert n == 9, n; inner = w.write()[1]; q = oead.SarcWriter.from_sarc(o); q.add_alignment_requirement('lyarc', 0x2000); q.files['layout.lyarc'] = oead.yaz0.compress(inner) if raw[:4] == b'Yaz0' else inner; p.write_bytes(oead.yaz0.compress(q.write()[1]))
def make(out, back=None):
    import subprocess
    for n in ('logo', 'back'):                                                          # (drawn by code; the pictures aren't kept in git)
        if not (ROOT / f'tools/title/{n}.png').exists(): subprocess.run([sys.executable, str(ROOT / f'tools/title/{n}.py')], check=True)
    logo = Image.open(ROOT / 'tools/title/logo.png'); (out / 'LayoutData').mkdir(parents=True, exist_ok=True)
    for n in ('TitleLogoParts', 'TitleLogoSmallParts'): change(n, out, {None: logo}, (760, 470))
    back = back or Image.open(ROOT / 'tools/title/back.png'); change('CommonBgParts', out, {'CmImageWorld03^r': back})
    change('CounterLife', out, {'NyLifeGauge00^s': ring(), 'NyLifeShadow^s': meter()})
    (out / 'LayoutData/CounterCollectCoin.szs').write_bytes(talk(sarc((ROM / 'CounterCollectCoin.szs').read_bytes())))
    (out / 'LayoutData/GaugeAir.szs').write_bytes(empty(sarc((ROM / 'GaugeAir.szs').read_bytes())))
    for n in ('Menu', 'BootLoading', 'ContinueLoading'): change(n, out, logo=(-420, 205, 1.95))                  # (these paint it anew)
    lines(out / 'LayoutData/Menu.szs')
if __name__ == '__main__': make(ROOT / 'build' / (sys.argv[1] if len(sys.argv) > 1 else 'world') / 'romfs', Image.open(sys.argv[2]) if len(sys.argv) > 2 else None)
