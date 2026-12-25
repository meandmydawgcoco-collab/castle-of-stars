"""things.py <course> ...: the models and collision of the objects a course places (its geo layouts run in their resting pose)
-> external/extracted/sm64/things/<geo>.json {materials, collision, billboard}"""
import json, re, sys
from functools import lru_cache
from pathlib import Path
import numpy as np
import model; from model import SRC, ROOT, Course, split, strip, us
import collision
CALL = lambda t: [(m.group(1), split(m.group(2))) for m in re.finditer(r'\b(GEO_[A-Z0-9_]+)\(((?:[^()]|\((?:[^()]|\([^()]*\))*\))*)\)', t)]
OUT = ROOT / 'external/extracted/sm64/things'
@lru_cache(None)
def actor_textures():
    t = {}
    for f in (SRC / 'actors').glob('**/*.inc.c'):
        for name, body in re.findall(r'(?:Texture|u8)\s+(\w+)\[\]\s*=\s*\{(.*?)\}', us(strip(f.read_text(errors='replace'))), re.S):
            m = re.search(r'#include\s+"([^"]+)\.inc\.c"', body)
            if m: t[name] = m.group(1) + '.png'
    return t
class Things(Course):
    def __init__(s, course):
        s.vtx, s.dl, s.light, s.name = {}, {}, {}, course
        for f in [*(SRC / 'actors').glob('**/*.inc.c'), *(SRC / 'levels' / course).glob('**/*.inc.c')]:
            if f.name not in ('geo.inc.c', 'collision.inc.c', 'macro.inc.c', 'trajectory.inc.c'): s.load(f)
        s.geo = {}
        for f in [*(SRC / 'actors').glob('**/geo.inc.c'), *(SRC / 'levels' / course).glob('**/geo.inc.c'), SRC / 'levels' / course / 'geo.c']:
            if f.exists(): s.geo.update({n: CALL(b) for n, b in re.findall(r'GeoLayout\s+(\w+)\[\]\s*=\s*\{(.*?)\n\};', us(strip(f.read_text())), re.S)})
    def load(s, f):
        t = us(strip(f.read_text(errors='replace')))
        for n, b in re.findall(r'\bVtx\s+(\w+)\[\]\s*=\s*\{(.*?)\n\};', t, re.S):
            num = [[int(x, 0) for x in re.findall(r'-?0x[0-9a-fA-F]+|-?\d+', r)] for r in re.findall(r'\{\s*\{\s*\{.*?\}\s*\}\s*\}', b, re.S)]; s.vtx[n] = [r for r in num if len(r) == 10]
        for n, b in re.findall(r'\bGfx\s+(\w+)\[\]\s*=\s*\{(.*?)\n\};', t, re.S): s.dl[n] = [(m.group(1), split(m.group(2))) for m in re.finditer(r'\b(gs\w+)\(((?:[^()]|\([^()]*\))*)\)', b)]
        for n, b in re.findall(r'\bLights1\s+(\w+)\s*=\s*gdSPDefLights1\((.*?)\);', t, re.S): s.light[n] = [int(x, 0) for x in re.findall(r'0x[0-9a-fA-F]+|\d+', b)][:6]
    def draw(s, name, layer, M, out):
        if name in ('NULL', '0') or name not in s.dl: name in ('NULL', '0') or print('   no list', name); return
        part = {}
        try: s.run(name, layer, part)
        except (IndexError, KeyError) as e: print('   list not read', name, repr(e))
        for k, m in part.items():
            for c in m['corners']: c[:3] = (M @ [*c[:3], 1])[:3]; n = M[:3, :3] @ c[9:12]; l = np.linalg.norm(n); c[9:12] = list(n / l * 127) if l else [0, 0, 0]
            out.setdefault(k, {'corners': []})['corners'] += m['corners']
    def layout(s, name, out, M=None, flags=None):
        M = np.eye(4) if M is None else M; stack = [M]; cur = M; skip = None; depth = 0; first = {}
        def T(x, y, z): m = np.eye(4); m[:3, 3] = x, y, z; return m
        def R(x, y, z):
            x, y, z = np.radians([x, y, z]); c, q = np.cos, np.sin
            return np.block([[np.array([[c(z), -q(z), 0], [q(z), c(z), 0], [0, 0, 1]]) @ np.array([[c(y), 0, q(y)], [0, 1, 0], [-q(y), 0, c(y)]]) @ np.array([[1, 0, 0], [0, c(x), -q(x)], [0, q(x), c(x)]]), np.zeros((3, 1))], [np.zeros((1, 3)), 1]])
        f = lambda a: [float(eval(x)) for x in a]; choose = {}; pending = far = False
        for op, a in s.geo[name]:
            if op == 'GEO_OPEN_NODE':
                depth += 1; stack.append(cur)
                if far and skip is None: skip = depth
                far = False; choose[depth] = [pending, 0]; pending = False; continue
            if op == 'GEO_CLOSE_NODE' and not depth: continue
            if op == 'GEO_CLOSE_NODE': choose.pop(depth); depth -= 1; stack.pop(); skip = None if skip is not None and depth < skip else skip; continue
            if op in ('GEO_END', 'GEO_RETURN'): break
            if skip is not None and depth >= skip and not (depth == skip and False): continue
            if depth and choose[depth][0]:
                choose[depth][1] += 1
                if choose[depth][1] > 1: skip = depth; continue      # (a switch: its first case; a range: its nearest)
            P = stack[-1]; cur = P; pending = op in ('GEO_SWITCH_CASE',)
            if op == 'GEO_DISPLAY_LIST': s.draw(a[1], a[0], P, out)
            elif op in ('GEO_ANIMATED_PART', 'GEO_TRANSLATE_NODE_WITH_DL'): cur = P @ T(*f(a[1:4])); s.draw(a[4], a[0], cur, out)
            elif op == 'GEO_TRANSLATE_NODE' : cur = P @ T(*f(a[1:4]))
            elif op == 'GEO_ROTATION_NODE': cur = P @ R(*f(a[1:4]))
            elif op == 'GEO_ROTATION_NODE_WITH_DL': cur = P @ R(*f(a[1:4])); s.draw(a[4], a[0], cur, out)
            elif op == 'GEO_TRANSLATE_ROTATE': cur = P @ T(*f(a[1:4])) @ R(*f(a[4:7]))
            elif op == 'GEO_TRANSLATE_ROTATE_WITH_DL': cur = P @ T(*f(a[1:4])) @ R(*f(a[4:7])); s.draw(a[7], a[0], cur, out)
            elif op in ('GEO_SCALE', 'GEO_SCALE_WITH_DL'): m = np.eye(4); m[:3, :3] *= int(a[1], 0) / 65536; cur = P @ m; op.endswith('DL') and s.draw(a[2], a[0], cur, out)
            elif op in ('GEO_BRANCH', 'GEO_BRANCH_AND_LINK'): s.layout(a[-1], out, P, flags)
            elif op == 'GEO_RENDER_RANGE': far = f(a)[0] > 0
            elif op == 'GEO_BILLBOARD': flags.add('billboard')
            elif op in ('GEO_SHADOW', 'GEO_CULLING_RADIUS', 'GEO_NODE_START', 'GEO_ASM', 'GEO_RENDER_RANGE', 'GEO_NOP_1A', 'GEO_SWITCH_CASE', 'GEO_HELD_OBJECT', 'GEO_BACKGROUND_COLOR'): pass
            else: print('   geo not handled', op, a)
def behaviours():
    t = us(strip((SRC / 'data/behavior_data.c').read_text())); return {n: (re.findall(r'LOAD_COLLISION_DATA\((\w+)\)', b), 'BILLBOARD()' in b) for n, b in re.findall(r'BehaviorScript\s+(\w+)\[\]\s*=\s*\{(.*?)\n\};', t, re.S)}
@lru_cache(None)
def maps():
    m = {}
    for f in [*(SRC / 'levels').glob('**/collision.inc.c'), *(SRC / 'actors').glob('**/collision.inc.c')]:
        if 'areas/1/collision' in f.as_posix() and False: continue
        try: m.update(dict(collision.arrays(f.read_text())))
        except SystemExit: pass
    return m
# what C code hands to objects itself
GIVEN = {'geo_bitdw_000540': 'bitdw_seg7_collision_0700F70C', 'bob_geo_000458': 'bob_seg7_collision_bridge'}
EXTRA = {'wf': ['wf_geo_000B10', 'wf_geo_000B60', 'checkerboard_platform_geo'], 'bitdw': ['geo_bitdw_000588']}      # platforms other objects make
def main(course):
    c = Things(course); B = behaviours(); OUT.mkdir(exist_ok=True); done = {}; tx = {**model.textures(), **actor_textures()}
    for f in sorted((ROOT / 'external/extracted/sm64' / course).glob('area_*_objects.json')):
        for o in json.loads(f.read_text())['objects'] + [{'geo': g, 'beh': 'made by code'} for g in EXTRA.get(course, [])]:
            g = o['geo']
            if not g: continue
            key = g if isinstance(g, str) else g[1]
            col = GIVEN.get(key) or ((B.get(o['beh']) or [[]])[0] or [None])[0]
            if key in done and (done[key] or not col): continue
            out, flags = {}, set()
            if isinstance(g, str):
                if g not in c.geo: print('  no layout', g); continue
                c.layout(g, out, None, flags)
            else: c.draw(g[1], g[2], np.eye(4), out)
            mats = []
            for (layer, t, cm, fade), m in out.items():
                file = tx.get(t) if t else None
                if t and not (file and (SRC / file).exists()): print('   texture missing', key, t, file)
                mats.append({'layer': layer, 'texture': t, 'file': file if file and (SRC / file).exists() else None, 'wrap': cm, 'corners': m['corners']})
            d = {'materials': mats, 'billboard': 'billboard' in flags and len(mats) == 1 or B.get(o['beh'], [0, False])[1], 'collision': None}
            if col:
                if col in maps(): v, t, w = collision.read(maps()[col]); d['collision'] = {'vertices': v, 'triangles': t}
                else: print('   no map', col)
            done[key] = bool(col); (OUT / f'{key}.json').write_text(json.dumps(d)); xs = np.array([k[:3] for m in mats for k in m['corners']] or [[0, 0, 0]])
            print(f'{course} {key} {o["beh"][3:]}: {len(mats)} materials {len(xs)//3} tris {xs.min(0).round()} {xs.max(0).round()} {"billboard" if flags else ""} collision {len(d["collision"]["triangles"]) if d["collision"] else "-"}')
if __name__ == '__main__':
    for x in sys.argv[1:]: main(x)
