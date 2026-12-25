"""eyerokfight.py: plays the fight with the pyramid's two stone hands in the core alone (wakes them, punches each open eye); each(pieces) is called every step"""
def fight(T, each=lambda p: None, say=lambda *a: None):
    D = T.D; F = lambda x, z, punch=0: T.Follow(on=1, x=x, y=-1534, z=z, yaw=180, action=0x00800380 if punch else 0x0C400201, punch=punch); x, z, punch = 0., -3300., 0; talked = -1; gone = 0
    for i in range(9000):
        p, s = T.tick(F(x, z, punch)); each(p)
        if s.dialog >= 0 and s.dialog != talked: talked = s.dialog; say(i, 'says', talked)
        if D.core_stars() if hasattr(D, 'core_stars') else 0: say(i, 'the star is out'); return True
        E = [q for q in p if D.core_dl(q.dl).decode().endswith('0500C908') and abs(q.m[10] + 1534) < 8]; hands = {q.obj for q in p if T.who(q.obj)[0] == 'bhvEyerokHand'}; gone = gone + 1 if i > 300 and not hands else 0          # (a hand lying open: the palm on the ground, the eye out)
        if gone > 400: return False
        if s.hurt: say(i, 'hurt', s.hurt)
        if i < 60: continue
        q = E and E[0]; near = near + 1 if q else 0
        if near > 8: x, z, punch = q.m[9], q.m[11] + 190 - 3 * (near % 30), int(near % 12 < 6)
        else: x, z, punch = 0., -2950., 0
    return False
if __name__ == '__main__':
    import coretest as T; print(T.D.core_start(b'.'), T.D.core_go(8, 3, 1)); p, s = T.tick(); print('in', s.level, s.area, s.x, s.y, s.z, hex(s.action)); print(fight(T, say=print))
