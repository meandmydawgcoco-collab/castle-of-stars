"""links.py: every way between the built stages: does its arrival point exist, on floor, clear of other triggers?"""
import sys, json; from pathlib import Path; sys.path.insert(0, str(Path(__file__).parent)); import numpy as np, world as w, limits
S = {}; key = {n: k for k, n in w.STAGE.items()}
for n in w.STAGE.values():
    by = w.By.from_binary(w.szs(w.OUT / f'StageData/{n}Map.szs').get_file(n + 'Map.byml').data)[0]; f = lambda o, k: [float(o[k][a]) for a in 'XYZ']
    S[n] = ([(o['ChangeStageName'], o['ChangeStageId'], f(o, 'Translate'), f(o, 'Scale')) for o in by['AreaList'] if o['UnitConfigName'] == 'ChangeStageArea'], {o['ChangeStageId']: f(o, 'Translate') for o in by['PlayerStartInfoList'] if o['UnitConfigName'] == 'PlayerStartObjNoLink'})
bad = 0
for n, (ways, _) in S.items():
    for to, i, *_ in ways:
        p = S.get(to, ([], {}))[1].get(i); why = []
        if p is None: why = ['no arrival point']
        else:
            c = json.loads((w.SM / f'{key[to][0]}/area_{w.level.of(*key[to])}_collision.json').read_text()); V = np.array(c['vertices'], float)
            if not w.floor_near(V, c, p[0], p[2], p[1]): why.append('no floor')
            why += [f'inside the way to {a}' for a, _, t, s in S[to][0] if abs(p[0] - t[0]) < s[0] * 500 + 60 and abs(p[2] - t[2]) < s[2] * 500 + 60 and t[1] - 160 < p[1] < t[1] + s[1] * 1000]
        bad += bool(why); print('BAD' if why else 'ok ', n, '->', to, i, [round(x) for x in p] if p else '', ', '.join(why))
print('bad:', bad)
