/* play.c: Mario 64 by its own code (built from the player's ROM), without picture or sound: any level and act, by script.
 * play <level> <area> <act> <frames> [script]: script lines  <frame> <buttons> <x> <y>   (held until the next line; x, y in the world's axes when a W follows: toward x z)
 * writes: every object when it appears, moves off, changes action or goes, and Mario each second */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sm64.h"
#include "game/memory.h"
#include "audio/external.h"
#include "game/game_init.h"
#include "game/main.h"
#include "game/level_update.h"
#include "game/save_file.h"
#include "game/object_list_processor.h"
#include "game/area.h"
#include "game/camera.h"
#include "engine/math_util.h"
#include "pc/cliopts.h"
#include "pc/configfile.h"
#include "pc/fs/fs.h"
#include "pc/controller/controller_api.h"
OSMesg D_80339BEC; OSMesgQueue gSIEventMesgQueue; s8 gResetTimer, D_8032C648, gDebugLevelSelect, gShowProfiler, gShowDebugText; s32 gRumblePakPfs; struct RumbleData gRumbleDataQueue[3]; struct StructSH8031D9B0 gCurrRumbleSettings;
extern void thread5_game_loop(void *); void game_loop_one_iteration(void); extern void create_next_audio_buffer(s16 *, u32);
void dispatch_audio_sptask(struct SPTask *t) {} void set_vblank_handler(s32 i, struct VblankHandler *h, OSMesgQueue *q, OSMesg *m) {} 
#ifdef PICTURE                                                             /* (with a picture: tools/original/window.cpp; SHOTS="30,60,90" SHOT_TO=<folder/name>) */
#include "pc/gfx/gfx_pc.h"
#include "pc/gfx/gfx_direct3d11.h"
#include "pc/gfx/gfx_dxgi.h"
s32 core_all, core_follow; f32 core_fov; static float view[7]; void core_view(void) { if (view[6] > 0) for (int i = 0; i < 3; i++) { gLakituState.pos[i] = view[i]; gLakituState.focus[i] = view[3 + i]; gLakituState.roll = 0; } core_fov = view[6]; }
 s32 core_mario(struct MarioState *m) { return -1; } void core_piece(void *a, void *b, Mat4 c, Mat4 *d, s16 e) {} void core_solid_now(struct Object *o, void *p) {}
extern char window_shot[600]; static int drawing;
void send_display_list(struct SPTask *t) { if (drawing) gfx_run((Gfx *)t->task.t.data_ptr); }
static int wanted(int t) { static char *s; if (!s) { s = getenv("SHOTS"); if (!s) s = ""; } for (char *p = s; *p; ) { if (atoi(p) == t) return 1; while (*p && *p != ',') p++; if (*p) p++; } return 0; }
#else
void send_display_list(struct SPTask *t) {}
#endif
 void game_exit(void) { exit(0); } void game_deinit(void) {}
#include <unistd.h>
void initiate_warp(s16, s16, s16, s32);
void set_play_mode(s16);
#include "names.h"
static const char *name(const void *b) { for (unsigned i = 0; i < sizeof BHV / sizeof *BHV; i++) if (BHV[i].p == b) return BHV[i].n; return "?"; }
static int T0 = -1; static u16 held; static float sx, sy; static int world; static OSContPad PAD;
s32 osContInit_(void) { return 0; }
static void headless_read(OSContPad *p) { float x = sx, y = sy; if (world && gMarioState && gMarioState->marioObj && gCamera) { float dx = sx - gMarioState->pos[0], dz = sy - gMarioState->pos[2]; s16 a = atan2s(dz, dx) - gCamera->yaw; float d = sqrtf(dx*dx+dz*dz); x = d < 60 ? 0 : 80 * sins(a); y = d < 60 ? 0 : -80 * coss(a); } p->button |= held; if (x || y) { p->stick_x = x; p->stick_y = y; } }
static void hi(void) {} static u32 rk(void) { return 0; } static void bye(void) {}
struct ControllerAPI controller_sdl = { .init = hi, .read = headless_read, .rawkey = rk, .shutdown = bye };
struct Seen { struct Object *o; const void *b; float x, y, z; s32 act; int on; } S[OBJECT_POOL_CAPACITY];
static float want[7]; int main(int c, char **v) {
    int lev = atoi(v[1]), area = atoi(v[2]), act = atoi(v[3]), n = atoi(v[4]); FILE *sc = c > 5 ? fopen(v[5], "r") : 0; int nf = -1; char nb[64]; float nx, ny, nz; char nw = 0;
    static u64 pool[0x165000 / 8 / 4 * sizeof(void *) * 2]; main_pool_init(pool, pool + sizeof pool / sizeof *pool); gEffectsMemoryPool = mem_pool_init(0x4000, MEMORY_POOL_LEFT); fs_init(sys_ropaths, FS_BASEDIR, getenv("R96SAVE") ? getenv("R96SAVE") : "/tmp/r96save"); gCLIOpts.SkipIntro = 1; configSkipIntro = 1;
    
#ifdef PICTURE
    gfx_init(&gfx_dxgi, &gfx_direct3d11_api, "original"); drawing = 1;
#endif
    audio_init(); sound_init(); thread5_game_loop(NULL); setvbuf(stdout, 0, _IOFBF, 1 << 20);
    int asked = 0; for (int f = 0; f < 4000 + n; f++) {
        static s16 ab[2176]; int inlev = gMarioState && gMarioState->marioObj && gCurrLevelNum == lev && gCurrAreaIndex == area;
        if (!asked) { held = f % 20 < 3 ? START_BUTTON | A_BUTTON : 0; if (gMarioState && gMarioState->marioObj && gCurrLevelNum == 16) { held = 0; if (++T0 > 40) { asked = f; T0 = -1; for (int q = 0; q < COURSE_COUNT; q++) save_file_set_star_flags(gCurrSaveFileNum - 1, q, (1 << (act - 1)) - 1); if (lev != 16) { initiate_warp(lev, area, getenv("ENTRY") ? strtol(getenv("ENTRY"), 0, 16) : 0x0A, 0); set_play_mode(4); } held = 0; } } }
        else if (!inlev && T0 < 0) held = f % 30 < 3 ? A_BUTTON : 0;
        else { if (T0 < 0) { T0 = f; held = 0; sx = sy = 0; world = 0; printf("in level %d area %d act %d\n", gCurrLevelNum, gCurrAreaIndex, gCurrActNum); } int t = f - T0; if (t > n) break;
            for (;;) { if (sc && nf < 0) { char l[200]; if (!fgets(l, 200, sc)) { fclose(sc); sc = 0; break; } nw = 0; float px, py, pz, V_[7]; int vf; if (sscanf(l, "%d V %f %f %f %f %f %f %f", &vf, V_, V_+1, V_+2, V_+3, V_+4, V_+5, V_+6) == 8) { nf = vf; nb[0] = 'V'; nb[1] = 0; memcpy(want, V_, sizeof want); } else if (sscanf(l, "%d P %f %f %f", &nf, &px, &py, &pz) == 4) { nb[0] = 'P'; nb[1] = 0; nx = px; ny = py; nz = pz; } else if (sscanf(l, "%d %63s %f %f %c", &nf, nb, &nx, &ny, &nw) < 4) { nf = -1; continue; } } if (!sc || nf > t) break; if (nb[0] == 'V') { memcpy(view, want, sizeof view); nf = -1; continue; } if (nb[0] == 'P') { gMarioState->pos[0] = nx; gMarioState->pos[1] = ny; gMarioState->pos[2] = nz; gMarioState->peakHeight = ny; gMarioState->forwardVel = 0; nf = -1; continue; } held = 0; for (char *q = nb; *q; q++) held |= *q == 'A' ? A_BUTTON : *q == 'B' ? B_BUTTON : *q == 'Z' ? Z_TRIG : 0; sx = nx; sy = ny; world = nw == 'W'; nf = -1; }
            for (int i = 0; i < OBJECT_POOL_CAPACITY; i++) { struct Object *o = &gObjectPool[i]; int on = o->activeFlags != 0; struct Seen *s = &S[i];
                if (s->on && (!on || s->b != o->behavior)) { printf("%d gone #%d %s\n", t, i, name(s->b)); s->on = 0; }
                if (on && !s->on) { *s = (struct Seen){ o, o->behavior, o->oPosX, o->oPosY, o->oPosZ, o->oAction, 1 }; printf("%d new #%d %s at %.0f %.0f %.0f yaw %.1f param %08x model %d act %d\n", t, i, name(o->behavior), o->oPosX, o->oPosY, o->oPosZ, (s16)o->oFaceAngleYaw / 182.04, o->oBehParams, o->header.gfx.sharedChild ? 1 : 0, o->oAction); }
                else if (on && o->oAction != s->act) { printf("%d act #%d %s %d -> %d at %.0f %.0f %.0f\n", t, i, name(o->behavior), s->act, o->oAction, o->oPosX, o->oPosY, o->oPosZ); s->act = o->oAction; } }
            if (t % 30 == 0) printf("%d mario %.0f %.0f %.0f speed %.0f action %08x hp %x coins %d stars %d\n", t, gMarioState->pos[0], gMarioState->pos[1], gMarioState->pos[2], gMarioState->forwardVel, gMarioState->action, gMarioState->health, gMarioState->numCoins, gMarioState->numStars); }
        if (getenv("SEE") && (f % 60 == 0 || f > 206 && f < 240)) { extern s16 sCurrPlayMode; fprintf(stderr, "%d lvl %d area %d act %08x pos %.0f %.0f %.0f play %d asked %d T0 %d warp %d %d held %x pressed %x\n", f, gCurrLevelNum, gCurrAreaIndex, gMarioState ? gMarioState->action : 0, gMarioState ? gMarioState->pos[0] : 0, gMarioState ? gMarioState->pos[1] : 0, gMarioState ? gMarioState->pos[2] : 0, sCurrPlayMode, asked, T0, (int)sWarpDest.type, (int)sWarpDest.levelNum, held, gPlayer1Controller ? gPlayer1Controller->buttonDown : 0); }
#ifdef PICTURE
        int tt = T0 < 0 || !asked ? -1 : f - T0; if (tt >= 0 && wanted(tt)) snprintf(window_shot, 600, "%s%05d.ppm", getenv("SHOT_TO") ? getenv("SHOT_TO") : "", tt);
        gfx_start_frame();
#endif
        game_loop_one_iteration();
#ifdef PICTURE
        gfx_end_frame();
#endif
        create_next_audio_buffer(ab, 544); create_next_audio_buffer(ab + 1088, 528); }
    if (T0 < 0) printf("never got there: level %d area %d\n", gCurrLevelNum, gCurrAreaIndex); fflush(stdout); _exit(0); }
