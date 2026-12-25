"""logo.py: the title of this project, drawn here from nothing (no art of either game): thick rounded letters in four toy colours on an arc, a gold ribbon under them -> tools/title/logo.png, 760 x 470"""
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
import math, sys
from pathlib import Path
W, H, K = 760, 470, 3; HERE = Path(__file__).parent; F = 'C:/Windows/Fonts/'
def font(n, s): return ImageFont.truetype(F + n, s * K)
def grad(size, a, b):
    g = Image.new('RGB', (1, size[1]));
    for y in range(size[1]): t = y / max(1, size[1] - 1); g.putpixel((0, y), tuple(round(a[i] + (b[i] - a[i]) * t) for i in range(3)))
    return g.resize(size)
def letter(ch, f, a, b, deep=13, edge=9):
    """one letter as a block of plastic: dark rim, side, lit face, shine"""
    x0, y0, x1, y1 = f.getbbox(ch); w, h = x1 - x0, y1 - y0; p = (edge + deep + 6) * K; S = (w + 2 * p, h + 2 * p); m = Image.new('L', S); ImageDraw.Draw(m).text((p - x0, p - y0), ch, font=f, fill=255)
    m = m.filter(ImageFilter.GaussianBlur(3 * K)).point(lambda v: 255 if v > 118 else 0).filter(ImageFilter.GaussianBlur(.6 * K))          # (round corners)
    fat = m.filter(ImageFilter.GaussianBlur(edge * K * .55)).point(lambda v: min(255, max(0, (v - 14) * 12))); out = Image.new('RGBA', S)
    for d in range(deep * K, -1, -1): out.paste((28, 22, 58, 255), (0, d), fat)
    for d in range((deep - 4) * K, -1, -1): out.paste(tuple(int(c * .52) for c in b) + (255,), (0, d), m)
    face = grad(S, a, b).convert('RGBA'); out.paste(face, (0, 0), m)
    inner = ImageChops.subtract(m, ImageChops.offset(m, 0, 5 * K)); hl = Image.new('RGBA', S, (255, 255, 255, 0)); hl.putalpha(inner.point(lambda v: int(v * .62)).filter(ImageFilter.GaussianBlur(K))); out.alpha_composite(hl); return out, w
def word(img, text, f, colours, cx, cy, radius, gap):
    L = [letter(c, f, *colours[i % len(colours)]) + (c,) for i, c in enumerate(text)]; tot = sum(w for _, w, _ in L) + gap * K * (len(L) - 1); x = -tot / 2
    for im, w, c in L:
        a = (x + w / 2) / (radius * K); r = im.rotate(-math.degrees(a), Image.BICUBIC, expand=True); px, py = cx * K + radius * K * math.sin(a), cy * K + radius * K * (1 - math.cos(a)); img.alpha_composite(r, (round(px - r.width / 2), round(py - r.height / 2))); x += w + gap * K
def make(top, big, ribbon):
    im = Image.new('RGBA', (W * K, H * K)); red, blue, green, gold = ((255, 96, 74), (214, 20, 30)), ((92, 178, 255), (20, 84, 214)), ((132, 226, 92), (18, 146, 60)), ((255, 232, 92), (250, 160, 10))
    word(im, top, font('ariblk.ttf', 62), [((255, 255, 255), (206, 222, 255))], W / 2, 72, 1500, 5)
    word(im, big, font('ariblk.ttf', 150), [red, blue, green, gold, red, blue], W / 2, 210, 1250, 2)
    d = Image.new('RGBA', im.size); q = ImageDraw.Draw(d); y, h, w = 345 * K, 62 * K, 250 * K; c = W * K // 2
    for s in (-1, 1): q.polygon([(c + s * (w - 26 * K), y + 14 * K), (c + s * (w + 62 * K), y + 14 * K), (c + s * (w + 38 * K), y + (14 + 31) * K), (c + s * (w + 62 * K), y + h + 14 * K), (c + s * (w - 26 * K), y + h + 14 * K)], fill=(176, 92, 0, 255), outline=(28, 22, 58, 255), width=4 * K)
    q.rounded_rectangle([c - w, y, c + w, y + h], 14 * K, fill=(255, 196, 36, 255), outline=(28, 22, 58, 255), width=5 * K); q.rounded_rectangle([c - w + 9 * K, y + 8 * K, c + w - 9 * K, y + 20 * K], 6 * K, fill=(255, 232, 132, 255))
    s = 30
    while font('ariblk.ttf', s).getlength(ribbon) > 2 * w - 50 * K: s -= 1
    f = font('ariblk.ttf', s); q.text((c, y + h // 2 + K), ribbon, font=f, fill=(58, 30, 92, 255), anchor='mm'); im.alpha_composite(d)
    sh = Image.new('RGBA', im.size, (10, 8, 40, 0)); sh.putalpha(ImageChops.offset(im.getchannel('A'), 0, 6 * K).filter(ImageFilter.GaussianBlur(7 * K)).point(lambda v: int(v * .5))); sh.alpha_composite(im); return sh.resize((W, H), Image.LANCZOS)
if __name__ == '__main__':
    a = sys.argv[1:] or ['CASTLE OF', 'STARS', 'MARIO 64 IN ODYSSEY']; im = make(*a); im.save(HERE / 'logo.png'); bg = Image.new('RGBA', (W, H), (96, 168, 236, 255)); bg.alpha_composite(im); bg.convert('RGB').save(HERE.parent.parent / 'external/shots/logo-preview.png')
