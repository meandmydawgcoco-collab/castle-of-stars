"""prep.py <source tree> <the player's ROM> <C compiler...>: what the source's Makefile and extract_assets.py do on Linux, on plain Windows:
the pictures, sounds and texts out of the player's own ROM and into the tree, as C files under build/us_pc"""
import hashlib, json, os, re, struct, subprocess, sys, tempfile
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
SHA1 = '9bef1128717f958171a4afac3ed78ee2bb4e86ce'
DEF = ['-DVERSION_US', '-D_LANGUAGE_C', '-DNON_MATCHING', '-DAVOID_UB']
TOOLS = {'n64graphics': (['n64graphics.c', 'utils.c'], ['-DN64GRAPHICS_STANDALONE']), 'skyconv': (['skyconv.c', 'n64graphics.c', 'utils.c'], []), 'aifc_decode': (['aifc_decode.c'], []), 'textconv': (['textconv.c', 'utf8.c', 'hashtable.c'], []),
         'aiff_extract_codebook': (['aiff_extract_codebook.c'], []), 'vadpcm_enc': (['sdk-tools/adpcm/' + f for f in ('vadpcm_enc.c', 'vpredictor.c', 'quant.c', 'util.c', 'vencode.c')], [])}
def rom(path):
    """a ROM in any of its three byte orders -> the usual one; only the US game will do"""
    b = Path(path).read_bytes()
    if b[:4] == b'\x37\x80\x40\x12': a = bytearray(b); a[0::2], a[1::2] = b[1::2], b[0::2]; b = bytes(a)
    elif b[:4] == b'\x40\x12\x37\x80': a = bytearray(b); a[0::4], a[1::4], a[2::4], a[3::4] = b[3::4], b[2::4], b[1::4], b[0::4]; b = bytes(a)
    if hashlib.sha1(b).hexdigest() != SHA1: raise SystemExit('This is not the USA version of Super Mario 64 (or the file is damaged).')
    return b
def mio0(b, at):
    assert b[at:at + 4] == b'MIO0'; size, comp, raw = struct.unpack('>3I', b[at + 4:at + 16]); out = bytearray(); bits = at + 16; c, r = at + comp, at + raw; n = 0
    while len(out) < size:
        if b[bits + (n >> 3)] >> (7 - (n & 7)) & 1: out.append(b[r]); r += 1
        else:
            v = b[c] << 8 | b[c + 1]; c += 2; k, back = (v >> 12) + 3, (v & 0xFFF) + 1
            for _ in range(k): out.append(out[-back])
        n += 1
    return bytes(out[:size])
def run(*a, **k):
    r = subprocess.run([str(x) for x in a], capture_output=True, **k)
    if r.returncode: raise RuntimeError(' '.join(map(str, a))[:300] + '\n' + (r.stderr or b'').decode('utf8', 'replace')[-1500:])
    return r.stdout
def main(tree, rompath, cc):
    R = rom(rompath); T = Path(os.path.abspath(tree)); os.chdir(T); B = Path('build/us_pc'); X = Path('tools'); jobs = ThreadPoolExecutor(max(2, min(8, (os.cpu_count() or 4) - 2))); tmp = Path(tempfile.mkdtemp(prefix='castle')); env = dict(os.environ, PYTHONUTF8='1')
    say = lambda s: print(s, flush=True); py = sys.executable
    say('small tools'); list(jobs.map(lambda k: run(*cc, '-O2', '-s', '-w', '-std=gnu99', '-Iinclude', '-Itools', *TOOLS[k][1], *[X / f for f in TOOLS[k][0]], '-o', X / (k + '.exe'), '-lm'), TOOLS))
    say('pictures and sounds from the ROM'); M = json.loads(re.sub(r'/\*.*?\*/|^\s*//.*$', '', Path('assets.json').read_text(), flags=re.S | re.M)); M.pop('@comment', None); todo = defaultdict(list)
    for a, d in M.items():
        if a.startswith('@') or 'us' not in d[-1] or Path(a).is_file(): continue
        p = d[-1]['us']; todo[None if len(p) == 1 else p[0]].append((a, p[-1], d[-2], d[:-2]))
    def picture(q):
        n, (a, data, meta) = q; t = tmp / f'{n}.bin'; t.write_bytes(data); Path(a).parent.mkdir(parents=True, exist_ok=True)
        if a.startswith(('textures/skyboxes/', 'levels/ending/cake')): run(X / 'skyconv.exe', '--type', 'sky' if 'skyboxes' in a else 'cake-eu' if 'eu' in a else 'cake', '--combine', t, a)
        elif a.endswith('.png'): run(X / 'n64graphics.exe', '-e', t, '-g', a, '-f', a.split('.')[-2], '-w', meta[0], '-h', meta[1])
        else: Path(a).write_bytes(data)
        t.unlink()
    P = []
    for k, L in todo.items():
        if k == '@sound': continue
        im = R if k is None else mio0(R, k); P += [(a, im[p:p + n], meta) for a, p, n, meta in L]
    list(jobs.map(picture, enumerate(P)))
    if todo.get('@sound'):
        for k in ('ctl', 'tbl'): n, at = M[f'@sound {k} us']; at = at['us'][0]; (tmp / k).write_bytes(R[at:at + n])
        L = [f'{a}:{p}' for a, p, _, _ in todo['@sound']]; [Path(a.rsplit(':', 1)[0]).parent.mkdir(parents=True, exist_ok=True) for a in L]
        for i in range(0, len(L), 100): run(py, X / 'disassemble_sound.py', tmp / 'ctl', tmp / 'tbl', '--only-samples', *L[i:i + 100], env=env)
    say('pictures as code')
    def inc(p, data): p.parent.mkdir(parents=True, exist_ok=True); p.write_bytes(b''.join(b'0x%X,' % v for v in data) + b'\n')
    def asc(f):
        o = B / f.with_suffix(''); o.parent.mkdir(parents=True, exist_ok=True); run(X / 'n64graphics.exe', '-i', o, '-g', f, '-f', f.name.split('.')[-2]); inc(o.with_name(o.name + '.inc.c'), o.read_bytes())
    list(jobs.map(asc, [f for d in ('actors', 'levels', 'textures') for f in Path(d).glob('**/*.png') if re.search(r'\.(rgba16|rgba32|ia1|ia4|ia8|ia16|i4|i8)\.png$', f.name)]))
    (B / 'levels/ending').mkdir(parents=True, exist_ok=True); run(X / 'skyconv.exe', '--type', 'cake', '--split', 'levels/ending/cake.png', B / 'levels/ending')
    say('sounds'); S = B / 'sound'
    def sample(f):
        t = (B / f).with_suffix('.table'); t.parent.mkdir(parents=True, exist_ok=True); t.write_bytes(run(X / 'aiff_extract_codebook.exe', f)); run(X / 'vadpcm_enc.exe', '-c', t, f, t.with_suffix('.aifc'))
    list(jobs.map(sample, Path('sound/samples').glob('**/*.aiff'))); small = ['--endian', 'little', '--bitwidth', '64']; (S / 'sequences').mkdir(parents=True, exist_ok=True)
    obj = tmp / 'seq.o'; run(*cc, '-c', '-x', 'assembler', '-I', 'include', '-I', B, '-Wa,--defsym,VERSION_US=1', 'sound/sequences/00_sound_player.s', '-o', obj); player = S / 'sequences/00_sound_player.m64'; player.write_bytes(rodata(obj.read_bytes()))
    seqs = [player] + sorted(Path('sound/sequences/us').glob('*.m64')); A = X / 'assemble_sound.py'
    run(py, A, B / 'sound/samples/', 'sound/sound_banks/', S / 'sound_data.ctl', S / 'sound_data.tbl', *DEF, *small, env=env); run(py, A, '--sequences', S / 'sequences.bin', S / 'bank_sets', 'sound/sound_banks/', 'sound/sequences.json', *seqs, *DEF, *small, env=env)
    for f in ('sound_data.ctl', 'sound_data.tbl', 'sequences.bin', 'bank_sets'): inc(S / (f + '.inc.c'), (S / f).read_bytes())
    say('texts and moves'); I = B / 'include'; I.mkdir(parents=True, exist_ok=True); (B / 'text/us').mkdir(parents=True, exist_ok=True); (B / 'assets').mkdir(exist_ok=True); tc = X / 'textconv.exe'
    for a, m in (('text_strings', 'charmap.txt'), ('text_menu_strings', 'charmap_menu.txt'), ('text_options_strings', 'charmap.txt')): run(tc, m, f'include/{a}.h.in', I / f'{a}.h')
    (tmp / 't.i').write_bytes(run(*cc, '-E', *DEF, '-x', 'c', 'text/define_text.inc.c', '-I', 'text/us/').replace(b'\r\n', b'\n')); run(tc, 'charmap.txt', tmp / 't.i', B / 'text/us/define_text.inc.c')
    (I / 'level_headers.h').write_text(''.join(f'#include "{l.strip()}"\n' for l in run(*cc, '-E', '-P', '-x', 'c', '-I', '.', 'levels/level_headers.h.in').decode().splitlines() if l.strip() and not l.startswith('#')), newline='\n')
    (B / 'assets/mario_anim_data.c').write_bytes(run(py, X / 'mario_anims_converter.py', env=env).replace(b'\r\n', b'\n')); (B / 'assets/demo_data.c').write_bytes(run(py, X / 'demo_data_converter.py', 'assets/demo_data.json', *DEF, env=env).replace(b'\r\n', b'\n'))
    (B / 'endian-and-bitwidth').write_bytes(b'--endian little --bitwidth 64\n'); say('done')
def rodata(b):
    """the .rodata of an object file (PE or ELF)"""
    if b[:4] == b'\x7fELF':
        off, = struct.unpack_from('<Q', b, 0x28); es, n, si = struct.unpack_from('<3H', b, 0x3A); H = [struct.unpack_from('<IIQQQQ', b, off + i * es) for i in range(n)]
        return next(b[h[4]:h[4] + h[5]] for h in H if b[H[si][4] + h[0]:].split(b'\0', 1)[0] == b'.rodata')
    n, = struct.unpack_from('<H', b, 2)
    for i in range(n):
        h = b[20 + i * 40:60 + i * 40]
        if h[:8].rstrip(b'\0') == b'.rodata': size, at = struct.unpack_from('<II', h, 16); return b[at:at + size]
    raise RuntimeError('no .rodata')
if __name__ == '__main__': main(sys.argv[1], sys.argv[2], sys.argv[3:])
