"""drawn.py: the pieces the original's code draws in each level (external/pieces.json, from tools/original/survey.py) as models -> external/extracted/sm64/pieces/<level>.json"""
import json, sys
import numpy as np
import model; from things import Things, ROOT, actor_textures, maps
import collision
OUT = ROOT / 'external/extracted/sm64/pieces'; OUT.mkdir(parents=True, exist_ok=True)
LAYER = ['LAYER_FORCE', 'LAYER_OPAQUE', 'LAYER_OPAQUE_DECAL', 'LAYER_OPAQUE_INTER', 'LAYER_ALPHA', 'LAYER_TRANSPARENT', 'LAYER_TRANSPARENT_DECAL', 'LAYER_TRANSPARENT_INTER']
P = json.loads((ROOT / 'external/pieces.json').read_text()); tx = {**model.textures(), **actor_textures()}; C = {}; M = maps()
for k, d in P.items():
    if k not in C: c = C.setdefault(d['level'][2], None) or Things(d['level'][2]); C[d['level'][2]] = c
    D = {'level': d['level'], 'pieces': {}, 'solid': {}}; bad = []
    for dl, n in d['max'].items():
        out = {}; c.draw(dl, LAYER[d['layer'][dl]], np.eye(4), out); m = [{'layer': l, 'texture': t, 'file': tx.get(t) if t else None, 'wrap': cm, 'over': fade == 'over', 'corners': q['corners']} for (l, t, cm, fade), q in out.items() if q['corners']]
        if not m: bad.append(dl); continue
        if 'transparent_star' in dl: m = [dict(x, see=120) for x in m]          # (a star he has already: its display list says 120 of 255)
        D['pieces'][dl] = {'n': n, 'who': d['who'][dl], 'materials': m}
    for q, n in d['solid'].items():
        name, s = q.rsplit(' ', 1); v, t, w = collision.read(M[name]); D['solid'][q] = {'n': n, 'scale': float(s), 'vertices': v, 'triangles': t}
    (OUT / f'{k}.json').write_text(json.dumps(D)); print(k, len(D['pieces']), 'pieces', len(D['solid']), 'solids', 'EMPTY' if bad else '', *bad, '| no picture:', *{m['texture'] for p in D['pieces'].values() for m in p['materials'] if m['texture'] and not m['file']})
