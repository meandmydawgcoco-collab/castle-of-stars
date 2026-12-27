"""pack.py <out.exe>: the download. Our own tools, a private Python and a small C compiler in one program (setup.c). Stops when anything from either game would be in it."""
import ast, ctypes as C, hashlib, os, re, shutil, struct, subprocess, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]; PY = Path(sys.base_prefix); SITE = ROOT / '.venv/Lib/site-packages'; F = {}
def add(src, dst, no=()):
    src = Path(src)
    for p in [src] if src.is_file() else src.rglob('*'):
        r = p.relative_to(src).as_posix() if src.is_dir() else ''; parts = r.split('/')
        if p.is_file() and '__pycache__' not in parts and p.suffix not in ('.pyc', '.pdb') and not any(r == n or r.startswith(n + '/') for n in no): F[dst + ('/' + r if r else '')] = p
# --- a private Python ---
for n in ('python.exe', 'pythonw.exe', 'python3.dll', 'python313.dll', 'vcruntime140.dll', 'vcruntime140_1.dll', 'LICENSE.txt'): add(PY / n, 'python/' + n)
add(PY / 'Lib', 'python/Lib', ('test', 'idlelib', 'ensurepip', 'turtledemo', 'site-packages', 'lib2to3', 'pydoc_data', 'venv', 'unittest', 'turtle.py', 'tkinter/test')); add(PY / 'DLLs', 'python/DLLs'); add(PY / 'tcl', 'python/tcl', ('tk8.6/demos', 'tcl8.6/tzdata', 'nmake', 'tix8.4.3', 'tk8.6/images'))
for n in list(F):
    if n.startswith('python/DLLs/_test') or n.startswith('python/DLLs/_ctypes_test') or n.endswith('.lib'): del F[n]
for p in SITE.iterdir():
    if p.name.split('-')[0].lower() not in ('pip', 'oead_stubs') and p.name not in ('oead-stubs', '__pycache__'): add(p, 'python/Lib/site-packages/' + p.name, ('tests', 'f2py', 'distutils', 'testing/tests', 'typing/tests') + tuple(q.relative_to(p).as_posix() for q in p.rglob('tests') if q.is_dir()) if p.is_dir() else ())
# --- the compiler, and ours ---
add(ROOT / 'external/cc/small', 'compiler')
for n in list(F):
    if '/include/c++/' in n: del F[n]          # (C only)
add(ROOT / 'tools', 'tools', ('bot.py', 'watch.py', 'compare.py', 'sheet.py', 'reach.py', 'run.sh', 'near.sh', 'at.sh', 'try.sh', 'play/winmm.dll', 'play/start', 'play/a64.py', 'play/slowtest.py', 'play/stars.py', 'play/startable.py', 'original/sm64_save_file.bin', 'original/window.cpp', 'original/lives.py', 'converters/test_kcl.py', 'builder/pack.py', 'builder/packzip.py', 'builder/setup.c', 'smo_inspect/look.py', 'ways'))
for n in ('README.md', 'for-nerds.md', 'LICENSE'): (ROOT / 'public' / n).is_file() and add(ROOT / 'public' / n, n)
# --- nothing of the games ---
OURS = {'.py', '.c', '.h', '.txt', '.def', '.png', '.cpp'}; BAD = (b'\x80\x37\x12\x40', b'\x37\x80\x40\x12', b'\x40\x12\x37\x80', b'Yaz0', b'SARC', b'FRES', b'BNTX', b'FSHA', b'PFS0', b'NSO0', b'HEAD')
for n, p in F.items():
    h = p.open('rb').read(8)
    if h.startswith(BAD) or p.suffix in ('.z64', '.n64', '.v64', '.szs', '.bfres', '.nsp', '.xci', '.bin', '.raw', '.wav', '.m4a', '.aiff'): sys.exit(f'{n} looks like a file of the games: not packed')
    if n.startswith('tools/') and (p.suffix not in OURS or p.suffix == '.png' and n not in ('tools/title/back.png', 'tools/title/logo.png')): sys.exit(f'{n} is not one of the kinds we ship')
# --- nothing forgotten: whatever our tools import is in it, and so is every tool of ours one of them starts by name ---
have = set(sys.stdlib_module_names) | {n.split('/')[-1][:-3] for n in F if n.startswith('tools/') and n.endswith('.py')} | {n.split('/')[3].split('.')[0] for n in F if n.startswith('python/Lib/site-packages/')}
names = {n.split('/')[-1] for n in F}
for n, p in F.items():
    if not (n.startswith('tools/') and n.endswith('.py')): continue
    for x in ast.walk(ast.parse(p.read_text(encoding='utf8'))):
        want = [a.name for a in x.names] if isinstance(x, ast.Import) else [x.module] if isinstance(x, ast.ImportFrom) and x.module else []
        for w in want:
            if w.split('.')[0] not in have: sys.exit(f'{n} needs {w}, which is not packed')
        if isinstance(x, ast.Constant) and isinstance(x.value, str) and re.fullmatch(r'[\w/ .-]+\.py', x.value) and (ROOT / 'tools').rglob(x.value.split('/')[-1]) and any((ROOT / 'tools').rglob(x.value.split('/')[-1])) and x.value.split('/')[-1] not in names: sys.exit(f'{n} starts {x.value}, which is not packed')
# --- a name brought in twice: inside a function it hides the one at the top (the builder stopped at its second step once, for everybody without a texture pack) ---
for n, p in F.items():
    if not (n.startswith('tools/') and n.endswith('.py')): continue
    t = ast.parse(p.read_text(encoding='utf8')); names_ = lambda x: {(a.asname or a.name).split('.')[0] for a in x.names} if isinstance(x, (ast.Import, ast.ImportFrom)) else set(); top = set().union(*[names_(x) for x in t.body])
    for f in ast.walk(t):
        if isinstance(f, (ast.FunctionDef, ast.AsyncFunctionDef)):
            for x in ast.walk(f):
                if names_(x) & top: sys.exit(f'{n}:{x.lineno} brings in {", ".join(names_(x) & top)} a second time, inside {f.name}')
def tried():
    """the last step's two programs, made by the packed compiler alone with nothing else on the path"""
    import tempfile
    cc = ROOT / 'external/cc/small/bin/gcc.exe'; w = os.environ['SystemRoot']; e = {'SystemRoot': w, 'PATH': str(cc.parent) + os.pathsep + w + '\\System32'}; b = (ROOT / 'tools/builder/build.py').read_text(encoding='utf8'); L = sorted(set(re.findall(r"'(-l[a-z0-9]+)'", b)))
    with tempfile.TemporaryDirectory() as d:
        e['TEMP'] = e['TMP'] = d
        for a in (['-shared', '-static', ROOT / 'tools/play/director.c', ROOT / 'tools/play/winmm.def', '-o', d + '/a.dll', *L], ['-static', '-municode', '-mwindows', ROOT / 'tools/play/play.c', '-o', d + '/a.exe']):
            r = subprocess.run([str(cc), '-O2', '-w', *map(str, a)], env=e, capture_output=True, text=True, errors='replace')
            if r.returncode: sys.exit('the packed compiler cannot make ' + str(a[-1]) + ':\n' + r.stderr[-800:])
    # Mario 64's code with our places in it: the packed compiler is newer than ours and refuses what ours lets pass (one undeclared name stopped every player's build at step 3)
    T = ROOT / 'external/core/r96'; sys.path.insert(0, str(Path(__file__).parent)); import core as K
    with tempfile.TemporaryDirectory() as d:
        e['TEMP'] = e['TMP'] = d; shutil.copy(ROOT / 'tools/original/core.h', T / 'core.h'); shutil.copy(ROOT / 'tools/original/core.c', T / 'core.c')
        for f in ['core.c'] + [str(q.relative_to(T)).replace('\\', '/') for x in ('src/game', 'src/engine') for q in (T / x).glob('*.c') if str(q.relative_to(T)).replace('\\', '/') in (Path(__file__).parent / 'files.txt').read_text().split()]:
            r = subprocess.run([str(cc), *K.F, f, '-o', d + '/a.o'], cwd=T, env=e, capture_output=True, text=True, errors='replace')
            if r.returncode: sys.exit(f'the packed compiler refuses {f}:\n' + r.stderr[-1200:])
def main(out):
    tried()
    cab = C.WinDLL('cabinet'); H = C.c_void_p(); cab.CreateCompressor.argtypes = [C.c_uint32, C.c_void_p, C.c_void_p]; cab.Compress.argtypes = [C.c_void_p, C.c_char_p, C.c_size_t, C.c_void_p, C.c_size_t, C.c_void_p]; assert cab.CreateCompressor(5, None, C.byref(H))
    line = bytearray(); sha = hashlib.sha256()
    for n in sorted(F, key=lambda n: (F[n].suffix, n)): b = F[n].read_bytes(); k = n.encode(); line += struct.pack('<HQ', len(k), len(b)) + k + b
    sha.update(line); ver = struct.unpack('<I', sha.digest()[:4])[0]; Z = 32 << 20; blocks = [bytes(line[i:i + Z]) for i in range(0, len(line), Z)]; body = bytearray(b'CASTLE64' + struct.pack('<2I', len(blocks), ver))
    for b in blocks: o = C.create_string_buffer(len(b) + 65536); n = C.c_size_t(); assert cab.Compress(H, b, len(b), o, len(o), C.byref(n)), C.GetLastError(); body += struct.pack('<2I', n.value, len(b)) + o.raw[:n.value]
    exe = Path(out); cc = ROOT / 'external/cc/w64devkit/bin/gcc.exe'; subprocess.run([str(cc), '-O2', '-w', '-static', '-municode', '-mwindows', str(Path(__file__).with_name('setup.c')), '-o', str(exe), '-lcabinet', '-lcomctl32', '-lgdi32'], check=True, env=dict(os.environ, PATH=str(cc.parent) + os.pathsep + os.environ['PATH']))
    e = exe.read_bytes(); exe.write_bytes(e + body + struct.pack('<Q', len(e))); print(len(F), 'files', len(line) >> 20, 'MB ->', exe.stat().st_size >> 20, 'MB, version %08x' % ver)
if __name__ == '__main__': main(sys.argv[1])
