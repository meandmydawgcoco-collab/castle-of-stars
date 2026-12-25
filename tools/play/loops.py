"""loops.py: makes the song list the game plays from (music/songs.txt).
music/raw/XX.raw: 7 minutes of each tune by the original's own sound engine -> music/original/XX.flac, one round of it
music/remaster/*.mp3: the remasters, as they are; where they go round is found too"""
import numpy as np, subprocess, re, shutil, wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
R = Path(__file__).resolve().parents[2] / 'music'; O = R / 'original'; O.mkdir(parents=True, exist_ok=True); H = 320
# tune: its remaster (the newest where there are two)
TWIN = {'01': 'Star Catch Fanfare', '02': 'Title Theme', '04': 'Inside the Castle Walls', '05': 'Dire, Dire Docks', '06': 'Lethal Lava Land', '07': "Koopa's Theme", '08': 'Snow Mountain', '0A': 'Haunted House', '0B': "Piranha Plant's Lullaby", '0C': 'Cave Dungeon', '0D': 'Course Select',
        '0E': 'Powerful Mario (2022 Update)', '0F': 'Metallic Mario', '11': "Koopa's Road", '13': 'Merry-Go-Round (2022 Update)', '14': 'Race Fanfare', '15': 'Power Star (2022 Update)', '16': 'Stage Boss', '17': 'Koopa Clear', '18': 'Looping Steps', '19': 'Ultimate Koopa', '1A': 'Staff Roll (2022 Update)', '1B': 'Correct Solution', '1C': "Toad's Message", '1D': "Peach's Letter", '1E': 'Opening', '1F': 'Ultimate Koopa Clear', '20': 'Ending Demo', '21': 'File Select'}
def round_(m, lap):
    """(where a round starts, how long it is, how alike) in samples at 32 kHz; lap: seconds that must come twice"""
    F = np.stack([np.abs(np.fft.rfft(m[i:i + 2048] * np.hanning(2048)))[2:200] for i in range(0, len(m) - 2048, H)]); e = (0, 6, 12, 20, 30, 45, 65, 95, 140, 198); B = np.stack([np.log1p(F[:, i:j].sum(1) / 2000) for i, j in zip(e, e[1:])], 1); B -= B.mean(0); N = len(B)
    f = np.fft.rfft(B, 2 * N, axis=0); c = np.fft.irfft((np.abs(f) ** 2).sum(1), 2 * N)[:N]; q = np.cumsum(np.r_[0, (B ** 2).sum(1)]); r = np.array([c[L] / np.sqrt(q[N - L] * (q[N] - q[L])) if 800 < L < N - lap * 100 else 0 for L in range(N)]); top = r.max()
    if top <= 0: return 0, 0, 0
    k = next(L for L in range(N) if r[L] > top - .03 and r[L] == r[max(0, L - 60):L + 60].max())
    d = [(B[i:i + 100] * B[i + k:i + k + 100]).sum() / (np.linalg.norm(B[i:i + 100]) * np.linalg.norm(B[i + k:i + k + 100]) + 1e-9) for i in range(0, N - k - 100, 50)]; first = next((i for i in range(len(d) - 8) if min(d[i:i + 8]) > .8), 0); s = (first + 1) * 50 * H + 16000; W = 32000
    z = [(float(np.corrcoef(m[s:s + W], m[s + L:s + L + W])[0, 1]), L) for L in range(k * H - 1600, k * H + 1600, 2) if s + L + W < len(m)]; return s, max(z)[1] if z else k * H, float(top)
def again(m, L0):
    """the same for a remaster that plays its rounds and fades: the tune's length is about the original's"""
    F = np.stack([np.abs(np.fft.rfft(m[i:i + 2048] * np.hanning(2048)))[2:200] for i in range(0, len(m) - 2048, H)]); e = (0, 6, 12, 20, 30, 45, 65, 95, 140, 198); B = np.stack([np.log1p(F[:, i:j].sum(1) / 2000) for i, j in zip(e, e[1:])], 1); K = L0 // H; best = (0, 0, 0)
    for at in (300, 800, 1500, 2500):
        for w in (3000, 2000, 1200):
            for L in range(int(K * .93), int(K * 1.08)):
                if at + L + w > len(B) - 400: break
                x = B[at:at + w] - B[at:at + w].mean(0); y = B[at + L:at + L + w] - B[at + L:at + L + w].mean(0); r = (x * y).sum() / (np.linalg.norm(x) * np.linalg.norm(y) + 1e-9); best = max(best, (float(r), at, L))
    r, at, k = best
    if not r: return 0, 0, 0
    s = at * H + 32000; z = [(float(np.corrcoef(m[s:s + 32000], m[s + L:s + L + 32000])[0, 1]), L) for L in range(k * H - 1600, k * H + 1600, 2) if s + L + 32000 < len(m)]; return s, max(z)[1] if z else k * H, r
def one(f):
    a = np.fromfile(f, np.int16).reshape(-1, 2); m = a.astype(np.float32).mean(1); loud = np.abs(m) > 40; end = len(m) - np.argmax(loud[::-1]); begin = int(np.argmax(loud)); n = f.stem; note = 'ends'
    if end < len(m) - 32000 * 8: a = a[begin:end + 3200]; s = e = 0
    else: s, L, top = round_(m, 60); a = a[begin:s + L]; s, e = s - begin, s - begin + L; note = f'round {L / 32000:.2f} s after {s / 32000:.1f}, alike {top:.3f}'
    if shutil.which('ffmpeg'): x = 'flac'; subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 's16le', '-ar', '32000', '-ac', '2', '-i', '-', '-c:a', 'flac', str(O / f'{n}.flac')], input=a.tobytes())
    else:
        x = 'wav'          # (at a player's: bigger, but nothing more to install)
        with wave.open(str(O / f'{n}.wav'), 'wb') as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(32000); w.writeframes(a.tobytes())
    t = '-', 0, 0
    g = next((x for x in (R / 'remaster').glob('*.mp3') if x.stem.endswith(' - ' + TWIN.get(n, '?'))), None)
    if g:
        m2 = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', str(g), '-ac', '1', '-ar', '32000', '-f', 's16le', '-'], capture_output=True).stdout, np.int16).astype(np.float32); sr = int(subprocess.run(['ffprobe', '-v', 'error', '-show_entries', 'stream=sample_rate', '-of', 'csv=p=0', '-select_streams', 'a', str(g)], capture_output=True, text=True).stdout.strip().strip(',') or 48000)
        t = f'remaster/{g.name}', 0, 0; note += f' | remaster {len(m2) / 32000:.0f} s'
        if e and len(m2) > 32000 * 30:
            s2, L2, top2 = again(m2, e - s)
            if top2 > .85: t = t[0], int(s2 * sr / 32000), int((s2 + L2) * sr / 32000); note += f', round {L2 / 32000:.2f} s after {s2 / 32000:.1f}'
            note += f' ({top2:.3f})'
    print(n, note, flush=True); return f'{n} "original/{n}.{x}" {s} {e} "{t[0]}" {t[1]} {t[2]}\n'
with ThreadPoolExecutor(5) as p: T = list(p.map(one, sorted((R / 'raw').glob('*.raw'))))
(R / 'songs.txt').write_text(''.join(T), encoding='utf8')
