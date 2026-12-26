"""model.py <course> [area ...]: the visible model of a Mario 64 course's areas from the Render96ex source: its display
lists are run like the N64 would, and the triangles kept by layer and texture, in external/extracted/sm64/<course>/."""
import json, re, sys
from functools import lru_cache
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]; SRC = ROOT / 'external/repos/render96ex'
strip = lambda t: re.sub(r'//.*?$|/\*.*?\*/', '', t, flags=re.S | re.M)

def split(s):
    out, depth, cur = [], 0, ''
    for c in s:
        if c == ',' and not depth: out.append(cur.strip()); cur = ''; continue
        depth += (c in '({') - (c in ')}'); cur += c
    return out + [cur.strip()] if cur.strip() else out

def us(text):
    """#ifdef VERSION_x parts as the US game has them; the PC port's own conditions as 'not set'"""
    keep, out = [], []
    for line in text.splitlines():
        s = line.strip()
        if re.match(r'#\s*if', s): v = 'VERSION_US' in s; neg = 'ndef' in s or '!' in s; keep.append(v != neg)
        elif s.startswith('#else'): keep[-1] = not keep[-1]
        elif s.startswith('#endif'): keep.pop()
        elif all(keep): out.append(line)
    return '\n'.join(out)

@lru_cache(None)
def textures():
    t = {}
    for f in list((SRC / 'bin').glob('*.c')) + list((SRC / 'levels').glob('**/*.c')):
        for name, body in re.findall(r'(?:Texture|u8)\s+(\w+)\[\]\s*=\s*\{(.*?)\}', us(strip(f.read_text(errors='replace'))), re.S):
            m = re.search(r'#include\s+"([^"]+)\.inc\.c"', body)
            if m: t[name] = m.group(1) + '.png'
    return t

class Course:
    def __init__(s, name):
        s.vtx, s.dl, s.light, s.name = {}, {}, {}, name
        for f in sorted(f for f in (SRC / 'levels' / name).glob('**/*.inc.c') if f.name not in ('geo.inc.c', 'collision.inc.c', 'macro.inc.c', 'trajectory.inc.c')):
            t = us(strip(f.read_text()))
            for n, b in re.findall(r'\bVtx\s+(\w+)\[\]\s*=\s*\{(.*?)\n\};', t, re.S):
                num = [[int(x, 0) for x in re.findall(r'-?0x[0-9a-fA-F]+|-?\d+', r)] for r in re.findall(r'\{\{\{.*?\}\}\}|\{\{\s*\{.*?\}\s*\}\}', b, re.S)]; assert all(len(r) == 10 for r in num), n; s.vtx[n] = num
            for n, b in re.findall(r'\bGfx\s+(\w+)\[\]\s*=\s*\{(.*?)\n\};', t, re.S):
                s.dl[n] = [(m.group(1), split(m.group(2))) for m in re.finditer(r'\b(gs\w+)\(((?:[^()]|\([^()]*\))*)\)', b)]
            for n, b in re.findall(r'\bLights1\s+(\w+)\s*=\s*gdSPDefLights1\((.*?)\);', t, re.S): s.light[n] = [int(x, 0) for x in re.findall(r'0x[0-9a-fA-F]+|\d+', b)][:6]
    def run(s, name, layer, out, st=None):
        st = st if st is not None else {'v': {}, 'tex': None, 'on': False, 'lit': True, 'col': [255] * 3, 'cm': ('G_TX_WRAP', 'G_TX_WRAP'), 'size': (32, 32), 'comb': ''}
        for op, a in s.dl[name]:
            if op in ('gsSPDisplayList', 'gsSPBranchList'): s.run(a[0], layer, out, st)
            if op in ('gsSPSetGeometryMode', 'gsSPClearGeometryMode') and 'CULL_BACK' in a[0]: st['two'] = op[4] == 'C'
            if op in ('gsSPDisplayList', 'gsSPBranchList'): pass
            elif op == 'gsSPVertex':
                arr, _, off = a[0].partition('+'); off = int(off or '0', 0)
                for i in range(min(int(a[1], 0), len(s.vtx[arr.strip()]) - off)): st['v'][int(a[2], 0) + i] = s.vtx[arr.strip()][off + i]
            elif op == 'gsSP2Triangles': s.tri(st, layer, out, a[0:3]); s.tri(st, layer, out, a[4:7])
            elif op == 'gsSP1Triangle': s.tri(st, layer, out, a[0:3])
            elif op == 'gsSPLight' and a[0].endswith('.l') and a[1] in ('1',): st['col'] = s.light[a[0].strip('&').split('.')[0]][3:6]
            elif op == 'gsDPSetTextureImage': st['tex'] = a[3]
            elif op == 'gsDPLoadTextureBlock': st['tex'] = a[0]; st['size'] = (int(a[3], 0), int(a[4], 0)); st['cm'] = (a[6], a[7])
            elif op == 'gsSPTexture': st['on'] = a[4] == 'G_ON'; st['uv'] = tuple(int(q, 0) / 65536 if int(q, 0) < 0xFFFF else 1 for q in a[:2]) if st['on'] else st.get('uv', (1, 1))
            elif op == 'gsDPSetTile' and a[4] == 'G_TX_RENDERTILE': st['cm'] = (a[9], a[6])
            elif op == 'gsDPSetTileSize': st['size'] = tuple((eval(x.replace('G_TEXTURE_IMAGE_FRAC', '2')) >> 2) + 1 for x in a[3:5])
            elif op == 'gsDPSetCombineMode': st['comb'] = a[0]
            elif op == 'gsDPSetEnvColor': st['env'] = int(a[3], 0); st['envc'] = tuple(int(q, 0) for q in a[:3])
            elif op == 'gsSPSetGeometryMode' and 'TEXTURE_GEN' in a[0]: st['gen'] = True; st['lit'] = st['lit'] or 'G_LIGHTING' in a[0]
            elif op == 'gsSPClearGeometryMode' and 'TEXTURE_GEN' in a[0]: st['gen'] = False
            elif op == 'gsSPSetGeometryMode' and 'G_LIGHTING' in a[0]: st['lit'] = True
            elif op == 'gsSPClearGeometryMode' and 'G_LIGHTING' in a[0]: st['lit'] = False
            elif not re.match(r'gs(DP(Pipe|Load|Tile)Sync|DPLoadBlock|DPSet(CycleType|DepthSource|FogColor|RenderMode|Tile|EnvColor|TextureFilter|TextureLUT|AlphaCompare|PrimColor|TexturePersp|BlendColor)|SP(FogPosition|EndDisplayList|SetGeometryMode|ClearGeometryMode|Light|NumLights|FogFactor))', op): print('  not handled:', op, a)
    def tri(s, st, layer, out, idx):
        tex = st['tex'] if st['on'] and 'G_CC_SHADE' != st['comb'] else None
        m = out.setdefault((layer, tex, st['cm'] if tex else None, 'over' if 'BLENDRGB' in st['comb'] else 'FADE' in st['comb']), {'corners': []})
        row = []
        for i in idx:
            x, y, z, _, u, v, r, g, b, al = st['v'][int(i, 0)]
            if 'FADE' in st['comb'] and 'TRANSPARENT' in layer: al = st.get('env', 255)                      # (as see-through as the whole piece is told to be)
            nor = [c - 256 if c > 127 else c for c in (r, g, b)] if st['lit'] and (r, g, b) != (255, 255, 255) else None          # (all white is a colour, no direction: pictures without light)
            if st.get('gen') and tex and nor: u, v = (nor[0] / 254 + .5) * 32 * st['size'][0] / st.get('uv', (1, 1))[0], (.5 - nor[1] / 254) * 32 * st['size'][1] / st.get('uv', (1, 1))[1]      # (a mirror: seen from the front)
            if st['comb'] == 'G_CC_FADEA' and tex: r, g, b = st.get('envc', (255, 255, 255))          # (the picture in the colour that is set, not the corners': flames, the glow of torches)
            if 'DECAL' in st['comb'] and tex: r = g = b = 255; nor = nor if st.get('gen') and not tex.startswith('star_') else None          # (the bare picture: what stands at the corners is not looked at. The wings of the cap have black there; metal is a mirror and stays round; a star shines by itself, or a blue light makes it green)
            row.append([x, y, z, u / 32 * st.get('uv', (1, 1))[0] / st['size'][0], v / 32 * st.get('uv', (1, 1))[1] / st['size'][1], *(st['col'] if nor and st['comb'] != 'G_CC_FADEA' else (r, g, b)), al, *(nor or (0, 0, 0))])
        m['corners'] += row + (row[::-1] if st.get('two') else [])

def rooms(geo):
    """which rooms each list is drawn from: Mario 64 only draws the room he is in and what can be seen from there"""
    t = us(strip(geo.read_text())); L = {m[1]: m[2] for m in re.finditer(r'const GeoLayout (\w+)\[\] = \{(.*?)\n\};', t, re.S)}; where = {}
    for b in L.values():
        if 'geo_switch_area' in b:
            for i, k in enumerate(re.findall(r'GEO_BRANCH\(\s*1\s*,\s*(\w+)', b[b.index('geo_switch_area'):])):
                for dl in re.findall(r'GEO_DISPLAY_LIST\(\s*\w+\s*,\s*(\w+)', L[k]): where[dl] = where.get(dl, 0) | 1 << i
    return where
def area(c, course, n):
    out, geo = {}, SRC / 'levels' / course / 'areas' / n / 'geo.inc.c'
    lists = re.findall(r'GEO_DISPLAY_LIST\(\s*(\w+)\s*,\s*(\w+)\s*\)', us(strip(geo.read_text())))
    where = rooms(geo) if course == 'bbh' else {}
    for layer, dl in dict.fromkeys(lists) if where else lists:
        if dl in c.dl:
            L = {}; c.run(dl, layer, L)
            for k, m in L.items(): out.setdefault((*k, where.get(dl, 0)), {'corners': []})['corners'] += m['corners']
        else: print('  no list', dl)
    return out

if __name__ == '__main__':
    course = sys.argv[1]; c = Course(course); O = ROOT / 'external/extracted/sm64' / course; O.mkdir(parents=True, exist_ok=True)
    for n in sys.argv[2:] or sorted(p.name for p in (SRC / 'levels' / course / 'areas').iterdir()):
        mats = []
        for (layer, tex, cm, fade, seen), m in area(c, course, n).items():
            f = textures().get(tex) if tex else None
            if tex and not (f and (SRC / f).exists()): print('  texture missing', tex, f)
            mats.append({'layer': layer, 'texture': tex, 'file': f, 'wrap': cm, 'over': fade == 'over', 'fade': fade is True, 'rooms': seen, 'corners': m['corners']})
        (O / f'area_{n}_model.json').write_text(json.dumps(mats))
        xs = [v for m in mats for v in m['corners']]; print(course, 'area', n, len(mats), 'materials', len(xs) // 3, 'triangles', [(min(v[i] for v in xs), max(v[i] for v in xs)) for i in range(3)] if xs else '')
        if (course, n) == ('castle_inside', '1'):          # (the light that shows where to look up is drawn by a function: apart)
            L = {}; c.run('dl_castle_lobby_wing_cap_light', 'LAYER_TRANSPARENT', L); (O / 'light.json').write_text(json.dumps({'materials': [{'layer': l, 'texture': t, 'file': textures().get(t), 'wrap': w, 'over': f == 'over', 'corners': m['corners']} for (l, t, w, f), m in L.items()]}))
        if '-v' in sys.argv or course == 'bob': [print('   ', m['layer'], m['texture'], m['file'], m['wrap'], len(m['corners']) // 3) for m in mats]
