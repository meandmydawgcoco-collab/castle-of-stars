"""launcher.py --prepare --game=<ROM> --port=<Super Odyssey PC Recomp's folder> [--pack=<Render96 ZIP>] [--source]: the build without a window, as RecompLauncher's setup step. It goes into CASTLE_HOME.
Prints what the launcher shows: 'progress <0-1> <text>', and 'wrong-input <which> <why>' for a file that is not the right one."""
import hashlib, os, re, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent; TOOLS = HERE.parent; HOME = Path(os.environ['CASTLE_HOME']); DONE = HOME / 'built.txt'
sys.stdout.reconfigure(encoding='utf8', line_buffering=True)
def stamp(a):          # what was built, from what: the same again needs no new build
    h = hashlib.sha256()
    for p in sorted(TOOLS.rglob('*')):
        if p.is_file() and p.suffix in ('.py', '.c', '.h', '.txt', '.def', '.png') and '__pycache__' not in p.parts: h.update(p.relative_to(TOOLS).as_posix().encode() + p.read_bytes())
    for k in ('game', 'pack'):
        if a.get(k): s = os.stat(a[k]); h.update(f'{k} {s.st_size} {s.st_mtime_ns}'.encode())
    return h.hexdigest()
def main():
    a = {}
    for x in sys.argv[1:]: k, _, v = x.lstrip('-').partition('='); a[k] = v or '1'
    for k, t in (('game', 'Choose your Super Mario 64 ROM (USA).'), ('port', 'Choose the folder with SuperOdysseyRecomp.exe.')):
        if not a.get(k) or a[k] == '1': print(f'wrong-input {k} {t}'); return 1
    try: new = stamp(a)
    except OSError as x: print(f'One of the files could not be read: {x}'); return 1
    if DONE.is_file() and DONE.read_text() == new and (HOME / 'port/mods/SM64InOdyssey/romfs').is_dir(): print('progress 1 Already built'); return 0
    if 'source' not in a: print("Mario 64's program code has to be fetched from GitHub (about 11 MB). Please allow that in the setup and start it again."); return 1
    HOME.mkdir(parents=True, exist_ok=True); DONE.unlink(missing_ok=True)
    from window import TAKES
    w = [v for k, v in TAKES.items() if k != 'Building the levels with' or a.get('pack')]; step = 0; part = 0.; name = 'Checking your files'; last = []
    c = [sys.executable, '-u', str(HERE / 'build.py'), str(HOME), a['game'], a['port'], '--cc', str(TOOLS.parent / 'compiler/bin/gcc.exe')] + (['--pack', a['pack']] if a.get('pack') else []) + (['--game', a['odyssey']] if a.get('odyssey') else [])
    print('progress 0 ' + name); p = subprocess.Popen(c, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, creationflags=0x08000000)
    for l in p.stdout:
        l = l.decode('utf8', 'replace').rstrip(); m = re.match(r'@ ([\d.]+) ?(.*)', l); what = ''
        if m: part = max(part, float(m[1])); what = m[2]
        else:
            last = (last + [l])[-40:]; m = re.match(r'\[(\d+)/(\d+)\] (.*?)(?: \.\.\.)?$', l)
            if not m: continue
            step = int(m[1]); part = 0.; name = m[3]
        i = min(max(step, 1), len(w)) - 1; print(f'progress {min(.999, (sum(w[:i]) + w[i] * part) / sum(w)):.3f} {name}' + (f', {what}' if what else ''))
    if p.wait():
        t = '\n'.join(last).split('STOPPED: ', 1)[-1].strip()
        if t.startswith('NO PORT: '): print('wrong-input port ' + ' '.join(t[9:].split()) + ' Install version 1.6.0 of it (PowerfulMoon can stay) and choose its folder here.'); return 1
        if t.startswith('NO ODYSSEY: '): print('wrong-input odyssey ' + ' '.join(t[12:].split()) + ' Choose the folder with your own Super Mario Odyssey 1.4.1 here: the one that holds exefs and romfs.'); return 1
        if step == 0:          # (nothing was begun: one of the files is not the right one)
            k = 'pack' if 'texture pack' in t else 'game' if 'ROM' in t or 'version of Super Mario 64' in t else 'port' if 'Odyssey' in t else ''
            if k: print(f'wrong-input {k} ' + ' '.join(t.split())); return 1
        print(t); return 1
    DONE.write_text(new); print('progress 1 Finished'); return 0
if __name__ == '__main__': sys.exit(main())
