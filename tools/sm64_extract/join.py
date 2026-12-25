"""join.py: Dire, Dire Docks as one place. The original keeps its two halves apart and swaps them under Mario in the tunnel, which is in both; here the second stands 8192 further on (as in core.c: half), and the tunnel is there once -> area_12_*.json"""
import json
from pathlib import Path
import numpy as np
D = Path(__file__).resolve().parents[2] / 'external/extracted/sm64/ddd'; DX = 8192
def load(a, k): return json.loads((D / f'area_{a}_{k}.json').read_text())
def save(k, d): (D / f'area_12_{k}.json').write_text(json.dumps(d))
def twice(T, first):
    """which triangles of T (n, 3, 3) are in first too, to a unit or two"""
    F = np.sort(np.round(np.asarray(first)).reshape(-1, 3, 3), 1).reshape(-1, 9) if 0 else np.asarray(first, float).reshape(-1, 3, 3); C = F.mean(1); out = np.zeros(len(T), bool)
    for i, t in enumerate(T):
        for f in F[np.abs(C - t.mean(0)).max(1) < 2.5]:
            if all(np.abs(f - p).max(1).min() < 2.5 for p in t): out[i] = True; break
    return out
if __name__ == '__main__':
    A, B = load(1, 'collision'), load(2, 'collision'); V, W = np.array(A['vertices'], float), np.array(B['vertices'], float) + (DX, 0, 0); a = np.array([V[t['v']] for t in A['triangles']]); b = np.array([W[t['v']] for t in B['triangles']]); same = twice(b, a); n = len(V); wx = max(p[:, 0].max() for p in a)
    inside = b[:, :, 0].max(1) < wx - 2          # (what the second half has of the tunnel in other triangles is there from the first already)
    print('collision: in both', same.sum(), 'only in the second, but in the tunnel', (inside & ~same).sum())
    T = [dict(t, surface='SURFACE_DEFAULT' if 'INSTANT' in t['surface'] else t['surface']) for t in A['triangles']] + [dict(t, v=[int(i) + n for i in t['v']]) for t, s, i in zip(B['triangles'], same, inside) if not s and not i]
    save('collision', {'vertices': V.tolist() + W.tolist(), 'triangles': T, 'water': [[0, -7167, -4095, 1024, 4096, 0], [0, 1024, -768, 8192, 768, 0], [0, 8192, -7167, 16384, 7168, 0]]})
    M, N = load(1, 'model'), load(2, 'model'); every = np.concatenate([np.array(m['corners'], float)[:, :3] for m in M]).reshape(-1, 3, 3); drop = 0
    for m in N:
        c = np.array(m['corners'], float); c[:, 0] += DX; p = c[:, :3].reshape(-1, 3, 3); k = ~(twice(p, every) | (p[:, :, 0].max(1) < wx - 2)); drop += (~k).sum(); m['corners'] = c.reshape(-1, 3, c.shape[1])[k].reshape(-1, c.shape[1]).tolist()
    print('picture: in both', drop); save('model', M + [m for m in N if m['corners']])
    P, Q = load(1, 'objects'), load(2, 'objects')
    for o in Q['objects']: o['pos'] = [o['pos'][0] + DX, *o['pos'][1:]]
    save('objects', {**P, 'objects': P['objects'] + Q['objects'], 'warps': {**Q['warps'], **P['warps']}, 'instant': [], 'paint': P['paint'] + Q['paint']}); print('objects', len(P['objects']), len(Q['objects']), P['warps'], Q['warps'])
