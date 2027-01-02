"""plain.py: a path in plain letters for the C compiler. Its assembler knows only the letters of the PC's own language, and a folder or a user may be called テスト or Иван.
The part with such letters gets a link (a junction) with a plain name, taken away again at the end; what does not need one stays as it is"""
import atexit, hashlib, os, re, threading
LINKS = {}; LOCK = threading.Lock()
def drop():
    for l in LINKS.values():
        try: l and os.rmdir(l)          # (only the link goes: a real folder with something in it cannot be removed this way)
        except OSError: pass
def link(d):
    import _winapi
    for b in (os.environ.get('ProgramData'), os.environ.get('PUBLIC'), os.environ.get('SystemDrive', 'C:') + '\\'):
        if not b or not b.isascii() or ' ' in b: continue
        n = os.path.join(b, 'castle-of-stars-' + hashlib.md5(d.lower().encode('utf8')).hexdigest()[:8])
        try:
            if os.path.lexists(n):
                if os.path.exists(n) and os.path.samefile(n, d): return n
                os.rmdir(n)
            _winapi.CreateJunction(d, n)
            if os.path.samefile(n, d): return n
            os.rmdir(n)
        except OSError: pass
    return ''
def plain(x):
    s = str(x)
    if s.isascii() or not re.match(r'[A-Za-z]:\\', s): return s
    p = s.split('\\'); k = max(i for i, q in enumerate(p) if not q.isascii()); d = '\\'.join(p[:k + 1])
    if not os.path.isdir(d): return s
    with LOCK:
        if d not in LINKS: LINKS or atexit.register(drop); LINKS[d] = link(d)
    return '\\'.join([LINKS[d]] + p[k + 1:]) if LINKS[d] else s
