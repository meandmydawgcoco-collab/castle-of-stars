"""starpics.py: the pictures of the star select page, drawn from the player's own Mario 64: its star turning (the selector turns the chosen one 1/32 round a step), gold and not yet taken, and the wooden COURSE sign.
Half a turn of the gold one and a quarter of the plain one are enough: the rest are these mirrored."""
import re, sys
from pathlib import Path
import numpy as np
from PIL import Image
ROOT = Path(__file__).resolve().parents[2]; sys.path.insert(0, str(ROOT / 'tools/sm64_extract')); from model import SRC
sys.path.insert(0, str(Path(__file__).parent)); from level import picture, together
CELL = 256; SIZE = (2048, 1024); GOLD, BLUE = 17, 9; AT = {'sign': 1, 'gold': 2, 'blue': 2 + GOLD}          # (cell 0: Mario's face and the plain white, title.atlas())
def cell(i, edge=0):
    """where cell i lies: x0, y0, x1, y1 in dots"""
    x, y = i % 8 * CELL, i // 8 * CELL; return x + edge, y + edge, x + CELL - edge, y + CELL - edge
def uv(i, edge=1): x0, y0, x1, y1 = cell(i, edge); return x0 / SIZE[0], y0 / SIZE[1], x1 / SIZE[0], y1 / SIZE[1]
def shapes(name):
    """a model's points and faces: [(points, colour texture coordinates, normals, [faces])], one for each load of points"""
    t = (SRC / f'actors/{name}/model.inc.c').read_text(); V = {}; out = []
    for n, b in re.findall(r'\bVtx\s+(\w+)\[\]\s*=\s*\{(.*?)\n\};', t, re.S): V[n] = np.array([[int(x, 0) for x in re.findall(r'-?0x[0-9a-fA-F]+|-?\d+', r)] for r in re.findall(r'\{\{\{.*?\}\}\}', b)])
    for b in re.findall(r'\bGfx\s+\w+\[\]\s*=\s*\{(.*?)\n\};', t, re.S):
        for n, rest in re.findall(r'gsSPVertex\((\w+),[^)]*\),(.*?)(?=gsSPVertex|$)', b, re.S):
            v = V[n]; f = [tuple(map(int, g)) for a in re.findall(r'gsSP2Triangles\(([^)]*)\)', rest) for g in [re.split(r'\s*,\s*', a.strip())[0:3], re.split(r'\s*,\s*', a.strip())[4:7]]]
            nor = v[:, 6:9].astype(float); nor[nor > 127] -= 256; out.append((v[:, :3].astype(float), v[:, 4:6] / 1024., nor / np.maximum(np.linalg.norm(nor, axis=1, keepdims=True), 1), f))
    return out
def look(im, u, v): a = np.asarray(im.convert('RGBA')).astype(float); h, w = a.shape[:2]; return a[np.clip((v * h).astype(int), 0, h - 1), np.clip((u * w).astype(int), 0, w - 1)]
def star(name, turn, n=CELL, fine=3):
    """the star from the front, turned by so many degrees"""
    N = n * fine; col = np.zeros((N, N, 4)); deep = np.full((N, N), -1e9); c, s = np.cos(np.radians(turn)), np.sin(np.radians(turn)); R = np.array([[c, 0, -s], [0, 1, 0], [s, 0, c]]); k = N * .47 / 260; gold = name == 'star'; L = np.array([1, 1, 1]) / 3 ** .5
    if gold: skin, eye = (picture(SRC / f'actors/star/{x}.rgba16.png') for x in ('star_surface', 'star_eye'))
    for part, (P, T, M, F) in enumerate(shapes(name)):
        P, M = P @ R.T, M @ R.T; X, Y = N / 2 + P[:, 0] * k, N / 2 - (P[:, 1] - 22) * k
        for f in F:
            f = list(f); x, y = X[f], Y[f]; d = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0])
            if d >= -1e-6: continue                                                         # (seen from behind)
            x0, x1, y0, y1 = max(int(x.min()), 0), min(int(x.max()) + 2, N), max(int(y.min()), 0), min(int(y.max()) + 2, N); gy, gx = np.mgrid[y0:y1, x0:x1] + .5
            b = ((gx - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (gy - y[0])) / d; g = ((x[1] - x[0]) * (gy - y[0]) - (gx - x[0]) * (y[1] - y[0])) / d; w = np.stack([1 - b - g, b, g], -1); z = w @ P[f][:, 2]; at = (w >= -1e-9).all(-1) & (z + part > deep[y0:y1, x0:x1])
            if gold and part == 0: m = w @ M[f]; q = look(skin, m[..., 0] / 2 + .5, .5 - m[..., 1] / 2); q[..., 3] = 255
            elif gold: q = look(eye, w @ T[f][:, 0], w @ T[f][:, 1]); at &= q[..., 3] > 127
            else: q = np.concatenate([np.array([3, 5, 23]) + np.array([30, 50, 230]) * np.clip(w @ M[f] @ L, 0, 1)[..., None], np.full(z.shape + (1,), 120.)], -1)
            col[y0:y1, x0:x1][at] = q[at]; deep[y0:y1, x0:x1][at] = z[at] + part
    a = col[..., 3:] / 255; p = np.concatenate([np.minimum(col[..., :3], 255) * a, a], -1).reshape(n, fine, n, fine, 4).mean((1, 3)); p[..., :3] /= np.maximum(p[..., 3:], 1e-6); p[..., 3] *= 255; return Image.fromarray(np.clip(p, 0, 255).astype(np.uint8), 'RGBA')
def sign():
    k, two = together([SRC / f'levels/menu/main_menu_seg7.{n}.rgba16.png' for n in ('0D1A8', '0E1A8')]); im = Image.new('RGBA', (64 * k, 64 * k)); [im.paste(t, (0, 32 * k * i)) for i, t in enumerate(two)]; return im.resize((CELL - 4, CELL - 4), Image.BICUBIC)
def sheet(first):
    """all of it; first: what goes in cell 0"""
    im = Image.new('RGBA', SIZE); im.paste(first, (0, 0)); im.paste(sign(), cell(AT['sign'], 2)[:2])
    for i in range(GOLD): im.paste(star('star', i * 11.25), cell(AT['gold'] + i)[:2])
    for i in range(BLUE): im.paste(star('transparent_star', i * 11.25), cell(AT['blue'] + i)[:2])
    return im
if __name__ == '__main__': o = sheet(Image.new('RGBA', (256, 128), (90, 90, 90, 255))); w = Image.new('RGBA', SIZE, 'white'); w.alpha_composite(o); w.convert('RGB').resize((1280, 640)).save(sys.argv[1])
