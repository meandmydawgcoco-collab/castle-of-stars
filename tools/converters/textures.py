"""textures.py <Render96 pack ZIP> [folder]: the levels once more with the pictures of the player's own texture pack -> build/pack/romfs, only the files that differ from build/world (the mod folder SM64-Render96, which goes before ours).
In parts side by side, put together in the order of the levels: a model that several levels share comes from the first of them, as in one go"""
import os, re, shutil, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent; ROOT = HERE.parents[1]; OLD = ROOT / 'build/world/romfs'
if __name__ == '__main__':
    pack = Path(sys.argv[1]).resolve(); assert pack.is_file(), f'{pack} is not there'
    TOP = ROOT / 'build' / (sys.argv[2] if len(sys.argv) > 2 else 'pack'); OUT = TOP / 'romfs'; shutil.rmtree(TOP, ignore_errors=True); OUT.mkdir(parents=True); env = dict(os.environ, SM64_PACK=str(pack))
    r = subprocess.run([sys.executable, str(HERE / 'world.py'), 'none'], capture_output=True, env=env); L = re.findall(r"'(\w+)'", (r.stdout + r.stderr).decode('utf8', 'replace').split('there are', 1)[1])          # (its own list of the levels, in its order)
    N = max(1, min(4, (os.cpu_count() or 2) // 3)); P = [L[len(L) * i // N:len(L) * (i + 1) // N] for i in range(N)]
    J = [subprocess.Popen([sys.executable, str(HERE / 'world.py'), *p], stdout=open(TOP / f'{i}.log', 'wb'), stderr=subprocess.STDOUT, env=dict(env, SM64_OUT=str(TOP / f'{i}/romfs'))) for i, p in enumerate(P)]
    bad = [i for i, j in enumerate(J) if j.wait()]
    if bad: raise SystemExit((TOP / f'{bad[0]}.log').read_text(encoding='utf8', errors='replace')[-1500:])
    for i in reversed(range(N)): shutil.copytree(TOP / f'{i}/romfs/ObjectData', OUT / 'ObjectData', dirs_exist_ok=True); shutil.rmtree(TOP / str(i)); (TOP / f'{i}.log').unlink()
    subprocess.run([sys.executable, str(HERE / 'title.py'), TOP.name], check=True, stdout=subprocess.DEVNULL, env=env)
    same = new = 0; extra = []
    for f in [f for f in OUT.rglob('*') if f.is_file()]:
        o = OLD / f.relative_to(OUT)
        if not o.exists(): extra.append(f.name)
        if o.exists() and o.stat().st_size == f.stat().st_size and o.read_bytes() == f.read_bytes(): f.unlink(); same += 1
        else: new += 1
    print(f'{new} files with new pictures, {sum(f.stat().st_size for f in OUT.rglob("*") if f.is_file()) >> 20} MB; {same} the same left out; not in the plain set: {extra[:5]}')
