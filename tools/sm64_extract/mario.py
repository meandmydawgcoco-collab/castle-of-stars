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
for n in names:
    l = 'red' if 'cap_on_eyes' in n or 'hand_cap' in n else 'blue' if n == 'mario_torso' else ''
    if l: c.dl[n] = [('gsSPLight', [f'&mario_{l}_lights_group.l', '1']), ('gsSPLight', [f'&mario_{l}_lights_group.a', '2'])] + c.dl[n]          # (behind the M and the buttons: the colour of the piece drawn just before, shirt or trousers; on their own they came out white)
print(len(names))
for n in names:
    out = {}; c.draw(n, 'LAYER_ALPHA' if 'wings' in n else 'LAYER_OPAQUE', np.eye(4), out); m = [{'layer': l, 'texture': t, 'file': tx.get(t) if t else None, 'wrap': cm, 'over': fade == 'over', 'corners': q['corners']} for (l, t, cm, fade), q in out.items() if q['corners']]
    if not m: print('empty', n); continue
    D[n] = {'n': 2 if n == 'mario_cap_wings' else 1, 'who': ['bhvMario'], 'materials': m}
# the metal set: the same shapes under the metal picture, which in the original the first of them switches on for all that follow
i = g.index('mario_metal_geo_face_and_wings[]'); high = g[i:g.index('mario_metal_geo_medium_poly_left_hand[]')]; on = [x for x in c.dl['mario_metal_butt'] if x[0] != 'gsSPDisplayList' and x[0] != 'gsSPEndDisplayList']
for n in sorted(set(re.findall(r'GEO_(?:ANIMATED_PART|DISPLAY_LIST)\(\s*LAYER_\w+,(?:[^,()]+,){0,3}\s*(\w+)\)', high)) - {'NULL'}):
    body = c.dl[n] if n not in ('mario_metal_butt', 'mario_metal_left_thigh') else [x for x in c.dl[n] if x[0] == 'gsSPDisplayList']; body = [x for x in body if x[0] != 'gsSPLight']; c.dl[n + '_mtl'] = on + body if 'wings' not in n else c.dl[n]
    out = {}; c.draw(n + '_mtl', 'LAYER_ALPHA' if 'wings' in n else 'LAYER_OPAQUE', np.eye(4), out); m = [{'layer': l, 'texture': t, 'file': tx.get(t) if t else None, 'wrap': cm, 'over': False, 'corners': q['corners']} for (l, t, cm, fade), q in out.items() if q['corners']]
    if m: D[n + '_mtl'] = {'n': 2 if 'wings' in n else 1, 'who': ['bhvMario'], 'materials': m}
    else: print('empty', n)
(OUT / 'mario.json').write_text(json.dumps(D)); print(len(D), 'pieces'); print(*D)
print({(q['texture'], q['file'] is None) for p in D.values() for q in p['materials']})
