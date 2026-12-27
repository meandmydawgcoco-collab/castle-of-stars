"""warm.py: starts the finished game once, unseen, so that its shaders are made before the first play (build.py, warm). Alone: warm.py <the game's folder>"""
import ctypes,os,re,shutil,subprocess,sys,time; from pathlib import Path
STAGE = 'PeachWorldHomeStage'; MOST = 420          # seconds, all in all
SEEN = ['base', 'sky', 'trees', 'shadows', 'body', 'hud']          # what a picture shows of the choices, one changed at a time
def way(T, k):
    """Mario 64's way in everything but k (and nobody talking over the picture)"""
    keys = re.findall(r'^\s*X\(\w+, "(\w+)"', (T / 'play/options.h').read_text(encoding='utf8'), re.M); return ''.join(f'{n} {int(n in (k, "talk", "title", "camera"))}\n' for n in keys if n != 'textures')
def pictures(W, T, d, F, alive, mark):
    """one start, one choice after the other changed while the game runs, a picture of each for the window with the choices (choices.py): made here, of the player's own game"""
    from PIL import Image; O = d / 'options.txt'; to = W / 'previews'; new = {}
    for i, k in enumerate(SEEN):
        n = O.with_suffix('.new'); n.write_text(way(T, k)); os.replace(n, O); t = time.time(); mark(.55 + .3 * i / len(SEEN), 'pictures of the choices')
        while alive() and time.time() - t < 25:
            time.sleep(.5); L = sorted((f for f in F.glob('frame_?????.png') if f.stat().st_mtime > t + (4 if k != 'hud' else 6)), key=lambda f: f.stat().st_mtime)
            if len(L) > 1: new[k] = Image.open(L[-2]).convert('RGB').resize((512, 288)); break          # (the last one may still be on its way to the disk)
        if k not in new: return
    to.mkdir(exist_ok=True); [im.save(to / f'{k}.png') for k, im in new.items()]
def close(pid):
    """the window's close button; -> how many windows"""
    from ctypes import wintypes as Y; U = ctypes.WinDLL('user32'); H = []; F = ctypes.WINFUNCTYPE(Y.BOOL, Y.HWND, Y.LPARAM)
    def each(h, _):
        d = Y.DWORD(); U.GetWindowThreadProcessId(Y.HWND(h), ctypes.byref(d)); d.value == pid and H.append(h); return True
    U.EnumWindows(F(each), 0); [U.PostMessageW(Y.HWND(h), 0x10, 0, 0) for h in H]; return len(H)
def running(exe):
    """Windows lets nobody write to a program that runs"""
    try: open(exe, 'r+b').close(); return False
    except PermissionError: return True
    except OSError: return False
def run(W, T, mark=lambda *a: None):
    if running(W / 'port/SuperOdysseyRecomp.exe'): return 'The game is open: close it first. (Left out, it will make its shaders while you play.)'          # (two at once would share the save)
    G, d = W / 'port', W / 'build/warm'; own = G / 'sm64_save_file.bin'; kept = own.read_bytes() if own.exists() else None; p = None; F = G / 'build/frames'; mine = not F.exists(); shot = 0
    try:
        F.mkdir(parents=True, exist_ok=True); [f.unlink() for f in F.glob('frame_*.png')]
        shutil.rmtree(d, ignore_errors=True); (d / 'save_0').mkdir(parents=True); (d / 'options.txt').write_text(way(T, 'base') + 'textures ' + str(int((G / 'mods/SM64-Render96').is_dir())) + '\n'); [shutil.copy(f, d / 'save_0') for f in (T / 'play/start').glob('*.bin')]          # (a save of its own: the player's stays out of this)
        if (W / 'save/settings.ini').exists(): shutil.copy(W / 'save/settings.ini', d)
        e = {k: v for k, v in os.environ.items() if not k.startswith(('ODYSSEY_', 'SM64_'))}
        e.update(ODYSSEY_DATA_ROOT=str(G), ODYSSEY_SAVE_DIR=str(d), ODYSSEY_SETTINGS=str(d / 'settings.ini'), ODYSSEY_EXTENDED_MEMORY='1', ODYSSEY_NO_CONFIG='1', ODYSSEY_NO_UPDATE_CHECK='1', ODYSSEY_PREPARE='0', ODYSSEY_HIDDEN='1', ODYSSEY_NO_AUDIO='1', ODYSSEY_NO_USER_INPUT='1', ODYSSEY_DISCORD='0', ODYSSEY_WARP=STAGE + '@1200', CASTLE_WARM=str(d / 'walk'), CASTLE_OPTIONS=str(d / 'options.txt'), ODYSSEY_WINDOW='1280x720', ODYSSEY_SCREENSHOT_EVERY='60', ODYSSEY_SCREENSHOT_FROM='1500')
        cache = G / 'cache/vk_pipelines.bin'; size = cache.stat().st_size if cache.exists() else 0; t0 = time.time(); there = still = 0; was = -1
        with open(d / 'log.txt', 'wb') as f: p = subprocess.Popen([str(G / 'SuperOdysseyRecomp.exe')], cwd=str(G), env=e, stdin=subprocess.DEVNULL, stdout=f, stderr=subprocess.STDOUT, creationflags=0x08000000)
        while p.poll() is None and time.time() - t0 < MOST:
            time.sleep(1); now = time.time(); L = (d / 'log.txt').read_text(encoding='utf8', errors='replace'); n = re.findall(r'(\d+) made by the driver', L); n = int(n[-1]) if n else 0
            if n != was: was, still = n, now
            if not there and (G / 'castle-log.txt').exists() and (G / 'castle-log.txt').stat().st_mtime > t0 and STAGE + ': ' in (G / 'castle-log.txt').read_text(encoding='utf8', errors='replace'): there = now
            mark(min(.95, .5 * min(1, (now - t0) / 60) + (.45 * min(1, (now - there) / 40) if there else 0)), f'{n} shaders made')
            if there and not shot and now - there > 9:
                shot = 1
                try: pictures(W, T, d, F, lambda: p.poll() is None, mark)
                except Exception as x: print(f'      no pictures of the choices ({type(x).__name__}: {x})')
                (d / 'walk').write_text('1'); there = time.time()          # (now he may look around)
            if there and now - there > 25 and now - still > 9: break          # (quiet for a while)
        if p.poll() is not None: return 'The game ended by itself; it will make its shaders while you play.'
        if not close(p.pid): return 'No window to close; the game will make its shaders while you play.'
        t = time.time()
        while p.poll() is None and time.time() - t < 40: time.sleep(.2)
        if p.poll() is None: return 'The game did not close; it will make its shaders while you play.'
        return f'{was} shaders made, kept for the first start.' if cache.exists() and cache.stat().st_size >= size and there else 'Nothing was kept; the game will make its shaders while you play.'
    except Exception as x: return f'Left out ({type(x).__name__}: {x}); the game will make its shaders while you play.'
    finally:
        if p and p.poll() is None: p.kill(); p.wait()
        try:
            if (own.read_bytes() if own.exists() else None) == kept: pass
            elif kept is not None: own.write_bytes(kept)
            else: own.unlink()
            [f.unlink() for f in F.glob('frame_*.png')]; mine and F.rmdir()
        except OSError: pass
        shutil.rmtree(d, ignore_errors=True)
if __name__ == '__main__': W = Path(sys.argv[1]).resolve(); print(run(W, W / 'tools', lambda a, b: print(f'{a:.2f} {b}', flush=True)))
