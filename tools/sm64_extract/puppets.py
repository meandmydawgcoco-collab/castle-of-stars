"""puppets.py: Mario 64's animated characters as stiff pieces (one per bone) and their animations worked out, frame by frame
-> external/extracted/sm64/puppets/<name>.json {bones: [{materials, flat}], anims: [[[x y z qx qy qz qw] per bone] per frame], collision}"""
import json, re, sys
import numpy as np
import things; from things import Things, ROOT, SRC, strip, us, maps, model, actor_textures
import collision
OUT = ROOT / 'external/extracted/sm64/puppets'
# name: (course, geo layout, actor folder, [animations wanted, by their number], collision)
CAST = {'whomp': ('wf', 'whomp_geo', 'whomp', [0, 1], 'whomp_seg6_collision_06020A0C')}
def ints(t): return [int(x, 0) for x in re.findall(r'-?0x[0-9a-fA-F]+|-?\d+', t)]
def anims(actor):
    """the actor's animations in the order of its table: (frames, values, index)"""
    V, I, A, T = {}, {}, {}, []
    for f in sorted((SRC / 'actors' / actor / 'anims').glob('*.inc.c')):
        t = us(strip(f.read_text(errors='replace')))
        for n, b in re.findall(r's16\s+(\w+)\[\]\s*=\s*\{(.*?)\}', t, re.S): V[n] = [(x + 0x8000 & 0xFFFF) - 0x8000 for x in ints(b)]
        for n, b in re.findall(r'u16\s+(\w+)\[\]\s*=\s*\{(.*?)\}', t, re.S): I[n] = ints(b)
        for n, b in re.findall(r'struct Animation\s+(\w+)\s*=\s*\{(.*?)\n\}', t, re.S): a = [x.strip() for x in b.split(',')]; A[n] = (int(a[0], 0), int(a[1], 0), int(a[4], 0), a[6], a[7])
        for b in re.findall(r'struct Animation \*const\s+\w+\[\]\s*=\s*\{(.*?)\}', t, re.S): T += re.findall(r'&?(\w+)', b)
    return [(A[n][0], A[n][1], A[n][2], V[A[n][3]], I[A[n][4]]) if n in A else None for n in T]
def T(x, y, z): m = np.eye(4); m[:3, 3] = x, y, z; return m
def R(x, y, z):
    x, y, z = np.radians([x, y, z]); c, q = np.cos, np.sin; m = np.eye(4)
    m[:3, :3] = np.array([[c(z), -q(z), 0], [q(z), c(z), 0], [0, 0, 1]]) @ np.array([[c(y), 0, q(y)], [0, 1, 0], [-q(y), 0, c(y)]]) @ np.array([[1, 0, 0], [0, c(x), -q(x)], [0, q(x), c(x)]]); return m
def quat(m):
    w = np.sqrt(max(0, 1 + m[0, 0] + m[1, 1] + m[2, 2])) / 2; x = np.sqrt(max(0, 1 + m[0, 0] - m[1, 1] - m[2, 2])) / 2; y = np.sqrt(max(0, 1 - m[0, 0] + m[1, 1] - m[2, 2])) / 2; z = np.sqrt(max(0, 1 - m[0, 0] - m[1, 1] + m[2, 2])) / 2
    return [float(v) for v in (np.copysign(x, m[2, 1] - m[1, 2]), np.copysign(y, m[0, 2] - m[2, 0]), np.copysign(z, m[1, 0] - m[0, 1]), w)]
def walk(c, geo, an, frame):
    """the layout with an animation's frame: [(display list, layer, matrix, flat)]"""
    out = []; idx = 0; first = True
    def val():
        nonlocal idx
        n, o = an[4][idx], an[4][idx + 1]; idx += 2; return an[3][o + min(frame, n - 1)]
    stack = [(np.eye(4), False)]; cur = stack[0]; cases = []; pending = False; skip = None
    for op, a in c.geo[geo]:
        f = lambda q: [float(eval(x)) for x in q]
        if op == 'GEO_OPEN_NODE': stack.append(cur); cases.append([pending, 0]); pending = False; continue
        if op == 'GEO_CLOSE_NODE':
            stack.pop(); cases and cases.pop()
            if skip is not None and len(cases) < skip: skip = None
            continue
        if op in ('GEO_END', 'GEO_RETURN'): break
        P, flat = stack[-1]
        if skip is None and cases and cases[-1][0]:
            cases[-1][1] += 1
            if cases[-1][1] > 1: skip = len(cases)
        cur = (P, flat); pending = op == 'GEO_SWITCH_CASE'; draw = None
        if op == 'GEO_ANIMATED_PART':
            v = [0., 0, 0]
            if first: v = [val(), val(), val()]; first = False
            r = [val() * 360 / 65536 for _ in range(3)]; t = f(a[1:4]); cur = (P @ T(*(t[i] + v[i] for i in range(3))) @ R(*r), flat); draw = (a[4], a[0])
        elif op in ('GEO_TRANSLATE_NODE',): cur = (P @ T(*f(a[1:4])), flat)
        elif op == 'GEO_TRANSLATE_NODE_WITH_DL': cur = (P @ T(*f(a[1:4])), flat); draw = (a[4], a[0])
        elif op == 'GEO_ROTATION_NODE': cur = (P @ R(*f(a[1:4])), flat)
        elif op == 'GEO_ROTATION_NODE_WITH_DL': cur = (P @ R(*f(a[1:4])), flat); draw = (a[4], a[0])
        elif op in ('GEO_SCALE', 'GEO_SCALE_WITH_DL'): m = np.eye(4); m[:3, :3] *= int(a[1], 0) / 65536; cur = (P @ m, flat); draw = (a[2], a[0]) if op.endswith('DL') else None
        elif op == 'GEO_BILLBOARD': cur = (P, True)
        elif op == 'GEO_DISPLAY_LIST': draw = (a[1], a[0])
        if draw and skip is None and draw[0] not in ('NULL', '0'): out.append((*draw, *cur))
    return out
def main(name):
    course, geo, actor, want, col = CAST[name]; c = Things(course); A = anims(actor); tx = {**model.textures(), **actor_textures()}; D = {'bones': [], 'anims': [], 'loop': []}
    first = walk(c, geo, A[want[0]], 0)
    for dl, layer, M, flat in first:
        k = np.linalg.norm(M[:3, 0]); m = np.eye(4); m[:3, :3] *= k; out = {}; c.draw(dl, layer, m, out)
        D['bones'].append({'name': dl, 'flat': flat, 'materials': [{'layer': l, 'texture': t, 'file': tx.get(t) if t else None, 'wrap': cm, 'corners': q['corners']} for (l, t, cm, fade), q in out.items()]})
    for w in want:
        F = []
        for i in range(A[w][2]):
            B = []
            for dl, layer, M, flat in walk(c, geo, A[w], i): r = M[:3, :3] / np.linalg.norm(M[:3, 0]); B.append([round(float(v), 5) for v in (*M[:3, 3], *([0, 0, 0, 1] if flat else quat(r)))])
            F.append(B)
        D['anims'].append(F)
    if col:
        col = col if col in maps() else next(k for k in maps() if k.startswith(name)); v, t, w = collision.read(maps()[col]); M = first[0][2].copy(); M[:3, :3] /= np.linalg.norm(M[:3, 0]); i = np.linalg.inv(M)      # with the first piece, the body
        D['collision'] = {'vertices': [[round(float(q), 2) for q in (i @ [*p, 1])[:3]] for p in v], 'triangles': t}
    OUT.mkdir(parents=True, exist_ok=True); (OUT / f'{name}.json').write_text(json.dumps(D)); print(name, len(D['bones']), 'pieces', [len(a) for a in D['anims']], 'frames'); return D
if __name__ == '__main__':
    for n in sys.argv[1:] or CAST: main(n)
