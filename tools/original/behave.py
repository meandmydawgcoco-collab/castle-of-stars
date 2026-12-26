"""behave.py [level ...]: do Mario 64's creatures act the same around Odyssey's Mario as around their own?
From the same beginning each creature is approached twice, once by Mario 64's Mario and once by a Follow on his very places; then where each object went is compared."""
import ctypes as C, multiprocessing as mp, sys, collections
sys.path.insert(0, str(__import__('pathlib').Path(__file__).parent))
def one(a):
    k, lev, area, spot, follow, path = a; import coretest as T; C.windll.kernel32.SetPriorityClass(C.windll.kernel32.GetCurrentProcess(), 0x40); T.D.core_start(b'.'); v = (C.c_float * 3)()
    if not T.D.core_go(lev, area, 1): return None
    for _ in range(20): p, s = T.tick()
    T.D.core_place(*spot); tr = []; me = []
    for i in range(150):
        if follow: q = path[i]; p, s = T.tick(T.Follow(on=1, x=q[0], y=q[1], z=q[2], yaw=q[3], vy=q[4], action=q[5]))
        else: p, s = T.tick()
        me.append((s.x, s.y, s.z, s.yaw, s.vy, s.action, s.hurt)); at = {}
        for j in range(240):
            if T.D.core_objat(j, v): at[j] = (T.who(j)[0], *v)
        tr.append(at)
    return tr, me
if __name__ == '__main__':
    from survey import LEVELS; ks = [x for x in (sys.argv[1:] or LEVELS)]; CALM = {A_ for A_ in range(0)} | {0x0C400201, 0x0C400202, 0x0C400203, 0x0C000232, 0x0C000230, 0x04000471, 0x0100088C, 0x0C008220, 0x800380C0}; SKIP = ('Mario', 'Sound', 'Smoke', 'Puff', 'Sparkle', 'Bubble', 'Wave', 'Camera')
    with mp.Pool(6, maxtasksperchild=1) as P:
        for k in ks:
            lev, area, _ = LEVELS[k]; first = P.apply(one, ((k, lev, area, (0, 0, 0), 0, None),))
            if not first: print(k, 'no way in'); continue
            kinds = {}
            for j, o in first[0][0].items():
                if o[0].startswith('bhv') and not any(w in o[0] for w in SKIP): kinds.setdefault(o[0], o[1:])
            A = {b: P.apply_async(one, ((k, lev, area, (q[0] + 350, q[1] + 60, q[2]), 0, None),)) for b, q in kinds.items()}; A = {b: r.get() for b, r in A.items()}
            B = {b: P.apply_async(one, ((k, lev, area, (q[0] + 350, q[1] + 60, q[2]), 1, A[b][1]),)) for b, q in kinds.items() if A[b]}; B = {b: r.get() for b, r in B.items()}; off = 0
            for b, q in kinds.items():
                if not A[b] or not B[b]: continue
                w = 0; n = 0; end = next((t for t in range(25, 150) if (A[b][1][t][5] & 0x0FFFFFFF) not in CALM or B[b][1][t][6]), 150) - 2          # (up to the first touch: from there on it depends on how he falls)
                for t in range(0, end, 5):
                    x, y = A[b][0][t], B[b][0][t]
                    for j in x:
                        if j in y and x[j][0] == y[j][0] == b: d = sum((m - o) ** 2 for m, o in zip(x[j][1:], y[j][1:])) ** .5; n += 1; w = max(w, d)
                if w > 100: off += 1; print(f'{k}: {b} up to {w:.0f} apart (hurt {sum(bool(m[6]) for m in A[b][1])}/{sum(bool(m[6]) for m in B[b][1])})')
            print(k, len(kinds), 'kinds tried,', off, 'act differently')
