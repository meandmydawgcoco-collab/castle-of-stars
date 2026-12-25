"""doors.py [stars ...]: walks through every door of the castle's first floor, both ways, with that many stars"""
import sys, math, ctypes as C, coretest as T
D=[('8 stars',-2652,512,-1463,45),('wood R',-271,0,-824,45),('wood L',-1775,0,-824,315),('0 star',-3122,205,-793,90),('1 star WF',256,0,-1074,0),('1 star PSS',644,614,-1476,315),('3 stars CCM',1075,205,-229,270),('3 stars JRB',-2303,0,-1074,0)]
def prog(n):
    c=(C.c_ubyte*25)(); k=0
    for i in range(3):
        for b in range(6):
            if k<n: c[i]|=1<<b; k+=1
    T.D.core_progress(c,0)

def cross(name,x,y,z,yaw,side,off,limit=330,each=lambda p:None):
    a=math.radians(yaw); cx,cz=x+math.cos(a)*off,z-math.sin(a)*off; nx,nz=math.sin(a)*side,math.cos(a)*side
    T.D.core_place(cx+nx*260,y+60,cz+nz*260); [T.tick() for _ in range(25)]; said=-1; s=T.tick()[1]
    if abs((s.x-cx)*nx+(s.z-cz)*nz-260)>60 or abs(s.y-y)>80: return 'no floor there'
    lx=lz=still=0
    for t in range(limit):
        p,s=T.tick(None,T.Pad(0,0,70,math.degrees(math.atan2(nx,nz)))); each(p); d=(s.x-cx)*nx+(s.z-cz)*nz
        if s.dialog>=0: said=s.dialog
        if d<-150: return f'through {t}'+(f' says {said}' if said>=0 else '')
        still=still+1 if abs(s.x-lx)+abs(s.z-lz)<1 and s.action==0x4000440 else 0; lx,lz=s.x,s.z
        if still>25: break
    return f'stopped at {d:.0f}'+(f' says {said}' if said>=0 else '')
def all_(n, each=lambda p: None):
    R = {}
    for q in D:
        for side in (1, -1): prog(n); T.D.core_go(6, 1, 1); R[q[0], side] = cross(*q, side, 0 if q[0] == '8 stars' else -45, each=each)
    return R
if __name__ == '__main__':
    T.D.core_start(b'.')
    for n in map(int, sys.argv[1:] or '0138'): print(n, 'stars', all_(n))
