"""doors.py [stars ...]: walks through every door of the castle's first floor, both ways, with that many stars"""
import sys, math, ctypes as C, coretest as T
D=[('8 stars',-2652,512,-1463,45),('wood R',-271,0,-824,45),('wood L',-1775,0,-824,315),('0 star',-3122,205,-793,90),('1 star WF',256,0,-1074,0),('1 star PSS',644,614,-1476,315),('3 stars CCM',1075,205,-229,270),('3 stars JRB',-2303,0,-1074,0)]
D3=[('SSL side',-3097,-1279,1434,0),('stairs',-332,-767,205,0),('moat room',717,-1177,-869,270),('lava hall',1126,-1074,-2661,270),('30 stars',307,-1074,1997,90)]          # (the basement's)
D2=[('wood W',-2695,1203,1828,90,1),('wood E far',6994,1203,1828,90,1),('wood E',1670,1203,1828,270,1),('wood S',-997,1203,1178,0,1),('50 stars',-204,2253,4762,0,0),('70 stars',-204,3174,3772,0,0)]          # (upstairs)
KEY=[(1,-1023,512,-1074,0,1),(1,-1023,512,-1074,0,-1),(2,-1023,512,3021,0,-1),(2,-1023,512,3021,0,1),(1,-1023,-1074,922,0,-1),(3,-1023,-1074,922,0,1),(3,7885,-1586,-511,270,1)]          # (area, place, yaw, side he comes from: doors to other places)
def prog(n,key=0x10):
    c=(C.c_ubyte*25)(); k=0
    for i in range(15):
        for b in range(6):
            if k<n: c[i]|=1<<b; k+=1
    T.D.core_progress(c,key if n>=8 else 0)

prog_ = prog
def cross(name,x,y,z,yaw,side,off,limit=600,each=lambda p:None):
    a=math.radians(yaw); cx,cz=x+math.cos(a)*off,z-math.sin(a)*off; nx,nz=math.sin(a)*side,math.cos(a)*side
    T.D.core_place(cx+nx*260,y+60,cz+nz*260); [T.tick() for _ in range(25)]; said=-1; s=T.tick()[1]
    if abs((s.x-cx)*nx+(s.z-cz)*nz-260)>60 or abs(s.y-y)>80: return 'no floor there'
    lx=lz=still=0
    for t in range(limit):
        p,s=T.tick(None,T.Pad(0,0,70,math.degrees(math.atan2(nx,nz)))); each(p); d=(s.x-cx)*nx+(s.z-cz)*nz
        if s.dialog>=0: said=s.dialog
        if getattr(s,'door',0): return f'through {t}, on to way {s.door-1}'+(f' says {said}' if said>=0 else '')
        if d<-150: return f'through {t}'+(f' says {said}' if said>=0 else '')
        still=still+1 if abs(s.x-lx)+abs(s.z-lz)<1 and s.action==0x4000440 else 0; lx,lz=s.x,s.z
        if still>25: break
    return f'stopped at {d:.0f}'+(f' says {said}' if said>=0 else '')
def all_(n, each=lambda p: None, area=1):
    R = {}; T.D.core_doors(0xFFFFFFFF)
    if area == 2: globals()['prog'] = lambda n, key=0x30, was=prog_: was(n, key)          # (with the second key)
    for a, x, y, z, yaw, side in KEY:
        if a == area: prog(n); T.D.core_go(6, a, 1); prog(n); T.D.core_castle(1, 0); R['key', x, side] = cross('key', x, y, z, yaw, side, -45 if x > 0 else -40, each=each); T.D.core_castle(1, 0)
    if area == 2:
        for q in D2:
            for side in (1, -1): prog(n); T.D.core_go(6, 2, 1); R[q[0], side] = cross(*q[:5], side, -45 * q[5], each=each)
        return R
    for q in {1: D, 3: D3}[area]:
        for side in (1, -1): prog(n); T.D.core_go(6, area, 1); R[q[0], side] = cross(*q, side, 0 if q[0] in ('8 stars', '30 stars') else -45, each=each)
    return R
if __name__ == '__main__':
    T.D.core_start(b'.')
    for n in map(int, sys.argv[1:] or '0138'): print(n, 'stars', all_(n), all_(n, area=3))
