"""collision.py <course>: a Mario 64 course's collision from the Render96ex source (external/repos/render96ex/levels)
to external/extracted/sm64/<course>/area_N_collision.json + .obj: vertices, triangles by surface type, water boxes."""
import json, re, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
NUM = r'-?(?:0x[0-9A-Fa-f]+|\d+)'

def arrays(text, version='VERSION_US'):
    """The file's collision maps, by name: comments gone, #ifdef VERSION_x parts as the US game has them."""
    text = re.sub(r'//.*|/\*.*?\*/', '', text); keep, out = [], []
    for line in text.splitlines():
        s = line.strip()
        if s.startswith('#if'):
            names = re.findall(r'VERSION_\w+', s)
            if not names: raise SystemExit(f'unknown condition {s}')
            keep.append((version in names) != ('ndef' in s or '!' in s))
        elif s.startswith('#else'): keep[-1] = not keep[-1]
        elif s.startswith('#endif'): keep.pop()
        elif all(keep): out.append(line)
    return re.findall(r'const Collision (\w+)\[\]\s*=\s*\{(.*?)\};', '\n'.join(out), re.S)

def read(text):
    verts, tris, water, declared, surface = [], [], [], {}, None
    for name, args in re.findall(r'\b(COL_\w+)\(([^)]*)\)', text):
        a = [x.strip() for x in args.split(',') if x.strip()]
        n = lambda: [int(x, 0) for x in a if re.fullmatch(NUM, x)]
        if name == 'COL_VERTEX_INIT': declared['vertices'] = n()[0]
        elif name == 'COL_VERTEX': verts.append(n())
        elif name == 'COL_TRI_INIT': surface = a[0]; declared['triangles'] = declared.get('triangles', 0) + int(a[1], 0)
        elif name in ('COL_TRI', 'COL_TRI_SPECIAL'): tris.append({'v': n()[:3], 'surface': surface, 'param': (n()[3:] or [None])[0]})
        elif name == 'COL_WATER_BOX': water.append(n())
        elif name not in ('COL_INIT', 'COL_TRI_STOP', 'COL_END', 'COL_WATER_BOX_INIT', 'COL_SPECIAL_INIT'):
            raise SystemExit(f'unknown command {name}')
    assert declared['vertices'] == len(verts), (declared, len(verts))
    assert declared['triangles'] == len(tris), (declared, len(tris))
    assert all(0 <= i < len(verts) for t in tris for i in t['v'])
    return verts, tris, water

def main(course):
    out = ROOT / 'external/extracted/sm64' / course; out.mkdir(parents=True, exist_ok=True)
    for f in sorted((ROOT / 'external/repos/render96ex/levels' / course).glob('areas/*/collision.inc.c')):
      maps = arrays(f.read_text()); assert maps, f
      for n, (name, text) in enumerate(maps):
        verts, tris, water = read(text); area = f.parent.name + ('' if len(maps) == 1 or name.endswith(f'_area_{f.parent.name}_collision') else '_' + name)          # (the castle's basement: the room itself, and the wall at Dire, Dire Docks in both places)
        (out / f'area_{area}_collision.json').write_text(json.dumps({'vertices': verts, 'triangles': tris, 'water': water}))
        kinds = {}
        for t in tris: kinds.setdefault(t['surface'], []).append(t['v'])
        with open(out / f'area_{area}_collision.obj', 'w') as o:
            o.writelines('v %d %d %d\n' % tuple(v) for v in verts)
            for k, ts in kinds.items(): o.write(f'g {k}\n'); o.writelines('f %d %d %d\n' % tuple(i + 1 for i in t) for t in ts)
        box = [(min(v[i] for v in verts), max(v[i] for v in verts)) for i in range(3)]
        print(f'{course} area {area}: {len(verts)} vertices, {len(tris)} triangles, {len(water)} water, {len(kinds)} surfaces, x/y/z {box}')
for c in sys.argv[1:]: main(c)
