"""join_ttm.py: Tall, Tall Mountain's slide as one place. The original has it in three parts and moves him from one to the next where both have the same bit of the way;
put where those moves say (as in core.c: OFF) they are one slide, and what two parts both have is there once -> area_234_*.json"""
import json
from pathlib import Path
import numpy as np
D = Path(__file__).resolve().parents[2] / 'external/extracted/sm64/ttm'; OFF = {2: (0, 0, 0), 3: (-10240, -7168, -10240), 4: (1024, -20480, -13312)}
def load(a, k): return json.loads((D / f'area_{a}_{k}.json').read_text())
def save(k, d): (D / f'area_234_{k}.json').write_text(json.dumps(d))
def key(t): return tuple(sorted(tuple(int(round(v / 4)) for v in p) for p in t))
def twice(T, first):
    """which triangles of T are in first too, to a few units"""
    C = np.asarray([np.mean(f, 0) for f in first]) if len(first) else np.zeros((0, 3)); out = []
    for t in T:
        k = np.where(np.abs(C - t.mean(0)).max(1) < 4)[0]; out.append(any(all(np.abs(first[i] - p).max(1).min() < 4 for p in t) for i in k))
    return np.array(out, bool)
if __name__ == '__main__':
    V, T, old, n = [], [], [], 0
    for a in (2, 3, 4):
        c = load(a, 'collision'); v = np.array(c['vertices'], float) + OFF[a]; t = [q for q in c['triangles'] if a == 4 or 'DEATH' not in q['surface']]; P = np.array([v[q['v']] for q in t]); s = twice(P, old)          # (only the last part's floor of death: the others' would cut through the way)
        T += [dict(q, v=[int(i) + n for i in q['v']], surface='SURFACE_DEFAULT' if 'INSTANT' in q['surface'] else q['surface']) for q, k in zip(t, s) if not k]; old += list(P[~s]); V += v.tolist(); n += len(v); print('collision', a, len(t), 'there already', int(s.sum()))
    save('collision', {'vertices': V, 'triangles': T, 'water': []}); M, had = [], []
    for a in (2, 3, 4):
        for m in load(a, 'model'):
            c = np.array(m['corners'], float); c[:, :3] += OFF[a]; c = c.reshape(-1, 3, c.shape[1]); s = twice(c[:, :, :3], had) if had else np.zeros(len(c), bool); m['corners'] = c[~s].reshape(-1, c.shape[2]).tolist(); m['part'] = a; M.append(m)
        had = [t for m in M for t in np.array(m['corners'], float).reshape(-1, 3, len(m['corners'][0]) if m['corners'] else 9)[:, :, :3]]
    save('model', [m for m in M if m['corners']]); print('picture', len(M)); O, w, seen = [], {}, set()
    for a in (4, 3, 2):
        d = load(a, 'objects'); w.update(d['warps'])
        for o in d['objects']:
            o['pos'] = [p + q for p, q in zip(o['pos'], OFF[a])]; k = (o['beh'], *(round(p / 8) for p in o['pos']))
            if k not in seen: seen.add(k); O.append(o)
    d = load(2, 'objects'); w['10'] = d['warps']['10']; w['20'] = ['ttm', 1, 20]; save('objects', {**d, 'objects': O, 'warps': w, 'instant': [], 'paint': []}); print('objects', len(O), w)
