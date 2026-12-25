/* hook.h: stands between the controller and Odyssey. The port fills one record per question about the pad (fill_state); ours runs after it,
 * notes what is pressed, and while Mario 64's own code moves Mario it hands Odyssey only the camera stick, PLUS, MINUS and the arrows.
 * Known by its first bytes: another version of the port is left alone (and Mario 64's moves are then not offered). */
static volatile struct { uint64_t b; int lx, ly, rx, ry; } PADNOW; static volatile LONG64 blank_until, behind_until; static volatile LONG want_out; static int hooked;      /* blank_until: a frame number */
static void (*pad_was)(uint64_t *);
/* Odyssey's Mario out of sight and back, by the game's own way of hiding a model, asked on the game's own thread (here) */
/* (only Odyssey's own: our parked pieces have shadow lists the game's function falls over) */
static struct { uint64_t actor, name; int hid; } BODY[64]; static volatile LONG nbodies, hide_want, bodies_busy, hide_off, show_now; static uint64_t body_of;
/* only while the level lives: Mario got a step since the last frame, or he is just now to be seen again for his star (show_now). While a level is taken down its memory still looks right and is not */
/* ... and is he still a Mario at all? His memory is given to others while the next level loads, and what they write there looks like a step too: his table and his state must lie in the game's program, the step be a small number */
static int living(uint64_t m) { uint64_t t, k, v; if (!m || IsBadReadPtr((void *)m, 0x98)) return 0; t = *(uint64_t *)m; k = *(uint64_t *)(m + 0x90); if (t < 0x7000000000ull || t >= 0x7008000000ull || !k || (k & 7) || IsBadReadPtr((void *)k, 0x1c)) return 0; v = *(uint64_t *)(k + 8); return v >= 0x7000000000ull && v < 0x7008000000ull && *(uint32_t *)(k + 24) < 10000000; }
static int lives(void) { static uint32_t was; uint64_t m = *(uint64_t *)(B + MARIO), k; if (hide_off || !living(m) || IsBadReadPtr((void *)(m + 0x90), 8) || !(k = *(uint64_t *)(m + 0x90)) || IsBadReadPtr((void *)(k + 24), 4)) return 0; uint32_t s = *(uint32_t *)(k + 24); int on = s != was || show_now; was = s; return on; }
static void hide_now(uint64_t *c, int on) {
    if (!on || bodies_busy || !nbodies || *(uint64_t *)(B + MARIO) != body_of) return; void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep);
    for (int i = 0; i < nbodies; i++) { uint64_t a = BODY[i].actor, fl; if (IsBadReadPtr((void *)a, 0x108) || *(uint64_t *)(a + 0x48) != BODY[i].name) continue; fl = *(uint64_t *)(a + 0x100); if (IsBadReadPtr((void *)fl, 8)) continue; int hidden = ((uint8_t *)fl)[5], want = hide_want;
        if (want && !hidden) { c[0] = a; call(c, 0x7000000000ull + HIDEMODEL); BODY[i].hid = 1; } else if (!want && hidden && BODY[i].hid) { c[0] = a; call(c, 0x7000000000ull + SHOWMODEL); BODY[i].hid = 0; } }
    memcpy(c, keep, sizeof keep); }
/* With Odyssey's moves he has eight too, counted here: Mario 64's creatures take what they take there (hit8, set by the director), coins give one back, Odyssey's own dangers take three.
 * A hit is Odyssey's own: the mark an enemy of its leaves on him, and the game does the rest (the reaction, the flashing). Its three are kept full until the last of ours is gone. */
static volatile LONG eight = 8, hit8, heal8, bounce; static volatile uint64_t hp_at;
static void eight_now(void) {
    static uint64_t who; static int real_was, mine, give; uint64_t m = *(uint64_t *)(B + MARIO), h = hp_at, tr, kp; if (opt(O_MOVES) == 0) { hit8 = heal8 = 0; eight = 8; who = 0; return; }
    /* a stomp's push: his speed is behind his place; Odyssey pulls 1.5 a frame and Mario 64 4 a tick, so .61 of it goes as high */
    LONG up_ = InterlockedExchange(&bounce, 0); if (up_ && m && !IsBadReadPtr((void *)(m + 0x50), 8)) { uint64_t pose = *(uint64_t *)(m + 0x50); if (pose && !IsBadReadPtr((void *)pose, 0x48)) *(float *)(pose + 0x40) = up_ * .61f; }
    if (!h || !m || IsBadReadPtr((void *)(m + 0x198), 8) || IsBadReadPtr((void *)h, 0x14) || !(tr = *(uint64_t *)(m + 0x140)) || !(kp = *(uint64_t *)(m + 0x198)) || IsBadReadPtr((void *)tr, 4) || IsBadReadPtr((void *)kp, 0x18)) return;
    int *real = (int *)(h + 12), full = ((uint8_t *)h)[8] ? 6 : 3; if (who != m || (!real_was && *real)) { if (who != m && *real >= full && eight <= 0) eight = 8; if (!real_was) eight = 8; who = m; real_was = *real; mine = give = 0; }
    if (*real < real_was) { if (mine) mine = 0; else eight -= 3 * (real_was - *real); give = 0; if (LOG) fprintf(LOG, "hurt: Odyssey's %d -> %d, ours %ld\n", real_was, *real, eight); } else if (*real > real_was) eight += 3 * (*real - real_was);
    LONG up = InterlockedExchange(&heal8, 0), d = InterlockedExchange(&hit8, 0); if (up && eight > 0) eight += up; if (d && *(int *)(kp + 0x14) <= 0 && eight > 0 && !give) { eight -= d; give = 6; mine = 1; } if (eight > 8) eight = 8;
    if (*real > 0) { if (eight > 0) *real = full; else { *real = 1; if (!give) give = 6, mine = 1; } }
    if (give) { *(uint32_t *)tr |= 1 << 2; if (!--give) mine = 0; } real_was = *real; }
/* What Mario 64's people and signs say: a box of our own in the layout of the lives counter (title.py, talk()), as that one is always there. Set on the game's own thread. */
static volatile uint64_t talk_in, hud_in; static unsigned short talk_text[2][512]; static volatile LONG talk_ver, talk_open;
static void talk_now(uint64_t *c) {
    static uint64_t in, of; static LONG ver; static uint64_t box; uint64_t m = *(uint64_t *)(B + MARIO), l = talk_in; if (!l) return; if (l != in) { in = l; of = m; ver = -1; box = 0; } if (m != of) { talk_in = in = 0; return; }
    LONG v = talk_ver; if (v == ver) return; void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep); static const char box_[] = "Talk", text_[] = "TxtTalk"; unsigned short *t = talk_text[v & 1]; int n = 0; while (t[n]) n++;
    if (!box) { c[0] = l + 8; call(c, *(uint64_t *)(*(uint64_t *)(l + 8) + 8)); uint64_t root = *(uint64_t *)(*(uint64_t *)(c[0] + 0x10) + 0x18); c[0] = root; c[1] = (uint64_t)box_; c[2] = 1; call(c, *(uint64_t *)(*(uint64_t *)root + 0x60)); box = c[0]; if (LOG) fprintf(LOG, "talk: box %llx flags %x\n", (unsigned long long)box, box ? *(uint8_t *)(box + 0x58) : 0); }
    if (box) { if (n) { c[0] = l + 8; c[1] = (uint64_t)text_; c[2] = (uint64_t)t; c[3] = 0; c[4] = n; call(c, 0x7000000000ull + 0x631390); } uint8_t *f = (uint8_t *)(box + 0x58); *f = n && talk_open ? *f | 1 : *f & ~1; }
    ver = v; memcpy(c, keep, sizeof keep); }
/* Mario 64's star select, a page in the same layout (title.py, select()): the director says what is on it, here it is put there, on the game's own thread */
typedef struct { int on, n, at, frame; float turn, size[6]; int got; unsigned short text[3][64]; } Page;          /* n stars to be seen, at: the chosen one, turn: its picture 0 to 31; got: a bit for each star he has; the star's name, the course's, its number */
static Page page_[4]; static volatile LONG page_ver;
static uint64_t pane_of(uint64_t *c, void (*call)(uint64_t *, uint64_t), uint64_t root, const char *n) { static char name[32]; snprintf(name, sizeof name, "%s", n); c[0] = root; c[1] = (uint64_t)name; c[2] = 1; call(c, *(uint64_t *)(*(uint64_t *)root + 0x60)); return c[0]; }
static void pane_put(uint64_t p, int on, float x, float y, float sx, float sy) { if (!p) return; float *t = (float *)(p + 0x30), *s = (float *)(p + 0x48); uint8_t *f = (uint8_t *)(p + 0x58); if (on) { t[0] = x; t[1] = y; s[0] = sx; s[1] = sy; } *f = (on ? *f | 1 : *f & ~1) | 0x10; }
/* the level's other displays (health, coins, moons, map, the buttons' names) go while the page is there: all layouts the scene's holder and the health's keep, known by the function all of Odyssey's layouts share */
static uint64_t hud_root[24]; static int hud_n;
static void hud_find(uint64_t *c, void (*call)(uint64_t *, uint64_t), uint64_t l) {
    uint64_t same = *(uint64_t *)(*(uint64_t *)(l + 8) + 8), from[2] = { hud_in, *(uint64_t *)(hud_in + 0x20) }; hud_n = 0;
    for (int w = 0; w < 2; w++) for (int o = 0x10; from[w] && o < 0xA0 && hud_n < 24; o += 8) { if (IsBadReadPtr((void *)(from[w] + o), 8)) break; uint64_t p = *(uint64_t *)(from[w] + o), t; if (p == l || p < 0x7000000000ull || p & 7 || IsBadReadPtr((void *)p, 0x40)) continue; t = *(uint64_t *)(p + 8); if (t < 0x7000000000ull || t >= 0x7008000000ull || t & 7 || IsBadReadPtr((void *)t, 16) || *(uint64_t *)(t + 8) != same) continue;
        c[0] = p + 8; call(c, same); if (!c[0] || IsBadReadPtr((void *)c[0], 0x18)) continue; uint64_t k = *(uint64_t *)(c[0] + 0x10); if (!k || IsBadReadPtr((void *)k, 0x20)) continue; uint64_t r = *(uint64_t *)(k + 0x18); int had = !r || IsBadReadPtr((void *)r, 0x60); for (int i = 0; i < hud_n; i++) had |= hud_root[i] == r; if (!had) hud_root[hud_n++] = r; }
    if (LOG) fprintf(LOG, "page: %d displays beside it\n", hud_n); }
static void page_now(uint64_t *c) {
    static uint64_t in, of, box, g[6], b[6], num[6], rg[17], rb[9]; static LONG ver; static unsigned short was[3][64]; uint64_t m = *(uint64_t *)(B + MARIO), l = talk_in; if (!l) return; if (l != in || of != m) { in = l; of = m; box = 0; ver = -1; memset(was, 0, sizeof was); }
    LONG v = page_ver; if (v == ver) return; Page p = page_[v & 3]; if (!p.on && !box) { ver = v; return; } void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep);
    #define SAY_(name, t, len) { static char n_[32]; snprintf(n_, sizeof n_, "%s", name); static unsigned short t_[64]; memcpy(t_, t, sizeof t_); c[0] = l + 8; c[1] = (uint64_t)n_; c[2] = (uint64_t)t_; c[3] = 0; c[4] = len; call(c, 0x7000000000ull + 0x631390); }
    if (!box) { c[0] = l + 8; call(c, *(uint64_t *)(*(uint64_t *)(l + 8) + 8)); uint64_t root = *(uint64_t *)(*(uint64_t *)(c[0] + 0x10) + 0x18); char n[32]; box = pane_of(c, call, root, "Select"); hud_find(c, call, l);
        for (int i = 0; box && i < 6; i++) { snprintf(n, 32, "PicSelG%d", i); g[i] = pane_of(c, call, root, n); snprintf(n, 32, "PicSelB%d", i); b[i] = pane_of(c, call, root, n); snprintf(n, 32, "TxtSelN%d", i); num[i] = pane_of(c, call, root, n); unsigned short d[64] = { '1' + i }; SAY_(n, d, 1) }
        for (int i = 0; box && i < 17; i++) { snprintf(n, 32, "PicSelRG%d", i); rg[i] = pane_of(c, call, root, n); if (i < 9) { snprintf(n, 32, "PicSelRB%d", i); rb[i] = pane_of(c, call, root, n); } }
        if (LOG) { float *t = box ? (float *)(rg[0] + 0x30) : 0; fprintf(LOG, "page: %llx", (unsigned long long)box); if (t) fprintf(LOG, " a picture at %.1f %.1f, scale %.2f %.2f, size %.0f %.0f flags %x", t[0], t[1], t[6], t[7], t[8], t[9], *(uint8_t *)(rg[0] + 0x58)); fputc('\n', LOG); } }
    if (box) { static const char *const T[] = { "TxtSelAct", "TxtSelCourse", "TxtSelNo" }; if (p.on) for (int i = 0; i < 3; i++) if (memcmp(was[i], p.text[i], sizeof was[i])) { memcpy(was[i], p.text[i], sizeof was[i]); int n = 0; while (n < 63 && was[i][n]) n++; SAY_(T[i], was[i], n) }
        for (int i = 0; i < 6; i++) { int here = p.on && i < p.n; float x = (i - (p.n - 1) / 2.f) * 102, k = p.size[i]; pane_put(g[i], here && i != p.at && p.got >> i & 1, x, 178, k, k); pane_put(b[i], here && i != p.at && !(p.got >> i & 1), x, 178, k, k); pane_put(num[i], here, x, 262, 1, 1); }
        int gold = p.got >> p.at & 1, t = (int)p.turn & 31, mir = 0, k; if (gold) k = t <= 16 ? t : (mir = 1, 32 - t); else { t &= 15; k = t <= 8 ? t : (mir = 1, 16 - t); } float x = (p.at - (p.n - 1) / 2.f) * 102, s = p.size[p.at];          /* (half a turn, or a quarter, and the same mirrored) */
        for (int i = 0; i < 17; i++) pane_put(rg[i], p.on && gold && i == k, x, 178, mir ? -s : s, s); for (int i = 0; i < 9; i++) pane_put(rb[i], p.on && !gold && i == k, x, 178, mir ? -s : s, s);
        pane_put(box, p.on, 0, 0, 1, 1); for (int i = 0; i < hud_n; i++) { uint8_t *f = (uint8_t *)(hud_root[i] + 0x58); *f = p.on ? *f & ~1 : *f | 1; } }
    ver = v; memcpy(c, keep, sizeof keep); }
/* Odyssey's animations: one function starts them all (animator, a string {table, letters}). While Mario 64's code swims and the player wants Odyssey's animation (swim_as),
 * only ours are started, on the game's own thread; what Odyssey's Mario, going along, would start by himself is left out. */
#define STARTANIM 0x3ccf50
static const char *volatile swim_as; static volatile LONG swim_ver; static void (*anim_was)(uint64_t *); static uint64_t animator, anim_of, anim_table; static int anim_mine; static char anim_is[40]; static volatile LONG anim_n;          /* (what Odyssey itself started last, and how many it has) */
static void anim_ours(uint64_t *c) {
    uint64_t m = *(uint64_t *)(B + MARIO); if (!anim_mine && c[1] && !IsBadReadPtr((void *)c[1], 16)) { animator = c[0]; anim_of = m; anim_table = *(uint64_t *)c[1]; if (!swim_as) { const char *n = *(const char **)(c[1] + 8); if (n && !IsBadReadPtr(n, 24)) { snprintf(anim_is, sizeof anim_is, "%s", n); InterlockedIncrement(&anim_n); } } }
    if (LOG && getenv("SM64_ANIMS") && !IsBadReadPtr((void *)c[1], 16)) fprintf(LOG, "anim %s%s from %x\n", *(const char **)(c[1] + 8), anim_mine ? " (ours)" : swim_as ? " (left out)" : "", (uint32_t)(c[30] - 0x7000000000ull)), fflush(LOG);
    if (swim_as && !anim_mine) return; anim_was(c); }
static void anim_now(uint64_t *c) {
    static LONG ver; const char *n = swim_as; LONG v = swim_ver; if (v == ver) return; if (!n || !animator || anim_of != *(uint64_t *)(B + MARIO)) return; ver = v;
    void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep); static uint64_t str[2]; str[0] = anim_table; str[1] = (uint64_t)n; c[0] = animator; c[1] = (uint64_t)str; anim_mine = 1; call(c, 0x7000000000ull + STARTANIM); anim_mine = 0; memcpy(c, keep, sizeof keep); }
/* While Odyssey holds everything still (a star), one thing of ours may go on: its place is taken over by Odyssey's own step for it (al::LiveActor::calcAnim), on the game's thread */
#define CALCANIM 0x67f700
static volatile uint64_t still_go;
static void still_now(uint64_t *c) {
    uint64_t a = InterlockedExchange64((volatile LONG64 *)&still_go, 0), t; if (!a || IsBadReadPtr((void *)a, 0x108) || (t = *(uint64_t *)a) < 0x7000000000ull || t >= 0x7008000000ull || *(uint64_t *)(t + 64) != 0x7000000000ull + CALCANIM) return;
    void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep); c[0] = a; call(c, 0x7000000000ull + CALCANIM); memcpy(c, keep, sizeof keep); }
static void pad_ours(uint64_t *c) {
    uint8_t *s = (uint8_t *)c[0]; uint32_t id = *(uint32_t *)c[1]; pad_was(c); if (id) return; { static uint64_t last; uint64_t f = *(volatile uint64_t *)(B + FRAME); if (f != last) { last = f; int on = lives(); hide_now(c, on); if (on) talk_now(c), page_now(c), anim_now(c); still_now(c); eight_now(); } }
    int *ax = (int *)(s + 16); uint64_t *b = (uint64_t *)(s + 8); PADNOW.b = *b; PADNOW.lx = ax[0]; PADNOW.ly = ax[1]; PADNOW.rx = ax[2]; PADNOW.ry = ax[3];
    if (page_[page_ver & 3].on) { *b = 0; ax[0] = ax[1] = ax[2] = ax[3] = 0; return; }          /* (the star select has the pad for itself) */
    if ((*b & 0x810) == 0x810) { want_out = 1; *b &= ~0x810ull; }                          /* minus and the left stick pressed: exit course (until our menu has it) */
    if ((LONG64)*(volatile uint64_t *)(B + FRAME) < blank_until) { *b &= 0xF00000ull | 0xF000 | 1 << 10 | 1 << 11 | 1 << 5; ax[0] = ax[1] = 0; }
    if ((LONG64)*(volatile uint64_t *)(B + FRAME) < behind_until) *b |= 1 << 6; }          /* L: Odyssey's camera goes behind Mario */
/* A wall between Mario and the camera: Odyssey leaves it there until he has gone on a while (behind the castle's doors for seconds). view_reach: how far it is free
 * from his head (director.c asks Mario 64's walls; 0: free); each picture's own copy of the camera is drawn in to there */
static volatile float view_reach, view_head[3], view_own[6]; static volatile int view_mine;          /* view_mine: Mario 64's own camera, place and aim */
static volatile float view_seen[6];          /* the eye the last picture was really drawn from, and where it looked */
static void (*cam_was)(uint64_t *);
static void cam_ours(uint64_t *c) {
    cam_was(c); float r = view_reach; int own = view_mine; uint64_t at = c[29] - 0xf0; if (at < 0x10000 || IsBadReadPtr((void *)(at + 8), 0x54)) return; float *e = (float *)(at + 0x38), d[3], l = 0; { float xy[2]; memcpy(xy, &c[8], 8); view_seen[0] = xy[0]; view_seen[1] = xy[1]; for (int i = 2; i < 6; i++) view_seen[i] = e[i]; } if (r <= 0 && !own) return; memcpy(e, &c[8], 8);          /* (its x and y are still on their way there) */
    { static int n; if (LOG && !own && n < 6) n++, fprintf(LOG, "drawn from %.0f %.0f %.0f to %.0f %.0f %.0f, head %.0f %.0f %.0f, free %.0f\n", e[0], e[1], e[2], e[3], e[4], e[5], view_head[0], view_head[1], view_head[2], r); }
    for (int i = 0; i < 3; i++) d[i] = e[i] - view_head[i], l += d[i] * d[i]; l = sqrtf(l); if (own) { if (l > 9000) return; for (int i = 0; i < 3; i++) e[i] = view_own[i], e[3 + i] = view_own[3 + i], e[6 + i] = i == 1; } else { if (l <= r || l > 6000) return; for (int i = 0; i < 3; i++) e[i] = view_head[i] + d[i] * r / l; if (r < 500) e[1] += (500 - r) * .6f; float far_ = 0; for (int i = 0; i < 3; i++) far_ += (e[3 + i] - view_head[i]) * (e[3 + i] - view_head[i]); if ((far_ = sqrtf(far_)) > 300) for (int i = 0; i < 3; i++) e[3 + i] = view_head[i] + (e[3 + i] - view_head[i]) * 300 / far_; }          /* (where it looks trails behind after a jump: near him now, or it would turn there) */
    for (int i = 0; i < 6; i++) view_seen[i] = e[i];          /* (close to him: a little from above) */
    memcpy(&c[8], e, 8); float *m = (float *)(at + 8), *a = e + 3, *u = e + 6, z[3], x[3], y[3], n = 0; for (int i = 0; i < 3; i++) z[i] = e[i] - a[i], n += z[i] * z[i]; if ((n = sqrtf(n)) < 1) return; for (int i = 0; i < 3; i++) z[i] /= n;
    x[0] = u[1] * z[2] - u[2] * z[1]; x[1] = u[2] * z[0] - u[0] * z[2]; x[2] = u[0] * z[1] - u[1] * z[0]; if ((n = sqrtf(x[0] * x[0] + x[1] * x[1] + x[2] * x[2])) < .01f) return; for (int i = 0; i < 3; i++) x[i] /= n;
    y[0] = z[1] * x[2] - z[2] * x[1]; y[1] = z[2] * x[0] - z[0] * x[2]; y[2] = z[0] * x[1] - z[1] * x[0];          /* (its matrix was made before we came: made again, 3 rows of 4) */
    { static int n; if (LOG && n < 2) n++, fprintf(LOG, "drawn: was %.2f %.2f %.2f %.0f / %.2f %.2f %.2f %.0f / %.2f %.2f %.2f %.0f\n", m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[8], m[9], m[10], m[11]); }
    const float *k[3] = { x, y, z }; for (int i = 0; i < 3; i++) { for (int j = 0; j < 3; j++) m[i * 4 + j] = k[i][j]; m[i * 4 + 3] = -(k[i][0] * e[0] + k[i][1] * e[1] + k[i][2] * e[2]); }
    { static int n; if (LOG && n < 2) n++, fprintf(LOG, "drawn: now %.2f %.2f %.2f %.0f / %.2f %.2f %.2f %.0f / %.2f %.2f %.2f %.0f\n", m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[8], m[9], m[10], m[11]); } }
static void hook_cam(void) {
    static const uint8_t head[15] = { 0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x58, 0x01, 0, 0 }; uint8_t *f = (uint8_t *)(B + CAMERADRAW), h[15]; DWORD o;
    if (!rd((uint64_t)f, h, 15) || memcmp(h, head, 15)) { if (LOG) fprintf(LOG, "camera: another version\n"); return; }
    uint8_t *t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); uint64_t back = (uint64_t)f + 15, to = (uint64_t)cam_ours; memcpy(t, h, 15);
    memcpy(t + 15, "\xFF\x25\0\0\0\0", 6); memcpy(t + 21, &back, 8); cam_was = (void *)t; uint8_t j[15] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0; j[12] = j[13] = j[14] = 0x90;
    if (VirtualProtect(f, 15, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 15); VirtualProtect(f, 15, o, &o); FlushInstructionCache(H, f, 15); } }
static void hook_pad(void) {
    static const uint8_t head[12] = { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53 }; uint8_t *f = (uint8_t *)(B + FILLPAD), h[12]; DWORD o;
    if (!rd((uint64_t)f, h, 12) || memcmp(h, head, 12)) { if (LOG) fprintf(LOG, "pad: another version\n"); return; }
    uint8_t *t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); uint64_t back = (uint64_t)f + 12, to = (uint64_t)pad_ours; memcpy(t, h, 12);
    memcpy(t + 12, "\xFF\x25\0\0\0\0", 6); memcpy(t + 18, &back, 8); pad_was = (void *)t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
    if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); hooked = 1; } }
/* Odyssey's health display with Mario 64's eight: the display asks three small functions for the health, the most there is and the usual most, and draws
 * ring = length * health / most, and the number. Asked from the display's own code they answer with Mario 64's; everyone else (being hurt, hearts, saving) gets Odyssey's. */
static volatile LONG hp64 = -1; static void (*hp_was[3])(uint64_t *);
static int hp_ours(uint64_t *c, int which) {
    if (!which) hp_at = c[0];
    uint32_t from = (uint32_t)(c[30] - 0x7000000000ull); int shows = (from >= 0x1ac000 && from < 0x1cc000) || from == 0x1e7b9c;
    { static uint32_t seen[64]; static int n; int i = 0; while (i < n && seen[i] != (from << 2 | which)) i++; if (LOG && i == n && n < 64) { seen[n++] = from << 2 | which; fprintf(LOG, "health %d asked from %x: %s\n", which, from, shows ? "display" : "game"); } }
    if (from == 0x1c96b8 && !IsBadWritePtr((void *)(c[19] + 0x54), 8)) {          /* the refill at a star counts from what it showed last (+0x54, new number in register 27) to its goal (+0x58), one by one, and the game waits for the two to be the same.
         * Both within the look in use, or the other one flashes by; the goal first: held at 8 on the way to 17 it never ended, and he stood at his star for good */
        int lo = opt(O_HUD) ? 0 : 9, h = hp64 < 0 ? eight : hp64, goal = lo + (h < 0 ? 0 : h > 8 ? 8 : h), now_ = (int)c[27]; if (now_ < lo || now_ > lo + 8) now_ = goal;
        *(int *)(c[19] + 0x58) = goal; *(int *)(c[19] + 0x54) = now_; c[27] = (uint32_t)now_; c[20] = (uint32_t)goal; }
    if (!shows) return 0; if (hp64 < 0 && !which) { c[0] = (eight < 0 ? 0 : eight) + (opt(O_HUD) ? 0 : 9); return 1; }          /* (Odyssey's moves: eight_now) */
    c[0] = which ? 17 : hp64 + (opt(O_HUD) ? 0 : 9); return 1; }          /* (the layout has both looks on one line: 0 to 8 the ring, 9 to 17 the power meter; title.py gauge()) */
static void hp_now(uint64_t *c) { if (!hp_ours(c, 0)) hp_was[0](c); }
static void hp_most(uint64_t *c) { if (!hp_ours(c, 1)) hp_was[1](c); }
static void hp_usual(uint64_t *c) { if (!hp_ours(c, 2)) hp_was[2](c); }
/* the port's compiled copy of one of Odyssey's functions, from the table its game library offers (gamelib.h) */
static uint8_t *compiled(uint32_t at) {
    HMODULE g = GetModuleHandleW(L"odyssey_game.dll"); uint64_t (*tables)(void) = g ? (void *)GetProcAddress(g, "odyssey_game_tables") : 0; if (!tables) return 0;
    uint64_t t = tables(), w = 0x7000000000ull + at; uint32_t nm = *(uint32_t *)(t + 16); if (nm > 4) return 0;
    for (uint32_t m = 0; m < nm; m++) { uint64_t *e = (uint64_t *)(t + 24 + 32 * m), *ad = (uint64_t *)e[1], lo = 0, hi = *(uint64_t *)e[3], n = hi; while (lo < hi) { uint64_t k = (lo + hi) / 2; if (ad[k] < w) lo = k + 1; else hi = k; } if (lo < n && ad[lo] == w) return (uint8_t *)((uint64_t *)e[2])[lo]; }
    return 0; }
static void hook_health(void) {
    static const uint8_t head[12] = { 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x6C, 0x24, 0x20 }; static const uint32_t at[3] = { HP_NOW, HP_MOST, HP_USUAL }; void (*ours[3])(uint64_t *) = { hp_now, hp_most, hp_usual }; uint8_t *f[3]; DWORD o;
    for (int t = 0; t < 3000 && !GetModuleHandleW(L"odyssey_game.dll"); t++) Sleep(10);
    for (int i = 0; i < 3; i++) if (!(f[i] = compiled(at[i])) || memcmp(f[i], head, 12)) { if (LOG) fprintf(LOG, "health: another version\n"); return; }
    uint8_t *t = VirtualAlloc(0, 192, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); if (!t) return;
    for (int i = 0; i < 3; i++, t += 64) { uint64_t back = (uint64_t)f[i] + 12, to = (uint64_t)ours[i]; memcpy(t, head, 12); memcpy(t + 12, "\xFF\x25\0\0\0\0", 6); memcpy(t + 18, &back, 8); hp_was[i] = (void *)t;
        uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0; if (VirtualProtect(f[i], 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f[i], j, 12); VirtualProtect(f[i], 12, o, &o); FlushInstructionCache(H, f[i], 12); } }
    if (LOG) fprintf(LOG, "health: ours\n"); }
/* every remark of Cappy's is asked for at one place of Odyssey's (the holder of the scene, which remark -> whether it is shown): Mario 64 has none */
#define CAPSAYS 0x20bea0
static void (*cap_was)(uint64_t *);
static void cap_ours(uint64_t *c) { if (opt(O_CAPPY)) cap_was(c); else c[0] = 0; }
static void hook_cappy(void) {
    static const uint8_t head[12] = { 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x6C, 0x24, 0x20 }; uint8_t *f = GetModuleHandleW(L"odyssey_game.dll") ? compiled(CAPSAYS) : 0, *t; DWORD o;
    if (!f || memcmp(f, head, 12) || !(t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) { if (LOG) { fprintf(LOG, "Cappy: another version"); for (int i = 0; f && i < 16; i++) fprintf(LOG, " %02x", f[i]); fprintf(LOG, "\n"); } return; }
    uint64_t back = (uint64_t)f + 12, to = (uint64_t)cap_ours; memcpy(t, head, 12); memcpy(t + 12, "\xFF\x25\0\0\0\0", 6); memcpy(t + 18, &back, 8); cap_was = (void *)t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
    if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); if (LOG) fprintf(LOG, "Cappy: ours\n"); } }
static void hook_anim(void) {
    static const uint8_t head[12] = { 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x6C, 0x24, 0x20 }; uint8_t *f = GetModuleHandleW(L"odyssey_game.dll") ? compiled(STARTANIM) : 0, *t; DWORD o;
    if (!f || memcmp(f, head, 12) || !(t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) { if (LOG) fprintf(LOG, "animations: another version\n"); return; }
    uint64_t back = (uint64_t)f + 12, to = (uint64_t)anim_ours; memcpy(t, head, 12); memcpy(t + 12, "\xFF\x25\0\0\0\0", 6); memcpy(t + 18, &back, 8); anim_was = (void *)t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
    if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); if (LOG) fprintf(LOG, "animations: ours\n"); } }
/* Odyssey's two coin counters: the yellow one counts the coins of this visit as Mario 64 does, the one for a kingdom's own coins (not used here) Mario's lives.
 * The counters ask small functions for their numbers; asked from there, ours answer. */
static volatile LONG coins64 = -1, lives64 = -1; static void (*own_was[2])(uint64_t *);
static int counter(uint64_t *c) { uint32_t from = (uint32_t)(c[30] - 0x7000000000ull); return from >= 0x1c1c00 && from < 0x1c2600; }
static void coin_now(uint64_t *c) { c[0] = counter(c) && coins64 >= 0 ? (uint32_t)coins64 : *(uint32_t *)(*(uint64_t *)(c[0] + 0x20) + 0x5d8); }
static void coin_all(uint64_t *c) { c[0] = counter(c) && coins64 >= 0 ? (uint32_t)coins64 : *(uint32_t *)(*(uint64_t *)(c[0] + 0x20) + 0x5dc); }
static void own_now(uint64_t *c) { if (counter(c) && lives64 >= 0) c[0] = (uint32_t)lives64; else own_was[0](c); }
static void own_all(uint64_t *c) { if (counter(c) && lives64 >= 0) c[0] = (uint32_t)lives64; else own_was[1](c); }
static void own_shown(uint64_t *c) {
    if ((uint32_t)(c[30] - 0x7000000000ull) == 0x1e792c) hud_in = c[19], talk_in = *(uint64_t *)(c[19] + 0x30);
    if ((uint32_t)(c[30] - 0x7000000000ull) == 0x1e792c && lives64 >= 0) { c[0] = 1; return; }
    c[1] = *(uint32_t *)(*(uint64_t *)(c[0] + 0x20) + 0xa38); void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); call(c, 0x7000000000ull + 0x4dc750); }
static void hook_counters(void) {
    static const uint8_t A[12] = { 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x6C, 0x24, 0x20 }, Q[11] = { 0x55, 0x56, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8D, 0x6C, 0x24, 0x20 };
    static const struct { uint32_t at; void (*to)(uint64_t *); int was; } F[5] = { { 0x4d4f50, coin_now, -1 }, { 0x4d4f60, coin_all, -1 }, { 0x4d4e20, own_shown, -1 }, { 0x4d4df0, own_now, 0 }, { 0x4d4e00, own_all, 1 } }; uint8_t *f[5]; DWORD o;
    if (!GetModuleHandleW(L"odyssey_game.dll")) return;
    for (int i = 0; i < 5; i++) if (!(f[i] = compiled(F[i].at)) || memcmp(f[i], F[i].was < 0 ? Q : A, F[i].was < 0 ? 11 : 12)) { if (LOG) fprintf(LOG, "counters: another version\n"); return; }
    uint8_t *t = VirtualAlloc(0, 128, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); if (!t) return;
    for (int i = 0; i < 5; i++) {
        if (F[i].was >= 0) { uint64_t back = (uint64_t)f[i] + 12; memcpy(t, A, 12); memcpy(t + 12, "\xFF\x25\0\0\0\0", 6); memcpy(t + 18, &back, 8); own_was[F[i].was] = (void *)t; t += 64; }
        uint64_t to = (uint64_t)F[i].to; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0; if (VirtualProtect(f[i], 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f[i], j, 12); VirtualProtect(f[i], 12, o, &o); FlushInstructionCache(H, f[i], 12); } }
    if (LOG) fprintf(LOG, "counters: ours\n"); }
/* While Mario 64's Mario is the one that moves, Odyssey's, who goes along unseen, must not catch hold of things by himself: he hung on to the summit's edge,
 * and the other was put back to him again and again. Odyssey asks "judges" whether he does; those for a ledge, a pole and a ceiling say no then. */
static volatile LONG goes_along; static void (*judge_was)(uint64_t *);
static void judge(uint64_t *c) {
    if (goes_along) { uint64_t m = *(uint64_t *)(B + MARIO), j = c[0]; if (m && j && (j == *(uint64_t *)(m + 0x4d0) || j == *(uint64_t *)(m + 0x4d8) || j == *(uint64_t *)(m + 0x408) || j == *(uint64_t *)(m + 0x498))) { c[0] = 0; return; } }
    judge_was(c); }
static void hook_judge(void) {
    static const uint8_t head[15] = { 0x55, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x6C, 0x24, 0x20 }; uint8_t *f; DWORD o; if (!GetModuleHandleW(L"odyssey_game.dll")) return;
    if (!(f = compiled(0x4fb2b0)) || memcmp(f, head, 15)) { if (LOG) fprintf(LOG, "judges: another version\n"); return; }
    uint8_t *t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); if (!t) return; uint64_t back = (uint64_t)f + 15, to = (uint64_t)judge; memcpy(t, head, 15); memcpy(t + 15, "\xFF\x25\0\0\0\0", 6); memcpy(t + 21, &back, 8); judge_was = (void *)t;
    uint8_t j[15] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0; j[12] = j[13] = j[14] = 0x90; if (VirtualProtect(f, 15, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 15); VirtualProtect(f, 15, o, &o); FlushInstructionCache(H, f, 15); } }
/* "New Game": Odyssey empties the slot, makes it the one in play and, when it is a new one (+0x5f8), plays its opening, the wedding on the airship. A new slot gets our start
 * instead as it becomes the one in play (mario64-start.bin, made by builder/start.py), taken in by Odyssey's own reader of saves: he stands before the castle.
 * (The question for the opening itself, 4d2bd0, is so small that the port has it inside its callers: no use to answer there.) */
static uint8_t *start64; static void (*slot_was)(uint64_t *);
static void slot(uint64_t *c) {
    uint64_t holder = c[0], keep[31], f; slot_was(c); f = *(uint64_t *)(holder + 0x20); if (!f || !*(uint8_t *)(f + 0x5f8)) return;
    memcpy(keep, c, sizeof keep); c[0] = f; c[1] = (uint64_t)start64 + 16; ((void (*)(uint64_t *, uint64_t))(B + GUESTCALL))(c, 0x7000000000ull + 0x4c3bf0); int ok = c[0] & 1; memcpy(c, keep, sizeof keep);
    /* the title goes on to the opening whatever the slot says: that state of the game's sequence (12d0428) then does what "Resume"'s does (12d04b0) */
    uint64_t *demo = (uint64_t *)(0x7000000000ull + 0x12d0428), *play = (uint64_t *)(0x7000000000ull + 0x12d04b0); int two = rd((uint64_t)demo, keep, 8) && *demo == 0x7000000000ull + 0x12cfbc8 && *play == 0x7000000000ull + 0x12d0008; if (ok && two) *demo = *play;
    if (LOG) fprintf(LOG, "a new game: our start %s, opening %s\n", ok ? "taken in" : "NOT taken in", two ? "left out" : "as it was"); }
static void hook_opening(void) {
    static const uint8_t A[12] = { 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x6C, 0x24, 0x20 }; uint8_t *f, *t; DWORD o; wchar_t p[MAX_PATH]; if (!GetModuleHandleW(L"odyssey_game.dll")) return;
    wcscpy(p, opt_file); wcscpy(wcsrchr(p, L'\\') + 1, L"mario64-start.bin"); FILE *h = _wfopen(p, L"rb"); if (!h) { if (LOG) fprintf(LOG, "no mario64-start.bin\n"); return; }
    uint8_t *b = calloc(1, 1 << 16); size_t n = fread(b, 1, 1 << 16, h); fclose(h); if (n < 32 || memcmp(b + 16, "YB", 2) || *(uint32_t *)(b + 12) > (1 << 16) - 16) { free(b); return; } start64 = b;
    if (!(f = compiled(0x4da8a0)) || memcmp(f, A, 12) || !(t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) { if (LOG) fprintf(LOG, "opening: another version\n"); return; }
    uint64_t back = (uint64_t)f + 12, to = (uint64_t)slot; memcpy(t, A, 12); memcpy(t + 12, "\xFF\x25\0\0\0\0", 6); memcpy(t + 18, &back, 8); slot_was = (void *)t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
    if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); if (LOG) fprintf(LOG, "opening: ours\n"); } }
/* The title's and the pause menu's list without "2 players" and "Playing in VR" (title.py lines()): Odyssey shows six lines of its parts 0 to 6 in the order of two tables; ours are
 * Resume, New Game, Guide, Options and Continue, Guide, Save, Options. The port adds its Exit Game behind them. */
static void (*list_was)(uint64_t *); static const int LINES[12] = { 0, 1, 2, 6, 3, 5, 0, 1, 6, 3, 4, 5 };
static void line_text(uint64_t *c) {          /* (menu, line, text): the words are given to lines counted the old way */
    int i = (int)c[1]; uint64_t part = i >= 0 && i < 6 ? (*(uint64_t **)(c[0] + 0x28))[LINES[(*(uint8_t *)(c[0] + 0x58) ? 0 : 6) + i]] : 0; if (!part) return;
    c[0] = part + 8; c[1] = 0x7000000000ull + 0xe87074; c[3] = 0; ((void (*)(uint64_t *, uint64_t))(B + GUESTCALL))(c, 0x7000000000ull + 0x6314e0); }
static void list(uint64_t *c) {
    static const int T[12] = { 0, 2, 3, 5, 3, 5, 0, 3, 4, 5, 4, 5 }; static int ok; int *t = (int *)(0x7000000000ull + 0xec8270); DWORD o;
    if (!ok) { ok = -1; int h[12]; if (rd((uint64_t)t, h, 48) && !memcmp(h, LINES, 48) && VirtualProtect(t, 48, PAGE_READWRITE, &o)) { memcpy(t, T, 48); VirtualProtect(t, 48, o, &o); ok = 1; } if (LOG) fprintf(LOG, "menu: %s\n", ok > 0 ? "ours" : "another version"); }
    if (ok > 0 && (uint32_t)c[1] == 6) c[1] = 4; list_was(c); }
static void hook_list(void) {
    static const uint8_t A[12] = { 0x55, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x53 }; uint8_t *f, *t; DWORD o; if (!GetModuleHandleW(L"odyssey_game.dll")) return;
    if (!(f = compiled(0x1d6850)) || memcmp(f, A, 12) || !(t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) { if (LOG) fprintf(LOG, "menu: another version\n"); return; }
    uint64_t back = (uint64_t)f + 12, to = (uint64_t)list; memcpy(t, A, 12); memcpy(t + 12, "\xFF\x25\0\0\0\0", 6); memcpy(t + 18, &back, 8); list_was = (void *)t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
    if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); }
    static const uint8_t Q[9] = { 0x55, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48 }; f = compiled(0x1d6b70); to = (uint64_t)line_text; memcpy(j + 2, &to, 8); if (!f || memcmp(f, Q, 9)) { if (LOG) fprintf(LOG, "menu's words: another version\n"); return; }
    if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); } }
