"""build.py <work folder> <Mario 64 ROM> <the port's folder> [--romfs <unpacked Odyssey>] [--source <zip or folder>] [--cc <gcc>] [--from <step>]
From a player's own two games to a playable Castle of Stars. The work folder is laid out like our own project (tools, external, build, music)."""
import argparse, hashlib, json, os, re, shutil, subprocess, sys, time, urllib.request, zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
HERE = Path(__file__).resolve().parent
COMMIT = '48da5c491c8abfb2f5192b59278c1c269411e533'; SOURCE = f'https://github.com/Render96/Render96ex/archive/{COMMIT}.zip'
NEED = set((HERE / 'needs.txt').read_text().split())          # what is read of Odyssey's ObjectData, EffectData and so on
COURSES = ['castle_grounds', 'castle_inside', 'castle_courtyard', 'bob', 'wf', 'jrb', 'ccm', 'pss', 'bitdw', 'bowser_1', 'hmc', 'cotmc', 'lll', 'ssl', 'ddd', 'bitfs', 'bowser_2', 'vcutm', 'totwc', 'bbh', 'sl', 'wdw', 'ttm', 'thi', 'ttc', 'rr', 'sa', 'wmotr', 'bits', 'bowser_3']
PORT = '846e0bad8a4838806d8c897451c839874e102dfed337ad8e03e52cfe75ecff13'          # (1.6.0's own program: we reach into it at fixed places)
CODE = '77db7d7cd24b4905'          # (the mark of the game code that 1.6.0 compiles from Odyssey's program: only such a one is loaded by it)
ODYSSEY = 'b424be150a8e7d78'          # (the build id of Odyssey 1.4.1's own program: the only one our hooks fit)
class Stop(Exception): pass
def say(s): print(str(s).encode(sys.stdout.encoding or 'ascii', 'replace').decode(sys.stdout.encoding or 'ascii'), flush=True)          # (odd letters in a path must not hide the message)
PORTZIP = 'https://github.com/Simon3Sarkis/super-odyssey-pc-recomp/releases/download/v1.6.0/Super.Odyssey.PC.Recomp-1.6.0-windows.zip'; PORTSUM = '3c99a55ad7d0ae635b38172e1127b5437c8809ec25bc77bcacf658003c93ebb0'
def fetch(kept, mark):
    """the port's own Windows release, from its author's page, when the player has none and says yes; only taken when it is exactly that file"""
    if shutil.disk_usage(kept.parent).free < 3 << 30: raise Stop(f'Too little room for Super Odyssey PC Recomp on the drive of {kept.parent}: 3 GB have to be free.')
    z = kept.parent / 'port.zip'; new = kept.with_name(kept.name + '.new'); what = 'Fetching Super Odyssey PC Recomp 1.6.0 from its GitHub page'
    try: urllib.request.urlretrieve(os.environ.get('CASTLE_PORT_ZIP') or PORTZIP, z, lambda n, size, all_: n % 64 or mark(.95 * n * size / max(1, all_), what))
    except OSError as x: z.unlink(missing_ok=True); raise Stop(f'Super Odyssey PC Recomp could not be fetched ({x}). Is the PC online? You can also install version 1.6.0 yourself and choose its folder.')
    h = hashlib.sha256()
    with open(z, 'rb') as f:
        while b := f.read(1 << 20): h.update(b)
    if h.hexdigest() != PORTSUM: z.unlink(); raise Stop('The download of Super Odyssey PC Recomp is not the file it should be (cut off, or changed). Please press Build again.')
    shutil.rmtree(new, ignore_errors=True)
    with zipfile.ZipFile(z) as f: f.extractall(new)
    mark(1, what); z.unlink(); shutil.rmtree(kept, ignore_errors=True); next(new.iterdir()).rename(kept); new.rmdir()
def edition(d):
    """which Odyssey lies unpacked in the folder d: its program's build id, '' if that can't be told, None if there is none"""
    if not (d / 'extracted/romfs.bin').is_file(): return None
    try:
        with open(d / 'extracted/exefs/main', 'rb') as f: h = f.read(0x60)
        return h[0x40:0x48].hex() if h[:4] == b'NSO0' else ''
    except OSError: return ''
def beside(port):
    """the folders next to this one, as RecompLauncher puts every port in its library: Odyssey may have been unpacked by another edition of the port (PowerfulMoon is one), and it is the same game"""
    try: return sorted(d for d in port.parent.iterdir() if d.is_dir() and d != port)
    except OSError: return []
def named(d):
    """the folder chosen in the port's installer (data-folder.txt), if one was"""
    try: return [Path((d / 'data-folder.txt').read_text(encoding='utf8', errors='replace').splitlines()[0].strip())]
    except (OSError, IndexError): return []
def ours(d): return (d / 'mods/SM64InOdyssey').exists()          # (a built Castle of Stars: its Odyssey is only our own copy)
def deeper(port):
    """every folder with an unpacked game in the library, down to three folders deep"""
    F = []; todo = [(port.parent, 0)]
    while todo and len(F) < 3000:
        d, n = todo.pop(0); F.append(d)
        try: todo += [(x, n + 1) for x in sorted(d.iterdir()) if n < 3 and x.is_dir() and not x.is_symlink() and x.name.lower() not in ('extracted', 'romfs', 'exefs', 'cache', 'windows', 'node_modules', '.git')]
        except OSError: pass
    return [x for d in F for x in [d, *named(d)]]
def homes(port, W):
    """where the unpacked game can be: made by us before, beside the program, in the folder chosen in its installer, in RecompLauncher's data folder (recompdata), one folder up (the port plays from there too), or with another edition of the port in the same library"""
    P = [W / 'your-odyssey']
    for d in [port] + beside(port):
        P += [d, *named(d), d / 'recompdata']
        if d == port: P += [Path(os.environ.get('LOCALAPPDATA') or port) / 'super-odyssey-pc-recomp', port.parent]
    return P
def home(port, W):
    """the unpacked game to use; 1.4.1 goes before any other"""
    for P in (homes(port, W), deeper(port)):
        F = [(d, e) for d in P if (d == port or not ours(d)) for e in [edition(d)] if e is not None]
        if F: return next((d.resolve() for d, e in F if e == ODYSSEY), F[0][0].resolve())
def own(port, data):
    """was this game unpacked by the very port that we need?"""
    return any(Path(data) == d.resolve() for d in [port, port / 'recompdata', *named(port), Path(os.environ.get('LOCALAPPDATA') or port) / 'super-odyssey-pc-recomp'] if d.exists())
def dump(d):
    """the folder that holds exefs and romfs, when the player chose it, one of the two, or a folder around it"""
    d = Path(d); T = [d, d.parent]
    for _ in range(2):
        try: T += [y for x in T if x == d or d in x.parents for y in sorted(x.iterdir()) if y.is_dir() and y.name.lower() not in ('romfs', 'exefs') and y not in T][:400]
        except OSError: pass
    return next((x for x in T if (x / 'exefs/main').is_file() and ((x / 'romfs/StageData').is_dir() or (x / 'romfs.bin').is_file())), None)
def version(main):
    try:
        with open(main, 'rb') as f: h = f.read(0x60)
        return h[0x40:0x48].hex() if h[:4] == b'NSO0' else ''
    except OSError: return ''
def unpack(port, W, game=None, old=None):
    """lets the port itself take the player's game in, into our own folder: from a folder with exefs and romfs (game), or only its code anew, for a game another edition unpacked (old)"""
    U = W / 'your-odyssey'; shutil.rmtree(U, ignore_errors=True); U.mkdir(parents=True); why = []
    if old:
        def give(a, b):
            try: os.link(a, b)
            except OSError: shutil.copy2(a, b)
        shutil.copytree(old / 'extracted', U / 'extracted', copy_function=give, ignore=lambda d, n: [x for x in n if x.startswith('odyssey_game') or x == '.gamebuild'])
    env = {k: v for k, v in os.environ.items() if not k.startswith(('ODYSSEY_', 'RECOMPLAUNCHER', 'PYTHON'))}; env['ODYSSEY_DATA_ROOT'] = str(U)
    r = subprocess.Popen([str(port / 'SuperOdysseyRecomp.exe'), '--prepare', *([f'--game={game}'] if game else [])], cwd=port, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, creationflags=0x4000 | 0x08000000)
    for l in r.stdout:
        l = l.decode('utf8', 'replace').strip(); m = re.match(r'progress ([\d.]+) ?(.*)', l)
        if m: say(f'@ 0 Unpacking your Odyssey, {100 * float(m[1]):.0f} %')
        elif l: why = (why + [l])[-30:]
    if r.wait() or edition(U) is None:
        shutil.rmtree(U, ignore_errors=True); t = [l for l in why if not l.startswith('[')] or why
        raise Stop('Your Odyssey could not be unpacked. Super Odyssey PC Recomp says: ' + ' '.join(t[-2:]))
    return U.resolve()
def main():
    a = argparse.ArgumentParser(); a.add_argument('work'); a.add_argument('rom'); a.add_argument('port'); a.add_argument('--romfs', default=''); a.add_argument('--source', default=''); a.add_argument('--cc', default=''); a.add_argument('--pack', default=''); a.add_argument('--from', dest='begin', default=''); a.add_argument('--game', default=''); a.add_argument('--fetch-port', action='store_true'); o = a.parse_args()
    W = Path(o.work).resolve(); smo = Path(o.romfs).resolve() if o.romfs else W / 'odyssey'; kept = W / 'super-odyssey-pc-recomp'; port = Path(o.port).resolve() if o.port else kept; tree = W / 'external/repos/render96ex'; py = sys.executable
    o.rom = str(Path(o.rom).resolve()); sys.path.insert(0, str(HERE)); from plain import plain; cc = [plain(Path(o.cc).resolve() if o.cc else W / 'compiler/bin/gcc.exe'), '-no-canonical-prefixes']; env = dict(os.environ, PYTHONUTF8='1', PYTHONNOUSERSITE='1', SMO_ROMFS=str(smo), PATH=str(Path(cc[0]).parent) + os.pathsep + os.environ.get('SystemRoot', r'C:\Windows') + r'\System32')
    log = open(W / 'build-log.txt', 'a', encoding='utf8') if W.is_dir() else None
    def mark(part, what=''): say(f'@ {min(1, max(0, part)):.4f} {what}')          # how much of this step is done, for the window's bar
    if W.is_dir(): (W / 'tmp').mkdir(exist_ok=True); env['TEMP'] = env['TMP'] = plain(W / 'tmp')          # (the compiler's own short-lived files: not in the user's folder, whose name it may not be able to read)
    def run(*c, cwd=W, quiet=0, live=None):          # live: is given every line the program says, as it says it
        if str(c[0]) != py: c = [plain(x) for x in c]
        r = subprocess.Popen([str(x) for x in c], cwd=cwd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, creationflags=0x4000 | 0x08000000); L = []          # (below normal: the PC stays usable; no black windows)
        for l in r.stdout:
            l = l.decode('utf8', 'replace')
            if live: live(l.rstrip())
            if not l.startswith('@ '): L.append(l)
        r.wait(); t = ''.join(L); log.write('\n$ ' + ' '.join(map(str, c)).replace(str(Path.home()), '~') + f'\n{t[-20000:]}'); log.flush()
        if r.returncode and not quiet: raise Stop(f'The step "{step}" did not work. The file build-log.txt in {W} says why. Last lines:\n' + '\n'.join(t.strip().splitlines()[-6:]))
        return t
    # --- is everything there? ---
    step = 'check'; sys.path.insert(0, str(HERE)); import prep
    if not Path(o.rom).is_file(): raise Stop('The Super Mario 64 ROM was not found: ' + o.rom)
    try: prep.rom(o.rom)
    except SystemExit as x: raise Stop(str(x))
    if o.pack:
        o.pack = str(Path(o.pack).resolve())
        try: good = sum('/gfx/' in n and n.lower().endswith('.png') for n in zipfile.ZipFile(o.pack).namelist())
        except (OSError, zipfile.BadZipFile): good = 0
        if good < 500: raise Stop(f'This is not the Render96 HD texture pack as a ZIP file: {o.pack}. Choose the ZIP from its GitHub page as it is, or leave that line empty.')
    if not (port / 'SuperOdysseyRecomp.exe').is_file() and (port.parent / 'SuperOdysseyRecomp.exe').is_file(): port = port.parent          # (its data folder was chosen instead)
    right = lambda d: (d / 'SuperOdysseyRecomp.exe').is_file() and hashlib.sha256((d / 'SuperOdysseyRecomp.exe').read_bytes()).hexdigest() == PORT
    look = port          # (where the player's games are, also when the program comes from elsewhere)
    if not right(port):          # (another edition of the port was chosen, or its folder of data: the one we need may stand beside it)
        other = next((d for d in beside(port) if right(d)), None)
        if other: say(f'{port.name} is not the edition we need, {other.name} beside it is: that one is used.'); port = other
        elif right(kept): port = kept
        elif o.fetch_port: fetch(kept, mark); port = kept
        else: raise Stop('NO PORT: Castle of Stars runs on Super Odyssey PC Recomp 1.6.0, the Windows release by Simon3Sarkis, and it was not found' + (f' (in {look} is another version or another edition of it, like PowerfulMoon)' if (look / 'SuperOdysseyRecomp.exe').is_file() else f' in {look} or beside it' if o.port else '') + '. ')
    if not (port / 'SuperOdysseyRecomp.exe').is_file(): raise Stop(f'SuperOdysseyRecomp.exe was not found in {port}. Set up Super Odyssey PC Recomp 1.6.0 first and start it once.')
    if hashlib.sha256((port / 'SuperOdysseyRecomp.exe').read_bytes()).hexdigest() != PORT: raise Stop(f'The program in {port} is another version of Super Odyssey PC Recomp, or another edition of it (PowerfulMoon, for example). Castle of Stars needs exactly Super Odyssey PC Recomp 1.6.0 (the Windows release by Simon3Sarkis). Install that one too, and choose its folder here. Your unpacked game does not have to be set up twice if both are in the same library folder.')
    data = port
    if not o.romfs:
        OLDER = 'Castle of Stars needs Super Mario Odyssey 1.4.1, the game with its last update. '
        data = home(look, W); chosen = dump(o.game) if o.game else None
        if o.game and (data is None or edition(data) != ODYSSEY):
            if chosen is None: raise Stop(f'NO ODYSSEY: There is no unpacked game in {o.game}. It has to be the folder that holds the two folders exefs and romfs.')
            if version(chosen / 'exefs/main') != ODYSSEY: raise Stop('NO ODYSSEY: ' + OLDER + f'The one in {chosen} is another version (most likely 1.0.0, without the update).')
            if shutil.disk_usage(W.parent).free < 20 << 30: raise Stop(f'Too little room: unpacking your Odyssey and building need 20 GB free on the drive of {W}')
            data = chosen.parent.resolve() if chosen.name == 'extracted' and (chosen / 'romfs.bin').is_file() else unpack(port, W, game=chosen)
        if data is None: raise Stop(f'NO ODYSSEY: Your unpacked Super Mario Odyssey was not found by itself (looked in {look}, in its data folder and in everything else in {look.parent}).')
        big = data / 'extracted/romfs.bin'
        if data not in (port, port / 'recompdata'): say(f'Your Odyssey was found in {data}.')
        if edition(data) == ODYSSEY and not own(port, data):          # (its game code has to be the one that 1.6.0 makes)
            try: mark_ = (data / 'extracted/odyssey_game.dll.id').read_text(errors='replace').strip()
            except OSError: mark_ = ''
            if mark_[:16] != CODE or not (data / 'extracted/odyssey_game.dll').is_file(): data = unpack(port, W, old=data); big = data / 'extracted/romfs.bin'
        from romfs import Romfs
        try: R = Romfs(big)
        except Exception: raise Stop(f'{big} could not be read. Let Super Odyssey PC Recomp unpack your game again.')
    gone = [f for f in (HERE / 'odyssey.txt').read_text().split() if not ((smo / f).exists() if o.romfs else f in R.files)]          # (all that the levels are built from, asked for before anything is begun)
    if gone: raise Stop(f'This Super Mario Odyssey is not complete, or another version than 1.4.1 (update included). {len(gone)} of the files needed are missing: ' + ', '.join(gone[:6]) + (' and more.' if len(gone) > 6 else '.'))
    # Odyssey 1.0.0 has nearly all the same file names, and the port runs it too: so its version is read from the program itself, and from the menu, which got its last lines with an update
    OLD = 'NO ODYSSEY: Castle of Stars needs Super Mario Odyssey 1.4.1, the game with its last update. '
    exe = data / 'extracted/exefs/main'
    if not o.romfs and exe.is_file():
        with open(exe, 'rb') as f: head = f.read(0x60)
        if head[:4] == b'NSO0' and head[0x40:0x48].hex() != ODYSSEY: raise Stop(OLD + f'The one set up in {data} is another version (most likely 1.0.0, without the update). Set up Super Odyssey PC Recomp again with your own copy of the game and its 1.4.1 update, start it until you see the title, then build again.')
    import oead
    try:
        m = oead.Sarc(oead.yaz0.decompress((smo / 'LayoutData/Menu.szs').read_bytes() if o.romfs else R.read('LayoutData/Menu.szs'))); m = bytes(m.get_file('layout.lyarc').data); m = oead.Sarc(oead.yaz0.decompress(m) if m[:4] == b'Yaz0' else m)
        new = all(b'ParList06' in bytes(m.get_file(f'anim/Menu_{n}.bflan').data) for n in ('SelectTitle', 'SelectPause'))
    except Exception: new = False
    if not new: raise Stop(OLD + "The game's files (romfs) set up here are from an older version, or damaged. Set up Super Odyssey PC Recomp again with your own copy of the game and its 1.4.1 update, start it until you see the title, then build again.")
    W.mkdir(parents=True, exist_ok=True); log = log or open(W / 'build-log.txt', 'a', encoding='utf8')
    room = 6 if o.romfs or os.stat(W).st_dev == os.stat(data).st_dev or (W / 'port/extracted/romfs.bin').exists() else 13          # (on another drive Odyssey's files have to be copied)
    if shutil.disk_usage(W).free < room << 30: raise Stop(f'Too little room: the build needs {room} GB free on the drive of {W}')
    if not Path(cc[0]).is_file(): raise Stop('The compiler is missing: ' + cc[0] + '. Unpack the download again.')
    def tools():
        if HERE.parent != W / 'tools': shutil.copytree(HERE.parent, W / 'tools', dirs_exist_ok=True, ignore=shutil.ignore_patterns('__pycache__'))
    def source():
        if (tree / 'levels').is_dir(): shutil.rmtree(tree)
        tree.parent.mkdir(parents=True, exist_ok=True); s = Path(o.source) if o.source else None
        if s and s.is_dir(): shutil.copytree(s, tree); return
        z = s or W / 'source.zip'
        if not s and not z.is_file(): urllib.request.urlretrieve(SOURCE, z)
        with zipfile.ZipFile(z) as f: f.extractall(tree.parent / 'x')
        d = next((tree.parent / 'x').iterdir()); d.rename(tree); (tree.parent / 'x').rmdir()
        if not s: z.unlink()
    T = W / 'tools'
    def count(a, b, what):          # '@ 3 40' from a program: so far within the piece a..b of this step
        def f(l):
            m = l.split()
            if len(m) == 3 and m[0] == '@' and m[1].isdigit() and m[2].isdigit() and int(m[2]): mark(a + (b - a) * int(m[1]) / int(m[2]), what.format(m[1], m[2]))
        return f
    def core():
        run(py, T / 'builder/prep.py', plain(tree), o.rom, *cc); mark(.5); run(py, T / 'builder/core.py', plain(tree), *cc, live=count(.5, 1, 'file {} of {}')); c = W / 'external/core'; c.mkdir(parents=True, exist_ok=True); shutil.copy(tree / 'sm64core.dll', c); shutil.copy(tree / 'names.h', c)
    def music():
        F = '-O2 -w -fno-strict-aliasing -fwrapv -std=gnu11 -Iinclude -Ibuild/us_pc -Ibuild/us_pc/include -Isrc -I. -DVERSION_US -D_LANGUAGE_C -DNON_MATCHING -DAVOID_UB -DUSE_SYSTEM_MALLOC -DF3DEX_GBI_2E'.split()
        for f in ('render64.c', 'stubs64.c'): shutil.copy(T / 'builder' / f, tree)
        S = sorted(p.relative_to(tree).as_posix() for p in (tree / 'src/audio').glob('*.c')) + ['src/pc/mixer.c', 'sound/sound_data.c', 'render64.c', 'lib/src/alBnkfNew.c']
        (tree / 'a').mkdir(exist_ok=True); O = []
        for f in S: O.append('a/' + f.replace('/', '_') + '.o'); run(*cc, *F, '-c', f, '-o', O[-1], cwd=tree)
        O.append('a/stubs64.o'); run(*cc, *F, '-DHEAP=DOUBLE_SIZE_ON_64_BIT(0x31200)', '-c', 'stubs64.c', '-o', O[-1], cwd=tree); run(*cc, '-static', *O, '-o', 'render64.exe', '-lm', cwd=tree)
        raw = W / 'music/raw'; raw.mkdir(parents=True, exist_ok=True)
        with ThreadPoolExecutor(max(2, min(6, (os.cpu_count() or 4) - 2))) as P: [mark(.1 + .7 * (n + 1) / 34, f'song {n + 1} of 34') for n, _ in enumerate(P.map(lambda i: run(tree / 'render64.exe', f'{i:02X}', 420, raw / f'{i:02X}.raw', cwd=tree), range(1, 35)))]
        run(py, T / 'play/loops.py'); shutil.rmtree(raw)
    def units():
        if not o.romfs:          # (another Odyssey than last time, for example with the update now: none of the old one's files may stay)
            t = os.stat(big); mine = f'{t.st_size} {t.st_mtime_ns}'; seen = smo / '.from'
            if smo.is_dir() and not (seen.is_file() and seen.read_text() == mine): shutil.rmtree(smo)
            smo.mkdir(parents=True, exist_ok=True); seen.write_text(mine)
            R.unpack(smo, lambda k: k.startswith(('StageData/', 'LayoutData/', 'SystemData/', 'EventData/', 'LocalizedData/')) or k in NEED)
        (W / 'external').mkdir(exist_ok=True); run(py, T / 'builder/units.py', smo, W / 'external/units.json')
    X = T / 'sm64_extract'
    def models():
        def one(c):
            for s in ('collision', 'model', 'objects'): run(py, X / f'{s}.py', c)
        with ThreadPoolExecutor(4) as P: [mark(.8 * (n + 1) / len(COURSES), f'level {n + 1} of {len(COURSES)}') for n, _ in enumerate(P.map(one, COURSES))]
        (W / 'external/extracted/sm64/things').mkdir(parents=True, exist_ok=True)
        for n, c in enumerate(COURSES): run(py, X / 'things.py', c); mark(.8 + .15 * (n + 1) / len(COURSES), 'the things in them')
        run(py, X / 'join.py'); run(py, X / 'join_wdw.py'); run(py, X / 'join_ttm.py')
        run(py, X / 'puppets.py'); d = W / 'external/extracted/sm64/sky'; shutil.rmtree(d, ignore_errors=True); shutil.copytree(tree / 'textures/skyboxes', d, ignore=lambda p, n: [x for x in n if not x.endswith('.png')])
    def survey():
        run(py, T / 'original/survey.py', live=count(0, .4, 'level {} of {}')); run(py, T / 'original/audit.py', '--more', live=count(.4, .9, 'mission {} of {}')); P = json.loads((W / 'external/pieces.json').read_text()); need = {'bob', 'wf', 'jrb', 'jrb2', 'ccm', 'ccm2', 'bitdw', 'pss', 'bowser_1', 'castle1', 'castle2', 'castle3', 'courtyard', 'grounds', 'hmc', 'cotmc', 'lll', 'lll2', 'ssl', 'ssl2', 'ssl3', 'ddd', 'bitfs', 'bowser_2', 'vcutm', 'totwc', 'bbh', 'sl', 'wdw', 'sl2', 'ttm', 'ttm2', 'thi', 'thi2', 'thi3', 'ttc', 'rr', 'sa', 'wmotr', 'bits', 'bowser_3'}
        if need - set(P): raise Stop('Mario 64\'s levels could not all be read: ' + ', '.join(sorted(need - set(P))))
        run(py, X / 'drawn.py'); run(py, X / 'mario.py')
    def world(): shutil.rmtree(W / 'build/world', ignore_errors=True); run(py, T / 'converters/world.py', live=levels())
    def levels():
        n = []
        def f(l):          # (world.py says one line for each level it is through with: its name and what is in it)
            m = re.match(r'(\w+Stage) \{', l)
            if m: n.append(m[1]); mark(.95 * len(n) / 41, f'level {len(n)} of 41')
        return f
    def textures(): run(py, T / 'converters/textures.py', o.pack)
    def install():
        run(*cc, '-O2', '-w', '-shared', '-static', T / 'play/director.c', T / 'play/winmm.def', '-o', W / 'build/winmm.dll', '-lpsapi', '-lmfuuid', '-lole32', '-luser32')
        G = W / 'port'          # (their own Odyssey stays as it is: the game gets a second one; the big files are only named twice, that takes no room)
        def give(a, b):
            a, b = Path(a), Path(b)
            if b.exists():
                if b.stat().st_size == a.stat().st_size and b.stat().st_mtime == a.stat().st_mtime: return str(b)
                b.unlink()
            if a.suffix.lower() in ('.bin', '.dll') and 'extracted' in a.parts:
                try: os.link(a, b); return str(b)
                except OSError: pass
            return shutil.copy2(a, b)
        if G.resolve() != port:
            top = lambda d, n: [x for x in n if Path(d).resolve() == port and x in ('mods', 'build', 'external', 'winmm.dll', 'sm64core.dll', 'mario64-options.txt', 'sm64_save_file.bin', 'recompdata', 'data-folder.txt', *(('extracted', 'cache') if data != port else ())) or x.startswith('save')]
            shutil.copytree(port, G, ignore=top, copy_function=give, dirs_exist_ok=True)
            for n in () if data == port else ('extracted',) if not own(port, data) else ('extracted', 'cache'):          # (the shaders that another edition kept are its own)
                if (data / n).is_dir(): shutil.copytree(data / n, G / n, copy_function=give, dirs_exist_ok=True)
        m = G / 'mods/SM64InOdyssey'; shutil.rmtree(m, ignore_errors=True); shutil.copytree(W / 'build/world/romfs', m / 'romfs'); shutil.copy(W / 'build/winmm.dll', G); shutil.copy(W / 'external/core/sm64core.dll', G)
        for n in ('SM64-Render96', '.SM64-Render96'): shutil.rmtree(G / 'mods' / n, ignore_errors=True)
        if o.pack: shutil.copytree(W / 'build/pack/romfs', G / 'mods/.SM64-Render96/romfs')          # (switched off; the setting Textures turns it on)
        run(py, T / 'builder/start.py', T / 'play/start'); shutil.copy(T / 'play/start/File1.bin', G / 'mario64-start.bin')
        run(*cc, '-O2', '-w', '-static', '-municode', '-mwindows', T / 'play/play.c', '-o', W / 'Play Castle of Stars.exe'); shutil.copy(W / 'Play Castle of Stars.exe', W / 'Choices.exe')
    def warm():
        """The first minutes stuttered: some thousand shaders were made while the player walked, and all again after a start that was not ended properly, as the port keeps them only then. So the game is started
        once here, unseen and silent, stands in the castle's garden until no more are made, and is closed as a player closes it. What can go wrong leaves the game as good as it was"""
        import warm as w; say('      ' + w.run(W, T, mark))
    S = [('tools', 'Getting ready', tools), ('source', "Fetching Mario 64's code from GitHub", source), ('core', 'Reading your ROM and building Mario 64', core), ('units', 'Reading your Odyssey files', units), ('models', 'Taking the levels out of the ROM', models), ('survey', "Walking through Mario 64's levels", survey), ('music', 'Playing the music in', music), ('world', 'Building the levels for Odyssey', world), ('install', 'Putting it into the game', install), ('warm', 'Warming up the game (it runs unseen for a moment)', warm)]
    if o.pack: S.insert(-2, ('textures', 'Building the levels with your Render96 textures', textures))
    names = [s[0] for s in S]; i0 = names.index(o.begin) if o.begin else 0; t0 = time.time()
    for i, (n, text, f) in enumerate(S[i0:], i0 + 1): step = text; t = time.time(); say(f'[{i}/{len(S)}] {text} ...'); f(); say(f'      done, {time.time() - t:.0f} s')
    say(f'Finished in {(time.time() - t0) / 60:.1f} minutes.')
if __name__ == '__main__':
    try: main()
    except Stop as x: say('\nSTOPPED: ' + str(x)); sys.exit(1)
