"""objects.py <course> ...: everything Mario 64 places in a course's areas (level script, macro and special objects), where it
leads (warps) and what it looks like -> external/extracted/sm64/<course>/area_N_objects.json"""
import json, re, sys
from pathlib import Path
from model import SRC, ROOT, split, strip, us
CALL = lambda t: [(m.group(1), split(m.group(2))) for m in re.finditer(r'\b([A-Z][A-Z0-9_]+)\(((?:[^()]|\((?:[^()]|\([^()]*\))*\))*)\)', t)]
def num(x, env={}):
    try: return int(x, 0)
    except ValueError: pass
    x = re.sub(r'DIALOG_0*(\d+)', r'\1', x)
    try: return eval(x, {}, env)
    except Exception: return x
def presets():
    names = re.findall(r'^\s*(macro_\w+)', strip((SRC / 'include/macro_preset_names.h').read_text()), re.M); t = strip((SRC / 'include/macro_presets.h').read_text())
    rows = [split(r) for r in re.findall(r'\{([^{}]*)\}', t[t.index('MacroObjectPresets'):])]; M = {n: r for n, r in zip(names, rows)}
    t = us(strip((SRC / 'include/special_preset_names.h').read_text())); val, S, V = -1, {}, {}
    t2 = strip((SRC / 'include/special_presets.h').read_text()); by = {int(r[0], 0): r for r in (split(x) for x in re.findall(r'\{([^{}]*)\}', t2[t2.index('SpecialObjectPresets'):]))}
    for n, v in re.findall(r'(special_\w+)\s*(?:=\s*(\w+))?', t):
        val = (V[v] if v in V else int(v, 0)) if v else val + 1; V[n] = val; S[n] = by.get(val)
    return M, S
def functions(t): return {n: CALL(b) for n, b in re.findall(r'LevelScript\s+(\w+)\[\]\s*=\s*\{(.*?)\n\};', t, re.S)}
IDS = {n: int(v, 0) for n, v in re.findall(r'#define\s+(MODEL_\w+)\s+(0x[0-9A-Fa-f]+|\d+)', (SRC / 'include/model_ids.h').read_text())}
ACT = {f'ACT_{i}': 1 << (i - 1) for i in range(1, 7)}; ACT['ALL_ACTS'] = 63
def main(course):
    M, S = presets(); t = us(strip((SRC / f'levels/{course}/script.c').read_text())); F = functions(t); G = functions(us(strip((SRC / 'levels/scripts.c').read_text())))
    entry = F[f'level_{course}_entry']; geo = {}
    def models(calls):
        for n, a in calls:
            if n == 'LOAD_MODEL_FROM_GEO': geo[a[0]] = a[1]
            elif n == 'LOAD_MODEL_FROM_DL': geo[a[0]] = ('dl', a[1], a[2])
            elif n == 'JUMP_LINK' and a[0] in {**G, **F}: models({**G, **F}[a[0]])
    models(entry); area, A = None, {}; mario = None
    def walk(calls):
        nonlocal area, mario
        for n, a in calls:
            if n == 'AREA': area = str(num(a[0])); A[area] = {'objects': [], 'warps': {}, 'instant': [], 'paint': []}
            elif n == 'END_AREA': area = None
            elif n == 'MARIO_POS': mario = {'area': str(num(a[0])), 'yaw': num(a[1]), 'pos': [num(x) for x in a[2:5]]}
            elif n == 'JUMP_LINK' and a[0] in F: walk(F[a[0]])
            elif area is None: continue
            elif n in ('OBJECT', 'OBJECT_WITH_ACTS'): A[area]['objects'].append({'from': 'script', 'model': a[0], 'pos': [num(x) for x in a[1:4]], 'rot': [num(x) for x in a[4:7]], 'param': num(a[7]), 'beh': a[8], 'acts': num(a[9], ACT) if len(a) > 9 else 63})
            elif n == 'WARP_NODE': A[area]['warps'][num(a[0])] = [a[1].replace('LEVEL_', '').lower(), num(a[2]), num(a[3])]
            elif n == 'PAINTING_WARP_NODE': A[area]['paint'].append([num(a[0]), a[1].replace('LEVEL_', '').lower(), num(a[2]), num(a[3])])
            elif n == 'INSTANT_WARP': A[area]['instant'].append([num(x) for x in a])
    walk(entry); O = ROOT / 'external/extracted/sm64' / course
    for n, d in A.items():
        for f in sorted((SRC / f'levels/{course}/areas/{n}').glob('**/macro.inc.c')):
            for c, a in CALL(us(strip(f.read_text()))):
                if not c.startswith('MACRO_OBJECT') or c == 'MACRO_OBJECT_END': continue
                p = M[a[0]]; d['objects'].append({'from': 'macro', 'preset': a[0], 'beh': p[0], 'model': p[1], 'param': num(a[5]) if len(a) > 5 else num(p[2]), 'rot': [0, num(a[1]), 0], 'pos': [num(x) for x in a[2:5]], 'acts': 63})
        for f in sorted((SRC / f'levels/{course}/areas/{n}').glob('collision.inc.c')):
            for c, a in CALL(us(strip(f.read_text()))):
                if not c.startswith('SPECIAL_OBJECT') or a[0] == 'special_null_start': continue
                p = S[a[0]]; d['objects'].append({'from': 'special', 'preset': a[0], 'beh': p[4], 'model': p[3], 'rot': [0, (num(a[4]) if len(a) > 4 else 0) * 360 / 256, 0], 'param': num(a[5]) if len(a) > 5 else num(p[2]), 'pos': [num(x) for x in a[1:4]], 'acts': 63})
        num_ = {IDS.get(k, k): v for k, v in geo.items()}
        for o in d['objects']: o['geo'] = geo.get(o['model']) or num_.get(IDS.get(o['model']))
        d['mario'] = mario if mario and mario['area'] == n else None; (O / f'area_{n}_objects.json').write_text(json.dumps(d))
        print(course, n, len(d['objects']), 'objects', len(d['warps']), 'warps', len(d['paint']), 'paintings')
if __name__ == '__main__':
    for c in sys.argv[1:]: main(c)
