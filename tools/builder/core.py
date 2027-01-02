"""core.py <source tree, after prep.py> <C compiler...>: Mario 64's code with our listening places -> <tree>/sm64core.dll"""
import os, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).resolve().parent; O = H.parent / 'original'
F = '-c -w -O2 -g0 -fno-strict-aliasing -fwrapv -std=gnu11 -DVERSION_US -D_LANGUAGE_C -DNON_MATCHING -DAVOID_UB -DF3DEX_GBI_2E -DEXT_OPTIONS_MENU -DRAPI_GL=1 -DWAPI_SDL2=1 -DAAPI_SDL2=1 -DCAPI_SDL2=1 -Iinclude -Ibuild/us_pc -Ibuild/us_pc/include -Isrc -I.'.split()
SKIP = re.compile('CheepCheep|FishCommon|PlaysSound|SomeGfx|Unused0E40|Unused243C')
def main(tree, cc):
    T = Path(os.path.abspath(tree)); os.chdir(T); run = lambda *a: subprocess.run([str(x) for x in a], capture_output=True)
    for s in ('patch.py', 'pieces.py'):
        r = run(sys.executable, O / s, T)
        if r.returncode: raise SystemExit(r.stderr.decode('utf8', 'replace')[-1500:])
    L = sorted(n for n in set(re.findall(r'extern const BehaviorScript (bhv\w+)\[\]', Path('include/behavior_data.h').read_text())) if not SKIP.search(n))
    Path('names.h').write_text('#include "behavior_data.h"\nstatic const struct { const void *p; const char *n; } BHV[] = {\n' + ''.join(f'{{ {n}, "{n}" }},\n' for n in L) + '};\n')
    for f in ('core.c', 'core.h'): shutil.copy(O / f, f)
    shutil.copy(H / 'stubs.c', 'stubs.c'); S = (H / 'files.txt').read_text().split() + ['core.c', 'stubs.c']; Path('o').mkdir(exist_ok=True)
    done = []
    def one(f):
        o = Path('o') / (f.replace('/', '_') + '.o'); r = run(*cc, *F, f, '-o', o); done.append(f); print('@', len(done), len(S), flush=True); return (f, r.stderr.decode('utf8', 'replace')[-600:]) if r.returncode else None
    with ThreadPoolExecutor(max(2, min(8, (os.cpu_count() or 4) - 2))) as P: bad = [b for b in P.map(one, S) if b]
    if bad: raise SystemExit(f'{len(bad)} files did not compile, first {bad[0][0]}:\n{bad[0][1]}')
    Path('o.rsp').write_text('\n'.join('o/' + f.replace('/', '_') + '.o' for f in S)); r = run(*cc, '-shared', '-static', '-s', '@o.rsp', '-o', 'sm64core.dll', '-lm')
    if r.returncode: raise SystemExit(r.stderr.decode('utf8', 'replace')[-2500:])
    print(len(S), 'files,', Path('sm64core.dll').stat().st_size, 'bytes', flush=True)
if __name__ == '__main__': main(sys.argv[1], sys.argv[2:])
