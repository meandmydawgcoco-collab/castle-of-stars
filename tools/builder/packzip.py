"""packzip.py <out.zip> [<folder with tools, README.md, recomplauncher.json>]: the same download for RecompLauncher: no setup to run, one program that builds (--prepare) and plays. pack.py says what goes in, and refuses anything of the games."""
import subprocess, sys, tempfile, zipfile
from pathlib import Path
sys.path.insert(0, sys.argv[3] if len(sys.argv) > 3 else str(Path(__file__).parent)); import pack
S = Path(sys.argv[2]) if len(sys.argv) > 2 else pack.ROOT; F = {}
for n, p in pack.F.items():
    if n.startswith('tools/') or '/' not in n: p = S / n if (S / n).is_file() else S / 'public' / n
    if p.is_file(): F[n] = p
    elif not n.startswith('tools/'): sys.exit(n + ' is missing')
for n in ('tools/builder/launcher.py',): F[n] = S / n
F['recomplauncher.json'] = S / 'recomplauncher.json' if (S / 'recomplauncher.json').is_file() else S / 'public/recomplauncher.json'
with tempfile.TemporaryDirectory() as d:
    x = Path(d) / 'c.exe'; subprocess.run([str(pack.ROOT / 'external/cc/small/bin/gcc.exe'), '-O2', '-w', '-static', '-municode', '-mwindows', str(S / 'tools/play/play.c'), '-o', str(x)], check=True, env={'PATH': str(pack.ROOT / 'external/cc/small/bin') + ';' + __import__('os').environ['PATH'], 'TEMP': d, 'TMP': d})
    F['Castle of Stars.exe'] = x
    with zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for n in sorted(F): z.write(F[n], n)
print(len(F), 'files ->', Path(sys.argv[1]).stat().st_size >> 20, 'MB')
