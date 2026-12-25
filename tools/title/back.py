"""back.py: the picture behind the menu, painted here from nothing: a castle on a hill under a night full of stars -> tools/title/back.png, 2048 x 2048; the screen shows x 384..1664, y 1165..1885 of it"""
from PIL import Image, ImageDraw, ImageFilter
import numpy as np, math, random
from pathlib import Path
N, K, X0, Y0 = 2048, 2, 384, 1165; S = N * K; HERE = Path(__file__).parent; R = random.Random(64)
P = lambda x, y: ((x + X0) * K, (y + Y0) * K)          # (a place on the 1280 x 720 screen)
def ramp(stops):
    y = (np.arange(S) / K - Y0) / 720; return np.stack([np.interp(y, [s[0] for s in stops], [s[1][i] for s in stops]) for i in range(3)], 1)
sky = np.repeat(ramp([(-1.6, (6, 8, 38)), (-.2, (12, 16, 66)), (.25, (30, 34, 118)), (.55, (84, 56, 158)), (.78, (206, 96, 158)), (.95, (255, 170, 120))])[:, None], S, 1)
yy, xx = np.mgrid[0:S, 0:S] / K; sky += np.random.default_rng(1).normal(0, 1.2, (S, S, 1)); g = np.exp(-(((xx - X0 - 575) / 330) ** 2 + ((yy - Y0 - 430) / 210) ** 2))[..., None]; sky += g * np.array([70, 44, 30]); im = Image.fromarray(sky.clip(0, 255).astype(np.uint8)).convert('RGBA'); del sky, xx, yy, g
def layer(draw, blur=0, a=1.):
    global im
    l = Image.new('RGBA', (S, S)); draw(ImageDraw.Draw(l)); l = l.filter(ImageFilter.GaussianBlur(blur * K)) if blur else l
    if a < 1: l.putalpha(l.getchannel('A').point(lambda v: int(v * a)))
    im = Image.alpha_composite(im, l)
def star(d, x, y, r, c, turn=-90):
    d.polygon([(x + (r if i % 2 == 0 else r * .46) * math.cos(math.radians(turn + 36 * i)), y + (r if i % 2 == 0 else r * .46) * math.sin(math.radians(turn + 36 * i))) for i in range(10)], fill=c)
dots = [(R.uniform(0, S), R.uniform(0, (Y0 + 430) * K), R.choice([.7, .9, 1.2, 1.7]), R.randint(120, 255)) for _ in range(1500)]
layer(lambda d: [d.ellipse([x - r * K, y - r * K, x + r * K, y + r * K], fill=(255, 250, 230, a)) for x, y, r, a in dots])
arc = [(405 + 21 * i, 262 - 190 * math.sin(math.pi * (i + 1.2) / 19), 5 + 6 * math.sin(math.pi * (i + 1) / 19), i * 23) for i in range(18)]          # (a bow of golden stars over the castle)
layer(lambda d: [star(d, *P(x, y), r * K * 1.7, (255, 214, 90, 255), t - 90) for x, y, r, t in arc], 9, .55)
layer(lambda d: [star(d, *P(x, y), r * K, (255, 226, 96, 255), t - 90) for x, y, r, t in arc])
def hill(d, base, amp, wave, phase, c): d.polygon([(0, S)] + [(x * K, (Y0 + base + amp * math.sin((x + phase) / wave) + amp * .45 * math.sin((x + phase * 3) / wave * 2.3)) * K) for x in range(0, N + 1, 4)] + [(S, S)], fill=c)
layer(lambda d: hill(d, 520, 34, 170, 40, (92, 58, 140, 255))); layer(lambda d: hill(d, 566, 30, 130, 300, (58, 44, 116, 255)))
wall, dark, roof, rdark, lit = (62, 52, 122, 255), (44, 38, 98, 255), (150, 44, 92, 255), (112, 30, 78, 255), (255, 214, 120, 255)
def castle(d):
    def box(x, y, w, h):
        d.rectangle([*P(x - w / 2, y - h), *P(x + w / 2, y)], fill=wall); d.rectangle([*P(x + w * .18, y - h), *P(x + w / 2, y)], fill=dark); n = max(3, int(w / 13)); s = w / (2 * n - 1)
        for i in range(n): d.rectangle([*P(x - w / 2 + 2 * i * s, y - h - 9), *P(x - w / 2 + (2 * i + 1) * s, y - h)], fill=wall if i < n * .66 else dark)
    def tower(x, y, w, h, r):
        d.rectangle([*P(x - w / 2, y - h), *P(x + w / 2, y)], fill=wall); d.rectangle([*P(x + w * .15, y - h), *P(x + w / 2, y)], fill=dark); q = w * .72
        d.polygon([P(x - q, y - h), P(x + q, y - h), P(x, y - h - r)], fill=roof); d.polygon([P(x + q * .25, y - h), P(x + q, y - h), P(x, y - h - r)], fill=rdark); d.line([P(x, y - h - r), P(x, y - h - r - 24)], fill=dark, width=2 * K); d.polygon([P(x, y - h - r - 24), P(x + 20, y - h - r - 17), P(x, y - h - r - 10)], fill=(255, 196, 60, 255))
    def window(x, y, w=8, h=15): d.pieslice([*P(x - w / 2, y - h - w / 2), *P(x + w / 2, y - h + w / 2)], 180, 360, fill=lit); d.rectangle([*P(x - w / 2, y - h), *P(x + w / 2, y)], fill=lit)
    c, y = 575, 566; tower(c, y - 80, 46, 128, 74); tower(c - 74, y - 40, 34, 112, 54); tower(c + 74, y - 40, 34, 112, 54); box(c, y, 176, 104); tower(c - 122, y, 42, 98, 58); tower(c + 122, y, 42, 98, 58)
    for x, h in ((c, 170), (c - 74, 118), (c + 74, 118), (c - 122, 62), (c + 122, 62), (c - 52, 62), (c + 52, 62)): window(x, y - h)
    d.ellipse([*P(c - 15, y - 84), *P(c + 15, y - 54)], fill=lit); star(d, *P(c, y - 69), 13 * K, (214, 84, 90, 255)); d.pieslice([*P(c - 20, y - 54 + 4), *P(c + 20, y - 14 + 4)], 180, 360, fill=(255, 190, 96, 255)); d.rectangle([*P(c - 20, y - 31), *P(c + 20, y + 8)], fill=(255, 190, 96, 255))
layer(castle, 14, .35); layer(castle)
def front(d): hill(d, 612, 22, 210, 500, (34, 78, 92, 255))
layer(front); layer(lambda d: d.polygon([P(575 + 55 * math.sin(t * 3.4) * t + s * (14 + 90 * t ** 2), 572 + 170 * t) for s, T in ((-1, range(41)), (1, range(40, -1, -1))) for t in (i / 40 for i in T)], fill=(226, 170, 120, 255)), 1, .8); layer(lambda d: hill(d, 668, 18, 150, 90, (18, 50, 72, 255)))
a = np.asarray(im.convert('RGB').resize((N, N), Image.LANCZOS)).astype(float); x = (np.arange(N) - X0) / 1280; a *= np.interp(x, [0, .3, .42], [.72, .8, 1])[None, :, None]          # (darker under the menu's white words)
Image.fromarray(a.clip(0, 255).astype(np.uint8)).save(HERE / 'back.png'); Image.open(HERE / 'back.png').crop((X0, Y0, X0 + 1280, Y0 + 720)).save(HERE.parent.parent / 'external/shots/back-preview.png')
