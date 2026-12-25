"""bowserfight.py: plays the first Bowser fight in the core alone (round behind him, the tail, swing, throw into a bomb, the key); each(pieces) is called every step"""
import math, sys, json
from pathlib import Path
def fight(T, each=lambda p: None, say=lambda *a: None, second=False):
    C, D = T.C, T.D; A, B = 0x8000, 0x4000; D.core_find.argtypes = [C.c_char_p, C.POINTER(C.c_float)]; f7 = (C.c_float * 7)(); xyz = (C.c_float * 3)()
    bombs = [(2949, 589, 0), (0, 589, -2949), (0, 589, 2949), (-2949, 589, 0)]; talked = -1
    if second: bombs = [(4, 1329, 3598), (3584, 1329, 0), (0, 1329, -3583), (-3583, 1329, 0)]
    def step(b=0, x=0, y=0): q = T.tick(T.Follow(), T.Pad(buttons=b, x=int(x), y=int(y), camyaw=0.01)); each(q[0]); return q
    def to(tx, tz, b=0, k=80): a = math.atan2(tx - s.x, tz - s.z); return step(b, k * math.sin(a), -k * math.cos(a))
    def bow(): return list(f7) if D.core_find(b'bhvBowser', f7) else None
    p, s = step()
    phase='round'; t=0; last=None; hp=s.health; ang=0; spin=0; py=s.yaw; throws=0
    for i in range(9000):
        K=bow(); t+=1
        if second and s.health<4: D.core_heal()          # (his fire is not what is tested)
        if s.health!=hp: say(i,'health',hp,'->',s.health,'in',phase); hp=s.health
        if K is None: say(i,'he is gone'); break
        if (K[4],K[5])!=last: say(i,'bowser action',K[4],'health',K[5],'at',[round(v) for v in K[:4]],'mario',hex(s.action),phase); last=(K[4],K[5])
        if D.core_stars(): say(i,'key out'); break
        if s.dialog>=0:
            if s.dialog!=talked: say(i,'he says',s.dialog); talked=s.dialog
            p,s=step(A if i%10<3 else 0); continue
        if second and s.y<900:          # (off the edge, into the lava: back up, behind him)
            y_=math.radians(K[3]); D.core_place(max(-1800,min(1800,K[0]-math.sin(y_)*500)),1500.,max(-1800,min(1800,K[2]-math.cos(y_)*500))); p,s=step(); continue
        dx,dz=s.x-K[0],s.z-K[2]; d=math.hypot(dx,dz); yaw=math.radians(K[3]); front=(dx*math.sin(yaw)+dz*math.cos(yaw))/(d or 1); a_=s.action
        if a_ in (0x390,0x391):
            if phase!='held': phase='held'; t=0; ang=math.atan2(math.sin(math.radians(s.yaw)),math.cos(math.radians(s.yaw))); say(i,'got the tail at',round(s.x),round(s.z))
            spin=(s.yaw-py+540)%360-180; py=s.yaw; ang+=min(.5,.1+t*.005); fly=2600
            best=min(BOMB_[1] for BOMB_ in [(b,abs((math.degrees(math.atan2(b[0]-s.x,b[2]-s.z))-s.yaw-spin*(not second)+540)%360-180)) for b in (bombs if not second else [min(bombs, key=lambda b: math.hypot(b[0]-s.x,b[2]-s.z))])])
            go=t>70 and abs(spin)>18 and best<abs(spin)/2+1; p,s=step(B if go else 0,80*math.sin(ang),-80*math.cos(ang))
            if go: phase='thrown'; t=0; throws+=1; say(i,'throw',throws,'spin %.1f'%spin,'yaw',round(s.yaw),'from',round(s.x),round(s.z))
            continue
        py=s.yaw
        if phase=='held': phase='round'
        if phase=='thrown':
            p,s=to(0,0,0,60 if math.hypot(s.x,s.z)>300 else 0)
            if t>120: phase='round'
            continue
        if front<-.8 and d<700: p,s=to(K[0]-math.sin(yaw)*190,K[2]-math.cos(yaw)*190,B if d<330 and i%8<2 else 0,80 if d>330 else 45); continue
        if second and i%40==0 and K[4] in (0,14,9,15,16) and K[1]>1150 and math.hypot(K[0],K[2])<2300:          # (straight behind him)
            D.core_place(K[0]-math.sin(yaw)*300,K[1]+30,K[2]-math.cos(yaw)*300); p,s=step(); continue
        c=dx*math.cos(yaw)-dz*math.sin(yaw)
        if not second: side=1 if c>0 else -1; r=560
        else:          # (he turns faster: always the same way round, and wide)
            if abs(c)>.5*d or i==0: side=1 if c>0 else -1
            r=750 if d>500 else 900
        a=math.atan2(dx,dz)+side*(.6 if not second else .75); p,s=to(K[0]+r*math.sin(a),K[2]+r*math.cos(a))
        if i%300==0: say(i,phase,'d',round(d),'front %.2f'%front,'mario',round(s.x),round(s.y),round(s.z),hex(s.action))
    say('throws',throws); 
    for i in range(1500):
        if D.core_touch(xyz): say('KEY touched', i, [round(v) for v in xyz]); return True
        k = D.core_starat(0, xyz)
        if s.dialog >= 0 or not k: p, s = step(A if i % 10 < 3 else 0); continue
        p, s = to(xyz[0], xyz[2], 0, 60)
    return False
if __name__ == '__main__':
    import coretest as T
    T.D.core_start(b'.'); n = 33 if '2' in sys.argv else 30; print('go', T.D.core_go(n, 1, 1)); print('won', fight(T, say=print, second=n == 33))
