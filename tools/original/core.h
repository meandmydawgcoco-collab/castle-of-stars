/* core.h: Mario 64's own code as a part of another game */
typedef struct { unsigned short dl; short layer; int obj, nth, flat; float m[12]; } Piece;       /* a piece it would draw: which, of which object, the nth such of it, where (3 axes, then place) */
typedef struct { int obj; const char *shape; float m[12]; } Solid;      /* an object one can stand on, in the way of its shape's numbers */
typedef struct { int on; float x, y, z, vx, vy, vz, yaw; unsigned action; int punch, swim; float pitch; } Follow;    /* swim: he is under water and Mario 64's animation is to be seen, 1 still, 2 n strokes (another number: another stroke), pitch: down is negative; the other game's Mario; on = 0: Mario 64's own moves by the pad below */
typedef struct { unsigned short buttons; signed char x, y; float camyaw; } Pad64;
typedef struct { int level, area, act, hurt, bounced, dialog, coins, stars, health, lives, warp; float x, y, z, yaw, vy, vf; unsigned action; int pushed, busy; float pitch; int door; } State64;          /* door: 1 + the way he just went through a door of the castle to */
#define CORE __declspec(dllexport)
CORE int core_start(const char *res);
CORE int core_go(int level, int area, int act);              /* -> 1 when Mario stands in it */
CORE int core_tick(const Follow *, const Pad64 *, const Piece **, State64 *);        /* one of its thirty steps a second -> pieces */
CORE const char *core_dl(int);                               /* a piece's name */
CORE int core_solid(int obj, const short **data, const char **name);    /* the object's name, and its solid shape if it has one */
CORE float core_sea(int region);          /* how high that water stands; 0: the one he is in or over; -1: how far back Dire, Dire Docks' picture hangs */
CORE void core_doors(unsigned);          /* the castle's doors to other places that lead somewhere, a bit for each way */
CORE unsigned core_castle(int set, unsigned flags);          /* what is open in the castle for good (doors, moat): told and asked */
CORE void core_play(int which);          /* the star select: 0 another star, 1 let's go, -1 quiet */
CORE void core_behind(void);          /* its camera anew, behind him */
CORE int core_camera(int on, float *);          /* Mario 64's own camera: place, aim, roll */
CORE int core_says(int on, unsigned short *, int);          /* the page being said */
CORE void core_place(float, float, float);
CORE int core_title(int, unsigned short *, int);          /* the course and its star, by name */
CORE int core_sound(const short **);          /* the last step's sound: 32 kHz, two channels -> how many */
CORE int core_hear(const short **);          /* or, between the steps, the next sixtieth of a second; from then on steps make none */
CORE void core_lives(int);          /* (tests: so many lives left) */
CORE int core_near(float *xyz);
CORE void core_progress(const unsigned char *stars, unsigned flags);     /* the stars of the 25 courses, a bit each; the castle's own (24..30) and the keys (4, 5) */
CORE int core_starat(int n, float *xyz);                   /* where star n stands (2: Bowser's key) */
CORE int core_touch(float *xyz);                             /* 1: Mario touches a star, by the original's sizes; where it is */
CORE int core_solids(const Solid **);                        /* those of the last step */
