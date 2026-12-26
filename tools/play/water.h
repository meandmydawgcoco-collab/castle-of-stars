/* Water that runs out or rises: what is seen of it goes with Mario 64's own (the copies named sea), but Odyssey's Mario swims wherever Odyssey's own area says water, and that stayed full: he swam on
 * in the dry ship, moat and cellar. An area is found by where it stands (its name, its shape, .., a matrix without a turn over the middle of Mario 64's box), once for each visit and beside the game */
typedef struct { int r; uint64_t at, name, shape; float x, z; } Wet;
static const uint64_t CAMT[] = { CAMTABLES }; static int camt(uint64_t v) { if (v >> 25 != CAMT[0] >> 25) return 0; for (int i = 0; i < 8; i++) if (v == CAMT[i]) return 1; return 0; }
static uint64_t posers[256]; static volatile LONG nposers;          /* (found on the way: Odyssey's cameras, for the hop in Wet-Dry World's tunnel) */
/* ... and all of Odyssey's displays (al::LayoutActor), known by the function they all share, with their names */
static struct { uint64_t p; char name[48]; } LAYS[512]; static volatile LONG nlays;
static int laytable(uint64_t v) { static struct { uint64_t v; int is; } k[4096]; uint64_t same, x; if (v < 0x7001100000ull || v >= 0x7001400000ull || v & 7 || !talk_in) return 0; int h = (int)(v >> 3 & 4095); if (k[h].v == v) return k[h].is; k[h].v = v; k[h].is = rd(talk_in + 8, &same, 8) && rd(same + 8, &same, 8) && rd(v + 8, &x, 8) && x == same; return k[h].is; }
static Wet wets[16]; static volatile LONG nwets, wet_busy; static struct { int r; float x, z; } wet_for[8]; static int nwet_for;
static DWORD WINAPI wet_scan(void *_) { (void)_;
    static uint64_t buf[1 << 17]; ULONGLONG t0 = GetTickCount64(); MEMORY_BASIC_INFORMATION m; LONG n = 0, c = 0, l = 0; nposers = 0; nlays = 0;
    for (uint64_t a = 0x7200000000ull; a < 0x7450000000ull && n < 16 && VirtualQueryEx(H, (void *)a, &m, sizeof m);) {
        uint64_t e = (uint64_t)m.BaseAddress + m.RegionSize; if (e > 0x7450000000ull) e = 0x7450000000ull;
        if (m.State == MEM_COMMIT && (m.Protect & 0xEE) && !(m.Protect & PAGE_GUARD))
            for (uint64_t q = a; q < e; q += sizeof buf - 128) {
                size_t k = e - q < sizeof buf ? e - q : sizeof buf; if (!rd(q, buf, k)) continue;
                for (size_t i = 6; i + 6 <= k / 8; i++) {
                    if (camt(buf[i]) && c < 256) { LONG o = 0; while (o < c && posers[o] != q + i * 8) o++; if (o == c) posers[c++] = q + i * 8; continue; }
                    if (l < 512 && laytable(buf[i])) { uint64_t p = q + i * 8 - 8, w[32]; LONG o = 0; while (o < l && LAYS[o].p != p) o++; if (o == l && rd(p, w, sizeof w)) { LAYS[l].p = p; LAYS[l].name[0] = 0; for (int s = 2; s < 24; s++) { char t[48] = { 0 }; if (w[s] < 0x7000000000ull || w[s] >= 0x7450000000ull || !rd(w[s], t, 47)) continue; int g = 0; while (t[g] && (t[g] >= 32 || t[g] < 0) && g < 47) g++; if (g > 4 && !t[g]) { strcpy(LAYS[l].name, t); break; } } if (!strstr(LAYS[l].name, "バルーン") && !strstr(LAYS[l].name, "パーツ")) l++; } continue; }          /* (not the hundreds of speech bubbles and small parts) */
                    if ((unsigned)buf[i] != 0x3F800000u || (unsigned)(buf[i + 2] >> 32) != 0x3F800000u) continue;
                    float v[12]; memcpy(v, buf + i, 48); if (v[1] != 0 || v[2] != 0 || v[4] != 0 || v[6] != 0 || v[8] != 0 || v[9] != 0 || v[10] != 1) continue;          /* (as numbers: some are -0) */
                    for (int j = 0; j < nwet_for; j++) {
                        if (!(fabsf(v[3] - wet_for[j].x) < 1 && fabsf(v[11] - wet_for[j].z) < 1) ) continue;
                        char nm[32] = { 0 }; rd(buf[i - 4], nm, 31); if (LOG && (fabsf(v[7] - C.sea(wet_for[j].r)) < 1 || !strcmp(nm, "水エリア"))) fprintf(LOG, "area '%s' for water %d at %llx, high %.0f, before it %llx %llx %llx %llx %llx %llx\n", nm, wet_for[j].r, (unsigned long long)(q + i * 8), v[7], (unsigned long long)buf[i - 6], (unsigned long long)buf[i - 5], (unsigned long long)buf[i - 4], (unsigned long long)buf[i - 3], (unsigned long long)buf[i - 2], (unsigned long long)buf[i - 1]);
                        if (!okp(buf[i - 3]) || strcmp(nm, "水エリア") || n >= 16) continue;
                        LONG o = 0; while (o < n && wets[o].at != q + i * 8) o++; if (o == n) wets[n++] = (Wet){ wet_for[j].r, q + i * 8, buf[i - 4], buf[i - 3], v[3], v[11] }; } } }
        a = e; }
    nwets = n; nposers = c; nlays = l; { LONG k = 0; for (LONG i = 0; i < l && k < 14; i++) if (!strncmp(LAYS[i].name, "MoonGet", 7) || !strncmp(LAYS[i].name, "[\xE3\x83\xA9\xE3\x82\xA4\xE3\x83\x95]", 11))          /* (the words, and the health: it slides over the star) */
        dance_says[k++] = LAYS[i].p; ndance = k; } if (LOG && getenv("SM64_LAYS")) for (LONG i = 0; i < l; i++) fprintf(LOG, "display %llx '%s'\n", (unsigned long long)LAYS[i].p, LAYS[i].name); if (LOG) fprintf(LOG, "waters: %ld areas for %d, %ld cameras, %llu ms\n", n, nwet_for, c, GetTickCount64() - t0), fflush(LOG);
    note("%ld water areas for %d, %llu ms\n", n, nwet_for, GetTickCount64() - t0); InterlockedExchange(&wet_busy, 0); return 0; }
static void wet_look(void) {          /* (as a visit begins, and again if nothing was there yet) */
    if (!C.sea || !S || InterlockedCompareExchange(&wet_busy, 1, 0)) return;
    nwets = 0; nwet_for = 0;
    for (int i = 0; i < S->nc && nwet_for < 8; i++) if (S->c[i].dl == -3) { int r = (int)S->c[i].size; if (C.sea(r) < -10999) continue;          /* (the box's corners stand before its height) */
        wet_for[nwet_for].r = r; wet_for[nwet_for].x = (C.sea(r - 4) + C.sea(r - 2)) / 2; wet_for[nwet_for].z = (C.sea(r - 3) + C.sea(r - 1)) / 2; nwet_for++; }
    { static uint64_t of; if (!nwet_for && of == mptr && ndance) { InterlockedExchange(&wet_busy, 0); return; } of = mptr; }          /* (no water here: the displays are found once for each visit) */
    HANDLE t = CreateThread(0, 0, wet_scan, 0, 0, 0);          /* (without water too: for the cameras and the displays) */ if (t) { SetThreadPriority(t, THREAD_PRIORITY_BELOW_NORMAL); CloseHandle(t); } else InterlockedExchange(&wet_busy, 0); }
static void wet_now(void) { if (wet_busy) return;
    for (LONG i = 0; i < nwets; i++) { Wet *w = &wets[i]; uint64_t h[2]; float v[12]; if (!w->at) continue;
        if (!rd(w->at - 32, h, 16) || h[0] != w->name || h[1] != w->shape || !rd(w->at, v, 48) || v[3] != w->x || v[11] != w->z) { w->at = 0; continue; }          /* (the level is gone) */
        { static int n; if (LOG && !(++n % 41)) fprintf(LOG, "water %d: area %.0f, Mario 64's %.0f\n", w->r, v[7], C.sea(w->r)); }
        float y = C.sea(w->r); if (y > -10999 && y != v[7]) wr(w->at + 28, &y, 4); } }
