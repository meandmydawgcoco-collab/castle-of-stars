"""world.py [stage ...]: the whole mod: every level as an Odyssey stage with its objects and the ways between them -> build/world"""
import json, math, re, sys, shutil
from functools import lru_cache
from pathlib import Path
import numpy as np, oead
from PIL import Image
sys.path.insert(0, str(Path(__file__).parent)); import smomodel, kcl, limits, level, msbt
from smomodel import ROOT, OLD
from level import CODE, LIMIT, surface, picture, picsky, together
ROM = (__import__('os').environ.get('SMO_ROMFS') and Path(__import__('os').environ['SMO_ROMFS']) or ROOT / 'external/dumps/smo/romfs'); OUT = Path(__import__('os').environ.get('SM64_OUT') or ROOT / 'build/world/romfs'); SM = ROOT / 'external/extracted/sm64'; SRC = level.SRC; BASE = 'PeachWorldCostumeStage'
By, Arr, Hash, F32 = oead.byml, oead.byml.Array, oead.byml.Hash, oead.F32
# Mario 64 area -> Odyssey stage. The first is where a new game starts.
STAGE = {('castle_grounds', 1): 'PeachWorldHomeStage', ('castle_inside', 1): 'SM64CastleStage', ('castle_inside', 3): 'SM64BasementStage', ('bob', 1): 'SM64BobStage', ('wf', 1): 'SM64WfStage', ('jrb', 1): 'SM64JrbStage', ('jrb', 2): 'SM64JrbShipStage',
         ('ccm', 1): 'SM64CcmStage', ('ccm', 2): 'SM64CcmSlideStage', ('pss', 1): 'SM64PssStage', ('bitdw', 1): 'SM64BitdwStage', ('bowser_1', 1): 'SM64Bowser1Stage', ('hmc', 1): 'SM64HmcStage', ('cotmc', 1): 'SM64CotmcStage',
         ('lll', 1): 'SM64LllStage', ('lll', 2): 'SM64LllVolcanoStage', ('ssl', 1): 'SM64SslStage', ('ssl', 2): 'SM64SslPyramidStage', ('ssl', 3): 'SM64SslEyerokStage', ('ddd', 1): 'SM64DddStage',
         ('bitfs', 1): 'SM64BitfsStage', ('bowser_2', 1): 'SM64Bowser2Stage', ('vcutm', 1): 'SM64VcutmStage', ('castle_inside', 2): 'SM64UpstairsStage', ('castle_courtyard', 1): 'SM64CourtyardStage', ('totwc', 1): 'SM64TotwcStage', ('bbh', 1): 'SM64BbhStage', ('sl', 1): 'SM64SlStage', ('sl', 2): 'SM64SlIglooStage', ('wdw', 1): 'SM64WdwStage', ('ttm', 1): 'SM64TtmStage', ('ttm', 2): 'SM64TtmSlideStage', ('thi', 1): 'SM64ThiStage', ('thi', 2): 'SM64ThiTinyStage', ('thi', 3): 'SM64ThiCaveStage', ('ttc', 1): 'SM64TtcStage', ('rr', 1): 'SM64RrStage', ('sa', 1): 'SM64SaStage', ('wmotr', 1): 'SM64WmotrStage', ('bits', 1): 'SM64BitsStage', ('bowser_3', 1): 'SM64Bowser3Stage'}
LEVEL = {'castle': 'castle_inside'}; INSIDE = {'castle_inside', 'pss', 'jrb2'}
STARS = []; DARK = ('SM64TtcStage', 'SM64ThiCaveStage', 'SM64TtmSlideStage', 'SM64BbhStage', 'SM64SlIglooStage', 'SM64CastleStage', 'SM64UpstairsStage', 'SM64BasementStage', 'SM64PssStage', 'SM64CcmSlideStage', 'SM64HmcStage', 'SM64CotmcStage', 'SM64LllVolcanoStage', 'SM64SslPyramidStage', 'SM64SslEyerokStage', 'SM64DddStage')          # indoors
# whose sky and light a level borrows
HILLS = {'PeachWorldHomeStage', 'SM64BobStage', 'SM64WfStage', 'SM64CourtyardStage'}          # (with Odyssey's sky: its far mountains, or the green under its horizon shows over a level's open edge)
# another of Odyssey's skies than that of the place whose light it has: below the horizon of the Mushroom Kingdom's all is green, which belongs to no desert, no sea of lava and no tower in the clouds
SKYOF = {'SM64RrStage': ('SkyWaterFallsBlue', 'テスト都市コンサート会場Rsv'), 'SM64SaStage': ('SkyWaterFallsBlue', 'テスト都市コンサート会場Rsv'), 'SM64WmotrStage': ('SkyWaterFallsBlue', 'テスト都市コンサート会場Rsv'), 'SM64ThiStage': ('SkyWaterFallsBlue', 'テスト都市コンサート会場Rsv'), 'SM64ThiTinyStage': ('SkyWaterFallsBlue', 'テスト都市コンサート会場Rsv'), 'SM64TtmStage': ('SkyWaterFallsBlue', 'テスト都市コンサート会場Rsv'), 'SM64WdwStage': ('SkyWaterFallsBlue', 'テスト都市コンサート会場Rsv'), 'SM64SslStage': ('SkyDesertDayHot', '平原青空(制作テスト用)'), 'SM64LllStage': ('SkyLavaBright', '都市青空(写真テスト)'), 'SM64TotwcStage': ('SkyWaterFallsBlue', 'テスト都市コンサート会場Rsv'), 'SM64BbhStage': ('SkyPeachCastleNight', 'クッパ戦Lv3(クリア後)')}          # (the sky, and the look it goes in: nothing in the game uses these)
LOOK = {'SM64Bowser3Stage': 'BikeSteelNoCapExStage', 'SM64TtcStage': 'PeachWorldCostumeStage', 'SM64BitsStage': 'BikeSteelNoCapExStage', 'SM64ThiCaveStage': 'PeachWorldCostumeStage', 'SM64TtmSlideStage': 'PeachWorldCostumeStage', 'SM64SlStage': 'SnowWorldRace000Stage', 'SM64SlIglooStage': 'PeachWorldCostumeStage', 'SM64BbhStage': 'PeachWorldCostumeStage', 'SM64UpstairsStage': 'PeachWorldCostumeStage', 'SM64BitfsStage': 'BikeSteelNoCapExStage', 'SM64Bowser2Stage': 'BikeSteelNoCapExStage', 'SM64VcutmStage': 'BikeSteelNoCapExStage', 'SM64BitdwStage': 'BikeSteelNoCapExStage', 'SM64Bowser1Stage': 'BikeSteelNoCapExStage', 'SM64CcmStage': 'SnowWorldRace000Stage', 'SM64JrbStage': 'SeaWorldHomeRsvStage', 'SM64JrbShipStage': 'CapWorldTowerStage', 'SM64PssStage': 'PeachWorldCostumeStage', 'SM64CastleStage': 'PeachWorldCostumeStage', 'SM64BasementStage': 'PeachWorldCostumeStage', 'SM64CcmSlideStage': 'PeachWorldCostumeStage', 'SM64HmcStage': 'PeachWorldCostumeStage', 'SM64CotmcStage': 'PeachWorldCostumeStage', 'SM64LllVolcanoStage': 'PeachWorldCostumeStage', 'SM64SslPyramidStage': 'PeachWorldCostumeStage', 'SM64SslEyerokStage': 'PeachWorldCostumeStage', 'SM64DddStage': 'PeachWorldCostumeStage'}
LIGHT = {n: 'DotHardExStage' for n in ('SM64Bowser3Stage', 'SM64BitsStage', 'SM64BitdwStage', 'SM64Bowser1Stage', 'SM64BitfsStage', 'SM64Bowser2Stage', 'SM64VcutmStage')}
for D_ in (LOOK, LIGHT):          # (a look that this Odyssey does not have, an older one for instance: the castle kingdom's own instead)
    for n_, l_ in list(D_.items()):
        F_ = ([f'StageData/{l_}Map.szs'] if D_ is LOOK else []) + ([f'StageData/{l_}Design.szs', f'ObjectData/CubeMap{l_}.szs'] if D_ is LIGHT or n_ not in LIGHT else [])          # (the sky out of the map; the light out of the other two, unless it comes from another place)
        if any(not (ROM / f).is_file() for f in F_): D_[n_] = 'PeachWorldHomeStage'; print(f'{n_}: this Odyssey has no {l_}, so it gets the look of the Mushroom Kingdom', flush=True)
def szs(p): return oead.Sarc(oead.yaz0.decompress(p.read_bytes()))
def vec(x, y, z): return Hash({'X': F32(float(x)), 'Y': F32(float(y)), 'Z': F32(float(z))})
@lru_cache(None)
def units(): return {a[1]: (a[0], a[4]) for a in json.loads((ROOT / 'external/units.json').read_text(encoding='utf8'))}
@lru_cache(None)
def sample(name):
    if name in ONLYLINK:                       # (only ever hangs on another object)
        st = ONLYLINK[name]; by = By.from_binary(szs(ROM / f'StageData/{st}Map.szs').get_file(f'{st}Map.byml').data)
        def walk(x, d=0):
            if x['UnitConfigName'] == name: return x
            return next((q for v in x['Links'].values() for y in v if d < 6 for q in [walk(y, d + 1)] if q), None)
        o = next(q for s in by for l in s if not isinstance(s[l], str) for x in s[l] for q in [walk(x)] if q); o['Links'] = Hash({}); return 'ObjectList', bytes(By.to_binary(Arr([o]), False, 3))
    lst, st = units()[name]; by = By.from_binary(szs(ROM / f'StageData/{st}Map.szs').get_file(f'{st}Map.byml').data)
    o = next(o for s in by if lst in s for o in s[lst] if o['UnitConfigName'] == name); o['Links'] = Hash({}); return lst, bytes(By.to_binary(Arr([o]), False, 3))
ONLYLINK = {'StageSwitch': 'Special1WorldTowerStackerStage', 'ShineChip': 'CapRotatePackunExStage', 'ShineWithAppearCamera': 'CapRotatePackunExStage', 'TreasureBoxSequential': 'ForestWorldWoodsTreasureStage', 'UtsuboMoveArea': 'SeaWorldUtsuboCaveStage', 'Utsubo': 'SeaWorldUtsuboCaveStage'}
class Stage:
    def __init__(s, name): s.name, s.n, s.lists, s.view, s.tickets = name, 0, {}, [], []
    def make(s, unit, pos, rot=(0, 0, 0), scale=(1, 1, 1), **k):
        lst, raw = sample(unit); o = By.from_binary(raw)[0]; s.n += 1; o['Id'] = f'obj{s.n}'; o['Translate'] = vec(*pos); o['Rotate'] = vec(*rot); o['Scale'] = vec(*scale); o['PlacementFileName'] = s.name; o['LayerConfigName'] = 'Common'
        for a, v in k.items():
            assert a in o, (unit, a); o[a] = oead.S32(v) if type(v) is int else v
        return lst, o
    def put(s, unit, pos, rot=(0, 0, 0), scale=(1, 1, 1), into=None, **k): lst, o = s.make(unit, pos, rot, scale, **k); s.lists.setdefault(into or lst, []).append(o); return o
    def placed(s, o): s.n += 1; o['Id'] = f'obj{s.n}'; o['PlacementFileName'] = s.name; o['LayerConfigName'] = 'Common'; o['Links'] = Hash({}); return o
    def switch(s): o = s.make('StageSwitch', (0, 0, 0))[1]; o['IsLinkDest'] = True; return o
    def part(s, name, pos=(0, 0, 0), rot=(0, 0, 0), scale=(1, 1, 1)): o = s.put('PeachWorldCostumeRoom', pos, rot, scale); o['UnitConfigName'] = name; return o
    def moving(s, unit, name, pos, rot=(0, 0, 0), scale=(1, 1, 1), **k):
        lst, o = s.make(unit, pos, rot, scale, **k); o['UnitConfigName'] = name; return lst, o
    def path(s, names, keys, kind, speed=5., wait=0, touch=False):
        """a platform along keys [(pos, rot, wait, frames)]; kind 0 round and round, 1 there and back"""
        for n in names:
            o = None
            for i, k in reversed(list(enumerate(keys))):
                (pos, rot), w, t = k[0:2], (k[2] if len(k) > 2 else wait), (k[3] if len(k) > 3 else -1)
                lst, x = s.moving('CapAppearLavaLiftExKeyMoveParts000', n, pos, rot, k[4] if len(k) > 4 else (1, 1, 1), MoveType=kind, Speed=F32(float(speed)), SpeedByTime=t, WaitTime=w, DelayTime=0, IsFloorTouchStart=touch and i == 0)
                x['IsLinkDest'] = i > 0; x['Links'] = Hash({'KeyMoveNext': Arr([o])}) if o else Hash({})
                if i: x['SrcUnitLayerList'] = Arr([Hash({'LayerName': 'Common', 'LinkName': 'KeyMoveNext'})])
                elif 'SrcUnitLayerList' in x: del x['SrcUnitLayerList']
                o = x
            s.lists.setdefault(lst, []).append(o)
    def turn(s, names, pos, rot, axis, speed, scale=(1, 1, 1)):
        for n in names: lst, o = s.moving('ForestWorldHomeRotateParts000', n, pos, rot, scale, RotateAxis=axis, RotateSpeed=F32(float(speed))); s.lists.setdefault(lst, []).append(o)
    def seesaw(s, names, pos, rot):
        for n in names: lst, o = s.moving('YoshiCloudExSeesaw000', n, pos, rot); s.lists.setdefault(lst, []).append(o)
def moves(st, course, o):
    """platforms that move, by Mario 64's rules (its 30 frames a second are 60 here)"""
    b, yaw, P = o['beh'], o['rot'][1], np.array(o['pos'], float); q = o['param'] if isinstance(o['param'], int) else 0; low = (q >> 16) & 255; T = lambda g: thing(g, course, 'model'); R = (0, yaw, 0); g = o['geo'] if isinstance(o['geo'], str) else None
    if ONLY and not any(k in b for k in ONLY): return False
    if b == 'bhvSquarishPathMoving':
        d = [(0, 0, 610), (610, 0, 0), (0, 0, -610), (-610, 0, 0)]; k, keys = low & 3, []
        for i in range(4): keys.append((P, R)); P = P + d[(k + i) % 4]
        st.path(T(g), keys, 0)
    elif b == 'bhvSlidingPlatform2': n = (q >> 16) & 0xFFFF; L = 50 * (n & 63); a = math.radians(yaw + (180 if n & 64 else 0)); st.path(T(g), [(P, R), (P - np.array([math.sin(a), 0, math.cos(a)]) * L, R)], 1, 7.5, 20)
    elif b == 'bhvFerrisWheelAxle':
        st.turn(T(g), P, (0, yaw + 90, 0), 2, 66)
        for i in range(4): st.path(T('geo_bitdw_000588'), [(P + (400 * math.cos(math.radians(90 * i + 30 * j)), 400 * math.sin(math.radians(90 * i + 30 * j)), 300), (0, yaw + 90, 0)) for j in range(12)], 0, 7.58)
    elif b == 'bhvSeesawPlatform': st.seesaw(T(g), P, R)
    elif b == 'bhvRotatingPlatform': st.turn(T(g), P, R, 1, (q >> 24) * 16 / 65536 * 360 * 30)
    elif b == 'bhvWfRotatingWoodenPlatform': st.path(T(g), [(P, (0, yaw, 0), 120, 127), (P, (0, yaw + 90, 0), 0, 127), (P, (0, yaw + 180, 0), 120, 127), (P, (0, yaw + 270, 0), 0, 127)], 0)
    elif b in ('bhvSmallBomp', 'bhvLargeBomp'): R = (0, yaw - 90 if b == 'bhvSmallBomp' else yaw, 0); st.path(T(g), [((3330, P[1], P[2]), R, 80), ((3830, P[1], P[2]), R, 70)], 1, 10 if b == 'bhvSmallBomp' else 5)
    elif b == 'bhvWfSlidingPlatform': st.path(T(g), [(P + (2, 0, 0), (0, yaw - 90, 0), 100), (P + (512, 0, 0), (0, yaw - 90, 0), 60)], 1, {1: 5, 2: 7.5, 3: 10}.get(low, 5))
    elif b == 'bhvCheckerboardElevatorGroup':
        big = (q >> 24) & 1; h = (low or 65) * 10; w = (145, 235)[big]; s = ((.7, 1.5, .7), (1.2, 2, 1.2))[big]; r = math.radians(yaw)
        A, B = P + (-math.sin(r) * w, 0, -math.cos(r) * w), P + (math.sin(r) * w, 0, math.cos(r) * w); up = np.array([0, h, 0]); ring = [A, A + up, B + up, B]
        for i in (0, 2): st.path(T('checkerboard_platform_geo'), [(ring[(i + j) % 4], R, 0, -1, s) for j in range(4)], 0)
    elif b == 'bhvTowerPlatformGroup':
        for i in range(8):
            a = math.radians(45 * i); v = np.array([math.sin(a), 0, math.cos(a)]); k = P + v * 704 + (0, 100 * i, 0); R = (0, 45 * i, 0)
            if i == 7: st.path(T('wf_geo_000B60'), [(k, R, 120), (k + (0, 700, 0), R, 120)], 1, 2.5)
            elif i % 2: st.path(T('wf_geo_000B10'), [(k, R), (k - v * 380, R)], 1, 1.5)
            else: [st.part(n, k, R) for n in T('wf_geo_000B10')]
    else: return False
    return True
def name21(x): x = re.sub('[^A-Za-z0-9]', '', x)[:21]; return x + 'x' * (21 - len(x))
import os; ONLY = os.environ.get('ONLY', '').split()          # (tests: only these move)
made = {}; MOVE = set(); FAINT = set()          # FAINT: what fades in Mario 64 (canfade in director.c), so must also be on Odyssey's list of what can be drawn as a grid of dots (all its creatures are), or it is gone at the first dot less
CODES = {}
def code(key):
    """four letters that are always the same for a piece: levels built on their own must not take each other's names"""
    import zlib; v = zlib.crc32(repr(key).encode()); c = ''.join('0123456789abcdefghijklmnopqrstuvwxyz'[v // 36 ** i % 36] for i in range(4)); assert CODES.setdefault(c, key) == key, (c, key, CODES[c]); return c
TONE = 1.3          # what Odyssey's light makes brighter (charts: CHART, CHART2), undone by a smooth curve: the exact one is so steep near white that small pictures turn blocky
HERE = [None]; DIM = {'PeachWorldHomeStage': np.array([.88, .76, .69]), 'SM64JrbStage': np.array([.66, .70, .92]), 'SM64SlStage': np.array([.74, .84, .97]), 'SM64SlIglooStage': np.array([.84, .9, .98]), 'SM64CcmStage': np.array([.74, .84, .97]), 'SM64HmcStage': .72, 'SM64CotmcStage': .72, 'SM64LllVolcanoStage': .75, 'SM64SslStage': np.array([.84, .69, .68]), 'SM64SslPyramidStage': .8, 'SM64SslEyerokStage': np.array([.95, .82, .7]), 'SM64DddStage': 1.}          # (the light borrowed for the bay is a warm noon, Mario 64's is not)
WETTER = (.85, .78, 1.25)
def shown(p):
    """so that a part looks as in Mario 64: Odyssey raises the colours painted on corners to 2.2 once more (measured: CHART2), and its light brightens what it lights from above"""
    still = np.allclose(p['nor'], [0, 1, 0], atol=.01) and p['name'] not in ('sky', 'chart'); tone = (lambda v: 255 * (v / 255) ** (1.1 if HERE[0] == 'SM64BbhStage' else TONE)) if still else (lambda v: v); p = dict(p)
    if p['name'] == 'chart': return p
    c = np.asarray(p['col'], float).copy(); c[:, :3] = 255 * (tone(c[:, :3]) / 255 * (DIM.get(HERE[0], 1.) if still and not p['glass'] and not p.get('runs') else 1.)) ** (1 / 2.2); p['col'] = c.round()          # (what runs is of the see-through kind, which that light leaves alone)
    if still and HERE[0] == 'SM64DddStage' and not p['glass'] and p['pos'][:, 1].max() < 60: c[:, :3] = 255 * (tone(np.asarray(p['col'], float)[:, :3]) / 255) ** (1 / 2.2); p['col'] = c.round(); im_ = np.asarray(p['image'].convert('RGBA')).astype(float).copy(); im_[:, :, :3] = np.minimum(im_[:, :, :3] * np.array(WETTER) ** (1 / 2.2), 255); p['image'] = Image.fromarray(im_.round().astype(np.uint8), 'RGBA')          # (what is always under water: Odyssey's sea takes light away)
    if still: a = np.asarray(p['image'].convert('RGBA')).astype(float).copy(); a[:, :, :3] = tone(a[:, :, :3]); p['image'] = Image.fromarray(a.round().astype(np.uint8), 'RGBA')
    return p
def save(name, group, tri=None, at=None, kinds=(), clip=30000, shadow=True):
    O = OUT / 'ObjectData'; O.mkdir(parents=True, exist_ok=True); w = oead.SarcWriter.from_sarc(smomodel.template()); w.files[name + '.bfres'] = smomodel.build(name, [shown(p) for p in group], ((False,) if shadow else ()) if name in MOVE else (False, True))          # (a moving piece is only in the lists it needs)
    for x in ('.bfres', '.kcl', 'Attribute.byml'): del w.files[OLD + x]
    if tri is None: del w.files['InitCollision.byml'], w.files['InitSensor.byml']
    else: w.files[name + '.kcl'] = kcl.write(np.asarray(tri, float), at); w.files[name + 'Attribute.byml'] = By.to_binary(Arr([Hash(k) for k in kinds]), False, 3)
    m = szs(ROM / 'ObjectData/CapAppearLavaLiftExKeyMoveParts000.szs')                       # what a moving part must also have
    for f in ('InitAudio.byml', 'InitExecutor.byml', 'InitPose.byml') if name in MOVE else (): w.files[f] = bytes(m.get_file(f).data)
    if name in MOVE and shadow and not any(p['glass'] for p in group): w.files['InitExecutor.byml'] = By.to_binary(Hash({'Drawer': Arr([Hash({'CategoryName': c}) for c in ('地形[ディファード不透明のみ]', 'デプスシャドウ[地形]')]), 'Updater': Arr([Hash({'CategoryName': 'コリジョン地形'})])}), False, 3)   # (not the list for photos: it is short)
    if name in MOVE and (not shadow or any(p['glass'] for p in group)):                                                                          # (solid and see-through both drawn, with a live shadow)
        w.files['InitExecutor.byml'] = By.to_binary(Hash({'Drawer': Arr([Hash({'CategoryName': c}) for c in (['地形[ディファード不透明のみ]'] if any(not p['glass'] for p in group) else []) + (['地形[フォワードのみ]'] if any(p['glass'] for p in group) else []) + (['デプスシャドウ[地形]'] if shadow else [])]), 'Updater': Arr([Hash({'CategoryName': 'コリジョン地形'})])}), False, 3)
    if name in FAINT and not all(p['glass'] for p in group): b = By.from_binary(w.files['InitExecutor.byml']); b['Drawer'].append(Hash({'CategoryName': 'Ｚプリパス[ディザ]'})); w.files['InitExecutor.byml'] = By.to_binary(b, False, 3)
    if name not in MOVE and HERE[0] in DARK + ('SM64BitfsStage',):                              # (indoors the level itself throws no shadow, or rooms under a roof are dark and others are not)
        b = By.from_binary(w.files['InitExecutor.byml']); b['Drawer'] = Arr([q for q in b['Drawer'] if 'シャドウ' not in str(q['CategoryName'])]); w.files['InitExecutor.byml'] = By.to_binary(b, False, 3)
    if name in MOVE and clip == 40000: clip = 0          # (Odyssey asks whether it is in the picture where the piece is parked, far under the level: water, rooms and the like went away as the camera turned)
    w.files['InitClipping.byml'] = By.to_binary(Hash({'Radius': F32(clip), 'NearClipDistance': F32(300.)} if clip else {'Invalidate': True}), False, 3); (O / f'{name}.szs').write_bytes(oead.yaz0.compress(w.write()[1]))
PICT = 'PictureBossForest'          # one of Odyssey's own paintings that lead to a level, from the player's own files: how it takes hold of Mario, its camera, its sounds
AWAY = 110.          # (Odyssey's paintings take him as he goes through their face, and here the castle's wall is in the way: so the face stands this far before the picture)
def canvas(st, pos, yaw, size, im, to):
    """a painting as Odyssey's own object: he dives into it, white, and Mario 64's sound. Where he touches it stands in front of the picture; the wall behind it is the castle's"""
    lv, ar, nd = LEVEL.get(to[0], to[0]), to[1], to[2]; n = name21(f'SM64Canvas{lv}{ar}{nd}'); s = szs(ROM / f'ObjectData/{PICT}.szs'); w = oead.SarcWriter.from_sarc(s); h = size / 2
    P = quad((-h, -h, 4 - AWAY), (size, 0, 0), (0, size, 0), im, (1, 1)); w.files[n + '.bfres'] = smomodel.build(n, [shown(P)]); del w.files[PICT + '.bfres']
    D = -20000.; T = [((-h, D - h, 0), (h, D - h, 0), (h, D + h, 0)), ((-h, D - h, 0), (h, D + h, 0), (-h, D + h, 0))]          # (its own wall far below: he must get to the castle's, where Mario 64's way in is)
    w.files[n + '.kcl'] = kcl.write(np.array(T, float), [0, 0]); w.files[n + 'Attribute.byml'] = bytes(s.get_file(PICT + 'Attribute.byml').data)
    for f in (PICT + '.kcl', PICT + 'Attribute.byml'): del w.files[f]
    q = By.from_binary(s.get_file('InitRippleParam.byml').data)                  # (without this file the painting never wakes up)
    for m in q['RippleMatParams']: m['MatName'] = m['TexName'] = ''
    for k in 'XY': q['RippleRangeParams']['RangeSize'][k] = F32(size)
    w.files['InitRippleParam.byml'] = By.to_binary(q, False, 3)
    r = max(size * .65, 240.); b = By.from_binary(s.get_file('InitSensor.byml').data)          # (how near he must come: as with Odyssey's own, which is 600 wide)
    for q in b:
        if q['Name'] == 'Bind': q['Radius'] = F32(r); q['Z'] = F32(100. - r)
    w.files['InitSensor.byml'] = By.to_binary(b, False, 3); w.files['InitExecutor.byml'] = By.to_binary(Hash({'Drawer': Arr([Hash({'CategoryName': '地形[ディファード不透明のみ]'})]), 'Updater': Arr([Hash({'CategoryName': 'コリジョン地形'})])}), False, 3)
    (OUT / 'ObjectData').mkdir(parents=True, exist_ok=True); (OUT / f'ObjectData/{n}.szs').write_bytes(oead.yaz0.compress(w.write()[1]))
    POOL.append(f'stage {st.name} 0 0'); POOL.append('picture %g %g %g %g %g %s' % (*pos, h, yaw, STAGE[lv, ar]))
    c = np.asarray(pos, float); st.put('PictureStageChange', tuple(c), (0, yaw, 0), ModelName=n, ChangeStageName=STAGE[lv, ar], ChangeStageId=f'n{nd}', IsAppearAfterAllShine=False, IsNoSoundMario64=False, IsUseChangeStageIdOnGoing=False, TestReturnHere=False)
def groups(P):
    solid, glass = [p for p in P if not p['glass']], [p for p in P if p['glass']]
    return [solid[i * 10:i * 10 + 10] + glass[i:i + 1] for i in range(max(-(-len(solid) // 10), len(glass), 1))]
def deeper(T, least=48.):
    """thin sloped floors: Odyssey feels a face up to 40 from behind, so on a slab 20 thick the underside stopped every jump after one step (Bowser in the Fire Sea). Their undersides go down until they are far enough away; only what bumps against them from below ever notices"""
    if not len(T): return T
    T = np.array(T, float); n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); l = np.linalg.norm(n, axis=1); ny = n[:, 1] / np.where(l > 0, l, 1); up = np.where((ny > .5) & (ny < .985))[0]
    if not len(up): return T
    A = T[up]; a, b, c = A[:, 0], A[:, 1], A[:, 2]; det = (b[:, 0] - a[:, 0]) * (c[:, 2] - a[:, 2]) - (c[:, 0] - a[:, 0]) * (b[:, 2] - a[:, 2]); det = np.where(abs(det) < 1e-6, 1e-6, det); out = T.copy()
    for j in np.where(ny < -.5)[0]:
        q = T[j]; gap = least
        for w in ((1/3, 1/3, 1/3), (.8, .1, .1), (.1, .8, .1), (.1, .1, .8), (.45, .45, .1), (.45, .1, .45), (.1, .45, .45)):
            p = w[0] * q[0] + w[1] * q[1] + w[2] * q[2]; dx, dz = p[0] - a[:, 0], p[2] - a[:, 2]
            u = (dx * (c[:, 2] - a[:, 2]) - (c[:, 0] - a[:, 0]) * dz) / det; v = ((b[:, 0] - a[:, 0]) * dz - dx * (b[:, 2] - a[:, 2])) / det; h = a[:, 1] + u * (b[:, 1] - a[:, 1]) + v * (c[:, 1] - a[:, 1]) - p[1]
            h = h[(u > -.001) & (v > -.001) & (u + v < 1.001) & (h > 1)]
            if len(h): gap = min(gap, h.min())
        if gap < least: out[j, :, 1] -= least - gap
    return out
def coll(tris, course, V=None, area=False):
    kinds, at, out = [LIMIT], [], []
    for t in tris:
        k = surface(t['surface'], course, V[t['v']], area)
        if k is None: continue
        k in kinds or kinds.append(k); at.append(kinds.index(k)); out.append(V[t['v']])
    return deeper(np.array(out)), at, kinds
def thing(geo, course, solid=None, up=0):
    """an object's model as Odyssey parts, once; solid: None its own collision, 'model' its look, 'pole' a pole to climb"""
    key = (geo, solid)
    if key in made: return made[key]
    d = json.loads((SM / f'things/{geo}.json').read_text()); mats = d['materials']
    if d['billboard']:
        for m in mats:
            c = np.array(m['corners'], float); q = c.copy(); q[:, 0], q[:, 2] = c[:, 2], -c[:, 0]; back = [x.reshape(-1, 3, 12)[:, ::-1].reshape(-1, 12) for x in (c, q)]; m['corners'] = np.concatenate([c, q, *back]).tolist()   # flat pictures that turned to the camera: two crossed ones
    P = list(level.parts_of(mats)); names = []; tri = at = None; kinds = ()
    if solid == 'pole':
        h = max(p['pos'][:, 1].max() for p in P) * .9; ring = [(18 * math.sin(math.pi * i / 4), 18 * math.cos(math.pi * i / 4)) for i in range(8)]; tri = []
        for i in range(8): (a, b), (c, e) = ring[i], ring[(i + 1) % 8]; tri += [[[a, 0, b], [c, 0, e], [c, h, e]], [[a, 0, b], [c, h, e], [a, h, b]], [[0, h, 0], [a, h, b], [c, h, e]]]
        at = [0] * len(tri); kinds = [CODE('Pole', mat='WoodThick')]
    elif solid == 'model' or not d['collision']:
        if solid == 'model': tri = np.concatenate([p['pos'].reshape(-1, 3, 3) for p in P]); at = [0] * len(tri); kinds = [CODE()]
    else: tri, at, kinds = coll(d['collision']['triangles'], course, np.array(d['collision']['vertices'], float))
    if tri is not None and not len(tri): tri = None
    if CORE_ and solid == 'pole' and 'tree' in geo: P = [{'glass': False, 'image': Image.new('RGBA', (4, 4), (255,) * 4), 'wrap': ('clamp', 'clamp'), 'pos': np.array([[0, 0, 0], [.01, 0, 0], [0, 0, .01]], float), 'nor': np.tile([0., 1., 0.], (3, 1)), 'col': np.full((3, 4), 255.), 'uv': np.zeros((3, 2)), 'name': 'none'}]
    for i, g in enumerate(groups(P)):
        n = name21(f'SM64T{code(key)}{i}{re.sub("[^A-Za-z0-9]", "", geo)}'); solid == 'model' and MOVE.add(n); save(n, g, tri if i == 0 else None, at, kinds, 12000); names.append(n)
    made[key] = names; return names
def rod(h, moves=0):
    """a pole that is not seen, only climbed; moves: director.c carries it about; -> its part"""
    if ('rod', h, moves) in made: return made['rod', h, moves]
    ring = [(18 * math.sin(math.pi * i / 4), 18 * math.cos(math.pi * i / 4)) for i in range(8)]; tri = []
    m = math.ceil(h / 300)          # (in pieces: he goes through walls as narrow and high as those of a whole long pole)
    for i in range(8):
        (a, b), (c, e) = ring[i], ring[(i + 1) % 8]; tri.append([[0, h, 0], [a, h, b], [c, h, e]])
        for j in range(m): u, v = h * j / m, h * (j + 1) / m; tri += [[[a, u, b], [c, u, e], [c, v, e]], [[a, u, b], [c, v, e], [a, v, b]]]
    P = [{'glass': False, 'image': Image.new('RGBA', (4, 4), (255,) * 4), 'wrap': ('clamp', 'clamp'), 'pos': np.array([[0, 0, 0], [.01, 0, 0], [0, 0, .01]], float), 'nor': np.tile([0., 1., 0.], (3, 1)), 'col': np.full((3, 4), 255.), 'uv': np.zeros((3, 2)), 'name': 'none'}]
    n = made['rod', h, moves] = name21(f'SM64T{code(("rod", h, moves))}0rod'); moves and MOVE.add(n); save(n, P, tri, [0] * len(tri), [CODE('Pole', mat='WoodThick')], 70000 if moves else 12000); return n
DIRECT = []; CASTS = {}; PARKED = [0]          # what the director (tools/play/director.c) moves by Mario 64's own rules
def puppet(st, cast, role, pos, yaw, scale=1.):
    """a character of Mario 64's, one part a bone, waiting far below for the director; -> its parts"""
    d = CASTS.get(cast) or CASTS.setdefault(cast, json.loads((SM / f'puppets/{cast}.json').read_text())); parts = []; got = []
    for i, b in enumerate(d['bones']):
        if ('puppet', cast, i) not in made:
            names = []
            for j, g in enumerate(groups(list(level.parts_of(b['materials'])))):
                n = name21(f'SM64P{code((cast, i))}{j}{cast}'); MOVE.add(n); tri = at = None; kinds = ()
                if i == j == 0 and d.get('collision'): tri, at, kinds = coll(d['collision']['triangles'], '', np.array(d['collision']['vertices'], float))
                save(n, g, tri, at, kinds, 70000); names.append(n)
            made['puppet', cast, i] = names
        for n in made['puppet', cast, i]:
            PARKED[0] += 1; at = (float(pos[0]), float(pos[1]) - 30000 - 40 * PARKED[0], float(pos[2])); st.path([n], [(at, (0, 0, 0), 0, -1, (scale,) * 3)], 0, 0.); parts.append((at, i)); got.append(st.lists[next(k for k, v in st.lists.items() if v and v[-1]['UnitConfigName'] == n)][-1])
    DIRECT.append((st.name, role, cast, pos, yaw, scale, parts)); return got
CORE_ = os.environ.get('CORE', '1') == '1'; POOL = []          # Mario 64's own code moves everything alive (tools/original): each level has the pieces it draws ready
PIECES = {('bob', 1): 'bob', ('wf', 1): 'wf', ('jrb', 1): 'jrb', ('jrb', 2): 'jrb2', ('ccm', 1): 'ccm', ('ccm', 2): 'ccm2', ('bitdw', 1): 'bitdw', ('pss', 1): 'pss', ('bowser_1', 1): 'bowser_1', ('castle_inside', 1): 'castle1', ('castle_inside', 2): 'castle2', ('castle_courtyard', 1): 'courtyard', ('totwc', 1): 'totwc', ('bbh', 1): 'bbh', ('sl', 1): 'sl', ('sl', 2): 'sl2', ('wdw', 1): 'wdw', ('ttm', 1): 'ttm', ('ttm', 2): 'ttm2', ('thi', 1): 'thi', ('thi', 2): 'thi2', ('thi', 3): 'thi3', ('ttc', 1): 'ttc', ('rr', 1): 'rr', ('sa', 1): 'sa', ('wmotr', 1): 'wmotr', ('bits', 1): 'bits', ('bowser_3', 1): 'bowser_3', ('castle_inside', 3): 'castle3', ('castle_grounds', 1): 'grounds', ('hmc', 1): 'hmc', ('cotmc', 1): 'cotmc', ('lll', 1): 'lll', ('lll', 2): 'lll2', ('ssl', 1): 'ssl', ('ssl', 2): 'ssl2', ('ssl', 3): 'ssl3', ('ddd', 1): 'ddd', ('bitfs', 1): 'bitfs', ('bowser_2', 1): 'bowser_2', ('vcutm', 1): 'vcutm'}
def park(st, n):          # (each level its own row: what is left in memory of the last level's parts must not pass for one of this level's; that wrote over Odyssey's air ring and the bay fell over)
    PARKED[0] += 1; at = (400. * (PARKED[0] % 97 - 48), -30000. - 40 * PARKED[0], 10. * list(STAGE.values()).index(st.name) + 10); n is None or st.path([n], [(at, (0, 0, 0), 0, -1, (1., 1., 1.))], 0, 0.); return at
SKY = {('wdw', 1): 'wdw', ('ttm', 1): 'water', ('thi', 1): 'water', ('thi', 2): 'water', ('rr', 1): 'cloud_floor', ('sa', 1): 'cloud_floor', ('wmotr', 1): 'cloud_floor', ('bits', 1): 'bits', ('bowser_3', 1): 'bits', ('sl', 1): 'ccm', ('bbh', 1): 'bbh', ('totwc', 1): 'cloud_floor', ('castle_courtyard', 1): 'water', ('bob', 1): 'water', ('castle_grounds', 1): 'water', ('wf', 1): 'cloud_floor', ('jrb', 1): 'clouds', ('ccm', 1): 'ccm', ('bitdw', 1): 'bidw', ('bowser_1', 1): 'bidw', ('lll', 1): 'bitfs', ('ssl', 1): 'ssl', ('ddd', 1): 'water', ('bitfs', 1): 'bitfs', ('bowser_2', 1): 'bitfs', ('vcutm', 1): 'bidw'}
SKYFAR = 40000
SKYPX = 2 * SKYFAR * math.tan(math.radians(22.5)) / 240                     # one dot of the original's screen, that far away
def chart():
    """grey steps and pure colours, to measure what Odyssey's light makes of a colour (CHART=1)"""
    a = np.zeros((256, 256, 4), np.uint8); a[:, :, 3] = 255
    for i in range(16): a[:, i * 16:i * 16 + 16, :3] = i * 17
    for r, c in enumerate(((1, 0, 0), (0, 1, 0), (0, 0, 1))): a[128 + r * 32:160 + r * 32, :, :3] = a[0, :, :3] * np.array(c)
    return Image.fromarray(a)
def true(im):
    """a colour for the sky so that Odyssey's light shows the one asked for (measured with chart)"""
    a = np.asarray(im).astype(float).copy(); a[:, :, :3] = np.interp(a[:, :, :3], [0, 31, 59, 83, 110, 133, 159, 182, 202, 215, 224, 231, 235, 238, 240, 243], np.arange(16) * 17.); return Image.fromarray(a.round().astype(np.uint8))
def dome(st, sky):
    """the original's sky picture: flat, always square to the eye, 1280 x 960 dots of its screen and going round; director.c slides it (as skybox.c)"""
    n = name21(f'SM64Sky{sky}')
    if n not in MOVE:
        MOVE.add(n); T = []
        def quad(x0, x1, y0, y1, u0, u1, v0, v1): a, b, c, d = [x0, y0, 0, u0, v0], [x1, y0, 0, u1, v0], [x1, y1, 0, u1, v1], [x0, y1, 0, u0, v1]; T.extend([a, b, c, a, c, d])
        for i in range(-12, 12):
            u = (i / 8 + .5, (i + 1) / 8 + .5); x = (i * 160, (i + 1) * 160)
            for k in range(8): quad(*x, 480 - (k + 1) * 120, 480 - k * 120, *u, (k + 1) / 8, k / 8)
            quad(*x, 480, 1200, *u, 0, 0); quad(*x, -1200, -480, *u, 1, 1)
        T = np.array(T, float); T[:, :3] *= SKYPX; im = chart() if os.environ.get('CHART') else true(picsky(sky) or Image.open(SM / f'sky/{sky}.png').convert('RGBA').resize((256, 256), Image.LANCZOS))
        save(n, [{'glass': False, 'image': im, 'wrap': ('wrap', 'clamp'), 'pos': T[:, :3], 'nor': np.tile([0., 1., 0.], (len(T), 1)), 'col': np.full((len(T), 4), 255.), 'uv': T[:, 3:], 'name': 'sky'}], clip=0, shadow=False)
    return n
TREE3D = {'tree_seg3_dl_0302FEE8': ('PeachWorldHomeTree000', 1086.)}          # (Odyssey's own castle has these)
def tree3d(st, dl, P):
    n, high = TREE3D[dl]
    if n not in MOVE:
        MOVE.add(n); m = szs(ROM / f'ObjectData/{n}.szs'); w = oead.SarcWriter.from_sarc(m); lift = szs(ROM / 'ObjectData/CapAppearLavaLiftExKeyMoveParts000.szs')
        for f in list(w.files):
            if f.endswith('.kcl') or f in (n + 'Attribute.byml', 'InitCollision.byml', 'InitSensor.byml', 'InitLod.byml', 'InitDitherAnim.byml', 'InitClipping.byml'): del w.files[f]
        w.files['InitAudio.byml'] = bytes(lift.get_file('InitAudio.byml').data); w.files['InitClipping.byml'] = By.to_binary(Hash({'Radius': F32(70000.), 'NearClipDistance': F32(300.)}), False, 3)
        (OUT / f'ObjectData/{n}.szs').write_bytes(oead.yaz0.compress(w.write()[1]))
    return n, max(g['pos'][:, 1].max() for g in P) / high
SPIN = [('7800', '7828', '7850', '7878'), ('78A0', '78C8', '78F0', '7918'), ('7940', '7968', '7990', '79B8')]
def disc(g):
    """a coin's square picture as a real round"""
    a = np.asarray(g['image'])[:, :, 3] > 100; ys, xs = np.where(a); h, w = a.shape; u0, u1, v0, v1 = xs.min() / w, (xs.max() + 1) / w, ys.min() / h, (ys.max() + 1) / h
    P, U = g['pos'], g['uv']; A = np.linalg.lstsq(np.c_[U, np.ones(len(U))], P, rcond=None)[0]; T = []; at = lambda i: ((u0 + u1) / 2 + (u1 - u0) / 2 * .97 * math.cos(math.pi * i / 12), (v0 + v1) / 2 + (v1 - v0) / 2 * .97 * math.sin(math.pi * i / 12))
    for i in range(24): T += [((u0 + u1) / 2, (v0 + v1) / 2), at(i + 1), at(i)]
    T = np.array(T); n = len(T); return dict(g, glass=False, image=g['image'].convert('RGB').convert('RGBA'), pos=np.c_[T, np.ones(n)] @ A, uv=T, nor=np.tile([0., 1., 0.], (n, 1)), col=np.tile(g['col'][0], (n, 1)))
def thick(g):
    """a coin's round with a front, a back and a rim"""
    P, U, C = g['pos'], g['uv'], g['col']; w = np.ptp(P[:, 0]); z = np.array([0, 0, w * .09]); lo = P.reshape(-1, 3, 3); lu = U.reshape(-1, 3, 2); mid = lu[0, 0]
    if np.cross(lo[0, 1] - lo[0, 0], lo[0, 2] - lo[0, 0])[2] < 0: lo, lu = lo[:, ::-1], lu[:, ::-1]
    c = P.mean(0); face = np.concatenate([lo.reshape(-1, 3) + z, lo[:, ::-1].reshape(-1, 3) - z]); fu = np.concatenate([lu.reshape(-1, 2), lu[:, ::-1].reshape(-1, 2)]); R, ru = [], []
    for t, u in zip(lo, lu):                                             # (the outer edge of each slice, pulled round)
        o = [i for i in range(3) if np.linalg.norm(t[i] - c) > w * .3]
        if len(o) < 2: continue
        i, j = (o[0], o[1]) if (o[0] + 1) % 3 == o[1] else (o[1], o[0]); a, b = t[i], t[j]; q = (u[i] - u) .sum(0) * 0 + u[i] * .93 + u[3 - i - j] * .07
        R += [a - z, b - z, b + z, a - z, b + z, a + z]; ru += [q] * 6
    pos = np.concatenate([face, np.array(R)]); col = np.tile(C[0], (len(pos), 1)); col[len(face):, :3] *= .72; n = len(pos)
    return dict(g, pos=pos, uv=np.concatenate([fu, np.array(ru)]), col=col, nor=np.tile([0., 1., 0.], (n, 1)))
TALL = {'squishable_platform': range(40, 100, 2), 'purple_switch': (13,), 'capswitch_collision_05003448': (20,)}          # (the staircase in the Fire Sea that stretches; switches trodden down)
def pool(st, course, area):
    k = PIECES.get((course, area)); f = SM / f'pieces/{k}.json'
    if not k or not f.exists(): return
    d = json.loads(f.read_text()); L = []; me = SM / 'pieces/mario.json'; metal = course == 'cotmc' or any('metal_cap' in o.get('preset', '') for o in json.loads((SM / f'{course}/area_{level.of(course, area)}_objects.json').read_text())['objects']); d['pieces'].update({n: q for n, q in json.loads(me.read_text()).items() if metal or not n.endswith('_mtl')} if me.exists() else {})      # (and Mario 64's own Mario)
    for fam in SPIN:                                                     # (a coin is four pictures of its turning: here one piece that turns)
        F = [d['pieces'].pop(f'coin_seg3_dl_0300{q}', None) for q in fam]; got = [q for q in F if q]
        if got: d['pieces'][f'coin_seg3_dl_0300{fam[0]}'] = dict(json.loads(f.read_text())['pieces'].get(f'coin_seg3_dl_0300{fam[0]}') or got[0], n=max(q['n'] for q in got) + 4)
    for dl, p in d['pieces'].items():
        for m in p['materials']:          # (creatures that can fade, Toads and Bowser: nothing in them is see-through, and drawn as glass, which hides nothing behind it, they stand there inside out)
            if 'TRANSPARENT' in m['layer'] and 'water_ring' not in dl and min(c[8] for c in m['corners']) == 255 and (not m['file'] or np.array(Image.open(SRC / m['file']).convert('RGBA'))[:, :, 3].min() > 247): m['layer'] = 'LAYER_OPAQUE'
            if dl.startswith('flame_seg3'): m['corners'] = [[*c[:6], c[6] * .25 if c[5] == 255 and c[6] == 50 else c[6], *c[7:]] for c in m['corners']]          # (the red fire: so bright a red turns orange in Odyssey)
        P = list(level.parts_of(p['materials'], True)); big = HERE[0] in DARK + ('SM64BitfsStage',) and (max(np.ptp(np.concatenate([g['pos'] for g in P]), 0)) > 380 or course == 'bbh' and any(w in ' '.join(p['who']) for w in ('BlueCoinSwitch', 'ExclamationBox', 'bhvDoor', 'Bookshelf', 'MeshElevator'))); key = ('piece', dl, big)          # (indoors nothing big throws a shadow: Odyssey's sun would shine through the mountain)
        if key not in made:
            names = []; P = [disc(g) for g in P] if 'coin_seg3' in dl else P
            for g in P:                                                                 # (thin things and pictures show from behind too)
                if not g['glass'] and np.ptp(g['pos'], 0).min() > 1: continue
                for c in ('pos', 'nor', 'col', 'uv'): g[c] = np.concatenate([g[c], g[c].reshape(-1, 3, g[c].shape[-1])[:, ::-1].reshape(-1, g[c].shape[-1])])
            for j, g in enumerate(groups(P)): n = name21(f'SM64D{code(key)}{j}{dl}'); MOVE.add(n); dl.startswith(('mario_', 'boo_', 'bowser_', 'toad_', 'peach_')) and 'key' not in dl and FAINT.add(n); save(n, g, clip=70000, shadow=not big); names.append(n)
            made[key] = names
        few = min(p['n'], 40) if any(w in ' '.join(p['who']) for w in ('Explosion', 'Smoke', 'Sparkle')) else p['n']          # (puffs: 40 at once are plenty; nothing else is ever fewer than in the original)
        if dl in TREE3D:
            n3, size = tree3d(st, dl, list(level.parts_of(p['materials'])))
            for i in range(few): L.append(f'tree {dl} {size:.4f} ' + '%g %g %g' % park(st, n3))
        if 'coin_seg3' in dl:
            if ('thick', dl) not in made: n = made['thick', dl] = name21(f"SM64C{code(('thick', dl))}{dl}"); MOVE.add(n); save(n, [thick(disc(g)) for g in level.parts_of(p['materials'], True)], clip=70000)
            for i in range(few): L.append(f"coin3 {dl} 1 " + '%g %g %g' % park(st, made['thick', dl]))
        if 'bhvEyerokHand' in p['who']:                                   # (one of his hands is the other one mirrored: Odyssey can't turn a piece inside out, so there are both)
            if ('mirror', dl) not in made:
                Q = [dict(g) for g in P]
                for g in Q:
                    for c in ('pos', 'nor', 'col', 'uv'): g[c] = np.array(g[c], float).reshape(-1, 3, np.shape(g[c])[-1])[:, ::-1].reshape(-1, np.shape(g[c])[-1])
                    g['pos'][:, 0] *= -1; g['nor'][:, 0] *= -1
                names = []
                for j, g in enumerate(groups(Q)): n = name21(f"SM64M{code(('mirror', dl))}{j}{dl}"); MOVE.add(n); save(n, g, clip=70000, shadow=not big); names.append(n)
                made['mirror', dl] = names
            few = max((few + 1) // 2, 1)
            for i in range(few): L.append(f"part {dl}_mir " + ' '.join('%g %g %g' % park(st, n) for n in made['mirror', dl]))
        for i in range(few): L.append(f"part {dl} " + ' '.join('%g %g %g' % park(st, n) for n in made[key]))
    if 'shade' not in made:                                                # the dark spots under things, 100 wide, for all levels the same
        made['shade'] = []
        for w in ('circle', 'square'):
            im = np.array(Image.open(SRC / f'textures/segment2/shadow_quarter_{w}.ia8.png').convert('LA')); im = np.concatenate([im, im[:, ::-1]], 1); im = np.concatenate([im, im[::-1]], 0); im = np.dstack([im[:, :, :1]] * 3 + [im[:, :, 1:]])
            n = name21(f'SM64Shade{w}'); MOVE.add(n); save(n, [quad((-50, 0, 50), (100, 0, 0), (0, 0, -100), Image.fromarray(im.astype(np.uint8), 'RGBA'), (1, 1), 180 / 255, True)], clip=20000, shadow=False); made['shade'].append(n)
    for w, n, few in zip(('round', 'square'), made['shade'], (28, 14)): L += [f'part shade_{w} ' + '%g %g %g' % park(st, n) for _ in range(few)]
    if (course, area) in SKY:                                             # waiting where the first look into the level goes (as sky() in director.c), or it stands about as a blue board until the camera is found
        e = node(json.loads((SM / f'{course}/area_{level.of(course, area)}_objects.json').read_text()), 10); (x, y, z), yaw = (e[0], e[1]) if e else ((0, 0, 0), 0); a = math.radians(yaw); s, c = math.sin(a), math.cos(a)
        o = (math.fmod(1280 - 1280 * ((yaw + 180) % 360 - 180) / 360 + 160 + 1280, 1280) - 640) * SKYPX; at = (float(round(x + s * SKYFAR + c * o)), float(round(y + 300)), float(round(z + c * SKYFAR - s * o)))
        st.path([dome(st, SKY[course, area])], [(at, (0, yaw + 180, 0), 0, -1, (1., 1., 1.))], 0, 0.); L.append('part sky %g %g %g' % at)
    if 'guide' not in made:          # (the arrow over Mario's head that shows the way: ours, a golden one)
        made['guide'] = n = name21('SM64Guide'); MOVE.add(n); O = np.array([(0, 70), (45, 10), (18, 10), (18, -60), (-18, -60), (-18, 10), (-45, 10)], float); f = [(0, 6, 1), (2, 5, 3), (3, 5, 4)]; T = []
        v = lambda i, y: (O[i][0], y, O[i][1])
        for a, b, c in f: T += [v(a, 9), v(b, 9), v(c, 9), v(a, -9), v(c, -9), v(b, -9)]
        for i in range(7): j = (i + 1) % 7; T += [v(i, 9), v(j, 9), v(j, -9), v(i, 9), v(j, -9), v(i, -9)]
        T = np.array(T, float); T3 = T.reshape(-1, 3, 3); N = np.cross(T3[:, 1] - T3[:, 0], T3[:, 2] - T3[:, 0]); N /= np.linalg.norm(N, axis=1)[:, None]
        save(n, [{'glass': False, 'image': Image.new('RGBA', (4, 4), (255, 205, 30, 255)), 'wrap': ('clamp', 'clamp'), 'pos': T, 'nor': np.repeat(N, 3, 0), 'col': np.full((len(T), 4), 255.), 'uv': np.zeros((len(T), 2)), 'name': 'guide'}], clip=70000, shadow=False)
    L.append('part guide %g %g %g' % park(st, made['guide']))
    if st.name in HILLS: st.hills = park(st, None); L.append('part hills %g %g %g' % st.hills)          # (parked too: with Mario 64's sky they would look in at its edge)
    for q, p in d['solid'].items():
        if ('solid', q) not in made:
            tri, at, kinds = coll(p['triangles'], course, np.array(p['vertices'], float) * p['scale']); n = name21(f"SM64S{code(('solid', q))}{q}"); MOVE.add(n); e = np.array([[0, 0, 0], [.01, 0, 0], [0, 0, .01]], float)
            save(n, [{'glass': False, 'image': Image.new('RGBA', (4, 4), (255,) * 4), 'wrap': ('clamp', 'clamp'), 'pos': e, 'nor': np.tile([0., 1., 0.], (3, 1)), 'col': np.full((3, 4), 255.), 'uv': np.zeros((3, 2)), 'name': 'none'}], tri, at, kinds, 70000); made['solid', q] = n
        for i in range(p['n'] + 1): L.append(f"solid {q} " + '%g %g %g' % park(st, made['solid', q]))
        for t in next((v for w, v in TALL.items() if w in q), ()):          # (squashed only from above: Odyssey knows solid things of one size in all directions, so one more of each height; "~40": 40 of 100 high)
            if ('solid', q, t) not in made:
                tri, at, kinds = coll(p['triangles'], course, np.array(p['vertices'], float) * p['scale'] * np.array([1, t / 100, 1])); n = name21(f"SM64S{code(('squashed', q, t))}{q}"); MOVE.add(n); e = np.array([[0, 0, 0], [.01, 0, 0], [0, 0, .01]], float)
                save(n, [{'glass': False, 'image': Image.new('RGBA', (4, 4), (255,) * 4), 'wrap': ('clamp', 'clamp'), 'pos': e, 'nor': np.tile([0., 1., 0.], (3, 1)), 'col': np.full((3, 4), 255.), 'uv': np.zeros((3, 2)), 'name': 'none'}], tri, at, kinds, 70000); made['solid', q, t] = n
            a_, b_ = q.rsplit(' ', 1); [L.append(f"solid {a_}~{t} {b_} " + '%g %g %g' % park(st, made['solid', q, t])) for i in range(1 if 'squish' in q else p['n'] + 1)]
    for q, h, few in {'ddd': (('rod800', 800, 9),), 'bob': (('rod700', 700, 1),), 'thi': (('rod700', 700, 1),), 'bitfs': (('rod710', 710, 4),)}.get(k, ()):          # (core.c, poles: the ones that slide about in the dock, Koopa's flag, those that Bowser in the Fire Sea's cages carry up and down)
        for i in range(few + 1): L.append(f'solid {q} 1.00 ' + '%g %g %g' % park(st, rod(h, 1)))
    most = sum((len(l.split()) - (2 if l.startswith(('part', 'solid')) else 3)) // 3 for l in L if l.startswith(('part', 'solid', 'coin3', 'tree'))); print('   moving parts', st.name, most)
    POOL.append(f"stage {st.name} {d['level'][0]} {d['level'][1]}"); POOL.extend(L); print('   pieces', sum(l.startswith('part') for l in L), 'solids', sum(l.startswith('solid') for l in L), 'parts', PARKED[0])
def watched(st, what, pos):
    """something unseen that Odyssey takes for the enemy whose end brings a star"""
    e = np.array([[0, 0, 0], [.01, 0, 0], [0, 0, .01]], float); n = name21('SM64Watched'); MOVE.add(n)
    if 'watched' not in made: made['watched'] = 1; save(n, [{'glass': False, 'image': Image.new('RGBA', (4, 4), (255,) * 4), 'wrap': ('clamp', 'clamp'), 'pos': e, 'nor': np.tile([0., 1., 0.], (3, 1)), 'col': np.full((3, 4), 255.), 'uv': np.zeros((3, 2)), 'name': 'none'}], clip=70000)
    WATCH[0] += 1; at = (float(pos[0]), -27000. - 40 * WATCH[0], float(pos[2])); st.path([n], [(at, (0, 0, 0), 0, -1, (1., 1., 1.))], 0, 0.); POOL.append(f'stage {st.name} 0 0'); POOL.append(f'watch {what} %g %g %g' % at); return [st.lists[next(k for k, v in st.lists.items() if v and v[-1]['UnitConfigName'] == n)][-1]]
WATCH = [0]
def later_star(st, i, pos, out, name):
    """a star that comes when Mario 64's code brings its own (number i of the course)"""
    q = star(st, pos, out, name, 'ShineAddHeight', 'ShineActor'); e = watched(st, i, pos); w = st.put('AllDeadWatcherWithShine', pos); lst, k = next((l, j) for l, v in st.lists.items() for j, x in enumerate(v) if x is e[0]); del st.lists[lst][k]; linked(e[0], 'WatchTargetEnemy'); w['Links'] = Hash({'WatchTargetEnemy': Arr([e[0]]), 'ShineActor': Arr([q])})
COURSES = 'bob wf jrb ccm bbh hmc lll ssl ddd sl wdw ttm thi ttc rr bitdw bitfs bits pss cotmc totwc vcutm wmotr sa'.split()
FIRST_ = {'bob': 0, 'wf': 6, 'jrb': 12, 'ccm': 18, 'pss': 24, 'bitdw': 26, 'bowser_1': 27, 'hmc': 28, 'lll': 34, 'cotmc': 40, 'vcutm': 41, 'ssl': 43, 'ddd': 49, 'bitfs': 55, 'bowser_2': 56, 'totwc': 57, 'castle_inside': 58, 'bbh': 63, 'sl': 69, 'wdw': 75, 'ttm': 81, 'thi': 87, 'ttc': 93, 'rr': 99, 'sa': 105, 'wmotr': 106, 'bits': 107, 'bowser_3': 108}          # each course's first place in the save: never changed again, or a player's stars become others
MOST = 136          # places in this kingdom's list: its own 43 and new ones behind them, for all of Mario 64's (the game holds 1024, its own are 775)
COINS100 = '100 Coins'; HUNDRED_ = 109          # the star for a hundred coins comes wherever the hundredth is taken, so each part of a course has one, with a place of its own in the save (from 109 on, in this order, never changed again); any of them is the course's seventh star
HUNDRED = [('bob', 1), ('wf', 1), ('jrb', 1), ('jrb', 2), ('ccm', 1), ('ccm', 2), ('bbh', 1), ('hmc', 1), ('lll', 1), ('lll', 2), ('ssl', 1), ('ssl', 2), ('ssl', 3), ('ddd', 1), ('sl', 1), ('sl', 2), ('wdw', 1), ('ttm', 1), ('ttm', 2), ('thi', 1), ('thi', 2), ('thi', 3), ('ttc', 1), ('rr', 1)]
def numbers():
    """the save numbers of this kingdom's stars: the 43 there are, then numbers no star of the game has"""
    fs = oead.SarcWriter.from_sarc(szs(ROM / 'SystemData/ShineInfo.szs')).files; used = set(); mine = []
    for f in fs:
        if not f.startswith('ShineList_'): continue
        L = By.from_binary(fs[f])['ShineList']; n = [int(L[i]['UniqueId']) for i in range(len(L))]; used |= set(n); mine = n if 'PeachWorldHomeStage' in f else mine
    return mine + [i for i in range(2, 1168) if i not in used][:MOST - len(mine)]
def places():
    """where the save keeps each star, and which of Mario 64's it is: place in the list, number, course (30: Bowser's first key), star"""
    ids = numbers(); by = {v: c for (c, _), v in STAGE.items()}; L, used = [], set()
    whole = {v: k for k, v in STAGE.items()}
    for stage, _, _, name in STARS:
        if name == COINS100: L.append(HUNDRED_ + HUNDRED.index(whole[stage])); continue
        c = by[stage]; N = names().get(c, []); k = next((j for j, n in enumerate(N) if n == name and (c, j) not in used), None)
        if k is None: print('   a star of no course', stage, name); L.append(None); continue
        used.add((c, k)); L.append(FIRST_[c] + k)
    return L, ids
def got():
    L, ids = places(); by = {v: c for (c, _), v in STAGE.items()}
    return [f"got {i} {ids[i]} { {'bowser_1': 30, 'bowser_2': 31}[by[s[0]]] if by[s[0]] in ('bowser_1', 'bowser_2') else 32 if by[s[0]] == 'castle_inside' else COURSES.index(by[s[0]])} {6 if s[3] == COINS100 else i - FIRST_[by[s[0]]]}" for i, s in sorted((i, s) for i, s in zip(L, STARS) if i is not None)]
def direct():
    """what the director reads"""
    L = []
    for n, d in CASTS.items():
        L.append(f"cast {n} {len(d['bones'])} {len(d['anims'])}"); L.append('flat ' + ' '.join(str(int(b['flat'])) for b in d['bones']))
        for a in d['anims']: L.append(f'anim {len(a)}'); L += [' '.join(f'{v:.5g}' for q in f for v in q) for f in a]
    for s, r, c, p, y, k, P in DIRECT: L.append(f"obj {s} {r} {c} {p[0]} {p[1]} {p[2]} {y} {k} {len(P)}"); L += [f'{a[0]} {a[1]} {a[2]} {b}' for a, b in P]
    old = OUT / 'SM64/core.txt'; new = {l.split()[1] for l in POOL if l.startswith('stage ')}; keep = []; on = 0          # (only some levels built: the others' lists stay)
    if sys.argv[1:] and old.exists():
        for l in old.read_text().split('\n'):
            if l == 'end': break
            if l.startswith('stage '): on = l.split()[1] not in new
            if on or l.startswith('got '): keep.append(l)
    if not sys.argv[1:]: POOL[:0] = got()
    elif STARS:          # (the game's list of stars is only written when everything is built: a new level's own would never count)
        has = {tuple(l.split()[3:]) for l in keep if l.startswith('got ')}; no = [l for l in got() if tuple(l.split()[3:]) not in has]
        if no: print('!!', len(no), 'stars are not in the list yet: build everything (external/make.sh)')
    POOL[:0] = keep
    (OUT / 'SM64').mkdir(exist_ok=True); (OUT / 'SM64/director.txt').write_text('\n'.join(L) + '\nend\n'); (OUT / 'SM64/core.txt').write_text('\n'.join(POOL) + '\nend\n')
def spin(yaw, x, z): a = math.radians(yaw); return x * math.cos(a) + z * math.sin(a), -x * math.sin(a) + z * math.cos(a)
def coins(o, st):
    """a coin formation's places"""
    f = o['param'] if isinstance(o['param'], int) else 0; k = o.get('preset', ''); x, y, z = o['pos']; yaw = o['rot'][1]; P = []
    if 'ring' in k: P = [(300 * math.sin(i * math.pi / 4), 0, 300 * math.cos(i * math.pi / 4)) if 'vertical' not in k else (200 * math.cos(i * math.pi / 4), 200 * math.sin(i * math.pi / 4) + 200, 0) for i in range(8)]
    elif 'arrow' in k: P = [(0, 0, -150), (0, 0, -50), (0, 0, 50), (0, 0, 150), (-50, 0, 100), (-100, 0, 50), (50, 0, 100), (100, 0, 50)]
    elif 'vertical' in k: P = [(0, 160 * .8 * i, 0) for i in range(5)]
    else: P = [(0, 0, 160 * (i - 2)) for i in range(5)]
    for a, b, c in P: q = spin(yaw, a, c); st.put('Coin', (x + q[0], y + b + 40, z + q[1]))
SHOW = {'bhvSeesawPlatform': 'model', 'bhvSlidingPlatform2': 'model', 'bhvFerrisWheelAxle': None, 'bhvAnimatesOnFloorSwitchPress': 'model', 'bhvRotatingPlatform': 'model', 'bhvWfTumblingBridge': 'model', 'bhvGiantPole': 'pole', 'bhvTree': 'pole',
        'bhvStaticObject': None, 'bhvSquarishPathMoving': None, 'bhvWfSlidingPlatform': None, 'bhvWfRotatingWoodenPlatform': None, 'bhvSmallBomp': None, 'bhvLargeBomp': None, 'bhvKickableBoard': None, 'bhvWfBreakableWallRight': None,
        'bhvWfBreakableWallLeft': None, 'bhvTower': None, 'bhvBulletBillCannon': None, 'bhvTowerDoor': None, 'bhvRockSolid': None, 'bhvPillarBase': None, 'bhvFallingPillar': 'model', 'bhvJrbFloatingPlatform': None, 'bhvJrbSlidingBox': None, 'bhvCannonClosed': None,
        **({} if CORE_ else {'bhvMoatGrills': None}), 'bhvHiddenAt120Stars': None,          # (the moat's bars go away in the course of the game: Mario 64's own program shows them)
        'bhvPlatformOnTrack': 'model', 'bhvSnowmansBottom': 'model', 'bhvSnowmansHead': 'model', 'bhvCastleFlagWaving': None, 'bhvChainChompGate': None, 'bhvWarpPipe': None, 'bhvShipPart3': None, 'bhvWoodenPost': 'model', 'bhvStarDoor': None, 'bhvBreakableBox': None, 'bhvExclamationBox': None}
MADE = {('thi', 1): [(0, (-6300, -1850, -6300)), (2, (7100, -1300, -6000))], ('thi', 3): [(5, (0, 2048, 0))], ('ttm', 1): [(1, (2500, -1200, 1300))], ('sl', 1): [(1, (130, 1600, -4335))],          # (the ice bully)
        ('bbh', 1): [(0, (980, 1100, 250)), (1, (-1600, -2100, 205)), (4, (700, 3200, 1900)), (5, (1370, 2000, -320))],          # (the big ghosts of the hall, the merry-go-round and the balcony; the big eye)
        ('ssl', 1): [(0, (-5550, 300, -930))], ('ssl', 3): [(3, (0, -900, -3700))],          # (klepto.inc.c, eyerok.inc.c)
        ('ddd', 1): [(1, (-1900, -4000, -1400)), (3, (3400 + 8192, -3200, -500)), (4, (-3180, -3600, 120))],          # (the chests, the jet stream's rings, the manta ray's)
        ('bob', 1): [(1, (3030, 4500, -4600))], ('jrb', 1): [(1, (6833, -3654, 2230)), (2, (-1800, -2500, -1700))], ('ccm', 1): [(0, (2500, -4350, 5750)), (1, (3167, -4300, 5108)), (4, (-4700, -1024, 1890))],
        ('ccm', 2): [(2, (-7339, -5700, -6774))], ('pss', 1): [(1, (-6358, -4300, 4700))]}          # stars that only Mario 64's program brings, not its levels: Koopa's race; the eel, the cave's chests; the mountain's slide, the little penguin, the snowman; the penguins' race; the slide in under 21 seconds
ARENA = {'bob': ((2900, 4293, -4800), .8), 'wf': ((0, 3584, 0), .58)}         # where the bosses fight: middle, size (1 = 1750 around)
STAR = {'bhvStar', 'bhvHiddenRedCoinStar', 'bhvHiddenStar', 'bhvBowserCourseRedCoinStar', 'bhvKingBobomb', 'bhvWhompKingBoss', 'bhvCcmTouchedStarSpawn'}
def act(o):
    """which of its level's stars an object gives (0 to 5)"""
    q = o['param'] if isinstance(o['param'], int) else 0; k = o.get('preset', ''); return int(k[-1]) - 1 if 'box_star' in k else (q >> 24) & 255 if q > 0xFFFF else 0
@lru_cache(None)
def names():
    """the stars' names from Mario 64's own text"""
    t = (SRC / 'text/us/courses.h').read_text(encoding='utf8'); g = lambda a: [title(x) for x in re.findall(r'_\("([^"]*)"\)', a)]
    d = {m[1].lower(): g(m[2])[1:] for m in re.finditer(r'COURSE_ACTS\(COURSE_(\w+),(.*?\))\)', t.replace('\n', ' ') + '))', re.S)}
    d.update((m[1].lower(), [title(m[2])] * 2) for m in re.finditer(r'SECRET_STAR\(COURSE_(\w+), _\("([^"]*)"', t)); d['bitdw'] = ["Bowser in the Dark World: Red Coins"]; d['bowser_1'] = ['Bowser in the Dark World']; d['bitfs'] = ['Bowser in the Fire Sea: Red Coins']; d['bits'] = ['Bowser in the Sky: Red Coins']; d['bowser_2'] = ['Bowser in the Fire Sea']; d['castle_inside'] = ["Castle Secret Star: " + x for x in ('The Toad in the Basement', 'The Toad Upstairs', 'The Toad on the Top Floor', 'Catch MIPS!', 'Catch MIPS Again!')]; return d
def title(x): w = re.sub(r"[A-Za-z][A-Za-z']*", lambda m: m[0].capitalize(), x.strip()); return re.sub(r'(?<=[ ])(The|On|To|In|Of|With|For|At|By|Into|Onto|Out)(?= )', lambda m: m[0].lower(), w)
def star(st, pos, out=None, name='', unit='Shine', link=''):
    """a star; out: the way it throws Mario out of the level (as Mario 64 does), a warp [level, area, node]; link: how the thing that gives it is linked to it"""
    k = (LEVEL.get(out[0], out[0]), out[1]) if out else None; k = dict(ChangeStageName=STAGE[k], ChangeStageId=f'n{out[2]}') if k in STAGE else {}
    lst, o = st.make(unit, pos); k.update(IsUseGetDemoCamera=False, IsUseWarpCamera=False)
    for a, v in k.items():
        o[a] = v
    if link: linked(o, link); st.view.append((str(o['Id']), pos))
    else: st.lists.setdefault(lst, []).append(o)
    STARS.append((st.name, str(o['Id']), pos, name)); return o
def linked(o, link): o['IsLinkDest'] = True; o['SrcUnitLayerList'] = Arr([Hash({'LayerName': 'Common', 'LinkName': link})]); return o
def red(st, P, pos, out, name):
    """the red coins' star: five shards (all Odyssey counts), the rest coins"""
    def over(x, y, z):                                             # ground not far below?
        k = (st.tri[:, :, 1].min(1) > y - 700) & (st.tri[:, :, 1].min(1) < y + 60); return limits.floor_at(st.tri[k], x, z, y + 60) if k.any() else False
    def near(p):
        for r in range(50, 500, 50):
            for a in range(0, 360, 30):
                x, z = p[0] + r * math.sin(math.radians(a)), p[2] + r * math.cos(math.radians(a))
                if over(x, p[1], z) and over(x + 60 * math.sin(math.radians(a)), p[1], z + 60 * math.cos(math.radians(a))): return (x, p[1], z)
    solid = [p for p in P if over(*p)]; more = sorted((p for p in P if p not in solid and near(p)), key=lambda p: math.dist(p, near(p))) + [p for p in P if p not in solid and not near(p)]
    Q = sorted(solid + more[:max(0, 5 - len(solid))], key=lambda p: p[1]); pick = [Q[round(i * (len(Q) - 1) / 4)] for i in range(5)]; keep = [p if p in solid else near(p) or p for p in pick]
    P = [p for p in P if p not in pick] + keep; print('   shards', [[round(v) for v in p] for p in keep], 'moved', sum(a != b for a, b in zip(pick, keep)))
    for p in P:
        if p not in keep: st.put('Coin', (p[0], p[1] + 40, p[2]), scale=(1.4,) * 3)
    w = st.put('ShineChipWatcher', pos); w['Links'] = Hash({'ShineActorWithCamera': Arr([star(st, pos, out, name, 'ShineWithAppearCamera', 'ShineActorWithCamera')]), 'WatchTargetShineChip': Arr([linked(st.make('ShineChip', (p[0], p[1] + 60, p[2]), IsConnectToCollision=False)[1], 'WatchTargetShineChip') for p in keep])})
def chests(st, P, pos, out, name):
    """chests to open in their order"""
    w = st.put('TreasureBoxSequentialDirector', pos, isResetRange=False); L = []; st.view.append((str(w['Id']), pos))
    for i, (x, y, z, a) in enumerate(P):
        c = linked(st.make('TreasureBoxSequential', (x, y, z), (0, a * 360 / 65536, 0), Number=i + 1)[1], 'TreasureBoxSequential'); L.append(c)
    c['Links'] = Hash({'Shine': Arr([star(st, pos, out, name, 'ShineAddHeight', 'Shine')])}); w['Links'] = Hash({'TreasureBoxSequential': Arr(L)})
def eel(st, pos, yaw, size):
    w = st.put('UtsuboWatcher', pos); w['Links'] = Hash({'Utsubo': Arr([linked(st.make('Utsubo', pos, (0, yaw, 0))[1], 'Utsubo')]), 'UtsuboMoveArea': Arr([linked(st.make('UtsuboMoveArea', (pos[0], pos[1] - 100, pos[2]), (0, yaw, 0), size)[1], 'UtsuboMoveArea')])})
CHESTS = {('jrb', 1): ([(-1700, -2812, -1150, 32767), (-1150, -2812, -1550, 32767), (-2400, -2812, -1800, 32767), (-1800, -2812, -2100, 32767)], (-1800, -2500, -1700), 2), ('jrb', 2): ([(400, -350, -2700, 0), (650, -350, -940, -0x6001), (-550, -350, -770, 0x5FFF), (100, -350, -1700, 0)], (0, 300, -1800), 0)}
def words():
    """the star names and Odyssey's own lines put Mario 64's way (English)"""
    by = {}
    for n, k, p, t in STARS: by.setdefault(n, {})[f'ScenarioName_{k}'] = t
    GOT = {'de': 'STERN ERHALTEN!', 'fr': 'VOUS AVEZ UNE ÉTOILE !', 'es': '¡HAS CONSEGUIDO UNA ESTRELLA!', 'it': 'HAI PRESO UNA STELLA!', 'nl': 'JE HEBT EEN STER!', 'ru': 'ВЫ ПОЛУЧИЛИ ЗВЕЗДУ!', 'ja': 'スターをてにいれた！', 'ko': '스타를 얻었다!'}
    OUTOF = {'de': 'Kurs verlassen', 'es': 'Salir del nivel', 'fr': 'Quitter le niveau', 'it': 'Esci dal livello', 'nl': 'Level verlaten', 'ru': 'Покинуть уровень', 'ja': 'コースからでる', 'ko': '코스에서 나가기', 'CNzh': '退出关卡', 'TWzh': '離開關卡'}          # (the same as in hook.h WORDS)
    SET = {'de': 'Einstellungen', 'fr': 'options', 'es': 'Ajustes', 'it': 'Opzioni', 'nl': 'Instellingen', 'ru': 'Настройки', 'ja': 'せってい', 'ko': '설정', 'zh': '设置'}
    # (every language there is, not the English ones alone: the game takes the one Windows has, and without words for our stages it crashed before the title)
    for lang in sorted(p.parent.parent.name for p in (ROM / 'LocalizedData').glob('*/MessageData/StageMessage.szs')):
        q = OUT / f'LocalizedData/{lang}/MessageData'; q.mkdir(parents=True, exist_ok=True); w = oead.SarcWriter.from_sarc(szs(ROM / f'LocalizedData/{lang}/MessageData/StageMessage.szs')); h, S = msbt.read(bytes(w.files['PeachWorldHomeStage.msbt']))
        for n in STAGE.values(): w.files[f'{n}.msbt'] = msbt.write(h, S, by.get(n, {}))
        (q / 'StageMessage.szs').write_bytes(oead.yaz0.compress(w.write()[1])); w = oead.SarcWriter.from_sarc(szs(ROM / f'LocalizedData/{lang}/MessageData/LayoutMessage.szs'))
        for f in ('ResultNormal', 'ResultMainGet', 'ResultGrandGet'): h, S = msbt.read(bytes(w.files[f + '.msbt'])); w.files[f + '.msbt'] = msbt.write(h, S, {f + '_Get': GOT.get(lang[2:], 'YOU GOT A STAR!')})
        h, S = msbt.read(bytes(w.files['Menu.msbt'])); w.files['Menu.msbt'] = msbt.write(h, S, {'Menu_VR': OUTOF.get(lang) or OUTOF.get(lang[2:], 'Exit Course')})          # (that line is our Exit Course, hook.h; the game keeps only as much room as its own words have)
        (q / 'LayoutMessage.szs').write_bytes(oead.yaz0.compress(w.write()[1]))
        for z in ('SystemMessage', 'StageMessage', 'LayoutMessage'):                                # (the same length, so nothing else moves)
            f = q / f'{z}.szs'; w = oead.SarcWriter.from_sarc(szs(f if f.exists() else ROM / f.relative_to(OUT)))
            for n in list(w.files):
                d = bytes(w.files[n])
                for a, b in (('Power Moon', 'Power Star'), ('POWER MOON', 'POWER STAR')): d = d.replace(a.encode('utf-16le'), b.encode('utf-16le'))
                if n == 'PlayGuideMenu.msbt': h, S = msbt.read(d); k = 'PlayGuideMenu_Guide'; v = msbt.texts(S)[msbt.labels(S)[k]].decode('utf-16le', 'surrogatepass')[:-1]; d = msbt.write(h, S, {k: v[:v.rindex(' ') + 1] + SET.get(lang[2:], 'Settings')})          # (what the minus button opens: hook.h)
                w.files[n] = d
            f.write_bytes(oead.yaz0.compress(w.write()[1]))
def project():
    """the game only opens the text files listed in the project file: ours join the list"""
    import struct
    for z in (ROM / 'LocalizedData/Common/ProjectData.szs',):
        w = oead.SarcWriter.from_sarc(szs(z)); h, S = msbt.read(bytes(w.files['ProjectData.msbp'])); out = b''
        for k, d in S:
            if bytes(k) == b'CTI1':
                n = struct.unpack_from('<I', d)[0]; L = [d[o:d.index(b'\0', o)] for o in struct.unpack_from(f'<{n}I', d, 4)]; m = next(x for x in L if b'PeachWorldHomeStage' in x); L += [m.replace(b'PeachWorldHomeStage', v.encode()) for v in dict.fromkeys(STAGE.values()) if v != 'PeachWorldHomeStage']
                o = 4 + 4 * len(L); a = struct.pack('<I', len(L)); b = b''
                for x in L: a += struct.pack('<I', o + len(b)); b += x + b'\0'
                d = a + b
            out += k + struct.pack('<I', len(d)) + b'\0' * 8 + d; out += b'\xab' * (-len(out) % 16)
        h = bytearray(h); struct.pack_into('<I', h, 18, len(out) + 32); w.files['ProjectData.msbp'] = bytes(h) + out; q = OUT / z.relative_to(ROM); q.parent.mkdir(parents=True, exist_ok=True); q.write_bytes(oead.yaz0.compress(w.write()[1]))
def slots():
    """the Cap Kingdom's moon list, its save numbers kept, now the Mario 64 stars"""
    w = oead.SarcWriter.from_sarc(szs(ROM / 'SystemData/ShineInfo.szs')); f = 'ShineList_PeachWorldHomeStage.byml'; b = By.from_binary(w.files[f]); L = b['ShineList']; ids = numbers(); assert len(STARS) <= len(ids), len(STARS)
    for i in range(len(L), len(ids)): x = Hash({k: v for k, v in L[0].items()}); x['UniqueId'] = oead.S32(ids[i]); x['HintIdx'] = oead.S32(i); L.append(x)
    at = dict(zip(places()[0], STARS))
    for i, x in enumerate(L):
        n, k, p, _ = at[i] if i in at else ('PeachWorldHomeStage', f'none{i}', (0, -9000, 0), ''); x['StageName'] = n; x['ObjId'] = k; x['Trans'] = vec(*p); x['MainScenarioNo'] = oead.S32(-1); x['IsMoonRock'] = False
    w.files[f] = By.to_binary(b, False, 3); (OUT / 'SystemData/ShineInfo.szs').write_bytes(oead.yaz0.compress(w.write()[1])); print('stars', len(STARS))
def bowser(st, mid, size):
    """Odyssey's first Bowser fight with what it is linked to, moved and shrunk to this arena"""
    lst, raw = sample('KoopaLv1'); by = By.from_binary(szs(ROM / 'StageData/CloudWorldHomeStageMap.szs').get_file('CloudWorldHomeStageMap.byml').data); o = next(o for o in by[0]['ObjectList'] if o['UnitConfigName'] == 'KoopaLv1')
    keep = ('BarrierField', 'BattleStartPlayerPose', 'DemoStartArea', 'KoopaShip', 'LandPoint', 'Peach', 'SwitchBattleKeepOn')
    def fix(o, top, link):
        t = [float(o['Translate'][k]) for k in 'XYZ']; far = link in ('KoopaShip', 'Peach', 'DemoStartArea'); k = 1 if far or top else size
        o['Translate'] = vec(mid[0] + t[0] * k, mid[1] + (t[1] - 286 if far else 0), mid[2] + t[2] * k); st.n += 1; o['Id'] = f'obj{st.n}'; o['LayerConfigName'] = 'Common'; o['PlacementFileName'] = st.name
        if link == 'BarrierField': o['Scale'] = vec(size, 1, size)
        if 'SrcUnitLayerList' in o:
            for x in o['SrcUnitLayerList']: x['LayerName'] = 'Common'
        L = Hash({})
        for n, v in o['Links'].items():
            if top and n in keep:
                for x in v: fix(x, False, n)
                L[n] = v
        o['Links'] = L
    fix(o, True, ''); st.lists.setdefault('ObjectList', []).append(o)
def boss(st, unit, home, mid, size, prize, **set):
    """one of Odyssey's boss fights moved here and shrunk around `mid`; it leaves the star at `prize`"""
    b = next(iter(By.from_binary(szs(ROM / f'StageData/{home}Map.szs').get_file(f'{home}Map.byml').data))); o = next(x for l in b if not isinstance(b[l], str) for x in b[l] if x['UnitConfigName'] == unit)
    c = [float(o['Links']['BarrierField'][0]['Translate'][k]) for k in 'XYZ']; far = ('GKShip',); lst = next(l for l in b if not isinstance(b[l], str) and any(x['UnitConfigName'] == unit for x in b[l]))
    def at(t, k): return vec(*(mid[i] + (float(t['XYZ'[i]]) - c[i]) * (k if i != 1 else 1) for i in range(3)))
    def fix(o, top, link):
        k = 1 if link in far else size; o['Translate'] = at(o['Translate'], k); st.n += 1; o['Id'] = f'obj{st.n}'; o['LayerConfigName'] = 'Common'; o['PlacementFileName'] = st.name
        for r in o.get('RailPoints', []):
            r['Translate'] = at(r['Translate'], k)
            if 'ControlPoints' in r: r['ControlPoints'] = Arr([at(q, k) for q in r['ControlPoints']])
        if link in ('BarrierField', 'HostSyncTowerCameraArea'): o['Scale'] = vec(*(float(o['Scale'][a]) * (size if a != 'Y' else 1) for a in 'XYZ'))
        for x in o.get('SrcUnitLayerList', []): x['LayerName'] = 'Common'
        L = Hash({})
        for n, v in o['Links'].items():
            if top and n not in ('MoonWorldRiseMapParts', 'ShineActor'):
                for x in v: fix(x, False, n)
                L[n] = v
        o['Links'] = L
    old = str(o['Id']); fix(o, True, '')
    for t in By.from_binary(szs(ROM / f'StageData/{home}Map.szs').get_file('CameraParam.byml').data)['Tickets']:      # its own cameras
        if 'ObjId' in t['Id'] and str(t['Id']['ObjId']) == old: t['Id']['ObjId'] = str(o['Id']); st.tickets.append(t)
    if unit == 'Stacker': sw = o['Links']['SwitchStartDemo'][0]; sw = By.from_binary(By.to_binary(Arr([sw]), False, 3))[0]; st.n += 1; sw['Id'] = f'obj{st.n}'; o['Links']['SwitchDeadOn'] = Arr([sw]); prize['Links'] = Hash({'SwitchAppear': Arr([sw])}); prize['IsLinkDest'] = False; st.lists.setdefault('PlayerStartInfoList', []).append(prize)
    else: o['Links']['ShineActor'] = Arr([prize])
    st.lists.setdefault(lst, []).append(o)
    for k, v in set.items(): o[k] = v
    a = st.put('SwitchOnArea', (mid[0], mid[1] - 100, mid[2]), scale=(2.4 * size, 1.2, 2.4 * size), ModelName='AreaCubeBase'); a['Links'] = Hash({'SwitchAreaOn': o['Links']['SwitchStartDemo']}); return o
ALIVE = set('''bhvPiranhaPlant bhvBulletBill bhvThwomp bhvThwomp2 bhvSmallWhomp bhvBobomb bhvSpindrift bhvYellowCoin bhvOneCoin bhvCoinFormation bhvRedCoin bhvHiddenBlueCoin bhvMovingBlueCoin bhvGoomba bhvGoombaTripletSpawner bhvRecoveryHeart bhv1Up bhvHidden1up bhv1upSliding bhvChainChomp bhvBreakableBox bhvBreakableBoxSmall bhvWoodenPost bhvCannonClosed bhvChainChompGate bhvBowserBomb bhvDoor bhvStarDoor bhvDoorWarp'''.split())
# parts of the level that move, break or are only there for some of its stars: Mario 64's code draws them too, so what is seen is what one stands on
LIVE = set('''bhvSeesawPlatform bhvSlidingPlatform2 bhvFerrisWheelAxle bhvFerrisWheelPlatform bhvAnimatesOnFloorSwitchPress bhvRotatingPlatform bhvSquarishPathMoving bhvWfSlidingPlatform bhvWfRotatingWoodenPlatform bhvSmallBomp bhvLargeBomp bhvCheckerboardElevatorGroup bhvCheckerboardPlatformSub bhvTower bhvTowerDoor bhvTowerPlatformGroup bhvWfElevatorTowerPlatform bhvWfSlidingTowerPlatform bhvWfSolidTowerPlatform bhvBulletBillCannon bhvWfBreakableWallLeft bhvWfBreakableWallRight bhvKickableBoard bhvWfTumblingBridge bhvTumblingBridgePlatform bhvFallingPillar bhvFallingPillarHitbox bhvJrbFloatingPlatform bhvJrbSlidingBox bhvShipPart3 bhvPlatformOnTrack bhvTrackBall'''.split())
def objects(st, course, area, d):
    seen = {}; out = d['warps'].get('240') if not course.startswith('castle') else None
    reds = [tuple(o['pos']) for o in d['objects'] if o['beh'] == 'bhvRedCoin']; N = names().get(course, [''] * 6); called = lambda i: N[min(i, len(N) - 1)]
    for i, q in MADE.get((course, area), []) if CORE_ else []: later_star(st, i, (q[0], q[1] - 40, q[2]), out, called(i))
    if (course, area) in CHESTS and not CORE_: P, q, i = CHESTS[course, area]; chests(st, P, q, out, called(i))
    later = st.switch() if any(o['beh'] == 'bhvWhompKingBoss' for o in d['objects']) else None; todo = []      # (what stands there only once the Whomp King's star is taken)
    for o in sorted(d['objects'], key=lambda o: o['acts'] == 62 if later else 0):
        if not CORE_ and o['beh'] == 'bhvBowserBomb' and abs(o['pos'][0]) < 10 and o['pos'][2] > 0: continue                 # (it would block the way to the prize)
        for q in todo: tag(st, q, later)
        todo = [{k: len(v) for k, v in st.lists.items()}] if later and not CORE_ and o['acts'] == 62 else []
        if not CORE_ and o['beh'] == 'bhvStarDoor': dx, dz = spin(o['rot'][1], -80, 0); o = dict(o, pos=[o['pos'][0] + dx, o['pos'][1], o['pos'][2] + dz])      # slid open: Odyssey can't ask for 8 stars here
        b, p, yaw = o['beh'], o['pos'], o['rot'][1]; x, y, z = p
        if CORE_ and (course, area) in PIECES and (b in ALIVE or b == 'bhvExclamationBox' and act(o) != 4 and 'box_star' not in o.get('preset', '')): continue
        if CORE_ and (course, area) in PIECES and b in LIVE: continue
        if CORE_ and course == 'totwc' and b == 'bhvStaticObject': continue          # (clouds that turn to the camera: Mario 64's code moves them)
        if CORE_ and b == 'bhvBowser' and course == 'bowser_3': continue          # (no key and no star of the other game's: the great star is Mario 64's, and the end begins)
        if CORE_ and b == 'bhvBowser':            # Mario 64's own; the star comes out of hiding when Mario has the key (director.c)
            WATCH[0] += 1; at = (0., -27000. - 40 * WATCH[0], 0.); star(st, at, out, called(0)); POOL.append(f'stage {st.name} 0 0'); POOL.append('here 0 %g %g %g %g %g %g' % (at[0], at[1] + 75, at[2], 0, 307 + 35, 0))
        elif b == 'bhvBowser':
            bowser(st, (0, 307, 0), .62); im = next(iter(level.parts(course, area)))['image']; n = name21('SM64BowserPrize'); lo, hi = np.array((-350., 107., 2850.)), np.array((350., 309., 4150.)); G = block(lo, hi, im)      # (outside the fence, which falls when he is beaten)
            save(n, G, np.concatenate([g['pos'].reshape(-1, 3, 3) for g in G]), [0] * 2 * len(G), [CODE()]); st.part(n); star(st, (0, 420, 3800), out, called(0))
        elif CORE_ and b in ('bhvUnagi', 'bhvTreasureChestsShip', 'bhvTreasureChestsJrb'): pass          # (Mario 64's own)
        elif CORE_ and b == 'bhvCcmTouchedStarSpawn': pass
        elif CORE_ and b in ('bhvBigBully', 'bhvBigBullyWithMinions') and course == 'lll': i = b != 'bhvBigBully'; later_star(st, int(i), (3700, 600 - 40, -5500) if i else (0, 950 - 40, -6800), out, called(int(i)))          # (bully.inc.c)
        elif CORE_ and b == 'bhvKingBobomb': later_star(st, 0, (2000, 4500 - 40, -4500), out, called(0))          # (king_bobomb.inc.c: spawn_default_star)
        elif CORE_ and (b in ('bhvHiddenRedCoinStar', 'bhvBowserCourseRedCoinStar') and len(reds) >= 5 or 'box_star' in o.get('preset', '') or b == 'bhvExclamationBox' and act(o) == 4): later_star(st, act(o), (x, y - 40, z), out, called(act(o)))
        elif b == 'bhvKingBobomb': boss(st, 'BombTail', 'Special1WorldTowerBombTailStage', ARENA[course][0], ARENA[course][1], star(st, (ARENA[course][0][0], ARENA[course][0][1] + 100, ARENA[course][0][2]), out, called(0), 'ShineAddHeight', 'ShineActor'), Lv=oead.S32(1))
        elif b == 'bhvWhompKingBoss':
            q = star(st, (180, 3880 - 100, 340), out, called(0), 'ShineAddHeight', 'ShineActor'); q['Links'] = Hash({'SwitchGetOn': Arr([later])}); king = watched(st, 0, p) if CORE_ else puppet(st, 'whomp', 'king', p, yaw, 2.)
            w = st.put('AllDeadWatcherWithShine', p); lst, k = next((l, i) for l, v in st.lists.items() for i, x in enumerate(v) if x is king[0]); del st.lists[lst][k]; linked(king[0], 'WatchTargetEnemy'); w['Links'] = Hash({'WatchTargetEnemy': Arr([king[0]]), 'ShineActor': Arr([q])})
        elif b in ('bhvHiddenRedCoinStar', 'bhvBowserCourseRedCoinStar') and len(reds) >= 5: red(st, reds, (x, y - 40, z), out, called(act(o)))
        elif CORE_ and b == 'bhvStar':                # only in some of the level's missions, and not when he has it already (then it is Mario 64's see-through one): it waits far below until Mario 64's code has it out (director.c, S->h)
            WATCH[0] += 1; at = (x, -27000. - 40 * WATCH[0], z); star(st, at, out, called(act(o))); POOL.append(f'stage {st.name} 0 0'); POOL.append(f'here {act(o)} %g %g %g %g %g %g' % (x, at[1] + 75, z, x, y - 40 + 75, z))          # (a star stands 75 above where it is put)
        elif b in STAR or 'box_star' in o.get('preset', '') and not (course == 'jrb' and area == 2) or b == 'bhvExclamationBox' and act(o) == 4: star(st, (x, y - 40, z), out, called(act(o)))
        elif b == 'bhvRedCoin' and any('RedCoinStar' in q['beh'] for q in d['objects']): pass
        elif b == 'bhvPiranhaPlant': st.put('PackunFire', p, (0, yaw, 0), IsConnectToCollision=False)
        elif b == 'bhvBulletBill': st.put('KillerLauncher', p, (0, yaw, 0))
        elif b == 'bhvUnagi': eel(st, p, yaw, (2.2, 5, 2.2))
        elif b in ('bhvThwomp', 'bhvThwomp2'): st.path(thing('thwomp_geo', course, 'model'), [(np.array(p, float), (0, yaw, 0), 40, 80), (np.array([x, y + 400., z]), (0, yaw, 0), 50, 18)], 1)
        elif b == 'bhvSmallWhomp': puppet(st, 'whomp', 'whomp', p, yaw)
        elif b in ('bhvBobomb', 'bhvSpindrift'): st.put('KuriboPossessed', (x, y + 20, z), (0, yaw, 0), CapName=None)
        elif b in ('bhvYellowCoin', 'bhvOneCoin'): st.put('Coin', (x, y + 40, z))
        elif b == 'bhvCoinFormation': coins(o, st)
        elif b in ('bhvRedCoin', 'bhvHiddenBlueCoin', 'bhvMovingBlueCoin'): st.put('Coin', (x, y + 40, z), scale=(1.4,) * 3)
        elif b == 'bhvGoomba': st.put('KuriboPossessed', (x, y + 20, z), (0, yaw, 0), CapName=None)
        elif b == 'bhvGoombaTripletSpawner':
            for i in range(3): st.put('KuriboPossessed', (x + 250 * math.sin(i * 2.09), y + 30, z + 250 * math.cos(i * 2.09)), CapName=None)
        elif b in ('bhvRecoveryHeart', 'bhv1Up', 'bhvHidden1up', 'bhv1upSliding'): st.put('LifeUpItem', (x, y + 50, z))
        elif b == 'bhvChainChomp': st.put('Wanwan', (x, y + 100, z), IsUseBackCamera=False, IsUseBackCustumCamera=False)
        elif moves(st, course, o): pass
        elif b == 'bhvPoleGrabbing':          # (the level's mesh shows it; here is what Odyssey's Mario holds on to, as high as the original's)
            if o['param'] >> 16 & 255: st.part(rod((o['param'] >> 16 & 255) * 10), p, (0, 0, 0), (1, 1, 1))
        elif b in SHOW and o['geo']:
            geo = o['geo'] if isinstance(o['geo'], str) else o['geo'][1]; k = (geo, x, y, z)
            if k in seen or not (SM / f'things/{geo}.json').exists(): continue
            seen[k] = 1; s = (4.,) * 3 if geo == 'exclamation_box_geo' else (1, 1, 1)
            for n in thing(geo, course, SHOW[b]): st.part(n, p, o['rot'] if o['from'] == 'script' else (0, yaw, 0), s)
    for q in todo: tag(st, q, later)
    for x in st.lists.get('ObjectList', []) if course == 'bob' else []:                             # pound the switch by the Chain Chomp: his gate opens
        if [round(float(x['Translate'][c])) for c in 'XYZ'] == [1456, 768, 446]:
            sw = st.switch(); x['Links']['SwitchKill'] = Arr([sw]); q = st.put('HipDropSwitch', (640, 768, 2160)); q['Links'] = Hash({'SwitchHipDropOn': Arr([sw])}); print('gate'); break
def tag(st, before, sw):
    for k, v in st.lists.items():
        for x in v[before.get(k, 0):]: x['Links']['SwitchStart' if x['UnitConfigName'] == 'KillerLauncher' else 'SwitchAppear'] = Arr([sw])
def quad(p, u, v, im, uv, alpha=1., glass=False, wrap='clamp'):
    """a flat rectangle from corner p along u and v; its picture's top at the end of v"""
    p, u, v = (np.array(a, float) for a in (p, u, v)); q = [(p, 0, uv[1]), (p + u, uv[0], uv[1]), (p + u + v, uv[0], 0), (p, 0, uv[1]), (p + u + v, uv[0], 0), (p + v, 0, 0)]
    return {'glass': glass, 'image': im, 'wrap': (wrap, wrap), 'pos': np.array([a for a, _, _ in q]), 'nor': np.tile([0., 1., 0.], (6, 1)), 'col': np.tile([255., 255, 255, 255 * alpha], (6, 1)), 'uv': np.array([[b, c] for _, b, c in q], float), 'name': 'flat'}
def block(lo, hi, im, tile=512.):
    """a box in one picture"""
    lo, hi = np.array(lo, float), np.array(hi, float); X, Y, Z = np.diag(hi - lo); G = []
    for p, u, v in ((lo + Y + Z, X, -Z), (lo, X, Z), (lo + Z, X, Y), (lo + X, -X, Y), (lo + X + Z, -Z, Y), (lo, Z, Y)):
        q = quad(p, u, v, im, (np.linalg.norm(u) / tile, np.linalg.norm(v) / tile), wrap='wrap'); n = np.cross(u, v); q['nor'] = np.tile(n / np.linalg.norm(n), (6, 1)); G.append(q)
    return G
def falls(st, course, area):
    """water, lava and sand that run over a shape of their own (movtext.inc.c), as the level's drawing list names them"""
    code = (SRC / 'src/game/moving_texture.c').read_text(); ids = (SRC / 'src/game/moving_texture.h').read_text(); G = []; every = json.loads((SM / f'{course}/area_{level.of(course, area)}_objects.json').read_text())['objects']
    PIC = {'QUICKSAND_SSL': 'levels/ssl/7.rgba16.png', 'PYRAMID_SAND': 'levels/ssl/2.rgba16.png'}; table = {k: re.search(r'struct MovtexObject %s\[\] = \{(.*?)\n\};' % n, code, re.S).group(1) for k, n in (('nocolor', 'gMovtexNonColored'), ('colored', 'gMovtexColored'), ('colored_2', 'gMovtexColored2'))}          # (the same numbers in each)
    for f in sorted((SRC / f'levels/{course}/areas/{area}').glob('**/geo.inc.c')):
        text = f.read_text()
        for x, kind in dict.fromkeys(re.findall(r'GEO_ASM\(\s*(0x\w+),\s*geo_movtex_draw_(nocolor|colored_2|colored)', text)):
            q = int(x, 16)
            for name, pic, tris, begin, dl, al in re.findall(r'\{\s*(MOVTEX_\w+),\s*(\w+),\s*\d+,\s*(\w+),\s*(\w+),\s*\w+,\s*(\w+),\s*0x\w+,\s*0x\w+,\s*0x\w+,\s*(0x\w+)', table[kind]):
                m = re.search(name + r'\s+(\([^\n]*\)|0x\w+)', ids); v = m and re.sub(r'MOVTEX_AREA_\w+', lambda k: re.search(k.group(0) + r'\s+(\([^\n]*\)|0x\w+)', ids).group(1), m.group(1))
                if not v or eval(re.sub(r'(LEVEL|AREA)_\w+', '0', v)) != q: continue
                t = '\n'.join(p.read_text() for w in ('movtext', 'model') for p in sorted((SRC / f'levels/{course}').glob(f'**/{w}.inc.c'))); own_ = re.search(tris + r'\[\] = \{(.*?)\n\};', t, re.S).group(1); P = [tuple(map(int, x.split(','))) for x in re.findall(r'MOV_TEX_(?:ROT_|LIGHT_)?TRIS\(([^)]*)\)', own_)]; spd = re.search(r'MOV_TEX_SPD\(\s*(-?\d+)', own_)
                own = re.search(begin + r'\[\] = \{(.*?)\n\};', t, re.S); e = own and re.search(r'SetEnvColor\(\d+, \d+, \d+, (\d+)\)', own.group(1)); al = int(e.group(1)) if e else int(al, 16)
                b = re.search(dl + r'\[\] = \{(.*?)\n\};', t, re.S).group(1); k = [int(v) for l in re.findall(r'gsSP[12]Triangles?\(([^)]*)\)', b) for i, v in enumerate(l.split(',')) if i % 4 != 3]
                k = [v for i in range(0, len(k), 3) for v in (*k[i:i + 3], *k[i:i + 3][::-1])]; im = picture(SRC / next((p for w, p in PIC.items() if w in pic), f"textures/segment2/segment2.{WET['jrb' if 'JRB' in pic else 'lava' if 'LAVA' in pic else '']}.rgba16.png"))
                if name == 'MOVTEX_LLL_LAVA_FLOOR': im = Image.blend(Image.new('RGBA', im.size, (60, 0, 0, 255)), im, al / 255); al = 255          # (behind it the original has the sky's dark red foot, here there would be Odyssey's sky)
                nor = np.array([P[i][3:6] if len(P[i]) == 8 else (0, 1, 0) for i in k], float); nor /= np.linalg.norm(nor, axis=1)[:, None]; lit = np.ones(len(k)) if kind == 'nocolor' else level.light(nor)
                at = [(0, 0, 0)] if kind != 'colored_2' else [o['pos'] for o in every if o['geo'] and o['geo'] in re.findall(r'GeoLayout (\w+)\[', text)]          # (the pits lie about as things of their own)
                for p in at: G.append({'glass': al < 255, 'image': im, 'wrap': ('wrap', 'wrap'), 'pos': np.array([P[i][:3] for i in k], float) + np.array(p, float), 'nor': np.tile([0., 1., 0.], (len(k), 1)), 'col': np.column_stack([255 * lit] * 3 + [np.full(len(k), float(al))]), 'uv': np.array([P[i][-2:] for i in k], float), 'name': 'falls', 'order': ORDER, 'runs': spd and int(spd.group(1)) and ('s', int(spd.group(1)))})
                print('   runs', name, len(k) // 6, 'x', len(at))
    for i, g in enumerate(G): n = name21(f'SM64Falls{i}{course}{area}'); save(n, [g], clip=40000, shadow=False); st.part(n)
def secrets(st, area):
    """the Toads' stars and the rabbit's: each waits far below until Mario 64's code has it out (director.c, S->h)"""
    for i in {2: (1, 2), 3: (0, 3, 4)}.get(area, ()):
        WATCH[0] += 1; at = (0., -27000. - 40 * WATCH[0], 0.); star(st, at, None, names()['castle_inside'][i]); POOL.append(f'stage {st.name} 0 0'); POOL.append('here %d %g %g %g 0 0 0' % (i, at[0], at[1] + 75, at[2]))
def hundred(st):
    """the star for a hundred coins: it waits far below until Mario 64's code has it out, over his head; he stays in the level (no way out)"""
    WATCH[0] += 1; at = (0., -27000. - 40 * WATCH[0], 0.); star(st, at, None, COINS100); POOL.append(f'stage {st.name} 0 0'); POOL.append('here 6 %g %g %g 0 0 0' % (at[0], at[1] + 75, at[2]))
def paintings(st, course, area):
    """the pictures on the walls, a hair in front of them"""
    here = {1: ('bob', 'ccm', 'wf', 'jrb'), 2: ('wdw', 'thi_tiny', 'ttm', 'ttc', 'sl', 'thi_huge'), 3: ('lll', 'ssl', 'hmc', 'ddd')}.get(area) if course == 'castle_inside' else None
    if (course, area) == ('hmc', 1):                                     # (the silver pool that leads to the metal cap)
        b = (SRC / 'levels/hmc/areas/1/painting.inc.c').read_text(); b = b[b.index('Painting cotmc_painting'):]; x, y, z = [float(v) for v in re.findall(r'(-?[\d.]+)f', re.search(r'Position \*/([^\n]*)', b).group(1))]; s = float(re.search(r'Size \*/\s*([\d.]+)f', b).group(1))
        k = re.search(r'hmc_seg7_texture_07024CE0\[\] = \{\s*#include "([^"]+)\.inc\.c"', ''.join(p.read_text() for p in (SRC / 'levels/hmc').glob('**/*.inc.c'))).group(1)
        n = name21('SM64PoolHmc'); save(n, [quad((x, y + 4, z), (s, 0, 0), (0, 0, -s), picture(SRC / (k + '.png')), (1, 1))], clip=40000); st.part(n)
    if (course, area) == ('ttm', 1):                                     # (a piece of the mountain's wall: behind it the slide)
        b = (SRC / 'levels/ttm/areas/1/painting.inc.c').read_text(); x, y, z = [float(v) for v in re.findall(r'(-?[\d.]+)f', re.search(r'Position \*/([^\n]*)', b).group(1))]; s = float(re.search(r'Size \*/\s*([\d.]+)f', b).group(1))
        F = [SRC / (re.search(k + r'\[\] = \{\s*#include "([^"]+)\.inc\.c"', (SRC / 'levels/ttm/texture.inc.c').read_text()).group(1) + '.png') for k in re.findall(r'(ttm_seg7_texture_\w+)', re.search(r'ttm_seg7_painting_textures_\w+\[\] = \{(.*?)\}', b, re.S).group(1))]
        k, F = together(F); im = Image.new('RGBA', (64 * k, 64 * k)); [im.paste(q, (0, 32 * k * (len(F) - 1 - i))) for i, q in enumerate(F)]
        n = name21('SM64PaintingTtm'); save(n, [quad((x + 4, y, z), (0, 0, -s), (0, s, 0), im, (1, 1))], clip=40000); st.part(n)
    if not here: return
    if CORE_: secrets(st, area)
    if area == 1 and CORE_ and (SM / 'castle_inside/light.json').exists():          # (the light in the hall that shows where to look up, from ten stars until the wing cap is his)
        n = name21('SM64WingLight'); MOVE.add(n); save(n, list(level.parts_of(json.loads((SM / 'castle_inside/light.json').read_text())['materials'])), clip=40000, shadow=False); at = park(st, None); st.path([n], [(at, (0, 0, 0), 0, -1, (1., 1., 1.))], 0, 0.); POOL.append(f'stage {st.name} 0 0'); POOL.append('part light %g %g %g' % at)
    t = (SRC / 'levels/castle_inside/painting.inc.c').read_text(); G = []; tex = (SRC / 'levels/castle_inside/texture.inc.c').read_text()
    for k in here:
        b = re.search(r'struct Painting %s_painting = \{(.*?)\n\};' % k, t, re.S).group(1); num = lambda n: [float(x) for x in re.findall(r'(-?[\d.]+)f', re.search(n + r' \*/([^\n]*)', b).group(1))]
        yaw, pos, size = num('Rotation')[1], np.array(num('Position')), num('Size')[0]; arr = re.search(r'Textures \*/\s+(\w+)', b).group(1)
        names = re.findall(r'(\w*texture_\w+)', re.search(arr + r'\[\] = \{(.*?)\}', t, re.S).group(1)); F = []
        for n in names:
            f = SRC / (re.search(n + r'\[\] = \{\s*#include "([^"]+)\.inc\.c"', tex).group(1) + '.png'); f = f if f.exists() else f.with_name(f.name.replace('.', '_us.', 1)); F.append(f)
        z, F = together(F); im = Image.new('RGBA', (64 * z, 64 * z) if len(names) > 1 else (32 * z, 32 * z)); [im.paste(q, (0, 32 * z * (len(names) - 1 - i))) for i, q in enumerate(F)]
        a = math.radians(yaw); u = np.array([math.cos(a), 0, -math.sin(a)]) * size; f = np.array([math.sin(a), 0, math.cos(a)])
        if k == 'hmc': G.append(quad(pos + np.array([0, 4, 0]), u, (0, 0, -size), im, (1, 1))); continue          # (the silver pool lies on the floor)
        if k == 'ddd' and CORE_:                                         # (it goes back once Bowser's submarine is beaten: a piece of its own)
            n = name21('SM64PaintingDdd'); MOVE.add(n); save(n, [quad(pos * [0, 1, 1] + f * 4, u, (0, size, 0), im, (1, 1), 180 / 255, True)], clip=40000); at = park(st, None); st.path([n], [(at, (0, 0, 0), 0, -1, (1., 1., 1.))], 0, 0.); POOL.append(f'stage {st.name} 0 0'); POOL.append('part ddd %g %g %g' % at); continue
        G.append(quad(pos + f * 4, u, (0, size, 0), im, (1, 1)))
        to = {n_ // 3: [l, a_, i] for n_, l, a_, i in json.loads((SM / course / f'area_{area}_objects.json').read_text())['paint']}.get(int(re.search(r'id \*/\s*(0x\w+)', b).group(1), 16))
        if to and k != 'ddd' and (LEVEL.get(to[0], to[0]), to[1]) in STAGE: canvas(st, pos + f * AWAY + u / 2 + np.array([0, size / 2, 0]), yaw, size, im, to)
    n = name21('SM64PaintingsLobby' if area == 1 else f'SM64Paintings{area}'); save(n, G, clip=40000); st.part(n)
WET = {'': '11C58', 'jrb': '12458', 'lava': '13C58'}
ORDER = int(os.environ.get('ORDER', '-10'))
def wet(course, mist=False):
    """the original's own water rectangles (movtext.inc.c): x and z of the corners, how often the picture repeats, how see-through, which way it turns"""
    out = []
    for f in sorted((SRC / f'levels/{course}').glob('**/movtext.inc.c')):
        for n, b in re.findall(r'Movtex\s+(\w+)\[\]\s*=\s*\{(.*?)\n\};', f.read_text(), re.S):
            if course == 'ddd':          # (two in one list; the second half's stand 8192 further on, and the tunnel's is in both)
                for c in b.split('MOV_TEX_END')[:-1]:
                    q = [(int(x) + 8192 * ('area2' in n), int(z)) for x, z in re.findall(r'MOV_TEX_4_BOX_TRIS\(\s*(-?\d+),\s*(-?\d+)\)', c)]
                    if not mist and not any(q[0] == w[0][0] for w in out): out.append((q, int(re.findall(r'ROT_S\w+\(\s*(\d+)', c)[-1]), 0xA0, False, n, 'TEXTURE_WATER'))
                continue
            q = [(int(x) + 12288 * ('wdw_movtex_area2' in n), int(z)) for x, z in re.findall(r'MOV_TEX_4_BOX_TRIS\(\s*(-?\d+),\s*(-?\d+)\)', b)]
            if len(q) == 4 and ('mist' in n) == mist: out.append((q, int(re.search(r'ROT_SCALE\(\s*(\d+)', b).group(1)), int(re.search(r'ALPHA\(\s*(\w+)', b).group(1), 0), 'COUNTER' in b, n, re.search(r'DEFINE\(\s*(\w+)', b).group(1)))
    return out
def water(st, course, area, boxes, low):
    im = picture(SRC / f"textures/segment2/segment2.{WET.get(course, '11C58')}.rgba16.png"); G = []; runs = {('jrb', 2): (0,), ('castle_inside', 3): (0, 2), ('castle_grounds', 1): (0, 1), ('bbh', 1): (0, 1), ('wdw', 1): (0, 1), ('thi', 1): (2,), ('thi', 2): (2,)}.get((course, area), ()) if CORE_ else (); R = {}; M = []          # (runs: waters that can run out: the ship's once the chests are open, the moat's under the castle)
    for nth, (_, x0, z0, x1, z1, y) in enumerate(boxes):
        if y <= low: continue
        if _ >= 50:                                         # (haze: nothing to swim in)
            for w in wet(course, True) if _ == 50 else [w for w in wet(course, True) if {51: 'large', 52: 'short'}.get(_, '-') in w[4]]:
                c, scale, al, ccw, *_n = w; t = [(scale * math.sin(k), scale * math.cos(k)) for k in (math.pi / 2 * i * (-1 if ccw else 1) for i in range(4))]; k = [0, 1, 2, 0, 2, 3, 2, 1, 0, 3, 2, 0]; h = y + (0 if ccw else -3)
                M.append({'glass': True, 'image': picture(SRC / 'textures/segment2/segment2.13458.ia16.png'), 'wrap': ('wrap', 'wrap'), 'pos': np.array([[c[i][0], h, c[i][1]] for i in k], float), 'nor': np.tile([0., 1., 0.], (12, 1)), 'col': np.tile([255., 255, 0, al], (12, 1)), 'uv': np.array([t[i] for i in k]), 'name': 'mist', 'order': ORDER})
                if course == 'ssl': M[-1]['image'] = im; M[-1]['col'] = np.tile([255., 0, 0, 255 * (1 - (1 - al / 255) ** 1.8)], (12, 1))          # (red, over the quicksand round the Tox Boxes: dark over bright, so thicker as light)
                else: level.thinner(M[-1])
            continue
        x0, x1, z0, z1 = min(x0, x1), max(x0, x1), min(z0, z1), max(z0, z1); st.put('WaterArea', ((x0 + x1) / 2, y, (z0 + z1) / 2), scale=((x1 - x0) / 1000, ((2816 if course == 'wdw' else y) - low + 200) / 1000, (z1 - z0) / 1000), ModelName='AreaCubeTop', IsIceWater=False)
        q = quad((x0, y, z1), (x1 - x0, 0, 0), (0, 0, z0 - z1), im, ((x1 - x0) / 600, (z1 - z0) / 600), .7, True, 'wrap'); (R.setdefault(nth, []) if nth in runs else G).append(q)
        own = [w for w in wet(course) if abs(sum(a for a, _ in w[0]) / 4 - (x0 + x1) / 2) < (x1 - x0) / 3 and abs(sum(b for _, b in w[0]) / 4 - (z0 + z1) / 2) < (z1 - z0) / 3 and ('boat' in w[4]) == ((course, area) == ('jrb', 2))]
        if own:
            c, scale, al, ccw, _, pic = own[0]; q['image'] = picture(SRC / f"textures/segment2/segment2.{WET['jrb' if 'JRB' in pic else 'lava' if 'LAVA' in pic else '']}.rgba16.png"); t = [(scale * math.sin(k), scale * math.cos(k)) for k in (math.pi / 2 * i * (-1 if ccw else 1) for i in range(4))]; k = [0, 1, 2, 0, 2, 3]
            q['pos'] = np.array([[c[i][0], y, c[i][1]] for i in k], float); q['uv'] = np.array([t[i] for i in k]); q['col'][:, 3] = 255 * (1 - (1 - al / 255) ** 2.5) if 'LAVA' in pic or course == 'ssl' else al          # (dark lava over bright rock: mixed as light the rock shone through)
        elif course == 'cotmc' or course == 'ttm' and nth: G.pop(); continue          # (what is seen of it is the stream: falls)
        else: print('   water by hand', course, area, (x0, x1, z0, z1))
        for k in ('pos', 'nor', 'col', 'uv'): q[k] = np.concatenate([q[k], q[k].reshape(2, 3, -1)[:, ::-1].reshape(6, -1)])          # seen from below too
    t_ = ''.join(f.read_text() for f in sorted((SRC / f'levels/{course}').glob(f'areas/{area}/**/movtext.inc.c')) or sorted((SRC / f'levels/{course}').glob('**/movtext.inc.c'))); turn = next((int(v) for v in re.findall(r'MOV_TEX_ROT_SPEED\(\s*(-?\d+)', t_) if int(v)), 0)
    one = lambda G: {k: (np.concatenate([q[k] for q in G]) if isinstance(G[0][k], np.ndarray) else G[0][k]) for k in G[0]} | {'order': ORDER, 'runs': turn and ('turn', turn)}
    for nth, q in R.items():          # (a piece of its own, as high as Mario 64's water stands)
        n = name21(f'SM64Water{nth}{course}{area}'); g = one(q); at = park(st, None); g['pos'] = g['pos'] if course == 'bbh' else g['pos'] - np.array([0, float(boxes[nth][5]), 0]); MOVE.add(n); save(n, [g], clip=40000); st.path([n], [(at, (0, 0, 0), 0, -1, (1., 1., 1.))], 0, 0.); POOL.append(f'stage {st.name} 0 0'); POOL.append((f'room {sum(1 << r - 1 for r in ((10, 11, 12, 24, 27, 30, 31, 32), (10, 24, 27, 30))[nth]):x} ' if course == 'bbh' else f'part sea{6 * nth + 6} ') + '%g %g %g' % at)          # (the haunted cellar's: only drawn in its rooms, geo.inc.c)
    if M: n = name21(f'SM64Mist{course}{area}'); save(n, [one(M)], clip=40000, shadow=False); st.part(n)
    if G: n = name21(f'SM64Water{course}{area}'); save(n, [one(G)], clip=40000); st.part(n)
def node(d, n):
    """where a warp node stands: (pos, yaw)"""
    for o in d['objects']:
        if isinstance(o['param'], int) and 'Warp' in o['beh'] and o['beh'] not in ('bhvDddWarp', 'bhvExitPodiumWarp') and ((o['param'] >> 16) & 255 if o['from'] == 'script' else o['param']) == n: return o['pos'], o['rot'][1], o['beh']
def box(st, unit, lo, hi, **k): lo, hi = np.array(lo, float), np.array(hi, float); c = (lo + hi) / 2; return st.put(unit, (c[0], lo[1], c[2]), scale=tuple((hi - lo) / 1000), ModelName='AreaCubeBase', **k)
# the original's walk through its levels at the end (level_update.c): where Mario stands in each, and which way he looks
CREDITS = [('castle_grounds', 1, (0, 906, -1200), -128), ('bob', 1, (713, 3918, -3889), 117), ('wf', 1, (347, 5376, 326), 46), ('jrb', 1, (3800, -4840, 2727), 22), ('ccm', 2, (-5464, 6656, -6575), 25), ('bbh', 1, (257, 1922, 2580), 60), ('hmc', 1, (-6469, 1616, -6054), 123), ('thi', 3, (508, 1024, 1942), -32), ('lll', 2, (-73, 82, -1467), 124), ('ssl', 1, (-5906, 1024, -2576), 98), ('ddd', 1, (-4884, -4607, -272), 47),
           ('sl', 1, (1925, 3328, 563), -34), ('wdw', 1, (-537, 1850, 1818), 105), ('ttm', 1, (2613, 313, 1074), -33), ('thi', 1, (-2609, 512, 856), 54), ('ttc', 1, (-1304, -71, -967), -72), ('rr', 1, (1565, 1024, -148), 64), ('sa', 1, (-1050, -1330, -1559), 24), ('cotmc', 1, (-254, 415, -6045), -16), ('ddd', 1, None, 0), ('ccm', 1, (3169, -4607, 5240), 31), ('castle_grounds', 1, None, 0)]
def cake(st):
    """the original's last picture, far above the castle: director.c looks at it when all is over"""
    im = Image.open(SRC / 'levels/ending/cake.png').convert('RGBA').resize((512, 512), Image.LANCZOS); T = lambda w, h, z: np.array([[-w, 40000 - h, z], [w, 40000 - h, z], [w, 40000 + h, z], [-w, 40000 - h, z], [w, 40000 + h, z], [-w, 40000 + h, z]], float); uv = np.array([[0, 1], [1, 1], [1, 0], [0, 1], [1, 0], [0, 0]], float); q = lambda im, p: {'glass': False, 'image': im, 'wrap': ('clamp', 'clamp'), 'pos': p, 'nor': np.tile([0., 1., 0.], (6, 1)), 'col': np.full((6, 4), 255.), 'uv': uv, 'name': 'sky'}
    n = name21('SM64TheEnd'); save(n, [q(true(im), T(1600, 1200, 0)), q(Image.new('RGBA', (16, 16), (0, 0, 0, 255)), T(20000, 12000, -20))], clip=0, shadow=False); st.part(n)
def ways(st, course, area, d, col, V):
    here = (course, area)
    def go(lo, hi, to, white=False):          # (white: a painting, the picture goes white as in Mario 64)
        lv, ar, nd = LEVEL.get(to[0], to[0]), to[1], to[2]
        if (lv, ar) not in STAGE: return print('   closed:', course, to)
        a = box(st, 'ChangeStageArea', lo, hi, ChangeStageName=STAGE[lv, ar], ChangeStageId=f'n{nd}', ShineObjId=None, ShineStageName=None, **({'WipeType': 'FadeWhite'} if white else {}))
    for o in d['objects']:
        if o['beh'] == 'bhvExitPodiumWarp': x, y, z = o['pos']; go((x - 101, y - 10, z - 101), (x + 102, y + 150, z + 102), ['ttm', 1, 20]); continue          # (down in the hole on the stand at the slide's end)
        if o['beh'] in ('bhvDoorWarp', 'bhvWarp', 'bhvWarpPipe') and o['from'] in ('special', 'script'):
            n = (o['param'] >> 16) & 255 if o['from'] == 'script' else o['param']; w = d['warps'].get(str(n)); r = 100 if o['beh'] == 'bhvDoorWarp' else max(((o['param'] >> 24) & 255) * 10 if o['from'] == 'script' else 60, 60); x, y, z = o['pos']
            if o['beh'] == 'bhvDoorWarp' and CORE_ and course in ('castle_inside', 'castle_grounds', 'castle_courtyard'):          # (Mario 64's own door: told to be shut, unlocked, opened; once he is through, director.c puts him into a zone far above)
                if w and (LEVEL.get(w[0], w[0]), w[1]) in STAGE: go((16000 + 5000 * n - 2000, 25000, -2000), (16000 + 5000 * n + 2000, 29000, 2000), w); POOL.append(f'stage {st.name} 0 0'); POOL.append(f'door {n}')
                else: print('   closed:', course, w)
                continue
            if o['beh'] == 'bhvWarpPipe': go((x - 87, y - 10, z - 87), (x + 87, y + 50, z + 87), w); continue          # (it is hollow: down in it, as the original's, 50 wide and high and he 37; on its rim he only stands)
            if o['pos'] == [2013, 768, -2014]: go((1760, 750, -2190), (2080, 950, -1950), w); continue            # (the slide's alcove is a little low for this Mario: its mouth is enough)
            if w and (LEVEL.get(w[0], w[0]), w[1]) != here: door = o['beh'] == 'bhvDoorWarp' or o['pos'] == [1963, 819, 1280]; go((x - r, y - (160 if o['pos'] == [6735, 3681, 99] else 10), z - r), (x + r, y + (220 if door else 50), z + r), w)      # (a hole's: only down in it, as low as the original's own 50: at 220 the cabin's chimney took him from the roof)
    if (course, area) == ('castle_inside', 1) and ('totwc', 1) in STAGE: go((16000 + 45000 - 2000, 25000, -2000), (16000 + 45000 + 2000, 29000, 2000), ('totwc', 1, 10))          # (way 9: up into the light)
    for ar, n, lv in ((3, 12, 'ddd'), (2, 13, 'ttc')):          # (core.c says when he is in these two pictures)
        if (course, area) == ('castle_inside', ar) and (lv, 1) in STAGE: go((16000 + 5000 * n - 2000, 25000, -2000), (16000 + 5000 * n + 2000, 29000, 2000), (lv, 1, 10))
    if course == 'castle_courtyard' and ('bbh', 1) in STAGE: go((16000 + 25000 - 2000, 25000, -2000), (16000 + 25000 + 2000, 29000, 2000), ('bbh', 1, 10))          # (way 5: into the ghost's cage)
    if course not in ('castle_grounds', 'castle_inside', 'castle_courtyard'):             # no pipe: the original has none. Ways out far above everything, where director.c puts Mario: "exit course" (the castle's hall), a lost life (out of the painting), and falling out of a cap's course (alive, into the castle's moat)
        for x, to in ((0, ('castle_inside', 1, 31)), (8000, d['warps'].get('241')), (-8000, d['warps'].get('243'))):
            if to: go((x - 2000, 25000, -2000), (x + 2000, 29000, 2000), to)
            elif x > 0: print('   no way out for a lost life', course, area)
    for i, ar, dx, dy, dz in d['instant']:                           # a passage that looks the same on both sides
        v = np.concatenate([V[t['v']] for t in col['triangles'] if t['surface'] == f'SURFACE_INSTANT_WARP_{0x1B + i:X}'] or [np.zeros((0, 3))])
        if course == 'ssl' and len(v): lo, hi = v.min(0), v.max(0); go(lo - (0, 100, 0), hi + (0, 500, 0), [course, ar, f'i{ar}']); st.put('PlayerStartObjNoLink', *(((0, 420, -880), (0, 0, 0)) if area == 2 else ((0, 160, -1560), (0, 180, 0))), ChangeStageId=f'ni{area}')
    paint = {}
    for t in col['triangles']:
        m = re.match(r'SURFACE_PAINTING_WARP_(\w\w)$', t['surface'])
        if m: paint.setdefault((int(m.group(1), 16) - 0xD3) // 3, []).append(V[t['v']])
        elif t['surface'] == 'SURFACE_WOBBLING_WARP': paint.setdefault(14, []).append(V[t['v']])
    P = {n // 3: [l, a, i] for n, l, a, i in d['paint']}
    for k, ts in paint.items():
        v = np.concatenate(ts); lo, hi = v.min(0), v.max(0); lo -= 40 * (hi - lo < 80); hi += 40 * (hi - lo < 80)
        if k in P and k == 14: go(v.min(0) - (0, 200, 0), v.max(0) + (0, 60, 0), P[k]); continue          # (the silver pool: into it from above)
        if k in P: hi[1] = lo[1] + 1000; ax = 0 if hi[2] - lo[2] > hi[0] - lo[0] else 2; lo[ax] -= 60; hi[ax] += 60; lo[1] += 90 * (course == 'castle_inside'); hi[1] = under(st.tri, lo, hi); go(lo, hi, P[k], course == 'castle_inside')       # (from the picture's lower edge up, reaching a little out of the wall)
    walk = [i for i, c in enumerate(CREDITS) if c[:2] == here and i + 1 < len(CREDITS)]          # (director.c puts him into these while the names go by)
    for j, i in enumerate([-1] if course == 'bowser_3' else walk): go((-22000 - 8000 * j, 25000, -2000), (-18000 - 8000 * j, 29000, 2000), (*CREDITS[i + 1][:2], 'c'))
    if walk: p, w = CREDITS[walk[0]][2:]; st.put('PlayerStartObjNoLink', (p[0], p[1] + 5, p[2]), (0, w * 360 / 256, 0), ChangeStageId='nc')
    ids = set()
    for lv in {c for c, _ in STAGE}:                                 # every way in: the nodes others lead to
        for f in SM.glob(f'{lv}/area_*_objects.json'):
            e = json.loads(f.read_text())
            for w in [*e['warps'].values(), *([l, a, i] for _, l, a, i in e['paint'])]:
                if (LEVEL.get(w[0], w[0]), w[1]) == here: ids.add(w[2])
    if here == ('castle_inside', 1): ids.add(31)                     # (exit course)
    for n in sorted(ids):
        q = node(d, n)
        if not q: print('   no place for node', course, area, n); continue
        (x, y, z), yaw, b = q
        if b == 'bhvDoorWarp': yaw += 0; dx, dz = spin(yaw, 0, 1); f = 260 * inward(d, (x, y, z), (dx, dz), V, col); x, z = x + dx * f, z + dz * f; yaw = yaw if f > 0 else yaw + 180; y += 5
        else:
            if 'Launch' in b: y += 250
            if 'Painting' in b or 'Launch' in b: yaw += 180                      # (thrown back out into the room)
            zones = [([float(o['Translate'][k]) for k in 'XYZ'], [float(o['Scale'][k]) * 1000 for k in 'XYZ']) for o in st.lists.get('AreaList', []) if o['UnitConfigName'] == 'ChangeStageArea'] + {('castle_inside', 2): [((-205, 2600, 7480), (410, 900, 440))], ('castle_inside', 3): [((3640, -1090, 1996), (460, 900, 820)), ((5710, -1090, 1996), (460, 900, 820))]}.get(here, [])          # (and not in the two pictures core.c looks after)
            def free(px, pz, py): return not any(abs(px - t[0]) < c[0] / 2 + 110 and abs(pz - t[2]) < c[2] / 2 + 110 and t[1] - 200 < py < t[1] + c[1] + (1000 if 'Launch' in b else 50) for t, c in zones)          # (not over the hole he is thrown out of, he would fall in again)
            spots = [(r, t) for t in (0, 180, 90, 270, 45, 135, 225, 315) for r in (0, 150, 300, 450, 600, 750, 900, 1050, 1200, 1400, 1600)]; spots.sort(key=lambda k: (k[0] > 900, k[0] > 0, k[1] % 90 > 0, k[1], k[0]))
            for r, t in spots:
                dx, dz = spin(yaw + t, 0, r); g = ground(V, col, x + dx, z + dz, y)
                if floor_near(V, col, x + dx, z + dz, y) and free(x + dx, z + dz, g): x, z, y = x + dx, z + dz, g if 'Airborne' not in b and 'Swimming' not in b or here[0] == 'castle_inside' else y; break
            else: print('   no free place', course, area, n)
        if 'Painting' in b: yaw += 180          # (Odyssey's camera begins behind him, and that was inside the wall. So it looks from the room at the painting, as the original films it, and director.c turns him around)
        st.put('PlayerStartObjNoLink', (x, y + 5, z), (0, yaw, 0), ChangeStageId=f'n{n}')
def under(T, lo, hi):
    """a way in ends below the next floor over it: who walks above the picture stays out (the path over the slide's picture in Tall, Tall Mountain)"""
    top = hi[1]
    for x in np.linspace(lo[0], hi[0], 12):
        for z in np.linspace(lo[2], hi[2], 12):
            n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); p, q, r = T[:, 0], T[:, 1], T[:, 2]; c = lambda u, v: (v[:, 0] - u[:, 0]) * (z - u[:, 2]) - (v[:, 2] - u[:, 2]) * (x - u[:, 0]); e = np.stack([c(p, q), c(q, r), c(r, p)])
            i = (e <= 0).all(0) | (e >= 0).all(0); i &= n[:, 1] > 1; h = p[i, 1] - (n[i, 0] * (x - p[i, 0]) + n[i, 2] * (z - p[i, 2])) / n[i, 1]; h = h[h > lo[1] + 200]
            if len(h): top = min(top, h.min() - 60)
    if top < hi[1]: print('   a way in ends at', round(top), 'instead of', round(hi[1]))
    return top
def ground(V, col, x, z, y):
    best = None
    for t in col['triangles']:
        if surface(t['surface']) is None: continue
        a, b, c = V[t['v']]; n = np.cross(b - a, c - a)
        if n[1] <= 0.01 * np.linalg.norm(n): continue
        h = a[1] - (n[0] * (x - a[0]) + n[2] * (z - a[2])) / n[1]
        if h <= y + 80 and (best is None or h > best) and limits.floor_at(V[t['v']][None], x, z, np.inf): best = h
    return y if best is None else best
def inward(d, p, v, V, col):
    """which side of a door is this area's: the one with floor"""
    s = [sum(bool(floor_near(V, col, p[0] + k * r * v[0], p[2] + k * r * v[1], p[1])) and abs(ground(V, col, p[0] + k * r * v[0], p[2] + k * r * v[1], p[1]) - p[1]) < 150 for r in range(150, 2100, 150)) for k in (1, -1)]; return 1 if s[0] >= s[1] else -1
def floor_near(V, col, x, z, y): T = V[[t['v'] for t in col['triangles'] if surface(t['surface']) is not None]]; n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); T = T[n[:, 1] > 1]; return limits.floor_at(T, x, z, y + 80)
def build(course, area):
    smomodel.WIDE[0] = float(os.environ.get('WIDE', '0')); PARKED[0] = 0; name = HERE[0] = STAGE[course, area]; st = Stage(name); d = json.loads((SM / f'{course}/area_{level.of(course, area)}_objects.json').read_text()); col = json.loads((SM / f'{course}/area_{level.of(course, area)}_collision.json').read_text()); col['vertices'] = level.roomier(course, area, col['vertices'])
    if (course, area) == ('castle_inside', 3):          # (the floor under the moving picture is an object's in the original, bhvDddWarp: without it an unseen wall stood before the picture and before the hole to Bowser in the Fire Sea)
        for x0, x1 in ((3456, 3866), (5530, 5939)): i = len(col['vertices']); col['vertices'] += [[x0, -1074, 1587], [x1, -1074, 1587], [x1, -1074, 2406], [x0, -1074, 2406]]; col['triangles'] += [dict(col['triangles'][0], v=[i, i + 2, i + 1], surface='SURFACE_DEFAULT'), dict(col['triangles'][0], v=[i, i + 3, i + 2], surface='SURFACE_DEFAULT')]
    V = np.array(col['vertices'], float)
    tri, at, kinds = coll(col['triangles'], course, V, (course, area) in level.SLIDES); edge = limits.walls(V[[t['v'] for t in col['triangles'] if t['surface'] != 'SURFACE_CAMERA_BOUNDARY']]); tri = np.concatenate([tri, edge]); at = at_ = at + [0] * len(edge)
    mats = json.loads((SM / f'{course}/area_{level.of(course, area)}_model.json').read_text()); R_ = sorted({m.get('rooms', 0) for m in mats} - {0})
    for r in R_:          # (rooms only seen from some others: pieces director.c puts there while Mario is in one of those)
        for j, g in enumerate(groups(list(level.parts_of([m for m in mats if m.get('rooms') == r])))):
            n = name21(f'SM64R{code((course, area, r))}{j}{course}'); MOVE.add(n); save(n, g, clip=40000, shadow=course == 'wdw'); at = park(st, n); POOL.append(f'stage {st.name} 0 0'); POOL.append(f'room {r:x} ' + '%g %g %g' % at)
    if R_ and all(m.get('rooms') for m in mats): save(name21(f'SM64{course}{area}')[:18] + '000', [{'glass': False, 'image': Image.new('RGBA', (4, 4), (0, 0, 0, 255)), 'wrap': ('clamp', 'clamp'), 'pos': np.array([[0, 0, 0], [.01, 0, 0], [0, 0, .01]], float), 'nor': np.tile([0., 1., 0.], (3, 1)), 'col': np.full((3, 4), 255.), 'uv': np.zeros((3, 2)), 'name': 'none'}], tri, at_, kinds, 40000); st.part(name21(f'SM64{course}{area}')[:18] + '000')
    for i, g in enumerate(groups(list(level.parts_of([m for m in mats if not m.get('rooms')])))): n = name21(f'SM64{course}{area}') [:18] + f'{i:03d}'; save(n, g, tri if i == 0 else None, at_, kinds, 40000); st.part(n)
    if course == 'wdw':          # (the original's town has a black sky: a box around it, only there while he is in it)
        n = name21('SM64DarkTown'); MOVE.add(n); T = np.concatenate([np.array(m['corners'], float)[:, :3] for m in mats if m.get('rooms') == 2]); save(n, block(T.max(0) + 1500, T.min(0) - 1500, Image.new('RGBA', (16, 16), (0, 0, 0, 255))), clip=60000, shadow=False); at = park(st, n); POOL.append(f'stage {st.name} 0 0'); POOL.append('room 2 %g %g %g' % at)
    if os.environ.get('CHART2'):
        G = []
        for row in range(2):
            for i in range(16):
                x0, x1, y0, y1 = -2600 + i * 200, -2400 + i * 200, 10 + row * 150, 155 + row * 150; e = np.array([[x0, y0, 0], [x1, y0, 0], [x1, y1, 0], [x0, y0, 0], [x1, y1, 0], [x0, y1, 0]], float); v = i * 17
                G.append({'glass': False, 'image': Image.new('RGBA', (16, 16), (255, 255, 255, 255) if row == 0 else (v, v, v, 255)), 'wrap': ('clamp', 'clamp'), 'pos': e, 'nor': np.tile([0., 1., 0.], (6, 1)), 'col': np.array([[v, v, v, 255.] if row == 0 else [255.] * 4] * 6), 'uv': np.zeros((6, 2)), 'name': 'chart'})
        for j, g in enumerate(groups(G)): n = name21(f'SM64Chart{j}'); save(n, g, clip=60000); st.part(n)
    if name in DARK and (course, area) not in SKY:   # indoors: black all around, seen from inside
        n = name21('SM64Dark' + course + str(area)); save(n, block(V.max(0) + 2500, V.min(0) - 2500, Image.new('RGBA', (16, 16), (198, 255, 255, 255) if course == 'ttc' else (0, 0, 0, 255))), clip=60000); st.part(n)
    F = V[[t['v'] for t in col['triangles'] if surface(t['surface']) is not None and t['surface'] != 'SURFACE_DEATH_PLANE']]; nn = np.cross(F[:, 1] - F[:, 0], F[:, 2] - F[:, 0]); st.tri = F[nn[:, 1] > .3 * np.linalg.norm(nn, axis=1)]
    objects(st, course, area, d); CORE_ and (course, area) in HUNDRED and hundred(st); CORE_ and pool(st, course, area); course == 'castle_grounds' and cake(st); ways(st, course, area, d, col, V)
    low = V[:, 1].min(); dead = {}
    for t in col['triangles']:
        if t['surface'] == 'SURFACE_DEATH_PLANE': dead.setdefault(V[t['v']][:, 1].max(), []).append(V[t['v']])
    if CORE_ and not course.startswith('castle'):          # Mario 64's own rule has him (a life lost, out of the painting) some way above its floor of no return, but waits 20 steps: Odyssey's Mario falls so fast that Odyssey's rule, which only starts the level anew, came first. So that one lies far below, for the worst case only
        st.put('DeathArea', (0, min([low, *dead]) - 6000, 0), scale=(60, 3, 60), ModelName='AreaCubeTop'); dead = {0: True}
    for y, T in [] if CORE_ and not course.startswith('castle') else dead.items():                        # (a floor under everything reaches far; one in a hole only as far as the hole, and thin: there may be rooms below it, as in the cave of the maze)
        T = np.concatenate(T); (x0, _, z0), (x1, _, z1) = T.min(0), T.max(0); wide = min(x1 - x0, z1 - z0) > 14000 or len(dead) == 1 and y <= low + 1 and min(x1 - x0, z1 - z0) > 4000
        st.put('DeathArea', (0, y + 60, 0) if wide else ((x0 + x1) / 2, y + 60, (z0 + z1) / 2), scale=(60, 3, 60) if wide else ((x1 - x0) / 1000, .3, (z1 - z0) / 1000), ModelName='AreaCubeTop'); dead[y] = wide
    if not any(dead.values()): st.put('DeathArea', (0, low - 2500, 0), scale=(60, 3, 60), ModelName='AreaCubeTop')
    water(st, course, area, col['water'], low); falls(st, course, area); paintings(st, course, area)
    m = d['mario'] or {'pos': next(iter([node(d, 10)[0]]), (0, 0, 0)) if node(d, 10) else (0, 0, 0), 'yaw': 0}; x, y, z = m['pos']; write(st, (x, ground(V, col, x, z, y + 10) if course != 'jrb' else y, z), m['yaw'])
    print(name, {k: len(v) for k, v in st.lists.items()}, flush=True)
def cameras(st, yaw):
    """the camera behind Mario where he comes in, and turned to a star that appears"""
    def T(cls, id, **p): return Hash({'Class': Hash({'Name': cls}), 'Id': Hash(id), 'Param': Hash(p)})
    def start(id, yaw): return T('スタート', id, AngleH=F32(float((yaw + 360) % 360 - 180)), AngleV=F32(18.), Distance=F32(1400.), LookAtOffset=vec(0, 150, 0))
    C = []
    for l in st.lists.values():
        for o in l:
            if o['UnitConfigName'] == 'PlayerStartObjNoLink':
                C.append(start({'ObjId': str(o['Id'])}, float(o['Rotate']['Y'])))
                if 'IsValidEntranceCamera' in o: o['IsValidEntranceCamera'] = True
    for id, p in st.view: C.append(T('完全固定', {'ObjId': id}, AngleH=F32(0.), AngleV=F32(18.), Distance=F32(1700.), LookAtPos=vec(*p), IsInvalidChangeSubjective=True))
    return By.to_binary(Hash({'DefaultTickets': Arr([T('制限付きフォロー', {'Suffix': 'Default'}, DistanceCurveName='中距離')]), 'StartTickets': Arr([start({'Suffix': 'Start'}, yaw)]), 'Tickets': Arr(C + st.tickets)}), False, 3)
def write(st, pos, yaw):
    st.lists.get('ObjectList', []).sort(key=lambda o: not str(o.get('ModelName') or o['UnitConfigName']).startswith(('SM64Falls', 'SM64Water')))          # (Odyssey draws see-through things in the order of this list: running lava and water first, or they cover bubbles and the fences before them)
    out = OUT / 'StageData'; out.mkdir(parents=True, exist_ok=True); w = oead.SarcWriter.from_sarc(szs(ROM / f'StageData/{BASE}Map.szs')); by = By.from_binary(w.files[f'{BASE}Map.byml']); del w.files[f'{BASE}Map.byml']
    look = LOOK.get(st.name, 'PeachWorldHomeStage'); sky = By.from_binary(szs(ROM / f'StageData/{look}Map.szs').get_file(f'{look}Map.byml').data)[0]; st.lists['SkyList'] = [st.placed(o) for o in (sky['SkyList'] if 'SkyList' in sky else []) if not str(o['UnitConfigName']).startswith('Distant') or 'Sun' in str(o['UnitConfigName']) or 'Capture' in str(o['UnitConfigName']) or st.name in HILLS and 'PeachCastleMountain' in str(o['UnitConfigName'])]
    for o in st.lists['SkyList']:
        if 'PeachCastleMountain' in str(o['UnitConfigName']): o['Translate'] = vec(*st.hills)
    if st.name in DARK: st.lists['SkyList'] = []              # indoors: nothing outside
    for s in by:
        for k in list(s.keys()):
            if isinstance(s[k], Arr) and k != 'PlayerList': s[k] = Arr([])
        for k, v in st.lists.items(): s[k] = Arr(v)
        for o in s['PlayerList']: o['Translate'] = vec(pos[0], pos[1] + 5, pos[2]); o['Rotate'] = vec(0, yaw, 0); o['PlacementFileName'] = st.name
    look = LIGHT.get(st.name) or LOOK.get(st.name, 'PeachWorldHomeStage')
    for part in ('Design', 'Sound'):
        FROM = look if part == 'Design' else BASE; d = oead.SarcWriter.from_sarc(szs(ROM / f'StageData/{FROM}{part}.szs'))
        for n in list(d.files):
            if FROM in n: k = bytes(d.files[n]); del d.files[n]; d.files[n.replace(FROM, st.name)] = k
        if part == 'Design':                                             # the sky and air of that place, not its lamps and mirror zones
            n = f'{st.name}Design.byml'; e = By.from_binary(d.files[n])
            for q in (e or []):
                for k in q.keys():
                    if isinstance(q[k], Arr): q[k] = Arr([o for o in q[k] if o['UnitConfigName'] in (('MapSnapShotArea',) if st.name in CLEAR else ('MapSnapShotArea', 'OccludedEffectRequester'))])
            e and d.files.__setitem__(n, By.to_binary(e, False, 3))
            if st.name in MURK:
                n = 'GraphicsArea.byml'; e = By.from_binary(d.files[n])
                for q in e['GraphicsAreaParamArray']:
                    if q['PresetName']: q['PresetName'] = MURK[st.name][0]
                d.files[n] = By.to_binary(e, False, 3)
            if st.name in CAVE:
                n = 'GraphicsArea.byml'; e = By.from_binary(d.files[n])
                for q in e['GraphicsAreaParamArray']:
                    if q['PresetName']: q['PresetName'] = CAVE[st.name][0]
                d.files[n] = By.to_binary(e, False, 3)
            if st.name in CLEAR:
                n = 'GraphicsArea.byml'; e = By.from_binary(d.files[n])
                for q in e['GraphicsAreaParamArray']:
                    if q['PresetName'] and st.name in SKYOF: NEWSKY.setdefault(SKYOF[st.name][1], (str(q['PresetName']), SKYOF[st.name][0])); q['PresetName'] = SKYOF[st.name][1]
                    elif q['PresetName']: q['PresetName'] = AIR.setdefault(str(q['PresetName']), SLOT.get(str(q['PresetName']), str(q['PresetName'])))
                d.files[n] = By.to_binary(e, False, 3)
        (out / f'{st.name}{part}.szs').write_bytes(oead.yaz0.compress(d.write()[1]))
    q = oead.SarcWriter.from_sarc(szs(ROM / f'ObjectData/CubeMap{look}.szs'))                  # the light from around
    for n in list(q.files):
        if look in n: k = bytes(q.files[n]); del q.files[n]; q.files[n.replace(look, st.name)] = k
    (OUT / f'ObjectData/CubeMap{st.name}.szs').write_bytes(oead.yaz0.compress(q.write()[1]))
    i = szs(ROM / f'StageData/{st.name}Map.szs').get_file('ScenarioInfo.byml') if st.name.endswith('HomeStage') else None
    if i: w.files['ScenarioInfo.byml'] = bytes(i.data)
    w.files['CameraParam.byml'] = cameras(st, yaw)
    w.files[f'{st.name}Map.byml'] = By.to_binary(by, False, 3); (out / f'{st.name}Map.szs').write_bytes(oead.yaz0.compress(w.write()[1]))
CLEAR = {'SM64RrStage', 'SM64SaStage', 'SM64WmotrStage', 'SM64ThiStage', 'SM64ThiTinyStage', 'SM64TtmStage', 'SM64SlStage', 'SM64BbhStage', 'PeachWorldHomeStage', 'SM64CourtyardStage', 'SM64TotwcStage', 'SM64BobStage', 'SM64WfStage', 'SM64CcmStage', 'SM64LllStage', 'SM64SslStage'}; AIR = {}; NEWSKY = {}; SLOT = {'雪曇り空(サーキット)': 'ピーチワールド(屋外コンプリート用)'}                # outdoors in Mario 64 the air is clear
MURK = {'SM64JrbStage': ('海青空Rsv', (5, 80, 75))}                    # the original's fog (it grows from about 900 away); the look is only used by the place we borrow it from
CAVE = {'SM64HmcStage': ('ピーチワールド(ピーチ城広間)', 2105, .5), 'SM64CotmcStage': ('ピーチワールド(小部屋ボス入口)', 3617, .35), 'SM64LllVolcanoStage': ('ピーチ城コスチューム部屋', 1485, .5), 'SM64SslPyramidStage': ('ピーチEX福笑い', 2350, .4)}          # the original's black fog in its caves: the free look it goes in, where it starts, how fast it grows
def airs():
    """the looks used, without haze, in the places of the looks of the castle kingdom, which is ours now (the game has no room for more)"""
    w = oead.SarcWriter.from_sarc(szs(ROM / 'SystemData/GraphicsPreset.szs')); old = {n: bytes(k) for n, k in w.files.items()}
    for n in sorted(CLEAR):                                              # of every level, also when only some are built, or the others would get their haze back
        look = LIGHT.get(n) or LOOK.get(n, 'PeachWorldHomeStage')
        for q in By.from_binary(szs(ROM / f'StageData/{look}Design.szs').get_file('GraphicsArea.byml').data)['GraphicsAreaParamArray']:
            a = str(q['PresetName'])
            if a and n in SKYOF: NEWSKY.setdefault(SKYOF[n][1], (a, SKYOF[n][0]))
            elif a: AIR.setdefault(a, SLOT.get(a, a))
    for a, to, sky in [(a, to, None) for a, to in AIR.items()] + [(a, to, sky) for to, (a, sky) in NEWSKY.items()]:
        for e in ('byml', 'baglpreset', 'baglcc', 'baglshpp', 'baglssao'):
            if f'{a}.{e}' not in old: continue
            k = old[f'{a}.{e}']
            if e == 'byml':
                b = By.from_binary(k); b['Name']['Name'] = to
                if sky: b['Sky']['Name'] = sky
                for q in ('Fog', 'YFog'): b[q]['IsEnable'] = False; b[q]['IsApplySky'] = False
                b['Vignetting']['IsColorEnable'] = False; b['GodRay']['IsEnable'] = False; k = By.to_binary(b, False, 3)
            if e == 'baglpreset':
                b = oead.aamp.ParameterIO.from_binary(k); b.objects['Bloom'].params['enable'] = oead.aamp.Parameter(False); k = bytes(b.to_binary())
            w.files[f'{to}.{e}'] = k
    for n, (to, start, slope) in CAVE.items():
        for e in ('byml', 'baglpreset', 'baglcc', 'baglshpp', 'baglssao'):
            k = old.get(f'ピーチ(64中庭).{e}')
            if k and e == 'byml': b = By.from_binary(k); b['Name']['Name'] = to; q = b['Fog']; q['IsEnable'] = q['IsDeferredFog'] = True; q['Start'] = F32(float(start)); q['Slope'] = F32(slope); q['Max'] = F32(1.); q['Color'] = Hash({'R': F32(0.), 'G': F32(0.), 'B': F32(0.), 'A': F32(1.)}); k = By.to_binary(b, False, 3)
            if k: w.files[f'{to}.{e}'] = k
            elif f'{to}.{e}' in w.files: del w.files[f'{to}.{e}']
    for a, c in MURK.values():          # (deferred: else the fog of what stands behind a wall is seen on the wall)
        b = By.from_binary(old[f'{a}.byml']); q = b['Fog']; q['IsEnable'] = True; q['IsDeferredFog'] = True; q['Start'] = F32(900.); q['Slope'] = F32(.22); q['Max'] = F32(.72); q['Color'] = Hash({k: F32((v / 255) ** 2.2 * 22) for k, v in zip('RGB', c)} | {'A': F32(1.)}); b['GodRay']['IsEnable'] = False; w.files[f'{a}.byml'] = By.to_binary(b, False, 3)
    n = '帽子の里(塔内部).byml'; b = By.from_binary(w.files[n]); b['Fog']['IsDeferredFog'] = b['YFog']['IsDeferredFog'] = True; w.files[n] = By.to_binary(b, False, 3)          # (the sunken ship)
    (OUT / 'SystemData/GraphicsPreset.szs').write_bytes(oead.yaz0.compress(w.write()[1]))
def worlds():
    (OUT / 'SystemData').mkdir(parents=True, exist_ok=True); w = oead.SarcWriter.from_sarc(szs(ROM / 'SystemData/WorldList.szs'))
    for f in ('WorldList.byml', 'WorldListFromDb.byml'):
        b = By.from_binary(w.files[f])
        for x in b:
            if 'StageList' in x and x['Name'] == 'PeachWorldHomeStage':
                for n in STAGE.values():
                    if n != 'PeachWorldHomeStage': x['StageList'].append(Hash({'category': 'SmallStage', 'name': n}))
        w.files[f] = By.to_binary(b, False, 3)
    b = By.from_binary(w.files['WorldResource.byml'])                  # the kingdom's own castle isn't loaded: none of it is used
    for x in b:
        if x['WorldName'] == 'Peach':
            for k in x.keys():
                if isinstance(x[k], Arr): x[k] = Arr([e for e in x[k] if not re.match(r'(ObjectData/(PeachWorld(?!CostumeRoom)|SkyPeachCastleSunset|GrowFlower|GrowPlant|KinopioBrigade|WorldWarpHole)|StageData/)', str(e['Name']))]); print(x['WorldName'], k, len(x[k]))
            keep = {str(e['Name']) for e in x['Scenario1']}; x['WorldResource'] = Arr([e for e in x['WorldResource'] if str(e['Name']) in keep])      # (it lists every place of the kingdom)
    w.files['WorldResource.byml'] = By.to_binary(b, False, 3)
    (OUT / 'SystemData/WorldList.szs').write_bytes(oead.yaz0.compress(w.write()[1]))
if __name__ == '__main__':
    want = sys.argv[1:]; no = set(want) - {f'{c}{a}' for c, a in STAGE}
    if no: raise SystemExit(f'no such level: {no}; there are {[c + str(a) for c, a in STAGE]}')
    worlds()
    for c, a in STAGE:
        if not want or f'{c}{a}' in want: build(c, a)
    direct()
    if not want: slots(); words(); project(); import title; title.make(OUT)
    airs()
