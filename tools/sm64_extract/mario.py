"""mario.py: every piece of Mario 64's own Mario (all faces, hands, caps) as models -> pieces/mario.json, a part of every level's pool"""
import json, sys, re
import numpy as np
import model; from things import Things, ROOT, actor_textures
OUT = ROOT / 'external/extracted/sm64/pieces'; tx = {**model.textures(), **actor_textures()}; c = Things('bob'); D = {}
names = sorted(set(re.findall(r'"(marios?_[A-Za-z0-9_]*)"', (ROOT / 'external/core/names.h').read_text())) | set(re.findall(r'\b(marios?_[A-Za-z0-9_]*)\b', (ROOT / 'external/core/names.h').read_text())))
geo = (model.SRC if hasattr(model, 'SRC') else ROOT / 'external/core/r96') / 'actors/mario/geo.inc.c'; g = geo.read_text(); names = sorted(set(re.findall(r'GEO_(?:ANIMATED_PART|DISPLAY_LIST)\(\s*LAYER_\w+,(?:[^,()]+,){0,3}\s*(\w+)\)', g)) - {'NULL'}); names = [n for n in names if not re.search('low_poly|medium_poly|metal|transparent', n) and (not n.endswith('_shared_dl') or re.search('forearm|leg', n))]
LIT = {'forearm': 'mario_red_lights_group', 'leg': 'mario_blue_lights_group'}            # (these take the colour of the piece before them)
for n in list(c.dl):
    if 'pants_overalls_shared_dl' in n: c.dl[n] = [('gsSPLight', ['&mario_blue_lights_group.l', '1']), ('gsSPLight', ['&mario_blue_lights_group.a', '2'])] + c.dl[n]          # (inside the torso: blue from the piece before it)
for n in names:
    for k, l in LIT.items():
        if k + '_shared_dl' in n: c.dl[n] = [('gsSPLight', [f'&{l}.l', '1']), ('gsSPLight', [f'&{l}.a', '2'])] + c.dl[n]
print(len(names))
for n in names:
    out = {}; c.draw(n, 'LAYER_OPAQUE', np.eye(4), out); m = [{'layer': l, 'texture': t, 'file': tx.get(t) if t else None, 'wrap': cm, 'over': fade == 'over', 'corners': q['corners']} for (l, t, cm, fade), q in out.items() if q['corners']]
    if not m: print('empty', n); continue
    D[n] = {'n': 1, 'who': ['bhvMario'], 'materials': m}
(OUT / 'mario.json').write_text(json.dumps(D)); print(len(D), 'pieces'); print(*D)
print({(q['texture'], q['file'] is None) for p in D.values() for q in p['materials']})
