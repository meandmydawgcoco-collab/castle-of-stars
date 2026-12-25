"""level.py <course> <area>: a Mario 64 area as Odyssey objects (ObjectData/*.szs): its look in as many as its materials
need, its collision in the first. -> build/<course>/romfs, and the names in build/<course>/objects.json"""
import json, sys
from pathlib import Path
import numpy as np, oead
from PIL import Image
sys.path.insert(0, str(Path(__file__).parent)); import smomodel, kcl, limits
from smomodel import ROOT, OLD
SRC = ROOT / 'external/repos/render96ex'; GLASSY = ('LAYER_ALPHA', 'LAYER_TRANSPARENT', 'LAYER_TRANSPARENT_DECAL', 'LAYER_TRANSPARENT_INTER')
CODE = lambda floor='Ground', wall='Wall', mat='Stone', cam='CameraNoThrough': {'CameraCode': cam, 'FloorCode': floor, 'MaterialCode': mat, 'WallCode': wall}
LIMIT = CODE(wall='NoAction', cam='CameraThrough')
def surface(s, course=''):
    """a Mario 64 surface kind as Odyssey's codes; None: not solid"""
    s = s.replace('SURFACE_', '')
    if s == 'DEATH_PLANE' or s in ('INTANGIBLE', 'VERTICAL_WIND', 'WARP') or s.startswith('PAINTING_WARP'): return None
    cam = 'CameraThrough' if 'NO_CAM' in s else 'CameraNoThrough'; cold = course in ('ccm', 'sl')
    if s == 'BURNING': return CODE('DamageFire', mat='LavaRed', cam=cam)
    if 'QUICKSAND' in s: return CODE('SandSink' if 'DEEP' in s or 'INSTANT' in s else 'Ground', mat='SandDesert', cam=cam)
    if s == 'ICE': return CODE('Skate', mat='Ice', cam=cam)
    if 'VERY_SLIPPERY' in s: return CODE('Slide', mat='Snow' if cold else 'Stone', cam=cam)
    return CODE(mat='Snow' if cold else 'Lawn' if course in ('bob', 'castle_grounds', 'castle_courtyard', 'wf') and 'HARD' not in s else 'WoodThick' if course == 'castle_inside' else 'Stone', cam=cam)

def of(course, area): return 12 if course == 'ddd' else area          # (Dire, Dire Docks: both halves as one, join.py)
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
        shade = np.where(L > 1, light(nor), 1.); col = c[:, 5:9].copy(); col[L > 1, 3] = 255                      # (a light's fourth number isn't see-through)
        thin = np.ptp(pos, 0).min() < 1 if len(pos) else True
        if not moves or thin: col[:, :3] *= shade[:, None]; nor = np.tile([0., 1., 0.], (len(pos), 1))
        if moves and not m['file'] and not thin and m['layer'] in GLASSY and not m.get('see') and len(np.unique(c[:, 5:9], axis=0)) == 1 and c[0, 8] < 255:          # (see-through in one plain colour: the boxes whose switch is still to be pressed)
            yield thinner({'glass': True, 'image': Image.new('RGBA', (32, 32), tuple(int(v) for v in c[0, 5:9])), 'wrap': ('clamp', 'clamp'), 'pos': pos, 'nor': nor, 'col': np.full((len(pos), 4), 255.), 'uv': np.full((len(pos), 2), .5), 'name': 'plain'}, 1.4); continue
        im = Image.open(SRC / m['file']).convert('RGBA') if m['file'] else Image.new('RGBA', (32, 32), (255,) * 4)
        if moves and not m['file'] and not thin and (m['layer'] not in GLASSY or m.get('see')) and len(np.unique(col[:, :3], axis=0)) <= 6:                      # (plain colours as little pictures: Odyssey dims a strong blue painted on corners to black)
            of = col[::3, :3].round().astype(int)
            for rgb in np.unique(of, axis=0):
                k = np.repeat((of == rgb).all(1), 3); yield {'glass': bool(m.get('see')), 'image': Image.new('RGBA', (32, 32), (*map(int, rgb), m.get('see') or 255)), 'wrap': ('clamp', 'clamp'), 'pos': pos[k], 'nor': nor[k], 'col': np.full((k.sum(), 4), 255.), 'uv': np.full((k.sum(), 2), .5), 'name': 'plain'}
            continue
        wrap = [('clamp' if 'CLAMP' in w else 'mirror' if 'MIRROR' in w and 'NOMIRROR' not in w else 'wrap') for w in (m['wrap'] or ('', ''))]
        if 'DECAL' in m['layer']: pos = pos + flat * 3
        if m.get('over') and m['file'] and m['layer'] not in GLASSY:          # (the picture lies over the body's colour, which shows where it is see-through: eyes, moustache)
            of = c[:, 5:8].round().astype(int); px = np.asarray(im).astype(float); a = px[..., 3:] / 255
            for rgb in np.unique(of, axis=0):
                k = (of == rgb).all(1); k = np.repeat(k.reshape(-1, 3).all(1), 3); q = np.dstack([px[..., :3] * a + rgb * (1 - a), np.full(px.shape[:2], 255.)]); w = np.full((k.sum(), 4), 255.); w[:, :3] *= 1 if moves and not thin else shade[k][:, None]
                if k.any(): yield {'glass': False, 'image': Image.fromarray(q.round().astype(np.uint8)), 'wrap': wrap, 'pos': pos[k], 'nor': nor[k], 'col': w, 'uv': c[k][:, 3:5], 'name': m['texture'] + '_%02x%02x%02x' % tuple(rgb)}
            continue
        p = {'glass': m['layer'] in GLASSY, 'image': im, 'wrap': wrap, 'pos': pos, 'nor': nor, 'col': col, 'uv': c[:, 3:5], 'name': m['texture']}; yield thinner(p) if p['glass'] and not moves and '.ia16' in (m['file'] or '') else p

def main(course, area):
    O = ROOT / f'build/{course}{area}/romfs'; (O / 'ObjectData').mkdir(parents=True, exist_ok=True)
    P = list(parts(course, area)); solid, glass = [p for p in P if not p['glass']], [p for p in P if p['glass']]; names = []
    d = json.loads((ROOT / f'external/extracted/sm64/{course}/area_{of(course, area)}_collision.json').read_text()); V = np.array(d['vertices'], float)
    kinds = [LIMIT]; at = []; tri = []
    for t in d['triangles']:
        k = surface(t['surface'], course)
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
