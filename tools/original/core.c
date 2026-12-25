/* core.c: see core.h. The rest is the original's own code, untouched but for patch.py's lines. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sm64.h"
#include "game/memory.h"
#include "audio/internal.h"
#include "audio/load.h"
#include "audio/external.h"
#include "game/game_init.h"
#include "game/main.h"
#include "game/level_update.h"
#include "game/save_file.h"
#include "game/object_list_processor.h"
#include "game/interaction.h"
#include "game/ingame_menu.h"
#include "game/area.h"
#include "game/camera.h"
#include "game/mario.h"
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
#define OX (gCurrLevelNum == LEVEL_DDD && gCurrAreaIndex == 2 ? 8192.f : 0.f)
static void half(float x) {                                        /* the half for a place given from outside */
    extern void change_area(s32), warp_camera(f32, f32, f32); struct MarioState *m = gMarioState; if (gCurrLevelNum != LEVEL_DDD || !m || !m->marioObj || !gCurrentArea) return; int to = gCurrAreaIndex == 1 && x > 4500 ? 2 : gCurrAreaIndex == 2 && x < 3700 ? 1 : 0; if (!to) return;
    f32 d = to == 2 ? -8192 : 8192; s16 yaw = gCurrentArea->camera ? gCurrentArea->camera->yaw : 0; m->pos[0] += d; m->marioObj->oPosX = m->pos[0]; change_area(to); m->area = gCurrentArea; warp_camera(d, 0, 0); if (gCurrentArea->camera) gCurrentArea->camera->yaw = yaw; }
static int index_(const void *d) { static struct { const void *p; int i; } h[8192]; unsigned k = (unsigned)((uintptr_t)d >> 3) & 8191; static int in; if (!in) { in = 1; for (int i = 0; i < NPIECES; i++) { unsigned j = (unsigned)((uintptr_t)DLS[i].p >> 3) & 8191; while (h[j].p) j = (j + 1) & 8191; h[j].p = DLS[i].p; h[j].i = i; } } for (; h[k].p; k = (k + 1) & 8191) if (h[k].p == d) return h[k].i; return -1; }
void core_piece(void *o, void *dl, Mat4 m, Mat4 *cam, s16 layer) {
    int ob = (struct Object *)o - gObjectPool, d = index_(dl); if (d < 0 || np == 6000 || ob < 0 || ob >= OBJECT_POOL_CAPACITY) return;
    Piece *q = &P[np]; q->dl = d; q->layer = layer; q->obj = ob; q->nth = 0; for (int i = np - 1; i >= 0 && P[i].obj == ob; i--) if (P[i].dl == d) q->nth++;
    float (*c)[4] = *cam, s = sqrtf(m[0][0]*m[0][0] + m[0][1]*m[0][1] + m[0][2]*m[0][2]); q->flat = fabsf(m[0][0] - s) < .002f * s && fabsf(m[1][1] - s) < .002f * s && s > 0 && !m[0][1] && !m[0][2] && !m[1][0] && !m[1][2] && !m[2][0] && !m[2][1];          /* (exact noughts: a thing that only happens to stand square to the camera is not a sprite: the left flap of the hatch to Bowser) */
    for (int r = 0; r < 4; r++) for (int a = 0; a < 3; a++) { float v = 0; for (int k = 0; k < 3; k++) v += (m[r][k] - (r == 3 ? c[3][k] : 0)) * c[a][k]; q->m[r * 3 + a] = v; } q->m[9] += OX;     /* out of the camera's eyes, into the world */
    np++; }
static Solid SO[64]; static int ns; static u32 sframe; static const char *shape(const void *d) { static const void *lp[64]; static const char *ln[64]; unsigned k = (unsigned)((uintptr_t)d >> 4) & 63; if (lp[k] == d) return ln[k]; for (unsigned i = 0; i < sizeof COLS / sizeof *COLS; i++) if (COLS[i].p == d) { lp[k] = d; return ln[k] = COLS[i].n; } return 0; }
void core_solid_now(struct Object *o, void *data) {
    if (!data || !gMarioObject || dist_between_objects(o, gMarioObject) > (gCurrLevelNum == LEVEL_DDD ? 12000 : 3000)) return;          /* (Bowser's submarine is measured from the middle of the hall) */ const char *n = shape(data); if (!n) return; int i = 0; while (i < ns && SO[i].obj != o - gObjectPool) i++; if (i == 64) return; if (i == ns) ns++; Solid *q = &SO[i]; q->obj = o - gObjectPool; q->shape = n; Mat4 m; Vec3f p = { o->oPosX, o->oPosY, o->oPosZ }; Vec3s a = { o->oFaceAnglePitch, o->oFaceAngleYaw, o->oFaceAngleRoll }; mtxf_rotate_zxy_and_translate(m, p, a);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) q->m[r * 3 + c] = m[r][c] * (r < 3 ? o->header.gfx.scale[r] : 1); q->m[9] += OX; }
CORE int core_solids(const Solid **o) { *o = SO; return ns; }
static int special(u32 a) { return (a & ACT_GROUP_MASK) == ACT_GROUP_CUTSCENE || a == ACT_RIDING_HOOT || a == ACT_IN_CANNON || a == ACT_SHOT_FROM_CANNON || a == ACT_TORNADO_TWIRLING || a == ACT_CAUGHT_IN_WHIRLPOOL; }
s32 core_mario(struct MarioState *m) {                              /* the other game moves him: here he only meets things */
    struct Object *o = m->marioObj; if (!o) return 0; u32 was = m->action; f32 h;
    if ((busy = m->action != FO.action && special(m->action))) return -1;              /* a talk, a ride, a shot, a warp of the original's: its own, by the pad */
    m->prevAction = m->action; m->action = FO.action; if (was != FO.action) m->actionState = m->actionTimer = 0; else m->actionTimer++, m->actionState = m->actionTimer > 1;
    vec3f_set(m->pos, FO.x, FO.y, FO.z); vec3f_set(m->vel, FO.vx, FO.vy, FO.vz); m->faceAngle[0] = m->faceAngle[2] = 0; m->faceAngle[1] = FO.yaw * (65536 / 360.f); m->forwardVel = sqrtf(FO.vx*FO.vx + FO.vz*FO.vz); m->intendedYaw = m->faceAngle[1]; m->input = 0; m->squishTimer = 0;
    m->floorHeight = h = find_floor(m->pos[0], m->pos[1] + 100, m->pos[2], &m->floor); m->ceilHeight = 20000; m->waterLevel = find_water_level(m->pos[0], m->pos[2]); if (!m->floor) return 0;
    m->flags |= MARIO_NORMAL_CAP | MARIO_CAP_ON_HEAD; m->flags &= ~(MARIO_PUNCHING | MARIO_KICKING | MARIO_TRIPPING); if (FO.punch) { m->action = ACT_PUNCHING; m->flags |= MARIO_PUNCHING; } m->health = 0x880;
    u32 a = m->action; s16 hc = m->hurtCounter; f32 v = m->vel[1]; f32 y = m->pos[1], x = m->pos[0], z = m->pos[2]; m->collidedObjInteractTypes = o->collidedObjInteractTypes; m->flags &= 0xFFFFFF; mario_process_interactions(m);
    if (m->hurtCounter > hc) { lasthurt += m->hurtCounter - hc; m->hurtCounter = hc; m->invincTimer = 60; }
    if (m->vel[1] != v && m->vel[1] > 20) bounced = (int)m->vel[1];
    if (m->pos[0] != x || m->pos[2] != z) pushed = 1;
    if (m->action != a && !special(m->action)) { m->action = a; m->actionState = 0; } else if (m->action != a) busy = 1;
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
static const char *const FX[] = { "env_bubble", "env_lava_0", "env_lava_1", "env_lava_2", "env_lava_3", "env_lava_4", "env_lava_5", "env_lava_6", "env_lava_7" };
static void bubbles(void) {                                        /* the air of a level: bubbles of a whirlpool or a jet stream, and of lava (envfx_bubbles.c draws them past everything else) */
    int lava = gEnvFxMode == ENVFX_LAVA_BUBBLES, many = lava ? 15 : gEnvFxMode == ENVFX_WHIRLPOOL_BUBBLES || gEnvFxMode == ENVFX_JETSTREAM_BUBBLES ? gEnvFxBubbleConfig[ENVFX_STATE_PARTICLECOUNT] : 0; if (!gEnvFxBuffer) return;
    for (int i = 0; i < many && np < 6000; i++) { struct EnvFxParticle *e = gEnvFxBuffer + i; if (!e->isAlive || e->animFrame < 0 || lava && e->animFrame > 7) continue; Piece *q = &P[np++]; memset(q, 0, sizeof *q); q->dl = NPIECES + (lava ? 1 + e->animFrame : 0); q->layer = LAYER_ALPHA; q->obj = OBJECT_POOL_CAPACITY - 1; q->nth = i; q->flat = 1; q->m[0] = q->m[4] = q->m[8] = 1; q->m[9] = e->xPos + OX; q->m[10] = e->yPos; q->m[11] = e->zPos; } }
static void one(void) { idle = 0; np = 0; if (!(gTimeStopState & TIME_STOP_ACTIVE)) ns = 0; game_loop_one_iteration(); for (int i = 0; i < ns; i++) { struct Object *o = &gObjectPool[SO[i].obj]; if (o->oAction && (o->behavior == bhvDoor || o->behavior == bhvStarDoor || o->behavior == bhvDoorWarp)) SO[i--] = SO[--ns]; } bubbles();        /* (an open door is no wall, though all else stands still) */
    { gSequencePlayers[0].volumeScale = 0; gSequencePlayers[1].volumeScale = gSequencePlayers[1].seqId == 1 ? 0 : 1; }          /* (his tunes come from music.h, and so does the star's fanfare; the short ones in between and all sounds from here) */
    nab = 0; if (!apart) { create_next_audio_buffer(ab, 544); create_next_audio_buffer(ab + 1088, 528); nab = 1072; } }
CORE int core_start(const char *res) {
    static u64 pool[0x165000 / 8 / 4 * sizeof(void *) * 2]; main_pool_init(pool, pool + sizeof pool / sizeof *pool); gEffectsMemoryPool = mem_pool_init(0x4000, MEMORY_POOL_LEFT); fs_init(sys_ropaths, res, res); gCLIOpts.SkipIntro = 1; configSkipIntro = 1; audio_init(); sound_init(); thread5_game_loop(NULL);
    for (int f = 0; f < 3000; f++) { mash = f % 20 < 3 ? START_BUTTON | A_BUTTON : 0; if (gMarioState && gMarioState->marioObj && gCurrLevelNum == 16) { mash = 0; for (int i = 0; i < 40; i++) one(); return 1; } one(); }
    return 0; }
extern struct SaveBuffer gSaveBuffer; static u8 had[COURSE_COUNT]; static u32 hadf;          /* the stars and keys the player really has, told by the other game */
static void file(const u8 *c, u32 f) { struct SaveFile *s = &gSaveBuffer.files[gCurrSaveFileNum - 1][0]; if (s->flags & SAVE_FLAG_UNLOCKED_BASEMENT_DOOR) f &= ~SAVE_FLAG_HAVE_KEY_1;          /* (a key is used up) */
    for (int i = 0; i < COURSE_COUNT; i++) s->courseStars[i] = (s->courseStars[i] & 0x80) | c[i]; s->flags = (s->flags & 0x00FFFFCF) | f | SAVE_FLAG_FILE_EXISTS; if (gMarioState) gMarioState->numStars = gMarioState->prevNumStarsForDialog = save_file_get_total_star_count(gCurrSaveFileNum - 1, COURSE_MIN - 1, COURSE_MAX - 1); }
CORE void core_progress(const unsigned char *stars, unsigned flags) { memcpy(had, stars, COURSE_COUNT); hadf = flags & 0x7F000030; if (gCurrSaveFileNum) file(had, hadf); }
static f32 born[3]; static u32 born_as; static s16 born_yaw;          /* how the original lets him in: from above, with a spin */
static int go(int level, int area, int node) {                      /* -> 1 when Mario stands there */
    extern s16 sDelayedWarpOp, sDelayedWarpTimer; sDelayedWarpOp = sDelayedWarpTimer = 0;        /* (a way out he was already on: a lost life, a fall) */
    static int there; if (there && gCurrLevelNum != there) { for (int f = 0; f < 600; f++) { struct Object *o = gMarioState ? gMarioState->marioObj : 0; if (f > 40 && o && o->activeFlags && o->behavior == bhvMario && gCurrentArea && (gMarioState->action & 0x1FF)) break; mash = f % 30 < 3 ? A_BUTTON : 0; one(); } mash = 0; sDelayedWarpOp = sDelayedWarpTimer = 0; }          /* (just on his way into another level by himself: that comes to its end first, or what is left of the old place passes for the new) */
    int from = gCurrLevelNum == level; initiate_warp(level, area, node, from && level == LEVEL_CCM && area == 1 ? 2 : 0);          /* (2: out on the door's other side) */
    if (!from) set_play_mode(4);
    for (int f = 0; f < 1500; f++) { struct Object *o = gMarioState ? gMarioState->marioObj : 0; int in = f > (from ? 40 : 3) && o && o->activeFlags && o->behavior == bhvMario && gCurrLevelNum == level && gCurrAreaIndex == area && gCurrentArea && (gMarioState->action & 0x1FF);
        if (in) { mash = 0; vec3f_copy(born, gMarioState->pos); born_as = gMarioState->action; born_yaw = gMarioState->faceAngle[1]; one(); one(); there = level; return 1; } mash = f % 30 < 3 ? A_BUTTON : 0; one(); }
    mash = 0; return 0; }
static int go_(int level, int area, int act);
static int started, over;                                                   /* game over: a new start with four lives */
CORE int core_go(int level, int area, int act) {                    /* (the level's own board opens at the first star not taken: for the way in it is told so) */
    u8 c[COURSE_COUNT]; memcpy(c, had, sizeof c); int n = gLevelToCourseNumTable[level - 1]; if (n >= 1 && n <= 15) c[n - 1] = (1 << (act - 1)) - 1; file(c, hadf); int lives = gMarioState ? gMarioState->numLives : 4; int r = go_(level, area, act); file(had, hadf); if (r && over) lives = 4, over = 0; if (r && started) gMarioState->numLives = lives; started = 1;
    if (r && gMarioState && (level == LEVEL_CASTLE || level == LEVEL_CASTLE_GROUNDS)) { gMarioState->health = 0x880; gMarioState->hurtCounter = gMarioState->healCounter = 0; } return r; }          /* (the original heals him while he flies out of the painting, star or lost life; that flight is not seen here) */
static int isstar(struct Object *o);
static int hadit(struct Object *o) {                               /* a star he has already: see-through, and all Mario 64's own (dance, way out) */
    if (!isstar(o) || o->behavior == bhvBowserKey || gCurrCourseNum <= 0 || !gCurrSaveFileNum) return 0; return save_file_get_star_flags(gCurrSaveFileNum - 1, gCurrCourseNum - 1) >> (o->oBehParams >> 24 & 31) & 1; }
static int through(int area) {                                  /* the pyramid's hidden passage to its boss and back: the original only swaps the part he is in */
    extern void change_area(s32); struct MarioState *m = gMarioState; f32 y = area == 3 ? 160 : 420, z = area == 3 ? -1560 : -880; m->pos[0] = 0; m->pos[1] = y; m->pos[2] = z; vec3f_copy(gMarioObject->header.gfx.pos, m->pos); gMarioObject->oPosX = 0; gMarioObject->oPosY = y; gMarioObject->oPosZ = z;
    born_as = 0; change_area(area); m->area = gCurrentArea; one(); one(); return gCurrAreaIndex == area; }
static int go_(int level, int area, int act) {
    core_follow = 0; memset(&PA, 0, sizeof PA);
    int within = gCurrLevelNum == level && gCurrAreaIndex != area && gCurrActNum == act && gMarioState && gMarioState->health > 0xFF ? level == LEVEL_CCM ? 0x14 : (level == LEVEL_JRB || level == LEVEL_LLL || level == LEVEL_SSL) && area == 2 ? 0x0A : 0 : 0;
    if (level == LEVEL_SSL && (within || gCurrLevelNum == level && gCurrActNum == act && gMarioState && gMarioState->health > 0xFF) && (gCurrAreaIndex == 3 && area == 2 || gCurrAreaIndex == 2 && area == 3) && through(area)) goto in;
    if (within && go(level, area, within)) goto in;          /* another part of the same visit (slide, ship): coins and all he did are kept, as in the original */
    if (gCurrLevelNum == level) { if (!go(level == LEVEL_CASTLE ? LEVEL_CASTLE_GROUNDS : LEVEL_CASTLE, 1, 0)) return 0; }       /* (out and in again) */
    if (!go(level, 1, level == LEVEL_CASTLE || level == LEVEL_CASTLE_GROUNDS ? 0 : 0x0A)) return 0;
    if (level == LEVEL_SSL && area == 3) { if (!go(level, 2, 0x0A) || !through(3)) return 0; } else if (!(area == 1 || go(level, area, level == LEVEL_CASTLE ? 0 : level == LEVEL_JRB ? 0x0A : 0x14))) return 0;
in: for (int f = 0, quiet = 0; f < 600 && quiet < 30; f++) { int said = get_dialog_id() >= 0 || (gTimeStopState & TIME_STOP_ACTIVE) || (gMarioState->action & ACT_GROUP_MASK) == ACT_GROUP_CUTSCENE; quiet = said ? 0 : quiet + 1; mash = said && f % 12 < 3 ? A_BUTTON : 0; one(); }        /* (its word of welcome) */
    mash = 0; return 1; }
CORE int core_arrive(float *p) {                                    /* let him in once more as the original does, now that somebody looks -> 1, and where */
    if (!gMarioState || !gMarioState->marioObj || gCurrLevelNum == LEVEL_CASTLE || gCurrLevelNum == LEVEL_CASTLE_GROUNDS || born_as != ACT_SPAWN_SPIN_AIRBORNE && born_as != ACT_SPAWN_NO_SPIN_AIRBORNE) return 0;
    void core_place(float, float, float); int fight = gCurrLevelNum == LEVEL_BOWSER_1 || gCurrLevelNum == LEVEL_BOWSER_2;          /* (the talk is over and Bowser on the move: Mario must be able to run at once) */
    if (fight) { struct Surface *fl; f32 h = find_floor(born[0], born[1], born[2], &fl); if (fl && h > 0) born[1] = h + 20; else if (gCurrLevelNum == LEVEL_BOWSER_2) born[1] = 1250; set_mario_action(gMarioState, ACT_FREEFALL, 0); } else set_mario_action(gMarioState, born_as, 0); gMarioState->forwardVel = 0; gMarioState->faceAngle[1] = born_yaw; p[0] = born[0] + OX; p[1] = born[1]; p[2] = born[2]; born_as = 0; core_place(p[0], p[1], p[2]); return 1; }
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
    extern s32 gDialogVariable; extern s8 gDialogBoxState, gDialogLineNum, gLastDialogResponse; extern s16 gDialogTextPos, gLastDialogPageStrPos; extern void *seg2_dialog_table[]; reads = on; int id = get_dialog_id(); out[0] = 0; if (id < 0 || gDialogBoxState == 3) return 0;          /* (3: it closes) */
    struct DialogEntry *d = segmented_to_virtual(((void **)segmented_to_virtual(seg2_dialog_table))[id]); if (!d) return 0; const u8 *t = (const u8 *)segmented_to_virtual(d->str) + gDialogTextPos; int n = 0, line = 0, ask = gLastDialogResponse == 1, gap = 0, word = 0;
    for (; *t != 0xFF && n < max - 6; t++) { u8 c = *t; if (c == 0xFE) { if (++line >= d->linesPerBox) break; out[n++] = '\n'; gap = 0; continue; }
        if (c == 0xD0) gap++; else { if (gap && ask && ++word == gDialogLineNum && n) out[n - 1] = 0x25CF; gap = 0; }
        if (c == 0xE0) { char b[8]; snprintf(b, 8, "%d", gDialogVariable); for (char *q = b; *q; q++) out[n++] = *q; } else n = letter(c, out, n); }
    out[n] = 0; return 1 + id * 4096 + gDialogTextPos; }
static int lakitu; static u32 doors; CORE void core_doors(unsigned m) { doors = m; }
static int leads(struct Object *o) { return o->behavior == bhvDoorWarp && (gCurrLevelNum == LEVEL_CASTLE || gCurrLevelNum == LEVEL_CASTLE_GROUNDS) && ((o->oBehParams >> 24 & 255) || doors >> (o->oBehParams >> 16 & 31) & 1); }          /* (a door with a lock says so itself) */
#define FORGOOD (SAVE_FLAG_UNLOCKED_BASEMENT_DOOR | SAVE_FLAG_UNLOCKED_UPSTAIRS_DOOR | SAVE_FLAG_DDD_MOVED_BACK | SAVE_FLAG_MOAT_DRAINED | SAVE_FLAG_UNLOCKED_PSS_DOOR | SAVE_FLAG_UNLOCKED_WF_DOOR | SAVE_FLAG_UNLOCKED_CCM_DOOR | SAVE_FLAG_UNLOCKED_JRB_DOOR | SAVE_FLAG_UNLOCKED_BITDW_DOOR | SAVE_FLAG_UNLOCKED_BITFS_DOOR | SAVE_FLAG_UNLOCKED_50_STAR_DOOR | SAVE_FLAG_HAVE_WING_CAP | SAVE_FLAG_HAVE_METAL_CAP | SAVE_FLAG_HAVE_VANISH_CAP)
CORE unsigned core_castle(int set, unsigned f) { if (!gCurrSaveFileNum) return 0; u32 *g = &gSaveBuffer.files[gCurrSaveFileNum - 1][0].flags; if (set) { *g = *g & ~FORGOOD | f & FORGOOD;
        if (*g & SAVE_FLAG_MOAT_DRAINED && gCurrLevelNum == LEVEL_CASTLE_GROUNDS && gEnvironmentRegions) gEnvironmentRegions[6] = gEnvironmentRegions[12] = -800; }          /* (the grounds only look when they are loaded; the slot may be read after that) */
    return *g & FORGOOD; }
extern u8 sSoundRequestCount, sNumProcessedSoundRequests;
CORE void core_play(int which) { if (which < 0) { sNumProcessedSoundRequests = sSoundRequestCount; return; } play_sound(which ? SOUND_MENU_STAR_SOUND_LETS_A_GO : SOUND_MENU_CHANGE_SELECT, gDefaultSoundArgs); }          /* the star select's two sounds; -1: what waits to be heard (his arrival) is forgotten */
CORE void core_behind(void) {                                      /* just put somewhere in the castle's grounds: his camera starts anew, behind him (the original's film at the start brings it there) */
    struct MarioState *m = gMarioState; if (!gCamera || !m || gCurrLevelNum != LEVEL_CASTLE_GROUNDS) return; int start = fabsf(m->pos[0] + 1328) < 100 && fabsf(m->pos[2] - 4664) < 100; vec3f_copy(gPlayerCameraState[0].pos, m->pos); vec3s_copy(gPlayerCameraState[0].faceAngle, m->faceAngle);
    if (start) gPlayerCameraState[0].faceAngle[1] += 0x8000; init_camera(gCamera); gPlayerCameraState[0].faceAngle[1] = m->faceAngle[1]; }
CORE int core_camera(int on, float *v) {                          /* on: his own camera decides where forward is (else the other game's, by the pad); v: where it stands, what it looks at, its roll. 1: there is one */
    lakitu = on; if (!gCamera) return 0; for (int i = 0; i < 3; i++) v[i] = gLakituState.pos[i], v[3 + i] = gLakituState.focus[i]; v[0] += OX; v[3] += OX; v[6] = gLakituState.roll * (360 / 65536.f); return 1; }
CORE int core_tick(const Follow *f, const Pad64 *p, const Piece **out, State64 *s) {
    static int talk; core_follow = f && f->on; if (f) { FO = *f; if (f->on) half(FO.x); FO.x -= OX; } memset(&PA, 0, sizeof PA); if (p) { PA = *p; } int said = get_dialog_id(); talk = said >= 0 ? talk + 1 : 0; mash = !reads && talk > 20 && talk % 12 < 3 ? A_BUTTON : 0; bounced = pushed = busy = 0; lasthurt = 0;
    if (p && gCamera && !lakitu && (!f->on || p->camyaw)) { gCamera->yaw = p->camyaw * (65536 / 360.f); }
    for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (o->activeFlags && !(!core_follow && hadit(o)) && !(o->oInteractType == INTERACT_WARP && o->behavior == bhvFadingWarp) && o->oInteractType != INTERACT_DOOR && !leads(o) && (o->oInteractType & (INTERACT_STAR_OR_KEY | INTERACT_WARP | INTERACT_WARP_DOOR | (core_follow ? INTERACT_POLE : 0)))) o->oInteractType = 0; }   /* stars, the ways into other levels and poles are the other game's */
    int was = gCurrLevelNum, left = gMarioState->numLives, door = 0; one(); struct MarioState *m = gMarioState;
    { extern s16 sDelayedWarpOp, sDelayedWarpTimer, sSourceWarpNodeId; if (sDelayedWarpOp == WARP_OP_WARP_DOOR) { door = 1 + sSourceWarpNodeId; sDelayedWarpOp = sDelayedWarpTimer = 0; } }          /* (the other game changes the place) */
    { extern s16 sDelayedWarpOp, sSourceWarpNodeId; if (sDelayedWarpOp == WARP_OP_GAME_OVER) { over = 1; sDelayedWarpOp = WARP_OP_DEATH; sSourceWarpNodeId = 0xF1; /* WARP_NODE_DEATH */ } }          /* (none left: out of the painting too, not to the original's title, and four new ones) */
    if (gCurrLevelNum != was && (m->action == ACT_DEATH_EXIT || m->action == ACT_UNUSED_DEATH_EXIT || m->action == ACT_FALLING_DEATH_EXIT || m->action == ACT_SPECIAL_DEATH_EXIT)) m->numLives = left > 0 ? left - 1 : 0;          /* the original takes the life while he flies out of the painting (not seen here) */
    *s = (State64){ gCurrLevelNum, gCurrLevelNum == LEVEL_DDD ? 1 : gCurrAreaIndex, gCurrActNum, lasthurt, bounced, said, m->numCoins, m->numStars, m->health >> 8, m->numLives, over ? 2 : 0, m->pos[0] + OX, m->pos[1], m->pos[2], m->faceAngle[1] * (360 / 65536.f), m->vel[1], m->forwardVel, m->action, pushed, busy, m->faceAngle[0] * (360 / 65536.f), door }; *out = P; return np; }
CORE const char *core_dl(int i) { return i >= 0 && i < NPIECES ? DLS[i].n : i >= NPIECES && i < NPIECES + 9 ? FX[i - NPIECES] : ""; }
CORE int core_solid(int i, const short **d, const char **n) { struct Object *o = &gObjectPool[i]; if (n) { *n = "?"; for (unsigned k = 0; k < sizeof BHV / sizeof *BHV; k++) if (BHV[k].p == o->behavior) *n = BHV[k].n; } if (d) *d = o->collisionData; return o->activeFlags; }
CORE int core_sound(const short **o) { *o = ab; return nab; }
CORE int core_hear(const short **o) { static int odd; int k = (odd ^= 1) ? 528 : 544; apart = 1; if (++idle > 8 && odd) audio_signal_game_loop_tick();          /* (new sounds are begun only when the game has moved: while it stands still, on the star select, it is told so) */
    create_next_audio_buffer(ab, k); *o = ab; return k; }          /* what the last core_tick sounded like (32 kHz, two channels) */
CORE void core_face(float yaw) { if (gMarioState) { gMarioState->faceAngle[1] = (s16)(s32)(yaw * (65536 / 360.f)); if (gMarioState->marioObj) gMarioState->marioObj->header.gfx.angle[1] = gMarioState->faceAngle[1]; } }          /* (for tests) */
CORE void core_heal(void) { if (gMarioState && gMarioState->health > 0xFF) gMarioState->health = 0x880; }          /* (for tests) */
CORE void core_lives(int n) { if (gMarioState) gMarioState->numLives = n; }
CORE void core_place(float x, float y, float z) { half(x); x -= OX; vec3f_set(gMarioState->pos, x, y, z); if (!core_follow && !special(gMarioState->action)) { int has = gMarioState->heldObj != 0; set_mario_action(gMarioState, y < find_water_level(x, z) - 100 ? has ? ACT_HOLD_WATER_IDLE : ACT_WATER_IDLE : has ? ACT_HOLD_FREEFALL : ACT_FREEFALL, 0); } vec3f_set(gMarioState->vel, 0, 0, 0); FO.x = x; FO.y = y; FO.z = z; if (gMarioState->marioObj) { gMarioState->marioObj->oPosX = x; gMarioState->marioObj->oPosY = y; gMarioState->marioObj->oPosZ = z; } }
static int isstar(struct Object *o) { return o->activeFlags && (o->behavior == bhvBowserKey && o->oAction == 1 || o->behavior == bhvStar || o->behavior == bhvStarSpawnCoordinates || o->behavior == bhvSpawnedStar || o->behavior == bhvSpawnedStarNoLevelExit); }
CORE int core_starat(int n, float *p) {                            /* where star n stands; 2: it is Bowser's key */
    for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (isstar(o) && (o->oBehParams >> 24 & 31) == n) { p[0] = o->oPosX + OX; p[1] = o->oPosY; p[2] = o->oPosZ; return o->behavior == bhvBowserKey ? 2 : 1; } } return 0; }
CORE int core_objat(int i, float *p) { struct Object *o = &gObjectPool[i]; if (i < 0 || i >= OBJECT_POOL_CAPACITY || !o->activeFlags) return 0; p[0] = o->oPosX + OX; p[1] = o->oPosY; p[2] = o->oPosZ; return 1; }          /* (for the survey) where object i stands */
CORE int core_find(const char *name, float *p) {                    /* (for tests) the object of that name nearest to Mario: place, yaw, action, health, held */
    struct Object *b = 0; f32 near = 1e9f; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!o->activeFlags) continue; for (unsigned k = 0; k < sizeof BHV / sizeof *BHV; k++) if (BHV[k].p == o->behavior && !strcmp(BHV[k].n, name)) { f32 d = gMarioObject ? dist_between_objects(o, gMarioObject) : 0; if (d < near) near = d, b = o; } }
    if (!b) return 0; p[0] = b->oPosX + OX; p[1] = b->oPosY; p[2] = b->oPosZ; p[3] = b->oMoveAngleYaw * (360 / 65536.f); p[4] = b->oAction; p[5] = b->oHealth; p[6] = b->oHeldState; return 1; }
CORE int core_touch(float *p) {
    struct Object *a = gMarioObject; if (!a) return 0; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!isstar(o) || o->oIntangibleTimer || hadit(o)) continue; f32 dx = o->oPosX - a->oPosX, dz = o->oPosZ - a->oPosZ, r = (o->hitboxRadius > 0 ? o->hitboxRadius : 80) + a->hitboxRadius, h = o->hitboxHeight > 0 ? o->hitboxHeight : 50, y = o->oPosY - o->hitboxDownOffset;
        if (dx * dx + dz * dz < r * r && a->oPosY <= y + h && a->oPosY + a->hitboxHeight >= y) { p[0] = o->oPosX + OX; p[1] = o->oPosY; p[2] = o->oPosZ; return 1; } } return 0; }
CORE float core_ray(const float *a, const float *b) {               /* how far it is free from a towards b; -1: all the way */
    extern void find_surface_on_ray(Vec3f, Vec3f, struct Surface **, Vec3f); Vec3f o = { a[0] - OX, a[1], a[2] }, d = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, h; struct Surface *s = 0; if (!gMarioState || !gMarioState->marioObj) return -1;
    find_surface_on_ray(o, d, &s, h); if (!s || s->flags & SURFACE_FLAG_NO_CAM_COLLISION) return -1; h[0] -= o[0]; h[1] -= o[1]; h[2] -= o[2]; return sqrtf(h[0] * h[0] + h[1] * h[1] + h[2] * h[2]); }
CORE int core_near(float *p) {                                      /* a star he does not touch yet but the other game's Mario might */
    struct Object *a = gMarioObject; if (!a) return 0; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (!isstar(o) || hadit(o)) continue; f32 dx = o->oPosX - a->oPosX, dz = o->oPosZ - a->oPosZ, dy = o->oPosY - a->oPosY;
        if (dx * dx + dz * dz < 280 * 280 && dy < 450 && dy > -300) { p[0] = o->oPosX + OX; p[1] = o->oPosY; p[2] = o->oPosZ; return 1; } } return 0; }
CORE unsigned core_had(void) { unsigned m = 0; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (isstar(o) && hadit(o)) m |= 1u << (o->oBehParams >> 24 & 31); } return m; }
CORE unsigned core_stars(void) { unsigned m = 0; for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; if (isstar(o)) m |= 1u << (o->oBehParams >> 24 & 31); } return m; }

CORE float core_sea(int r) { extern s16 *gEnvironmentRegions; extern struct Painting ddd_painting; if (r < 0) return gCurrLevelNum == LEVEL_CASTLE && gCurrAreaIndex == 3 ? ddd_painting.posX : 0; if (!r) return gMarioState ? find_water_level(gMarioState->pos[0], gMarioState->pos[2]) : -11000; return gEnvironmentRegions && gEnvironmentRegions[0] * 6 >= r ? gEnvironmentRegions[r] : -11000; }          /* how high the level's first water stands (the ship's runs out, Wet-Dry World's goes up and down) */
f32 core_fov; void core_view(void) {}
