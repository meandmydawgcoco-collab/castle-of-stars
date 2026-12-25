"""choices.py [--first]: what the player likes, Mario 64's way or Odyssey's, each on its own. Reads the list from options.h and writes mario64-options.txt; the running game takes it over at once."""
import os, re, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent; HOME = Path(os.environ.get('CASTLE_HOME') or HERE.parents[1]); FILE = HOME / 'port/mario64-options.txt'
WHAT = {'sky': 'The original painted skies, or Odyssey\'s.', 'trees': 'Flat trees that turn to you, or full ones.', 'coins': 'Flat spinning coins, or full ones.',
        'moves': 'How Mario runs, jumps and fights.', 'swim': 'How swimming looks. Works with either game\'s moves.',
        'hud': 'The power meter with eight pieces, or Odyssey\'s ring. Eight health either way.', 'talk': 'What signs and characters say.'}
PRESET = ['Just like Mario 64', 'A little nicer', 'More like Odyssey']
def table():
    t = (HERE.parent / 'play/options.h').read_text(encoding='utf8')
    return [(k, label, c.split('|'), [int(a), int(b), int(d)]) for k, label, c, a, b, d in re.findall(r'^\s*X\(\w+, "(\w+)", "([^"]+)", "([^"]+)", (\d), (\d), (\d)\)', t, re.M)]
def read(T):
    v = {k: p[0] for k, _, _, p in T}
    try: old = dict(l.split() for l in FILE.read_text().splitlines() if len(l.split()) == 2)
    except OSError: old = {}
    for k, _, c, _ in T:
        if old.get(k, '').isdigit() and int(old[k]) < len(c): v[k] = int(old[k])
    return v
def write(v):
    n = FILE.with_suffix('.new'); n.write_text(''.join(f'{k} {x}\n' for k, x in v.items())); os.replace(n, FILE)
class Window:
    def __init__(s, first=False):
        import tkinter as tk; from tkinter import ttk
        s.T = table(); s.t = tk.Tk(); s.t.title('Castle of Stars: your choices'); s.t.resizable(False, False); f = ttk.Frame(s.t, padding=18); f.grid(); now = read(s.T)
        ttk.Label(f, text='How do you want to play?', font=('Segoe UI', 18, 'bold')).grid(columnspan=2, sticky='w')
        ttk.Label(f, text='You can change this at any time, also while the game is running.', foreground='#555').grid(columnspan=2, sticky='w', pady=(0, 8))
        b = ttk.Frame(f); b.grid(columnspan=2, sticky='w', pady=(0, 6)); s.set = [ttk.Button(b, text=n, command=lambda i=i: s.preset(i)) for i, n in enumerate(PRESET)]; [x.grid(row=0, column=i, padx=(0, 6)) for i, x in enumerate(s.set)]
        s.v = {}
        for k, label, c, _ in s.T:
            r = f.grid_size()[1]; ttk.Label(f, text=label, font=('Segoe UI', 10, 'bold')).grid(row=r, column=0, sticky='w', pady=(8, 0), padx=(0, 24)); q = ttk.Frame(f); q.grid(row=r, column=1, sticky='w', pady=(8, 0)); s.v[k] = tk.IntVar(value=now[k])
            for i, n in enumerate(c): ttk.Radiobutton(q, text=n, value=i, variable=s.v[k], command=s.save).grid(row=0, column=i, padx=(0, 14))
            ttk.Label(f, text=WHAT.get(k, ''), foreground='#666').grid(columnspan=2, sticky='w')
        ttk.Button(f, text='Start the game' if first else 'Close', command=s.go if first else s.t.destroy).grid(columnspan=2, sticky='e', pady=(16, 0))
    def preset(s, i): [s.v[k].set(p[i]) for k, _, _, p in s.T]; s.save()
    def save(s): write({k: v.get() for k, v in s.v.items()})
    def go(s): s.save(); subprocess.Popen([str(HOME / 'Play Castle of Stars.exe')], cwd=HOME); s.t.destroy()
if __name__ == '__main__': Window('--first' in sys.argv).t.mainloop()
