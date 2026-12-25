"""a session of the core by itself"""
import ctypes as C, sys, time, collections
sys.stdout.reconfigure(line_buffering=True); D = C.CDLL(__import__('os').environ.get('SM64_CORE') or str(__import__('pathlib').Path(__file__).resolve().parents[2] / 'external/core/sm64core.dll'))
class Piece(C.Structure): _fields_ = [('dl', C.c_ushort), ('layer', C.c_short), ('obj', C.c_int), ('nth', C.c_int), ('flat', C.c_int), ('m', C.c_float * 12)]
class Follow(C.Structure): _fields_ = [('on', C.c_int)] + [(n, C.c_float) for n in 'x y z vx vy vz yaw'.split()] + [('action', C.c_uint), ('punch', C.c_int), ('swim', C.c_int), ('pitch', C.c_float)]
class Pad(C.Structure): _fields_ = [('buttons', C.c_ushort), ('x', C.c_byte), ('y', C.c_byte), ('camyaw', C.c_float)]
class State(C.Structure): _fields_ = [(n, C.c_int) for n in 'level area act hurt bounced dialog coins stars health lives warp'.split()] + [(n, C.c_float) for n in 'x y z yaw vy vf'.split()] + [('action', C.c_uint), ('pushed', C.c_int), ('busy', C.c_int), ('pitch', C.c_float), ('door', C.c_int)]
class Solid(C.Structure): _fields_ = [('obj', C.c_int), ('shape', C.c_char_p), ('m', C.c_float * 12)]
def solids(): o = C.POINTER(Solid)(); n = D.core_solids(C.byref(o)); return [o[i] for i in range(n)]
D.core_touch.argtypes = [C.POINTER(C.c_float)]; D.core_dl.restype = C.c_char_p; D.core_place.argtypes = [C.c_float] * 3
def tick(F=None, P=None):
    F = F or Follow(); P = P or Pad(); o = C.POINTER(Piece)(); s = State(); n = D.core_tick(C.byref(F), C.byref(P), C.byref(o), C.byref(s)); return [o[i] for i in range(n)], s
def who(i): n = C.c_char_p(); d = C.c_void_p(); a = D.core_solid(i, C.byref(d), C.byref(n)); return n.value.decode(), a, d.value
if __name__ == '__main__':
    t = time.time(); print('start', D.core_start(b'.'), round(time.time() - t, 2), 's'); t = time.time(); print('go', D.core_go(24, 1, 1), round(time.time() - t, 2), 's')
    t = time.time(); [tick() for _ in range(300)]; print('300 steps', round(time.time() - t, 3), 's'); p, s = tick(); print(s.x, s.y, s.z, hex(s.action), len(p), 'pieces')
    for (o, d), n in sorted(collections.Counter((who(q.obj)[0], D.core_dl(q.dl).decode()) for q in p).items()): print(n, o, d)
    # Odyssey's Mario stomps on the king
    F = Follow(on=1, x=0, y=3584, z=560, yaw=180, action=0x0C400201); last = None; phase = 0; t0 = 0
    for i in range(2500):
        p, s = tick(F); k = next((q for q in p if who(q.obj)[0] == 'bhvWhompKingBoss'), None)
        if k: down = k.m[4] < .2; v = (round(k.m[9] / 100), round(k.m[10] / 60), round(k.m[11] / 100), s.dialog, s.busy, down)
        else: v = 'gone'; down = False
        if v != last and (i % 10 == 0 or last == 'gone' or v == 'gone' or s.dialog >= 0): print(i, v, 'hurt', s.hurt, 'bounced', s.bounced); last = v
        if s.hurt or s.bounced or s.pushed: print(i, 'HURT', s.hurt, 'bounced', s.bounced, 'pushed', s.pushed)
        # the king down: over him, then a ground pound
        if down and phase == 0: phase = 1; t0 = i
        if phase == 1 and i - t0 > 12: F = Follow(on=1, x=k.m[9] + k.m[6] * 0 , y=3584 + 500 - 50 * (i - t0 - 12), z=k.m[11] + 200, vy=-50, yaw=180, action=0x008008A9); 
        if phase == 1 and F.y < 3584 + 200 and i - t0 > 12: F.y = 3584 + 190; F.action = 0x0080023C; F.vy = -1; phase = 2; t0 = i
        if phase == 2 and i - t0 > 40: phase = 0 if not down else 2; F = Follow(on=1, x=0, y=3584, z=560, yaw=180, action=0x0C400201) if not down else F
        if v == 'gone' and phase < 3: phase = 3; print('stars', [(who(q.obj)[0], [round(x) for x in q.m[9:]]) for q in p if 'tar' in who(q.obj)[0]])
