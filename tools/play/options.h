/* options.h: every choice the player has, kept in music/../mario64-options.txt as "name value". A new one: one row here, then opt(O_NAME) where it matters.
 * three presets; the numbers are the choice each one makes (just like Mario 64, a little nicer, more like Odyssey) */
#define OPTIONS \
    X(SKY, "sky", "Sky", "Mario 64|Odyssey", 0, 0, 1) \
    X(TREES, "trees", "Trees", "2D (Mario 64)|3D (Odyssey)", 0, 1, 1) \
    X(COINS, "coins", "Coins", "2D (Mario 64)|3D", 0, 1, 1) \
    X(MOVES, "moves", "Mario's moves", "Mario 64|Odyssey", 0, 0, 1) \
    X(SWIM, "swim", "Swimming animation", "Mario 64|Odyssey", 0, 0, 1) \
    X(HUD, "hud", "Health display", "Mario 64|Odyssey", 0, 0, 1) \
    X(SOUND, "sound", "Sound effects", "Mario 64|Odyssey|Both", 0, 0, 1) \
    X(CAMERA, "camera", "Camera", "Mario 64 (Lakitu)|Free (right stick)", 0, 1, 1) \
    X(TALK, "talk", "Speech", "On screen|Skipped", 0, 0, 0) \
    X(TITLE, "title", "Star name at the start", "Shown|Not shown", 0, 0, 0) \
    X(SELECT, "select", "Star select", "Choose a star (Mario 64)|Straight to the next star", 0, 0, 1) \
    X(CAPPY, "cappy", "Cappy's remarks", "None (Mario 64)|Shown (Odyssey)", 0, 0, 1)
enum {
#define X(id, key, label, choices, a, b, c) O_##id,
OPTIONS
#undef X
O_COUNT };
static struct { const char *key, *label, *choices; int preset[3], v; } OPT[] = {
#define X(id, key, label, choices, a, b, c) { key, label, choices, { a, b, c }, a },          /* (from the start: Mario 64's way) */
OPTIONS
#undef X
};
#define opt(o) (OPT[o].v)
static wchar_t opt_file[MAX_PATH];
static int opt_count(int o) { int n = 1; for (const char *p = OPT[o].choices; *p; p++) n += *p == '|'; return n; }
static void opt_set(const char *k, int v) { for (int i = 0; i < O_COUNT; i++) if (!strcmp(k, OPT[i].key) && v >= 0 && v < opt_count(i)) OPT[i].v = v; }
static void opt_load(void) { FILE *f = _wfopen(opt_file, L"r"); char k[40]; int v; if (f) { while (fscanf(f, "%39s %d", k, &v) == 2) opt_set(k, v); fclose(f); }
    const char *e = getenv("SM64_OPT"); if (e) { char b[400]; snprintf(b, 400, "%s", e); for (char *p = strtok(b, ","); p; p = strtok(0, ",")) if (sscanf(p, "%39[^=]=%d", k, &v) == 2) opt_set(k, v); } }
/* the file changed while playing: the new choices count at once */
static void opt_look(void) { static FILETIME was; static int first = 1; WIN32_FILE_ATTRIBUTE_DATA a; if (!GetFileAttributesExW(opt_file, GetFileExInfoStandard, &a)) return; if (!first && CompareFileTime(&a.ftLastWriteTime, &was)) opt_load(); first = 0; was = a.ftLastWriteTime; }
static void __attribute__((unused)) opt_save(void) { FILE *f = _wfopen(opt_file, L"w"); if (f) { for (int i = 0; i < O_COUNT; i++) fprintf(f, "%s %d\n", OPT[i].key, OPT[i].v); fclose(f); } }
