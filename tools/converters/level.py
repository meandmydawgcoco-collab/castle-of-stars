"""level.py <course> <area>: a Mario 64 area as Odyssey objects (ObjectData/*.szs): its look in as many as its materials
need, its collision in the first. -> build/<course>/romfs, and the names in build/<course>/objects.json"""
import io, json, os, sys, zipfile
from functools import lru_cache
from pathlib import Path
import numpy as np, oead
from PIL import Image
sys.path.insert(0, str(Path(__file__).parent)); import smomodel, kcl, limits
from smomodel import ROOT, OLD
SRC = ROOT / 'external/repos/render96ex'; GLASSY = ('LAYER_ALPHA', 'LAYER_TRANSPARENT', 'LAYER_TRANSPARENT_DECAL', 'LAYER_TRANSPARENT_INTER')
PACK = os.environ.get('SM64_PACK'); MOST = int(os.environ.get('SM64_PACK_SIZE', 256))          # the player's own Render96 texture pack (its ZIP), and how large a picture may be
def roomier(course, area, V):          # Odyssey's Mario is wider than the original: where he has to pass down a pole through a hole, its rim lies a bit further out for him (not seen, and not for Mario 64's moves)
    for c, a, x, z, r, by in (('wf', 1, -2495, -255, 80, 45),):
        if (course, area) == (c, a): V = [[v[0] + (by if v[0] > x else -by), v[1], v[2] + (by if v[2] > z else -by)] if abs(v[0] - x) < r and abs(v[2] - z) < r and 1600 < v[1] < 1800 else v for v in V]
    return V
@lru_cache(None)
def pack():
    z = zipfile.ZipFile(PACK); return z, {n.split('/gfx/', 1)[1]: n for n in z.namelist() if '/gfx/' in n and n.lower().endswith('.png')}
def picture(path):
    """like found(); the clouds of the Tower of the Wing Cap are nowhere quite clear (3 to 5 % at their edges), which shows as a box around them here: that rest is taken off"""
    im = found(path)
    if str(path).replace('\\', '/').endswith('levels/totwc/3.ia16.png'): im = im.copy(); im.putalpha(im.getchannel('A').point(lambda v: max(0, round((v - 16) * 255 / 239))))
    return im
def found(path):
    """a picture of Mario 64's, by its path in the source: from the texture pack if there is one and it has it, a whole number of times the old size and no larger than MOST"""
    path = Path(path); path = path if path.is_absolute() else SRC / path; im = Image.open(path).convert('RGBA'); k = path.relative_to(SRC).as_posix()
    if not PACK or k not in pack()[1]: return im
    w, h = im.size; big = Image.open(io.BytesIO(pack()[0].read(pack()[1][k]))).convert('RGBA'); n = 1
    while w * n * 2 <= min(big.width, MOST) and h * n * 2 <= min(big.height, MOST): n *= 2
    if n == 1: return im
    a = np.asarray(big).astype(float); a[..., :3] *= a[..., 3:] / 255; q = np.dstack([np.asarray(Image.fromarray(a[..., c].astype(np.float32)).resize((w * n, h * n), Image.BOX if big.width % (w * n) == 0 and big.height % (h * n) == 0 else Image.LANCZOS)) for c in range(4)])          # (weighed by how solid it is, or edges turn dark)
    flat = np.asarray(big.convert('RGB').resize((w * n, h * n), Image.BOX)).astype(float); q[..., :3] = np.where(q[..., 3:] > 1, q[..., :3] * 255 / np.maximum(q[..., 3:], 1), flat)
    if np.asarray(im)[..., 3].min() > 247: q[..., 3] = 255          # (solid in Mario 64, so solid here: the pack's walls of Jolly Roger Bay are not quite, at their edges)
    return Image.fromarray(np.clip(q, 0, 255).round().astype(np.uint8), 'RGBA')
def together(paths):
    """pictures that belong together (halves, layers): (how many times the old size, the same for all; the pictures)"""
    old = [Image.open(p).size for p in paths]; new = [picture(p) for p in paths]; k = max(n.width // o[0] for n, o in zip(new, old))
    return k, [n if n.size == (o[0] * k, o[1] * k) else n.resize((o[0] * k, o[1] * k), Image.LANCZOS) for n, o in zip(new, old)]
def picsky(name):
    """a sky from the texture pack (64 tiles, each with an edge of its own around it), or None"""
    n = [f"textures/skybox_tiles/{ {'bidw': 'bitdw'}.get(name, name) }.{i}.rgba16.png" for i in range(64)]
    if not PACK or any(k not in pack()[1] for k in n): return None
    out = Image.new('RGBA', (1024, 1024))
    for i, k in enumerate(n):
        t = Image.open(io.BytesIO(pack()[0].read(pack()[1][k]))).convert('RGBA'); e = max(1, t.width // 66); out.paste(t.crop((e, e, t.width - e, t.height - e)).resize((128, 128), Image.LANCZOS), (i % 8 * 128, i // 8 * 128))
    return out
CODE = lambda floor='Ground', wall='Wall', mat='Stone', cam='CameraNoThrough': {'CameraCode': cam, 'FloorCode': floor, 'MaterialCode': mat, 'WallCode': wall}
LIMIT = CODE(wall='NoAction', cam='CameraThrough')
SLIDES = {('ccm', 2), ('pss', 1), ('ttm', 2), ('ttm', 3), ('ttm', 4)}          # areas that are slides as a whole (TERRAIN_SLIDE)
def slides(s, tri, area=False):
    """does Mario slide on this floor? The original's rule (mario_floor_is_slippery): by its kind and how steep it is. Plain floors in other areas (from 38 degrees) are left to Odyssey"""
    a, b, c = np.asarray(tri, float); n = np.cross(b - a, c - a); y = n[1] / (np.linalg.norm(n) or 1)
    if y <= .01: return False
    if area and y < .9998477: return True
    return y <= (0 if 'NOT_SLIPPERY' in s else .9848077 if 'VERY_SLIPPERY' in s or s.endswith('ICE') else .9396926 if 'SLIPPERY' in s else 0)
def surface(s, course='', tri=None, area=False):
    """a Mario 64 surface kind as Odyssey's codes; None: not solid. tri: its three corners, area: in a level that is a slide as a whole"""
    s = s.replace('SURFACE_', '')
    if s == 'DEATH_PLANE' or s in ('INTANGIBLE', 'VERTICAL_WIND', 'WARP', 'CAMERA_BOUNDARY') or s.startswith('PAINTING_WARP'): return None          # (CAMERA_BOUNDARY: stops the original's camera only, Mario walks through)
    cam = 'CameraThrough' if 'NO_CAM' in s else 'CameraNoThrough'; cold = course in ('ccm', 'sl')
    if s == 'BURNING': return CODE('DamageFire', mat='LavaRed', cam=cam)
    if 'QUICKSAND' in s: return CODE('SandSink' if 'DEEP' in s or 'INSTANT' in s else 'Ground', mat='SandDesert', cam=cam)
    slip = slides(s, tri, area) if tri is not None else 'VERY_SLIPPERY' in s
    if s == 'ICE' and not slip: return CODE('Skate', mat='Ice', cam=cam)
    if slip: return CODE('Slide', mat='Ice' if s == 'ICE' else 'Snow' if cold else 'Stone', cam=cam)
    return CODE(mat='Snow' if cold else 'Lawn' if course in ('bob', 'castle_grounds', 'castle_courtyard', 'wf') and 'HARD' not in s else 'WoodThick' if course == 'castle_inside' else 'Stone', cam=cam)

def of(course, area): return 12 if course in ('ddd', 'wdw') else 234 if (course, area) == ('ttm', 2) else area          # (Dire, Dire Docks and Wet-Dry World: both halves as one, join.py, join_wdw.py)
def parts(course, area): return parts_of(json.loads((ROOT / f'external/extracted/sm64/{course}/area_{of(course, area)}_model.json').read_text()))
def light(nor):
    """Mario 64's light comes over the right shoulder of whoever looks and turns with the camera: here its mean over all the ways a side is looked at, and a little always from one side, so corners stay to be seen"""
    s = w = 0
    for up in np.radians((-25, -10, 5, 20)):                              # (the camera mostly looks down a little)
        for a in np.radians(np.arange(0, 360, 15)):
            back = np.array([np.sin(a) * np.cos(up), np.sin(up), np.cos(a) * np.cos(up)]); right = np.array([np.cos(a), 0, -np.sin(a)]); top = np.cross(back, right)
            k = np.clip(nor @ back, 0, 1) + 1e-4; s = s + k * np.minimum(1, .372 + np.clip(nor @ ((back + right + top) * .577), 0, None)); w = w + k
    return np.clip(s / w + .1 * (nor @ np.array([.6, 0, .8])), 0, 1)
def thinner(p, by=2):
    """see-through light and haze: Odyssey mixes light, Mario 64 the numbers on the screen, so the same number covers far more here"""
    a = np.asarray(p['image'].convert('RGBA')).astype(float).copy(); a[..., 3] = 255 * (a[..., 3] / 255) ** by; p['image'] = Image.fromarray(a.round().astype(np.uint8), 'RGBA'); p['col'] = np.array(p['col'], float); p['col'][:, 3] = 255 * (p['col'][:, 3] / 255) ** by; return p
def parts_of(mats, moves=False):
    """moves: it turns about, so Odyssey's light must know its real sides"""
    for m in mats:
        if not m['corners']: continue
        c = np.array(m['corners'], float).reshape(-1, 36); c = c[np.sort(np.unique(c, axis=0, return_index=True)[1])].reshape(-1, 12); pos = c[:, :3]; tri = pos.reshape(-1, 3, 3)
        flat = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0]); keep = np.repeat(np.linalg.norm(flat, axis=1) > 1e-6, 3); c, pos = c[keep], pos[keep]
        flat = flat[np.linalg.norm(flat, axis=1) > 1e-6]; flat = np.repeat(flat / np.linalg.norm(flat, axis=1)[:, None], 3, 0)
        nor = c[:, 9:12]; L = np.linalg.norm(nor, axis=1); nor = np.where(L[:, None] > 1, nor / np.maximum(L, 1)[:, None], flat)
        # Mario 64's own light goes in the colours; Odyssey's sun then lights every side alike
        shade = np.where(L > 1, light(nor), 1.); col = c[:, 5:9].copy(); col[L > 1, 3] = c[L > 1, 8] if not moves and (not m['file'] or m.get('fade')) and 'TRANSPARENT' in m['layer'] else 255          # (a light's fourth number isn't see-through, but for plain glass: the big clock's)
        thin = np.ptp(pos, 0).min() < 1 if len(pos) else True
        if moves and m['file'] and 'star_surface' in m['file']: nor = np.tile([0., 1., 0.], (len(pos), 1))          # (a star shines by itself: the blue light from below made it green)
        if not moves or thin: col[:, :3] *= shade[:, None]; nor = np.tile([0., 1., 0.], (len(pos), 1))
        if moves and not m['file'] and not thin and m['layer'] in GLASSY and not m.get('see') and len(np.unique(c[:, 5:9], axis=0)) == 1 and c[0, 8] < 255:          # (see-through in one plain colour: the boxes whose switch is still to be pressed)
            yield thinner({'glass': True, 'image': Image.new('RGBA', (32, 32), tuple(int(v) for v in c[0, 5:9])), 'wrap': ('clamp', 'clamp'), 'pos': pos, 'nor': nor, 'col': np.full((len(pos), 4), 255.), 'uv': np.full((len(pos), 2), .5), 'name': 'plain'}, 1.4); continue
        im = picture(m['file']) if m['file'] else Image.new('RGBA', (32, 32), (255,) * 4)
        if moves and not m['file'] and not thin and (m['layer'] not in GLASSY or m.get('see')) and len(np.unique(col[:, :3], axis=0)) <= 6:                      # (plain colours as little pictures: Odyssey dims a strong blue painted on corners to black)
            of = col[::3, :3].round().astype(int)
            for rgb in np.unique(of, axis=0):
                k = np.repeat((of == rgb).all(1), 3); yield {'glass': bool(m.get('see')), 'image': Image.new('RGBA', (32, 32), (*map(int, rgb), m.get('see') or 255)), 'wrap': ('clamp', 'clamp'), 'pos': pos[k], 'nor': nor[k], 'col': np.full((k.sum(), 4), 255.), 'uv': np.full((k.sum(), 2), .5), 'name': 'plain'}
            continue
        wrap = [('clamp' if 'CLAMP' in w else 'mirror' if 'MIRROR' in w and 'NOMIRROR' not in w else 'wrap') for w in (m['wrap'] or ('', ''))]
        if 'DECAL' in m['layer']: pos = pos + flat * 3
        if not moves and m['file'] and not m.get('over') and m['layer'] not in GLASSY:          # (a strongly coloured light goes into the picture, only its strength stays on the corners: Odyssey dims a strong blue painted there to black. The whole Secret Aquarium was)
            of = c[:, 5:8]; hi = of.max(1); k = (L > 1) & (hi > 100) & (of.min(1) < .35 * hi); k = np.repeat(k.reshape(-1, 3).all(1), 3); px = np.asarray(im).astype(float)
            for rgb in np.unique(of[k].round().astype(int), axis=0):
                j = k & (of.round().astype(int) == rgb).all(1); j = np.repeat(j.reshape(-1, 3).all(1), 3); q = px.copy(); q[..., :3] *= rgb / rgb.max(); w = np.full((j.sum(), 4), 255.); w[:, :3] *= (rgb.max() / 255 * shade[j])[:, None]
                if j.any(): yield {'glass': False, 'image': Image.fromarray(q.round().astype(np.uint8)), 'wrap': wrap, 'pos': pos[j], 'nor': nor[j], 'col': w, 'uv': c[j][:, 3:5], 'name': m['texture'] + '_%02x%02x%02x' % tuple(rgb)}
            if k.any(): c, pos, nor, col, flat, shade, L = (v[~k] for v in (c, pos, nor, col, flat, shade, L))
            if not len(c): continue
        if m.get('over') and m['file'] and m['layer'] not in GLASSY:          # (the picture lies over the body's colour, which shows where it is see-through: eyes, moustache)
            of = c[:, 5:8].round().astype(int); px = np.asarray(im).astype(float); a = px[..., 3:] / 255
            for rgb in np.unique(of, axis=0):
                k = (of == rgb).all(1); k = np.repeat(k.reshape(-1, 3).all(1), 3); q = np.dstack([px[..., :3] * a + rgb * (1 - a), np.full(px.shape[:2], 255.)]); w = np.full((k.sum(), 4), 255.); w[:, :3] *= 1 if moves and not thin else shade[k][:, None]
                if k.any(): yield {'glass': False, 'image': Image.fromarray(q.round().astype(np.uint8)), 'wrap': wrap, 'pos': pos[k], 'nor': nor[k], 'col': w, 'uv': c[k][:, 3:5], 'name': m['texture'] + '_%02x%02x%02x' % tuple(rgb)}
            continue
        p = {'glass': m['layer'] in GLASSY, 'image': im, 'wrap': wrap, 'pos': pos, 'nor': nor, 'col': col, 'uv': c[:, 3:5], 'name': m['texture']}
        if 'DECAL' in m['layer'] and not moves and '.ia16' in (m['file'] or '') and c[:, 5:8].max() < 90:          # (a dark stain on bright ground: mixed as light the ground shines through, so thicker)
            a = np.asarray(im).astype(float).copy(); a[..., 3] = 255 * (1 - (1 - a[..., 3] / 255) ** 1.1); p['image'] = Image.fromarray(a.round().astype(np.uint8), 'RGBA'); yield p; continue
        yield thinner(p) if p['glass'] and not moves and '.ia16' in (m['file'] or '') else p

def main(course, area):
    O = ROOT / f'build/{course}{area}/romfs'; (O / 'ObjectData').mkdir(parents=True, exist_ok=True)
    P = list(parts(course, area)); solid, glass = [p for p in P if not p['glass']], [p for p in P if p['glass']]; names = []
    d = json.loads((ROOT / f'external/extracted/sm64/{course}/area_{of(course, area)}_collision.json').read_text()); d['vertices'] = roomier(course, area, d['vertices']); V = np.array(d['vertices'], float)
    kinds = [LIMIT]; at = []; tri = []
    for t in d['triangles']:
        k = surface(t['surface'], course, V[t['v']], (course, area) in SLIDES)
        if k is None: continue
        k in kinds or kinds.append(k); at.append(kinds.index(k)); tri.append(V[t['v']])
    edge = limits.walls(V[[t['v'] for t in d['triangles']]]); at = at + [0] * len(edge); tri = np.concatenate([np.array(tri), edge]); print(len(edge), 'limit triangles,', len(kinds), 'surface kinds')
    n = max(-(-len(solid) // len(smomodel.OPAQUE)), len(glass), 1)
    for i in range(n):
        name = f'SM64{course.title().replace("_", "")[:13]:x<13}{area}{i:03d}'; group = solid[i * 10:i * 10 + 10] + glass[i:i + 1]; assert len(name) == 21, name
        w = oead.SarcWriter.from_sarc(smomodel.template()); w.files[name + '.bfres'] = smomodel.build(name, group); del w.files[OLD + '.bfres']; old = OLD + 'Attribute.byml';
        attr = [oead.byml.Hash({k: v for k, v in x.items()}) for x in kinds]
        if i: del w.files[OLD + '.kcl'], w.files[old], w.files['InitCollision.byml'], w.files['InitSensor.byml']
        else: w.files[name + '.kcl'] = kcl.write(tri, at); w.files[name + 'Attribute.byml'] = oead.byml.to_binary(oead.byml.Array(attr), False, 3); del w.files[OLD + '.kcl'], w.files[old]
        w.files['InitClipping.byml'] = oead.byml.to_binary(oead.byml.Hash({'Radius': oead.F32(30000), 'NearClipDistance': oead.F32(30000)}), False, 3)
        z = oead.yaz0.compress(w.write()[1]); (O / f'ObjectData/{name}.szs').write_bytes(z); names.append(name); print(name, len(z) // 1024, 'KB', len(group), 'materials', sum(len(p['pos']) for p in group) // 3, 'triangles')
    (O.parent / 'objects.json').write_text(json.dumps(names))
if __name__ == '__main__': main(sys.argv[1], sys.argv[2])
