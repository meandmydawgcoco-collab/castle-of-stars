"""drawn.py: the pieces the original's code draws in each level (external/pieces.json, from tools/original/survey.py) as models -> external/extracted/sm64/pieces/<level>.json"""
import json, sys
import numpy as np
import model; from things import Things, ROOT, actor_textures, maps
import collision
OUT = ROOT / 'external/extracted/sm64/pieces'; OUT.mkdir(parents=True, exist_ok=True)
LAYER = ['LAYER_FORCE', 'LAYER_OPAQUE', 'LAYER_OPAQUE_DECAL', 'LAYER_OPAQUE_INTER', 'LAYER_ALPHA', 'LAYER_TRANSPARENT', 'LAYER_TRANSPARENT_DECAL', 'LAYER_TRANSPARENT_INTER']
P = json.loads((ROOT / 'external/pieces.json').read_text()); tx = {**model.textures(), **actor_textures()}; C = {}; M = maps()
SMOKE = 'burn_smoke_seg4_dl_04022070'          # (Mario on fire: seen in the survey only where he happened to burn)
for k, d in P.items():
    if k in ('lll', 'lll2', 'ssl', 'ssl2', 'hmc', 'bitdw', 'bitfs') and SMOKE not in d['max']: d['max'][SMOKE] = 10; d['layer'][SMOKE] = 5; d['who'][SMOKE] = ['bhvBlackSmokeMario']
    if d['max'].get('bubble_seg4_dl_0401DD60', 9) < 9 and k in ('ddd', 'jrb', 'jrb2'): d['max']['bubble_seg4_dl_0401DD60'] = 9          # (his breath: the survey never lets him swim about)
    if k not in C: c = C.setdefault(d['level'][2], None) or Things(d['level'][2]); C[d['level'][2]] = c
    D = {'level': d['level'], 'pieces': {}, 'solid': {}}; bad = []
    for dl, n in d['max'].items():
        if dl.startswith('env_'):          # (the air's bubbles: a picture that faces the camera; the size is that of the original's triangle around it)
            big = 2.5 if 'lava' in dl else 1; x, y0, y1 = 20 * big, -2.3 * big, 37.7 * big; L_ = sorted(p.name for p in (model.SRC / 'textures/effect').glob('lava_bubble.*.png')) if 'lava' in dl else ['bubble.06048.rgba16.png']
            q = [(-x, y0, 0, 32), (x, y0, 32, 32), (x, y1, 32, 0), (-x, y0, 0, 32), (x, y1, 32, 0), (-x, y1, 0, 0)]
            D['pieces'][dl] = {'n': n, 'who': ['envfx'], 'materials': [{'layer': 'LAYER_ALPHA', 'texture': dl, 'file': 'textures/effect/' + L_[int(dl[-1]) if 'lava' in dl else 0], 'wrap': ['G_TX_CLAMP', 'G_TX_CLAMP'], 'over': False, 'corners': [[a, b, 0, u / 32, v / 32, 255, 255, 255, 255, 0, 0, 0] for a, b, u, v in q]}]}; continue
        out = {}; c.draw(dl, LAYER[d['layer'][dl]], np.eye(4), out); m = [{'layer': l, 'texture': t, 'file': tx.get(t) if t else None, 'wrap': cm, 'over': fade == 'over', 'corners': q['corners']} for (l, t, cm, fade), q in out.items() if q['corners']]
        if not m: bad.append(dl); continue
        if 'transparent_star' in dl: m = [dict(x, see=120) for x in m]          # (a star he has already: its display list says 120 of 255)
        D['pieces'][dl] = {'n': n, 'who': d['who'][dl], 'materials': m}
    for q, n in d['solid'].items():
        if q.startswith('rod'): continue          # (the poles that move: world.py makes those itself)
        name, s = q.rsplit(' ', 1); v, t, w = collision.read(M[name]); D['solid'][q] = {'n': n, 'scale': float(s), 'vertices': v, 'triangles': t}
    (OUT / f'{k}.json').write_text(json.dumps(D)); print(k, len(D['pieces']), 'pieces', len(D['solid']), 'solids', 'EMPTY' if bad else '', *bad, '| no picture:', *{m['texture'] for p in D['pieces'].values() for m in p['materials'] if m['texture'] and not m['file']})
