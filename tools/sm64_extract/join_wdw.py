"""join_wdw.py: Wet-Dry World as one place. The original keeps the level and the town apart and swaps them under Mario in the middle of the tunnel, which both have whole, without moving him.
Both fill the same space, so here the town stands 12288 further on (as in core.c: OX) and nothing is left out; core.c takes him over -> area_12_*.json"""
import json
from pathlib import Path
import numpy as np
D = Path(__file__).resolve().parents[2] / 'external/extracted/sm64/wdw'; DX = 12288
def load(a, k): return json.loads((D / f'area_{a}_{k}.json').read_text())
def save(k, d): (D / f'area_12_{k}.json').write_text(json.dumps(d))
if __name__ == '__main__':
    A, B = load(1, 'collision'), load(2, 'collision'); V, W = np.array(A['vertices'], float), np.array(B['vertices'], float) + (DX, 0, 0)
    # (the walls that say "swap" are floor, sides and roof of the tunnel: ordinary ones here)
    T = [dict(t, v=[int(i) + n for i in t['v']], surface='SURFACE_DEFAULT' if 'INSTANT' in t['surface'] else t['surface']) for c, n in ((A, 0), (B, len(V))) for t in c['triangles']]
    w = A['water'] + [[1, b[1] + DX, b[2], b[3] + DX, b[4], b[5]] for b in B['water']]
    save('collision', {'vertices': V.tolist() + W.tolist(), 'triangles': T, 'water': w}); print('collision', len(T), 'water', w)
    M, N = load(1, 'model'), load(2, 'model')
    for m in N: c = np.array(m['corners'], float); c[:, 0] += DX; m['corners'] = c.tolist(); m['rooms'] = 2          # (seen only from inside: over the level's walls it would stand there in the open)
    save('model', M + N); print('picture', len(M), len(N))
    P, Q = load(1, 'objects'), load(2, 'objects')
    for o in Q['objects']: o['pos'] = [o['pos'][0] + DX, *o['pos'][1:]]
    save('objects', {**P, 'objects': P['objects'] + Q['objects'], 'warps': {**Q['warps'], **P['warps']}, 'instant': [], 'paint': P['paint'] + Q['paint']}); print('objects', len(P['objects']), len(Q['objects']))
