"""choices.py [--first]: what the player likes, Mario 64's way or Odyssey's, each on its own. Reads the list from options.h and writes mario64-options.txt; the running game takes it over at once."""
import os, re, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent; HOME = Path(os.environ.get('CASTLE_HOME') or HERE.parents[1]); FILE = HOME / 'port/mario64-options.txt'
WHAT = {'sky': 'The original painted skies, or Odyssey\'s.', 'trees': 'Flat trees that turn to you, or full ones.', 'coins': 'Flat spinning coins, or full ones.',
        'moves': 'How Mario runs, jumps and fights.', 'body': 'With Odyssey\'s moves, Mario 64 takes over for talks, cannons, punches and carrying, in his old body. Or Odyssey\'s Mario is seen all the time.', 'costume': 'With Odyssey\'s moves. He changes at the next door or level.', 'slides': 'Odyssey\'s Mario hardly slides on them, and loses the race against the penguin.', 'float': 'What Odyssey\'s Mario does in the water when you let go of everything.', 'swim': 'How swimming looks. Works with either game\'s moves.',
        'music': 'Your files go into the folder "My music", beside the folder "port". The READ ME in it says which name belongs to which tune.',
        'hud': 'The power meter with eight pieces, or Odyssey\'s ring. Eight health either way.', 'talk': 'What signs and characters say.', 'textures': 'The original pictures, or those of your Render96 pack.',
        'belly': "Slopes and dives with Odyssey's moves: he slides on his belly as in Mario 64.", 'steer': 'How much the stick does while he slides.', 'far': 'Mario 64 hides coins and enemies that are far away.', 'stay': 'Out of the painting, the level again from its start, or straight on for the next star from where he stands. Exit Course is in the pause menu.', 'dance': 'The little scene when he takes a star.', 'throw': "With Odyssey's moves: Y throws Cappy.", 'hold': 'Longer makes it easier to jump off him in midair.', 'pound': 'Time to press Y for a roll before Cappy is thrown.', 'dive': 'How he goes into a painting.', 'guide': 'A golden arrow over his head points to the star, the red coins or the coins.', 'air': 'How he runs out of breath.', 'cap': "With Odyssey's moves: any cap with any outfit.", 'shadows': 'A round spot under everybody, or real shadows.', 'sound': 'Whose sounds Mario and the world make.', 'camera': "Lakitu's camera as in 1996, or one you turn freely.", 'title': 'The name of the star when a level begins.', 'select': 'The page with the stars before a level.', 'page': 'Course, coins and "saved" after a star.', 'cappy': "Cappy's tips in the corner."}
SHOTS = HOME / 'previews'          # (taken by warm.py in the player's own game: base.png is Mario 64's way, sky.png the same place with only the sky changed)
PRESET = ['Just like Mario 64', 'A little nicer', 'More like Odyssey']
def table():
    t = (HERE.parent / 'play/options.h').read_text(encoding='utf8')
    return [(k, label, c.split('|'), [int(a), int(b), int(d)]) for k, label, c, a, b, d in re.findall(r'^\s*X\(\w+, "(\w+)", "([^"]+)", "([^"]+)", (\d), (\d), (\d)\)', t, re.M) if k != 'textures' or any((HOME / 'port/mods' / n).is_dir() for n in ('SM64-Render96', '.SM64-Render96'))]
def read(T):
    v = {k: p[0] for k, _, _, p in T}
    try: old = dict(l.split() for l in FILE.read_text().splitlines() if len(l.split()) == 2)
    except OSError: old = {}
    for k, _, c, _ in T:
        if old.get(k, '').isdigit() and int(old[k]) < len(c): v[k] = int(old[k])
    if old and 'onward' not in old and v.get('moves') and not v.get('stay'): v['stay'] = 2          # (Odyssey's way since 0.3.15, as in options.h)
    return v
def write(v):
    n = FILE.with_suffix('.new'); n.write_text(''.join(f'{k} {x}\n' for k, x in v.items()) + 'onward 1\n'); os.replace(n, FILE)
class Window:
    def __init__(s, first=False):
        import tkinter as tk; from tkinter import ttk
        s.T = table(); s.t = tk.Tk(); s.t.title('Castle of Stars: your choices'); now = read(s.T)
        # the button stands at the bottom whatever the screen; what does not fit above it is scrolled (handhelds: 1080 lines at 150 %)
        foot = ttk.Frame(s.t, padding=(18, 8, 18, 12)); foot.pack(side='bottom', fill='x'); go = ttk.Button(foot, text='Start the game' if first else 'Close', command=s.go if first else s.t.destroy); go.pack(side='right', ipadx=14, ipady=4)
        s.hot = ttk.Button(foot, text='Warm up again', command=s.warm); s.hot.pack(side='left', ipadx=8, ipady=4); s.says = ttk.Label(foot, text='Does it stutter since a new graphics driver? This takes a minute or two.', foreground='#666'); s.says.pack(side='left', padx=10); ttk.Separator(s.t).pack(side='bottom', fill='x')
        s.c = tk.Canvas(s.t, highlightthickness=0, background=ttk.Style().lookup('TFrame', 'background') or 'SystemButtonFace'); bar = ttk.Scrollbar(s.t, command=s.c.yview); s.c.configure(yscrollcommand=bar.set); s.c.pack(side='left', fill='both', expand=True)
        f = ttk.Frame(s.c, padding=(18, 14, 18, 6)); s.c.create_window(0, 0, window=f, anchor='nw')
        ttk.Label(f, text='How do you want to play?', font=('Segoe UI', 18, 'bold')).grid(columnspan=2, sticky='w')
        ttk.Label(f, text='You can change this at any time, also while the game is running.', foreground='#555').grid(columnspan=2, sticky='w', pady=(0, 8))
        b = ttk.Frame(f); b.grid(columnspan=2, sticky='w', pady=(0, 6)); s.set = [ttk.Button(b, text=n, command=lambda i=i: s.preset(i)) for i, n in enumerate(PRESET)]; [x.grid(row=0, column=i, padx=(0, 6)) for i, x in enumerate(s.set)]
        s.v = {}; s.pics = {p.stem: tk.PhotoImage(file=str(p)) for p in SHOTS.glob('*.png')} if (SHOTS / 'base.png').is_file() else {}; s.look = ttk.Frame(s.t, padding=(4, 14, 18, 6))
        for k, label, c, _ in s.T:
            r = f.grid_size()[1]; ttk.Label(f, text=label, font=('Segoe UI', 10, 'bold')).grid(row=r, column=0, sticky='w', pady=(8, 0), padx=(0, 24)); q = ttk.Frame(f); q.grid(row=r, column=1, sticky='w', pady=(8, 0)); s.v[k] = tk.IntVar(value=now[k])
            if len(c) > 5:          # (the outfits: a list to pull down)
                x = ttk.Combobox(q, values=c, state='readonly', width=26, height=20); x.current(now[k]); x.grid(row=0, column=0); x.bind('<<ComboboxSelected>>', lambda e, k=k: (s.v[k].set(e.widget.current()), s.save())); x.bind('<MouseWheel>', lambda e: 'break')          # (the wheel scrolls the window, it dresses nobody)
            else:
              for i, n in enumerate(c):
                x = ttk.Radiobutton(q, text=n, value=i, variable=s.v[k], command=s.save); x.grid(row=0, column=i, padx=(0, 14))
                if k in s.pics: [x.bind(e, lambda _, k=k: s.show(k)) for e in ('<Enter>', '<FocusIn>')]
            if k in WHAT: ttk.Label(f, text=WHAT[k], foreground='#666').grid(columnspan=2, sticky='w')
        if s.pics:
            s.names = [ttk.Label(s.look, font=('Segoe UI', 10, 'bold')) for _ in range(2)]; s.sees = [ttk.Label(s.look) for _ in range(2)]; [(a.pack(anchor='w', pady=(6, 2)), b.pack(anchor='w')) for a, b in zip(s.names, s.sees)]
            s.t.update_idletasks(); wide = int(os.environ.get('CASTLE_WIDE') or s.t.winfo_screenwidth()) - f.winfo_reqwidth() - 50          # (scroll bar, frame)
            if wide < 512: s.pics = {k: p.subsample(2) for k, p in s.pics.items()}          # (handhelds: half as big)
            s.show(next(k for k, *_ in s.T if k in s.pics))
            if wide >= 256: s.look.pack(side='right', fill='y', before=s.c)
        s.t.update_idletasks(); w, h = f.winfo_reqwidth(), f.winfo_reqheight(); room = int(os.environ.get('CASTLE_SCREEN') or s.t.winfo_screenheight()) * 9 // 10 - 80 - foot.winfo_reqheight(); s.fits = h <= room          # (title bar and task bar stay free)
        s.c.configure(width=w, height=min(h, room), scrollregion=(0, 0, w, h))
        if not s.fits: bar.pack(side='right', fill='y'); s.t.bind('<MouseWheel>', lambda e: s.c.yview_scroll(-1 if e.delta > 0 else 1, 'units')); s.c.configure(yscrollincrement=40)
        s.t.update_idletasks(); s.t.geometry(f'+{max(0, (s.t.winfo_screenwidth() - s.t.winfo_reqwidth()) // 2)}+{max(0, (s.t.winfo_screenheight() - s.t.winfo_reqheight()) // 2 - 40)}'); s.t.resizable(False, True); go.focus_set(); s.t.bind('<Return>', lambda e: go.invoke())
    def show(s, k):
        """the same place with this choice one way and the other"""
        label, c = next((l, c) for a, l, c, _ in s.T if a == k)
        for i, p in enumerate(('base', k)): s.names[i].configure(text=f'{label}: {c[i]}'); s.sees[i].configure(image=s.pics[p])
    def warm(s):
        """the Setup's last step once more: a new graphics driver throws the kept shaders away"""
        import threading; s.hot.state(['disabled']); s.now = 'Starting ...'; s.done = 0
        def work():
            try: import warm; s.now = warm.run(HOME, HOME / 'tools', lambda a, b='': setattr(s, 'now', f'{a * 100:.0f} %  {b}'))
            except Exception as x: s.now = f'That did not work: {x}'
            s.done = 1
        def look():
            s.says.configure(text=s.now)
            if s.done: s.hot.state(['!disabled'])
            else: s.t.after(300, look)
        threading.Thread(target=work, daemon=True).start(); look()
    def preset(s, i): [s.v[k].set(p[i]) for k, _, _, p in s.T if k not in ('costume', 'cap', 'music')]; s.save()
    def save(s): write({k: v.get() for k, v in s.v.items()})
    def go(s):
        s.save()
        if not os.environ.get('CASTLE_STARTED'): subprocess.Popen([str(HOME / 'Play Castle of Stars.exe')], cwd=HOME)          # (else the program that opened us goes on by itself)
        s.t.destroy()
if __name__ == '__main__': Window('--first' in sys.argv).t.mainloop()
