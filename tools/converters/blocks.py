"""blocks.py: a test stage, one identical block for each borrowed material (left to right in the order of smomodel.OPAQUE), far and near -> build/blocks"""
import json, sys; from pathlib import Path; import numpy as np, oead; from PIL import Image
sys.path.insert(0, str(Path(__file__).parent)); import smomodel, kcl, level
from smomodel import ROOT, OLD
def box(x0, y0, z0, x1, y1, z1):
    out, uv = [], []
    for ax in range(3):
        for s in (0, 1):
            a, b = [i for i in range(3) if i != ax]; lo, hi = np.array([x0, y0, z0]), np.array([x1, y1, z1]); c = []
            for i, j in ((0, 0), (1, 0), (1, 1), (0, 1)): p = lo.copy().astype(float); p[ax] = hi[ax] if s else lo[ax]; p[a] = hi[a] if i else lo[a]; p[b] = hi[b] if j else lo[b]; c.append((p, (i, j)))
            t = [c[0], c[1], c[2], c[0], c[2], c[3]]; n = np.cross(t[1][0] - t[0][0], t[2][0] - t[0][0])
            if (n[ax] > 0) != bool(s): t = [t[0], t[2], t[1], t[3], t[5], t[4]]
            out += [q[0] for q in t]; uv += [q[1] for q in t]
    return np.array(out), np.array(uv, float)
def part(boxes, image, col=(255, 255, 255, 255)):
    P, U = (np.concatenate(x) for x in zip(*(box(*b) for b in boxes))); t = P.reshape(-1, 3, 3); n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); n = np.repeat(n / np.linalg.norm(n, axis=1)[:, None], 3, 0)
    return {'glass': False, 'image': image, 'wrap': ('wrap', 'wrap'), 'pos': P, 'nor': n, 'col': np.tile(col, (len(P), 1)), 'uv': U}
def save(folder, name, group, tri=None, at=None, kinds=()):
    O = ROOT / f'build/{folder}/romfs/ObjectData'; O.mkdir(parents=True, exist_ok=True); w = oead.SarcWriter.from_sarc(smomodel.template()); w.files[name + '.bfres'] = smomodel.build(name, group)
    for x in ('.bfres', '.kcl', 'Attribute.byml'): del w.files[OLD + x]
    if tri is None: del w.files['InitCollision.byml'], w.files['InitSensor.byml']
    else: w.files[name + '.kcl'] = kcl.write(tri, at); w.files[name + 'Attribute.byml'] = oead.byml.to_binary(oead.byml.Array([oead.byml.Hash(k) for k in kinds]), False, 3)
    w.files['InitClipping.byml'] = oead.byml.to_binary(oead.byml.Hash({'Radius': oead.F32(30000), 'NearClipDistance': oead.F32(30000)}), False, 3); (O / f'{name}.szs').write_bytes(oead.yaz0.compress(w.write()[1]))
if __name__ == '__main__':
    g = np.full((32, 32, 4), 255, np.uint8); g[:16, :16, :3] = (230, 60, 60); g[16:, 16:, :3] = (60, 60, 230); im = Image.fromarray(g); n = len(smomodel.OPAQUE)
    parts = [part([(-2250 + 450 * i, 0, 1500, -1950 + 450 * i, 300 + 100 * (i % 2), 1800)] + ([(-3000, -100, -3000, 3000, 0, 5000)] if i == 1 else []), im) for i in range(n)]
    save('blocks', 'SM64Blocksxxxxxxx0000', parts, parts[1]['pos'].reshape(-1, 3, 3), [0] * (len(parts[1]['pos']) // 3), [level.CODE()]); (ROOT / 'build/blocks/objects.json').write_text(json.dumps(['SM64Blocksxxxxxxx0000']))
