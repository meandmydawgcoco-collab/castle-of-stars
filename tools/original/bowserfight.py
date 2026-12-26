"""bowserfight.py: plays the first Bowser fight in the core alone (round behind him, the tail, swing, throw into a bomb, the key); each(pieces) is called every step"""
import math, sys, json; THIRD = [(-2122, 512, -2912), (-3362, 512, 1121), (0, 512, 3584), (3363, 512, 1121), (2123, 512, -2912)]
from pathlib import Path
def fight(T, each=lambda p: None, say=lambda *a: None, second=False, third=False, end=9000, only=0):
    C, D = T.C, T.D; A, B = 0x8000, 0x4000; D.core_find.argtypes = [C.c_char_p, C.POINTER(C.c_float)]; f7 = (C.c_float * 7)(); xyz = (C.c_float * 3)()
    bombs = [(2949, 589, 0), (0, 589, -2949), (0, 589, 2949), (-2949, 589, 0)]; talked = -1
    second = second or third; H = 307 if third else 1229          # (how high the floor lies)
    if third: bombs = [(int(5120 * 0 + b[0]), b[1], b[2]) for b in THIRD]
    elif second: bombs = [(4, 1329, 3598), (3584, 1329, 0), (0, 1329, -3583), (-3583, 1329, 0)]
    def step(b=0, x=0, y=0): q = T.tick(T.Follow(), T.Pad(buttons=b, x=int(x), y=int(y), camyaw=0.01)); (only in (0, q[1].level)) and each(q[0]); return q
    def to(tx, tz, b=0, k=80): a = math.atan2(tx - s.x, tz - s.z); return step(b, k * math.sin(a), -k * math.cos(a))
    def bow(): return list(f7) if D.core_find(b'bhvBowser', f7) else None
    p, s = step()
    phase='round'; t=0; last=None; hp=s.health; ang=0; spin=0; py=s.yaw; throws=0; life=9 if not third else bow()[5]
    for i in range(9000):
        K=bow(); t+=1
        if second and s.health<4: D.core_heal()          # (his fire is not what is tested)
        if s.health!=hp: say(i,'health',hp,'->',s.health,'in',phase); hp=s.health
        if K is None: say(i,'he is gone'); break
        if (K[4],K[5])!=last: say(i,'bowser action',K[4],'health',K[5],'at',[round(v) for v in K[:4]],'mario',hex(s.action),phase); last=(K[4],K[5])
        if third and K[5]<life: life=K[5]; bombs.remove(min(bombs,key=lambda b: math.hypot(b[0]-K[0],b[2]-K[2]))); say(i,'hit, bombs left',len(bombs))
        if D.core_stars(): say(i,'key out'); break
        if s.dialog>=0:
            if s.dialog!=talked: say(i,'he says',s.dialog); talked=s.dialog
            p,s=step(A if i%10<3 else 0); continue
        if second and s.y<H-329:          # (off the edge, into the lava: back up, behind him)
            y_=math.radians(K[3]); D.core_place(max(-1800,min(1800,K[0]-math.sin(y_)*500)),H+271.,max(-1800,min(1800,K[2]-math.cos(y_)*500))); p,s=step(); continue
        dx,dz=s.x-K[0],s.z-K[2]; d=math.hypot(dx,dz); yaw=math.radians(K[3]); front=(dx*math.sin(yaw)+dz*math.cos(yaw))/(d or 1); a_=s.action
        if a_ in (0x390,0x391):
            if phase!='held': phase='held'; t=0; ang=math.atan2(math.sin(math.radians(s.yaw)),math.cos(math.radians(s.yaw))); say(i,'got the tail at',round(s.x),round(s.z))
            spin=(s.yaw-py+540)%360-180; py=s.yaw; ang+=min(.5,.1+t*.005); fly=2600
            best=min(BOMB_[1] for BOMB_ in [(b,abs((math.degrees(math.atan2(b[0]-s.x,b[2]-s.z))-s.yaw-spin*(not second)+540)%360-180)) for b in (bombs if not second else [min(bombs, key=lambda b: math.hypot(b[0]-s.x,b[2]-s.z))])])
            go=t>70 and abs(spin)>(21 if third and t<400 else 18) and best<abs(spin)/2+1; p,s=step(B if go else 0,80*math.sin(ang),-80*math.cos(ang))
            if go: phase='thrown'; t=0; throws+=1; say(i,'throw',throws,'spin %.1f'%spin,'yaw',round(s.yaw),'from',round(s.x),round(s.z))
            continue
        py=s.yaw
        if phase=='held': phase='round'
        if phase=='thrown':
            p,s=to(0,0,0,60 if math.hypot(s.x,s.z)>300 else 0)
            if t>120: phase='round'
            continue
        if front<-.8 and d<700: p,s=to(K[0]-math.sin(yaw)*190,K[2]-math.cos(yaw)*190,B if d<330 and i%8<2 else 0,80 if d>330 else 45); continue
        if second and i%40==0 and K[4] in (0,14,9,15,16) and K[1]>H-79 and math.hypot(K[0],K[2])<2300:          # (straight behind him)
            D.core_place(K[0]-math.sin(yaw)*300,K[1]+30,K[2]-math.cos(yaw)*300); p,s=step(); continue
        c=dx*math.cos(yaw)-dz*math.sin(yaw)
        if not second: side=1 if c>0 else -1; r=560
        else:          # (he turns faster: always the same way round, and wide)
            if abs(c)>.5*d or i==0: side=1 if c>0 else -1
            r=750 if d>500 else 900
        a=math.atan2(dx,dz)+side*(.6 if not second else .75); p,s=to(K[0]+r*math.sin(a),K[2]+r*math.cos(a))
        if i%300==0: say(i,phase,'d',round(d),'front %.2f'%front,'mario',round(s.x),round(s.y),round(s.z),hex(s.action))
    say('throws',throws); 
    if third:          # (he talks, the great star comes; Mario touches it, flies off, and Mario 64 goes on by itself: Peach, the cake, the credits)
        seen=None
        for i in range(end):
            f=D.core_find(b'bhvGrandStar',f7); v=(s.level,s.area,s.action,s.dialog,f)
            if v!=seen: say('end',i,'level',s.level,s.area,hex(s.action),'dialog',s.dialog,'star',[round(q) for q in f7[:5]] if f else None,'he',[round(q) for q in (s.x,s.y,s.z)]); seen=v
            if f and f7[4]==2 and i%60==0: D.core_place(f7[0],f7[1]+60,f7[2])
            p,s=step(A if s.dialog>=0 and i%10<3 else 0)
        return True
    for i in range(1500):
        if D.core_touch(xyz): say('KEY touched', i, [round(v) for v in xyz]); return True
        k = D.core_starat(0, xyz)
        if s.dialog >= 0 or not k: p, s = step(A if i % 10 < 3 else 0); continue
        p, s = to(xyz[0], xyz[2], 0, 60)
    return False
if __name__ == '__main__':
    import coretest as T
    T.D.core_start(b'.'); n = 34 if '3' in sys.argv else 33 if '2' in sys.argv else 30; print('go', T.D.core_go(n, 1, 1)); print('won', fight(T, say=print, second=n == 33, third=n == 34))
