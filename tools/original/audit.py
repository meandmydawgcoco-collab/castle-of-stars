"""audit.py [stage ...]: does everything Mario 64 draws and everything solid in it have a counterpart in Odyssey?
Its own code runs through every act of every level, goes to each object and punches it; whatever it reports is held against what the game was given (core.txt). -> external/audit.json, exit 1 when something is missing.
audit.py --more: what was seen here and not by survey.py goes into external/pieces.json, so that the next build has it"""
import collections, ctypes as C, json, multiprocessing as mp, os, re, sys, time
from pathlib import Path
R = Path(__file__).resolve().parents[2]; CORE = next((p for p in (R / 'build/world/romfs/SM64/core.txt', R / 'port/mods/SM64InOdyssey/romfs/SM64/core.txt') if p.exists()), None)          # (none before the first build: --more does without)
def given():
    S = {}; s = None
    for l in CORE.read_text(encoding='utf8').splitlines():
        w = l.split()
        if not w or w[0] == 'end': continue
        if w[0] == 'stage': s = S.setdefault(w[1], {'at': None, 'part': collections.Counter(), 'solid': collections.Counter()}); s['at'] = (int(w[2]), int(w[3])) if int(w[2]) else s['at']
        elif w[0] == 'part': s['part'][re.sub(r'_(mtl|mir).*', '', w[1])] += 1
        elif w[0] == 'solid': s['solid'][w[1] + ' %.2f' % float(w[2])] += 1
    return {k: v for k, v in S.items() if v['at']}
SPIN = [('7800', '7828', '7850', '7878'), ('78A0', '78C8', '78F0', '7918'), ('7940', '7968', '7990', '79B8')]
SIDE = {f'coin_seg3_dl_0300{q}': f'coin_seg3_dl_0300{f[0]}' for f in SPIN for q in f}
plain = lambda n: SIDE.get(n, n)          # (Odyssey turns one whole coin)
def tris():          # drawing lists that draw nothing at all (lights only) are not missed
    src = R / 'external/repos/render96ex'; body = {}
    for f in [*src.glob('actors/**/*.inc.c'), *src.glob('levels/**/*.inc.c'), *src.glob('bin/*.c')]:
        for n, t in re.findall(r'^(?:const |static )*Gfx (\w+)\[\] = \{(.*?)^\};', f.read_text(errors='replace'), re.M | re.S): body[n] = t
    def draws(n, deep=0): t = body.get(n, 'Triangle'); return 'Triangle' in t or 'Rectangle' in t or deep < 9 and any(draws(m, deep + 1) for m in re.findall(r'gsSP(?:DisplayList|BranchList)\((\w+)', t))
    return {n for n in body if not draws(n)}
def run(a):
    try: return run_(a)
    except OSError as e: print('CRASH', a, e, flush=True); return a[0], a[2], {}, {}, {}, -2, {}, []
def run_(a):
    st, (lev, area), act, late = a; sys.path.insert(0, str(R / 'tools/original')); import coretest as T; from survey import NATIVE; os.nice(19) if hasattr(os, 'nice') else C.windll.kernel32.SetPriorityClass(C.windll.kernel32.GetCurrentProcess(), 0x40)
    T.D.core_start(b'.'); T.D.core_progress(b'\x3f' * 3 + bytes(22), 0x10) if lev in (6, 26, 16) else None; best = collections.Counter(); sol = collections.Counter(); who = {}; layer = {}; fixed = set(); t0 = time.time(); cut = 0
    if late: T.D.core_progress(b'\xff' * 25, 0x30); T.D.core_castle(1, 0x1EF003F)          # (late in the game: all stars had, the cannons open, the three caps' boxes solid)
    if not T.D.core_go(lev, area, act): return st, act, {}, {}, {}, -1, {}, []
    def note(p):
        n = collections.Counter()
        for q in p:
            d = plain(T.D.core_dl(q.dl).decode()); b = T.who(q.obj)[0]
            if b in NATIVE: fixed.add((b, d)); continue
            n[d] += 1; layer[d] = q.layer; who.setdefault(d, set()).add(b)
        for d, v in n.items(): best[d] = max(best[d], v)
        for d, v in collections.Counter(q.shape.decode() + ' %.2f' % (sum(x * x for x in q.m[:3]) ** .5) for q in T.solids() if T.who(q.obj)[0] not in NATIVE).items(): sol[d] = max(sol[d], v)          # (shape and size, as survey.py has them)
    p, s = T.tick(); at = [(s.x, s.y, s.z)] + [tuple(q.m[9:]) for q in p]; v = (C.c_float * 3)(); at += [tuple(v) for i in range(240) if T.D.core_objat(i, v)]; seen = set()
    if lev == 11:          # (Wet-Dry World's town is only there once he is in it)
        for _ in range(6): p, s = T.tick(T.Follow(on=1, x=12288 - 500, y=-1400, z=-3300, action=0x0C400201))
        at += [tuple(q.m[9:]) for q in p] + [tuple(v) for i in range(240) if T.D.core_objat(i, v)]
    if (lev, area) == (36, 2):          # (the mountain slide's other two parts, where they stand in the one slide)
        for w in ((-5120, -4168, -10240), (-5476, -14380, -8012)):
            T.D.core_place(*map(C.c_float, w)); p = [T.tick(T.Follow(on=1, x=w[0], y=w[1], z=w[2], action=0x0C400201)) for _ in range(6)][-1][0]; at += [tuple(q.m[9:]) for q in p] + [tuple(v) for i in range(240) if T.D.core_objat(i, v)]
    for q in at:
        c = tuple(round(x / 400) for x in q)
        if c in seen: continue
        seen.add(c)
        if time.time() - t0 > 40: cut += 1; continue
        if (lev, area) == (36, 2): T.D.core_place(*q)
        for i in range(20):
            p, s = T.tick(T.Follow(on=1, x=q[0], y=q[1], z=q[2], action=0x0C400201, punch=i % 8 == 5))
            if (s.level, s.area) == (lev, area): note(p); continue
            for _ in range(60):
                T.D.core_go(lev, area, act); [T.tick() for _ in range(3)]; p, s = T.tick()
                if (s.level, s.area) == (lev, area): break
            break
    return st, act, dict(best), dict(sol), {k: sorted(v) for k, v in who.items()}, cut, layer, sorted(fixed)
if __name__ == '__main__':
    more = '--more' in sys.argv; sys.argv = [a for a in sys.argv if a != '--more']; from survey import LEVELS; G = {k: {'at': v[:2]} for k, v in LEVELS.items()} if more else given(); G = {k: v for k, v in G.items() if not [a for a in sys.argv[1:] if a[0] != '-'] or k in sys.argv[1:]}; J = [(k, v['at'], a, late) for late in (0, 1) for k, v in G.items() for a in ((1, 2, 3, 4, 5, 6) if v['at'][0] in (9, 24, 12, 5, 7, 22, 8, 23, 4, 10, 11, 36, 13, 14, 15) else (1,))]
    O = {}; W = {}; X = {}; Y = {}; N = {}; nothing = tris()
    with mp.Pool(6, maxtasksperchild=1) as P:
        for n_, (st, act, b, s, w, cut, y, fx) in enumerate(P.imap_unordered(run, J, 1)):
            print('@', n_ + 1, len(J), flush=True)          # (for the builder's bar)
            o = O.setdefault(st, {'part': collections.Counter(), 'solid': collections.Counter()}); Y.setdefault(st, {}).update(y); N.setdefault(st, set()).update(fx); [W.setdefault(st, {}).setdefault(k, set()).update(v) for k, v in w.items()]
            for k, v in b.items(): o['part'][k] = max(o['part'][k], v)
            for k, v in s.items(): o['solid'][k] = max(o['solid'][k], v)
            if cut: X.setdefault(st, []).append((act, cut))
    bad = 0; out = {}
    for st in {} if more else G:          # (40 puffs at once are where world.py stops)
        have = collections.Counter()
        for k, v in G[st]['part'].items(): have[plain(k)] += v
        for kind, h in (('part', have), ('solid', G[st]['solid'])):
            m = {k: (v, h[k]) for k, v in O[st][kind].items() if v > h[k] and k not in nothing and not (h[k] >= 40 and any('Explosion' in x or 'Smoke' in x or 'Sparkle' in x for x in W[st].get(k, [])))}; out.setdefault(st, {})[kind] = m; bad += len(m)
            by = collections.defaultdict(list); [by[' '.join(sorted(W[st].get(k, ['?']))) if kind == 'part' else 'solid'].append(f'{k.split("_dl_")[0]} {v}/{n}') for k, (v, n) in m.items()]
            for w, l in by.items(): print(f'{st}: {w}: {", ".join(sorted(set(l))[:4])}{" ..." if len(set(l)) > 4 else ""}')
        if not any(out[st].values()): print(st, 'all there:', len(O[st]['part']), 'kinds of pieces,', len(O[st]['solid']), 'solid')
        if '-v' in sys.argv: print('   built into the level:', ', '.join(sorted({b for b, d in N[st]})))
        if st in X: print('   not finished (act, places left):', X[st])
    if more:
        J_ = R / 'external/pieces.json'; P_ = json.loads(J_.read_text()); key = {tuple(v[:2]): k for k, v in LEVELS.items()}
        for st in G:
            e = P_.get(key.get(G[st]['at']))
            if not e: print(st, 'not surveyed'); continue
            for k, v in O[st]['part'].items():
                if k in nothing: continue
                if v > e['max'].get(k, 0): e['max'][k] = v; e['layer'].setdefault(k, Y[st][k]); e['who'][k] = sorted({*e['who'].get(k, []), *W[st][k]})
            for k, v in O[st]['solid'].items():
                if v > e['solid'].get(k, 0): e['solid'][k] = v
        for l in (Path(__file__).parent / 'counts.txt').read_text(encoding='utf8').splitlines():          # (how many of each were ever seen at once in all our tests: names and numbers. A quick look alone missed dust, sparkles, a third of the coins)
            k, kind, *q = l.split(); e = P_.get(k)
            if not e: continue
            if kind == 'solid': d, v = ' '.join(q[:-1]), int(q[-1]); e['solid'][d] = max(v, e['solid'].get(d, 0)); continue
            d, v, la, *who = q; e['max'][d] = max(int(v), e['max'].get(d, 0)); e['layer'].setdefault(d, int(la)); e['who'][d] = sorted({*e['who'].get(d, []), *who})
        J_.write_text(json.dumps(P_, indent=1)); print('pieces.json has them now'); sys.exit()
    (R / 'external/audit.json').write_text(json.dumps(out, indent=1)); print(bad, 'missing'); sys.exit(bad > 0)
