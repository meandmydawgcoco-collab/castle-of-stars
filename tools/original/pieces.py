"""pieces.py <source copy>: every display list a character's layout draws -> pieces.h"""
import re, sys
from pathlib import Path
R = Path(sys.argv[1]); N = set(); D = set()
for f in [*R.glob('actors/**/*.inc.c'), *R.glob('levels/**/*.inc.c')]:
    t = f.read_text(errors='replace')
    if 'geo.inc' in f.name or '/geo' in str(f).replace('\\', '/') or 'GEO_' in t: N |= set(re.findall(r'\b([a-z]\w*)\)?,?\s*(?:/\*.*?\*/)?\s*\)?,?$', '\n'.join(re.findall(r'GEO_(?:DISPLAY_LIST|ANIMATED_PART|TRANSLATE_NODE_WITH_DL|ROTATION_NODE_WITH_DL|TRANSLATE_ROTATE_WITH_DL|SCALE_WITH_DL|BILLBOARD_WITH_PARAMS_AND_DL)\(.*?\)', t)), re.M))
    D |= set(re.findall(r'^(?:const )?Gfx (\w+)\[\]', t, re.M))
N |= set(re.findall(r'LOAD_MODEL_FROM_DL\(\s*\w+,\s*(\w+)', ''.join(f.read_text(errors='replace') for f in R.glob('levels/**/script*.c'))))          # (models that are one drawing list, without a layout: the whirlpool)
K = set()
for f in [*R.glob('actors/**/collision.inc.c'), *R.glob('levels/**/*collision*.inc.c'), *R.glob('levels/**/collision.inc.c')]: K |= set(re.findall(r'^const Collision (\w+)\[\]', f.read_text(errors='replace'), re.M))
K = sorted(K); N = sorted((N & D)); print(len(N), 'pieces'); (R / 'pieces.h').write_text(''.join(f'extern const Gfx {n}[];\n' for n in N) + f'#define NPIECES {len(N)}\nstatic const struct {{ const void *p; const char *n; }} DLS[] = {{\n' + ''.join(f'{{ {n}, "{n}" }},\n' for n in N) + '};\n')
with open(R / 'pieces.h', 'a') as f: f.write(''.join(f'extern const Collision {n}[];\n' for n in K) + 'static const struct { const void *p; const char *n; } COLS[] = {\n' + ''.join(f'{{ {n}, "{n}" }},\n' for n in K) + '};\n')
