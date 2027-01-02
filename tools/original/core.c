/* core.c: see core.h. The rest is the original's own code, untouched but for patch.py's lines. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sm64.h"
#include "game/shadow.h"
#include "game/memory.h"
#include "audio/internal.h"
#include "audio/load.h"
#include "audio/external.h"
#include "game/game_init.h"
#include "game/main.h"
#include "game/level_update.h"
#include "game/save_file.h"
#include "game/object_list_processor.h"
#include "game/object_helpers.h"
#include "game/interaction.h"
#include "game/ingame_menu.h"
#include "game/area.h"
#include "game/camera.h"
#include "game/mario.h"
#include "game/mario_misc.h"
#include "game/paintings.h"
#include "engine/math_util.h"
f32 dist_between_objects(struct Object *, struct Object *);
#include "engine/surface_collision.h"
#include "pc/cliopts.h"
#include "pc/configfile.h"
#include "pc/fs/fs.h"
#include "pc/controller/controller_api.h"
#include "core.h"
#include "names.h"
#include "pieces.h"
OSMesg D_80339BEC; OSMesgQueue gSIEventMesgQueue; s8 gResetTimer, D_8032C648, gDebugLevelSelect, gShowProfiler, gShowDebugText; s32 gRumblePakPfs; struct RumbleData gRumbleDataQueue[3]; struct StructSH8031D9B0 gCurrRumbleSettings;
void mario_update_hitbox_and_cap_model(struct MarioState *m); extern void thread5_game_loop(void *); void game_loop_one_iteration(void); extern void create_next_audio_buffer(s16 *, u32); void initiate_warp(s16, s16, s16, s32); void set_play_mode(s16);
void dispatch_audio_sptask(struct SPTask *t) {} void set_vblank_handler(s32 i, struct VblankHandler *h, OSMesgQueue *q, OSMesg *m) {} void send_display_list(struct SPTask *t) {} void game_exit(void) {} void game_deinit(void) {}
const char *sys_ropaths[] = { ".", 0 }; const char *sys_user_path(void) { return "."; } const char *sys_exe_path(void) { return "."; } void sys_fatal(const char *f, ...) { fprintf(stderr, "core: %s\n", f); abort(); }
char *sys_strdup(const char *s) { char *d = malloc(strlen(s) + 1); return strcpy(d, s); } int sys_strcasecmp(const char *a, const char *b) { return _stricmp(a, b); } char *sys_strlwr(char *s) { return s; }
const char *sys_file_name(const char *p) { const char *a = strrchr(p, '/'); return a ? a + 1 : p; } const char *sys_file_extension(const char *p) { const char *a = strrchr(p, '.'); return a ? a : ""; }
s32 core_all = 1, core_follow; static Follow FO; static Pad64 PA; static Piece P[6000]; static int np, bounced, pushed; static u16 mash; static s16 lasthurt; static int busy;
static void rdpad(OSContPad *p) { p->button |= PA.buttons | mash; if (PA.x || PA.y) { p->stick_x = PA.x; p->stick_y = PA.y; } } static void hi(void) {} static u32 rk(void) { return 0; } static void bye(void) {}
struct ControllerAPI controller_sdl = { .init = hi, .read = rdpad, .rawkey = rk, .shutdown = bye };
/* Dire, Dire Docks: two halves, and the tunnel between them is in both; the original swaps them under Mario and moves him by 8192. Outside of here it is one place: the second half stands 8192 further on */
#define OX (gCurrAreaIndex != 2 ? 0.f : gCurrLevelNum == LEVEL_DDD ? 8192.f : gCurrLevelNum == LEVEL_WDW ? 12288.f : 0.f)          /* (Wet-Dry World's town fills the same space as the level: 12288 further on, join_wdw.py) */
/* Tall, Tall Mountain's slide: three parts the original moves him between; put where those moves say they are one (join_ttm.py) */
static const float OFF_[3][2] = { { -10240, 1024 }, { -7168, -20480 }, { -10240, -13312 } };
#define OFF(a) (gCurrLevelNum == LEVEL_TTM && gCurrAreaIndex > 2 && gCurrAreaIndex < 5 ? OFF_[a][gCurrAreaIndex - 3] : (a) == 0 ? OX : 0.f)
static float FAR_[3]; static int FARIN;          /* where he is in the other game's one slide, and the part FO was told for */
static int loaded(int area) { return gAreas[area].unk04 != NULL; }          /* (a level just entered through its painting has not loaded its halves yet: a swap then was a crash) */
static void other_half(void);
static void half(float x, float y, int moving) {                                        /* the half for a place given from outside */
    extern void change_area(s32), warp_camera(f32, f32, f32); struct MarioState *m = gMarioState; if (gCurrLevelNum == LEVEL_WDW && m && m->marioObj && gCurrentArea && (gCurrAreaIndex == 1 ? x > 6500 : x < 6500)) { if (loaded(gCurrAreaIndex == 1 ? 2 : 1)) other_half(); return; } if (gCurrLevelNum == LEVEL_TTM && gCurrAreaIndex > 1 && m && m->marioObj && gCurrentArea) { int to = y > -517 ? 2 : y > -14360 ? 3 : 4; if (!moving && to != gCurrAreaIndex && loaded(to)) { change_area(to); m->area = gCurrentArea; } return; }          /* (as he slides, the original itself does it where the parts meet, and who falls off dies in his own part; this is for a place given from outside) */
    if (gCurrLevelNum != LEVEL_DDD || !m || !m->marioObj || !gCurrentArea) return; int to = gCurrAreaIndex == 1 && x > 4500 ? 2 : gCurrAreaIndex == 2 && x < 3700 ? 1 : 0; if (!to || !loaded(to)) return;
    f32 d = to == 2 ? -8192 : 8192; s16 yaw = gCurrentArea->camera ? gCurrentArea->camera->yaw : 0; m->pos[0] += d; m->marioObj->oPosX = m->pos[0]; change_area(to); m->area = gCurrentArea; warp_camera(d, 0, 0); if (gCurrentArea->camera) gCurrentArea->camera->yaw = yaw; }
/* Wet-Dry World: both halves have the whole tunnel, and the original swaps them in its middle (x 384) without moving him. Seen from outside he is carried over: core_hop says how far, once */
static float hop;
static void other_half(void) { extern void change_area(s32), warp_camera(f32, f32, f32); s16 yaw = gCurrentArea->camera ? gCurrentArea->camera->yaw : 0; change_area(gCurrAreaIndex == 1 ? 2 : 1); gMarioState->area = gCurrentArea; warp_camera(0, 0, 0); if (gCurrentArea->camera) gCurrentArea->camera->yaw = yaw; }
static void tunnel(int was) {          /* (was: the half before this tick; the original's own swap goes by the floor under him and is only 64 wide: a roll would go over it) */
    struct MarioState *m = gMarioState; if (gCurrLevelNum != LEVEL_WDW || !m || !m->marioObj || !gCurrentArea || gCurrAreaIndex > 2) return;
    if (gCurrAreaIndex == was && m->pos[1] < -400 && m->pos[2] > -3900 && m->pos[2] < -2750 && fabsf(m->pos[0] - 384) < 1500 && (was == 1 ? m->pos[0] < 384 : m->pos[0] >= 384) && loaded(was == 1 ? 2 : 1)) other_half();
    if (gCurrAreaIndex != was) hop = gCurrAreaIndex == 2 ? 12288 : -12288; }
CORE float core_hop(void) { float h = hop; hop = 0; return h; }
/* the endless stairs before the last Bowser: who has less than 70 stars is put back down by the floor he steps on, without seeing it. The original only moves its own Mario: the other game's (and the picture) has to go along */
static float stair[3]; static int stairs;
static void endless(void) {
    struct MarioState *m = gMarioState; struct Surface *f = NULL; if (gCurrLevelNum != LEVEL_CASTLE || gCurrAreaIndex != 2 || !m || !m->marioObj || !gCurrentArea || !gCurrentArea->instantWarps || save_file_get_total_star_count(gCurrSaveFileNum - 1, COURSE_MIN - 1, COURSE_MAX - 1) >= 70) return;
    if (core_follow) find_floor(FO.x, FO.y + 80, FO.z, &f); else f = m->floor; if (!f || f->type != SURFACE_INSTANT_WARP_1B) return;
    struct InstantWarp *w = &gCurrentArea->instantWarps[0]; if (!w->id) return; for (int i = 0; i < 3; i++) stair[i] = w->displacement[i]; stairs = 1; }
CORE int core_stairs(float *d) { int r = stairs; stairs = 0; if (r) for (int i = 0; i < 3; i++) d[i] = stair[i]; return r; }
CORE void core_entry(float y) { extern float gPaintingMarioYEntry; gPaintingMarioYEntry = y; }          /* how high he jumped into the painting: Wet-Dry World's water stands by it */
static int index_(const void *d) { static struct { const void *p; int i; } h[8192]; unsigned k = (unsigned)((uintptr_t)d >> 3) & 8191; static int in; if (!in) { in = 1; for (int i = 0; i < NPIECES; i++) { unsigned j = (unsigned)((uintptr_t)DLS[i].p >> 3) & 8191; while (h[j].p) j = (j + 1) & 8191; h[j].p = DLS[i].p; h[j].i = i; } } for (; h[k].p; k = (k + 1) & 8191) if (h[k].p == d) return h[k].i; return -1; }
void core_piece(void *o, void *dl, Mat4 m, Mat4 *cam, s16 layer) {
    int ob = (struct Object *)o - gObjectPool, d = index_(dl); if (d < 0 || np == 6000 || ob < 0 || ob >= OBJECT_POOL_CAPACITY) return;
    Piece *q = &P[np]; q->dl = d; q->layer = layer; q->obj = ob; q->nth = 0; for (int i = np - 1; i >= 0 && P[i].obj == ob; i--) if (P[i].dl == d) q->nth++;
    float (*c)[4] = *cam, s = sqrtf(m[0][0]*m[0][0] + m[0][1]*m[0][1] + m[0][2]*m[0][2]); q->flat = fabsf(m[0][0] - s) < .002f * s && fabsf(m[1][1] - s) < .002f * s && s > 0 && !m[0][1] && !m[0][2] && !m[1][0] && !m[1][2] && !m[2][0] && !m[2][1];          /* (exact noughts: a thing that only happens to stand square to the camera is not a sprite: the left flap of the hatch to Bowser) */
    for (int r = 0; r < 4; r++) for (int a = 0; a < 3; a++) { float v = 0; for (int k = 0; k < 3; k++) v += (m[r][k] - (r == 3 ? c[3][k] : 0)) * c[a][k]; q->m[r * 3 + a] = v; } for (int a = 0; a < 3; a++) q->m[9 + a] += OFF(a);     /* out of the camera's eyes, into the world */
    np++; }
/* the dark spot under a thing: on the floor (or the water) below it, tilted as that is, smaller the higher up it is; a square as wide as 100 is one of size 1. Far away ones are left out: there is a stock of them in every level */
void core_shadow(void *ob_, f32 *at, s16 size, s8 type) {
    static const f32 rectangles[2][2] = { { 360, 230 }, { 200, 180 } }; struct Object *o = ob_; int ob = o - gObjectPool; if (np == 6000 || ob < 0 || ob >= OBJECT_POOL_CAPACITY || !gMarioObject) return;
    f32 far_ = dist_between_objects(o, gMarioObject); if (far_ > 3000) return; struct Surface *s; f32 y = find_floor(at[0], at[1], at[2], &s), w = find_water_level(at[0], at[2]), n[3] = { 0, 1, 0 }; if (!s || y < -10000) return;
    if (w >= -10000 && at[1] >= w && y <= w) y = w; else { if (s->normal.y <= 0) return; n[0] = s->normal.x; n[1] = s->normal.y; n[2] = s->normal.z; }
    f32 up = at[1] - y, k = up <= 0 ? 1 : up >= 600 ? .5f : 1 - .5f * up / 600, a = size, b; if (type == SHADOW_SQUARE_TOGGLABLE && up >= 600) return; if (type != SHADOW_SQUARE_PERMANENT && type != SHADOW_SQUARE_TOGGLABLE) a *= k; b = a;
    if (type >= SHADOW_RECTANGLE_HARDCODED_OFFSET && type != SHADOW_CIRCLE_PLAYER) { int i = type - SHADOW_RECTANGLE_HARDCODED_OFFSET; if (i < 0 || i > 1) return; a = rectangles[i][0] * 2 * k; b = rectangles[i][1] * 2 * k; }
    if (a < 1 || b < 1) return; f32 l = sqrtf(n[0] * n[0] + n[1] * n[1]), x[3] = { n[1] / l, -n[0] / l, 0 }, z[3] = { x[1] * n[2] - x[2] * n[1], x[2] * n[0] - x[0] * n[2], x[0] * n[1] - x[1] * n[0] };
    Piece *q = &P[np++]; q->dl = NPIECES + (type >= SHADOW_SQUARE_PERMANENT && type != SHADOW_CIRCLE_PLAYER ? 10 : 9); q->layer = LAYER_TRANSPARENT; q->obj = ob; q->nth = 0; q->flat = 0;
    for (int i = 0; i < 3; i++) q->m[i] = x[i] * a / 100, q->m[3 + i] = n[i] * a / 100, q->m[6 + i] = z[i] * b / 100, q->m[9 + i] = (i == 1 ? y : at[i]) + n[i] * 4 + OFF(i); }
static Solid SO[64]; static int ns; static u32 sframe; static const char *shape(const void *d) { static const void *lp[64]; static const char *ln[64]; unsigned k = (unsigned)((uintptr_t)d >> 4) & 63; if (lp[k] == d) return ln[k]; for (unsigned i = 0; i < sizeof COLS / sizeof *COLS; i++) if (COLS[i].p == d) { lp[k] = d; return ln[k] = COLS[i].n; } return 0; }
void core_solid_now(struct Object *o, void *data) {
    if (!data || !gMarioObject || dist_between_objects(o, gMarioObject) > (gCurrLevelNum == LEVEL_DDD ? 12000 : 3000)) return;          /* (Bowser's submarine is measured from the middle of the hall) */ const char *n = shape(data); if (!n) return; int i = 0; while (i < ns && SO[i].obj != o - gObjectPool) i++; if (i == 64) return; if (i == ns) ns++; Solid *q = &SO[i]; q->obj = o - gObjectPool; q->shape = n; Mat4 m; Vec3f p = { o->oPosX, o->oPosY, o->oPosZ }; Vec3s a = { o->oFaceAnglePitch, o->oFaceAngleYaw, o->oFaceAngleRoll }; mtxf_rotate_zxy_and_translate(m, p, a);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) q->m[r * 3 + c] = m[r][c] * (r < 3 ? o->header.gfx.scale[r] : 1); for (int a = 0; a < 3; a++) q->m[9 + a] += OFF(a); }
CORE int core_solids(const Solid **o) { *o = SO; return ns; }
static int flung;          /* (thrown out by a whirlwind: he comes down spinning and is steered by the original's rules; handed over at once he dropped back into it) */
static int special(u32 a) { return a == ACT_TWIRLING && flung || a & ACT_FLAG_HANGING || a & ACT_FLAG_RIDING_SHELL /* (on a koopa shell: he was put back on his feet the moment he got on it) */ || a == ACT_GETTING_BLOWN || a == ACT_WATER_SHOCKED /* (the snowman's breath and the jellyfish's shock did nothing to him) */ || (a & ACT_GROUP_MASK) == ACT_GROUP_CUTSCENE || a == ACT_RIDING_HOOT || a == ACT_IN_CANNON || a == ACT_SHOT_FROM_CANNON || a == ACT_TORNADO_TWIRLING || a == ACT_CAUGHT_IN_WHIRLPOOL; }
/* lifting, carrying, throwing, being lifted: also Mario 64's own, by the pad, whoever moves him otherwise; or the Big Bob-omb could not be beaten with the other game's moves */
static int carry(struct MarioState *m) { u32 a = m->action; return m->heldObj || a == ACT_PICKING_UP || a == ACT_DIVE_PICKING_UP || a == ACT_PICKING_UP_BOWSER || a == ACT_HOLDING_BOWSER || a == ACT_RELEASING_BOWSER || a == ACT_THROWING || a == ACT_HEAVY_THROW || a == ACT_PLACING_DOWN || a == ACT_AIR_THROW || a == ACT_GRABBED || a == ACT_THROWN_FORWARD || a == ACT_THROWN_BACKWARD; }
static struct Object *lift; CORE int core_lift(void) { return core_follow && lift && !gMarioState->heldObj; }          /* (then the button is not the other game's) */
static struct Object *liftable(struct MarioState *m) {                        /* something to lift in front of him? (only then his hand goes out: it would hit everything else) */
    for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!o->activeFlags || !(o->oInteractType & INTERACT_GRABBABLE) || o->oIntangibleTimer) continue; f32 dx = o->oPosX - m->pos[0], dz = o->oPosZ - m->pos[2], dy = o->oPosY - m->pos[1]; if (o->oInteractionSubtype & INT_SUBTYPE_NOT_GRABBABLE || dx * dx + dz * dz > (o->hitboxRadius + 90) * (o->hitboxRadius + 90) || dy > 200 || dy < -200) continue; if (o->oInteractionSubtype & INT_SUBTYPE_GRABS_MARIO) { s16 b = atan2s(-dz, -dx) - o->oMoveAngleYaw; if (b > -0x2AAA && b < 0x2AAA) continue; }          /* (one that lifts Mario from the front: only from behind) */ s16 d = atan2s(dz, dx) - m->faceAngle[1]; if (d > -0x2AAA && d < 0x2AAA) return o; } return NULL; }
/* Wind, moving sand, currents and whirlpools carry the other game's Mario too (mario_step.c, mario_actions_airborne.c, mario_actions_submerged.c): how far in this step. (The speed told is his own, without the last step's push) */
static f32 blown[3], slid[3], updraft; CORE float core_updraft(void) { float u = core_follow && !busy ? updraft : 0; updraft = 0; return u; }          /* how fast the wind from below lifts at most (apply_vertical_wind) */
 static int air_mine, air_left = 8; CORE void core_air(int mine, int left) { air_mine = mine; air_left = left; }          /* (whether the original's rule holds under water with the other game's moves; his health, 0 to 8) */
static int drained, glides;          /* (glides: the other game's Mario is sliding by this code) */
 CORE int core_drain(void) { int d = drained; drained = 0; return d; }
static int wets(struct MarioState *m) { return FO.swim || FO.action & ACT_FLAG_SWIMMING || m->waterLevel - m->floorHeight > 100 && m->pos[1] < m->waterLevel - 60; }          /* (deeper than 100 he swims there, whatever the other game's Mario calls it) */
static void blow(struct MarioState *m) {
    f32 vx = FO.vx, vz = FO.vz; blown[0] = blown[1] = blown[2] = 0; struct Surface *f = m->floor; if (!f || gTimeStopState & TIME_STOP_ACTIVE) { slid[0] = slid[1] = slid[2] = 0; return; }
    static const s16 SAND[] = { 12, 8, 4, 0 }, WATER[] = { 28, 12, 8, 4 }; s16 a = f->force << 8; int k = f->force >> 8 & 3, wet = wets(m), air = !wet && FO.action & ACT_FLAG_AIR; f32 push = 0;
    if (!air || f->type != SURFACE_HORIZONTAL_WIND) slid[0] = slid[2] = 0; { f32 h = m->pos[1] + 1500; updraft = f->type == SURFACE_VERTICAL_WIND && FO.action != 0x008008A9 && h > -3000 && h < 2000 ? h >= 0 ? 10000 / (h + 200) : 50 : 0; }
    if (wet) { if (f->type == SURFACE_FLOWING_WATER) push = WATER[k];
        for (int i = 0; i < 2; i++) { struct Whirlpool *w = gCurrentArea->whirlpools[i]; if (!w) continue; f32 dx = w->pos[0] - m->pos[0], dy = w->pos[1] - m->pos[1], dz = w->pos[2] - m->pos[2], side = sqrtf(dx*dx + dz*dz), d = sqrtf(side*side + dy*dy), reach = w->strength >= 0 && gCurrLevelNum == LEVEL_DDD && gCurrAreaIndex == 2 ? 4000 : 2000, s = 0;
            s16 pitch = atan2s(side, dy), yaw = atan2s(dz, dx); yaw -= (s16)(0x2000 * 1000.0f / (d + 1000.0f)); if (d < reach && (d >= 26 || w->strength < 0)) s = w->strength * (1 - d / reach) * .5f; /* (he swims half as fast as Mario 64's: against the whole push the star in the jet could not be reached. Not by FO.swim: that is set only with Mario 64's swimming animation, and with Odyssey's he got the whole of it) */ blown[0] += s * coss(pitch) * sins(yaw); blown[1] += s * sins(pitch); blown[2] += s * coss(pitch) * coss(yaw); } }
    else if (air) {
        if (f->type == SURFACE_HORIZONTAL_WIND) { slid[0] += 1.2f * sins(a); slid[2] += 1.2f * coss(a); f32 s = sqrtf(slid[0]*slid[0] + slid[2]*slid[2]); if (s > 48) slid[0] *= 48 / s, slid[2] *= 48 / s; blown[0] = slid[0]; blown[2] = slid[2]; } }
    else if (f->type == SURFACE_DEEP_MOVING_QUICKSAND || f->type == SURFACE_SHALLOW_MOVING_QUICKSAND || f->type == SURFACE_MOVING_QUICKSAND || f->type == SURFACE_INSTANT_MOVING_QUICKSAND) push = m->pos[1] < m->floorHeight + 100 ? SAND[k] : 0;
    else if (f->type == SURFACE_HORIZONTAL_WIND) { f32 v = sqrtf(vx*vx + vz*vz); push = v > 2 ? .5f * fabsf(vx * sins(a) + vz * coss(a)) : 3.2f + gGlobalTimer % 4; }
    blown[0] += push * sins(a); blown[2] += push * coss(a);
    if (f->type == SURFACE_HORIZONTAL_WIND || f->type == SURFACE_VERTICAL_WIND) { extern void spawn_wind_particles(s16, s16); spawn_wind_particles(f->type == SURFACE_VERTICAL_WIND, f->type == SURFACE_VERTICAL_WIND ? 0 : a); play_sound(SOUND_ENV_WIND2, m->marioObj->header.gfx.cameraToObject); } }
void core_push(f32 dx, f32 dz) { f32 d = sqrtf(dx*dx + dz*dz); if (!core_follow || busy) return; if (d > 40) dx *= 40 / d, dz *= 40 / d; blown[0] += dx; blown[2] += dz; }          /* (what one cannot walk through pushes him after his own step: chests, the piano, Koopa, the snowman) */
/* what the water does to a Mario who does nothing (get_buoyancy): up by 1.25 a step where the surface is near, down by 2 in the deep; 0: none of its business */
CORE float core_afloat(void) { struct MarioState *m = gMarioState; f32 up; if (!core_follow || busy || !m->marioObj || !wets(m) || m->flags & MARIO_METAL_CAP) return 0; up = m->waterLevel - 80 - m->pos[1]; return up <= 0 ? 0 : up < 400 ? 1.25f : -2.f; }
CORE int core_blow(float *v) { int on = core_follow && !busy && (blown[0] || blown[1] || blown[2]); for (int i = 0; i < 3; i++) v[i] = on ? blown[i] : 0; if (!on) blown[0] = blown[1] = blown[2] = 0; return on; }
s32 core_far = 1; CORE void core_afar(int on) {
    if (on && !core_far) for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if ((o->activeFlags & ACTIVE_FLAG_ACTIVE) && (o->activeFlags & ACTIVE_FLAG_FAR_AWAY) && (o->activeFlags & 0x2000)) o->header.gfx.node.flags |= GRAPH_RENDER_ACTIVE; o->activeFlags &= ~0x2000; }          /* (0x2000: hidden only for being far away; seen again at once) */
    core_far = on; }          /* on: what is far away is drawn all the same */
struct Object *core_foot;          /* the thing that he stands on with half a foot (Odyssey lets him, where Mario 64's would be off it) */
s32 core_mario(struct MarioState *m) {                              /* the other game moves him: here he only meets things */
    struct Object *o = m->marioObj; if (!o) return 0; u32 was = m->action; f32 h;
    if (gCurrLevelNum == LEVEL_TTM && FARIN != gCurrAreaIndex) { FO.x = FAR_[0] - OFF(0); FO.y = FAR_[1] - OFF(1); FO.z = FAR_[2] - OFF(2); FARIN = gCurrAreaIndex; }          /* (the original has just moved him to the slide's next part) */
    static int fist; if (fist && m->action != ACT_PUNCHING && m->action != ACT_MOVE_PUNCHING && m->action != ACT_JUMP_KICK) fist = 0;
    if (m->action == ACT_TORNADO_TWIRLING) flung = 1; else if (m->action != ACT_TWIRLING) flung = 0;
    static int hung; if (m->action & ACT_FLAG_HANGING) hung = 1; else if (m->action != ACT_GROUND_POUND && m->action != ACT_GROUND_POUND_LAND) hung = 0;          /* (Z lets go of a grate with a ground pound: the original's to its end) */
    if ((busy = fist || hung || m->action != FO.action && special(m->action) || carry(m) || m->capTimer > 0 && m->flags & (MARIO_WING_CAP | MARIO_METAL_CAP | MARIO_VANISH_CAP))) return -1;              /* a talk, a ride, a shot, a warp of the original's, a cap for as long as it lasts (flying, sinking, going through bars: the other game has none of it): its own, by the pad */
    m->prevAction = m->action; m->action = FO.action; if (was != FO.action) m->actionState = m->actionTimer = 0; else m->actionTimer++, m->actionState = m->actionTimer > 1;
    vec3f_set(m->pos, FO.x, FO.y, FO.z); vec3f_set(m->vel, FO.vx, FO.vy, FO.vz); m->peakHeight = m->pos[1]; if (m->squishTimer && m->squishTimer != 0xFF) { m->squishTimer = 0; if (m->marioObj) vec3f_set(m->marioObj->header.gfx.scale, 1, 1, 1); }          /* (squashed by a deep fall and then the other game's again: he must not stay broad) */ m->faceAngle[0] = m->faceAngle[2] = 0; m->faceAngle[1] = FO.yaw * (65536 / 360.f); m->forwardVel = sqrtf(FO.vx*FO.vx + FO.vz*FO.vz); { static f32 before; f32 v = m->forwardVel; if (v < 16 && before < v) m->forwardVel = before; before = v; } /* (now and then a step holds three pictures of his way instead of two: on tiptoe at 9.3 he counted as 13.9 for that one step, and the sleeping plants woke at 10) */ m->intendedYaw = m->faceAngle[1]; m->input = 0; m->squishTimer = 0;
    m->floorHeight = h = find_floor(m->pos[0], m->pos[1] + 100, m->pos[2], &m->floor); m->ceilHeight = 20000; m->waterLevel = find_water_level(m->pos[0], m->pos[2]); if (!m->floor) return 0;
    { struct Surface *up = 0; f32 top = find_ceil(m->pos[0], h + 80, m->pos[2], &up); if (up && top - h >= 0 && top - h <= 150 && m->pos[1] < h + 100 && (m->floor->flags & SURFACE_FLAG_DYNAMIC || up->flags & SURFACE_FLAG_DYNAMIC)) { m->pos[1] = h; m->ceil = up; m->ceilHeight = top; busy = 1; drop_and_set_mario_action(m, ACT_SQUISHED, 0); return -1; } }          /* (pressed flat between something that moves and the ground, update_mario_geometry_inputs) */
    {          /* (a grate to hang from, perform_air_quarter_step: his head comes up against it with the button held, and he has hold of it. From there on it is the original's, hand over hand, until the button is let go. The other game's Mario stops a little below the ceiling and falls at once: that he rose a moment ago is enough) */
        static int rose; if (FO.vy > 4 && m->action & ACT_FLAG_AIR) rose = 3; else if (rose) rose--;
        if (rose && m->action & ACT_FLAG_AIR && FO.punch & 8 && !(gTimeStopState & TIME_STOP_ACTIVE) && !wets(m)) { struct Surface *up = 0; f32 top = find_ceil(m->pos[0], h + 80, m->pos[2], &up), gap = top - 160 - m->pos[1];
            if (up && up->type == SURFACE_HANGABLE && top - h > 160 && gap > -60 && gap < 30) { rose = 0; m->ceil = up; m->ceilHeight = top; m->pos[1] = top - 160; m->vel[1] = 0; m->forwardVel = 0; busy = 1; set_mario_action(m, ACT_START_HANGING, 0); m->controller->buttonDown |= A_BUTTON; m->input |= INPUT_A_DOWN; return -1; } } }
    if (gCurrLevelNum == LEVEL_SL && gCurrAreaIndex == 1 && FO.punch & 4 && !(m->action & ACT_FLAG_AIR) && fabsf(m->pos[1] - 2150) < 40 && m->pos[0] > 325 && m->pos[0] < 480 && fabsf(m->pos[2] - (1399 - (m->pos[0] - 257) * .202f)) < 72) m->pos[0] = 485, m->pos[2] = 1353;          /* (the igloo's low doorway: crouching, the other game's Mario fills it and is pushed back out, where Mario 64's crawls on to the warp behind it) */
    core_foot = 0; if (!(m->action & (ACT_FLAG_AIR | ACT_FLAG_SWIMMING)) && !(m->floor->object && fabsf(m->pos[1] - h) < 30)) for (int i = 0; i < 16 && !core_foot; i++) { struct Surface *f = 0; f32 r = i < 8 ? 30 : 60, y = find_floor(m->pos[0] + r * sins(i * 0x2000), m->pos[1] + 60, m->pos[2] + r * coss(i * 0x2000), &f); if (f && f->object && fabsf(m->pos[1] - y) < 40) { core_foot = f->object; m->floor = f; m->floorHeight = h = y; } }
    if (m->floor->object && !(m->action & (ACT_FLAG_AIR | ACT_FLAG_SWIMMING)) && fabsf(m->pos[1] - h) < 30) m->pos[1] = h;          /* (on a thing that moves or leans he is a step late, and within 4 is what the original calls standing on it: Dorrie thought he had left her) */
    { extern void check_death_barrier(struct MarioState *), pss_begin_slide(struct MarioState *), pss_end_slide(struct MarioState *); switch (m->floor->type) { case SURFACE_DEATH_PLANE: case SURFACE_VERTICAL_WIND: check_death_barrier(m); break; case SURFACE_WARP: if (m->floor->object) level_trigger_warp(m, WARP_OP_WARP_FLOOR); break;          /* (a way in that belongs to a thing, not to the level: the sunken ship) */ case SURFACE_TIMER_START: pss_begin_slide(m); break; case SURFACE_TIMER_END: pss_end_slide(m); break; } }          /* (mario_handle_special_floors: falling out costs a life, whoever moves him; the slide's clock) */
    if (!(gTimeStopState & TIME_STOP_ACTIVE)) {          /* (mario_update_quicksand: the deadly sand takes him at once, the deep one after 160 of depth, a half a step standing and a quarter walking; off it he is free again. The scene is the original's own) */
        static f32 deep; int k = m->floor->type, in = m->pos[1] < h + 20 && !wets(m), now = k == SURFACE_INSTANT_QUICKSAND || k == SURFACE_INSTANT_MOVING_QUICKSAND, slow = k == SURFACE_DEEP_QUICKSAND || k == SURFACE_DEEP_MOVING_QUICKSAND;
        if (in && slow) deep += m->forwardVel > 2 ? .25f : .5f; else deep = 0;
        if (in && now || deep >= 160) { deep = 0; m->pos[1] = h; m->quicksandDepth = 1.1f; busy = 1; drop_and_set_mario_action(m, ACT_QUICKSAND_DEATH, 0); return -1; } }
    blow(m);
    if (!(gTimeStopState & TIME_STOP_ACTIVE)) {          /* (update_mario_health: gas and freezing water take a piece in 64 and 85 steps, without a blow; at the top of other water he gets his health back. His air is the other game's affair) */
        static int part; int wet = wets(m), snow = (m->area->terrainType & TERRAIN_MASK) == TERRAIN_SNOW, was_ = part;
        if (m->pos[1] < find_poison_gas_level(m->pos[0], m->pos[2]) - 100) part += 4; else if (wet && snow) part += 3; else if (wet && m->pos[1] >= m->waterLevel - 200) part -= 0x1A; else if (wet && air_mine) part += 1; else if (!wet) part = 0;
        if (wet && air_mine && air_left >= 0 && air_left < 3 && m->pos[1] < m->waterLevel - 200) play_sound(SOUND_MOVING_ALMOST_DROWNING, gDefaultSoundArgs);          /* (the alarm) */
        if (part == was_ && part < 0) part = 0; if (part >= 0x100) part -= 0x100, drained++; if (part <= -0x100) part += 0x100, lasthurt--; }
    m->flags |= MARIO_NORMAL_CAP | MARIO_CAP_ON_HEAD; m->flags &= ~(MARIO_PUNCHING | MARIO_KICKING | MARIO_TRIPPING); static int hand; if (m->controller->buttonPressed & B_BUTTON) { m->input |= INPUT_B_PRESSED; hand = 6; } else if (hand) hand--;          /* (signs, talks) */
    lift = m->action & ACT_FLAG_AIR ? NULL : liftable(m); if (hand && lift) { m->action = ACT_PUNCHING; m->actionArg = 0; m->flags |= MARIO_PUNCHING; } m->health = 0x880;
    { static int quarter; quarter += m->healCounter; if (quarter >= 4) { lasthurt -= quarter / 4; quarter %= 4; } m->healCounter = 0; }          /* (the spinning heart, since the last step: told as less than no harm; the coins' own is counted by the other game) */
    u32 a = m->action; s16 hc = m->hurtCounter; f32 v = m->vel[1]; f32 y = m->pos[1], x = m->pos[0], z = m->pos[2], fv = m->forwardVel; s16 fa = m->faceAngle[1]; m->collidedObjInteractTypes = o->collidedObjInteractTypes; m->flags &= 0xFFFFFF;
    {          /* (what he touches was found out with where he was a step ago, and the original judges it there too: "from above" is higher than the thing's middle and falling. The other game's Mario falls 60 and more in a step, so where he is now he was under it already, or stood, and a jump on an enemy's head hurt him) */
        static f32 ly, ly2, lv; static u32 la, lt; int top = (m->collidedObjInteractTypes & (INTERACT_BOUNCE_TOP | INTERACT_BOUNCE_TOP2 | INTERACT_KOOPA | INTERACT_HIT_FROM_BELOW | INTERACT_BREAKABLE)) && lt + 1 == gGlobalTimer && la & ACT_FLAG_AIR && lv < 0 && ly > y && ly - y < 160;
        lt = gGlobalTimer;
        f32 at = ly2 - ly > 55 && ly2 - ly < 160 ? ly2 : ly;          /* (so fast that he was past its middle at the first touch: he came from above all the same) */
        if (top) { m->pos[1] = at; m->vel[1] = lv; if (!(a & ACT_FLAG_AIR)) m->action = la; }
        u32 a_ = m->action; mario_process_interactions(m);
        if (top) { if (m->pos[1] == at) m->pos[1] = y; if (m->vel[1] == lv) m->vel[1] = v; if (m->action == a_) m->action = a; }
        ly2 = ly; ly = y; lv = v; la = a; } if (o->collidedObjInteractTypes & INTERACT_WATER_RING) lasthurt -= m->healCounter / 4;          /* (a ring under water gives him air back; the coins' own is counted by the other game) */ m->healCounter = 0; if (hand && lift && m->action == ACT_PUNCHING) { if (!(m->input & INPUT_INTERACT_OBJ_GRABBABLE)) m->interactObj = lift, m->input |= INPUT_INTERACT_OBJ_GRABBABLE; if (mario_check_object_grab(m)) { hand = 0; if (m->action == ACT_PICKING_UP) set_mario_animation(m, MARIO_ANIM_FIRST_PUNCH); } }          /* (he picks it up when the motion of his hand has come to its last picture, just that one: a walk's, that goes round and round, could miss it for a thousand steps, and there he stood) */
    if (m->hurtCounter > hc) { lasthurt += m->hurtCounter - hc; m->hurtCounter = hc; m->invincTimer = 60; }
    if (m->vel[1] != v && m->vel[1] > 20) bounced = (int)m->vel[1];
    if (!(gTimeStopState & TIME_STOP_ACTIVE)) {          /* (on fire: act_burning_ground, _jump, _fall. 10 of his health's 256 a step until the burn timer is over 160, two a step on the ground and three in the air; water puts it out. The other game's Mario keeps his own legs, but fire is no longer free) */
        static int burn, lost_; if (m->action == ACT_BURNING_JUMP || m->action == ACT_BURNING_FALL) burn = 160;
        if (burn > 0 && wets(m)) { burn = 0; play_sound(SOUND_GENERAL_FLAME_OUT, m->marioObj->header.gfx.cameraToObject); }
        if (burn > 0) { burn -= a & ACT_FLAG_AIR ? 3 : 2; m->particleFlags |= PARTICLE_FIRE; play_sound(SOUND_MOVING_LAVA_BURN, m->marioObj->header.gfx.cameraToObject); if ((lost_ += 10) >= 0x100) lost_ -= 0x100, drained++; if (burn > 0 && m->invincTimer < 1) m->invincTimer = 1;          /* (who burns is not set alight again and not struck: the original's burning actions are invulnerable. One step at a time, so that it ends with the fire) */ } }
    if (m->pos[0] != x || m->pos[2] != z) { f32 dx = m->pos[0] - x, dz = m->pos[2] - z, d = sqrtf(dx*dx + dz*dz); if (d > 40) dx *= 40 / d, dz *= 40 / d; pushed = 1; blown[0] += dx; blown[2] += dz; }          /* (Toads, bomb buddies, whatever one cannot walk through: aside he goes, a step at a time) */
    { static f32 shove[2]; u32 k = m->action; if (k != a && m->interactObj && m->interactObj->oInteractType == INTERACT_BULLY && m->hurtCounter == hc && (k == ACT_BACKWARD_AIR_KB || k == ACT_FORWARD_AIR_KB || k == ACT_SOFT_BACKWARD_GROUND_KB || k == ACT_SOFT_FORWARD_GROUND_KB)) {          /* a bully that runs into him: no harm, but he is thrown, and that over the edge */
            f32 w = m->forwardVel > 32 ? 32 : m->forwardVel < -32 ? -32 : m->forwardVel; shove[0] = w * sins(m->faceAngle[1]); shove[1] = w * coss(m->faceAngle[1]); }
        if (shove[0] || shove[1]) { blown[0] += shove[0]; blown[2] += shove[1]; f32 w = sqrtf(shove[0]*shove[0] + shove[1]*shove[1]), to = a & ACT_FLAG_AIR ? w > 16 ? 16 / w : 1 : .9f; if (a & ACT_FLAG_AIR ? m->pos[1] < m->floorHeight + 20 : w < 1) to = 0; shove[0] *= to; shove[1] *= to; } }          /* (common_ground_knockback_action: at most 32, a tenth less each step; in the air 16) */
    if (FO.punch & 2 && !(a & ACT_FLAG_AIR)) m->flags |= MARIO_UNKNOWN_31;          /* (the stick is held: he leans against what is before him, and a metal box he touches gives way) */
    if (m->action != a && m->action == ACT_TWIRLING) flung = 1, bounced = 0;          /* (off a Spindrift's or a Fly Guy's head too: up, and down slowly in the original's twirl; with the other game's plain bounce the shelf over the freezing pond was out of reach) */
    if (m->action != a && !special(m->action) && !carry(m)) { m->action = a; m->actionState = 0; m->forwardVel = fv; m->faceAngle[1] = fa; }          /* (the speed of the blow too: a big bully gives him 200 for this one step, and a punch begun in it flung him right across the ice) */
    else if (m->action != a) busy = 1;
    if ((FO.punch & 1) && !busy && !lift && m->action == a && !(m->collidedObjInteractTypes & (INTERACT_TEXT | INTERACT_DOOR | INTERACT_WARP_DOOR)) && m->pos[1] > m->waterLevel - 80) {          /* a blow: his own, with its three in a row, its sound and its reach, till it is over */
        fist = busy = 1; set_mario_action(m, a & ACT_FLAG_AIR ? ACT_JUMP_KICK : m->forwardVel > 8 || FO.punch & 2 || m->controller->stickMag > 0 ? ACT_MOVE_PUNCHING : ACT_PUNCHING, 0); return -1; }          /* (the stick held: the walking blow, however slow he is; the standing one ends at once then, and leaning against a crate he never broke it) */
    m->marioObj->header.gfx.node.flags &= ~GRAPH_RENDER_INVISIBLE; mario_update_hitbox_and_cap_model(m); vec3f_copy(o->header.gfx.pos, m->pos); vec3s_copy(o->header.gfx.angle, m->faceAngle);
    { static int stroke, part; if (!FO.swim) stroke = part = 0; else {          /* (the original's own order: the pull, the kick, then gliding; still: its end, then floating) */
        if (FO.swim != stroke) { part = FO.swim > 1 ? 1 : 3; stroke = FO.swim; o->header.gfx.unk38.animID = -1; }
        set_mario_animation(m, part == 1 ? MARIO_ANIM_SWIM_PART1 : part == 2 ? MARIO_ANIM_SWIM_PART2 : part == 3 ? MARIO_ANIM_WATER_ACTION_END : part == 4 ? MARIO_ANIM_WATER_IDLE : MARIO_ANIM_FLUTTERKICK);
        if (part < 4 && is_anim_past_end(m)) part = part == 1 ? 2 : part == 2 ? (m->forwardVel + (m->vel[1] < 0 ? -m->vel[1] : m->vel[1]) > 4 ? 5 : 3) : 4;
        o->header.gfx.angle[0] = -FO.pitch * (65536 / 360.f); } }
    (void)y; (void)h; return 0; }
static s16 ab[2176]; static int nab, apart, idle;          /* the sound of one step: 1072 samples of two channels at 32 kHz; apart: the player fetches it by himself, a sixtieth of a second at a time (core_hear) */
#include "game/envfx_snow.h"
#include "game/envfx_bubbles.h"
static const char *const FX[] = { "env_bubble", "env_lava_0", "env_lava_1", "env_lava_2", "env_lava_3", "env_lava_4", "env_lava_5", "env_lava_6", "env_lava_7", "shade_round", "shade_square" };
static void bubbles(void) {                                        /* the air of a level: bubbles of a whirlpool or a jet stream, and of lava (envfx_bubbles.c draws them past everything else) */
    int lava = gEnvFxMode == ENVFX_LAVA_BUBBLES, many = lava ? 15 : gEnvFxMode == ENVFX_WHIRLPOOL_BUBBLES || gEnvFxMode == ENVFX_JETSTREAM_BUBBLES ? gEnvFxBubbleConfig[ENVFX_STATE_PARTICLECOUNT] : 0; if (!gEnvFxBuffer) return;
    for (int i = 0; i < many && np < 6000; i++) { struct EnvFxParticle *e = gEnvFxBuffer + i; if (!e->isAlive || e->animFrame < 0 || lava && e->animFrame > 7) continue; Piece *q = &P[np++]; memset(q, 0, sizeof *q); q->dl = NPIECES + (lava ? 1 + e->animFrame : 0); q->layer = LAYER_ALPHA; q->obj = OBJECT_POOL_CAPACITY - 1; q->nth = i; q->flat = 1; q->m[0] = q->m[4] = q->m[8] = 1; q->m[9] = e->xPos + OX; q->m[10] = e->yPos; q->m[11] = e->zPos; } }
#include "game/level_update.h"
extern struct CreditsEntry *gCurrCreditsEntry; static int ended;          /* the game is won: from the great star to the cake Mario 64 goes from level to level by itself, and the other game follows */
CORE int core_ending(void) { return ended ? 2 : gCurrCreditsEntry || gMarioState && gMarioState->action == ACT_JUMBO_STAR_CUTSCENE ? 1 : 0; }          /* 2: only the last picture is left */
static void poles(void) {          /* those that move, or come with a race: something for Odyssey's Mario to hold on to (world.py, rod) */
    if (!gMarioObject) return; for (int i = 0; i < OBJECT_POOL_CAPACITY && ns < 64; i++) { struct Object *o = &gObjectPool[i]; if (!o->activeFlags || o->behavior != bhvDDDPole && o->behavior != bhvKoopaFlag && o->behavior != bhvDddMovingPole || dist_between_objects(o, gMarioObject) > 6000) continue; int k = 0; while (k < ns && SO[k].obj != i) k++; if (k == ns) ns++;
        Solid *q = &SO[k]; memset(q, 0, sizeof *q); q->obj = i; q->shape = o->behavior == bhvDDDPole ? "rod800" : o->behavior == bhvDddMovingPole ? "rod710" : "rod700"; q->m[0] = q->m[4] = q->m[8] = 1; q->m[9] = o->oPosX + OFF(0); q->m[10] = o->oPosY - o->hitboxDownOffset + OFF(1); q->m[11] = o->oPosZ + OFF(2); } }
static void fresh_stars(void);
static void one(void) { fresh_stars(); idle = 0; np = 0; if (!(gTimeStopState & TIME_STOP_ACTIVE)) ns = 0; game_loop_one_iteration(); for (int i = 0; i < ns; i++) { struct Object *o = &gObjectPool[SO[i].obj]; if (o->oAction && (o->behavior == bhvDoor || o->behavior == bhvStarDoor || o->behavior == bhvDoorWarp)) SO[i--] = SO[--ns]; } poles(); bubbles();        /* (an open door is no wall, though all else stands still) */
    { gSequencePlayers[0].volumeScale = core_ending() ? 1 : 0; gSequencePlayers[1].volumeScale = gSequencePlayers[1].seqId == 1 ? 0 : 1; }          /* (his tunes come from music.h, and so does the star's fanfare; the short ones in between and all sounds from here) */
    nab = 0; if (!apart) { create_next_audio_buffer(ab, 544); create_next_audio_buffer(ab + 1088, 528); nab = 1072; } }
CORE int core_start(const char *res) {
    static u64 pool[0x165000 / 8 / 4 * sizeof(void *) * 2]; main_pool_init(pool, pool + sizeof pool / sizeof *pool); gEffectsMemoryPool = mem_pool_init(0x4000, MEMORY_POOL_LEFT); fs_init(sys_ropaths, res, res); gCLIOpts.SkipIntro = 1; configSkipIntro = 1; audio_init(); sound_init(); thread5_game_loop(NULL);
    for (int f = 0; f < 3000; f++) { mash = f % 20 < 3 ? START_BUTTON | A_BUTTON : 0; if (gMarioState && gMarioState->marioObj && gCurrLevelNum == 16) { mash = 0; for (int i = 0; i < 40; i++) one(); return 1; } one(); }
    return 0; }
#define HUB(l) ((l) == LEVEL_CASTLE || (l) == LEVEL_CASTLE_GROUNDS || (l) == LEVEL_CASTLE_COURTYARD)          /* the castle's own places */
extern struct SaveBuffer gSaveBuffer; static u8 had[COURSE_COUNT]; static u32 hadf;          /* the stars and keys the player really has, told by the other game */
static void file(const u8 *c, u32 f) { struct SaveFile *s = &gSaveBuffer.files[gCurrSaveFileNum - 1][0]; if (s->flags & SAVE_FLAG_UNLOCKED_BASEMENT_DOOR) f &= ~SAVE_FLAG_HAVE_KEY_1;          /* (a key is used up) */
    for (int i = 0; i < COURSE_COUNT; i++) s->courseStars[i] = (s->courseStars[i] & 0x80) | c[i]; s->flags = (s->flags & 0x00FFFFCF) | f | SAVE_FLAG_FILE_EXISTS; if (gMarioState) gMarioState->numStars = gMarioState->prevNumStarsForDialog = save_file_get_total_star_count(gCurrSaveFileNum - 1, COURSE_MIN - 1, COURSE_MAX - 1), gHudDisplay.stars = gMarioState->numStars; }          /* (the courtyard's ghosts ask the counter on the screen) */
static int fresh;          /* he stands on the very spot of a star he has now: just taken, or the next mission has begun there */
CORE void core_progress(const unsigned char *stars, unsigned flags) {
    int c = gCurrCourseNum - 1; if (c >= 0 && c < COURSE_COUNT && stars[c] & ~had[c]) fresh = 1; if (c >= 0 && c < 15 && stars[c] & ~had[c] & 0x40) for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (o->activeFlags && o->behavior == bhvSpawnedStarNoLevelExit && (o->oBehParams >> 24 & 31) == 6) obj_mark_for_deletion(o); }          /* (the star for a hundred coins: he has it now, and stays in the level) */
    memcpy(had, stars, COURSE_COUNT); hadf = flags & 0x7F000030; if (gCurrSaveFileNum) file(had, hadf); }
static f32 born[3]; static u32 born_as; static s16 born_yaw;          /* how the original lets him in: from above, with a spin */
static int go(int level, int area, int node) {                      /* -> 1 when Mario stands there */
    extern s16 sDelayedWarpOp, sDelayedWarpTimer; sDelayedWarpOp = sDelayedWarpTimer = 0;        /* (a way out he was already on: a lost life, a fall) */
    static int there; if (there && gCurrLevelNum != there) { for (int f = 0; f < 600; f++) { struct Object *o = gMarioState ? gMarioState->marioObj : 0; if (f > 40 && o && o->activeFlags && o->behavior == bhvMario && gCurrentArea && (gMarioState->action & 0x1FF)) break; mash = f % 30 < 3 ? A_BUTTON : 0; one(); } mash = 0; sDelayedWarpOp = sDelayedWarpTimer = 0; }          /* (just on his way into another level by himself: that comes to its end first, or what is left of the old place passes for the new) */
    int from = gCurrLevelNum == level; initiate_warp(level, area, node, from && level == LEVEL_CCM && area == 1 ? 2 : 0);          /* (2: out on the door's other side) */
    if (!from) set_play_mode(4);
    for (int f = 0; f < 1500; f++) { struct Object *o = gMarioState ? gMarioState->marioObj : 0; int in = f > (from ? 40 : 3) && o && o->activeFlags && o->behavior == bhvMario && gCurrLevelNum == level && gCurrAreaIndex == area && gCurrentArea && (gMarioState->action & 0x1FF);
        if (in) { mash = 0; vec3f_copy(born, gMarioState->pos); born_as = gMarioState->action; born_yaw = gMarioState->faceAngle[1]; if (level == LEVEL_TOTWC) { born_as = ACT_FLYING; }          /* (he is on the wing before anybody looks, and may have dropped by now) */
            one(); one(); there = level; return 1; } mash = f % 30 < 3 ? A_BUTTON : 0; one(); }
    mash = 0; return 0; }
static int go_(int level, int area, int act);
static int started, over;                                                   /* game over: a new start with four lives */
CORE int core_go(int level, int area, int act) {                    /* (the level's own board opens at the first star not taken: for the way in it is told so) */
    u8 c[COURSE_COUNT]; memcpy(c, had, sizeof c); int n = gLevelToCourseNumTable[level - 1]; if (n >= 1 && n <= 15) c[n - 1] = (1 << (act - 1)) - 1; file(c, hadf); int lives = gMarioState ? gMarioState->numLives : 4; { extern s16 gTTCSpeedSetting; const char *e = getenv("SM64_CLOCK"); if (e && level == 14) gTTCSpeedSetting = atoi(e); }          /* (tests only: in at that time on the clock) */
    int r = go_(level, area, act); file(had, hadf); if (r && over) lives = 4, over = 0; if (r && started) gMarioState->numLives = lives; started = 1;
    if (r && gMarioState && HUB(level)) { gMarioState->health = 0x880; gMarioState->hurtCounter = gMarioState->healCounter = 0; } return r; }          /* (the original heals him while he flies out of the painting, star or lost life; that flight is not seen here) */
static int isstar(struct Object *o);
static int hadit(struct Object *o) {                               /* a star he has already: see-through, and all Mario 64's own (dance, way out) */
    if (!isstar(o) || o->behavior == bhvBowserKey || gCurrCourseNum <= 0 || !gCurrSaveFileNum) return 0; return save_file_get_star_flags(gCurrSaveFileNum - 1, gCurrCourseNum - 1) >> (o->oBehParams >> 24 & 31) & 1; }
static int through(int area) {                                  /* the pyramid's hidden passage to its boss and back: the original only swaps the part he is in */
    extern void change_area(s32); struct MarioState *m = gMarioState; f32 y = area == 3 ? 160 : 420, z = area == 3 ? -1560 : -880; m->pos[0] = 0; m->pos[1] = y; m->pos[2] = z; vec3f_copy(gMarioObject->header.gfx.pos, m->pos); gMarioObject->oPosX = 0; gMarioObject->oPosY = y; gMarioObject->oPosZ = z;
    born_as = 0; change_area(area); m->area = gCurrentArea; one(); one(); return gCurrAreaIndex == area; }
static struct { int lev, area, id, due, wait, course, star, coins, best, stars, paged, in; f32 pos[3], vel[3]; } OW;          /* the way out of a course: thrown out of its painting */
static int exits(u32 a) { return a == ACT_DEATH_EXIT || a == ACT_UNUSED_DEATH_EXIT || a == ACT_FALLING_DEATH_EXIT || a == ACT_SPECIAL_DEATH_EXIT || a == ACT_EXIT_AIRBORNE || a == ACT_FALLING_EXIT_AIRBORNE || a == ACT_SPECIAL_EXIT_AIRBORNE; }
extern u8 gLastCompletedCourseNum, gLastCompletedStarNum; extern s16 gSaveOptSelectIndex, gMenuMode; extern s32 gCourseDoneMenuTimer;
static int from_lev; s32 core_prev(s32 l) { return from_lev && HUB(gCurrLevelNum) && HUB(l) ? from_lev : l; }          /* the level he came out of: he is let in twice, and at the second time the original's camera would think he came from the castle itself (it films the exits of Tall, Tall Mountain, Rainbow Ride and others from places of their own) */
static void flight0(void) { struct MarioState *m = gMarioState; static int coins; { extern u32 gPrevLevel; if (!HUB(gCurrLevelNum)) from_lev = gCurrLevelNum; else if (from_lev && m && exits(m->action)) gPrevLevel = from_lev; else if (!OW.due && !OW.wait) from_lev = 0; } if (m && !HUB(gCurrLevelNum)) { if (!OW.in || OW.course != gCurrCourseNum || m->numCoins) coins = m->numCoins; if (!OW.in || OW.course != gCurrCourseNum) OW.best = gCurrCourseNum >= 1 && gCurrCourseNum <= 15 ? save_file_get_course_coin_score(gCurrSaveFileNum - 1, gCurrCourseNum - 1) : 0; OW.in = 1; OW.course = gCurrCourseNum; OW.coins = coins; OW.stars = m->numStars; } else OW.in = 0; if (OW.wait && m) { if (!exits(m->action)) { OW.wait = 0; return; } vec3f_copy(m->pos, OW.pos); vec3f_copy(m->vel, OW.vel); m->forwardVel = 0; m->actionTimer = 0; } }
static void flight1(int was) { struct MarioState *m = gMarioState;
    if (gCurrLevelNum != was && !HUB(was) && HUB(gCurrLevelNum) && exits(m->action)) OW.lev = gCurrLevelNum, OW.area = gCurrAreaIndex, OW.id = sWarpDest.nodeId, OW.due = 1, OW.star = gLastCompletedStarNum;
    if (m->action == ACT_EXIT_LAND_SAVE_DIALOG) { gMenuMode = -1; gCourseDoneMenuTimer = 0; gSaveOptSelectIndex = OW.paged ? 4 : 0; } else if (OW.paged) OW.paged = 0, gSaveOptSelectIndex = 0; }          /* (its page is drawn by the director, core_page; 4: go on (3 would leave the game), for all is saved by then) */
static int star_dance;          /* he dances for a new star by his own code, while the other game takes the star its way */
static int go_(int level, int area, int act) { star_dance = 0;
    if (gCurrCreditsEntry) sound_banks_enable(2, 0x03FF); gCurrCreditsEntry = NULL; ended = 0; core_follow = 0; memset(&PA, 0, sizeof PA);
    int within = gCurrLevelNum == level && gCurrAreaIndex != area && gCurrActNum == act && gMarioState && gMarioState->health > 0xFF ? level == LEVEL_CCM ? 0x14 : level == LEVEL_THI ? 0x0A : level == LEVEL_TTM ? (area == 2 ? 0x0A : 0x14) : level == LEVEL_SL ? (area == 2 ? 0x0A : 0x0B) : (level == LEVEL_JRB || level == LEVEL_LLL || level == LEVEL_SSL) && area == 2 ? 0x0A : 0 : 0;
    if (level == LEVEL_SSL && (within || gCurrLevelNum == level && gCurrActNum == act && gMarioState && gMarioState->health > 0xFF) && (gCurrAreaIndex == 3 && area == 2 || gCurrAreaIndex == 2 && area == 3) && through(area)) goto in;
    if (within && go(level, area, within)) goto in;          /* another part of the same visit (slide, ship): coins and all he did are kept, as in the original */
    if (gCurrLevelNum == level) { if (!go(level == LEVEL_CASTLE ? LEVEL_CASTLE_GROUNDS : LEVEL_CASTLE, 1, 0)) return 0; }       /* (out and in again) */
    if (!go(level, 1, level == LEVEL_CASTLE_COURTYARD ? 1 : HUB(level) ? 0 : 0x0A)) return 0;
    if (level == LEVEL_SSL && area == 3) { if (!go(level, 2, 0x0A) || !through(3)) return 0; } else if (!(area == 1 || go(level, area, level == LEVEL_CASTLE ? 0 : level == LEVEL_JRB || level == LEVEL_SL || level == LEVEL_TTM || level == LEVEL_THI ? 0x0A : 0x14))) return 0;
in: for (int f = 0, quiet = 0; f < 600 && quiet < 30; f++) { int said = get_dialog_id() >= 0 || (gTimeStopState & TIME_STOP_ACTIVE) || (gMarioState->action & ACT_GROUP_MASK) == ACT_GROUP_CUTSCENE; quiet = said ? 0 : quiet + 1; mash = said && f % 12 < 3 ? A_BUTTON : 0; one(); }        /* (its word of welcome) */
    mash = 0; return 1; }
CORE int core_arrive(float *p) {                                    /* let him in once more as the original does, now that somebody looks -> 1, and where */
    if (!gMarioState || !gMarioState->marioObj || HUB(gCurrLevelNum) || born_as != ACT_SPAWN_SPIN_AIRBORNE && born_as != ACT_SPAWN_NO_SPIN_AIRBORNE && born_as != ACT_FLYING) return 0;
    int flies = born_as == ACT_FLYING;
    void core_place(float, float, float); int fight = gCurrLevelNum == LEVEL_BOWSER_1 || gCurrLevelNum == LEVEL_BOWSER_2 || gCurrLevelNum == LEVEL_BOWSER_3;          /* (the talk is over and Bowser on the move: Mario must be able to run at once) */
    if (fight) { struct Surface *fl; f32 h = find_floor(born[0], born[1], born[2], &fl); if (fl && h > 0) born[1] = h + 20; else if (gCurrLevelNum == LEVEL_BOWSER_2) born[1] = 1250; set_mario_action(gMarioState, ACT_FREEFALL, 0); } else set_mario_action(gMarioState, born_as, 0); gMarioState->forwardVel = 0; gMarioState->faceAngle[1] = born_yaw; { struct ObjectWarpNode *w = OW.due && gCurrentArea && OW.lev == gCurrLevelNum && OW.area == gCurrAreaIndex ? area_get_warp_node(OW.id) : 0; if (w && w->object) born[0] = w->object->oPosX, born[1] = w->object->oPosY, born[2] = w->object->oPosZ, gMarioState->faceAngle[1] = w->object->oMoveAngleYaw; }          /* (beaten by Bowser: not at the level's beginning, but over the pipe down to him) */
    p[0] = born[0] + OFF(0); p[1] = born[1] + OFF(1); p[2] = born[2] + OFF(2); born_as = 0; core_place(p[0], p[1], p[2]); if (flies) { gMarioState->flags |= MARIO_WING_CAP | MARIO_CAP_ON_HEAD; gMarioState->capTimer = 1200; set_mario_action(gMarioState, ACT_FLYING, 2); }          /* (the tower: he comes in on the wing) */ return 1; }
static int reads;                                                  /* the player reads for himself (else the talks run by) */
static int letter(u8 c, unsigned short *out, int n) {             /* a letter of Mario 64's own set as one of ours, or several */
    static const struct { u8 c; const char *s; } W[] = { { 0x3E, "'" }, { 0x3F, "." }, { 0x50, "up" }, { 0x51, "down" }, { 0x52, "left" }, { 0x53, "right" }, { 0x54, "A" }, { 0x55, "Y" }, { 0x56, "C" }, { 0x57, "ZL" }, { 0x58, "R" }, { 0x6F, "," }, { 0x9E, " " }, { 0x9F, "-" }, { 0xD0, "  " }, { 0xD1, "the" }, { 0xD2, "you" }, { 0xE1, "(" }, { 0xE2, ")(" }, { 0xE3, ")" }, { 0xE4, "+" }, { 0xE5, "&" }, { 0xE6, ":" }, { 0xF2, "!" }, { 0xF3, "%" }, { 0xF4, "?" }, { 0xF5, "\"" }, { 0xF6, "\"" }, { 0xF7, "~" }, { 0xF9, "$" }, { 0xFB, "x" } };
    if (c < 10) out[n++] = '0' + c; else if (c < 36) out[n++] = 'A' + c - 10; else if (c < 62) out[n++] = 'a' + c - 36; else if (c == 0xFA || c == 0xFD) out[n++] = c == 0xFA ? 0x2605 : 0x2606;
    else for (unsigned i = 0; i < sizeof W / sizeof *W; i++) if (W[i].c == c) for (const char *q = W[i].s; *q; q++) out[n++] = *q;
    return n; }
CORE int core_title(int act, unsigned short *out, int max) {       /* the course he is in and its star number act, by name (the ROM's own words) */
    extern void *seg2_course_name_table[], *seg2_act_name_table[]; int c = gCurrCourseNum, n = 0; out[0] = 0; if (c < 1 || c > 15 || act < 1 || act > 6) return 0;
    const u8 *t = segmented_to_virtual(((void **)segmented_to_virtual(seg2_course_name_table))[c - 1]); for (t += 3; *t != 0xFF && n < max / 2; t++) n = letter(*t, out, n);          /* (its number and a space first) */
    out[n++] = '\n'; t = segmented_to_virtual(((void **)segmented_to_virtual(seg2_act_name_table))[(c - 1) * 6 + act - 1]); for (; *t != 0xFF && n < max - 8; t++) n = letter(*t, out, n);
    out[n] = 0; return n; }
CORE int core_says(int on, unsigned short *out, int max) {          /* the page Mario 64 has open, as text -> 0: none; on: it waits for the player's A */
    extern s32 gDialogVariable; extern s8 gDialogBoxState, gDialogLineNum, gLastDialogResponse; extern s16 gDialogTextPos, gLastDialogPageStrPos; extern void *seg2_dialog_table[]; reads = on; int id = get_dialog_id(); out[0] = 0;
    if (core_ending()) { extern s16 gCutsceneMsgIndex; extern u8 *gEndCutsceneStringsEn[]; int n = 0; if (ended) return 0;          /* what Peach says, and the names of those who made it */
        if (gCurrCreditsEntry && gMarioState->action == ACT_CREDITS_CUTSCENE) { if (gMarioState->actionTimer < 61 || !gCurrCreditsEntry->unk0C) return 0; const char **l = (const char **)gCurrCreditsEntry->unk0C; int k = **l - '0'; for (int i = 0; i < k && n < max - 40; i++) { if (i) out[n++] = '\n'; for (const char *q = l[i] + !i; *q && n < max - 2; q++) out[n++] = *q; } }
        else if (gCutsceneMsgIndex >= 0) for (const u8 *t = segmented_to_virtual(gEndCutsceneStringsEn[gCutsceneMsgIndex]); *t != 0xFF && n < max - 6; t++) if (*t == 0xFE) out[n++] = '\n'; else n = letter(*t, out, n);
        out[n] = 0; return 0; }
    if (id < 0 || gDialogBoxState == 3) return 0;          /* (3: it closes) */
    struct DialogEntry *d = segmented_to_virtual(((void **)segmented_to_virtual(seg2_dialog_table))[id]); if (!d) return 0; const u8 *t = (const u8 *)segmented_to_virtual(d->str) + gDialogTextPos; int n = 0, line = 0, ask = gLastDialogResponse == 1, gap = 0, word = 0;
    for (; *t != 0xFF && n < max - 6; t++) { u8 c = *t; if (c == 0xFE) { if (++line >= d->linesPerBox) break; out[n++] = '\n'; gap = 0; continue; }
        if (c == 0xD0) gap++; else { if (gap && ask && ++word == gDialogLineNum && n) out[n - 1] = 0x25CF; gap = 0; }
        if (c == 0xE0) { char b[8]; snprintf(b, 8, "%d", gDialogVariable); for (char *q = b; *q; q++) out[n++] = *q; } else n = letter(c, out, n); }
    out[n] = 0; return 1 + id * 4096 + gDialogTextPos; }
static int lakitu; static u32 doors; CORE void core_doors(unsigned m) { doors = m; }
static int leads(struct Object *o) { return o->behavior == bhvDoorWarp && HUB(gCurrLevelNum) && ((o->oBehParams >> 24 & 255) || doors >> (o->oBehParams >> 16 & 31) & 1); }          /* (a door with a lock says so itself) */
#define FORGOOD (SAVE_FLAG_UNLOCKED_BASEMENT_DOOR | SAVE_FLAG_UNLOCKED_UPSTAIRS_DOOR | SAVE_FLAG_DDD_MOVED_BACK | SAVE_FLAG_MOAT_DRAINED | SAVE_FLAG_UNLOCKED_PSS_DOOR | SAVE_FLAG_UNLOCKED_WF_DOOR | SAVE_FLAG_UNLOCKED_CCM_DOOR | SAVE_FLAG_UNLOCKED_JRB_DOOR | SAVE_FLAG_UNLOCKED_BITDW_DOOR | SAVE_FLAG_UNLOCKED_BITFS_DOOR | SAVE_FLAG_UNLOCKED_50_STAR_DOOR | SAVE_FLAG_HAVE_WING_CAP | SAVE_FLAG_HAVE_METAL_CAP | SAVE_FLAG_HAVE_VANISH_CAP)
/* the eleven levels with a cannon to be opened, in the bits that the castle's own flags leave free */
static const struct { u8 course, bit; } cannons[] = { { COURSE_BOB, 0 }, { COURSE_WF, 4 }, { COURSE_JRB, 5 }, { COURSE_CCM, 16 }, { COURSE_SSL, 17 }, { COURSE_SL, 18 }, { COURSE_WDW, 19 }, { COURSE_TTM, 21 }, { COURSE_THI, 22 }, { COURSE_RR, 23 }, { COURSE_WMOTR, 24 } };
CORE unsigned core_castle(int set, unsigned f) { if (!gCurrSaveFileNum) return 0; u32 *g = &gSaveBuffer.files[gCurrSaveFileNum - 1][0].flags, open = 0; u8 *c = gSaveBuffer.files[gCurrSaveFileNum - 1][0].courseStars;
    for (int i = 0; i < ARRAY_COUNT(cannons); i++) { u8 *o = &c[cannons[i].course]; if (set) *o = *o & 0x7F | (f >> cannons[i].bit & 1) << 7; if (*o & 0x80) open |= 1u << cannons[i].bit; }
    if (set) { *g = *g & ~FORGOOD | f & FORGOOD;
        if (*g & SAVE_FLAG_MOAT_DRAINED && gCurrLevelNum == LEVEL_CASTLE_GROUNDS && gEnvironmentRegions) gEnvironmentRegions[6] = gEnvironmentRegions[12] = -800; }          /* (the grounds only look when they are loaded; the slot may be read after that) */
    return *g & FORGOOD | open; }
CORE void core_records(int set, unsigned char *r) { if (!gCurrSaveFileNum) return; u8 *c = gSaveBuffer.files[gCurrSaveFileNum - 1][0].courseCoinScores; for (int i = 0; i < 15; i++) if (set) c[i] = r[i]; else r[i] = c[i]; }          /* the fifteen courses' coin records */
extern u8 sSoundRequestCount, sNumProcessedSoundRequests;
CORE void core_play(int which) { if (which < 0) { sNumProcessedSoundRequests = sSoundRequestCount; return; } play_sound(which == 3 ? SOUND_MENU_STAR_SOUND : which == 2 ? SOUND_MARIO_GAME_OVER : which ? SOUND_MENU_STAR_SOUND_LETS_A_GO : SOUND_MENU_CHANGE_SELECT, gDefaultSoundArgs); }          /* the star select's two sounds; 3: into a painting; -1: what waits to be heard (his arrival) is forgotten */
CORE void core_behind(void) {                                      /* just put somewhere in the castle's grounds: his camera starts anew, behind him (the original's film at the start brings it there) */
    struct MarioState *m = gMarioState; if (!gCamera || !m || gCurrLevelNum != LEVEL_CASTLE_GROUNDS) return; int start = fabsf(m->pos[0] + 1328) < 100 && fabsf(m->pos[2] - 4664) < 100; vec3f_copy(gPlayerCameraState[0].pos, m->pos); vec3s_copy(gPlayerCameraState[0].faceAngle, m->faceAngle);
    if (start) gPlayerCameraState[0].faceAngle[1] += 0x8000; init_camera(gCamera); gPlayerCameraState[0].faceAngle[1] = m->faceAngle[1]; }
f32 core_eye_at[3]; s32 core_eye_on;
CORE void core_eye(int on, const float *p) { core_eye_on = on && !lakitu; if (on) { for (int a = 0; a < 3; a++) core_eye_at[a] = p[a] - OFF(a); } }          /* where the other game's camera stands: the amps come out in front of it */
CORE int core_camera(int on, float *v) {                          /* on: his own camera decides where forward is (else the other game's, by the pad); v: where it stands, what it looks at, its roll. 1: there is one */
    lakitu = on; if (!gCamera) return 0; for (int i = 0; i < 3; i++) v[i] = gLakituState.pos[i], v[3 + i] = gLakituState.focus[i]; for (int i = 0; i < 6; i++) v[i] += OFF(i % 3); v[6] = gLakituState.roll * (360 / 65536.f); return 1; }
CORE float core_zoom(void) { extern struct CameraFOVStatus sFOVState; float v = sFOVState.fov + sFOVState.fovOffset; return v > 5 && v < 100 ? v : 45; }          /* how wide he sees (degrees, from top to bottom) */
/* What he stands on is what lies under his very middle. The other game's Mario is wider and stands on the edge of a switch or a post just as well: for those all of his feet count */
static void wide(void) {
    static const BehaviorScript *const FOR[] = { bhvBlueCoinSwitch, bhvFloorSwitchAnimatesObject, bhvFloorSwitchGrills, bhvFloorSwitchHardcodedModel, bhvFloorSwitchHiddenObjects, bhvPurpleSwitchHiddenBoxes, bhvCapSwitch, bhvWoodenPost, bhvSmallWhomp, bhvWhompKingBoss };
    struct Object *me = gMarioObject; if (!core_follow || !me || me->platform) return; f32 *at = gMarioState->pos;
    for (int i = 0; i < 8; i++) { struct Surface *q; f32 a = i * 0.7853982f, h = find_floor(at[0] + 55 * sinf(a), at[1] + 60, at[2] + 55 * cosf(a), &q); if (!q || !q->object || h > at[1] + 40 || h < at[1] - 40) continue;
        for (unsigned k = 0; k < sizeof FOR / sizeof *FOR; k++) if (q->object->behavior == segmented_to_virtual(FOR[k])) { me->platform = q->object; return; } } }
CORE int core_tick(const Follow *f, const Pad64 *p, const Piece **out, State64 *s) {
    if (glides && gMarioState) gMarioState->peakHeight = gMarioState->pos[1];          /* (Odyssey's Mario slid off a cliff: for him a deep fall neither hurts nor squashes him broad) */
    if (gMarioState && gMarioState->action == ACT_READING_NPC_DIALOG && gMarioState->actionState >= 9 && gMarioState->actionState < 22 && get_dialog_id() < 0) gMarioState->actionState = 22;          /* (the talk is over: he can go at once, not after half a second of looking up) */
    core_foot = 0;
    static int talk; core_follow = f && f->on; if (f) { FO = *f; if (f->on) half(FO.x, FO.y, 1); FAR_[0] = FO.x; FAR_[1] = FO.y; FAR_[2] = FO.z; FARIN = gCurrAreaIndex; FO.x -= OFF(0); FO.y -= OFF(1); FO.z -= OFF(2); } memset(&PA, 0, sizeof PA); if (p) { PA = *p; } int said = get_dialog_id(); talk = said >= 0 ? talk + 1 : 0; mash = !reads && talk > 20 && talk % 12 < 3 ? A_BUTTON : 0; bounced = pushed = busy = 0; lasthurt = 0;
    if (p && gCamera && !lakitu && (!f->on || p->camyaw)) { gCamera->yaw = p->camyaw * (65536 / 360.f); }
    for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (o->activeFlags && o->behavior != bhvGrandStar && !hadit(o) /* (one he has: the original's own, whoever moves him) */ && !(o->oInteractType == INTERACT_WARP && o->behavior == bhvFadingWarp) && o->oInteractType != INTERACT_DOOR && !leads(o) && (o->oInteractType & (INTERACT_STAR_OR_KEY | INTERACT_WARP | INTERACT_WARP_DOOR | (core_follow ? INTERACT_POLE : 0)))) o->oInteractType = 0; }   /* stars, the ways into other levels and poles are the other game's */
    if (HUB(gCurrLevelNum)) for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (o->activeFlags && o->behavior == bhvSpawnedStarNoLevelExit && hadf >> (24 + (o->oBehParams >> 24 & 31)) & 1) obj_mark_for_deletion(o); }          /* (a Toad's or the rabbit's star: he has it now, and stays where he is) */
    if (star_dance) { struct MarioState *d = gMarioState; u32 a = d->action; if (a != ACT_STAR_DANCE_EXIT && a != ACT_STAR_DANCE_NO_EXIT && a != ACT_STAR_DANCE_WATER && a != ACT_FALL_AFTER_STAR_GRAB) star_dance = 0; else if (a != ACT_FALL_AFTER_STAR_GRAB && d->actionArg & 1 && !d->actionState && d->actionTimer >= 79) d->actionState = 2; }          /* (no question whether to save: it is saved) */
    flight0(); int was = gCurrLevelNum, part = gCurrAreaIndex, left = gMarioState->numLives, door = 0; hop = 0; endless(); s32 whole = gMarioState->health + 0x40 * (gMarioState->healCounter - gMarioState->hurtCounter); if (whole > 0x880) whole = 0x880; u32 did = gMarioState->action; one(); struct MarioState *m = gMarioState; flight1(was);
    if (core_follow) glides = 0; if ((core_follow && busy || glides) && gCurrLevelNum == was && m->health > 0xFF && did != ACT_SQUISHED && m->action != ACT_SQUISHED) {          /* he was thrown, fell or was hit while his own code moved him: the other game counts his health, and heard nothing of it (not where the original takes the whole life by itself) */
        static int quarter; s32 now_ = m->health + 0x40 * (m->healCounter - m->hurtCounter); if (now_ > 0x880) now_ = 0x880; int loss = (whole - now_) / 0x40;          /* (more than full there is not: a coin taken with all his health, hanging, flying or with a cap on, cost him a piece) */ if (loss > 0) { quarter += loss; drained += quarter / 4; quarter %= 4; if (m->hurtCounter > 0 && m->invincTimer < 60) m->invincTimer = 60;          /* (as after every other blow: struck in the middle of a punch he was struck again at the next step, by the same touch) */ m->hurtCounter = 0; m->health = 0x880; } }
    if (gCurrLevelNum == was) tunnel(part); wide();
    if (star_dance) { extern s16 sDelayedWarpOp, sDelayedWarpTimer; if (sDelayedWarpOp == WARP_OP_STAR_EXIT) sDelayedWarpOp = sDelayedWarpTimer = 0, gWarpTransition.isActive = gWarpTransition.pauseRendering = FALSE; }          /* (the other game leads him out, and closes the picture: his own fade would leave nothing drawn before that) */
    { extern s16 sDelayedWarpOp, sDelayedWarpTimer, sSourceWarpNodeId; if (sDelayedWarpOp == WARP_OP_WARP_DOOR) { door = 1 + sSourceWarpNodeId; sDelayedWarpOp = sDelayedWarpTimer = 0; } if (sDelayedWarpOp == WARP_OP_UNKNOWN_01 && gCurrLevelNum == LEVEL_CASTLE && sDelayedWarpTimer < 6) { door = 1 + 9; sDelayedWarpOp = sDelayedWarpTimer = 0; } if (sDelayedWarpOp == WARP_OP_WARP_FLOOR && sSourceWarpNodeId == 0xF3 && sDelayedWarpTimer < 6) { door = 1 + 0xF3; sDelayedWarpOp = sDelayedWarpTimer = 0; }          /* (into the ship; and the caps' courses, the rainbow, the slide and the docks, which one falls out of alive: whoever steers, the other game changes the place) */ if (sDelayedWarpOp == WARP_OP_UNKNOWN_02 && sDelayedWarpTimer < 6) { door = 1 + 5; sDelayedWarpOp = sDelayedWarpTimer = 0; } }
    { extern struct Painting ddd_painting; static int in; const f32 *q = m->pos; int k = gCurrLevelNum != LEVEL_CASTLE || exits(m->action) ? 0 : gCurrAreaIndex == 3 && q[0] > ddd_painting.posX - 45 && q[0] < ddd_painting.posX + 450 && q[2] > 1587 && q[2] < 2406 && q[1] > -1090 && q[1] < -120 ? 12 : gCurrAreaIndex == 2 && q[2] > 7263 && q[2] < 7700 && q[0] > -409 && q[0] < 0 && q[1] > 2600 && q[1] < 3500 ? 13 : 0;
        if (!k) in = 0; else if (++in == 2) door = 1 + k; }          /* the picture that moves back once the submarine is gone (12), and the clock (13; a step later, as its hand is read when he is in it): no place of the level's own can be the way in */          /* (the other game changes the place) */
    { extern s16 sDelayedWarpOp, sDelayedWarpTimer; if (sDelayedWarpOp == WARP_OP_CREDITS_END) ended = 1, sDelayedWarpOp = sDelayedWarpTimer = 0; }
    { extern s16 sDelayedWarpOp, sSourceWarpNodeId; if (sDelayedWarpOp == WARP_OP_GAME_OVER) { over = 1; sDelayedWarpOp = WARP_OP_DEATH; sSourceWarpNodeId = 0xF1; /* WARP_NODE_DEATH */ } }          /* (none left: out of the painting too, not to the original's title, and four new ones) */
    if (gCurrLevelNum != was && (m->action == ACT_DEATH_EXIT || m->action == ACT_UNUSED_DEATH_EXIT || m->action == ACT_FALLING_DEATH_EXIT || m->action == ACT_SPECIAL_DEATH_EXIT)) m->numLives = left > 0 ? left - 1 : 0;          /* the original takes the life while he flies out of the painting (not seen here) */
    *s = (State64){ gCurrLevelNum, gCurrLevelNum == LEVEL_DDD || gCurrLevelNum == LEVEL_WDW ? 1 : gCurrLevelNum == LEVEL_TTM && gCurrAreaIndex > 2 ? 2 : gCurrAreaIndex, gCurrActNum, lasthurt, bounced, said, m->numCoins, m->numStars, m->health >> 8, m->numLives, over ? 2 : 0, m->pos[0] + OFF(0), m->pos[1] + OFF(1), m->pos[2] + OFF(2), m->faceAngle[1] * (360 / 65536.f), m->vel[1], m->forwardVel, m->action, pushed, busy, m->faceAngle[0] * (360 / 65536.f), door }; *out = P; return np; }
CORE int core_frozen(void) { return (gTimeStopState & TIME_STOP_ACTIVE) && (gTimeStopState & TIME_STOP_MARIO_AND_DOORS); }          /* (a star appears: the original holds Mario still while it is shown) */
CORE const char *core_dl(int i) { return i >= 0 && i < NPIECES ? DLS[i].n : i >= NPIECES && i < NPIECES + 11 ? FX[i - NPIECES] : ""; }
CORE int core_solid(int i, const short **d, const char **n) { struct Object *o = &gObjectPool[i]; if (n) { *n = "?"; for (unsigned k = 0; k < sizeof BHV / sizeof *BHV; k++) if (BHV[k].p == o->behavior) *n = BHV[k].n; } if (d) *d = o->collisionData; return o->activeFlags; }
static u32 asked[64]; static int nasked; CORE int core_asked(u32 *o) { int n = nasked > 64 ? 64 : nasked; memcpy(o, asked, sizeof asked); nasked = 0; return n; }          /* (for tests: which sounds; +0x10000: kept quiet) */
static int hush; CORE void core_hush(int on) { hush = on; }
/* the other game's Mario does something: what Mario 64's would sound like (quiet when the other game's sounds are chosen: core_mute) */
CORE void core_noise(int what) { struct MarioState *m = gMarioState; if (!m || !m->marioObj || !m->floor || !gCurrentArea) return; f32 *at = m->marioObj->header.gfx.cameraToObject; extern u32 gAudioRandom; int r = gAudioRandom % 15;
    u32 was = m->flags; m->flags &= ~(MARIO_ACTION_SOUND_PLAYED | MARIO_MARIO_SOUND_PLAYED);
    #define GROUND(s) play_sound((s) + mario_get_terrain_sound_addend(m), at)
    switch (what) {
        case 1: GROUND(SOUND_ACTION_TERRAIN_JUMP); play_sound(SOUND_MARIO_YAH_WAH_HOO + (r % 3 << 16), at); break;          /* a jump */
        case 2: GROUND(SOUND_ACTION_TERRAIN_JUMP); play_sound(SOUND_MARIO_YAHOO_WAHA_YIPPEE + (r % 5 << 16), at); break;          /* the third one */
        case 3: GROUND(SOUND_ACTION_TERRAIN_JUMP); play_sound(SOUND_MARIO_YAHOO, at); break;          /* a long one */
        case 4: GROUND(SOUND_ACTION_TERRAIN_LANDING); break;
        case 5: GROUND(SOUND_ACTION_TERRAIN_HEAVY_LANDING); break;
        case 6: play_sound(SOUND_ACTION_THROW, at); break;          /* the turn before a ground pound */
        case 7: play_sound(SOUND_ACTION_THROW, at); play_sound(SOUND_MARIO_HOOHOO, at); break;          /* a dive */
        case 8: GROUND(SOUND_ACTION_TERRAIN_STEP); break;
        case 9: play_sound(SOUND_ACTION_THROW, at); play_sound(SOUND_MARIO_PUNCH_YAH, at); break;          /* Cappy */
        case 10: play_sound(SOUND_ACTION_SWIM, at); break;
        case 11: play_sound(SOUND_MARIO_WHOA, at); break;          /* he has hold of a ledge */
        case 12: play_sound(SOUND_MARIO_EEUH, at); break;          /* and climbs up */
        case 13: play_sound(SOUND_ACTION_SPIN, at); break;          /* rolls */ }
    m->flags = was; }
s32 core_mute(u32 bits, f32 *pos) {                                /* the other game's sounds were chosen for Mario: his own steps, jumps and voice are not heard twice; jumping on something and hitting it are, nobody else would tell */
    u32 bank = bits >> SOUNDARGS_SHIFT_BANK, id = bits >> SOUNDARGS_SHIFT_SOUNDID & 0xFF; int no = hush && gMarioState && gMarioState->marioObj && pos == gMarioState->marioObj->header.gfx.cameraToObject && bank < 3 && !(bank == 0 && (id == 0x44 || id == 0x59)); asked[nasked++ & 63] = bits >> 16 | (no ? 0x10000 : 0); return no; }
CORE int core_sound(const short **o) { *o = ab; return nab; }
CORE int core_hear(const short **o) { static int odd; int k = (odd ^= 1) ? 528 : 544; apart = 1; if (++idle > 8 && odd) audio_signal_game_loop_tick();          /* (new sounds are begun only when the game has moved: while it stands still, on the star select, it is told so) */
    create_next_audio_buffer(ab, k); *o = ab; return k; }          /* what the last core_tick sounded like (32 kHz, two channels) */
CORE void core_face(float yaw) { if (gMarioState) { gMarioState->faceAngle[1] = (s16)(s32)(yaw * (65536 / 360.f)); if (gMarioState->marioObj) gMarioState->marioObj->header.gfx.angle[1] = gMarioState->faceAngle[1]; } }          /* (for tests) */
CORE void core_scale(float *s) { for (int i = 0; i < 3; i++) s[i] = gMarioState && gMarioState->marioObj ? gMarioState->marioObj->header.gfx.scale[i] : 1; }          /* (flat, under a block) */
CORE int core_arg(void) { return gMarioState ? gMarioState->actionArg : 0; }          /* (which of the three blows) */
CORE void core_here(void) { OW.due = OW.wait = 0; }
CORE void core_fresh(void) { fresh = 1; }          /* (told once he is there: loading takes longer than this waits) */          /* the same level again after a star: no way out of a painting is due */
f32 core_steer = 1; CORE void core_slides(float s) { core_steer = s; }          /* how much the stick turns a slide: 1 as in the original */
CORE int core_ramp(float x, float y, float z, float dx, float dz) {          /* rough ground so steep that only this Mario walks up it (Bowser in the Sky: 76 degrees): just ahead in this direction, or, without one, under him; not the round side of a rolling log */
    int far = dx || dz; if (!gMarioState || !gMarioState->area || !gCurrentArea) return 0; if ((gCurrentArea->terrainType & TERRAIN_MASK) == TERRAIN_SLIDE) return 0;
    for (int d = far ? 25 : 0; d <= (far ? 75 : 0); d += 25) { struct Surface *f = 0; f32 h = find_floor(x + dx * d, y + d * 4.5f + 80, z + dz * d, &f); if (!f || f->object && (f->object->behavior == bhvTtmRollingLog || f->object->behavior == bhvLllRollingLog) || f->normal.y > .68f || h < y - 80 || !(f->type == SURFACE_NOT_SLIPPERY || f->type == SURFACE_HARD_NOT_SLIPPERY || f->type == SURFACE_SWITCH)) continue; if (!far || dx * f->normal.x + dz * f->normal.z < -.3f * sqrtf(f->normal.x * f->normal.x + f->normal.z * f->normal.z)) return 1; }
    return 0; }
CORE int core_slope(float x, float y, float z, float dx, float dz) {          /* the original's own rule for the ground under him: 0 flat enough for both Marios, 1 steep, but here this one stands and walks, 2 he slides (dx, dz: where he wants to walk; up a slippery hill he first runs on) */
    struct MarioState *m = gMarioState; struct Surface *f = 0, *was; f32 h; int r; if (!m || !m->area || !gCurrentArea) return 0; h = find_floor(x, y + 80, z, &f); if (!f || h < y - 80) return 0;
    was = m->floor; m->floor = f; r = mario_floor_is_slippery(m); m->floor = was; if (r) return (dx || dz) && dx * f->normal.x + dz * f->normal.z < 0 ? 1 : 2; return f->normal.y < .91f; }
CORE float core_above(float x, float y, float z) { struct Surface *f = 0; f32 h; if (!gMarioState || !gCurrentArea) return 0; h = find_floor(x, y + 100, z, &f); return f ? y - h : 20000; }          /* how high over the ground that is */
CORE void core_slide(int belly, float vx, float vz) { glides = 1;          /* the other game's Mario begins to slide: from here on by this code */
    struct MarioState *m = gMarioState; if (!m) return; m->peakHeight = m->pos[1]; f32 v = sqrtf(vx * vx + vz * vz); m->floorHeight = find_floor(m->pos[0], m->pos[1] + 100, m->pos[2], &m->floor); if (!m->floor) return; if (m->pos[1] < m->floorHeight + 100) m->pos[1] = m->floorHeight;
    if (belly == 2) { m->faceAngle[1] = atan2s(vz, vx); set_mario_action(m, ACT_WALKING, 0); mario_set_forward_vel(m, v < 8 ? 8 : v > 32 ? 32 : v); return; } if (belly == 3) { m->faceAngle[1] = atan2s(vz, vx); set_mario_action(m, ACT_IDLE, 0); return; }          /* (up a steep ramp) */
    if (v > 1) m->faceAngle[1] = atan2s(vz, vx); set_mario_action(m, belly ? ACT_DIVE_SLIDE : ACT_BUTT_SLIDE, 0); mario_set_forward_vel(m, v); m->slideYaw = m->faceAngle[1]; m->slideVelX = vx; m->slideVelZ = vz; m->vel[0] = vx; m->vel[1] = 0; m->vel[2] = vz; }
CORE void core_heal(void) { if (gMarioState && gMarioState->health > 0xFF) gMarioState->health = 0x880; }          /* (for tests) */
CORE void core_won(void) { if (gMarioState) set_mario_action(gMarioState, ACT_JUMBO_STAR_CUTSCENE, 0); }          /* (for tests: as if he had the great star) */
CORE int core_clock(void) { extern s16 gTTCSpeedSetting; return gTTCSpeedSetting; }          /* how fast the clock's inside goes: 0 slow, 1 fast, 2 now so now so, 3 stopped */
CORE void core_coins(int n) { if (gMarioState) gMarioState->numCoins = gHudDisplay.coins = n; }          /* (for tests) */
CORE int core_stays(void) {                                        /* does the star nearest to him leave him in the level? (a hundred coins; Bowser's red coins; the castle's own) */
    struct Object *b = 0; f32 near = 1e9f; if (!gMarioObject) return 0; if (HUB(gCurrLevelNum) || gCurrLevelNum == LEVEL_BITDW || gCurrLevelNum == LEVEL_BITFS || gCurrLevelNum == LEVEL_BITS) return 1; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!isstar(o)) continue; f32 d = dist_between_objects(o, gMarioObject); if (d < near) near = d, b = o; } return b && b->behavior == bhvSpawnedStarNoLevelExit; }
/* a star is his: the course's coin record, as save_file_collect_star_or_key keeps it, and all of it into the file (doors, cannons and caps too) -> the record */
CORE int core_record(void) { struct MarioState *m = gMarioState; int c = gCurrCourseNum, r = 0; if (!m || gCurrSaveFileNum < 1) return -1;
    if (c >= 1 && c <= 15 && !HUB(gCurrLevelNum)) { r = save_file_get_course_coin_score(gCurrSaveFileNum - 1, c - 1); if (m->numCoins > r) { r = m->numCoins > 255 ? 255 : m->numCoins; gSaveBuffer.files[gCurrSaveFileNum - 1][0].courseCoinScores[c - 1] = r; } }
    { extern s8 gSaveFileModified; gSaveFileModified = TRUE; } save_file_do_save(gCurrSaveFileNum - 1); return r; }
CORE void core_out(int node) { struct ObjectWarpNode *w = gCurrentArea ? area_get_warp_node(node) : 0; if (w && !HUB(gCurrLevelNum)) OW.lev = w->node.destLevel & 0x7F, OW.area = w->node.destArea, OW.id = w->node.destNode, OW.due = !over; else return;
    if (node == 0xF0) { f32 b = 1e9; OW.star = 0; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (isstar(o) && o->activeFlags && gMarioObject) { f32 d = dist_between_objects(o, gMarioObject); if (d < b) b = d, OW.star = (o->oBehParams >> 24 & 31) + 1; } } } }          /* (0xF0 with a star, 0xF1 without a life: where the original would let him out) */
/* just put into the castle: out of the painting as in the original, if he left a course -> 1 and where he starts from (behind the painting; there he waits for core_flight(1)) */
CORE int core_facing(float *y) {                                      /* he comes out of a painting: which way does it throw him? */
    if (!OW.due || !gCurrentArea || OW.lev != gCurrLevelNum || OW.area != gCurrAreaIndex) return 0; struct ObjectWarpNode *w = area_get_warp_node(OW.id); if (!w || !w->object) return 0;
    int k = get_mario_spawn_type(w->object); if (k != MARIO_SPAWN_PAINTING_STAR_COLLECT && k != MARIO_SPAWN_PAINTING_DEATH) return 0; *y = w->object->oMoveAngleYaw * (360 / 65536.f) + 180; return 1; }
CORE void core_beaten(int arena) { OW.lev = arena == LEVEL_BOWSER_1 ? LEVEL_BITDW : arena == LEVEL_BOWSER_2 ? LEVEL_BITFS : LEVEL_BITS; OW.area = 1; OW.id = 0x0C; OW.wait = 0; OW.due = !over; }          /* (by Bowser: he starts again over the pipe down to him) */
CORE void core_in(void) { OW.due = 0; }          /* (he is in, by whatever way: it counts once) */
CORE int core_emerge(float *p) {
    struct MarioState *m = gMarioState; int due = OW.due; OW.due = OW.wait = 0; if (!due || over || !m || !m->marioObj || OW.lev != gCurrLevelNum || OW.area != gCurrAreaIndex) return 0;
    struct ObjectWarpNode *w = area_get_warp_node(OW.id); if (!w || !w->object) return 0; struct Object *o = w->object; u32 a = 0; int lost = 0;
    switch (get_mario_spawn_type(o)) { case MARIO_SPAWN_DEATH: a = ACT_FALLING_DEATH_EXIT; lost = 1; break; case MARIO_SPAWN_PAINTING_DEATH: a = ACT_DEATH_EXIT; lost = 1; break; case MARIO_SPAWN_AIRBORNE_DEATH: a = ACT_UNUSED_DEATH_EXIT; lost = 1; break; case MARIO_SPAWN_LAUNCH_DEATH: a = ACT_SPECIAL_DEATH_EXIT; lost = 1; break;
        case MARIO_SPAWN_PAINTING_STAR_COLLECT: a = ACT_EXIT_AIRBORNE; break; case MARIO_SPAWN_AIRBORNE_STAR_COLLECT: a = ACT_FALLING_EXIT_AIRBORNE; break; case MARIO_SPAWN_LAUNCH_STAR_COLLECT: a = ACT_SPECIAL_EXIT_AIRBORNE; break; }
    if (!a) return 0; OW.pos[0] = o->oPosX; OW.pos[1] = o->oPosY; OW.pos[2] = o->oPosZ; vec3f_copy(m->pos, OW.pos); m->faceAngle[0] = m->faceAngle[2] = 0; m->faceAngle[1] = o->oMoveAngleYaw; m->forwardVel = 0; vec3f_set(m->vel, 0, 0, 0); set_mario_action(m, a, 0); vec3f_copy(OW.vel, m->vel); if (!lost) gLastCompletedCourseNum = OW.course, gLastCompletedStarNum = OW.star, m->prevNumStarsForDialog = OW.stars; if (lost) m->numLives++;          /* (the original takes it as he lands) */
    OW.wait = 1; for (int i = 0; i < 3; i++) p[i] = m->pos[i] + OFF(i); return 1; }
CORE int core_page(int *v, unsigned short *out, int max) {          /* the page after a star: does he stand there and wait for it? -> 1; v: course, star, coins, the course's best; out: the star's name */
    extern void *seg2_course_name_table[], *seg2_act_name_table[]; struct MarioState *m = gMarioState; if (!m || m->action != ACT_EXIT_LAND_SAVE_DIALOG || !m->actionState || OW.paged) return 0;
    int c = OW.course, a = OW.star, n = 0; v[0] = c; v[1] = a; v[2] = OW.coins; v[3] = OW.best; const u8 *t = 0;
    if (c >= 1 && c <= 15 && a >= 1 && a <= 7) t = segmented_to_virtual(((void **)segmented_to_virtual(seg2_act_name_table))[a == 7 ? 15 * 6 + 1 : (c - 1) * 6 + a - 1]); else if (c > 15 && c < 26) t = segmented_to_virtual(((void **)segmented_to_virtual(seg2_course_name_table))[c - 1]);
    if (t) for (; *t != 0xFF && n < max - 8; t++) n = letter(*t, out, n); out[n] = 0; return 1; }
CORE void core_paged(void) { OW.paged = 1; gSaveOptSelectIndex = 4; }
CORE int core_flight(int go) { if (go) OW.wait = 0; return OW.wait || gMarioState && exits(gMarioState->action); }
CORE int core_lost(void) {          /* Odyssey's moves, no health left: a life less by the original's rule -> 1: there was none left, game over (go_ gives four new ones) */
    struct MarioState *m = gMarioState; if (!m) return 0; if (m->numLives > 0) m->numLives--; else over = 1; return over; }
/* the end's scenes: how covered is the picture now, 0 to 255, and 256 more when it is with white, once a step (area.c, render_game; its circles and stars as a plain fade) */
CORE int core_fade(void) {
    extern struct WarpTransition gWarpTransition; extern s16 gWarpTransDelay; static int type, n, was; struct WarpTransition *w = &gWarpTransition; int white = w->data.red > 127 ? 256 : 0; if (w->pauseRendering) { was = 0; return 255 + white; } if (!w->isActive) { was = 0; return 0; }
    if (!was || type != w->type) was = 1, type = w->type, n = 0; if (gWarpTransDelay > 0) return type & 1 ? 0 : 255 + white; n++; int t = w->time > 0 ? w->time : 1, a = n >= t ? 255 : n * 255 / t; a = type & 1 ? a : 255 - a; return a ? a + white : 0; }
CORE unsigned core_timer(int set, unsigned v) { unsigned was = gGlobalTimer; if (set) gGlobalTimer = v; return was; }          /* (tests: bats and the like wobble by the time since the console was switched on) */
CORE int core_cap(void) { return gMarioState ? (gMarioState->flags & (MARIO_VANISH_CAP | MARIO_METAL_CAP | MARIO_WING_CAP)) | gMarioState->capTimer << 8 : 0; }          /* which cap he wears, and how long still (for the route search) */
CORE int core_boss(int i, int *v) { struct Object *o = &gObjectPool[i]; if (i < 0 || i >= OBJECT_POOL_CAPACITY || !o->activeFlags) return 0; v[0] = o->oHealth; v[1] = o->oAction; v[2] = o->oSubAction; v[3] = o->oHeldState; return 1; }          /* (for the route search) how much it still takes, and what it does */
CORE void core_lives(int n) { if (gMarioState) gMarioState->numLives = n; }
CORE int core_lookup(void) {                                       /* he looks straight up with the other game's camera: into the light, by the original's own rule for it */
    extern s16 sDelayedWarpOp; struct MarioState *m = gMarioState; struct Surface *f; if (!m || gCurrLevelNum != LEVEL_CASTLE || gCurrAreaIndex != 1 || sDelayedWarpOp || m->forwardVel > 1 || m->numStars < 10) return 0;
    f32 h = find_floor(m->pos[0], m->pos[1] + 50, m->pos[2], &f); if (!f || f->type != SURFACE_LOOK_UP_WARP || m->pos[1] > h + 10) return 0; level_trigger_warp(m, WARP_OP_UNKNOWN_01); return 1; }
CORE void core_place(float x, float y, float z) { half(x, y, 0); x -= OFF(0); y -= OFF(1); z -= OFF(2); vec3f_set(gMarioState->pos, x, y, z); if (!core_follow && !special(gMarioState->action) && !(gCurrLevelNum == LEVEL_TOTWC && gMarioState->action == ACT_FLYING)) { int has = gMarioState->heldObj != 0; set_mario_action(gMarioState, y < find_water_level(x, z) - 100 ? has ? ACT_HOLD_WATER_IDLE : ACT_WATER_IDLE : has ? ACT_HOLD_FREEFALL : ACT_FREEFALL, 0); } vec3f_set(gMarioState->vel, 0, 0, 0); FO.x = x; FO.y = y; FO.z = z; if (gMarioState->marioObj) { gMarioState->marioObj->oPosX = x; gMarioState->marioObj->oPosY = y; gMarioState->marioObj->oPosZ = z; } }
static int isstar(struct Object *o) { return o->activeFlags && (o->behavior == bhvBowserKey && o->oAction == 1 || o->behavior == bhvStar || o->behavior == bhvStarSpawnCoordinates || o->behavior == bhvSpawnedStar || o->behavior == bhvSpawnedStarNoLevelExit); }
/* where the arrow points: the mission's star if it can be seen; the red coins or the secret places it is made of; another star; with all of them taken, coins -> 1 star, 2 red coin, 3 secret, 4 coin, 0 nothing */
/* who has the star of a mission, as long as it is not there itself (course, mission from 0) */
static const struct { u8 course, act; const BehaviorScript *who; } HOLDS[] = { { 1, 0, bhvKingBobomb }, { 1, 1, bhvKoopa }, { 1, 5, bhvChainChomp }, { 2, 0, bhvWhompKingBoss }, { 3, 1, bhvUnagi }, { 3, 2, bhvTreasureChestsJrb }, { 4, 1, bhvTuxiesMother }, { 4, 2, bhvRacingPenguin }, { 4, 4, bhvSnowmansBottom },
    { 5, 0, bhvGhostHuntBigBoo }, { 5, 1, bhvMerryGoRoundBigBoo }, { 5, 4, bhvBalconyBigBoo }, { 5, 5, bhvMrI }, { 7, 0, bhvBigBully }, { 7, 1, bhvBigBullyWithMinions }, { 8, 0, bhvKlepto }, { 8, 3, bhvEyerokBoss }, { 9, 1, bhvTreasureChests }, { 9, 4, bhvMantaRay }, { 10, 1, bhvBigChillBully }, { 12, 1, bhvUkiki }, { 13, 2, bhvKoopa }, { 13, 5, bhvWigglerHead } };
CORE int core_guide(float *p) {
    struct Object *a = gMarioObject, *b = 0; if (!a || !gCurrentArea) return 0; int c = gCurrCourseNum, want = c >= 1 && c <= 15 ? gCurrActNum - 1 : 0, all = c >= 1 && c <= 15 && (had[c - 1] & 0x3F) == 0x3F, red = 0, hid = 0, kind = 0; f32 near = 1e9f;
    for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!o->activeFlags) continue; int n = o->oBehParams >> 24 & 31; if (o->behavior == bhvHiddenRedCoinStar || o->behavior == bhvBowserCourseRedCoinStar) red = n == want || c > 15 ? 2 : 1; else if (o->behavior == bhvHiddenStar) hid = n == want || c > 15 ? 2 : 1; }
    { int seen = 0; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (isstar(o) && (o->oBehParams >> 24 & 31) == want) seen = 1; }
      if (c >= 1 && c <= 15 && !seen && !all && !(had[c - 1] >> want & 1)) for (unsigned k = 0; k < sizeof HOLDS / sizeof *HOLDS; k++) if (HOLDS[k].course == c && HOLDS[k].act == want) for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!o->activeFlags || o->behavior != segmented_to_virtual(HOLDS[k].who)) continue; int kind2 = o->oBehParams >> 16 & 255; if (HOLDS[k].who == bhvKoopa && kind2 < 2 || HOLDS[k].who == bhvUkiki && kind2 || HOLDS[k].who == bhvMrI && !kind2) continue; f32 d = dist_between_objects(o, a); if (d < near) near = d, b = o, kind = 1; } }
    for (int pass = 0; pass < 5 && !b; pass++) for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!o->activeFlags) continue; int star = isstar(o) && !hadit(o), is = pass == 0 ? !all && star && ((o->oBehParams >> 24 & 31) == want || c > 15) : pass == 1 ? !all && (red == 2 && o->behavior == bhvRedCoin || hid == 2 && o->behavior == bhvHiddenStarTrigger) : pass == 2 ? star : pass == 3 ? !all && (red && o->behavior == bhvRedCoin) : all && (o->behavior == bhvYellowCoin || o->behavior == bhvRedCoin);
        if (!is) continue; f32 d = dist_between_objects(o, a); if (d < near) near = d, b = o, kind = star ? 1 : o->behavior == bhvRedCoin ? 2 : o->behavior == bhvHiddenStarTrigger ? 3 : 4; }
    if (!b) return 0; p[0] = b->oPosX + OFF(0); p[1] = b->oPosY + OFF(1); p[2] = b->oPosZ + OFF(2); return kind; }
CORE int core_starat(int n, float *p) {                            /* where star n stands; 2: it is Bowser's key */
    for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (isstar(o) && (o->oBehParams >> 24 & 31) == n) { p[0] = o->oPosX + OFF(0); p[1] = o->oPosY + OFF(1); p[2] = o->oPosZ + OFF(2); return o->behavior == bhvBowserKey ? 2 : 1; } } return 0; }
CORE int core_objat(int i, float *p) { struct Object *o = &gObjectPool[i]; if (i < 0 || i >= OBJECT_POOL_CAPACITY || !o->activeFlags) return 0; p[0] = o->oPosX + OFF(0); p[1] = o->oPosY + OFF(1); p[2] = o->oPosZ + OFF(2); return 1; }          /* (for the survey) where object i stands */
/* how solid a thing is drawn, 255 fully: Mario by his own state (the vanish cap, warps), a creature by its opacity if its picture asks for that (geo_update_layer_transparency) */
static int fades(struct GraphNode *g, int deep) {
    extern Gfx *geo_update_layer_transparency(s32, struct GraphNode *, void *); struct GraphNode *n = g; if (!g || deep > 24) return 0;
    do { if ((n->type == GRAPH_NODE_TYPE_GENERATED_LIST || n->type == GRAPH_NODE_TYPE_SWITCH_CASE) && (void *)((struct FnGraphNode *)n)->func == (void *)geo_update_layer_transparency || n->children && fades(n->children, deep + 1)) return 1; n = n->next; } while (n && n != g); return 0; }
CORE int core_alpha(int obj) {
    if (obj < 0 || obj >= OBJECT_POOL_CAPACITY) return 255; struct Object *o = &gObjectPool[obj]; if (!(o->activeFlags & ACTIVE_FLAG_ACTIVE)) return 255;
    if (o == gMarioObject) { int s = gBodyStates[0].modelState; return s & 0x100 ? s & 0xFF : 255; }
    static struct { struct GraphNode *g; int yes; } was[OBJECT_POOL_CAPACITY]; static int lv, ar; if (lv != gCurrLevelNum || ar != gCurrAreaIndex) { lv = gCurrLevelNum; ar = gCurrAreaIndex; memset(was, 0, sizeof was); } struct GraphNode *g = o->header.gfx.sharedChild; if (was[obj].g != g) { was[obj].g = g; was[obj].yes = g && fades(g, 0); }
    return !was[obj].yes ? 255 : o->oOpacity < 0 ? 0 : o->oOpacity > 255 ? 255 : o->oOpacity; }
CORE int core_find(const char *name, float *p) {                    /* (for tests) the object of that name nearest to Mario: place, yaw, action, health, held */
    char beh[64]; float at[3]; int by = sscanf(name, "%63[^@]@%f,%f,%f", beh, at, at + 1, at + 2) == 4; if (by) name = beh;          /* ("name@x,y,z": the one nearest to that place instead) */
    struct Object *b = 0; f32 near = 1e9f; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!o->activeFlags) continue; for (unsigned k = 0; k < sizeof BHV / sizeof *BHV; k++) if (BHV[k].p == o->behavior && !strcmp(BHV[k].n, name)) { f32 d = by ? sqrtf(sqr(o->oPosX + OFF(0) - at[0]) + sqr(o->oPosY + OFF(1) - at[1]) + sqr(o->oPosZ + OFF(2) - at[2])) : gMarioObject ? dist_between_objects(o, gMarioObject) : 0; if (d < near) near = d, b = o; } }
    if (!b) return 0; p[0] = b->oPosX + OFF(0); p[1] = b->oPosY + OFF(1); p[2] = b->oPosZ + OFF(2); p[3] = b->oMoveAngleYaw * (360 / 65536.f); p[4] = b->oAction; p[5] = b->oHealth; p[6] = b->oHeldState; return 1; }
CORE int core_touch(float *p) {
    struct Object *a = gMarioObject; if (!a) return 0; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!isstar(o) || o->oIntangibleTimer || hadit(o)) continue; f32 dx = o->oPosX - a->oPosX, dz = o->oPosZ - a->oPosZ, r = (o->hitboxRadius > 0 ? o->hitboxRadius : 80) + a->hitboxRadius, h = o->hitboxHeight > 0 ? o->hitboxHeight : 50, y = o->oPosY - o->hitboxDownOffset;
        if (dx * dx + dz * dz < r * r && a->oPosY <= y + h && a->oPosY + a->hitboxHeight >= y) { p[0] = o->oPosX + OFF(0); p[1] = o->oPosY + OFF(1); p[2] = o->oPosZ + OFF(2); return 1; } } return 0; }
CORE float core_ray(const float *a, const float *b) {               /* how far it is free from a towards b; -1: all the way */
    extern void find_surface_on_ray(Vec3f, Vec3f, struct Surface **, Vec3f); Vec3f o = { a[0] - OFF(0), a[1] - OFF(1), a[2] - OFF(2) }, d = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, h; struct Surface *s = 0; if (!gMarioState || !gMarioState->marioObj) return -1;
    find_surface_on_ray(o, d, &s, h); if (!s || s->flags & SURFACE_FLAG_NO_CAM_COLLISION) return -1; h[0] -= o[0]; h[1] -= o[1]; h[2] -= o[2]; return sqrtf(h[0] * h[0] + h[1] * h[1] + h[2] * h[2]); }
CORE int core_near(float *p) {                                      /* a star he does not touch yet but the other game's Mario might */
    struct Object *a = gMarioObject; if (!a) return 0; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!isstar(o) || hadit(o)) continue; f32 dx = o->oPosX - a->oPosX, dz = o->oPosZ - a->oPosZ, dy = o->oPosY - a->oPosY;
        if (dx * dx + dz * dz < 280 * 280 && dy < 450 && dy > -300) { p[0] = o->oPosX + OFF(0); p[1] = o->oPosY + OFF(1); p[2] = o->oPosZ + OFF(2); return 1; } } return 0; }
/* the star next to him is his: what interact_star_or_key does (the puff, the dance on the ground, in the water or after the fall), only that the other game counts it */
static void fresh_stars(void) {          /* (a star he has cannot be his again before he has gone away from it) */
    if (!fresh || !gMarioObject) return; int near = 0; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!isstar(o) || !hadit(o) || dist_between_objects(o, gMarioObject) > 400) continue; o->oIntangibleTimer = 2; near = 1; }
    fresh = near || fresh < 60 ? fresh + 1 : 0; }
CORE int core_dance(int stays) {
    extern void mario_stop_riding_and_holding(struct MarioState *); extern const BehaviorScript bhvStarKeyCollectionPuffSpawner[]; struct MarioState *m = gMarioState; struct Object *b = 0; f32 near = 1e9f; if (!m || !gMarioObject) return 0;
    for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!isstar(o) || hadit(o)) continue; f32 d = dist_between_objects(o, gMarioObject); if (d < near) near = d, b = o; } if (!b || near > 1500) return 0;
    mario_stop_riding_and_holding(m); if (!stays) { m->hurtCounter = m->healCounter = 0; if (m->capTimer > 1) m->capTimer = 1; }
    u32 a = m->action & ACT_FLAG_AIR ? ACT_FALL_AFTER_STAR_GRAB : m->action & (ACT_FLAG_SWIMMING | ACT_FLAG_METAL_WATER) ? ACT_STAR_DANCE_WATER : stays ? ACT_STAR_DANCE_NO_EXIT : ACT_STAR_DANCE_EXIT;
    spawn_object(b, MODEL_NONE, bhvStarKeyCollectionPuffSpawner); gLastCompletedCourseNum = gCurrCourseNum; gLastCompletedStarNum = (b->oBehParams >> 24 & 31) + 1; b->oInteractStatus = INT_STATUS_INTERACTED; m->interactObj = m->usedObj = b;
    play_sound(SOUND_MENU_STAR_SOUND, gMarioObject->header.gfx.cameraToObject); set_mario_action(m, a, stays); star_dance = 1; return 1; }
CORE unsigned core_had(void) { unsigned m = 0; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (isstar(o) && hadit(o)) m |= 1u << (o->oBehParams >> 24 & 31); } return m; }
CORE unsigned core_stars(void) { unsigned m = 0; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (isstar(o)) m |= 1u << (o->oBehParams >> 24 & 31); } return m; }

CORE int core_room(void) { extern s16 gMarioCurrentRoom; static int last; if (gCurrLevelNum == LEVEL_WDW) return gCurrAreaIndex; if (gMarioCurrentRoom > 0) last = gMarioCurrentRoom; return last; }          /* (a floor of no room leaves the picture as it was) */
CORE float core_sea(int r) { extern s16 *gEnvironmentRegions; extern struct Painting ddd_painting; if (r == -2) return gCurrLevelNum == LEVEL_CASTLE && gCurrAreaIndex == 1 && gMarioState && gMarioState->numStars >= 10 && !(save_file_get_flags() & SAVE_FLAG_HAVE_WING_CAP);          /* (-2: is the light in the hall there?) */
    if (gCurrLevelNum == LEVEL_WDW && r) { extern float gPaintingMarioYEntry; int k = r > 0 ? r : r == -2 ? 0 : r, town = k > 6; static const float box[2][4] = { { -3839, -3839, 4608, 4608 }, { 8449, -3839, 16896, 4608 } };          /* (6: the level's water, 12: the town's; the half he is not in is filled anew when he comes: by the height he jumped in at) */
        if (k < 1 || k > 12) return 0; int j = (k - 1) % 6; if (j == 0) return town; if (j < 5) return box[town][j - 1]; if (gCurrAreaIndex == town + 1 && gEnvironmentRegions) return gEnvironmentRegions[6]; return gPaintingMarioYEntry <= 1382.4f ? 31 : gPaintingMarioYEntry >= 1600 ? 2816 : 1024; }
    if (r < 0) return gCurrLevelNum == LEVEL_CASTLE && gCurrAreaIndex == 3 ? ddd_painting.posX : 0; if (!r) return gMarioState ? find_water_level(gMarioState->pos[0], gMarioState->pos[2]) : -11000; return gEnvironmentRegions && gEnvironmentRegions[0] * 6 >= r ? gEnvironmentRegions[r] : -11000; }          /* how high the level's first water stands (the ship's runs out, Wet-Dry World's goes up and down) */
CORE int core_tune(void) { u16 q = get_current_background_music(); return q == 0xFFFF || !gSequencePlayers[0].enabled ? 0 : q & 0x7F; }          /* the tune he plays now: the level's, or a race's, a boss's, a cap's, a shell's over it */
/* does he look out of the cannon? (hud.c draws its cross then, not yet while the view goes in) */
CORE int core_aiming(void) { return gCurrentArea && gCurrentArea->camera && gCurrentArea->camera->mode == CAMERA_MODE_INSIDE_CANNON; }
f32 core_fov; void core_view(void) {}
