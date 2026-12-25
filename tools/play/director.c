/* director.c: Mario 64 inside Odyssey. Its own code (sm64core.dll, see tools/original) runs thirty steps a second and says where
 * every piece of every character is; Odyssey has a pool of those pieces parked far below each level (core.txt, from world.py),
 * found here in the game's memory and put where they belong each frame. Mario is Odyssey's, and what he does goes to the core. */
#include <windows.h>
#include <psapi.h>
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include "addresses.h"
#include "../original/core.h"
#include "options.h"
typedef struct { float x, y, z; } V; typedef struct { float x, y, z, w; } Q;
typedef struct { V park; uint64_t actor, pose, name, kind; } Part;          /* kind: what the pose begins with; once that changes, its memory is someone else's */
typedef struct { V p; Q q; V s; } Pose;
typedef struct { int dl, n, key, used, flat, turns, gone; float spin, size; Part part[6]; Pose a, b; } Copy;            /* one piece, ready to be shown */
#define METAL 200000                                                /* Mario's piece in its metal cap look: its number and this */
#define MIRROR 400000                                               /* a piece as in a mirror (Eyerok's other hand) */
#define SOLIDTREE 100000                                            /* a tree's 3D stand-in: its picture's number and this */
typedef struct { char shape[72]; float scale; int key, used; Part part; Pose a, b; } Body;
typedef struct { char name[40]; int level, area, nc, ns, nw; Copy *c; Body s[128]; struct { int star; Part part; int t; } w[8]; int nh; struct { int star; Part part; V at; } h[8]; unsigned doors; } Stage;
enum { STAGES = 64 }; static Stage stages[STAGES], *S;          /* (Mario 64 has 50-odd places; one more than fits is left out, not written over what follows) */
static int nst; static HANDLE H; static uint64_t B; static FILE *LOG;
static V mario; static uint64_t mptr, mnerve; static uint32_t mstep; static int ticks;
static int rd(uint64_t a, void *b, size_t n) { SIZE_T g; return a && ReadProcessMemory(H, (void *)a, b, n, &g) && g == n; }
static void wr(uint64_t a, const void *b, size_t n) { if (a) memcpy((void *)a, b, n); }        /* (from inside: a write from outside stops the game for 5 ms) */
static uint64_t r64(uint64_t a) { uint64_t v = 0; return rd(a, &v, 8) ? v : 0; }
static uint32_t r32(uint64_t a) { uint32_t v = 0; return rd(a, &v, 4) ? v : 0; }
static Q mul(Q a, Q b) { return (Q){ a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y, a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x, a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w, a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z }; }
static V turn(Q q, V v) { Q r = mul(mul(q, (Q){ v.x, v.y, v.z, 0 }), (Q){ -q.x, -q.y, -q.z, q.w }); return (V){ r.x, r.y, r.z }; }
static float dist(V a, V b) { float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z; return sqrtf(x*x + y*y + z*z); }
static float wrap(float a) { while (a > 180) a -= 360; while (a < -180) a += 360; return a; }
static float toward(V a, V b) { return atan2f(b.x - a.x, b.z - a.z) * 57.29578f; }
#define RAD (3.14159265f / 180)
static Q facing(float pitch, float yaw, float roll) {              /* as the original turns its objects: roll, pitch, yaw */
    Q y = { 0, sinf(yaw*RAD/2), 0, cosf(yaw*RAD/2) }, x = { sinf(pitch*RAD/2), 0, 0, cosf(pitch*RAD/2) }, z = { 0, 0, sinf(roll*RAD/2), cosf(roll*RAD/2) }; return mul(mul(y, x), z); }

static Q quat(const float *m, V *sc) {                              /* the core's three axes -> a turn and a size */
    float r[9]; for (int i = 0; i < 3; i++) { float l = sqrtf(m[i*3]*m[i*3] + m[i*3+1]*m[i*3+1] + m[i*3+2]*m[i*3+2]); (&sc->x)[i] = l; for (int k = 0; k < 3; k++) r[i*3+k] = l > 1e-6f ? m[i*3+k] / l : i == k; }
    float t = r[0] + r[4] + r[8]; Q q; if (t > 0) { float s = sqrtf(t + 1) * 2; q = (Q){ (r[5]-r[7])/s, (r[6]-r[2])/s, (r[1]-r[3])/s, s/4 }; } else if (r[0] > r[4] && r[0] > r[8]) { float s = sqrtf(1+r[0]-r[4]-r[8])*2; q = (Q){ s/4, (r[1]+r[3])/s, (r[6]+r[2])/s, (r[5]-r[7])/s }; } else if (r[4] > r[8]) { float s = sqrtf(1+r[4]-r[0]-r[8])*2; q = (Q){ (r[1]+r[3])/s, s/4, (r[5]+r[7])/s, (r[6]-r[2])/s }; } else { float s = sqrtf(1+r[8]-r[0]-r[4])*2; q = (Q){ (r[6]+r[2])/s, (r[5]+r[7])/s, s/4, (r[1]-r[3])/s }; }
    return q; }
/* --- the core --- */
static struct { float (*sea)(int); void (*doors)(unsigned); unsigned (*castle)(int, unsigned); int (*says)(int, unsigned short *, int), (*title)(int, unsigned short *, int), (*hear)(const short **); void (*play)(int); void (*behind)(void); int (*camera)(int, float *), (*start)(const char *), (*go)(int, int, int), (*tick)(const Follow *, const Pad64 *, const Piece **, State64 *), (*solids)(const Solid **), (*solid)(int, const short **, const char **); unsigned (*stars)(void), (*had)(void); const char *(*dl)(int); void (*place)(float, float, float); int (*touch)(float *), (*near_)(float *), (*starat)(int, float *), (*find)(const char *, float *); float (*ray)(const float *, const float *); void (*progress)(const unsigned char *, unsigned); } C;
static int core(const wchar_t *dll) { HMODULE m = LoadLibraryW(dll); if (!m) return 0; C.sea = (void *)GetProcAddress(m, "core_sea"); C.doors = (void *)GetProcAddress(m, "core_doors"); C.castle = (void *)GetProcAddress(m, "core_castle"); C.camera = (void *)GetProcAddress(m, "core_camera"); C.behind = (void *)GetProcAddress(m, "core_behind"); C.play = (void *)GetProcAddress(m, "core_play"); C.start = (void *)GetProcAddress(m, "core_start"); C.go = (void *)GetProcAddress(m, "core_go"); C.tick = (void *)GetProcAddress(m, "core_tick"); C.solids = (void *)GetProcAddress(m, "core_solids"); C.solid = (void *)GetProcAddress(m, "core_solid"); C.stars = (void *)GetProcAddress(m, "core_stars"); C.had = (void *)GetProcAddress(m, "core_had"); C.dl = (void *)GetProcAddress(m, "core_dl"); C.place = (void *)GetProcAddress(m, "core_place"); C.touch = (void *)GetProcAddress(m, "core_touch"); C.near_ = (void *)GetProcAddress(m, "core_near"); C.starat = (void *)GetProcAddress(m, "core_starat"); C.find = (void *)GetProcAddress(m, "core_find"); C.says = (void *)GetProcAddress(m, "core_says"); C.title = (void *)GetProcAddress(m, "core_title"); C.hear = (void *)GetProcAddress(m, "core_hear"); C.progress = (void *)GetProcAddress(m, "core_progress"); C.ray = (void *)GetProcAddress(m, "core_ray"); return C.start && C.touch && C.tick && C.stars && C.start("."); }
static struct { int at, id, course, bit; } GOT_[160]; static int ngot;              /* the stars: place in the save's list, number there, course (0-24, 30 = key 1), which of its stars */
static int load(const wchar_t *file) {
    FILE *f = _wfopen(file, L"r"); char l[2048], w[80]; int n, cap = 0; if (!f) return 0; Stage *s = 0; nst = 0;
    while (fgets(l, sizeof l, f) && strncmp(l, "end", 3)) {
        char *q = l; if (sscanf(q, "%79s%n", w, &n) != 1) continue; q += n;
        if (!s && strcmp(w, "stage") && strcmp(w, "got")) continue;
        if (!strcmp(w, "stage")) { char nm[40]; int a, b; if (sscanf(q, "%39s %d %d", nm, &a, &b) != 3) continue; for (s = stages; s < stages + nst && strcmp(s->name, nm); s++); if (s == stages + STAGES) { s = 0; continue; } if (s == stages + nst) { nst++; memset(s, 0, sizeof *s); strcpy(s->name, nm); } if (a) { s->level = a; s->area = b; } cap = s->nc; }
        else if (!strcmp(w, "part")) { if (s->nc == cap) s->c = realloc(s->c, sizeof(Copy) * (cap = cap * 2 + 64)); Copy *c = &s->c[s->nc++]; memset(c, 0, sizeof *c); if (sscanf(q, "%79s%n", w, &n) == 1) { q += n; if (!strncmp(w, "sea", 3)) c->size = atoi(w + 3); c->dl = !strncmp(w, "sea", 3) ? -3 : !strcmp(w, "ddd") ? -4 : strcmp(w, "sky") ? -1 : -2; char *mt = strstr(w, "_mtl"), *mi = strstr(w, "_mir"); if (mt) *mt = 0; if (mi) *mi = 0; for (int i = 0; *C.dl(i); i++) if (!strcmp(C.dl(i), w)) { c->dl = i + (mt ? METAL : mi ? MIRROR : 0); break; } while (c->n < 6 && sscanf(q, "%f %f %f%n", &c->part[c->n].park.x, &c->part[c->n].park.y, &c->part[c->n].park.z, &n) == 3) c->n++, q += n; } }
        else if (!strcmp(w, "tree") || !strcmp(w, "coin3")) { int turns = *w == 'c'; if (s->nc == cap) s->c = realloc(s->c, sizeof(Copy) * (cap = cap * 2 + 64)); Copy *c = &s->c[s->nc++]; memset(c, 0, sizeof *c); c->dl = -1; c->turns = turns; if (sscanf(q, "%79s %f %f %f %f", w, &c->size, &c->part[0].park.x, &c->part[0].park.y, &c->part[0].park.z) == 5) { c->n = 1; for (int i = 0; *C.dl(i); i++) if (!strcmp(C.dl(i), w)) { c->dl = i + SOLIDTREE; break; } } }
        else if (!strcmp(w, "solid") && s->ns < 128) { Body *b = &s->s[s->ns++]; sscanf(q, "%71s %f %f %f %f", b->shape, &b->scale, &b->part.park.x, &b->part.park.y, &b->part.park.z); }
        else if (!strcmp(w, "got") && ngot < 160) { if (sscanf(q, "%d %d %d %d", &GOT_[ngot].at, &GOT_[ngot].id, &GOT_[ngot].course, &GOT_[ngot].bit) == 4) ngot++; }
        else if (!strcmp(w, "here") && s->nh < 8) { int i = s->nh++; sscanf(q, "%d %f %f %f %f %f %f", &s->h[i].star, &s->h[i].part.park.x, &s->h[i].part.park.y, &s->h[i].part.park.z, &s->h[i].at.x, &s->h[i].at.y, &s->h[i].at.z); }
        else if (!strcmp(w, "door")) { if (sscanf(q, "%d", &n) == 1 && n >= 0 && n < 32) s->doors |= 1u << n; }
        else if (!strcmp(w, "watch") && s->nw < 8) { sscanf(q, "%d %f %f %f", &s->w[s->nw].star, &s->w[s->nw].part.park.x, &s->w[s->nw].part.park.y, &s->w[s->nw].part.park.z); s->nw++; }
    }
    fclose(f); return nst; }
#include "hook.h"
#include "proxy.h"
static void *real_(const char *n) { for (unsigned i = 0; i < sizeof NAMES / sizeof *NAMES; i++) if (!strcmp(NAMES[i], n)) return sm64_real[i]; return 0; }
#include "music.h"
static Part *parts[1200]; static int np;                         /* those of this level */
static void gather(void) { np = 0; for (int i = 0; i < S->nc; i++) for (int j = 0; j < S->c[i].n && np < 1200; j++) parts[np++] = &S->c[i].part[j]; for (int i = 0; i < S->ns && np < 1200; i++) parts[np++] = &S->s[i].part; for (int i = 0; i < S->nw && np < 1200; i++) parts[np++] = &S->w[i].part; for (int i = 0; i < S->nh && np < 1200; i++) parts[np++] = &S->h[i].part; }
/* two kinds of Odyssey's Mario no way leads to from him: his body and its silhouettes; found by name while the parked pieces are looked for */
static uint64_t apart[64]; static int napart;
static int okp(uint64_t v) { return v >= 0x7200000000ull && v < 0x7450000000ull && !(v & 7); }
/* every actor in memory starts with nine tables of functions; the parked ones are known by where they stand */
static uint64_t near0, near1;                                       /* where the last level's were: a level's memory lies much the same each time, and all of it takes long to go through */
/* a pose that is really one: kind, place, a turn of length 1, a sensible size. Leftovers of the last level still have their place, but others may already live in the rest */
static int whole(uint64_t pose) { struct { uint64_t kind; float at[3], q[4], s[3]; } v; if ((pose & 7) || !rd(pose, &v, sizeof v) || v.kind < 0x7000000000ull || v.kind >= 0x7008000000ull) return 0; if (v.kind != 0x7000000000ull + TURNPOSE) return 1;          /* (a few kinds keep a direction instead of a turn) */ float l = v.q[0]*v.q[0] + v.q[1]*v.q[1] + v.q[2]*v.q[2] + v.q[3]*v.q[3]; if (!(l > .98f && l < 1.02f)) return 0; for (int i = 0; i < 3; i++) if (!(v.s[i] == 0 || v.s[i] > .001f && v.s[i] < 1000)) return 0;          /* (a flat picture is 0 thick) */ return 1; }
static int look(int quick) {
    static uint64_t buf[1 << 18]; int found = 0, twice = 0; uint64_t a = quick ? near0 : 0x7200000000ull, end = quick ? near1 : 0x7450000000ull, lo = ~0ull, hi = 0; napart = 0; MEMORY_BASIC_INFORMATION m; ULONGLONG t0 = GetTickCount64();
    while (a < end && VirtualQueryEx(H, (void *)a, &m, sizeof m)) {
        uint64_t e = (uint64_t)m.BaseAddress + m.RegionSize; if (e > end) e = end;
        if (m.State == MEM_COMMIT && (m.Protect & 0xEE) && !(m.Protect & PAGE_GUARD))
            for (uint64_t q = a; q < e; q += sizeof buf - 128) {
                size_t n = e - q < sizeof buf ? e - q : sizeof buf; if (!rd(q, buf, n)) continue;
                for (size_t i = 0, run = 0; i + 2 < n / 8; i++) {
                    if (buf[i] >= 0x7000000000ull && buf[i] < 0x7008000000ull) { run++; continue; }
                    if (run >= 10 && i >= 10 && okp(buf[i]) && napart < 64) {                /* (his parts' names lie in the game itself, so the name counts as a tenth table) */
                        char nm[32] = { 0 }; rd(buf[i - 1], nm, 31); if (!strcmp(nm, "マリオモデル") || !strcmp(nm, "シルエットモデル")) apart[napart++] = q + (i - 10) * 8; }
                    if (run >= 9 && buf[i] > 0x7000000000ull && buf[i + 1] >= 0x7200000000ull && buf[i + 1] < 0x7450000000ull) {
                        V p; uint64_t at = q + (i - 9) * 8;
                        if (rd(buf[i + 1] + 8, &p, 12) && (p.y < -20000 || fabsf(p.x) > 20000 || fabsf(p.z) > 20000) && whole(buf[i + 1]))          /* (below the level; the sky far off) */
                            for (int k = 0; k < np; k++) { Part *t = parts[k]; if (fabsf(p.y - t->park.y) < 2 && fabsf(p.x - t->park.x) < 2 && fabsf(p.z - t->park.z) < 2) { if (t->actor) { twice++; continue; } t->actor = at; t->pose = buf[i + 1]; t->name = buf[i]; t->kind = r64(t->pose); found++; if (at < lo) lo = at; if (at > hi) hi = at; } }
                    }
                    run = 0;
                }
            }
        a = e;
    }
    if (found) { lo -= 64 << 20; hi += 64 << 20; if (!quick || lo < near0) near0 = lo & ~0xFFFull; if (!quick || hi > near1) near1 = hi & ~0xFFFull; }
    if (LOG) fprintf(LOG, "looked%s: %d of %d in %llu ms, %d seen twice\n", quick ? " near by" : "", found, np, GetTickCount64() - t0, twice), fflush(LOG);
    return found;
}
static int there(Part *t) {
    uint64_t k[2]; if (!t->actor || !rd(t->actor + 0x48, k, 16) || k[0] != t->name || k[1] != t->pose) return 0; uint64_t kind = r64(t->pose); if (kind == t->kind) return 1;
    if (LOG) { char nm[64] = { 0 }; rd(t->name, nm, 63); fprintf(LOG, "part lost: %s actor %llx pose %llx was %llx is %llx, parked %.0f %.0f %.0f\n", nm, (unsigned long long)t->actor, (unsigned long long)t->pose, (unsigned long long)t->kind, (unsigned long long)kind, t->park.x, t->park.y, t->park.z); fflush(LOG); }
    t->actor = 0; return 0; }
static void put(Part *t, const Pose *o) { if (there(t)) { wr(t->pose + 8, &o->p, 12); wr(t->pose + 0x14, &o->q, 16); wr(t->pose + 0x24, &o->s, 12); } }
static void away(Part *t) { Pose o = { t->park, { 0, 0, 0, 1 }, { 1, 1, 1 } }; put(t, &o); }
static uint64_t cam; static V eye, aim, top = { 0, 1, 0 };
static Pose sky(void) { V eye_ = eye, aim_ = aim; { V e = { view_seen[0], view_seen[1], view_seen[2] }, a = { view_seen[3], view_seen[4], view_seen[5] }; float n = dist(e, a), l = dist(eye, aim);          /* (something in the way: Odyssey looks from elsewhere than it wanted to) */
        if (!view_mine && n > 1 && l > 1 && dist(e, mario) < 9000 && (dist(e, eye) > 250 || ((a.x-e.x)*(aim.x-eye.x) + (a.y-e.y)*(aim.y-eye.y) + (a.z-e.z)*(aim.z-eye.z)) / (n * l) < .99f)) eye_ = e, aim_ = a; } V eye = eye_, aim = aim_;                                             /* Mario 64's sky: a flat picture square to the eye; turning slides it four dots a degree (skybox.c) */
    const float away_ = 40000, dot = 2 * away_ * 0.41421356f / 240; float l = dist(eye, aim); V f = l > 1 ? (V){ (aim.x - eye.x) / l, (aim.y - eye.y) / l, (aim.z - eye.z) / l } : (V){ 0, 0, -1 };
    V r = { f.y*top.z - f.z*top.y, f.z*top.x - f.x*top.z, f.x*top.y - f.y*top.x }; l = sqrtf(r.x*r.x + r.y*r.y + r.z*r.z); if (l < .01f) { r = (V){ 1, 0, 0 }; l = 1; } r.x /= l; r.y /= l; r.z /= l;
    V u = { r.y*f.z - r.z*f.y, r.z*f.x - r.x*f.z, r.x*f.y - r.y*f.x }; float yaw = atan2f(f.x, f.z) / RAD, pitch = atan2f(f.y, sqrtf(f.x*f.x + f.z*f.z)) / RAD;
    float x = fmodf(1280 - 1280 * yaw / 360 + 160 + 1280, 1280) - 640, y = 4 * pitch; if (y > 360) y = 360; if (y < -360) y = -360; x *= dot; y *= dot;
    float m[9] = { r.x, r.y, r.z, u.x, u.y, u.z, -f.x, -f.y, -f.z }; Pose o; o.q = quat(m, &o.s); o.s = (V){ 1, 1, 1 };
    o.p = (V){ eye.x + f.x*away_ - r.x*x - u.x*y, eye.y + f.y*away_ - r.y*x - u.y*y, eye.z + f.z*away_ - r.z*x - u.z*y }; return o; }
static Pose between(const Pose *a, const Pose *b, float k) {
    Pose o; float d = a->q.x*b->q.x + a->q.y*b->q.y + a->q.z*b->q.z + a->q.w*b->q.w, g = d < 0 ? -1 : 1, l = 0;
    for (int i = 0; i < 3; i++) { (&o.p.x)[i] = (&a->p.x)[i] + ((&b->p.x)[i] - (&a->p.x)[i]) * k; (&o.s.x)[i] = (&a->s.x)[i] + ((&b->s.x)[i] - (&a->s.x)[i]) * k; }
    for (int i = 0; i < 4; i++) { float v = (&a->q.x)[i] * g * (1 - k) + (&b->q.x)[i] * k; (&o.q.x)[i] = v; l += v * v; } l = sqrtf(l); for (int i = 0; i < 4; i++) (&o.q.x)[i] /= l > 0 ? l : 1; return o; }
static void show(float k) {
    for (int i = 0; i < S->nc; i++) { Copy *c = &S->c[i]; if (c->dl == -3) { if (C.sea) { Pose o = { { 0, C.sea((int)c->size), 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } }; put(&c->part[0], &o); } continue; } if (c->dl == -4) { float x = C.sea ? C.sea(-1) : 0; if (x > 1) { Pose o = { { x, 0, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } }; put(&c->part[0], &o); } continue; } if (c->dl == -2) { static int w = -1; if (opt(O_SKY) == 0) { static Pose o; if (cam) { o = sky(); put(&c->part[0], &o); } } else if (w != opt(O_SKY)) { Pose o = { { 0, -90000, 0 }, { 0, 0, 0, 1 }, { 1, 1, 1 } }; put(&c->part[0], &o); } w = opt(O_SKY); continue; } if (!c->key) { if (c->gone && k == 1.f) { c->gone = 0; if (LOG && getenv("SM64_WATCH") && strstr(C.dl(c->dl % SOLIDTREE), getenv("SM64_WATCH"))) { float v[3] = { 0 }; rd(c->part[0].pose + 8, v, 12); fprintf(LOG, "%d put away: %s, %d parts, there %d, now %.0f %.0f %.0f, to %.0f %.0f %.0f\n", ticks, C.dl(c->dl % SOLIDTREE), c->n, there(&c->part[0]), v[0], v[1], v[2], c->part[0].park.x, c->part[0].park.y, c->part[0].park.z); } for (int j = 0; j < c->n; j++) away(&c->part[j]); } continue; } c->gone = 0; Pose o = between(&c->a, &c->b, k); if (c->size > 0) { float when = k, k = c->size * o.s.y; o.q = facing(0, c->turns ? fmodf((ticks - 1 + when) * 7.5f, 360) : c->key * 47 % 360, 0); o.s = (V){ k, k, k }; } else if (c->flat) { float h = hypotf(eye.x - o.p.x, eye.z - o.p.z); o.q = facing(c->spin ? 0 : -atan2f(eye.y - o.p.y, h) / RAD, toward(o.p, eye) + c->spin, 0); } for (int j = 0; j < c->n; j++) put(&c->part[j], &o); if (LOG && ticks % 150 == 0 && k == 1.f) { float v[10] = { 0 }; rd(c->part[0].pose + 8, v, 40); fprintf(LOG, "   %s flat %d there %d want %.0f %.0f %.0f q %.2f %.2f %.2f %.2f s %.2f is %.0f %.0f %.0f\n", C.dl(c->dl % SOLIDTREE), c->flat, there(&c->part[0]), o.p.x, o.p.y, o.p.z, o.q.x, o.q.y, o.q.z, o.q.w, o.s.x, v[0], v[1], v[2]); } }
    for (int i = 0; i < S->ns; i++) { Body *b = &S->s[i]; if (b->key) { Pose o = between(&b->a, &b->b, k); put(&b->part, &o); } }
    if (LOG && ticks % 20 == 5 && k == 1.f && getenv("SM64_NEAR")) for (int i = 0; i < S->nc; i++) for (int j = 0; j < S->c[i].n; j++) { V v; if (rd(S->c[i].part[j].pose + 8, &v, 12) && dist(v, mario) < 400) fprintf(LOG, "   near: %s part %d of %d key %x at %.0f %.0f %.0f\n", S->c[i].dl >= 0 ? C.dl(S->c[i].dl % SOLIDTREE) : "?", j, S->c[i].n, S->c[i].key, v.x, v.y, v.z); } }
static int coin(int dl, float *turn) {                             /* a coin's picture -> its first one, and how far it has turned */
    static signed char by[4096]; static short to[4096]; static int in; static const char *F[3][4] = { { "7800", "7828", "7850", "7878" }, { "78A0", "78C8", "78F0", "7918" }, { "7940", "7968", "7990", "79B8" } };
    if (!in) { in = 1; int base[3] = { -1, -1, -1 }; for (int r = 0; r < 2; r++) for (int i = 0; *C.dl(i) && i < 4096; i++) { const char *n = C.dl(i); if (!strncmp(n, "coin_seg3_dl_0300", 17)) for (int g = 0; g < 3; g++) for (int k = 0; k < 4; k++) if (!strcmp(n + 17, F[g][k])) { if (!k) base[g] = i; by[i] = k + 1; to[i] = base[g]; } } }
    *turn = 0; if (dl >= 0 && dl < 4096 && by[dl]) { *turn = 45 * (by[dl] - 1); return to[dl]; } return dl; }

static int iscam(uint64_t c) { float v[9]; if (c < 0x7000000000ull || c > 0x7450000000ull || !rd(c + 0x38, v, 36)) return 0; float u = v[6]*v[6] + v[7]*v[7] + v[8]*v[8]; V e = { v[0], v[1], v[2] }, a = { v[3], v[4], v[5] }; float d = dist(e, mario), l = dist(e, a), t = dist(a, mario); return u > .98f && u < 1.02f && v[7] > .3f && d > 50 && d < 6000 && l > 10 && t < 1500; }
static int same(uint64_t c) { float v[9]; if (!c || !rd(c + 0x38, v, 36)) return 0; float u = v[6]*v[6] + v[7]*v[7] + v[8]*v[8]; V e = { v[0], v[1], v[2] }, a = { v[3], v[4], v[5] }; float l = dist(e, a); return u > .98f && u < 1.02f && v[7] > .3f && l > 10 && l < 20000; }   /* once found it stays the one, wherever Mario is put */
static void findcam(void) { cam = 0; uint64_t info = r64(mptr + 0xf8), h[24], x[24], y[24]; if (!rd(info, h, sizeof h)) return; for (int i = 0; i < 24 && !cam; i++) { if (iscam(h[i])) cam = h[i]; if (!rd(h[i], x, sizeof x)) continue; for (int j = 0; j < 24 && !cam; j++) { if (iscam(x[j])) cam = x[j]; if (cam || x[j] < 0x7200000000ull || !rd(x[j], y, sizeof y)) continue; for (int k = 0; k < 24 && !cam; k++) { if (iscam(y[k])) cam = y[k]; uint64_t z[8]; if (!cam && y[k] > 0x7200000000ull && rd(y[k], z, sizeof z)) for (int l = 0; l < 8 && !cam; l++) if (iscam(z[l])) cam = z[l]; } } } if (LOG) { float v[6] = { 0 }; rd(cam + 0x38, v, 24); fprintf(LOG, "camera %llx at %.0f %.0f %.0f\n", (unsigned long long)cam, v[0], v[1], v[2]), fflush(LOG); } }
/* Odyssey's Mario is many actors (the body's model, the cap, its eyes...): all that stand where he stands, found from him */
static uint64_t body[64]; static int nbody;
/* the game's own functions are called on these: only a real actor will do (nine tables of functions in a row; anything else gets a byte written into it and the game falls over when the level is taken down) */
static int isactor(uint64_t a) { uint64_t t[9]; if (!rd(a, t, sizeof t)) return 0; for (int i = 0; i < 9; i++) if (t[i] < 0x7000000000ull || t[i] >= 0x7008000000ull) return 0; return 1; }
static int ours(uint64_t a) { for (int i = 0; i < np; i++) if (parts[i]->actor == a) return 1; return 0; }          /* (our own pieces stand there too, his among them: hidden with him, there was no Mario at all) */
/* The level's own objects are no part of him: one whose middle he stood at (the cage in Lethal Lava Land) was hidden with him for good. All ours are called after what they were made from: "Peach's castle ..." */
static int level_s(uint64_t nm) { char n[16] = { 0 }; return rd(nm, n, 15) && !memcmp(n, "\xe3\x83\x94\xe3\x83\xbc\xe3\x83\x81\xe5\x9f\x8e\xe3\x81\xae", 15); }
/* Found by name alone it may be left over from the last level: its memory still looks right in part, and the game falls over it. The living: a silhouette lies right before the part it is of, Mario's
 * model has the same friend at +b0 as he; and what +f8 points to was made right after the actor itself */
static int alive_(uint64_t a, int direct) {
    uint64_t f = r64(a + 0xf8), m = r64(mptr + 0xb0); if (f <= a || f > a + 0x1000) return 0; if (okp(m) && r64(a + 0xb0) == m) return 1; for (int i = 0; i < direct; i++) if (body[i] > a && body[i] - a < 0x800) return 1;
    uint64_t him = 0; for (int i = 0; i < napart && okp(m); i++) if (r64(apart[i] + 0xb0) == m) him = apart[i]; V p; return him && a > him && a - him < 0x140000 && rd(r64(a + 0x50) + 8, &p, 12) && dist(p, mario) < 300; }          /* (or it lies behind his living model and stands on him: the head's) */
static int fresh; static void bodies(void) { int left_over = 0;
    static uint64_t seen[60000], q[60000]; static unsigned char dep[60000]; int ns = 0, h = 0, t = 0; nbody = 0; q[t] = mptr; dep[t++] = 0; seen[ns++] = mptr; body[0] = mptr; nbody = 1;
    while (h < t) { uint64_t a = q[h], b[96]; int d = dep[h++]; if (!rd(a, b, sizeof b)) continue;
        for (int i = 0; i < 96; i++) { uint64_t v = b[i]; if (!okp(v)) continue; unsigned k = (unsigned)(v >> 3) * 2654435761u % 60000; int dup = 0; for (int j = 0; j < ns && j < 60000; j++) if (seen[j] == v) { dup = 1; break; } (void)k; if (dup || ns >= 60000) continue; seen[ns++] = v;
            uint64_t pk = r64(v + 0x50), nm = r64(v + 0x48), fl = r64(v + 0x100); V p, sc; if (okp(pk) && nm >= 0x7000000000ull && okp(fl) && rd(pk + 8, &p, 12) && rd(pk + 0x24, &sc, 12) && dist(p, mario) < 300 && !ours(v) && !level_s(nm) && sc.x > .0001f && sc.x < 50 && nbody < 64) { if (!isactor(v)) { char n[64] = { 0 }; rd(nm, n, 63); if (LOG) fprintf(LOG, "   no actor: %llx depth %d %s\n", (unsigned long long)v, d, n); continue; } body[nbody++] = v; if (LOG && getenv("SM64_ACTORS")) { char n[64] = { 0 }; unsigned char f[12] = { 0 }; rd(nm, n, 63); rd(fl, f, 12); fprintf(LOG, "   body %llx depth %d at +%x of %llx: %s scale %.2f flags", (unsigned long long)v, d, i * 8, (unsigned long long)a, n, sc.x); for (int j = 0; j < 12; j++) fprintf(LOG, " %d", f[j]); fprintf(LOG, "\n"); } }
            if (d < 3 && t < 60000) { q[t] = v; dep[t++] = d + 1; } } }
    int direct = nbody; for (int i = 0; i < napart && nbody < 64; i++) { if (!alive_(apart[i], direct)) { left_over++; continue; } int in = 0; for (int j = 0; j < nbody; j++) in |= body[j] == apart[i]; if (!in && !ours(apart[i]) && isactor(apart[i])) body[nbody++] = apart[i]; }
    bodies_busy = 1; static struct { uint64_t actor, name; int hid; } old[64]; int no = 0; for (int i = 0; i < nbodies; i++) if (body_of == mptr) old[no].actor = BODY[i].actor, old[no].name = BODY[i].name, old[no++].hid = BODY[i].hid;      /* (those known already in this level stay known) */
    for (int i = 0; i < no && nbody < 64; i++) { int in = 0; for (int j = 0; j < nbody; j++) in |= body[j] == old[i].actor; for (int j = 0; j < np && !in; j++) in |= parts[j]->actor == old[i].actor; if (!in && r64(old[i].actor + 0x48) == old[i].name && isactor(old[i].actor)) body[nbody++] = old[i].actor; }
    nbodies = 0; for (int i = 0; i < nbody; i++) { BODY[i].actor = body[i]; BODY[i].name = r64(body[i] + 0x48); BODY[i].hid = 0; } int n = nbody;
    for (int i = 0; i < n; i++) for (int j = 0; j < no; j++) if (BODY[i].actor == old[j].actor) BODY[i].hid = old[j].hid;
    body_of = mptr; nbodies = n; bodies_busy = 0;
    if (LOG) fprintf(LOG, "%d bodies of Mario, %d looked at, %d found by name, %d of them left over\n", nbody, ns, napart, left_over); }
static State64 st; static int npiece, lost;
static Follow follow(void) {                                        /* what Odyssey's Mario does, in Mario 64's words */
    static V was; Follow f = { 1, mario.x, mario.y, mario.z }; f.vx = mario.x - was.x; f.vy = mario.y - was.y; f.vz = mario.z - was.z; if (dist(mario, was) > 300) f.vx = f.vy = f.vz = 0; was = mario;
    Q q; rd(r64(mptr + 0x50) + 0x14, &q, 16); V d = turn(q, (V){ 0, 0, 1 }); f.yaw = atan2f(d.x, d.z) / RAD; int pound = 0; for (unsigned i = 0; i < sizeof POUND / sizeof *POUND; i++) if (mnerve == POUND[i]) pound = 1;
    static int land; if (pound) { land = f.vy > -2 && land < 0 ? 1 : land > 0 ? land + 1 : f.vy < -8 ? -1 : 0; f.action = land > 0 ? 0x0080023C : 0x008008A9; if (land > 0) f.vy = -50; } else { land = 0;
        f.action = f.vy > 4 ? 0x03000880 : f.vy < -8 ? 0x0100088C : hypotf(f.vx, f.vz) > 1 ? 0x04000440 : 0x0C400201; }
    return f; }
/* Which stars the player has: Odyssey keeps for each of its five saves a list of all stars (0x238 bytes each: number, 0x1f before it "taken").
 * The one being played lies a fixed way from its health record (hp_at, hook.h). */
#define STARSTEP 0x238
#define STARLIST 507488
/* What is open in the castle for good (doors unlocked, the moat run dry) stands in Odyssey's own save, so that it is kept, copied and thrown away with the slot: in the record of
 * its second jump-rope game, which is never played here. It lies a fixed way from the health record too, in all five slots. TAG: it is ours; anything else is left alone */
#define KEEP (-1323660)
#define TAG 0x5C000000u
static void keepsake(uint64_t h) {
    static uint64_t of; static unsigned last; unsigned v; if (!C.castle || !rd(h + KEEP, &v, 4) || v && (v & 0xFF000000u) != TAG) return;
    if (h != of || v != last) { C.castle(1, v & 0xFFFFFF); of = h; last = v; if (LOG) fprintf(LOG, "%d the castle as kept: %x\n", ticks, v & 0xFFFFFF), fflush(LOG); return; }
    unsigned f = C.castle(0, 0); if (f && (f | TAG) != v) { v = f | TAG; wr(h + KEEP, &v, 4); last = v; if (LOG) fprintf(LOG, "%d the castle is kept: %x\n", ticks, f), fflush(LOG); } }
static unsigned char have[25]; static unsigned haveflags; static uint64_t starlist;
static int islist(uint64_t a) { if (ngot < 4) return 0; for (int i = 0; i < ngot; i += ngot / 4) { int v; if (!rd(a + (uint64_t)GOT_[i].at * STARSTEP, &v, 4) || v != GOT_[i].id) return 0; } return 1; }
static void progress(void) {
    uint64_t h = hp_at; if (!h || !ngot || !C.progress) return; if (!starlist || !islist(starlist) || (STARLIST && starlist != h + STARLIST)) { starlist = 0; if (STARLIST && islist(h + STARLIST)) { starlist = h + STARLIST; if (LOG) fprintf(LOG, "star list at health %+d, health %llx\n", STARLIST, (unsigned long long)h); }
        else if (LOG) { static uint64_t tried; if (tried == h) return; tried = h; static int b[1 << 16]; for (uint64_t a = h - 0x300000; a < h + 0x300000; a += sizeof b) if (rd(a, b, sizeof b)) for (int i = 0; i < 1 << 16; i++) if (b[i] == GOT_[0].id && islist(a + i * 4 - (uint64_t)GOT_[0].at * STARSTEP)) fprintf(LOG, "star list at health %+lld, health %llx\n", (long long)(a + i * 4 - (uint64_t)GOT_[0].at * STARSTEP - h), (unsigned long long)h), fflush(LOG); } }
    if (!starlist) return; unsigned char c[25] = { 0 }; unsigned fl = 0, n = 0; for (int i = 0; i < ngot; i++) { unsigned char t = 0; rd(starlist + (uint64_t)GOT_[i].at * STARSTEP - 0x1f, &t, 1); if (t != 1) continue; n++; if (GOT_[i].course == 30) fl |= 0x10; else if (GOT_[i].course == 31) fl |= 0x20; else if (GOT_[i].course < 25) c[GOT_[i].course] |= 1 << GOT_[i].bit; }
    if (LOG && (memcmp(c, have, 25) || fl != haveflags)) fprintf(LOG, "%d stars and keys now: %u\n", ticks, n), fflush(LOG); memcpy(have, c, 25); haveflags = fl; keepsake(h); C.progress(c, fl); }
static int course_(void) { static const unsigned char of[] = { 9, 24, 12, 5, 4, 7, 22, 8, 23, 10, 11, 36, 13, 14, 15 }; for (int i = 0; i < 15; i++) if (S && S->level == of[i]) return i; return -1; }
static int visit_level, visit_act;                                   /* the mission begun stays the same through all parts of a level (slide, ship), until he is back in the castle */
static int act_(void) {                                              /* which of the level's six missions: the first whose star is still to be had here (tests: by hand); all taken: the last */
    const char *e = getenv("SM64_ACT"); int a = e ? atoi(e) : 0; if (a >= 1 && a <= 6) return a; if (S && visit_level == S->level) return visit_act; progress(); static const unsigned char of[] = { 9, 24, 12, 5, 4, 7, 22, 8, 23, 10, 11, 36, 13, 14, 15 }; int c = -1, first = 0, last = 1; for (int i = 0; i < 15; i++) if (S && S->level == of[i]) c = i; if (c < 0) return 1;
    for (int b = 0; b < 6; b++) for (int i = 0; i < ngot; i++) if (GOT_[i].course == c && GOT_[i].bit == b) { last = b + 1; if (!first && !(have[c] >> b & 1)) first = b + 1; } return first ? first : last; }
/* Odyssey's Mario put somewhere: his collision sweeps there from the last place it knows, and a ledge between would hold him, so that place goes along */
static void puts_(uint64_t pose, V p) {
    uint64_t c = r64(r64(mptr + COLLIDER) + 0x30); V was, at; if (okp(c) && rd(c + 0x28, &was, 12) && rd(pose + 8, &at, 12) && dist(was, at) < 400) wr(c + 0x28, &p, 12); wr(pose + 8, &p, 12); }
/* debug: a line in the file SM64_CMD names is done once and the file removed. "place x y z": Mario there, in both games */
static void command(void) {
    static const char *f; static int in; if (!in++) f = getenv("SM64_CMD"); if (!f) return; FILE *c = fopen(f, "r"); if (!c) return; char l[200] = ""; fgets(l, 200, c); fclose(c); remove(f); float x, y, z;
    if (!strncmp(l, "exit", 4)) { want_out = 1; return; }
    { int n; void (*set)(int) = (void *)GetProcAddress(GetModuleHandleW(L"sm64core.dll"), "core_lives"); if (sscanf(l, "lives %d", &n) == 1) { if (set) set(n); return; } }
    { float a; if (sscanf(l, "face %f", &a) == 1) { void (*face)(float) = (void *)GetProcAddress(GetModuleHandleW(L"sm64core.dll"), "core_face"); if (face) face(a); return; } }
    if (!strncmp(l, "heal", 4)) { void (*heal)(void) = (void *)GetProcAddress(GetModuleHandleW(L"sm64core.dll"), "core_heal"); if (heal) heal(); return; }
    if (sscanf(l, "place %f %f %f", &x, &y, &z) == 3) { V p = { x, y, z }; uint64_t pose = r64(mptr + 0x50); if (pose) puts_(pose, p); mario = p; C.place(x, y, z); if (LOG) fprintf(LOG, "%d placed at %.0f %.0f %.0f\n", ticks, x, y, z); } }
/* Mario 64's own moves: his code gets the pad, its Mario is shown, and Odyssey's goes along unseen (he still takes the stars, pipes and doors) */
static int driving; static uint64_t taken; static V m0, m1, put_; static float y0_, y1_; static int touching, shown = -1000; static V at_star;          /* shown: when a star last came out: Odyssey's little scene for it moves its Mario, and that is no way to go */
static Pad64 pad64(void) {
    Pad64 p = { 0 }; uint64_t b = PADNOW.b; p.buttons = (b & 3 ? 0x8000 : 0) | (b & 12 ? 0x4000 : 0) | (b & 0x300 ? 0x2000 : 0); float x = PADNOW.lx / 32767.f * 84, y = PADNOW.ly / 32767.f * 84;
    p.x = x > 80 ? 80 : x < -80 ? -80 : x; p.y = y > 80 ? 80 : y < -80 ? -80 : y; { static float last; float v[6]; if (cam && rd(cam + 0x38, v, 24) && hypotf(v[0] - v[3], v[2] - v[5]) > 1) last = atan2f(v[0] - v[3], v[2] - v[5]) / RAD; p.camyaw = last ? last : .01f; }
    if (!opt(O_CAMERA)) { int rx = PADNOW.rx, ry = PADNOW.ry; p.buttons |= (rx > 18000 ? 1 : rx < -18000 ? 2 : 0) | (ry < -18000 ? 4 : ry > 18000 ? 8 : 0) | (b & 0x80 ? 0x10 : 0); }          /* (the C buttons, and R) */
    return p; }        /* (where the camera stands, seen from what it looks at) */
/* Under water the player picks whose animation he sees (options.h, swim), whoever moves him. swims: 1 Mario 64 moves him and Odyssey's Mario is the one seen, 2 the other way round */
static int swims; static float swim_pitch;
static void swim_look(int mine, Follow *f) {
    static unsigned was; static const char *name; const char *n = 0; swims = 0;
    if (mine && driving && !taken && opt(O_SWIM) && anim_was && (st.action & 0x1C0) == 0xC0 && st.action & 0x2000) {
        unsigned a = st.action & 0x1FF; int top = C.sea && st.y > C.sea(0) - 140, on = st.vf > 3; float lean = .35f;
        if (a == 0xC5 || a == 0xC6 || a == 0xC8) n = "DamageSwim"; else if (a == 0xC4 || a == 0xC7) n = "DeadWater"; else if (a == 0xE2) n = "SwimFallIn";
        else if (a == 0xD0 || a == 0xD3 || a == 0xE0 || a == 0xE1) n = "SwimStand";          /* (not Odyssey's cap throw for the punch: his cap would be gone) */ else if (a == 0xD2 || a == 0xD5 || a == 0xD6) n = "SwimHeadSliding", lean = 1; else n = top ? on ? "SwimSurfaceNormal" : "SwimStandSurface" : on ? "SwimStandMove" : "SwimStandWait";
        swims = 1; swim_pitch += (st.pitch * lean - swim_pitch) * .3f; int again = (a == 0xD0 || a == 0xE1) && (was & 0x1FF) != a;          /* (a stroke each time) */
        if (n != name || again) { swim_as = name = n; InterlockedIncrement(&swim_ver); if (LOG && getenv("SM64_ANIMS")) fprintf(LOG, "%d swims %s action %x speed %.0f\n", ticks, n, st.action, st.vf); } }
    else { if (swim_as) { swim_as = 0; name = 0; if (LOG && getenv("SM64_ANIMS")) fprintf(LOG, "%d swims no more\n", ticks); } swim_pitch = 0;
        if (!mine && !opt(O_SWIM) && !taken && !strncmp(anim_is, "Swim", 4)) {          /* Odyssey moves him, Mario 64's animation: a stroke whenever Odyssey starts one */
            static LONG seen; static int stroke = 1; int s = !strcmp(anim_is, "SwimStand") || !strncmp(anim_is, "SwimHead", 8) || !strcmp(anim_is, "SwimDive"); if (seen != anim_n) { seen = anim_n; if (s) stroke = stroke > 1000 ? 2 : stroke + 1; }
            float v = hypotf(f->vx, f->vz); swims = 2; f->swim = s || stroke > 1 && v + fabsf(f->vy) > 6 ? stroke : 1; if (f->swim == 1) stroke = 1; float to = v + fabsf(f->vy) > 6 ? atan2f(f->vy, v + 6) / RAD : 0; swim_pitch += (to - swim_pitch) * .25f; f->pitch = swim_pitch; f->action = f->swim == 1 ? 0x380022C0 : 0x300024D0; } }
    was = st.action; }
static void drive(float k) {                                       /* Odyssey's Mario to where Mario 64's is */
    V p = { m0.x + (m1.x - m0.x) * k, m0.y + (m1.y - m0.y) * k, m0.z + (m1.z - m0.z) * k }; uint64_t pose = r64(mptr + 0x50); if (!pose) return; Q q = facing(swims == 1 ? -swim_pitch : 0, y0_ + wrap(y1_ - y0_) * k, 0); float s[3]; if (touching < 2 && C.near_ && C.near_(s)) { float dx = p.x - s[0], dy = p.y + 80 - s[1], dz = p.z - s[2], d = sqrtf(dx * dx + dy * dy + dz * dz); if (d > 1 && d < 200) { float k_ = 200 / d; p.x = s[0] + dx * k_; p.y = s[1] + dy * k_ - 80; p.z = s[2] + dz * k_; } }          /* (held a little back from a star, on his own way to it, until he has it by Mario 64's rules: Odyssey stops everything at once, and both would be seen; not sideways, the camera follows him) */
    if (touching > 1 && touching < 30) p = at_star;          /* (Odyssey's star has a smaller reach: by Mario 64's he has it) */ puts_(pose, p); wr(pose + 0x14, &q, 16); put_ = p;
    { uint64_t air = r64(mptr + AIR); float was; if (okp(air) && rd(air, &was, 4) && was >= 0 && was <= 1) { static const struct { float left; int frames; } full = { 1, -1000 }; wr(air, &full, 8); } }          /* (Odyssey's own air never runs out, and its ring, which comes when the count reaches 1, stays away: Mario 64's air is his health) */
    blank_until = r64(B + FRAME) + 6; }
/* a star taken: its dance and the way out of the level are Odyssey's, so Mario 64's Mario goes at once (the dance stops our steps) and he is not
 * driven again before the next level: this one is being taken down, and its actors with it. (Still here 20 s later: it was no way out) */
static void took(uint64_t f) {
    static uint64_t since; if (mnerve == GOT) { if (!taken) { since = f; hide_want = 0; show_now = 1; driving = 0; for (int i = 0; i < S->nc; i++) { Copy *c = &S->c[i]; if (c->key && c->dl >= 0 && !strncmp(C.dl(c->dl % SOLIDTREE), "mario_", 6)) { c->key = 0; for (int j = 0; j < c->n; j++) away(&c->part[j]); } } if (LOG) fprintf(LOG, "%d a star is taken\n", ticks); } taken = f; if (f - since > 8) hide_off = 1; }
    else if (taken && f - taken <= 1200) hide_off = 1;
    else if (taken && f - taken > 1200) taken = 0, show_now = 0, hide_off = 0; }
/* out of a level: Mario is put into one of two zones far above it (world.py, ways) and Odyssey changes the level itself. 1 exit course, 2 a life lost. (Still here after 5 s: no such way, in again) */
static void arrive(void) {                                          /* he comes into a course as in the original, from above: Odyssey's Mario has long fallen while the level loaded (through a floor that was not there yet, or to the bottom of the sea) */
    static int (*in)(float *); if (!in) in = (void *)GetProcAddress(GetModuleHandleW(L"sm64core.dll"), "core_arrive"); float p[3]; uint64_t pose = mptr ? r64(mptr + 0x50) : 0;
    if (in && pose && in(p)) { V q = { p[0], p[1], p[2] }; puts_(pose, q); mario = q; if (LOG) fprintf(LOG, "%d he arrives at %.0f %.0f %.0f\n", ticks, q.x, q.y, q.z); } }
static int leaving; static uint64_t left; static V way_in;          /* way_in: where he came into this level */
static void leave(int how) { if (leaving || taken || !S || S->level == 6 || S->level == 16) return; leaving = how; left = r64(B + FRAME); if (LOG) fprintf(LOG, "%d out: %s\n", ticks, how == 1 ? "exit course" : how == 3 ? "fallen into the moat" : "a life lost or an old star"), fflush(LOG); }
static int gone(uint64_t f) {
    if (want_out) { want_out = 0; if (!(opt(O_MOVES) == 0 && st.action & 0x800)) leave(1); }                  /* (not in the air, as the original) */
    if (!leaving) return 0; if (f - left > 300) { if (LOG) fprintf(LOG, "%d no way out\n", ticks); leaving = 0; C.go(S->level, S->area, act_()); return 0; }
    V p = { leaving == 1 ? 0 : leaving == 2 ? 8000 : leaving == 3 ? -8000 : 16000 + 5000 * (leaving - 10), 27000, 0 }; uint64_t pose = r64(mptr + 0x50); static uint32_t was; if (pose && mstep != was) puts_(pose, p); was = mstep; blank_until = f + 30;          /* (only on a frame he stepped in: once the level is taken down his place in memory is another's) */
    hide_off = f - left > 8; return 1; }
static void view(void) {                                           /* is a wall between him and the camera? (outside the castle only when it stays: Odyssey's camera finds its own way there mostly) */
    static int shut, open_; static float r; static uint64_t of; if (!driving || !cam || !C.ray) { shut = 0; r = 0; view_reach = 0; return; } if (of != mptr) of = mptr, shut = S->level == 6 ? 6 : 0;          /* (just come in: at once) */
    float h[3] = { put_.x, put_.y + 110, put_.z }, e[3] = { eye.x, eye.y, eye.z }, l = dist(*(V *)h, eye), d = l < 6000 ? C.ray(h, e) : -1; for (int i = 0; i < 3; i++) view_head[i] = h[i];
    if (d >= 0 && d < l - 30) { open_ = 0; if (++shut > (S->level == 6 ? 6 : 15)) { float w = d - 25 > 130 ? d - 25 : 130; if (!r && LOG) fprintf(LOG, "view drawn in: %.0f of %.0f at picture %llu\n", w, l, (unsigned long long)r64(B + FRAME)); r = !r || w < r ? w : r + (w - r) * .15f; } }
    else { shut = 0; if (r && ++open_ > 20 && (r += 25) >= l) r = 0; }          /* (free again for a while: back out by and by) */
    view_reach = r; }
/* Mario 64's own camera (options.h, camera): Lakitu's place of the last two steps, between them for the pictures in between. While Odyssey tells something itself (a star, a way out) its own is seen */
static float lak[2][7]; static int lakon;
static void lakitu(void) { float v[7]; int on = driving && !opt(O_CAMERA) && C.camera && opt(O_MOVES) == 0; if (!C.camera || !C.camera(on, v) || !on) { lakon = 0; return; }
    memcpy(lak[0], lak[1], sizeof v); memcpy(lak[1], v, sizeof v); if (!lakon || dist(*(V *)lak[0], *(V *)v) > 900) memcpy(lak[0], v, sizeof v); lakon = 1; }
static void own_view(float k) {
    if (!lakon || !driving || taken || leaving || dist(*(V *)lak[1], *(V *)(lak[1] + 3)) < 1) { view_mine = 0; return; } float v[6]; for (int i = 0; i < 6; i++) v[i] = lak[0][i] + (lak[1][i] - lak[0][i]) * k;
    view_head[0] = put_.x; view_head[1] = put_.y + 110; view_head[2] = put_.z; for (int i = 0; i < 6; i++) view_own[i] = v[i]; view_reach = 0; view_mine = 1; eye = *(V *)v; aim = *(V *)(v + 3); top = (V){ 0, 1, 0 }; }
/* Odyssey's own effects are quiet while Mario 64's play. The player's volume for them stands in the port's settings (exactly 1.6.0; looked up in the code that saves it) and is back as soon as nothing moves: a menu, a pause, another level */
static uint64_t stepped; static int quiet_was = -1;
static uint64_t stept;                                              /* when the last step was */
static void feed(void) {                                            /* Mario 64's sound has a clock of its own, as on his console: whenever there is little left, the next bit; none while nothing moves */
    if (!C.hear || !mready || opt(O_SOUND) == 1 || !stept || GetTickCount64() - stept > 150) return; const short *a; for (int i = 0; i < 6 && fx_left() < 1300; i++) { int k = C.hear(&a); sounds(a, k); } }
static void own_sounds(int quiet) {
    static int *v, tried; if (!tried++) { uint8_t *e = (uint8_t *)GetModuleHandleW(0), k[7]; static const uint8_t LD[3] = { 0x44, 0x8B, 0x0D }; if (rd((uint64_t)e + 0x38d33, k, 7) && !memcmp(k, LD, 3)) v = (int *)(e + 0x38d3a + *(int *)(k + 3)); if (LOG) fprintf(LOG, "Odyssey's volume: %s\n", v ? "found" : "another version"); }
    if (!v) return; if (quiet && quiet_was < 0 && *v > 0) { quiet_was = *v; *v = 0; } else if (!quiet && quiet_was >= 0) { if (!*v) *v = quiet_was; quiet_was = -1; } }
/* The star select, by the original's rules (star_select.c): to be had are the stars he has and the first he has not; what comes later is not shown. A, + : go; B: back to the castle (not in the original, that has no way back). */
static int title_act, title_at; static int sel, sel_t, sel_go, sel_was, sel_hold, sel_course;
static void page_show(int on) { static float size[6]; Page p = { 0 }; int c = sel_course, got = have[c] & 63; if (on) { p.on = 1; p.got = got; p.at = sel - 1; int first = 0; for (int i = 0; i < 6; i++) if (got >> i & 1) p.n = i + 1; else if (!first) first = i + 1; if (first > p.n) p.n = first;
        for (int i = 0; i < 6; i++) { float to = i == p.at ? 1.3f : 1; if (!sel_t) size[i] = 1; size[i] += size[i] < to - .01f ? .05f : size[i] > to + .01f ? -.05f : 0; p.size[i] = size[i]; } static int since, last; if (last != sel || !sel_t) last = sel, since = sel_t; p.turn = (sel_t - since) / 2 % 32;
        unsigned short t[512]; int n = 0, k = 0, j = 0; if (C.title(sel, t, 512)) { while (t[n] && t[n] != '\n') { if (n < 63) p.text[1][n] = t[n]; n++; } if (t[n]) for (n++; t[n + k] && k < 63; k++) p.text[0][k] = t[n + k]; } if (c > 8) p.text[2][j++] = '1'; p.text[2][j] = '0' + (c + 1) % 10; }
    page_[(page_ver + 1) & 3] = p; InterlockedIncrement(&page_ver); }
static int sel_can(int i) { int got = have[sel_course]; if (i < 1 || i > 6) return 0; if (got >> (i - 1) & 1) return 1; for (int b = 0; b < i - 1; b++) if (!(got >> b & 1)) return 0; return 1; }
static void sel_open(int act) { sel = act; sel_t = 0; sel_go = 0; sel_was = -1; sel_hold = 0; over_tune = "0D"; if (C.play) C.play(-1); if (LOG) fprintf(LOG, "star select: course %d, stars %x, star %d first\n", sel_course + 1, have[sel_course] & 127, act); page_show(1); }
static int choosing(void) {                                         /* one picture of it -> 1: still on it */
    if (!sel) return 0; stept = GetTickCount64(); feed(); int b = PADNOW.b & 0x5CFF, x = PADNOW.lx > 23000 || PADNOW.b & 0x4000 ? 1 : PADNOW.lx < -23000 || PADNOW.b & 0x1000 ? -1 : 0; b &= 0x0C03; int now = sel_was < 0 ? 0 : b & ~sel_was; if (sel_t >= 22 || sel_was < 0 || !b) sel_was = b;          /* (as the original, deaf for its first third of a second; a button held since before counts for nothing) */
    if (!sel_go) { if (x) { if (sel_hold == 0 || sel_hold == 20) { int i = sel; do i = (i - 1 + x + 6) % 6 + 1; while (!sel_can(i)); if (i != sel) { sel = i; if (C.play && opt(O_SOUND) != 1) C.play(0); } if (sel_hold) sel_hold = 16; } sel_hold++; } else sel_hold = 0;
        if (sel_t >= 22 && now & 0x401) { sel_go = 1; if (C.play && opt(O_SOUND) != 1) C.play(1); if (LOG) fprintf(LOG, "star select: star %d\n", sel); }
        else if (sel_t >= 22 && now & 2) { if (LOG) fprintf(LOG, "star select: back to the castle\n"); sel = 0; over_tune = 0; leave(2); return 1; } }
    else if (++sel_go > 60) { int a = visit_act = sel; { uint64_t t = GetTickCount64(); int in = C.go(S->level, S->area, a); progress(); if (LOG) fprintf(LOG, "star select: mission %d begun: %d, %d ms\n", a, in, (int)(GetTickCount64() - t)); arrive(); way_in = mario; C.place(mario.x, mario.y, mario.z); } title_act = 0; sel = 0; over_tune = 0; page_show(0); driving = 0; return 1; }
    page_show(1); sel_t++; return 1; }
                                     /* come in from the castle: the star's name for three seconds */
static void step(void) {
    command(); if (ticks % 30 == 0) opt_look();
    int mine = opt(O_MOVES) == 0, now = (mine || st.busy) && hooked && !taken; Pad64 pad = { 0 }; Follow f = follow();
    if (LOG && getenv("SM64_NERVE") && driving && dist(mario, put_) > 40) { int seen = 0; for (int i = 0; i < nbodies; i++) { uint8_t b[8] = { 0 }; rd(r64(BODY[i].actor + 0x100), b, 8); seen += !b[5] && !b[0]; } fprintf(LOG, "%d astray %.0f by %.0f %.0f %.0f nerve %llx step %u seen %d\n", ticks, dist(mario, put_), mario.x - put_.x, mario.y - put_.y, mario.z - put_.z, (unsigned long long)mnerve, mstep, seen); }
    if (now && driving && dist(mario, put_) > 700 && ticks - shown < 90 && ticks >= shown) { if (LOG) fprintf(LOG, "%d back from %.0f %.0f %.0f to %.0f %.0f %.0f\n", ticks, mario.x, mario.y, mario.z, put_.x, put_.y, put_.z); mario = put_; f = follow(); }
    if (now && ((!driving && mine) || dist(mario, put_) > 700 && !touching)) { if (mine || driving) C.place(mario.x, mario.y, mario.z); m0 = m1 = put_ = mario; if (LOG) fprintf(LOG, "%d Mario 64 drives from %.0f %.0f %.0f\n", ticks, mario.x, mario.y, mario.z); }
    { static uint64_t of; static int at, looks; if (fresh || of != mptr) { fresh = 0; of = mptr; at = ticks; looks = 0; } static const int when[] = { 0, 3, 20, 80 }; if (looks < 4 && ticks - at >= when[looks]) { looks++; bodies(); } }        /* (four times: at first not all of him is there) */
    swim_look(mine, &f); hide_want = (now && swims != 1 || swims == 2) && !(touching && touching < 30);                                    /* (at the star he steps aside a moment before Odyssey stops everything for the dance) */
    if (now && !driving) m0 = m1 = put_ = mario, y0_ = y1_ = f.yaw; driving = now; goes_along = now; if (mine && driving) f.on = 0; if (driving) pad = pad64();
    if (C.says) { static unsigned short was[512]; unsigned short now_[512]; int open = C.says(opt(O_TALK) == 0 && talk_in, now_, 512); if (opt(O_TALK)) now_[0] = 0; if (!open && !now_[0] && title_act && !opt(O_TITLE) && C.title && talk_in) { if (!title_at) title_at = ticks; if (ticks - title_at < 100) C.title(title_act, now_, 512); else title_act = 0; } int l = 0; while (now_[l]) l++; if (memcmp(was, now_, 2 * l + 2)) {          /* (another page, or none) */
        memcpy(was, now_, 2 * l + 2); memcpy(talk_text[(talk_ver + 1) & 1], now_, 2 * l + 2); talk_open = l > 0; InterlockedIncrement(&talk_ver); if (LOG) { fprintf(LOG, "%d says %d: ", ticks, open); for (int i = 0; i < l; i++) fputc(now_[i] == '\n' ? '|' : now_[i] < 127 ? now_[i] : '*', LOG); fputc('\n', LOG); } } }
    if (C.doors) C.doors(S->doors); const Piece *p; const Solid *q; int n = npiece = C.tick(&f, &pad, &p, &st); stept = GetTickCount64(); lakitu(); feed(); if (LOG && ticks % 150 == 0) fprintf(LOG, "%d sound: %d waiting, ran out %d times\n", ticks, (int)(fxw - fxat), fxdry); stepped = r64(B + FRAME); own_sounds(driving && opt(O_SOUND) == 0); lost = 0; coins64 = st.coins; lives64 = st.lives; if (!mine) { static int purse = -1; if (st.hurt > 0) hit8 = (st.hurt + 3) / 4; if (st.bounced > 0) bounce = st.bounced; if (purse >= 0 && st.coins > purse) InterlockedExchangeAdd(&heal8, st.coins - purse); purse = st.coins; } hp64 = mine && hooked ? st.health < 0 ? 0 : st.health > 8 ? 8 : st.health : -1;
    if (driving && LOG && getenv("SM64_PADLOG") && ticks % 5 == 0) fprintf(LOG, "%d pad %x %d %d cam %.0f -> yaw %.0f speed %.0f action %x at %.0f %.0f %.0f pitch %.1f stars %d\n", ticks, pad.buttons, pad.x, pad.y, pad.camyaw, st.yaw, st.vf, st.action, st.x, st.y, st.z, st.pitch, st.stars);
    if (driving && (st.level != S->level || st.area != S->area)) {                 /* he lost a life there and was thrown out of the painting */
        if (LOG) fprintf(LOG, "%d Mario 64's Mario left the level (now %d %d), lives %d%s\n", ticks, st.level, st.area, st.lives, st.warp == 2 ? ": game over" : ""), fflush(LOG);
        if (S->level == 6 || S->level == 16) { C.go(S->level, S->area, 1); progress(); mario = put_ = m0 = m1 = way_in; C.place(mario.x, mario.y, mario.z); if (C.behind) C.behind(); return; }          /* (the castle: back to where he came in) */
        leave(st.level == 16 ? 3 : 2); return; }          /* (3: fallen out of a cap's course, alive) */
    if (st.door && !leaving && !taken) { leaving = 9 + st.door; left = r64(B + FRAME); if (LOG) fprintf(LOG, "%d through the door to %d\n", ticks, st.door - 1), fflush(LOG); }
    { static int at_door, half; static V in; V now_ = { st.x, st.y, st.z }; int d = driving && (st.action == 0x1320 || st.action == 0x1321 || st.action == 0x1331); if (d && !at_door) in = now_, half = 0; int mid = d && !half && dist(in, now_) > 150; if (mid) half = 1; if (mid || at_door && !d && driving) { behind_until = r64(B + FRAME) + 5; if (LOG) fprintf(LOG, "%d through a door at picture %llu%s\n", ticks, (unsigned long long)r64(B + FRAME), mid ? ", half way" : ""); } at_door = d; }          /* (or the camera stays on the other side, in the wall) */
    if (driving) { m0 = m1; y0_ = y1_; m1 = (V){ st.x, st.y, st.z }; y1_ = st.yaw; if (dist(m0, m1) > 600) m0 = m1; }
    { float v[3]; int was = touching; int on = driving && C.touch(v); touching = on || driving && was && was < 16 ? was + 1 : 0;          /* (one touch is enough, as in the original: he is held to it until Odyssey has seen it too) */
        { static float y; if (on) at_star = (V){ v[0], 0, v[2] }, y = v[1]; if (touching) at_star.y = y + 10 + (touching < 10 ? touching * 10 : 100); }          /* (and up to it: Odyssey's hangs higher) */ if (touching) { if (!was && LOG) fprintf(LOG, "%d touches a star at %.0f %.0f %.0f\n", ticks, v[0], v[1], v[2]); } }
    { static const char *w = (char *)1; float v[7]; if (w == (char *)1) w = getenv("SM64_FIND"); if (w && LOG && C.find && C.find(w, v)) fprintf(LOG, "find %d %.1f %.1f %.1f yaw %.1f action %.0f health %.0f held %.0f stars %x\n", ticks, v[0], v[1], v[2], v[3], v[4], v[5], v[6], C.stars()); }          /* (tests) */
    { static const char *w = (char *)1; if (w == (char *)1) w = getenv("SM64_WATCH"); if (w && LOG) {       /* (tests: Mario and the pieces of one creature, every tick) */
        for (int i = 0; i < n; i++) if (strstr(C.dl(p[i].dl), w)) { const float *m = p[i].m; fprintf(LOG, "watch %d %s %.1f %.1f %.1f x %.3f %.3f %.3f y %.3f %.3f %.3f\n", ticks, C.dl(p[i].dl), m[9], m[10], m[11], m[0], m[1], m[2], m[3], m[4], m[5]); }
        fprintf(LOG, "me %d %.1f %.1f %.1f yaw %.0f speed %.1f action %x talk %d health %d\n", ticks, st.x, st.y, st.z, st.yaw, st.vf, st.action, st.dialog, st.health); fflush(LOG); } }
    for (int i = 0; i < S->nc; i++) S->c[i].used = 0; for (int i = 0; i < S->ns; i++) S->s[i].used = 0;
    int inmetal = 0; for (int i = 0; i < n && !inmetal; i++) inmetal = !strncmp(C.dl(p[i].dl), "mario_metal_", 12);
    for (int i = 0; i < n; i++) { if ((!driving && swims != 2 || swims == 1 || touching && touching < 30) && !strncmp(C.dl(p[i].dl), "mario_", 6)) continue; if (touching && !strncmp(C.dl(p[i].dl), "bowser_key", 10)) continue; if (S->nw + S->nh && !strncmp(C.dl(p[i].dl), "star_seg3", 9)) { const char *n_ = ""; C.solid(p[i].obj, 0, &n_); if (!strncmp(n_, "bhvStar", 7) && strncmp(n_, "bhvStarDoor", 11) || !strncmp(n_, "bhvSpawnedStar", 14)) continue; }          /* (Odyssey's star stands for it: not two) */          /* (he has it) */ float sp; int dl = coin(p[i].dl, &sp); if (inmetal && !strncmp(C.dl(p[i].dl), "mario_", 6)) dl += METAL; if (opt(O_TREES) || opt(O_COINS)) for (int j = 0; j < S->nc; j++) if (S->c[j].dl == dl + SOLIDTREE && (S->c[j].turns ? opt(O_COINS) : opt(O_TREES))) { dl += SOLIDTREE; break; }
        float ma[12]; memcpy(ma, p[i].m, sizeof ma); if (ma[0] * (ma[4] * ma[8] - ma[5] * ma[7]) - ma[1] * (ma[3] * ma[8] - ma[5] * ma[6]) + ma[2] * (ma[3] * ma[7] - ma[4] * ma[6]) < 0) for (int j = 0; j < S->nc; j++) if (S->c[j].dl == dl + MIRROR) { dl += MIRROR; for (int k = 0; k < 3; k++) ma[k] = -ma[k]; break; }
        int key = (p[i].obj + 1) << 8 | (p[i].nth & 255); Copy *c = 0, *fr = 0; int any = 0;
        for (int j = 0; j < S->nc; j++) if (S->c[j].dl == dl) { any = 1; if (S->c[j].key == key) { c = &S->c[j]; break; } if (!S->c[j].key && !fr) fr = &S->c[j]; }
        Pose o; o.p = *(V *)&p[i].m[9]; o.q = quat(ma, &o.s); if (!c) { if (!fr) { lost += any; if (LOG && ticks % 150 == 0) fprintf(LOG, "   %s for %s: %s\n", any ? "no more" : "none", C.dl(p[i].dl), C.dl(dl % SOLIDTREE)); continue; } c = fr; c->key = key; c->b = o; }
        c->a = dist(c->b.p, o.p) > 600 ? o : c->b; c->b = o; c->flat = p[i].flat; c->spin = sp; c->used = 1; }
    for (int i = 0; i < S->nc; i++) if (S->c[i].key && !S->c[i].used) { S->c[i].key = 0; S->c[i].gone = 1; }          /* (it goes a picture later, in show: with another head for a blink there would be one without any) */
    n = C.solids(&q);
    if (LOG && getenv("SM64_PADLOG")) for (int i = 0; i < n; i++) { const float *m = q[i].m; if (strstr(q[i].shape, "whomp_seg6") && m[0]*m[0] + m[1]*m[1] + m[2]*m[2] > 3) fprintf(LOG, "king %d %.1f %.1f %.1f up %.3f fwd %.3f %.3f body %.3f %.3f talk %d\n", ticks, m[9], m[10], m[11], m[4] / 2, m[6], m[8], m[3], m[5], st.dialog); }
    for (int i = 0; i < n; i++) { Pose o; o.p = *(V *)&q[i].m[9]; o.q = quat(q[i].m, &o.s); float s = o.s.x; Body *b = 0, *fr = 0; for (int j = 0; j < S->ns; j++) if (!strcmp(S->s[j].shape, q[i].shape) && fabsf(S->s[j].scale - s) < .06f * s) { if (S->s[j].key == q[i].obj + 1) { b = &S->s[j]; break; } if (!S->s[j].key && !fr) fr = &S->s[j]; }
        o.s = (V){ 1, 1, 1 }; if (!b) { if (!fr) continue; b = fr; b->key = q[i].obj + 1; b->b = o; } b->a = b->b; b->b = o; b->used = 1; }
    for (int i = 0; i < S->ns; i++) if (S->s[i].key && !S->s[i].used) { S->s[i].key = 0; away(&S->s[i].part); }
    unsigned stars = C.stars(); if (C.had && driving) stars &= ~C.had(); for (int i = 0; i < S->nh; i++) if (there(&S->h[i].part)) { V at = S->h[i].at; int out = stars >> S->h[i].star & 1; float v[3]; if (out && C.starat && C.starat(S->h[i].star, v) == 2) { out = touching > 0; at = (V){ v[0], v[1] + 75, v[2] }; if (LOG && getenv("SM64_FIND")) fprintf(LOG, "key at %.0f %.0f %.0f\n", v[0], v[1], v[2]); } wr(S->h[i].part.pose + 8, out ? &at : &S->h[i].part.park, 12); }          /* stars of some missions only; Bowser's: his key is drawn, the star comes when Mario has it */
    if (LOG && touching && getenv("SM64_FIND")) for (int i = 0; i < S->nw; i++) { V v = { 0 }; uint8_t b[8] = { 0 }; int is = there(&S->w[i].part); if (is) rd(S->w[i].part.pose + 8, &v, 12), rd(r64(S->w[i].part.actor + 0x100), b, 8); fprintf(LOG, "%d held %d: star %d since %d there %d at %.0f %.0f %.0f flags %x %x %x %x %x %x, he %.0f %.0f %.0f\n", ticks, touching, S->w[i].star, S->w[i].t, is, v.x, v.y, v.z, b[0], b[1], b[2], b[3], b[4], b[5], mario.x, mario.y, mario.z); }
    for (int i = 0; i < S->nw; i++) if (S->w[i].t || (stars >> S->w[i].star & 1)) { if (!S->w[i].t && LOG) fprintf(LOG, "%d star %d comes\n", ticks, S->w[i].star), fflush(LOG); int t = S->w[i].t++; if (!t) shown = ticks; if ((t == 0 || t == 32) && there(&S->w[i].part)) { uint8_t dead = t == 0; wr(r64(S->w[i].part.actor + 0x100), &dead, 1); } }
    if (LOG && (st.hurt || st.bounced || ticks % 150 == 0)) { fprintf(LOG, "%d mario %.0f %.0f %.0f action %x pieces %d lost %d solids %d hurt %d bounced %d coins %d dialog %d busy %d\n", ticks, mario.x, mario.y, mario.z, f.action, npiece, lost, n, st.hurt, st.bounced, st.coins, st.dialog, st.busy); fflush(LOG); }
}
int direct(HANDLE game, const wchar_t *file, FILE *log) {
    H = game; LOG = log; if (!load(file)) return 1; B = (uint64_t)GetModuleHandleW(0); uint64_t last = 0, who = 0; int age = 0, live = 0, half = 0, still = 0; uint32_t s0 = 0; if (LOG) fprintf(LOG, "%d levels\n", nst), fflush(LOG);
    for (;;) {
        uint64_t f = r64(B + FRAME); if (f == last) { feed(); Sleep(1); continue; } last = f; if (f - stepped > 8) own_sounds(0), view_mine = 0; char nm[64] = { 0 }; if (!(f % 4)) { rd(B + STAGE, nm, 63); music(nm); }
        mptr = r64(B + MARIO); uint64_t pose = mptr ? r64(mptr + 0x50) : 0, scene = mptr ? mptr * 31 + r64(mptr + 0xf8) : 0;          /* (not their xor: they lie the same way apart in every level, and a change of level went unseen) */
        if (!pose || !rd(pose + 8, &mario, 12)) continue;
        int other = 0; if (*nm && S && live && strcmp(nm, S->name)) for (int i = 0; i < nst; i++) other |= !strcmp(stages[i].name, nm);          /* (a new Mario in the very same place: the level's name tells) */
        if (scene != who || other) { who = scene; age = 0; napart = 0; taken = 0; touching = 0; shown = -1000; nbodies = 0; fresh = 1; show_now = 0; hide_off = 0; leaving = 0; want_out = 0; driving = 0;          /* (driving: or he is pulled to where he stood in the last level) */
             over_tune = 0; rd(B + STAGE, nm, 63); Stage *t = 0; for (int i = 0; i < nst; i++) if (!strcmp(stages[i].name, nm)) t = &stages[i];
            if (t != S || !live) { S = t; live = 0; } else { live = 0; for (int i = 0; i < np; i++) if (there(parts[i])) live++; else parts[i]->actor = 0; }
            continue; }
        age++; if (!live) { char on[64] = { 0 }; rd(B + STAGE, on, 63); if (!S || strcmp(on, S->name)) for (int i = 0; i < nst; i++) if (!strcmp(stages[i].name, on)) { S = &stages[i]; age = 1; if (LOG) fprintf(LOG, "late: %s\n", on), fflush(LOG); break; } }          /* the name was read while it changed: without this the whole visit went without our part */
        if (!S) continue;
        if (!live && (near1 && (age == 2 || age == 6 || age == 10 || age == 14) || age == 20 || age == 90 || age == 240)) { for (int i = 0; i < S->nc; i++) S->c[i].key = 0; for (int i = 0; i < S->ns; i++) S->s[i].key = 0; for (int i = 0; i < S->nw; i++) S->w[i].t = 0; gather(); for (int i = 0; i < np; i++) parts[i]->actor = 0; live = look(age < 20); if (age < 20 && live < np) { live = 0; continue; }          /* (not all there yet: a moment later) */
            if (S->level == 6 || S->level == 16) visit_level = 0; int a_ = act_(); if (S->level) visit_level = S->level, visit_act = a_; int in = live && S->level ? C.go(S->level, S->area, a_) : 0; progress(); if (LOG) fprintf(LOG, "%llu %s: %d of %d parts, in level %d mission %d\n", (unsigned long long)f, S->name, live, np, in, a_), fflush(LOG); if (!in) live = 0; else { static int from; int cs = S->level == 6 || S->level == 16; arrive(); way_in = mario; C.place(mario.x, mario.y, mario.z); if (C.behind) C.behind(); title_act = from && !cs ? a_ : 0; title_at = 0; sel = 0; if (title_act && !opt(O_SELECT) && !getenv("SM64_ACT") && C.title && (sel_course = course_()) >= 0) sel_open(a_); if (S->level) from = cs; } }
        if (!live) continue;
        if (!living(mptr)) continue;
        uint64_t k = r64(mptr + 0x90); mnerve = r64(k + 8) - 0x7000000000ull; mstep = r32(k + 24); { static uint64_t w; if (LOG && mnerve != w && getenv("SM64_NERVE")) fprintf(LOG, "%d nerve %llx\n", ticks, (unsigned long long)mnerve); w = mnerve; }
        { static uint64_t w; static int since; static int danced; int dance = driving && (st.action == 0x1302 || st.action == 0x1303 || st.action == 0x1307); if (dance && !danced) { since = ticks; start("01", 1); duck = 0; if (LOG) fprintf(LOG, "%d an old star again\n", ticks); } danced = dance;          /* (one he had: Mario 64's own dance) */
          if (mnerve != w && mnerve == GOT) since = ticks; if (mnerve == GOT && since && ticks - since == 12) { start("01", 1); duck = 0; } if (duck == 0 && ticks - since > 125) duck = 1; w = mnerve; }          /* a star: its fanfare, the level's tune waits */
        if (gone(f)) continue; if (choosing()) continue; took(f); if (taken) { static uint32_t s1; float v[9]; int on = mnerve == GOT && mstep != s1; s1 = mstep; if (on && cam && opt(O_SKY) == 0 && same(cam) && rd(cam + 0x38, v, 36)) { eye = *(V *)v; aim = *(V *)(v + 3); top = *(V *)(v + 6); for (int i = 0; i < S->nc; i++) if (S->c[i].dl == -2) { Pose o = sky(); put(&S->c[i].part[0], &o); if (there(&S->c[i].part[0])) still_go = S->c[i].part[0].actor; } } continue; }          /* (the sky goes with Odyssey's camera around the dance) */ if (LOG && getenv("SM64_NERVE") && mstep != s0 && still > 8) fprintf(LOG, "%d stood still %d frames, nerve %llx\n", ticks, still, (unsigned long long)mnerve); still = mstep == s0 ? still + 1 : 0; s0 = mstep; if (still) continue; { char on[64] = { 0 }; rd(B + STAGE, on, 63); if (strcmp(on, S->name)) continue; }          /* nothing is touched unless Mario moved on this very frame in this level: while the next one loads, its memory is where the old pieces were */                                     /* (the game is paused) */
        half ^= 1; if (half) { ticks++; if (ticks % 60 == 0) progress(); { Q q; rd(r64(mptr + 0x50) + 0x14, &q, 16); V b = turn(q, (V){ 0, 400, -1000 }); eye = (V){ mario.x + b.x, mario.y + b.y, mario.z + b.z }; }          /* (until the camera is found: behind him) */
            { static int n, still; static uint64_t of; static Stage *in; static V e0, m0; V e1 = e0; if (cam) rd(cam + 0x38, &e1, 12);
            if (dist(e1, e0) > .5f) { e0 = e1; m0 = mario; still = 0; } else if (dist(mario, m0) > 200) still++;           /* (Mario goes and it stays: an old one) */
            if (of != mptr || in != S || still > 20 || !same(cam)) { cam = 0; if (!(n++ % 10)) { findcam(); of = mptr; in = S; still = 0; m0 = mario; } } } step(); } if (driving) drive(half ? .5f : 1.f); if (cam) { float v[9]; if (rd(cam + 0x38, v, 36)) { eye = (V){ v[0], v[1], v[2] }; aim = (V){ v[3], v[4], v[5] }; top = (V){ v[6], v[7], v[8] }; } static FILE *cf; static int ci; if (!ci++) { const char *n = getenv("SM64_CAM"); cf = n ? fopen(n, "w") : 0; } if (cf) { float v[6]; if (rd(cam + 0x38, v, 24)) fprintf(cf, "%u %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f seen %.0f %.0f %.0f %.0f %.0f %.0f\n", r32((uint64_t)GetModuleHandleW(0) + FRAME), v[0], v[1], v[2], v[3], v[4], v[5], mario.x, mario.y, mario.z, view_seen[0], view_seen[1], view_seen[2], view_seen[3], view_seen[4], view_seen[5]), fflush(cf); } } view(); own_view(half ? .5f : 1.f); show(half ? .5f : 1.f);
    }
    return 0;
}
/* Odyssey keeps room for so many things of each kind (48 see-through ground pieces...): more, before the first level loads. Row: name, class, how many. Only when every row is as known (Odyssey 1.4.1) */
static DWORD WINAPI room(void *x) {
    static const struct { uint32_t at, was, now; } R[] = { { 0x12e72b8, 256, 1024 }, { 0x12e7b58, 192, 1024 }, { 0x12e7e98, 256, 1024 }, { 0x12e7f18, 64, 1024 }, { 0x12e8958, 48, 1024 }, { 0x12e7bf8, 128, 512 }, { 0x12e7c18, 192, 512 } };
    for (int t = 0; t < 3000; t++, Sleep(10)) { int ok = 0; for (int i = 0; i < 7; i++) ok += r32(0x7000000000ull + R[i].at + 16) == R[i].was; if (ok < 7) continue;
        for (int i = 0; i < 7; i++) { void *a = (void *)(0x7000000000ull + R[i].at + 16); DWORD o; if (VirtualProtect(a, 4, PAGE_READWRITE, &o)) { *(uint32_t *)a = R[i].now; VirtualProtect(a, 4, o, &o); } }
        if (LOG) fprintf(LOG, "more room after %d ms: %u\n", t * 10, r32(0x70012e8968ull)); return 0; }
    if (LOG) fprintf(LOG, "no more room: another version?\n"); return 0; }
/* --- as winmm.dll beside the game: the real one does the real work, see proxy.h --- */
static DWORD WINAPI run(void *me) {
    H = GetCurrentProcess(); while (!r32(0x70012e72c8ull)) Sleep(5);          /* the port sometimes finds its memory taken, starts itself once more and only waits here: that one is no game, nothing of ours in it (no log, no save, no sound) */
    wchar_t p[MAX_PATH], *e; GetModuleFileNameW(me, p, MAX_PATH); e = wcsrchr(p, L'\\'); wcscpy(e, L"\\mods\\SM64InOdyssey\\romfs\\SM64\\core.txt"); const char *l = getenv("SM64_LOG"); H = GetCurrentProcess(); LOG = l ? fopen(l, "w") : 0; if (LOG) setvbuf(LOG, 0, _IONBF, 0); wchar_t q[MAX_PATH]; GetModuleFileNameW(me, q, MAX_PATH); *wcsrchr(q, L'\\') = 0; wcscpy(wcsrchr(q, L'\\'), L"\\music"); if (GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES) music_start(q);
    wchar_t d[MAX_PATH]; GetModuleFileNameW(me, d, MAX_PATH); wcscpy(wcsrchr(d, L'\\') + 1, L"sm64core.dll"); GetModuleFileNameW(me, opt_file, MAX_PATH); wcscpy(wcsrchr(opt_file, L'\\') + 1, L"mario64-options.txt"); opt_load(); CloseHandle(CreateThread(0, 0, room, 0, 0, 0)); B = (uint64_t)GetModuleHandleW(0); hook_pad(), hook_cam(); hook_health(); hook_cappy(); hook_counters(); hook_judge(); hook_opening(); hook_list(); hook_anim(); if (core(d)) direct(GetCurrentProcess(), p, LOG); else if (LOG) fprintf(LOG, "no core\n"), fflush(LOG); return 0; }
BOOL WINAPI DllMain(HINSTANCE me, DWORD why, void *x) {
    if (why == DLL_PROCESS_ATTACH) { proxy(); DisableThreadLibraryCalls(me); CloseHandle(CreateThread(0, 0, run, me, 0, 0)); }
    return TRUE; }
