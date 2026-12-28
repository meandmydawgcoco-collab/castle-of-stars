"""window.py: the builder's window. Two things to choose (and one more if wanted), one button, then Play."""
import ctypes, json, os, re, subprocess, sys, threading, time, queue
from pathlib import Path
import tkinter as tk
from tkinter import filedialog, messagebox, ttk
HERE = Path(__file__).resolve().parent; HOME = Path(os.environ.get('CASTLE_HOME') or HERE.parents[1]); KEEP = HOME / 'builder.json'
NAME = 'Castle of Stars ' + (HERE / 'version.txt').read_text().strip() if (HERE / 'version.txt').is_file() else 'Castle of Stars'          # (in every title, so that a picture of the window tells which version it is)
ASK = [('rom', 'Super Mario 64 ROM (USA)', 'The game file you own: .z64, .n64 or .v64', 'file'),
       ('port', 'Super Odyssey PC Recomp folder', 'Version 1.6.0: the folder with SuperOdysseyRecomp.exe. Leave it empty if you do not have it', 'dir'),
       ('pack', 'Render96 HD texture pack (not needed)', 'If you have its ZIP: sharper pictures, switched on and off under Choices. Leave it empty otherwise', 'zip')]
TAKES = {'Getting ready': 2, 'Fetching': 12, 'Reading your ROM': 150, 'Reading your Odyssey': 28, 'Taking the levels': 290, 'Walking': 470, 'Playing': 130, 'Building the levels for': 700, 'Building the levels with': 400, 'Putting': 40, 'Warming': 110}          # seconds on our PC while it was busy: only how the steps compare matters, for the bar
def span(t): t = int(t); return f'{t // 3600} h {t % 3600 // 60:02} min' if t >= 3600 else f'{t // 60} min' if t >= 60 else 'less than a minute'
def awake(on):          # no sleep in the middle of a build
    try: ctypes.windll.kernel32.SetThreadExecutionState(0x80000001 if on else 0x80000000)
    except Exception: pass
class App:
    def __init__(s):
        s.t = tk.Tk(); s.t.title(NAME); s.t.resizable(False, False); f = ttk.Frame(s.t, padding=18); f.grid(); s.v = {}; s.q = queue.Queue(); s.p = None
        try: old = json.loads(KEEP.read_text(encoding='utf8'))
        except Exception: old = {}
        ttk.Label(f, text='Castle of Stars', font=('Segoe UI', 20, 'bold')).grid(columnspan=2, sticky='w'); ttk.Label(f, text='Builds the game on this PC from your own two games. Nothing is sent anywhere.\nMario 64\'s program code is fetched from GitHub once (about 11 MB).').grid(columnspan=2, sticky='w', pady=(0, 10))
        s.fetch = False; s.game = old.get('game', '')          # (the player's own Odyssey folder, only asked for when no unpacked one is found)
        for k, name, hint, kind in ASK:
            ttk.Label(f, text=name, font=('Segoe UI', 10, 'bold')).grid(columnspan=2, sticky='w', pady=(8, 0)); ttk.Label(f, text=hint, foreground='#666').grid(columnspan=2, sticky='w'); s.v[k] = tk.StringVar(value=old.get(k, ''))
            r = f.grid_size()[1]; ttk.Entry(f, textvariable=s.v[k], width=74).grid(row=r, column=0, sticky='we'); ttk.Button(f, text='Choose...', command=lambda k=k, n=name, d=kind: s.choose(k, n, d)).grid(row=r, column=1, padx=(6, 0))
        r = f.grid_size()[1]; s.bar = ttk.Progressbar(f, maximum=1000); s.bar.grid(row=r, columnspan=2, sticky='we', pady=(16, 4)); s.now = tk.StringVar(value='Ready. The build takes 15 to 45 minutes, depending on the PC, and needs 6 GB of free space.'); ttk.Label(f, textvariable=s.now, wraplength=560).grid(columnspan=2, sticky='w'); s.time = tk.StringVar(); ttk.Label(f, textvariable=s.time, foreground='#666').grid(columnspan=2, sticky='w'); s.all = []; s.step = 0; s.part = 0.; s.what = ''; s.t0 = 0
        b = ttk.Frame(f); b.grid(columnspan=2, sticky='e', pady=(12, 0)); s.make = ttk.Button(b, text='Build', command=s.build); s.make.grid(row=0, column=0, padx=6); s.pick = ttk.Button(b, text='Choices', command=s.choices); s.pick.grid(row=0, column=1, padx=6); s.play = ttk.Button(b, text='Play', command=s.start); s.play.grid(row=0, column=2); s.t.protocol('WM_DELETE_WINDOW', s.quit); s.state()
    def choices(s): subprocess.Popen([sys.executable, str(HERE / 'choices.py')], cwd=HOME, env=dict(os.environ, CASTLE_HOME=str(HOME)))
    def state(s): s.pick['state'] = 'normal' if (HOME / 'port').is_dir() and not s.p else 'disabled'; s.play['state'] = 'normal' if (HOME / 'Play Castle of Stars.exe').is_file() and not s.p else 'disabled'; s.make['state'] = 'disabled' if s.p else 'normal'
    def choose(s, k, n, kind):
        x = filedialog.askopenfilename(title=n, filetypes=[('ZIP file', '*.zip')] if kind == 'zip' else [('Nintendo 64 ROM', '*.z64 *.n64 *.v64'), ('All files', '*.*')]) if kind != 'dir' else filedialog.askdirectory(title=n)
        if x:
            s.v[k].set(os.path.normpath(x))
    def build(s):
        for k, name, _, _ in ASK:
            if k == 'rom' and not s.v[k].get().strip(): return messagebox.showinfo(NAME, f'Please choose this first:\n{name}')
        KEEP.write_text(json.dumps(dict({k: v.get() for k, v in s.v.items()}, game=s.game)), encoding='utf8'); s.bar['value'] = 0; s.now.set('Checking your files ...'); s.time.set(''); s.last = []; s.step = 0; s.part = 0.; s.what = ''; s.t0 = time.time(); s.all = [v for k, v in TAKES.items() if k != 'Building the levels with' or s.v['pack'].get().strip()]; awake(1)
        s.p = subprocess.Popen([str(Path(sys.executable).with_name('python.exe')), '-u', str(HERE / 'build.py'), str(HOME), *(s.v[k].get().strip() for k in ('rom', 'port')), *(['--pack', s.v['pack'].get().strip()] if s.v['pack'].get().strip() else []), *(['--game', s.game] if s.game else []), *(['--fetch-port'] if s.fetch else [])], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, creationflags=0x08000000, env=dict(os.environ, PYTHONUTF8='1')); s.fetch = False; s.state()
        threading.Thread(target=lambda: ([s.q.put(l.decode('utf8', 'replace').rstrip()) for l in s.p.stdout], s.q.put(None)), daemon=True).start(); s.t.after(100, s.look)
    def look(s):
        while not s.q.empty():
            l = s.q.get()
            if l is None:
                code = s.p.wait(); s.p = None; s.state(); awake(0); s.time.set('' if code else 'It took ' + span(time.time() - s.t0) + '.')
                if code:
                    t = '\n'.join(s.last); t = t.split('STOPPED: ', 1)[-1][-1500:]; s.now.set('It stopped. Your own files were not changed.')
                    if t.startswith('NO ODYSSEY: '): return s.odyssey(t[12:])
                    if t.startswith('NO PORT: '): return s.port(t[9:])
                    messagebox.showerror(NAME, t)
                else: s.bar['value'] = 1000; s.now.set('Finished. Press Play. Next time you can start "Play Castle of Stars.exe" right away.')
                return
            m = re.match(r'@ ([\d.]+) ?(.*)', l)
            if m: s.part = max(s.part, float(m[1])); s.what = m[2]; s.step or (s.what and s.now.set(s.what + '. This is done once.')); continue
            s.last.append(l); m = re.match(r'\[(\d+)/(\d+)\] (.*?)(?: \.\.\.)?$', l)
            if m: s.step = int(m[1]); s.of = int(m[2]); s.name = m[3]; s.part = 0.; s.what = ''
        if s.step:
            a = s.all; i = min(s.step, len(a)) - 1; p = (sum(a[:i]) + a[i] * s.part) / sum(a); t = time.time() - s.t0; s.bar['value'] = 1000 * p
            s.now.set(f'{100 * p:.0f} %   Step {s.step} of {s.of}: {s.name}' + (f', {s.what}' if s.what else '')); s.time.set(f'Running for {int(t) // 60}:{int(t) % 60:02}' + ((', about ' if t * (1 - p) / p >= 60 else ', ') + span(t * (1 - p) / p) + ' left' if p > .08 else '') + '. Keep the PC plugged in.')
        s.t.after(150, s.look)
    def port(s, t):          # the program it runs on is missing: it can be fetched from its author's page
        if messagebox.askyesno(NAME, t.strip() + '\n\nShall the setup fetch it from its GitHub page (222 MB) and go on by itself? Your other editions stay as they are.\n\nIf you have it somewhere else, press No and choose its folder.'): s.fetch = True; s.build()
    def odyssey(s, t):          # no unpacked game was found: the player shows where theirs is, and the build goes on by itself
        s.game = ''
        if not messagebox.askokcancel(NAME, t.strip() + '\n\nPress OK and choose the folder with your own Super Mario Odyssey 1.4.1: the one that holds the two folders exefs and romfs. It is the same folder you gave Super Odyssey PC Recomp or PowerfulMoon. The setup then unpacks it by itself.'): return
        x = filedialog.askdirectory(title='Your Super Mario Odyssey 1.4.1: the folder with exefs and romfs')
        if x: s.game = os.path.normpath(x); s.build()
    def start(s): subprocess.Popen([str(HOME / 'Play Castle of Stars.exe')], cwd=HOME); s.t.destroy()
    def quit(s):
        if s.p:
            if not messagebox.askyesno(NAME, 'The build is still running. Stop it?'): return
            subprocess.run(['taskkill', '/F', '/T', '/PID', str(s.p.pid)], capture_output=True, creationflags=0x08000000)
        s.t.destroy()
if __name__ == '__main__': App().t.mainloop()
