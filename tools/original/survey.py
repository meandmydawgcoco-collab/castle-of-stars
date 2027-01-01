"""survey.py: walks Mario to everything in each level of the original and notes the most of every piece seen at once -> external/pieces.json"""
import collections, json, multiprocessing as mp, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
LEVELS = {'bob': (9, 1, 'bob'), 'wf': (24, 1, 'wf'), 'jrb': (12, 1, 'jrb'), 'jrb2': (12, 2, 'jrb'), 'ccm': (5, 1, 'ccm'), 'ccm2': (5, 2, 'ccm'), 'bitdw': (17, 1, 'bitdw'), 'pss': (27, 1, 'pss'), 'bowser_1': (30, 1, 'bowser_1'), 'castle1': (6, 1, 'castle_inside'), 'castle2': (6, 2, 'castle_inside'), 'castle3': (6, 3, 'castle_inside'), 'grounds': (16, 1, 'castle_grounds'), 'courtyard': (26, 1, 'castle_courtyard'), 'hmc': (7, 1, 'hmc'), 'cotmc': (28, 1, 'cotmc'), 'lll': (22, 1, 'lll'), 'lll2': (22, 2, 'lll'), 'ssl': (8, 1, 'ssl'), 'ssl2': (8, 2, 'ssl'), 'ssl3': (8, 3, 'ssl'), 'ddd': (23, 1, 'ddd'), 'bitfs': (19, 1, 'bitfs'), 'bowser_2': (33, 1, 'bowser_2'), 'vcutm': (18, 1, 'vcutm'), 'totwc': (29, 1, 'totwc'), 'bbh': (4, 1, 'bbh'), 'sl': (10, 1, 'sl'), 'sl2': (10, 2, 'sl'), 'wdw': (11, 1, 'wdw'), 'wdw2': (11, 2, 'wdw'), 'ttm': (36, 1, 'ttm'), 'ttm2': (36, 2, 'ttm'), 'thi': (13, 1, 'thi'), 'thi2': (13, 2, 'thi'), 'thi3': (13, 3, 'thi'), 'ttc': (14, 1, 'ttc'), 'rr': (15, 1, 'rr'), 'sa': (20, 1, 'sa'), 'wmotr': (31, 1, 'wmotr'), 'bits': (21, 1, 'bits'), 'bowser_3': (34, 1, 'bowser_3')}
# what Odyssey's own parts do already
# NATIVE: what the level is built with, or Odyssey has its own of. Only what world.py really builds may stand here: the ships of Jolly Roger Bay stood here and nobody missed them
NATIVE = set('''bhvMario bhvStaticObject bhvGiantPole bhvStar bhvHiddenRedCoinStar bhvHiddenStar bhvBowserCourseRedCoinStar bhvCcmTouchedStarSpawn bhvWarpPipe bhvWarp bhvRockSolid bhvPillarBase bhvCastleFlagWaving bhvCameraLakitu bhvIntroLakitu bhvBowserTailAnchor bhvBowserBodyAnchor bhvHiddenAt120Stars bhvActSelector bhvActSelectorStarType bhvSmallWaterWave bhvIdleWaterWave bhvBubbleMaybe bhvWaterMist bhvWaterMist2 bhvWaveTrail bhvBubbleSplash bhvFerrisWheel bhvDDDWarp bhvSparkle bhvSparkleSpawn'''.split())
# the bridge that comes when the big bully is beaten, the only way to that star: (piece, how many, whose, layer, its ground)
LATE = {'lll': [('lll_seg7_dl_07019160', 9, 'bhvTumblingBridgePlatform', 1, 'lll_seg7_collision_0701D21C 1.00')]}
def run(k):
    import coretest as T
    lev, area, _ = LEVELS[k]; T.D.core_start(b'.'); best = collections.Counter(); who = collections.defaultdict(set); solid = collections.Counter(); layer = {}
    def note(p):
        n = collections.Counter()
        for q in p:
            b, on, d = T.who(q.obj); dl = T.D.core_dl(q.dl).decode()
            if dl.startswith('env_'): b = 'envfx'
            if b in NATIVE and not (b == 'bhvStaticObject' and k == 'totwc') and not (k in ('bowser_3', 'grounds') and (b.startswith('bhvSparkle') or b == 'bhvStaticObject' and dl.startswith('star_'))): continue          # (its clouds turn to the camera)
            n[dl] += 1; who[dl].add(b); layer[dl] = q.layer
        n2 = collections.Counter(q.shape.decode() + ' %.2f' % (sum(x * x for x in q.m[:3]) ** .5) for q in T.solids() if T.who(q.obj)[0] not in NATIVE)
        for d, v in n2.items(): solid[d] = max(solid[d], v)
        for d, v in n.items(): best[d] = max(best[d], v)
    if k == 'courtyard': T.D.core_progress(b'\x3f' * 3 + bytes(22), 0x10)          # (the ghosts are there from 12 stars on)
    if k == 'castle3': T.D.core_progress(b'\x3f' * 3 + bytes(22), 0x10)          # (the rabbit comes out with 15 stars)
    for act in (1, 2, 3, 6) if k in ('bob', 'wf', 'jrb', 'jrb2', 'ccm', 'ccm2', 'hmc', 'lll', 'lll2', 'ssl', 'ssl2', 'ssl3', 'ddd', 'bbh', 'sl', 'sl2', 'wdw', 'ttm', 'ttm2', 'thi', 'thi2', 'thi3', 'ttc', 'rr') else (1,):
        if k == 'ddd': T.D.core_progress(bytes(25), 0x20 if act == 3 else 0)          # (once Bowser's second key is his the submarine is gone and the poles are there)
        if not T.D.core_go(lev, area, act): print(k, act, 'no way in'); continue
        F = lambda x, y, z, **a: T.Follow(on=1, x=x, y=y, z=z, action=a.get('action', 0x0C400201), punch=a.get('punch', 0))
        p, s = T.tick(); at = [(s.x, s.y, s.z)]; at += [tuple(q.m[9:]) for q in p]
        import ctypes as C; v = (C.c_float * 3)()
        for i in range(240):          # (everything the level puts down, seen from here or not)
            if T.D.core_objat(i, v): at.append(tuple(v))
        if k == 'ddd':          # (the other half's things are only there once he is in it)
            for i in range(6): p, s = T.tick(F(8192 + 3086, 200, 6000))
            at += [tuple(q.m[9:]) for q in p] + [tuple(v) for i in range(240) if T.D.core_objat(i, v)] + [(8192 + x, y, z) for x in range(1000, 8000, 1500) for y in (-3500, 100, 1100) for z in range(-6000, 6000, 1500)]
        if k == 'wdw':          # (the town's things are only there once he is in it; the tunnel's middle is where he changes over)
            for i in range(6): p, s = T.tick(F(12288 - 500, -1400, -3300))
            at += [tuple(q.m[9:]) for q in p] + [tuple(v) for i in range(240) if T.D.core_objat(i, v)] + [(12288 + x, y, z) for x in range(-3500, 4500, 1500) for y in (-2300, -900) for z in range(-3500, 4500, 1500)]
        if k == 'ttm2':          # (the slide's other two parts, where they stand in the one slide)
            for q in ((-5120, -4168, -10240), (-5476, -14380, -8012)): T.D.core_place(*map(C.c_float, q)); p = [T.tick(F(*q)) for _ in range(6)][-1][0]; at += [tuple(q.m[9:]) for q in p] + [tuple(v) for i in range(240) if T.D.core_objat(i, v)]
        if k == 'castle1': at[:0] = [(-5300, 717, -4100), (-5513, 717, -4324)]          # (the hatch to Bowser)
        if k == 'sl2': at = [a for a in at if abs(a[0]) < 2400 and -2400 < a[2] < 2600 and a[1] < 700]          # (only what is in the igloo: the outside's things are listed too, and there he is thrown out)
        if k == 'sl': at = [a for a in at if a[1] > 700]
        seen = set()
        for a in at:
            c = tuple(round(v / 300) for v in a)
            if c in seen: continue
            seen.add(c)
            if k == 'ttm2': T.D.core_place(*a)          # (into the part of the slide this is in)
            for i in range(24):
                p, s = T.tick(F(*a, punch=i % 8 == 5))
                if (s.level, s.area) == (lev, area): note(p); continue
                for _ in range(200):          # (fallen into a painting or a hatch: in again)
                    T.D.core_go(lev, area, act); [T.tick() for _ in range(3)]; p, s = T.tick()          # (the first picture is still the other level's)
                    if (s.level, s.area) == (lev, area): break
                else: print(k, 'lost at', a)
                break
    if k == 'ddd':          # (the boxes that come with the purple switch, and those with the caps once their switches are pressed)
        import ctypes as C; T.D.core_castle(1, 0x0E); T.D.core_go(lev, area, 2); T.D.core_place.argtypes = [C.c_float] * 3; best_ = sum(v for q, v in best.items() if 'breakable_box' in q)
        for x, y, z in ((6800, 700, -1100), (6800, 700, -400), (5740, 900, 3900), (5940, 400, 4300), (6075, 400, 2000), (5475, 700, 2000), (4875, 900, 2000)):
            T.D.core_place(8192 + 6800, 300, 2000)
            for i in range(40): p, s = T.tick(); note(p)
            for i in range(20): p, s = T.tick(F(8192 + x, y - 250, z + 180)); note(p)
        print('boxes', sum(v for q, v in best.items() if 'breakable_box' in q), {q: v for q, v in solid.items() if 'box' in q}, s.x, s.y, s.z)
    if any('bhvStar' == T.who(i)[0] for i in range(240)) or any('star_seg3' in d for d in best):          # (stars he has already are see-through ones: as many as there are, one that comes out and one over his head)
        import ctypes as C; T.D.core_progress(b'\x7f' * 25, 0); many = 0
        for act in (1, 2, 3, 6) if k in ('bob', 'wf', 'jrb', 'jrb2', 'ccm', 'ccm2', 'hmc', 'lll', 'lll2', 'ssl', 'ssl2', 'ssl3', 'ddd', 'bbh', 'sl', 'sl2', 'wdw', 'ttm', 'ttm2', 'thi', 'thi2', 'thi3', 'ttc', 'rr') else (1,):
            if not T.D.core_go(lev, area, act): continue
            for j in range(7):
                v = (C.c_float * 3)()
                if j and not T.D.core_starat(j - 1, v): continue
                for i in range(6):
                    p, s = T.tick(F(v[0] + 400, v[1] + 300, v[2])) if j else T.tick(); d_ = [T.D.core_dl(q.dl).decode() for q in p]; many = max(many, sum('transparent_star' in x for x in d_))
                    for q, x in zip(p, d_):
                        if 'transparent_star' in x: best[x] = max(best[x], many + 2); who[x].add('bhvStar'); layer[x] = q.layer
        T.D.core_progress(bytes(25), 0)
    if k in ('bowser_1', 'bowser_2'): import bowserfight; T.D.core_go(lev, area, 1); print('the fight:', bowserfight.fight(T, note, second=k == 'bowser_2'))          # (all of him, his flames, the bombs going off, the key)
    if k in ('bowser_3', 'grounds'): import bowserfight; T.D.core_go(34, 1, 1); print('the last fight:', bowserfight.fight(T, note, third=True, only=lev))          # (and the end of the game before the castle: Peach, the two Toads, the cake's wave)
    if k in 'bob wf jrb ccm2 bbh hmc thi3 lll2 ssl ddd sl wdw ttm thi ttc rr sa cotmc ccm'.split():          # (what the last walk through the levels shows of it: seen from elsewhere, more at once)
        T.D.core_go(34, 1, 1); T.D.core_won()
        for i in range(9500):
            p, s = T.tick()
            if (s.level, s.area) == (lev, area): note(p)
            if T.D.core_ending() != 1: break
    if k == 'ssl3': import eyerokfight; T.D.core_go(lev, area, 1); print('the hands:', eyerokfight.fight(T, note))
    if k in ('castle1', 'castle2', 'castle3'): import doors; print('doors:', doors.all_({'castle1': 8, 'castle2': 70}.get(k, 30), note, int(k[-1])))          # (opening, the star that unlocks them, closing)
    for d in best:
        if d.startswith('water_wave'): best[d] = max(best[d], 6)          # (a wake is many waves at once, each at its own picture)
    return k, dict(best), {d: sorted(v) for d, v in who.items()}, layer, dict(solid)
if __name__ == '__main__':
    with mp.Pool(6, maxtasksperchild=1) as P:
     J = {k: P.apply_async(run, (k,)) for k in (sys.argv[1:] or LEVELS)}; R = []          # (survey.py castle1: only that one, the others stay)
     for n_, (k, j) in enumerate(J.items()):
      print('@', n_, len(J), flush=True)          # (for the builder's bar)
      try: R.append(j.get())
      except Exception as e: print(k, 'FAILED', str(e)[:80])
    for k, b, w, l, z in R:          # (what is only there after a victory, so nothing here ever sees it)
        for dl, n, beh, lay, sh in LATE.get(k, ()): b[dl] = max(b.get(dl, 0), n); w[dl] = sorted({*w.get(dl, ()), beh}); l.setdefault(dl, lay); z[sh] = max(z.get(sh, 0), n)
    # least.txt: the most of each piece ever seen in our own walks and star runs (names and numbers only). One walk sees less, and then something has no copy left in the game
    LEAST = json.loads((ROOT / 'tools/original/least.txt').read_text())
    for k, b, w, l, z in R:
        for d, (n, who_, lay) in LEAST.get(k, {}).get('max', {}).items(): b[d] = max(b.get(d, 0), n); w[d] = sorted({*w.get(d, ()), *who_}); l.setdefault(d, lay)
        for d, n in LEAST.get(k, {}).get('solid', {}).items(): z[d] = max(z.get(d, 0), n)
    out = {k: {'level': LEVELS[k], 'max': b, 'who': w, 'layer': l, 'solid': z} for k, b, w, l, z in R}; J_ = ROOT / 'external/pieces.json'; out = {**(json.loads(J_.read_text()) if sys.argv[1:] else {}), **out}; J_.write_text(json.dumps(out, indent=1))
    for k, b, w, l, z in R:
        by = collections.Counter()
        for d, v in b.items(): by[' '.join(w[d])[:60]] += v
        print(k, 'kinds', len(b), 'pieces', sum(b.values()), by.most_common(5), z)
