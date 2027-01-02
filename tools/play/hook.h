/* hook.h: stands between the controller and Odyssey. The port fills one record per question about the pad (fill_state); ours runs after it,
 * notes what is pressed, and while Mario 64's own code moves Mario it hands Odyssey only the camera stick, PLUS, MINUS and the arrows.
 * Known by its first bytes: another version of the port is left alone (and Mario 64's moves are then not offered). */
static volatile struct { uint64_t b; int lx, ly, rx, ry; } PADNOW; static volatile LONG64 tapped, tapped_at; static volatile LONG64 blank_until, behind_until, turn_until; static volatile float turn_yaw, view_raw[6]; static volatile LONG want_out; static int hooked;      /* blank_until: a frame number */
static void (*pad_was)(uint64_t *);
/* Odyssey's Mario out of sight and back, by the game's own way of hiding a model, asked on the game's own thread (here) */
/* (only Odyssey's own: our parked pieces have shadow lists the game's function falls over) */
static struct { uint64_t actor, name; int hid; } BODY[64]; static volatile LONG nbodies, hide_want, bodies_busy, hide_off, show_now; static uint64_t body_of;
/* only while the level lives: Mario got a step since the last frame, or he is just now to be seen again for his star (show_now). While a level is taken down its memory still looks right and is not */
/* ... and is he still a Mario at all? His memory is given to others while the next level loads, and what they write there looks like a step too: his table and his state must lie in the game's program, the step be a small number */
static int living(uint64_t m) { uint64_t t, k, v; if (!m || IsBadReadPtr((void *)m, 0x98)) return 0; t = *(uint64_t *)m; k = *(uint64_t *)(m + 0x90); if (t < 0x7000000000ull || t >= 0x7008000000ull || !k || (k & 7) || IsBadReadPtr((void *)k, 0x1c)) return 0; v = *(uint64_t *)(k + 8); return v >= 0x7000000000ull && v < 0x7008000000ull && *(uint32_t *)(k + 24) < 10000000; }
static volatile int lives_ours, goes_on;          /* 1: this is one of our levels, 2: and it is played */
static int lives(void) { static uint32_t was; uint64_t m = *(uint64_t *)(B + MARIO), k; if (hide_off || !living(m) || IsBadReadPtr((void *)(m + 0x90), 8) || !(k = *(uint64_t *)(m + 0x90)) || IsBadReadPtr((void *)(k + 24), 4)) return 0; uint32_t s = *(uint32_t *)(k + 24); int on = s != was || show_now; was = s; return on; }
/* the metal cap on Odyssey's Mario: a second Mario in Odyssey's own metal outfit, made with him and hidden (metal_make, below) */
static volatile int metal_on; static struct { uint64_t him, of; volatile int n; struct { uint64_t actor, name; int hid; } a[48]; } METAL_;
static void metal_now(uint64_t *c, int on);
static volatile uint64_t dive_first, dive_last;          /* a painting has him: the pictures of its first and last moment. Once through, he is not seen in front of it any more */
static int dived(void) { uint64_t f = *(volatile uint64_t *)(B + FRAME); return dive_last && (int64_t)(f - dive_last) < 40 && (int64_t)(f - dive_first) > 8; }
static void hide_now(uint64_t *c, int on) {
    if (!on || bodies_busy || !nbodies || *(uint64_t *)(B + MARIO) != body_of) return; void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep);
    for (int i = 0; i < nbodies; i++) { uint64_t a = BODY[i].actor, fl; if (IsBadReadPtr((void *)a, 0x108) || *(uint64_t *)(a + 0x48) != BODY[i].name) continue; fl = *(uint64_t *)(a + 0x100); if (IsBadReadPtr((void *)fl, 8)) continue; int hidden = ((uint8_t *)fl)[5], want = hide_want || dived();
        if (metal_on && METAL_.n) want = 1;          /* (the metal one stands for him) */
        if (want && !hidden) { c[0] = a; call(c, 0x7000000000ull + HIDEMODEL); BODY[i].hid = 1; if (LOG && !i) fprintf(LOG, "%llu Odyssey's Mario hidden\n", (unsigned long long)*(volatile uint64_t *)(B + FRAME)); } else if (!want && hidden && BODY[i].hid) { c[0] = a; call(c, 0x7000000000ull + SHOWMODEL); BODY[i].hid = 0; if (LOG && !i) fprintf(LOG, "%llu Odyssey's Mario shown\n", (unsigned long long)*(volatile uint64_t *)(B + FRAME)); } }
    memcpy(c, keep, sizeof keep); }
/* With Odyssey's moves he has eight too, counted here: Mario 64's creatures take what they take there (hit8, set by the director), coins give one back, Odyssey's own dangers take three.
 * A hit is Odyssey's own: the mark an enemy of its leaves on him, and the game does the rest (the reaction, the flashing). Its three are kept full until the last of ours is gone. */
static volatile LONG eight = 8, hit8, heal8, gas8, bounce, dead8, borne8;          /* (borne8: Mario 64 moves him just now, on a shell or in the air, and counts his harm itself: Odyssey's lava under the shell burnt him all the same) */          /* (dead8: none left; the director takes the life) */
 static volatile uint64_t hp_at;
static void eight_now(void) {
    static uint64_t who; static int real_was, mine, give, calm = 99; if (calm < 99) calm++; uint64_t m = *(uint64_t *)(B + MARIO), h = hp_at, tr, kp; if (opt(O_MOVES) == 0) { hit8 = heal8 = gas8 = 0; eight = 8; who = 0;
        /* Mario 64's health alone counts. Odyssey's Mario is carried along and its lava burns him too: his three are kept full, or the third burn began the level anew with health left */
        if (h && m && !IsBadReadPtr((void *)(m + 0x198), 8) && !IsBadReadPtr((void *)h, 0x14)) { int *own = (int *)(h + 12), all = ((uint8_t *)h)[8] ? 6 : 3; if (*own > 0 && *own < all) { if (LOG) fprintf(LOG, "Odyssey's own health %d: full again\n", *own); *own = all; } }
        return; }
    /* a stomp's push: his speed is behind his place; Odyssey pulls 1.5 a frame and Mario 64 4 a tick, so .61 of it goes as high */
    LONG up_ = InterlockedExchange(&bounce, 0); if (up_ && m && !IsBadReadPtr((void *)(m + 0x50), 8)) { uint64_t pose = *(uint64_t *)(m + 0x50); if (pose && !IsBadReadPtr((void *)pose, 0x48)) *(float *)(pose + 0x40) = up_ * .61f; }
    if (!h || !m || IsBadReadPtr((void *)(m + 0x198), 8) || IsBadReadPtr((void *)h, 0x14) || !(tr = *(uint64_t *)(m + 0x140)) || !(kp = *(uint64_t *)(m + 0x198)) || IsBadReadPtr((void *)tr, 4) || IsBadReadPtr((void *)kp, 0x18)) return;
    int *real = (int *)(h + 12), full = ((uint8_t *)h)[8] ? 6 : 3; if (who != m || (!real_was && *real)) { if (who != m && *real >= full && eight <= 0) eight = 8; if (!real_was) eight = 8; who = m; real_was = *real; mine = give = 0; }
    if (*real < real_was) { if (mine) mine = 0; else if (!borne8 && calm > 30) { eight -= 3 * (real_was - *real); calm = 0; } give = 0;          /* (once: the lava took three twice within a tenth of a second, where a platform dips under it) */ if (LOG && !borne8) fprintf(LOG, "hurt: Odyssey's %d -> %d, ours %ld\n", real_was, *real, eight); } else if (*real > real_was) eight += 3 * (*real - real_was);
    LONG up = InterlockedExchange(&heal8, 0), d = InterlockedExchange(&hit8, 0); if (up && eight > 0) { if (LOG && eight < 8) fprintf(LOG, "healed: %ld -> %ld\n", eight, eight + up > 8 ? 8 : eight + up); eight += up; } if (d && *(int *)(kp + 0x14) <= 0 && eight > 0 && !give) { eight -= d; give = 6; mine = 1; } if (eight > 8) eight = 8;
    { LONG g = InterlockedExchange(&gas8, 0); if (g && eight > 0) { eight -= g; if (LOG) fprintf(LOG, "gas or cold: %ld left\n", eight); } }          /* (no blow: he does not flinch, only the last one ends it) */
    if (*real > 0) { *real = full; if (eight <= 0 && !dead8) { dead8 = 1; if (LOG) fprintf(LOG, "no health left\n"); }          /* (not Odyssey's own death: that began the level anew, with all his lives) */ }
    if (give) { *(uint32_t *)tr |= 1 << 2; if (!--give) mine = 0; } real_was = *real; }
/* What Mario 64's people and signs say: a box of our own in the layout of the lives counter (title.py, talk()), as that one is always there. Set on the game's own thread. */
static volatile uint64_t talk_in, hud_in; static unsigned short talk_text[2][512]; static volatile LONG talk_ver, talk_open;
static void talk_now(uint64_t *c) {
    static uint64_t in, of; static LONG ver; static uint64_t box; uint64_t m = *(uint64_t *)(B + MARIO), l = talk_in; if (!l) return; if (l != in) { in = l; of = m; ver = -1; box = 0; } if (m != of) { talk_in = in = 0; return; }
    LONG v = talk_ver; if (v == ver) return; void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep); static const char box_[] = "Talk", text_[] = "TxtTalk"; unsigned short *t = talk_text[v & 1]; int n = 0; while (t[n]) n++;
    if (!box) { c[0] = l + 8; call(c, *(uint64_t *)(*(uint64_t *)(l + 8) + 8)); uint64_t root = *(uint64_t *)(*(uint64_t *)(c[0] + 0x10) + 0x18); c[0] = root; c[1] = (uint64_t)box_; c[2] = 1; call(c, *(uint64_t *)(*(uint64_t *)root + 0x60)); box = c[0]; if (LOG) fprintf(LOG, "talk: box %llx flags %x\n", (unsigned long long)box, box ? *(uint8_t *)(box + 0x58) : 0); }
    if (box) { if (n) { c[0] = l + 8; c[1] = (uint64_t)text_; c[2] = (uint64_t)t; c[3] = 0; c[4] = n; call(c, 0x7000000000ull + 0x631390); } uint8_t *f = (uint8_t *)(box + 0x58); *f = (n && talk_open ? *f | 1 : *f & ~1) | 0x10;
        if (n) { static const char pic_[] = "PicTalk"; int lines = 1; for (int i = 0; i < n; i++) lines += t[i] == '\n'; float h = 46.f * lines + 44; c[0] = box; c[1] = (uint64_t)pic_; c[2] = 1; call(c, *(uint64_t *)(*(uint64_t *)box + 0x60)); if (c[0]) { ((float *)(c[0] + 0x50))[0] = 620; ((float *)(c[0] + 0x50))[1] = h; *(uint8_t *)(c[0] + 0x58) |= 0x10; } ((float *)(box + 0x30))[1] = -340 + h / 2; } }          /* (as high as what is said, standing on the same line: six lines were higher than the box) */
    ver = v; memcpy(c, keep, sizeof keep); }
/* Mario 64's star select, a page in the same layout (title.py, select()): the director says what is on it, here it is put there, on the game's own thread */
typedef struct { int on, n, at, frame; float turn, size[6]; int got, spin; unsigned short text[3][64]; } Page;          /* n stars to be seen, at: the chosen one, turn: its picture 0 to 31; got: a bit for each star he has; the star's name, the course's, its number */
static Page page_[4]; static volatile LONG page_ver;
static uint64_t pane_of(uint64_t *c, void (*call)(uint64_t *, uint64_t), uint64_t root, const char *n) { static char name[32]; snprintf(name, sizeof name, "%s", n); c[0] = root; c[1] = (uint64_t)name; c[2] = 1; call(c, *(uint64_t *)(*(uint64_t *)root + 0x60)); return c[0]; }
static void pane_put(uint64_t p, int on, float x, float y, float sx, float sy) { if (!p) return; float *t = (float *)(p + 0x30), *s = (float *)(p + 0x48); uint8_t *f = (uint8_t *)(p + 0x58); if (on) { t[0] = x; t[1] = y; s[0] = sx; s[1] = sy; } *f = (on ? *f | 1 : *f & ~1) | 0x10; }
/* the level's other displays (health, coins, moons, map, the buttons' names) go while the page is there: all layouts the scene's holder and the health's keep, known by the function all of Odyssey's layouts share */
static uint64_t hud_root[48]; static int hud_n;
static uint64_t hud_one(uint64_t *c, void (*call)(uint64_t *, uint64_t), uint64_t p, uint64_t same, uint64_t l) {          /* a layout there? its place */
    uint64_t t; if (p == l || p < 0x7000000000ull || p & 7 || hud_n >= 48 || IsBadReadPtr((void *)p, 0x40)) return 0; t = *(uint64_t *)(p + 8); if (t < 0x7000000000ull || t >= 0x7008000000ull || t & 7 || IsBadReadPtr((void *)t, 16) || *(uint64_t *)(t + 8) != same) return 0;
    c[0] = p + 8; call(c, same); if (!c[0] || IsBadReadPtr((void *)c[0], 0x18)) return 0; uint64_t k = *(uint64_t *)(c[0] + 0x10); if (!k || IsBadReadPtr((void *)k, 0x20)) return 0; uint64_t r = *(uint64_t *)(k + 0x18); if (!r || IsBadReadPtr((void *)r, 0x60)) return 0;
    for (int i = 0; i < hud_n; i++) if (hud_root[i] == r) return 0; hud_root[hud_n++] = r; return p; }
static void hud_find(uint64_t *c, void (*call)(uint64_t *, uint64_t), uint64_t l) {
    uint64_t same = *(uint64_t *)(*(uint64_t *)(l + 8) + 8), from[2] = { hud_in, *(uint64_t *)(hud_in + 0x20) }; hud_n = 0;
    for (int w = 0; w < 2; w++) for (int o = 0x10; from[w] && o < 0xA0; o += 8) { if (IsBadReadPtr((void *)(from[w] + o), 8)) break; uint64_t p = hud_one(c, call, *(uint64_t *)(from[w] + o), same, l);
        for (int q = 0x10; p && q < 0x200; q += 8) { if (IsBadReadPtr((void *)(p + q), 8)) break; hud_one(c, call, *(uint64_t *)(p + q), same, l); } }          /* (the compass is made of several) */
    if (LOG) fprintf(LOG, "page: %d displays beside it\n", hud_n); }
static void page_now(uint64_t *c) {
    static uint64_t in, of, box, g[6], b[6], num[6], rg[17], rb[9], hu[17]; static LONG ver; static unsigned short was[3][64]; uint64_t m = *(uint64_t *)(B + MARIO), l = talk_in; if (!l) return; if (l != in || of != m) { in = l; of = m; box = 0; ver = -1; memset(was, 0, sizeof was); }
    LONG v = page_ver; if (v == ver) return; Page p = page_[v & 3]; if (!p.on && !box) { ver = v; return; } void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep);
    #define SAY_(name, t, len) { static char n_[32]; snprintf(n_, sizeof n_, "%s", name); static unsigned short t_[64]; memcpy(t_, t, sizeof t_); c[0] = l + 8; c[1] = (uint64_t)n_; c[2] = (uint64_t)t_; c[3] = 0; c[4] = len; call(c, 0x7000000000ull + 0x631390); }
    if (!box) { c[0] = l + 8; call(c, *(uint64_t *)(*(uint64_t *)(l + 8) + 8)); uint64_t root = *(uint64_t *)(*(uint64_t *)(c[0] + 0x10) + 0x18); char n[32]; box = pane_of(c, call, root, "Select"); hud_find(c, call, l);
        for (int i = 0; box && i < 6; i++) { snprintf(n, 32, "PicSelG%d", i); g[i] = pane_of(c, call, root, n); snprintf(n, 32, "PicSelB%d", i); b[i] = pane_of(c, call, root, n); snprintf(n, 32, "TxtSelN%d", i); num[i] = pane_of(c, call, root, n); unsigned short d[64] = { '1' + i }; SAY_(n, d, 1) }
        for (int i = 0; box && i < 17; i++) { snprintf(n, 32, "PicSelRG%d", i); rg[i] = pane_of(c, call, root, n); snprintf(n, 32, "PicSelH%d", i); hu[i] = pane_of(c, call, root, n); if (i < 9) { snprintf(n, 32, "PicSelRB%d", i); rb[i] = pane_of(c, call, root, n); } }
        if (LOG) { float *t = box ? (float *)(rg[0] + 0x30) : 0; fprintf(LOG, "page: %llx", (unsigned long long)box); if (t) fprintf(LOG, " a picture at %.1f %.1f, scale %.2f %.2f, size %.0f %.0f flags %x", t[0], t[1], t[6], t[7], t[8], t[9], *(uint8_t *)(rg[0] + 0x58)); fputc('\n', LOG); } }
    if (box) { static const char *const T[] = { "TxtSelAct", "TxtSelCourse", "TxtSelNo" }; if (p.on) for (int i = 0; i < 3; i++) if (memcmp(was[i], p.text[i], sizeof was[i])) { memcpy(was[i], p.text[i], sizeof was[i]); int n = 0; while (n < 63 && was[i][n]) n++; SAY_(T[i], was[i], n) }
        for (int i = 0; i < 6; i++) { int here = p.on && i < p.n; float x = (i - (p.n - 1) / 2.f) * 102, k = p.size[i]; pane_put(g[i], here && i != p.at && p.got >> i & 1, x, 178, k, k); pane_put(b[i], here && i != p.at && !(p.got >> i & 1), x, 178, k, k); pane_put(num[i], here, x, 262, 1, 1); }
        int gold = p.got >> p.at & 1, t = (int)p.turn & 31, mir = 0, k; if (gold) k = t <= 16 ? t : (mir = 1, 32 - t); else { t &= 15; k = t <= 8 ? t : (mir = 1, 16 - t); } float x = (p.at - (p.n - 1) / 2.f) * 102, s = p.size[p.at];          /* (half a turn, or a quarter, and the same mirrored) */
        for (int i = 0; i < 17; i++) pane_put(rg[i], p.on && gold && i == k, x, 178, mir ? -s : s, s); for (int i = 0; i < 9; i++) pane_put(rb[i], p.on && !gold && i == k, x, 178, mir ? -s : s, s);
        { int t7 = p.spin & 31, m7 = t7 > 16, k7 = m7 ? 32 - t7 : t7; for (int i = 0; i < 17; i++) pane_put(hu[i], p.on && p.got & 64 && i == k7, 248, 28, m7 ? -.8f : .8f, .8f); }          /* (where the original has it, turning on and on) */
        pane_put(box, p.on, 0, 0, 1, 1); for (int i = 0; i < hud_n; i++) { uint8_t *f = (uint8_t *)(hud_root[i] + 0x58); *f = p.on ? *f & ~1 : *f | 1; } }
    ver = v; memcpy(c, keep, sizeof keep); }
/* The cross in the cannon (title.py, aim()), as long as Mario 64 looks out of it */
static volatile LONG aim_on;
static void aim_now(uint64_t *c) {
    static uint64_t in, of, box; static int was; uint64_t m = *(uint64_t *)(B + MARIO), l = talk_in; int on = aim_on; if (!l) return; if (l != in || of != m) { in = l; of = m; box = 0; was = 0; } if (on == was) return;
    if (!box) { void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep); c[0] = l + 8; call(c, *(uint64_t *)(*(uint64_t *)(l + 8) + 8)); box = pane_of(c, call, *(uint64_t *)(*(uint64_t *)(c[0] + 0x10) + 0x18), "Aim"); memcpy(c, keep, sizeof keep); if (LOG) fprintf(LOG, "the cannon's cross: %llx\n", (unsigned long long)box); }
    was = on; pane_put(box, on, 0, 0, 1, 1); }
/* The settings page (title.py, settings()): the director says what is on it (setting()), here it is put there. Minus opens it, in place of Odyssey's map, which knows nothing of these levels */
#define SET_ROWS 10          /* (as in title.py; so few that the letters can be read on a handheld's screen) */
#define ROW_Y(i) (248 - 52 * (i))
typedef struct { int on, n, at, arrows, big; char l[SET_ROWS][64], r[SET_ROWS][64], title[64], help[64]; } Board;
static Board board[4]; static volatile LONG board_ver, want_set;
static void set_now(uint64_t *c) {
    static uint64_t in, of, box, bar, arrow[2], rule, says; static LONG ver; static Board was; uint64_t m = *(uint64_t *)(B + MARIO), l = talk_in; if (!l) return; if (l != in || of != m) { in = l; of = m; box = 0; ver = 0; memset(&was, 0, sizeof was); }
    LONG v = board_ver; if (v == ver) return; const Board *p = &board[v & 3]; if (!p->on && !box) { ver = v; return; } void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep);
    if (!box) { c[0] = l + 8; call(c, *(uint64_t *)(*(uint64_t *)(l + 8) + 8)); uint64_t root = *(uint64_t *)(*(uint64_t *)(c[0] + 0x10) + 0x18); box = pane_of(c, call, root, "Set"); bar = pane_of(c, call, root, "PicSetBar"); arrow[0] = pane_of(c, call, root, "PicSetLess"); arrow[1] = pane_of(c, call, root, "PicSetMore"); rule = pane_of(c, call, root, "PicWhite"); says = pane_of(c, call, root, "Talk"); if (LOG) fprintf(LOG, "settings: %llx\n", (unsigned long long)box); }
    if (box && p->on) { hud_find(c, call, l); char n[32]; unsigned short w[64]; c[0] = l + 8; call(c, *(uint64_t *)(*(uint64_t *)(l + 8) + 8)); uint64_t root_ = *(uint64_t *)(*(uint64_t *)(c[0] + 0x10) + 0x18);
        for (int i = 0; i < 2 * SET_ROWS + 2; i++) { const char *s = i < 2 * SET_ROWS ? (i & 1 ? p->r : p->l)[i / 2] : i & 1 ? p->help : p->title; char *o = i < 2 * SET_ROWS ? (i & 1 ? was.r : was.l)[i / 2] : i & 1 ? was.help : was.title; if (was.on && !strcmp(s, o)) continue; strcpy(o, s);
            if (i < 2 * SET_ROWS) snprintf(n, 32, "TxtSet%c%d", i & 1 ? 'R' : 'L', i / 2); else strcpy(n, i & 1 ? "TxtSetHelp" : "TxtSetTitle"); int k = 0; memset(w, 0, sizeof w); for (; s[k] && k < 63; k++) w[k] = (unsigned char)s[k]; SAY_(n, w, k) }
        { uint64_t back = pane_of(c, call, root_, "PicSetBack"), head = pane_of(c, call, root_, "TxtSetTitle"); pane_put(back, 1, 0, p->big == 2 ? 186 : 0, p->big == 2 ? 1 : p->big ? 2.2f : 1, p->big == 2 ? .5f : p->big ? 1.9f : 1); if (back) *(uint8_t *)(back + 0x59) = p->big == 1 ? 255 : p->big ? 205 : 235; pane_put(head, 1, 0, p->big == 1 ? 20 : 312, p->big == 1 ? 2.6f : 1, p->big == 1 ? 2.6f : 1); }          /* (big: one line over the whole picture) */
        was.on = 1; pane_put(bar, !p->big && p->at >= 0, 0, ROW_Y(p->at), 1, 1); for (int i = 0; i < 2; i++) pane_put(arrow[i], p->arrows, i ? 570 : 5, ROW_Y(p->at), i ? 1.3f : -1.3f, 1.3f); }
    if (box) { pane_put(box, p->on, 0, 0, 1, 1); if (rule) { uint8_t *f = (uint8_t *)(rule + 0x58); *f = p->on ? *f & ~1 : *f | 1; } if (says) { uint8_t *f = (uint8_t *)(says + 0x58); *f = !p->on && talk_open ? *f | 1 : *f & ~1; } for (int i = 0; i < hud_n; i++) { uint8_t *f = (uint8_t *)(hud_root[i] + 0x58); *f = p->on ? *f & ~1 : *f | 1; } }
    ver = v; memcpy(c, keep, sizeof keep); }
/* Mario 64's own dance for a star: his picture has no words on it. All of the scene's displays go, Odyssey's "you got" among them, and are back if he stays in the level */
static volatile LONG dance_on;
static volatile uint64_t dance_says[14]; static volatile LONG ndance;          /* (the layers named MoonGet: water.h finds them) */
static void dance_text(uint64_t *c) {
    static int was; static uint64_t of; static uint64_t root[14]; static uint8_t shown_[14]; uint64_t m = *(uint64_t *)(B + MARIO), l = talk_in; int on = dance_on; if (of != m) was = 0; if (!l || !on && !was) return; of = m;
    if (on && !was) { void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31], same = *(uint64_t *)(*(uint64_t *)(l + 8) + 8); memcpy(keep, c, sizeof keep); int k = 0;
        for (int i = 0; i < 14; i++) root[i] = 0; for (int i = 0; i < ndance && i < 14; i++) { hud_n = 0; if (hud_one(c, call, dance_says[i], same, l)) { shown_[k] = *(uint8_t *)(hud_root[0] + 0x58) & 1; root[k++] = hud_root[0]; } } hud_n = 0; memcpy(c, keep, sizeof keep); if (LOG) fprintf(LOG, "the star's words: %d of %ld layers\n", k, ndance); }
    for (int i = 0; i < 14; i++) if (root[i]) { uint8_t *f = (uint8_t *)(root[i] + 0x58); *f = on ? *f & ~1 : *f | shown_[i]; } was = on; }
static volatile int fade_a;          /* how covered, 0 to 255; 256 more: with white */
static void fade_now(uint64_t *c) {          /* the settings page's dark ground over the whole picture, nothing written on it */
    static uint64_t in, of, box, back, bar, less, more, words[2 * SET_ROWS + 2]; static int was; uint64_t m = *(uint64_t *)(B + MARIO), l = talk_in; int a = fade_a & 255, white = fade_a > 255; if (!l || !a && !was) return; if (board[board_ver & 3].on) return;
    if (l != in || of != m) { in = l; of = m; void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep); c[0] = l + 8; call(c, *(uint64_t *)(*(uint64_t *)(l + 8) + 8)); uint64_t root = *(uint64_t *)(*(uint64_t *)(c[0] + 0x10) + 0x18); box = pane_of(c, call, root, "Set"); back = pane_of(c, call, root, "PicSetBack"); bar = pane_of(c, call, root, "PicSetBar"); less = pane_of(c, call, root, "PicSetLess"); more = pane_of(c, call, root, "PicSetMore"); for (int i = 0; i < 2 * SET_ROWS + 2; i++) { static char n_[16]; if (i < 2 * SET_ROWS) snprintf(n_, sizeof n_, "TxtSet%c%d", i & 1 ? 'R' : 'L', i / 2); else strcpy(n_, i & 1 ? "TxtSetHelp" : "TxtSetTitle"); words[i] = pane_of(c, call, root, n_); } memcpy(c, keep, sizeof keep); if (LOG) fprintf(LOG, "fade: %llx %llx\n", (unsigned long long)box, (unsigned long long)back); }
    if (box && back) { pane_put(box, a > 0, 0, 0, 1, 1); pane_put(back, !white, 0, 0, 2.2f, 1.9f); *(uint8_t *)(back + 0x59) = a; pane_put(bar, white, 0, 0, 2.3f, 36); if (bar) *(uint8_t *)(bar + 0x59) = white ? a : 60; pane_put(less, 0, 0, 0, 1, 1); pane_put(more, 0, 0, 0, 1, 1); for (int i = 0; i < 2 * SET_ROWS + 2; i++) if (words[i]) { uint8_t *f = (uint8_t *)(words[i] + 0x58); *f = a ? *f & ~1 : *f | 1; } if (!a) *(uint8_t *)(back + 0x59) = 235; }          /* (its lines come back for the settings page) */ was = a > 0; }
static int ending64;          /* Mario 64's end: its own tunes, in step with what is seen, and no counters on the screen */
static void end_now(uint64_t *c) {
    static uint64_t in, of, mine[5]; static int was; uint64_t m = *(uint64_t *)(B + MARIO), l = talk_in; if (!l || !ending64 && !was) return; void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL);
    if (l != in || of != m) { in = l; of = m; uint64_t keep[31]; memcpy(keep, c, sizeof keep); hud_find(c, call, l); static const char *const N[5] = { "Capture00", "Capture01", "Capture02", "Capture03", "All" };
        c[0] = l + 8; call(c, *(uint64_t *)(*(uint64_t *)(l + 8) + 8)); uint64_t root = *(uint64_t *)(*(uint64_t *)(c[0] + 0x10) + 0x18); for (int i = 0; i < 5; i++) mine[i] = pane_of(c, call, root, N[i]); memcpy(c, keep, sizeof keep); }
    for (int i = 0; i < 5; i++) if (mine[i]) { uint8_t *f = (uint8_t *)(mine[i] + 0x58); *f = ending64 ? *f & ~1 : *f | 1; }          /* (the lives: their layout stays, it is also the one that shows what is said) */
    for (int i = 0; i < hud_n; i++) { uint8_t *f = (uint8_t *)(hud_root[i] + 0x58); *f = ending64 ? *f & ~1 : *f | 1; } was = ending64; }
static void minus(uint64_t *b, int here) {          /* pressed and let go by itself: the settings; with another button it means something else */
    static int down, alone; int is = *b >> 11 & 1; if (is && !down) alone = here; if (is && *b & 0x7FF) alone = 0; if (!is && down && alone) want_set = 1; down = is; if (lives_ours) *b &= ~0x800ull; }          /* (nor just after arriving: the wrong map came up) */
/* Odyssey's animations: one function starts them all (animator, a string {table, letters}). While Mario 64's code swims and the player wants Odyssey's animation (swim_as),
 * only ours are started, on the game's own thread; what Odyssey's Mario, going along, would start by himself is left out. */
#define STARTANIM 0x3ccf50
static const char *volatile swim_as; static volatile LONG swim_ver; static void (*anim_was)(uint64_t *); static uint64_t animator, anim_of, anim_table; static int anim_mine; static char anim_is[40], anim_left[40]; static volatile LONG anim_n;          /* (what Odyssey itself started last, and how many it has) */
static void anim_ours(uint64_t *c) {
    uint64_t m = *(uint64_t *)(B + MARIO); if (!anim_mine && c[1] && !IsBadReadPtr((void *)c[1], 16)) { animator = c[0]; anim_of = m; anim_table = *(uint64_t *)c[1]; if (!swim_as) { const char *n = *(const char **)(c[1] + 8); if (n && !IsBadReadPtr(n, 24)) { snprintf(anim_is, sizeof anim_is, "%s", n); InterlockedIncrement(&anim_n); } } }
    if (LOG && getenv("SM64_ANIMS") && !IsBadReadPtr((void *)c[1], 16)) fprintf(LOG, "%llu anim %s%s from %x\n", (unsigned long long)*(uint64_t *)(B + FRAME), *(const char **)(c[1] + 8), anim_mine ? " (ours)" : swim_as ? " (left out)" : "", (uint32_t)(c[30] - 0x7000000000ull)), fflush(LOG);
    if (!anim_mine) { anim_left[0] = 0; if (swim_as) { const char *n = c[1] && !IsBadReadPtr((void *)c[1], 16) ? *(const char **)(c[1] + 8) : 0; if (n && !IsBadReadPtr(n, 24)) snprintf(anim_left, sizeof anim_left, "%s", n); return; } } anim_was(c); }          /* (the one left out last is what he does when Mario 64 lets go of him) */
/* over the legs another clip for arms and chest (he walks and carries), and how fast a clip goes (walking, crawling, climbing by his speed) */
#define UPPERANIM 0x3cdbc0
#define UPPEREND 0x3cdf70
#define ANIMRATE 0x3cd170
static const char *volatile top_as; static volatile float anim_rate;          /* (0: leave it) */
static void anim_more(uint64_t *c) {
    static const char *top; static uint64_t of; static int paced; uint64_t m = *(uint64_t *)(B + MARIO); if (of != m) of = m, top = 0, paced = 0; if (!animator || anim_of != m) return; const char *t = swim_as ? top_as : 0; float r = swim_as ? anim_rate : 0; if (t == top && !(r > 0) && !paced) return;
    void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); static uint64_t keep[31], vec[64], str[2]; memcpy(keep, c, sizeof keep); memcpy(vec, c + 64, sizeof vec);
    if (t != top) { top = t; str[0] = anim_table; str[1] = (uint64_t)t; c[0] = animator; c[1] = (uint64_t)str; call(c, 0x7000000000ull + (t ? UPPERANIM : UPPEREND)); }
    if (r > 0 || paced) { paced = r > 0; float v[4] = { r > 0 ? r : 1 }; memcpy(c + 64, v, 16); c[0] = animator; call(c, 0x7000000000ull + ANIMRATE); }
    memcpy(c, keep, sizeof keep); memcpy(c + 64, vec, sizeof vec); }
/* a star was taken and the player stays (options.h, stay): the way out that Odyssey takes leads to where this level began */
#define CHANGESTAGE 0x4db060          /* (every way to another level comes through here: zones, pipes, paintings, doors) */
static volatile LONG changes, made_from, *made_now;          /* made_from: what was made before the last change of level belongs to the old one */ static volatile int stay_go, here_go;          /* 1 the level from its start, 2 straight on: no other level at all */ static char stay_stage[64]; static void (*change_was)(uint64_t *);
/* Odyssey's own paintings (world.py, canvas): PictureStageChange::receiveMsg says whether one takes hold of him. Not with Mario 64's moves (Odyssey's Mario only goes along then), nor if the player wants it Mario 64's way */
#define PICTUREMSG 0x2a5c90
#define MENU_DECIDE 0x120dcc0
static volatile int dives; static void (*picture_was)(uint64_t *);
static uint64_t picdbg[8]; static int npicdbg; static void (*picmake_was)(uint64_t *);
static void (*warpin_was)(uint64_t *);
static void warpin(uint64_t *c) { uint64_t f = *(volatile uint64_t *)(B + FRAME); if (!dive_last || f - dive_last > 40) dive_first = f; dive_last = f; warpin_was(c); }
static void picmake(uint64_t *c) { uint64_t me = c[0]; picmake_was(c); if (npicdbg < 8) picdbg[npicdbg++] = me; if (LOG) fprintf(LOG, "painting made %llx\n", (unsigned long long)me), fflush(LOG); }
static void picture_ours(uint64_t *c) { if (dives || !lives_ours) { uint64_t m = c[1], me = c[0], s = c[3]; static uint64_t seen[24]; picture_was(c); if (LOG && getenv("SM64_MSGS")) { uint64_t v = *(uint64_t *)m ^ (c[0] & 1); int i = 0; while (i < 24 && seen[i] && seen[i] != v) i++; if (i < 24 && !seen[i]) { seen[i] = v; char *n = *(char **)s; fprintf(LOG, "painting %llx: message %llx from sensor %.20s -> %d\n", (unsigned long long)me, (unsigned long long)*(uint64_t *)m, IsBadReadPtr(n, 20) ? "?" : n, (int)(c[0] & 1)); fflush(LOG); } } return; } c[0] = 0; }
/* Is he in a zone that leads elsewhere? Not in the one behind a painting while Odyssey's dive takes him there */
#define INZONE 0x4f11b0
static float (*pictures)[4]; static volatile int npictures; static void (*zone_was)(uint64_t *);
static void zone_ours(uint64_t *c) {
    uint64_t a = c[0]; zone_was(c); if (!(c[0] & 1) || !dives || !npictures) return; uint64_t p = a && !IsBadReadPtr((void *)a, 0x60) ? *(uint64_t *)(a + 0x50) : 0; if (!p || IsBadReadPtr((void *)p, 0x20)) return;
    float *v = (float *)(p + 8); for (int i = 0; i < npictures; i++) { float *q = pictures[i], x = v[0] - q[0], y = v[1] - q[1], z = v[2] - q[2], r = q[3] + 260; if (x * x + z * z < r * r && y > -r - 200 && y < r + 200) { c[0] = 0; return; } } }
static void change_ours(uint64_t *c) {
    uint64_t i = c[1]; if (i && !IsBadReadPtr((void *)i, 0x278)) { char *id = *(char **)(i + 8), *st = *(char **)(i + 0xA0); if (!IsBadReadPtr(id, 0x80) && !IsBadReadPtr(st, 0x80)) { if (LOG) fprintf(LOG, "to %.60s %.30s%s\n", st, id, stay_go ? ": no, here again" : ""), fflush(LOG); if (stay_go && *stay_stage) snprintf(st, 0x80, "%s", stay_stage), snprintf(id, 0x80, "n10"); } }
    if (stay_go == 2) { here_go = 1; return; } if (made_now) made_from = *made_now; InterlockedIncrement(&changes);
    { char *w = i && !IsBadReadPtr((void *)i, 0x278) ? *(char **)(i + 0x1E0) : 0; if (w && !IsBadReadPtr(w, 10) && !strcmp(w, "FadeWhite")) { uint64_t f = *(volatile uint64_t *)(B + FRAME); { void (*pl)(int) = (void *)GetProcAddress(GetModuleHandleW(L"sm64core.dll"), "core_play"); if (pl) pl(3); if (LOG) fprintf(LOG, "%llu into the white\n", (unsigned long long)f); } dive_first = f - 9; dive_last = f + 60; } }          /* (Mario 64's own way into a painting: he is gone at once, and the chime) */
    change_was(c); }
static void anim_now(uint64_t *c) {
    static LONG ver; const char *n = swim_as; LONG v = swim_ver; if (v == ver) return; static char back[40]; if (!n && anim_left[0]) { strcpy(back, anim_left); anim_left[0] = 0; n = back; } if (!n) { ver = v; return; } if (!animator || anim_of != *(uint64_t *)(B + MARIO)) return; ver = v;
    void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep); static uint64_t str[2]; str[0] = anim_table; str[1] = (uint64_t)n; c[0] = animator; c[1] = (uint64_t)str; anim_mine = 1; call(c, 0x7000000000ull + STARTANIM); anim_mine = 0; memcpy(c, keep, sizeof keep); }
/* While Odyssey holds everything still (a star), one thing of ours may go on: its place is taken over by Odyssey's own step for it (al::LiveActor::calcAnim), on the game's thread */
#define CALCANIM 0x67f700
static volatile uint64_t still_go, still_all[1024]; static volatile LONG still_n, still_for;          /* still_all: these too, for still_for more pictures (Mario's parts, put away as the star is taken: Odyssey may have stopped them a moment before) */
static void still_one(uint64_t *c, uint64_t a) {
    uint64_t t; if (!a || IsBadReadPtr((void *)a, 0x108) || (t = *(uint64_t *)a) < 0x7000000000ull || t >= 0x7008000000ull || *(uint64_t *)(t + 64) != 0x7000000000ull + CALCANIM) return;
    void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep); c[0] = a; call(c, 0x7000000000ull + CALCANIM); memcpy(c, keep, sizeof keep); }
static void still_now(uint64_t *c) {
    still_one(c, InterlockedExchange64((volatile LONG64 *)&still_go, 0)); if (still_for > 0) { InterlockedDecrement(&still_for); for (int i = 0; i < still_n; i++) still_one(c, still_all[i]); } }
/* our parts more or less see-through, by Odyssey's own way (its Mario before the camera): the director queues, the game's thread tells them */
static struct { uint64_t actor, name; float a; } FAINT[1024]; static volatile LONG faint_in, faint_out;
static volatile int body_solid = 255; static void (*solid_was)(uint64_t *);          /* (Odyssey tells its own Mario in every picture how solid he is, before the camera: never more than the vanish cap lets him) */
/* Odyssey sets its Mario upright in every picture. Where Mario 64's leans (in flight, in water), his turn is written on the game's own thread, after that and before he is drawn: from ours it was chance who came last, and he jumped between the two */
static struct { volatile LONG ver; volatile uint64_t mario, until; float q[4], s[3], up; } LEAN;          /* up: how much higher he is drawn than he is: Odyssey's pose at a ceiling has its place in his hands, Mario 64's under his feet */ static int flat_n;          /* s: his size (flat, when something has come down on him) */
static void lean_now(uint64_t actor) {          /* (the drawn body and its outline have a turn of their own of the same kind as his; what hangs on them, hair and hat, follows by itself) */
    LONG v = LEAN.ver; uint64_t me = LEAN.mario, pose = r64(actor + 0x50); float q[4], s[3]; if (flat_n && (!me || r64(B + FRAME) > LEAN.until) && r64(pose) == 0x7000000000ull + BODYPOSE) { static const float whole[3] = { 1, 1, 1 }; wr(pose + 0x30, whole, 12); flat_n--; } if (!me || v & 1 || r64(B + FRAME) > LEAN.until || r64(B + MARIO) != me || r64(pose) != 0x7000000000ull + BODYPOSE) return; memcpy(q, LEAN.q, 16); memcpy(s, LEAN.s, 12); MemoryBarrier(); if (v != LEAN.ver) return; wr(pose + 0x14, q, 16); if (LEAN.up > 1) { float y, b_; uint64_t his = r64(me + 0x50); if (rd(his + 12, &y, 4) && rd(pose + 12, &b_, 4) && fabsf(b_ - y) < 250) { y += LEAN.up; wr(pose + 12, &y, 4); } } int flat = s[0] > .01f && (fabsf(s[0] - 1) > .01f || fabsf(s[1] - 1) > .01f); if (flat) flat_n = 200; if (flat || flat_n) { if (!flat) s[0] = s[1] = s[2] = 1, flat_n--; wr(pose + 0x30, s, 12); } }
static void solid_ours(uint64_t *c) { if (LEAN.mario || flat_n) for (int i = 0; i < nbodies; i++) if (BODY[i].actor == c[0]) { lean_now(c[0]); break; } float *v = (float *)(c + 64); int b = body_solid; if (b < 255 && v[0] > b / 255.f) for (int i = 0; i < nbodies; i++) if (BODY[i].actor == c[0]) { v[0] = b / 255.f; break; } solid_was(c); }
static void faint_now(uint64_t *c) {
    if (faint_in == faint_out) return; void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31], vec[64]; memcpy(keep, c, sizeof keep); memcpy(vec, c + 64, sizeof vec);
    for (int n = 0; faint_out != faint_in && n < 200; n++) { int i = faint_out & 1023; uint64_t a = FAINT[i].actor, t, m; float v[4] = { FAINT[i].a }; 
        if (!IsBadReadPtr((void *)a, 0x108) && *(uint64_t *)(a + 0x48) == FAINT[i].name && (t = *(uint64_t *)a) >= 0x7000000000ull && t < 0x7008000000ull && (m = *(uint64_t *)(a + 0x88)) && !IsBadReadPtr((void *)m, 0x18) && !IsBadReadPtr((void *)*(uint64_t *)(m + 0x10), 0x180)) { c[0] = a; memcpy(c + 64, v, 16); call(c, 0x7000000000ull + ALPHAMASK); }
        InterlockedIncrement(&faint_out); }
    memcpy(c, keep, sizeof keep); memcpy(c + 64, vec, sizeof vec); }
static volatile LONG punch_want; static volatile int keeps; static volatile uint64_t keeps_until;          /* 1: something to lift is before him, 2: somebody talks to him */
static volatile uint64_t pound_till;          /* a ground pound has just landed: until then Y is a roll (options.h, pound) */
/* a star is being shown: Mario 64 stops Mario where he is, in the air too. Odyssey's would fall on unseen: his place is kept in every picture, and his speed is given back after it */
static int r64_ok(uint64_t at); static volatile int hold_on; static volatile uint64_t hold_till;
static void hold_now(void) {
    static struct { uint64_t of; float p[3], v[3]; int air; } H; uint64_t f = *(volatile uint64_t *)(B + FRAME), me = r64(B + MARIO), pose = me ? r64(me + 0x50) : 0; int on = hold_on && f < hold_till && pose && r64_ok(pose); float *q = (float *)(pose + 8), *v = (float *)(pose + 0x3C);
    if (!on) { if (H.of && H.of == pose && r64_ok(pose)) { if (H.air) memcpy(v, H.v, 12); if (LOG) fprintf(LOG, "goes on after the star was shown, from %.0f %.0f %.0f with speed %.1f %.1f %.1f%s\n", q[0], q[1], q[2], H.v[0], H.v[1], H.v[2], H.air ? ", in the air" : ""); } H.of = 0; return; }
    if (H.of != pose) { H.of = pose; memcpy(H.p, q, 12); memcpy(H.v, v, 12); H.air = fabsf(v[1]) > 4; }
    if (H.p[1] - q[1] > 1.5f) H.air = 1; if (H.air) memset(v, 0, 12); memcpy(q, H.p, 12); }
static void pad_ours(uint64_t *c) {
    uint8_t *s = (uint8_t *)c[0]; uint32_t id = *(uint32_t *)c[1]; pad_was(c); if (id) return; { static uint64_t last; uint64_t f = *(volatile uint64_t *)(B + FRAME); if (f != last) { last = f; int on = lives(); goes_on = on; hide_now(c, on); metal_now(c, on); if (on) faint_now(c), talk_now(c), page_now(c), aim_now(c), set_now(c), dance_text(c), end_now(c), fade_now(c), anim_now(c), anim_more(c); still_now(c); hold_now(); eight_now(); } }
    int *ax = (int *)(s + 16); uint64_t *b = (uint64_t *)(s + 8);
    { static int warm = -1, walk; if (warm < 0) warm = getenv("CASTLE_WARM") != 0; if (warm) { uint64_t f = *(volatile uint64_t *)(B + FRAME); if (!lives_ours) { if (f > 800 && f % 120 < 8) *b |= 1; } else if (goes_on && f % 30 == 0) walk = GetFileAttributesA(getenv("CASTLE_WARM")) != INVALID_FILE_ATTRIBUTES; if (goes_on && !walk) { float l = hypotf(view_raw[3] - view_raw[0], view_raw[5] - view_raw[2]); if (l > 1 && view_raw[1] - view_raw[4] > .04f * l) ax[3] = 16000; }          /* (up, that the sky is in the pictures) */ if (walk && goes_on) { ax[0] = f % 400 < 200 ? 13000 : -13000; ax[1] = f % 800 < 400 ? 16000 : -16000; } } }          /* (the Setup's last step, warm.py: nobody is there to press A, and he looks around once the file it names is there, after the pictures) */
    { static uint64_t was_; uint64_t e_ = *b & ~was_ & 0x30F; was_ = *b; if (e_) { InterlockedOr64(&tapped, (LONG64)e_); InterlockedExchange64(&tapped_at, (LONG64)*(volatile uint64_t *)(B + FRAME)); } }          /* (a tap shorter than one of Mario 64's steps, two pictures: kept for the next step, or it would be lost) */
    PADNOW.b = *b; PADNOW.lx = ax[0]; PADNOW.ly = ax[1]; PADNOW.rx = ax[2]; PADNOW.ry = ax[3];
    if (page_[page_ver & 3].on || board[board_ver & 3].on) { *b = 0; ax[0] = ax[1] = ax[2] = ax[3] = 0; return; }          /* (the star select has the pad for itself) */
    if ((*b & 0x810) == 0x810) { want_out = 1; *b &= ~0x810ull; }                          /* minus and the left stick pressed: exit course (the settings have it too) */
    minus(b, lives_ours > 1 && goes_on);
    if ((LONG64)*(volatile uint64_t *)(B + FRAME) < blank_until) { *b &= 0xF00000ull | 0xF000 | 1 << 10 | 1 << 11 | 1 << 5; ax[0] = ax[1] = 0; }
    if ((LONG64)*(volatile uint64_t *)(B + FRAME) < turn_until && abs(ax[0]) + abs(ax[1]) < 6000) {          /* (a touch of the stick turns him: the way he faces is kept where nothing of ours reaches) */
        float x = view_raw[3] - view_raw[0], z = view_raw[5] - view_raw[2], l = sqrtf(x * x + z * z), s = sinf(turn_yaw * .0174532925f), c = cosf(turn_yaw * .0174532925f); if (l > 1) ax[0] = (int)(12000 * (c * x - s * z) / l), ax[1] = (int)(12000 * (s * x + c * z) / l); }
    { static uint64_t was; uint64_t y = *b & 0xC; if (y & ~was && !opt(O_THROW) && !(*b & 0x300)) punch_want = 1; was = y; }          /* (no Cappy to throw: a blow of Mario 64's) */
    if ((LONG64)*(volatile uint64_t *)(B + FRAME) < keeps_until) { if (keeps == 2) *b &= ~0xFull, ax[0] = ax[1] = 0; else if (keeps == 1 || !opt(O_THROW) && !(*b & 0x300)) *b &= ~0xCull; }          /* (no Cappy: with ZL held the same button is a roll or a dive, that stays) */
    { static uint64_t was, at; uint64_t f = *(volatile uint64_t *)(B + FRAME), y = *b & 0xC; if (y && !was && f < pound_till && !(*b & 0x300)) at = f; was = y; if (at && f - at < 10) { *b &= ~0xCull; *b |= 0x100; if (f - at >= 3 && f - at < 8) *b |= 4; } else at = 0; }          /* (crouching first, then the button: that is how Odyssey rolls) */
    if ((LONG64)*(volatile uint64_t *)(B + FRAME) < behind_until) *b |= 1 << 6; }          /* L: Odyssey's camera goes behind Mario */
/* A wall between Mario and the camera: Odyssey leaves it there until he has gone on a while (behind the castle's doors for seconds). view_reach: how far it is free
 * from his head (director.c asks Mario 64's walls; 0: free); each picture's own copy of the camera is drawn in to there */
static volatile float view_reach, view_tilt, view_len, view_head[3], view_own[6]; static volatile int view_mine, view_hop;          /* view_mine: Mario 64's own camera, place and aim */
/* (view_raw, above) Odyssey's own eye and aim for the last picture, whatever was drawn instead */
static volatile float view_seen[6];          /* the eye the last picture was really drawn from, and where it looked */
static void (*cam_was)(uint64_t *);
static int r64_ok(uint64_t at) { return !IsBadReadPtr((void *)at, 0x100); }
/* the projection beside Odyssey's camera (al::CameraPoseUpdater, the place and look first, then al::Projection; there are two, 856 bytes apart): every matrix and number in it that comes from the angle */
static volatile float view_wide; static volatile uint64_t wide_at;
static void wide(void) {
    static uint64_t did; uint64_t at = wide_at; float want = view_wide; if (!at || !want && did != at) return; if (!want) want = 40; want *= .0174532925f;
    for (int b = 0; b < 2; b++) { float *f = (float *)(at + b * 856); if (IsBadReadPtr(f, 700)) return; float is = f[90], asp = f[94]; if (!(is > .05f && is < 2.5f) || !(asp > 1 && asp < 4) || fabsf(f[93] - tanf(is / 2)) > .001f || fabsf(f[103] * f[93] - 1) > .002f) { static int n; if (LOG && n++ < 3) fprintf(LOG, "width: another layout (%g %g %g %g)\n", is, asp, f[93], f[103]); continue; }
        if (fabsf(is - want) < .0005f) continue; float t = tanf(want / 2), k = t / f[93]; static const short div[] = { 212, 232, 276, 296, 392, 412, 520, 540 }, mul[] = { 456, 476, 584, 604, 648, 652, 660, 664 };
        for (int i = 0; i < 8; i++) f[div[i] / 4] /= k, f[mul[i] / 4] *= k; f[90] = f[168] = want; f[91] = sinf(want / 2); f[92] = cosf(want / 2); f[93] = f[169] = t; { static int n; if (LOG && n++ < 4) fprintf(LOG, "width: %.1f was %.1f\n", want * 57.29578f, is * 57.29578f); } }
    did = view_wide ? at : 0; }
/* Mario must not be lost from sight: a wall pushes Odyssey's camera close above him, or he is flung up, and it looks past him for seconds. Out of the picture for a quarter of a second: the look turns, softly, until he is just inside again */
static volatile int view_keep; static float kept[2]; static int kept_n, kept_did;
static int insight(const float *e, float *a) {          /* a: where it looks, turned here. 1: turned */
    float f[3], m[3], lf = 0, lm = 0, want[2] = { kept[0] * .97f, kept[1] * .97f }; for (int i = 0; i < 3; i++) f[i] = a[i] - e[i], m[i] = view_head[i] - (i == 1 ? 40 : 0) - e[i], lf += f[i] * f[i], lm += m[i] * m[i]; lf = sqrtf(lf); lm = sqrtf(lm);
    if (!view_keep || lf < 1 || lm > 4000) { kept[0] = kept[1] = 0; kept_n = 0; return 0; } int eyes = lm < 170;          /* (170: looking out of his own eyes) */
    float half = (view_wide ? view_wide : 40) * .0087266f, p = asinf(f[1] / lf), w = atan2f(f[0], f[2]), dp = asinf(m[1] / lm) - p, dw = atan2f(m[0], m[2]) - w; while (dw > 3.14159f) dw -= 6.28319f; while (dw < -3.14159f) dw += 6.28319f;
    float hp = half * .8f, hw = atanf(tanf(half) * 1.78f) * .85f; if (fabsf(p + dp) > 1.2f) dw = 0;          /* (straight below or above: only up and down) */
    int out = !eyes && (fabsf(dp) > half || fabsf(dw) > atanf(tanf(half) * 1.78f)); if (!out) kept_n = 0; else if (kept_n < 12) kept_n++;
    if (eyes) want[0] = want[1] = 0; else if (kept_n >= 12 || fabsf(kept[0]) + fabsf(kept[1]) > .004f) { float lo = dp - hp, hi = dp + hp; want[0] = want[0] < lo ? lo : want[0] > hi ? hi : want[0]; lo = dw - hw; hi = dw + hw; want[1] = want[1] < lo ? lo : want[1] > hi ? hi : want[1]; }          /* (once turned it stays and lets go slowly: he may be hopping) */
    if (want[1] > .26f) want[1] = .26f; if (want[1] < -.26f) want[1] = -.26f;          /* (little to the side: the stick goes by Odyssey's own camera, not by this picture) */
    for (int i = 0; i < 2; i++) { float v = (want[i] - kept[i]) * .16f; kept[i] += v > .07f ? .07f : v < -.07f ? -.07f : v; } if (fabsf(kept[0]) + fabsf(kept[1]) < .002f) { kept_did = 0; return 0; }
    { static int n; if (LOG && !kept_did && n++ < 40) fprintf(LOG, "out of sight at picture %llu: %.0f up, %.0f aside, turned after him\n", (unsigned long long)*(volatile uint64_t *)(B + FRAME), dp * 57.3f, dw * 57.3f); kept_did = 1; }
    p += kept[0]; w += kept[1]; if (p < -1.48f) p = -1.48f; if (p > 1.48f) p = 1.48f; a[0] = e[0] + lf * cosf(p) * sinf(w); a[1] = e[1] + lf * sinf(p); a[2] = e[2] + lf * cosf(p) * cosf(w); return 1; }
static void cam_ours(uint64_t *c) {
    wide();
    cam_was(c); float r = view_reach; int own = view_mine; uint64_t at = c[29] - 0xf0; if (at < 0x10000 || IsBadReadPtr((void *)(at + 8), 0x54)) return; { static int n; if (LOG && n < 3 && r64_ok(at)) { n++; fprintf(LOG, "seen from %llx:", (unsigned long long)at); for (int i = 0x38; i < 0xf0; i += 4) fprintf(LOG, " %x=%.5g", i, *(float *)(at + i)); fprintf(LOG, "\n"); } } float *e = (float *)(at + 0x38), d[3], l = 0; { float xy[2]; memcpy(xy, &c[8], 8); view_seen[0] = xy[0]; view_seen[1] = xy[1]; for (int i = 2; i < 6; i++) view_seen[i] = e[i]; for (int i = 0; i < 6; i++) view_raw[i] = view_seen[i]; } float look[3] = { e[3], e[4], e[5] }, from[3] = { view_seen[0], view_seen[1], e[2] }; int tilts = !own && view_tilt > .01f, turned = !own && r <= 0 && !tilts && insight(from, look); if (r <= 0 && !own && !turned && !tilts) return; memcpy(e, &c[8], 8); if (turned) memcpy(e + 3, look, 12);          /* (its x and y are still on their way there) */
    { static int n; if (LOG && !own && n < 6) n++, fprintf(LOG, "drawn from %.0f %.0f %.0f to %.0f %.0f %.0f, head %.0f %.0f %.0f, free %.0f\n", e[0], e[1], e[2], e[3], e[4], e[5], view_head[0], view_head[1], view_head[2], r); }
    for (int i = 0; i < 3; i++) d[i] = e[i] - view_head[i], l += d[i] * d[i]; l = sqrtf(l);
    if (tilts && l > 50 && l < 6000) {          /* (a wall right behind the camera: up over him, the way he runs stays the same; director.c, view) */
        float hz = sqrtf(d[0] * d[0] + d[2] * d[2]), up = atan2f(d[1], hz) + view_tilt, q = view_len > l ? view_len : l, far_ = 0; if (r > 0 && r < q) q = r; if (up > 1.4f) up = 1.4f;
        if (hz > 1) { d[0] *= l * cosf(up) / hz; d[2] *= l * cosf(up) / hz; d[1] = l * sinf(up); for (int i = 0; i < 3; i++) e[i] = view_head[i] + d[i] * q / l, far_ += (e[3 + i] - view_head[i]) * (e[3 + i] - view_head[i]);
            if ((far_ = sqrtf(far_)) > 300) for (int i = 0; i < 3; i++) e[3 + i] = view_head[i] + (e[3 + i] - view_head[i]) * 300 / far_; insight(e, e + 3); goto draw_; } }
    if (own) { if (l > 9000 && !view_hop) return; for (int i = 0; i < 3; i++) e[i] = view_own[i], e[3 + i] = view_own[3 + i], e[6 + i] = i == 1; } else if (!turned) { if (l <= r || l > 6000) { if (!insight(e, e + 3)) return; goto draw_; } for (int i = 0; i < 3; i++) e[i] = view_head[i] + d[i] * r / l; if (r < 500) e[1] += (500 - r) * .6f; float far_ = 0; for (int i = 0; i < 3; i++) far_ += (e[3 + i] - view_head[i]) * (e[3 + i] - view_head[i]); if ((far_ = sqrtf(far_)) > 300) for (int i = 0; i < 3; i++) e[3 + i] = view_head[i] + (e[3 + i] - view_head[i]) * 300 / far_; insight(e, e + 3); }          /* (where it looks trails behind after a jump: near him now, or it would turn there) */
    draw_: for (int i = 0; i < 6; i++) view_seen[i] = e[i];          /* (close to him: a little from above) */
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
static volatile LONG hp64 = -1, assist; static void (*hp_was[4])(uint64_t *);
static int hp_ours(uint64_t *c, int which) {
    if (!which) hp_at = c[0];
    uint32_t from = (uint32_t)(c[30] - 0x7000000000ull); int shows = (from >= 0x1ac000 && from < 0x1cc000) || from == 0x1e7b9c;
    { static uint32_t seen[64]; static int n; int i = 0; while (i < n && seen[i] != (from << 2 | which)) i++; if (LOG && i == n && n < 64) { seen[n++] = from << 2 | which; fprintf(LOG, "health %d asked from %x: %s\n", which, from, shows ? "display" : "game"); } }
    if (from == 0x1c96b8 && !IsBadWritePtr((void *)(c[19] + 0x54), 8)) {          /* the refill at a star counts from what it showed last (+0x54, new number in register 27) to its goal (+0x58), one by one, and the game waits for the two to be the same.
         * Both within the look in use, or the other one flashes by; the goal first: held at 8 on the way to 17 it never ended, and he stood at his star for good */
        int lo = opt(O_HUD) ? 0 : 9, h = hp64 < 0 ? eight : hp64, goal = lo + (h < 0 ? 0 : h > 8 ? 8 : h), now_ = (int)c[27]; if (now_ < lo || now_ > lo + 8) now_ = goal;
        *(int *)(c[19] + 0x58) = goal; *(int *)(c[19] + 0x54) = now_; c[27] = (uint32_t)now_; c[20] = (uint32_t)goal; }
    if (from == 0x1e7b9c) { int lo = opt(O_HUD) ? 0 : 9, h = hp64 < 0 ? eight : hp64; if (h >= 8) { c[0] = lo + 8; return 1; } }          /* (the scene of a star: filled up to what? Told 17 with all eight there it let the ring fly to Mario and count nothing for three seconds) */
    if (!shows) return 0; if (hp64 < 0 && !which) { c[0] = (eight < 0 ? 0 : eight) + (opt(O_HUD) ? 0 : 9); return 1; }          /* (Odyssey's moves: eight_now) */
    c[0] = which ? 17 : hp64 + (opt(O_HUD) ? 0 : 9); return 1; }          /* (the layout has both looks on one line: 0 to 8 the ring, 9 to 17 the power meter; title.py gauge()) */
static void hp_now(uint64_t *c) { if (!hp_ours(c, 0)) hp_was[0](c); }
static void hp_most(uint64_t *c) { if (!hp_ours(c, 1)) hp_was[1](c); }
/* Assist mode has a display of its own, whose ring stops at 6 of our 17 steps: "8" with two pieces lit. The display is told there is no assist mode and uses the usual one; the answer itself is kept (assist) */
static void kids(uint64_t *c) { uint32_t from = (uint32_t)(c[30] - 0x7000000000ull); hp_was[3](c); { static int as = -1; if (as < 0) as = !!getenv("SM64_ASSIST"); if (as) c[0] |= 1; }          /* (tests) */ if (assist != (LONG)(c[0] & 1)) { assist = c[0] & 1; if (LOG) fprintf(LOG, "assist mode %s\n", assist ? "on" : "off"); } if (from >= 0x1c7a00 && from < 0x1cc000) c[0] = 0; }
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
    for (int i = 0; i < 3; i++) if (!(f[i] = compiled(at[i])) || memcmp(f[i], head, 12)) { if (LOG) fprintf(LOG, "health: another version %d: %02x %02x %02x %02x %02x %02x\n", i, f[i] ? f[i][0] : 0, f[i] ? f[i][1] : 0, f[i] ? f[i][2] : 0, f[i] ? f[i][3] : 0, f[i] ? f[i][4] : 0, f[i] ? f[i][5] : 0); return; }
    uint8_t *t = VirtualAlloc(0, 256, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); if (!t) return;
    for (int i = 0; i < 3; i++, t += 64) { uint64_t back = (uint64_t)f[i] + 12, to = (uint64_t)ours[i]; memcpy(t, head, 12); memcpy(t + 12, "\xFF\x25\0\0\0\0", 6); memcpy(t + 18, &back, 8); hp_was[i] = (void *)t;
        uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0; if (VirtualProtect(f[i], 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f[i], j, 12); VirtualProtect(f[i], 12, o, &o); FlushInstructionCache(H, f[i], 12); } }
    if (LOG) fprintf(LOG, "health: ours\n"); }
/* Every object of Odyssey's is written down the moment it is made (the newest 65536): our pieces are then taken from that list. Before, all of the game's memory was gone
 * through after the level had begun, and on a slower PC half of it was not there yet */
static uint64_t made[1 << 16]; static volatile LONG made_n, *made_now = &made_n; static void (*make_was[2])(uint64_t *);
static void make_one(uint64_t *c) { made[(InterlockedIncrement(&made_n) - 1) & 65535] = c[0]; make_was[0](c); }
static void make_base(uint64_t *c) { made[(InterlockedIncrement(&made_n) - 1) & 65535] = c[0]; make_was[1](c); }
static void hook_make(void) {
    static const uint8_t head[2][15] = { { 0x55, 0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28 }, { 0x55, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x6C, 0x24, 0x20 } }; static const int len[2] = { 12, 15 };          /* whole instructions, none of which minds being moved */ static const uint32_t at[2] = { MAKEACTOR, MAKEBASE }; void (*ours[2])(uint64_t *) = { make_one, make_base }; uint8_t *f[2], *t; DWORD o; if (!GetModuleHandleW(L"odyssey_game.dll")) return;
    for (int i = 0; i < 2; i++) if (!(f[i] = compiled(at[i])) || memcmp(f[i], head[i], len[i])) { if (LOG) { fprintf(LOG, "objects: another version (%d)", i); for (int k = 0; f[i] && k < 24; k++) fprintf(LOG, " %02x", f[i][k]); fprintf(LOG, "\n"); } return; }          /* (both or neither: half a list is worse than none, then memory is searched as before) */
    if (!(t = VirtualAlloc(0, 128, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) return;
    for (int i = 0; i < 2; i++, t += 64) { uint64_t back = (uint64_t)f[i] + len[i], to = (uint64_t)ours[i]; memcpy(t, head[i], len[i]); memcpy(t + len[i], "\xFF\x25\0\0\0\0", 6); memcpy(t + len[i] + 6, &back, 8); make_was[i] = (void *)t;
        uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0; if (VirtualProtect(f[i], 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f[i], j, 12); VirtualProtect(f[i], 12, o, &o); FlushInstructionCache(H, f[i], 12); } }
    if (LOG) fprintf(LOG, "objects: told of each\n"); }
/* every remark of Cappy's is asked for at one place of Odyssey's (the holder of the scene, which remark -> whether it is shown): Mario 64 has none */
#define CAPSAYS 0x20bea0
static void (*cap_was)(uint64_t *);
static void cap_ours(uint64_t *c) { static int n; int on = opt(O_CAPPY); if (LOG && n++ < 20) fprintf(LOG, "Cappy asks: %s\n", on ? "Odyssey's answer" : "none"); if (on) cap_was(c); else c[0] = 0; }
static void hook_cappy(void) {
    static const uint8_t head[12] = { 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x6C, 0x24, 0x20 }; uint8_t *f = GetModuleHandleW(L"odyssey_game.dll") ? compiled(CAPSAYS) : 0, *t; DWORD o;
    if (!f || memcmp(f, head, 12) || !(t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) { if (LOG) { fprintf(LOG, "Cappy: another version"); for (int i = 0; f && i < 16; i++) fprintf(LOG, " %02x", f[i]); fprintf(LOG, "\n"); } return; }
    uint64_t back = (uint64_t)f + 12, to = (uint64_t)cap_ours; memcpy(t, head, 12); memcpy(t + 12, "\xFF\x25\0\0\0\0", 6); memcpy(t + 18, &back, 8); cap_was = (void *)t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
    if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); if (LOG) fprintf(LOG, "Cappy: ours\n"); } }
/* what Mario wears: two functions of Odyssey's tell the name of his outfit and of his cap out of the save, to all who build him. The names there are the player's choice, just before they are read */
static void (*wear_was[2])(uint64_t *);
static const char *worn(int cap) {
    const char *cloth = CLOTHES[opt(O_COSTUME)]; if (!cap) return cloth; if (opt(O_CAP)) return CAPS[opt(O_CAP)];
    for (int i = 1; i < (int)(sizeof CAPS / sizeof *CAPS); i++) if (!strcmp(CAPS[i], cloth)) return cloth; return "Mario"; }
static void wear(uint64_t *c, int cap) {
    uint64_t file = r64(c[0] + 0x20), text = file ? r64(file + (cap ? 0x778 : 0x720)) : 0; const char *n = worn(cap); char is[40] = { 0 };
    if (text && rd(text, is, 39) && !memcmp(is, "Mario", 5) && strcmp(is, n)) { wr(text, n, strlen(n) + 1); if (LOG) fprintf(LOG, "wears: %s %s, was %s\n", cap ? "cap" : "outfit", n, is), fflush(LOG); } }
static void wear_cloth(uint64_t *c) { wear(c, 0); wear_was[0](c); }
static void wear_cap(uint64_t *c) { wear(c, 1); wear_was[1](c); }
static void hook_wear(void) {
    static const uint8_t head[15] = { 0x55, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x6C, 0x24, 0x20 }; static const uint32_t at[2] = { 0x4d67f0, 0x4d6840 }; void *ours[2] = { wear_cloth, wear_cap }; if (!GetModuleHandleW(L"odyssey_game.dll")) return;
    for (int k = 0; k < 2; k++) { uint8_t *f = compiled(at[k]), *t; DWORD o;
        if (!f || memcmp(f, head, 15) || !(t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) { if (LOG) { fprintf(LOG, "outfits: another version"); for (int i = 0; f && i < 24; i++) fprintf(LOG, " %02x", f[i]); fprintf(LOG, "\n"); } return; }
        uint64_t back = (uint64_t)f + 15, to = (uint64_t)ours[k]; memcpy(t, head, 15); memcpy(t + 15, "\xFF\x25\0\0\0\0", 6); memcpy(t + 21, &back, 8); wear_was[k] = (void *)t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
        if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); if (LOG) fprintf(LOG, "outfits: ours\n"); } } }
/* one of the game's functions goes to ours first; was: the way to the original. Only the usual beginnings (registers put away, room made) are moved, whole instructions, 12 bytes at least */
static int hook_any(const char *what, uint32_t at, void *ours, void *was) {
    uint8_t *f = GetModuleHandleW(L"odyssey_game.dll") ? compiled(at) : 0, *t; DWORD o; int n = 0; while (f && n < 12) { uint8_t *b = f + n; int l = b[0] >= 0x50 && b[0] < 0x58 ? 1 : b[0] == 0x41 && b[1] >= 0x50 && b[1] < 0x58 ? 2 : b[0] == 0x48 && b[1] == 0x83 && b[2] == 0xEC ? 4 : b[0] == 0x48 && b[1] == 0x81 && b[2] == 0xEC ? 7 : b[0] == 0x48 && b[1] == 0x8D && b[2] == 0x6C && b[3] == 0x24 ? 5 : b[0] == 0x48 && b[1] == 0x8D && b[2] == 0xAC && b[3] == 0x24 ? 8 : (b[0] | 5) == 0x4D && b[1] == 0x89 && b[2] >= 0xC0 ? 3 : 0; if (!l) break; n += l; }
    if (n >= 5 && n < 12) {          /* too short a beginning for the long jump: a short one, to a place of ours close by */
        for (int64_t d = 0x10000; d < 0x70000000; d += 0x10000) { uint8_t *q = (uint8_t *)(((uint64_t)f & ~0xFFFFull) - d); if (!(q = VirtualAlloc(q, 128, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) continue;
            uint64_t back = (uint64_t)f + n, to = (uint64_t)ours; memcpy(q, f, n); memcpy(q + n, "\xFF\x25\0\0\0\0", 6); memcpy(q + n + 6, &back, 8); memcpy(q + 64, "\xFF\x25\0\0\0\0", 6); memcpy(q + 70, &to, 8); *(void **)was = q;
            uint8_t j[12]; memset(j, 0x90, 12); int32_t r = (int32_t)(q + 64 - (f + 5)); j[0] = 0xE9; memcpy(j + 1, &r, 4); if (!VirtualProtect(f, n, PAGE_EXECUTE_READWRITE, &o)) return 0; memcpy(f, j, n); VirtualProtect(f, n, o, &o); FlushInstructionCache(H, f, n); if (LOG) fprintf(LOG, "%s: ours\n", what); return 1; } }
    if (n < 12 || !(t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) { if (LOG) { fprintf(LOG, "%s: another version", what); for (int i = 0; f && i < 32; i++) fprintf(LOG, " %02x", f[i]); fprintf(LOG, "\n"); } return 0; }
    uint64_t back = (uint64_t)f + n, to = (uint64_t)ours; memcpy(t, f, n); memcpy(t + n, "\xFF\x25\0\0\0\0", 6); memcpy(t + n + 6, &back, 8); *(void **)was = t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
    if (!VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) return 0; memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); if (LOG) fprintf(LOG, "%s: ours\n", what); return 1; }
/* Odyssey makes its Mario with one function (object, how things begin, outfit, cap, sounds, closet). Right after him the same once more, in its metal outfit. Whoever made him hears nothing of it */
#define BUILDMARIO 0x3e6700
#define GAMENEW 0x93e810
#define JOINTMTX 0x663690            /* the place of a joint by its name, twelve numbers in the model's own memory */
static void (*build_was)(uint64_t *), (*calc_was)(uint64_t *);
static void metal_make(uint64_t *c) {
    void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t in[31], out[31]; memcpy(in, c, sizeof in); METAL_.n = 0; build_was(c); memcpy(out, c, sizeof out);
    c[0] = 0x108; call(c, 0x7000000000ull + GAMENEW); uint64_t a = c[0]; if (!a) { memcpy(c, out, sizeof out); return; } LONG n0 = made_n;
    static char name[] = "Metal Mario", cloth[] = "Mario64Metal"; memcpy(c, in, sizeof in); c[0] = a; c[1] = (uint64_t)name; call(c, 0x7000000000ull + MAKEACTOR);
    memcpy(c, in, sizeof in); c[0] = a; c[2] = c[3] = (uint64_t)cloth; build_was(c); int n = 0; METAL_.a[n].actor = a; METAL_.a[n].hid = 0; METAL_.a[n++].name = r64(a + 0x48);
    for (LONG i = n0; i < made_n && n < 48; i++) { uint64_t v = made[i & 65535]; if (v == a || !v) continue; METAL_.a[n].actor = v; METAL_.a[n].hid = 0; METAL_.a[n++].name = r64(v + 0x48); }
    METAL_.him = in[0]; METAL_.of = 0; METAL_.n = n; memcpy(c, out, sizeof out); if (LOG) { fprintf(LOG, "metal Mario: %d parts beside %llx\n", n, (unsigned long long)in[0]); for (int i = 0; i < n; i++) { char t[40] = { 0 }; rd(METAL_.a[i].name, t, 39); uint8_t f[8] = { 0 }; rd(r64(METAL_.a[i].actor + 0x100), f, 8); fprintf(LOG, "   %llx %s flags %d %d %d %d %d %d\n", (unsigned long long)METAL_.a[i].actor, t, f[0], f[1], f[2], f[3], f[4], f[5]); } fflush(LOG); } }
/* he moves as the other does: after every step of the one's joints they are copied, and what hangs on them (head, hands, face) follows */
/* His bones: laid over the metal one's at the end of every calculation of the metal model, whoever asked for it (four places in the game do). */
static uint32_t MODELCALC = 0x6b9ec0; static void (*model_was)(uint64_t *);
static void bones_ours(uint64_t *c) {
    uint64_t mk = c[0]; model_was(c); static int in, told; if (in || !metal_on || !METAL_.n) return; uint64_t me = METAL_.a[0].actor, a = METAL_.him; if (mk != r64(me + 0x88)) return; in = 1; uint64_t keep[31], vec[64]; memcpy(keep, c, sizeof keep); memcpy(vec, c + 64, sizeof vec); void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL);
    static const char *const J[] = { "AllRoot", "JointRoot", "Hip", "Spine1", "Spine2", "Head", "ShoulderL", "ArmL1", "ArmL2", "HandL", "ShoulderR", "ArmR1", "ArmR2", "HandR", "LegL1", "LegL2", "FootL", "ToeL", "LegR1", "LegR2", "FootR", "ToeR" }; int n = 0; uint64_t sk = r64(r64(r64(mk + 0x10)) + 0x38), w = r64(sk + 0x20), nb = r64(sk + 0x50) & 0xffff;
    for (int i = 0; i < 22; i++) { uint64_t p[2]; for (int k = 0; k < 2; k++) { c[0] = k ? me : a; c[1] = (uint64_t)J[i]; call(c, 0x7000000000ull + JOINTMTX); p[k] = c[0]; } float m[12], t[16]; uint64_t at = (p[1] - r64(mk + 0x58)) / 48; if (!p[0] || !p[1] || at >= nb || !rd(p[0], m, 48)) continue;
        for (int k = 0; k < 16; k++) t[k] = k % 4 < 3 ? m[k % 4 * 4 + k / 4] : k == 15; wr(p[1], m, 48); wr(w + 64 * at, t, 64); n++; }          /* (the table he is drawn from stands the other way round) */
    if (LOG && !told++) fprintf(LOG, "metal Mario: %d joints follow, of %d\n", n, (int)nb), fflush(LOG); memcpy(c, keep, sizeof keep); memcpy(c + 64, vec, sizeof vec); in = 0; }
/* the wings of his cap: where they are on his head is the director's word (at, q: seen from the head, s: how big); put there when the head has its place for this picture, on the game's own thread. From the director they came after him, a picture or two behind his head */
static struct { volatile LONG ver; volatile uint64_t head, until; int n; uint64_t actor[6], pose[6], kind[6]; float v[6][10]; } WINGS;
static void qmul_(const float *a, const float *b, float *o) { float r[4] = { a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1], a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0], a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3], a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2] }; memcpy(o, r, 16); }
static void qturn_(const float *q, const float *v, float *o) { float t[4] = { v[0], v[1], v[2], 0 }, n[4] = { -q[0], -q[1], -q[2], q[3] }; qmul_(q, t, t); qmul_(t, n, t); memcpy(o, t, 12); }
static void wings_now(uint64_t *c, uint64_t a) {
    LONG v = WINGS.ver; static int in; if (in || v & 1 || !WINGS.n || a != WINGS.head || r64(B + FRAME) > WINGS.until) return; uint64_t actor[6], pose[6], kind[6]; int n = WINGS.n; float ws[6][10], e[6], o[10], q[4] = { 0, 0, 0, 1 }; memcpy(actor, WINGS.actor, sizeof actor); memcpy(pose, WINGS.pose, sizeof pose); memcpy(kind, WINGS.kind, sizeof kind); memcpy(ws, WINGS.v, sizeof ws); MemoryBarrier(); if (v != WINGS.ver || n > 6 || !rd(r64(a + 0x50) + 8, e, 24)) return;
    for (int i = 2; i >= 0; i--) { float h = e[3 + i] * .00872664626f, t[4] = { 0, 0, 0, cosf(h) }; t[i] = sinf(h); qmul_(q, t, q); }
    in = 1; uint64_t keep[31], vec[64]; memcpy(keep, c, sizeof keep); memcpy(vec, c + 64, sizeof vec); void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL);
    for (int i = 0; i < n; i++) { if (!actor[i] || r64(pose[i]) != kind[i] || r64(actor[i] + 0x50) != pose[i]) continue; float *w = ws[i]; qturn_(q, w, o); for (int j = 0; j < 3; j++) o[j] += e[j]; qmul_(q, w + 3, o + 3); memcpy(o + 7, w + 7, 12); wr(pose[i] + 8, o, 40); c[0] = actor[i]; calc_was(c); }
    static int on = -1, k; if (on < 0) on = getenv("SM64_HANDS") != 0; if (on && LOG && ++k % 2 == 0 && METAL_.him) { float m[12], d[3], b[4] = { -q[0], -q[1], -q[2], q[3] }; c[0] = METAL_.him; c[1] = (uint64_t)"Head"; call(c, 0x7000000000ull + JOINTMTX); if (c[0] && rd(c[0], m, 48)) { d[0] = m[3] - e[0]; d[1] = m[7] - e[1]; d[2] = m[11] - e[2]; qturn_(b, d, d); fprintf(LOG, "wings on his head: joint is %.1f %.1f %.1f from it, head at %.0f %.0f %.0f\n", d[0], d[1], d[2], e[0], e[1], e[2]); } }          /* (tests: does his head have this picture's place?) */
    memcpy(c, keep, sizeof keep); memcpy(c + 64, vec, sizeof vec); in = 0; }
static void metal_calc(uint64_t *c) {
    uint64_t a = c[0]; calc_was(c); wings_now(c, a); { static int on = -1, busy_; if (on < 0) on = getenv("SM64_HANDS") != 0; if (on && LOG && !busy_ && a == METAL_.him && r64(a + 0x50)) {          /* (tests: how high his hands are above where he is) */
        busy_ = 1; uint64_t keep[31], vec[64]; memcpy(keep, c, sizeof keep); memcpy(vec, c + 64, sizeof vec); void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); float y[3] = { 0 }, at[3] = { 0 }; static const char *const N[] = { "HandL", "HandR", "Head" }; rd(r64(a + 0x50) + 8, at, 12);
        for (int i = 0; i < 3; i++) { float m[12]; c[0] = a; c[1] = (uint64_t)N[i]; call(c, 0x7000000000ull + JOINTMTX); if (c[0] && rd(c[0], m, 48)) y[i] = m[7]; } memcpy(c, keep, sizeof keep); memcpy(c + 64, vec, sizeof vec); busy_ = 0;
        static int k; if (++k % 4 == 0) fprintf(LOG, "hands %.1f %.1f head %.1f pose %.1f %.1f %.1f as %s\n", y[0], y[1], y[2], at[0], at[1], at[2], swim_as ? swim_as : "-"); } }
    static int in; if (in || !metal_on || !METAL_.n || a != METAL_.him && a != METAL_.a[0].actor) return;          /* (Odyssey steps the metal one too, by himself he only stretches out his arms: copied after that as well) */ in = 1; uint64_t keep[31], vec[64], me = METAL_.a[0].actor; int self = a == me; a = METAL_.him; memcpy(keep, c, sizeof keep); memcpy(vec, c + 64, sizeof vec); void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL);
    wr(me + 0x50, (uint64_t *)(a + 0x50), 8); if (!self) c[0] = me, call(c, 0x7000000000ull + CALCANIM);
    for (int i = 1; i < METAL_.n; i++) { uint64_t v = METAL_.a[i].actor, t, fn; if (r64(v + 0x48) != METAL_.a[i].name || (t = r64(v)) < 0x7000000000ull || t >= 0x7008000000ull) continue; fn = r64(t + 64); if (fn < 0x7000000000ull || fn >= 0x7008000000ull) continue; c[0] = v; call(c, fn); }
    memcpy(c, keep, sizeof keep); memcpy(c + 64, vec, sizeof vec); in = 0; }
static void metal_now(uint64_t *c, int on) {          /* seen or not: on the game's thread, beside hide_now */
    if (!on || !METAL_.n || !lives_ours) return; void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep); int see = metal_on && !hide_want && !dived();
    { static uint64_t of; static int up; uint64_t me = METAL_.a[0].actor, t; if (of != me) of = me, up = 0; if (see != up && !IsBadReadPtr((void *)me, 0x108) && *(uint64_t *)(me + 0x48) == METAL_.a[0].name && (t = *(uint64_t *)me) >= 0x7000000000ull && t < 0x7008000000ull) { up = see; wr(me + 0x50, (uint64_t *)(METAL_.him + 0x50), 8); c[0] = me; call(c, *(uint64_t *)(t + (see ? 32 : 48))); if (LOG) fprintf(LOG, "metal Mario %s\n", see ? "wakes" : "sleeps"), fflush(LOG); } }          /* (al::LiveActor::makeActorAlive, makeActorDead: his parts go with him) */
    for (int i = 0; i < METAL_.n; i++) { uint64_t a = METAL_.a[i].actor, fl; if (IsBadReadPtr((void *)a, 0x108) || *(uint64_t *)(a + 0x48) != METAL_.a[i].name || !*(uint64_t *)(a + 0x88)) continue; fl = *(uint64_t *)(a + 0x100); if (IsBadReadPtr((void *)fl, 8)) continue; int hidden = ((uint8_t *)fl)[5]; char eye[13] = { 0 }; if (rd(METAL_.a[i].name, eye, 12) && !memcmp(eye, "\xe3\x81\x8f\xe3\x81\xa3\xe3\x81\xa4\xe3\x81\x8d", 12)) { if (!hidden) { c[0] = a; call(c, 0x7000000000ull + HIDEMODEL); } continue; }          /* (the googly eyes of a cap he does not wear) */
        if (!see && !hidden) { c[0] = a; call(c, 0x7000000000ull + HIDEMODEL); METAL_.a[i].hid = 1; } else if (see && hidden && METAL_.a[i].hid) { c[0] = a; call(c, 0x7000000000ull + SHOWMODEL); METAL_.a[i].hid = 0; } }
    memcpy(c, keep, sizeof keep); }
/* PlayerOxygen::reduce (its one caller is Mario's own step): how long the air lasts, whether it is gone, how long it has been gone. In our levels it stays full when Mario 64's rule is chosen: the core takes the pieces then (core_air) */
#define AIRLESS 0x401f10
static void air_ours(uint64_t *c) {
    int32_t *i = (int32_t *)c[0]; float *f = (float *)c[0]; if (lives_ours && !opt(O_AIR)) { f[0] = 1; i[1] = i[2] = 0; return; }
    if (i[1]++ < i[3]) return; if (!(f[0] > 0)) i[2]++; f[0] -= 1.f / (i[4] ? i[4] : 1); if (f[0] < 0) f[0] = 0; }
static void hook_air(void) {
    uint32_t w[2] = { 0 }; uint8_t *f = GetModuleHandleW(L"odyssey_game.dll") ? compiled(AIRLESS) : 0; DWORD o; if (!f || !rd(0x7000000000ull + AIRLESS, w, 8) || w[0] != 0xB9400408 || w[1] != 0x11000509) { if (LOG) fprintf(LOG, "air: another version (%p %08x %08x)\n", f, w[0], w[1]); return; }
    uint64_t to = (uint64_t)air_ours; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0; if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); if (LOG) fprintf(LOG, "air: ours\n"); } }
static void hook_metal(void) { if (hook_any("Mario's making", BUILDMARIO, metal_make, &build_was) && (!hook_any("Mario's joints", CALCANIM, metal_calc, &calc_was) || !hook_any("Mario's bones", MODELCALC, bones_ours, &model_was))) if (LOG) fprintf(LOG, "metal Mario: stands still\n"); }
static void hook_anim(void) {
    static const uint8_t head[12] = { 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x6C, 0x24, 0x20 }; uint8_t *f = GetModuleHandleW(L"odyssey_game.dll") ? compiled(STARTANIM) : 0, *t; DWORD o;
    if (!f || memcmp(f, head, 12) || !(t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) { if (LOG) fprintf(LOG, "animations: another version\n"); return; }
    uint64_t back = (uint64_t)f + 12, to = (uint64_t)anim_ours; memcpy(t, head, 12); memcpy(t + 12, "\xFF\x25\0\0\0\0", 6); memcpy(t + 18, &back, 8); anim_was = (void *)t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
    if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); if (LOG) fprintf(LOG, "animations: ours\n"); } }
static void hook_change(void) { hook_any("assist mode", KIDS, kids, &hp_was[3]);          /* (begins otherwise than the three of the health: it was refused there, and the ring had two pieces at "8") */ hook_any("zones", INZONE, zone_ours, &zone_was); hook_any("into the painting", 0x2a62c0, warpin, &warpin_was); hook_any("painting made", 0x2a5750, picmake, &picmake_was); hook_any("paintings", PICTUREMSG, picture_ours, &picture_was); hook_any("ways between levels", CHANGESTAGE, change_ours, &change_was); }
static void hook_solid(void) {
    static const uint8_t head[13] = { 0x55, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8D, 0x6C, 0x24, 0x20 }; uint8_t *f = GetModuleHandleW(L"odyssey_game.dll") ? compiled(ALPHAMASK) : 0, *t; DWORD o;
    if (!f || memcmp(f, head, 13) || !(t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) { if (LOG) { fprintf(LOG, "see-through: another version"); for (int i = 0; f && i < 40; i++) fprintf(LOG, " %02x", f[i]); fprintf(LOG, "\n"); } return; }
    uint64_t back = (uint64_t)f + 13, to = (uint64_t)solid_ours; memcpy(t, head, 13); memcpy(t + 13, "\xFF\x25\0\0\0\0", 6); memcpy(t + 19, &back, 8); solid_was = (void *)t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
    if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); if (LOG) fprintf(LOG, "see-through: ours\n"); } }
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
/* A course has one line more, right under Continue as in Mario 64: Exit Course, on the part that was for the VR goggles. Odyssey would begin those when it is chosen: as soon as A was pressed on it, it is Continue to Odyssey, and out_ for us */
static volatile int can_exit; static int exit_line; static uint64_t menu_at;
static void exit_row(uint64_t *c, uint64_t me) {
    /* (in the language the menu itself is in: the word Odyssey has for its first line tells which) */
    static const wchar_t *const WORDS[][2] = { { L"Continue", L"Exit Course" }, { L"Fortsetzen", L"Kurs verlassen" }, { L"Continuar", L"Salir del nivel" }, { L"Continuer", L"Quitter le niveau" }, { L"Continua", L"Esci dal livello" }, { L"Verdergaan", L"Level verlaten" }, { L"\u041f\u0440\u043e\u0434\u043e\u043b\u0436\u0438\u0442\u044c", L"\u041f\u043e\u043a\u0438\u043d\u0443\u0442\u044c \u0443\u0440\u043e\u0432\u0435\u043d\u044c" }, { L"\u3064\u3065\u3051\u308b", L"\u30b3\u30fc\u30b9\u304b\u3089\u3067\u308b" }, { L"\uacc4\uc18d\ud558\uae30", L"\ucf54\uc2a4\uc5d0\uc11c \ub098\uac00\uae30" }, { L"\u7ee7\u7eed", L"\u9000\u51fa\u5173\u5361" }, { L"\u7e7c\u7e8c", L"\u96e2\u958b\u95dc\u5361" } }; static const wchar_t *T; if (!T) T = WORDS[0][1];
    if (!(int)c[1] && c[2] && !IsBadReadPtr((void *)c[2], 24)) { T = WORDS[0][1]; for (int i = 0; i < 11; i++) if (!wcscmp((const wchar_t *)c[2], WORDS[i][0])) { T = WORDS[i][1]; break; } }
    static const float Y[2][4] = { { 5000, 0, -44, -88 }, { 0, -44, -88, -132 } }; static const int P[4] = { 6, 3, 4, 5 }; static char name[4][12]; static float v[4][2]; static uint64_t was;
    uint64_t lay = *(uint64_t *)(me + 0x10), part = (*(uint64_t **)(me + 0x28))[6], k = *(uint64_t *)(me + 8), nerve = k && !IsBadReadPtr((void *)k, 32) ? *(uint64_t *)(k + 8) : 0; if (!lay || !part) return;
    void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep);
    for (int i = 0; i < 4; i++) { snprintf(name[i], 12, "ParList0%d", P[i]); v[i][0] = 0; v[i][1] = Y[exit_line][i]; c[0] = lay + 8; c[1] = (uint64_t)name[i]; c[2] = (uint64_t)v[i]; call(c, 0x7000000000ull + 0x630cf0); }
    if (exit_line) { c[0] = part + 8; c[1] = 0x7000000000ull + 0xe87074; c[2] = (uint64_t)T; c[3] = 0; call(c, 0x7000000000ull + 0x6314e0); }
    memcpy(c, keep, sizeof keep); int *at = (int *)(me + 0x1c);
    if (nerve != was) { was = nerve; if (LOG) fprintf(LOG, "menu: nerve %llx, line %d of %d\n", (unsigned long long)nerve, *at, *(int *)(me + 0x18)), fflush(LOG); }
    if (exit_line && *at == 1 && MENU_DECIDE && nerve == 0x7000000000ull + MENU_DECIDE) { *at = 0; want_out = 2; if (LOG) fprintf(LOG, "menu: exit course\n"), fflush(LOG); } }
static void line_text(uint64_t *c) {          /* (menu, line, text): the words are given to lines counted the old way */
    if (!*(uint8_t *)(c[0] + 0x58) && (int)c[1] < 2) exit_row(c, c[0]);
    int i = (int)c[1]; uint64_t part = i >= 0 && i < 6 ? (*(uint64_t **)(c[0] + 0x28))[LINES[(*(uint8_t *)(c[0] + 0x58) ? 0 : 6) + i]] : 0; if (!part) return;
    c[0] = part + 8; c[1] = 0x7000000000ull + 0xe87074; c[3] = 0; ((void (*)(uint64_t *, uint64_t))(B + GUESTCALL))(c, 0x7000000000ull + 0x6314e0); }
static void list(uint64_t *c) {
    static const int T[12] = { 0, 2, 3, 5, 3, 5, 0, 3, 4, 5, 4, 5 }; static int ok; int *t = (int *)(0x7000000000ull + 0xec8270); DWORD o;
    if (!ok) { ok = -1; int h[12]; if (rd((uint64_t)t, h, 48) && !memcmp(h, LINES, 48) && VirtualProtect(t, 48, PAGE_READWRITE, &o)) { memcpy(t, T, 48); VirtualProtect(t, 48, o, &o); ok = 1; } if (LOG) fprintf(LOG, "menu: %s\n", ok > 0 ? "ours" : "another version"); }
    if (ok > 0 && (uint32_t)c[1] == 6) { static const int E[2][6] = { { 0, 3, 4, 5, 4, 5 }, { 0, 6, 3, 4, 5, 5 } }; exit_line = can_exit; if (VirtualProtect(t + 6, 24, PAGE_READWRITE, &o)) memcpy(t + 6, E[exit_line], 24), VirtualProtect(t + 6, 24, o, &o); else exit_line = 0; c[1] = exit_line ? 5 : 4; } list_was(c); }
static void hook_list(void) {
    static const uint8_t A[12] = { 0x55, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x53 }; uint8_t *f, *t; DWORD o; if (!GetModuleHandleW(L"odyssey_game.dll")) return;
    if (!(f = compiled(0x1d6850)) || memcmp(f, A, 12) || !(t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) { if (LOG) fprintf(LOG, "menu: another version\n"); return; }
    uint64_t back = (uint64_t)f + 12, to = (uint64_t)list; memcpy(t, A, 12); memcpy(t + 12, "\xFF\x25\0\0\0\0", 6); memcpy(t + 18, &back, 8); list_was = (void *)t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
    if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); }
    static const uint8_t Q[9] = { 0x55, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48 }; f = compiled(0x1d6b70); to = (uint64_t)line_text; memcpy(j + 2, &to, 8); if (!f || memcmp(f, Q, 9)) { if (LOG) fprintf(LOG, "menu's words: another version\n"); return; }
    if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); } }

/* Odyssey keeps what a kingdom's levels need until another kingdom is flown to, 1024 things at the most: all of Mario 64 is one kingdom, and after eight or ten levels there was room for
   nothing more (a black picture). So whenever one of its levels has been taken down, that store is emptied the way Odyssey does it between two kingdoms, and the next level brings its own */
#define LETGO 0x6a2c90
#define STORE_END 0x6a2df0
#define STORE_NEW 0x6a2d20
static void (*letgo_was)(uint64_t *);
static void letgo(uint64_t *c) {
    int whole = c[0] & 1; letgo_was(c); if (!whole) return;
    if (strncmp((char *)(B + STAGE), "SM64", 4) && strncmp((char *)(B + STAGE), "PeachWorld", 10)) return;
    void (*call)(uint64_t *, uint64_t) = (void *)(B + GUESTCALL); uint64_t keep[31]; memcpy(keep, c, sizeof keep); c[0] = 1; call(c, 0x7000000000ull + STORE_END); c[0] = 1; call(c, 0x7000000000ull + STORE_NEW); memcpy(c, keep, sizeof keep);
    static int k; if (LOG && k++ < 40) fprintf(LOG, "the level's things let go\n"); }
static void hook_letgo(void) {
    static const uint8_t A[15] = { 0x55, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8D, 0x6C, 0x24, 0x20 }; uint8_t *f, *t; DWORD o; if (!GetModuleHandleW(L"odyssey_game.dll")) return;
    if (!(f = compiled(LETGO)) || memcmp(f, A, 15) || !(t = VirtualAlloc(0, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))) { if (LOG) fprintf(LOG, "letting go: another version\n"); return; }
    uint64_t back = (uint64_t)f + 15, to = (uint64_t)letgo; memcpy(t, A, 15); memcpy(t + 15, "\xFF\x25\0\0\0\0", 6); memcpy(t + 21, &back, 8); letgo_was = (void *)t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
    if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); } }

/* (debugging, SM64_TEXDBG: what of a level is set up and what is let go) */
static const uint32_t PR_AT[4] = { 0x746ff0, 0x7470a0, 0x748aa0, 0x6a2c90 }; static void (*pr_was[4])(uint64_t *); static volatile LONG pr_n[4];
static void pr_0(uint64_t *c) { uint64_t r = c[0]; pr_was[0](c); if (c[0] & 1) InterlockedIncrement(pr_n); }
static void pr_1(uint64_t *c) { InterlockedIncrement(pr_n + 1); pr_was[1](c); }
static void pr_cat(uint64_t *c, const char *w) { uint64_t *l = (uint64_t *)c[0]; int *n = (int *)c[0]; fprintf(LOG, "%s %s |", w, *(char **)(c[1] + 8)); for (int i = 0; i < n[4]; i++) { int k = n[3] + i; if (k >= n[2]) k -= n[2]; uint64_t e = ((uint64_t *)l[0])[k]; fprintf(LOG, " %s:%d", *(char **)(e + 8), *(int *)(e + 0xb8)); } fprintf(LOG, " | set up %ld let go %ld\n", pr_n[0], pr_n[1]); fflush(LOG); }
static void pr_2(uint64_t *c) { uint64_t k[2] = { c[0], c[1] }; if (LOG) pr_cat(c, "remove"); pr_was[2](c); if (LOG) fprintf(LOG, "removed: set up %ld let go %ld\n", pr_n[0], pr_n[1]); }
static void pr_3(uint64_t *c) { if (LOG) pr_cat(c, "add"); pr_was[3](c); }
static void hook_probe(void) {
    if (!getenv("SM64_TEXDBG")) return; static const int len[4] = { 13, 13, 12, 0 }; void (*ours[4])(uint64_t *) = { pr_0, pr_1, pr_2, pr_3 }; DWORD o; uint8_t *t = VirtualAlloc(0, 256, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    for (int i = 0; i < 3; i++, t += 64) { uint8_t *f = compiled(PR_AT[i]); if (LOG) { fprintf(LOG, "probe %d:", i); for (int k = 0; f && k < 40; k++) fprintf(LOG, " %02x", f[k]); fprintf(LOG, "\n"); } if (!f || !len[i]) continue;
        uint64_t back = (uint64_t)f + len[i], to = (uint64_t)ours[i]; memcpy(t, f, len[i]); memcpy(t + len[i], "\xFF\x25\0\0\0\0", 6); memcpy(t + len[i] + 6, &back, 8); pr_was[i] = (void *)t; uint8_t j[12] = { 0x48, 0xB8 }; memcpy(j + 2, &to, 8); j[10] = 0xFF; j[11] = 0xE0;
        if (VirtualProtect(f, 12, PAGE_EXECUTE_READWRITE, &o)) { memcpy(f, j, 12); VirtualProtect(f, 12, o, &o); FlushInstructionCache(H, f, 12); } } }
