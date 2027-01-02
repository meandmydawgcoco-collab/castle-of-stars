/* options.h: every choice the player has, kept in music/../mario64-options.txt as "name value". A new one: one row here, then opt(O_NAME) where it matters.
 * three presets; the numbers are the choice each one makes (just like Mario 64, a little nicer, more like Odyssey) */
#define OPTIONS \
    X(SKY, "sky", "Sky", "Mario 64|Odyssey", 0, 0, 1) \
    X(TREES, "trees", "Trees", "2D (Mario 64)|3D (Odyssey)", 0, 1, 1) \
    X(COINS, "coins", "Coins", "2D (Mario 64)|3D", 0, 1, 1) \
    X(MOVES, "moves", "Mario's moves", "Mario 64|Odyssey", 0, 0, 1) \
    X(BODY, "body", "Mario's body", "Follows his moves|Always Odyssey's", 0, 0, 1) \
    X(COSTUME, "costume", "Odyssey Mario's outfit (from the next level)", "Mario|Top hat and tails|Caveman|Poncho|Cowboy|Swimwear|Explorer|Scientist|Pilot|Builder|Golfer|Snow suit|Resort|Sailor|Chef|Painter|Samurai|Happi|Space suit|Mario 64|Shop uniform|Boxer shorts|Black suit|Mechanic|Fashionable suit|Pirate|Clown|Football|Classic colours|Skeleton|Luigi|Doctor|Waluigi|Diddy Kong|Wario|Hakama|Bowser's wedding suit|Wedding dress|Wedding tuxedo|Gold Mario|Metal Mario|King|Musician|Sunshine|Knight|Satellaview|Baseball|Racer|Topper|Rango|Hariet|Spewart|Conductor|Zombie|Santa", 0, 0, 0) \
    X(CAP, "cap", "Odyssey Mario's cap (from the next level)", "Goes with the outfit|Mario|Captain|Top hat and tails|Caveman|Poncho|Cowboy|Swimwear|Explorer|Scientist|Pilot|Builder|Golfer|Snow suit|Resort|Sailor|Chef|Painter|Samurai|Happi|Space suit|Mario 64|Shop uniform|Black suit|Mechanic|Fashionable suit|Pirate|Clown|Football|Classic colours|Luigi|Doctor|Waluigi|Diddy Kong|Wario|Bowser's wedding suit|Wedding dress|Wedding tuxedo|Gold Mario|Metal Mario|King|No hat|Musician|Sunshine|Knight|Satellaview|Baseball|Racer|Topper|Rango|Hariet|Spewart|Conductor|Zombie|Santa|8-bit", 0, 0, 0) \
    X(SLIDES, "slides", "Moves on the long slides", "Mario 64|As everywhere else", 0, 0, 0) \
    X(SWIM, "swim", "Swimming animation", "Mario 64|Odyssey", 0, 0, 1) \
    X(FLOAT, "float", "Under water, nothing pressed", "Floats (Mario 64)|Sinks (Odyssey)", 0, 0, 0) \
    X(AIR, "air", "Air under water", "Slowly, one piece at a time (Mario 64)|Odyssey", 0, 0, 1) \
    X(SHADOWS, "shadows", "Shadows", "Round spots (Mario 64)|Cast by the light (Odyssey)", 0, 1, 1) \
    X(BELLY, "belly", "Slopes and sliding with Odyssey's moves", "Odyssey|Mario 64, with belly slides", 1, 1, 1) \
    X(STEER, "steer", "Steering while sliding", "Mario 64|Easier", 0, 1, 1) \
    X(FAR, "far", "Things far away", "Hidden (Mario 64)|Always seen", 1, 1, 1) \
    X(HUD, "hud", "Health display", "Mario 64|Odyssey", 0, 0, 1) \
    X(SOUND, "sound", "Sound effects", "Mario 64|Odyssey|Both", 0, 0, 1) \
    X(MUSIC, "music", "Music", "Mario 64|Your own, from the folder My music", 0, 0, 0) \
    X(CAMERA, "camera", "Camera", "Mario 64 (Lakitu)|Free (right stick)", 0, 1, 1) \
    X(TALK, "talk", "Speech", "On screen|Skipped", 0, 0, 0) \
    X(TITLE, "title", "Star name at the start", "Shown|Not shown", 0, 0, 0) \
    X(SELECT, "select", "Star select", "Choose a star (Mario 64)|Straight to the next star", 0, 0, 1) \
    X(STAY, "stay", "A star was taken", "Back to the castle (Mario 64)|Same level from its start, for the next star|Straight on from where he stands", 0, 0, 2) \
    X(PAGE, "page", "After a star", "Score page (Mario 64)|Straight on", 0, 0, 1) \
    X(DANCE, "dance", "Star pickup", "Mario 64|Odyssey", 0, 0, 1) \
    X(CAPPY, "cappy", "Cappy's remarks", "None (Mario 64)|Shown (Odyssey)", 0, 0, 1) \
    X(THROW, "throw", "Throwing Cappy", "No Cappy (Mario 64)|Yes (Odyssey)", 0, 0, 1) \
    X(HOLD, "hold", "Cappy stays while Y is held", "2 seconds (Odyssey)|6 seconds|As long as held", 1, 1, 1) \
    X(POUND, "pound", "Y after a ground pound", "Throws Cappy (Odyssey)|Rolls, for half a second|Rolls, for a second", 0, 0, 0) \
    X(DIVE, "dive", "Into a painting", "Mario 64: at once|Odyssey: he dives in", 0, 0, 1) \
    X(GUIDE, "guide", "Arrow to the star", "Only in assist mode|Always|Never", 0, 0, 0) \
    X(TEXTURES, "textures", "Textures (from the next start)", "Mario 64|Render96", 0, 0, 0)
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
/* the outfits' own names in Odyssey, in the order of the two lists above */
static const char *const CLOTHES[] = { "Mario", "MarioTailCoat", "MarioPrimitiveMan", "MarioPoncho", "MarioGunman", "MarioSwimwear", "MarioExplorer", "MarioScientist", "MarioPilot", "MarioMaker", "MarioGolf", "MarioSnowSuit", "MarioAloha", "MarioSailor", "MarioCook", "MarioPainter", "MarioArmor", "MarioHappi", "MarioSpaceSuit", "Mario64", "MarioShopman", "MarioUnderwear", "MarioNew3DS", "MarioMechanic", "MarioSuit", "MarioPirate", "MarioClown", "MarioFootball", "MarioColorClassic", "MarioBone", "MarioColorLuigi", "MarioDoctor", "MarioColorWaluigi", "MarioDiddyKong", "MarioColorWario", "MarioHakama", "MarioKoopa", "MarioPeach", "MarioTuxedo", "MarioColorGold", "Mario64Metal", "MarioKing", "MarioBandman", "MarioSunshine", "MarioArmorWestern", "MarioSatellite", "MarioBatter", "MarioRacer", "MarioTopper", "MarioRango", "MarioHariet", "MarioSpewart", "MarioConductor", "MarioZombie", "MarioSanta" };
static const char *const CAPS[] = { "", "Mario", "MarioCaptain", "MarioTailCoat", "MarioPrimitiveMan", "MarioPoncho", "MarioGunman", "MarioSwimwear", "MarioExplorer", "MarioScientist", "MarioPilot", "MarioMaker", "MarioGolf", "MarioSnowSuit", "MarioAloha", "MarioSailor", "MarioCook", "MarioPainter", "MarioArmor", "MarioHappi", "MarioSpaceSuit", "Mario64", "MarioShopman", "MarioNew3DS", "MarioMechanic", "MarioSuit", "MarioPirate", "MarioClown", "MarioFootball", "MarioColorClassic", "MarioColorLuigi", "MarioDoctor", "MarioColorWaluigi", "MarioDiddyKong", "MarioColorWario", "MarioKoopa", "MarioPeach", "MarioTuxedo", "MarioColorGold", "Mario64Metal", "MarioKing", "MarioInvisible", "MarioBandman", "MarioSunshine", "MarioArmorWestern", "MarioSatellite", "MarioBatter", "MarioRacer", "MarioTopper", "MarioRango", "MarioHariet", "MarioSpewart", "MarioConductor", "MarioZombie", "MarioSanta", "MarioDot3d" };
#define opt(o) (OPT[o].v)
#define fun(i) ((i) == O_COSTUME || (i) == O_CAP || (i) == O_MUSIC)          /* (what he wears is no matter of one game's way or the other's: "everything at once" leaves it alone) */
static wchar_t opt_file[MAX_PATH];
static int opt_count(int o) { int n = 1; for (const char *p = OPT[o].choices; *p; p++) n += *p == '|'; return n; }
static void opt_set(const char *k, int v) { for (int i = 0; i < O_COUNT; i++) if (!strcmp(k, OPT[i].key) && v >= 0 && v < opt_count(i)) OPT[i].v = v; }
static void opt_other(void) { const wchar_t *e = _wgetenv(L"CASTLE_OPTIONS"); if (e && *e) wcsncpy(opt_file, e, MAX_PATH - 1); }          /* (the Setup's warm-up has its own: the player's stay untouched whatever happens to it) */
static void opt_load(void) { FILE *f = _wfopen(opt_file, L"r"); char k[40]; int v; if (f) { int told = 0, on_ = 0; while (fscanf(f, "%39s %d", k, &v) == 2) opt_set(k, v), told |= !strcmp(k, "dive"), on_ |= !strcmp(k, "onward"); fclose(f); if (!on_ && OPT[O_MOVES].v && !OPT[O_STAY].v) OPT[O_STAY].v = 2;          /* (Odyssey's way is to stay, since 0.3.15: a file from before says 0 only because it was the one way) */ if (!told) OPT[O_DIVE].v = OPT[O_MOVES].v; }          /* (a file from before there was a dive: whose moves he has decides) */
    const char *e = getenv("SM64_OPT"); if (e) { char b[400]; snprintf(b, 400, "%s", e); for (char *p = strtok(b, ","); p; p = strtok(0, ",")) if (sscanf(p, "%39[^=]=%d", k, &v) == 2) opt_set(k, v); } }
/* the pictures of the player's own Render96 pack are a second mod folder that goes before ours; with a dot in front of its name the port passes it by. Called before the game looks for mods */
static void opt_textures(HINSTANCE me) {
    wchar_t on[MAX_PATH], off[MAX_PATH]; GetModuleFileNameW(me, opt_file, MAX_PATH); wcscpy(wcsrchr(opt_file, L'\\') + 1, L"mario64-options.txt"); opt_other();
    GetModuleFileNameW(me, on, MAX_PATH); wcscpy(wcsrchr(on, L'\\') + 1, L"mods\\SM64-Render96"); GetModuleFileNameW(me, off, MAX_PATH); wcscpy(wcsrchr(off, L'\\') + 1, L"mods\\.SM64-Render96");
    int is_on = GetFileAttributesW(on) != INVALID_FILE_ATTRIBUTES, is_off = GetFileAttributesW(off) != INVALID_FILE_ATTRIBUTES; if (!is_on && !is_off) OPT[O_TEXTURES].choices = "Mario 64 (no Render96 pack added)"; opt_load();
    if (opt(O_TEXTURES) && !is_on && is_off) MoveFileW(off, on); else if (!opt(O_TEXTURES) && is_on && !is_off) MoveFileW(on, off); }
/* the file changed while playing: the new choices count at once */
static void opt_look(void) { static FILETIME was; static int first = 1; WIN32_FILE_ATTRIBUTE_DATA a; if (!GetFileAttributesExW(opt_file, GetFileExInfoStandard, &a)) return; if (!first && CompareFileTime(&a.ftLastWriteTime, &was)) opt_load(); first = 0; was = a.ftLastWriteTime; }
static void opt_save(void) { FILE *f = _wfopen(opt_file, L"w"); if (f) { for (int i = 0; i < O_COUNT; i++) fprintf(f, "%s %d\n", OPT[i].key, OPT[i].v); fprintf(f, "onward 1\n"); fclose(f); } }
