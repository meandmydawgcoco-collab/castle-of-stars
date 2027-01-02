/* music.h: the original's tunes or their remasters, by level, in place of Odyssey's own (which the launcher sets silent).
 * F7, or MINUS and the right stick pressed together, goes from one to the other; F6 / Shift+F6 changes the volume.
 * music/songs.txt beside the game: per line  <tune> <file> <loop start> <loop end> <remaster's file or -> <start> <end>  */
#define COBJMACROS
#define INITGUID
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mmsystem.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include "flac.h"
typedef struct { char id[4]; char file[2][160]; long a[2], b[2]; short *pcm[2]; long n[2]; int rate[2]; volatile int state[2]; wchar_t own[MAX_PATH]; } Song;
typedef struct { Song *s; int kind; double at; float vol, to; } Voice;
static Song songs[64]; static int nsongs; static wchar_t MDIR[MAX_PATH]; static Voice voice[4]; static CRITICAL_SECTION ML; static int kind, volume = 70, mready; static char wanted[4]; static volatile float duck = 1;
static void *real_(const char *n);
/* Windows' own decoder, looked for only when it is needed: the "N" editions of Windows have none, and linked to it the game did not even start there. SM64_NOMF: as if it were missing */
static HRESULT (WINAPI *mf_start)(ULONG, DWORD), (WINAPI *mf_type)(IMFMediaType **), (WINAPI *mf_reader)(LPCWSTR, IMFAttributes *, IMFSourceReader **);
static BOOL CALLBACK mf_find(INIT_ONCE *o, void *p, void **q) { HMODULE a = getenv("SM64_NOMF") ? 0 : LoadLibraryW(L"mfplat.dll"), b = a ? LoadLibraryW(L"mfreadwrite.dll") : 0;
    if (b) mf_start = (void *)GetProcAddress(a, "MFStartup"), mf_type = (void *)GetProcAddress(a, "MFCreateMediaType"), mf_reader = (void *)GetProcAddress(b, "MFCreateSourceReaderFromURL"); if (!mf_start || !mf_type) mf_reader = 0; if (LOG) fprintf(LOG, "music: %s\n", mf_reader ? "Windows' decoder" : "no decoder in Windows, WAV and FLAC only"); return TRUE; }
static int mf_there(void) { static INIT_ONCE once = INIT_ONCE_STATIC_INIT; InitOnceExecuteOnce(&once, mf_find, 0, 0); return mf_reader != 0; }
static DWORD WINAPI decode(void *p) {                               /* a whole tune into memory, 16 bit stereo */
    Song *s = songs + ((intptr_t)p >> 1); int k = (intptr_t)p & 1; wchar_t f[MAX_PATH]; IMFSourceReader *r = 0; IMFMediaType *t = 0; UINT32 rate = 0; long cap = 1 << 22, n = 0; short *d = malloc(cap * 4);
    if (k && *s->own) wcscpy(f, s->own); else swprintf(f, MAX_PATH, L"%ls\\%hs", MDIR, s->file[k]); CoInitializeEx(0, COINIT_MULTITHREADED); int there = mf_there(); if (there) mf_start(MF_VERSION, MFSTARTUP_LITE);
    if (there && d && SUCCEEDED(mf_reader(f, 0, &r)) && SUCCEEDED(mf_type(&t))) {
        IMFMediaType_SetGUID(t, &MF_MT_MAJOR_TYPE, &MFMediaType_Audio); IMFMediaType_SetGUID(t, &MF_MT_SUBTYPE, &MFAudioFormat_PCM); IMFMediaType_SetUINT32(t, &MF_MT_AUDIO_BITS_PER_SAMPLE, 16); IMFMediaType_SetUINT32(t, &MF_MT_AUDIO_NUM_CHANNELS, 2);
        if (SUCCEEDED(IMFSourceReader_SetCurrentMediaType(r, MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, t))) {
            IMFMediaType_Release(t); t = 0; if (SUCCEEDED(IMFSourceReader_GetCurrentMediaType(r, MF_SOURCE_READER_FIRST_AUDIO_STREAM, &t))) IMFMediaType_GetUINT32(t, &MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate);
            for (;;) { DWORD fl; IMFSample *q = 0; IMFMediaBuffer *b; BYTE *x; DWORD l; fl = 0; if (FAILED(IMFSourceReader_ReadSample(r, MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, 0, &fl, 0, &q)) || (fl & MF_SOURCE_READERF_ENDOFSTREAM) || n > 48000 * 900) { if (q) IMFSample_Release(q); break; } if (!q) continue;          /* (a quarter of an hour at most: it all lies in memory) */
                if (SUCCEEDED(IMFSample_ConvertToContiguousBuffer(q, &b))) { IMFMediaBuffer_Lock(b, &x, 0, &l); if (n + (long)l / 4 > cap) { cap *= 2; short *e = realloc(d, cap * 4); if (!e) break; d = e; } memcpy(d + n * 2, x, l); n += l / 4; IMFMediaBuffer_Unlock(b); IMFMediaBuffer_Release(b); }
                IMFSample_Release(q); }
        }
    }
    if (t) IMFMediaType_Release(t); if (r) IMFSourceReader_Release(r);
    if (!there && !n) { short *e = flac_read(f, &n, &rate, 48000 * 900); if (!e) e = wav_read(f, &n, &rate, 48000 * 900); if (e) free(d), d = e; }
    if (n && rate) { s->pcm[k] = d; s->n[k] = n; s->rate[k] = rate; if (s->b[k] > n) s->b[k] = n; s->state[k] = 2; } else { free(d); s->state[k] = 3; }
    if (LOG) fprintf(LOG, "%d song %s (%d) %ld at %u\n", ticks, s->id, k, n, rate), fflush(LOG);
    return 0;
}
/* the player's own music: the folder "My music" beside the game's "port". A file whose name begins with a tune's number (03 ..., 03-..., 03.mp3) plays in place of that tune, from its beginning to its end and round again.
 * Looked through at the start and whenever the switch is set to it, so new files count without a new start */
static const char *const TUNES[] = { "A star is taken", "Title", "Main theme (Bob-omb Battlefield, Whomps Fortress, Tall Mountain, Tiny-Huge)", "Inside the castle", "Water (Jolly Roger Bay, Dire Dire Docks)", "Hot (Lava Land, Shifting Sand Land)", "Bowser", "Snow (Cool Cool Mountain, Snowmans Land)", "Slide (also Tick Tock Clock, Rainbow Ride)", "Haunted house", "Piranha Plant lullaby", "Underground (Hazy Maze Cave, Wet-Dry World)", "Star select", "Wing and vanish cap", "Metal cap", "Bowser speaks", "The way to Bowser", "High score", "Merry-go-round", "Race fanfare", "A star appears", "Boss", "Key taken", "Endless stairs", "Last Bowser", "Credits", "Puzzle solved", "Toad speaks", "Peach speaks", "Opening", "Last victory", "Ending", "File select", "Lakitu speaks" };
static void own_folder(wchar_t *d) { wcscpy(d, MDIR); wchar_t *e = wcsrchr(d, L'\\'); wcscpy(e ? e + 1 : d, L"My music"); }
static void own_guide(void) {
    wchar_t d[MAX_PATH], p[MAX_PATH]; own_folder(d); CreateDirectoryW(d, 0); swprintf(p, MAX_PATH, L"%ls\\READ ME.txt", d); if (GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES) return; FILE *f = _wfopen(p, L"w"); if (!f) return;
    fputs("Your own music for Castle of Stars\n\n1. Put your music files in this folder (mp3, m4a, wma, flac or wav).\n2. Begin each file's name with the number of the tune it is for, for example \"03 My song.mp3\".\n3. In the game: Settings (minus / View button), \"Music\", \"Your own\". F7 switches too, F6 and Shift+F6 change the volume.\n\nA tune you have no file for keeps the original. Your files stay on your PC.\n\n", f);
    for (int i = 0; i < 34; i++) fprintf(f, "%02X  %s\n", i + 1, TUNES[i]); fclose(f); }
static void own_look(void) {
    static const wchar_t *const KINDS[] = { L".mp3", L".m4a", L".wma", L".flac", L".wav", L".aac" }; wchar_t d[MAX_PATH], p[MAX_PATH]; own_folder(d); if (wcslen(d) > MAX_PATH - 130) return; WIN32_FIND_DATAW w; int found = 0;
    for (int i = 0; i < nsongs; i++) { if (songs[i].state[1]) continue; *songs[i].own = 0; swprintf(p, MAX_PATH, L"%ls\\%hs*", d, songs[i].id); HANDLE h = FindFirstFileW(p, &w); if (h == INVALID_HANDLE_VALUE) continue;
        do { wchar_t c = w.cFileName[2], *e = wcsrchr(w.cFileName, L'.'); int good = 0; if (!e || iswalnum(c) || w.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY || wcslen(w.cFileName) > 120) continue;          /* (not "0345 ...") */
            for (int k = 0; k < 6; k++) good |= !_wcsicmp(e, KINDS[k]); if (good) { swprintf(songs[i].own, MAX_PATH, L"%ls\\%ls", d, w.cFileName); found++; break; } } while (FindNextFileW(h, &w)); FindClose(h); }
    if (LOG) fprintf(LOG, "%d own music: %d files\n", ticks, found), fflush(LOG); }
static Song *song(const char *id) { for (int i = 0; i < nsongs; i++) if (!strcmp(songs[i].id, id)) return &songs[i]; return 0; }
static int ready(Song *s, int *k) {                                 /* the version to play now; a tune without a remaster keeps the original */
    if (*k && !*s->own && !strcmp(s->file[1], "-")) *k = 0;
    if (!s->state[*k]) { s->state[*k] = 1; CloseHandle(CreateThread(0, 0, decode, (void *)(intptr_t)((s - songs) << 1 | *k), 0, 0)); }
    if (s->state[*k] == 3 && *k) { *k = 0; return ready(s, k); }
    return s->state[*k] == 2; }
static void drop(void) { for (int i = 0; i < nsongs; i++) for (int k = 0; k < 2; k++) if (songs[i].state[k] == 2) { int used = !strcmp(songs[i].id, wanted) || !strcmp(songs[i].id, "01"); for (int v = 0; v < 4; v++) if (voice[v].s == &songs[i] && voice[v].kind == k) used = 1; if (!used) { songs[i].state[k] = 0; free(songs[i].pcm[k]); songs[i].pcm[k] = 0; } } }
static void start(const char *id, int once) {                       /* once: a fanfare over the level's own tune */
    Song *s = song(id); int k = kind; if (!s || !ready(s, &k)) return;
    EnterCriticalSection(&ML); int f = once ? 3 : -1;
    if (!once) { for (int i = 0; i < 3; i++) { if (voice[i].s == s && voice[i].kind == k && voice[i].to > 0) { LeaveCriticalSection(&ML); return; } if (voice[i].s) voice[i].to = 0; } for (int i = 0; i < 3; i++) if (!voice[i].s) f = i; }
    if (f >= 0) voice[f] = (Voice){ s, k, 0, 1, 1 };
    LeaveCriticalSection(&ML); }
/* Mario 64's sounds, a sixtieth of a second at a time from the director, who sees to it that there is always a little left */
#define FX 16384
static short fxr[FX][2]; static volatile LONG fxw; static volatile double fxat; static volatile int fxon; static int fxvol = 70, fxdry;          /* (as the tunes: 70 of 100, so the two stand to each other as on his console) */
static void sounds(const short *p, int n) { if (!mready) return; LONG w = fxw; for (int i = 0; i < n; i++) { fxr[(w + i) & (FX - 1)][0] = p[i*2]; fxr[(w + i) & (FX - 1)][1] = p[i*2+1]; } InterlockedExchange(&fxw, w + n); }
static double fx_left(void) { double h = fxw - fxat; return h > 6000 || h < 0 ? 0 : h; }
static void mix_fx(float *out, int n) {
    static float env, last[2]; LONG w = fxw; double have = w - fxat; if (have > 6000 || have < 0) { fxat = w; have = 0; }          /* (first sound, or after a long stop) */
    if (!fxon && have >= 900) fxon = 1; double st = 32000. / 48000;
    for (int j = 0; j < n; j++) { LONG p = (LONG)fxat; if (p + 1 >= w && fxon) { fxon = 0; fxdry++; } env += fxon ? env < 1 ? .01f : 0 : env > 0 ? -.005f : 0; if (env <= 0) { env = 0; if (!fxon) break; }
        float u = fxat - p; for (int c = 0; c < 2; c++) { if (fxon) last[c] = fxr[p & (FX-1)][c] * (1-u) + fxr[(p+1) & (FX-1)][c] * u; out[j*2+c] += last[c] * env * fxvol / 100; } if (fxon) fxat += st; } }
static void mix(short *o, int n) {
    EnterCriticalSection(&ML); float out[2048] = { 0 }, fan[2048] = { 0 };
    for (int i = 0; i < 4; i++) { Voice *v = &voice[i]; if (!v->s) continue; Song *s = v->s; int k = v->kind; double st = s->rate[k] / 48000.; long e = s->b[k] ? s->b[k] : s->n[k], x = s->rate[k] / 40;
        for (int j = 0; j < n; j++) {
            v->vol += v->to > v->vol ? .0002f : v->to < v->vol ? -.00004f : 0; if (v->to <= 0 && v->vol <= .001f) { v->s = 0; break; }
            long p = (long)v->at; if (p >= e - 1) { if (i == 3) { v->s = 0; break; } v->at -= e - 1 - (s->b[k] ? s->a[k] : 0); p = (long)v->at; }
            float u = v->at - p, g = v->vol, w = s->b[k] && p > e - x ? (float)(p - (e - x)) / x : 0;                    /* the last bit runs into what comes before the round's start */
            for (int c = 0; c < 2; c++) { short *d = s->pcm[k]; float a = d[p*2+c] * (1-u) + d[p*2+2+c] * u; if (w > 0) { long q = s->a[k] - (e - p); if (q >= 0) a = a * (1-w) + d[q*2+c] * w; } (i == 3 ? fan : out)[j*2+c] += a * g; }
            v->at += st; }
    }
    LeaveCriticalSection(&ML); static float d = 1; float fx[2048] = { 0 }; mix_fx(fx, n);
    for (int j = 0; j < n; j++) { d += (duck - d) * .0005f; for (int c = 0; c < 2; c++) { float a = (out[j*2+c] * d + fan[j*2+c]) * volume / 100 + fx[j*2+c]; o[j*2+c] = a > 32767 ? 32767 : a < -32768 ? -32768 : (short)a; } } }
/* the way out: Windows asks for a hundredth of a second at a time. Another device chosen, or this one unplugged: begun anew */
static int wasapi(FILE *dump) {
    static const GUID IDC = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } }, IDE = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } },
        IAC = { 0x1CB9AD4C, 0xDBFA, 0x4C32, { 0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2 } }, IRC = { 0xF294ACFC, 0x3146, 0x4483, { 0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2 } };
    IMMDeviceEnumerator *en = 0; int played = 0; CoInitializeEx(0, COINIT_MULTITHREADED); if (FAILED(CoCreateInstance(&IDC, 0, CLSCTX_ALL, &IDE, (void **)&en))) return 0; HANDLE ev = CreateEventW(0, 0, 0, 0);
    for (int none = 0;;) {
        IMMDevice *d = 0; IAudioClient *c = 0; IAudioRenderClient *r = 0; LPWSTR id = 0; UINT32 size = 0; WAVEFORMATEX f = { WAVE_FORMAT_PCM, 2, 48000, 192000, 4, 16, 0 };
        int ok = SUCCEEDED(IMMDeviceEnumerator_GetDefaultAudioEndpoint(en, eRender, eConsole, &d)) && SUCCEEDED(IMMDevice_GetId(d, &id)) && SUCCEEDED(IMMDevice_Activate(d, &IAC, CLSCTX_ALL, 0, (void **)&c))
            && SUCCEEDED(IAudioClient_Initialize(c, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK | 0x80000000 | 0x08000000 /* (Windows makes it the device's own rate) */, 250000, 0, &f, 0)) && SUCCEEDED(IAudioClient_SetEventHandle(c, ev)) && SUCCEEDED(IAudioClient_GetBufferSize(c, &size)) && SUCCEEDED(IAudioClient_GetService(c, &IRC, (void **)&r)) && SUCCEEDED(IAudioClient_Start(c));
        if (ok && !played++ && LOG) fprintf(LOG, "sound: %u samples at a time at most\n", size), fflush(LOG); if (ok) none = 0;
        for (int n = 0, quiet = 0; ok; n++) { UINT32 used; BYTE *b; if (WaitForSingleObject(ev, 200) == WAIT_TIMEOUT) { if (++quiet > 10) { if (LOG) fprintf(LOG, "sound: the device asks for nothing any more, opened anew\n"), fflush(LOG); break; } } else quiet = 0;          /* (after the PC slept) */ if (FAILED(IAudioClient_GetCurrentPadding(c, &used))) break; UINT32 k = size - used; if (k > 1024) k = 1024;
            if (k) { if (FAILED(IAudioRenderClient_GetBuffer(r, k, &b))) break; mix((short *)b, k); if (dump) { fwrite(b, 4, k, dump); memset(b, 0, 4 * k); } IAudioRenderClient_ReleaseBuffer(r, k, 0); }
            if (n % 200 == 199) { IMMDevice *e = 0; LPWSTR i2 = 0; int same = 1; if (SUCCEEDED(IMMDeviceEnumerator_GetDefaultAudioEndpoint(en, eRender, eConsole, &e))) { if (SUCCEEDED(IMMDevice_GetId(e, &i2))) same = !wcscmp(id, i2), CoTaskMemFree(i2); IMMDevice_Release(e); } if (!same) break; } }
        if (r) IAudioRenderClient_Release(r); if (c) { IAudioClient_Stop(c); IAudioClient_Release(c); } if (id) CoTaskMemFree(id); if (d) IMMDevice_Release(d);
        if (!ok) { if (!played && ++none > 2) { IMMDeviceEnumerator_Release(en); CloseHandle(ev); return 0; } Sleep(1000); } } }
static DWORD WINAPI sound(void *x) {
    FILE *dump = getenv("SM64_WAV") ? fopen(getenv("SM64_WAV"), "wb") : 0;                                              /* (tests: listens in, silently) */
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL); if (wasapi(dump)) return 0;          /* (else the old way) */
    MMRESULT (WINAPI *op)(LPHWAVEOUT, UINT, LPCWAVEFORMATEX, DWORD_PTR, DWORD_PTR, DWORD) = real_("waveOutOpen"); MMRESULT (WINAPI *pr)(HWAVEOUT, LPWAVEHDR, UINT) = real_("waveOutPrepareHeader"), (WINAPI *wo)(HWAVEOUT, LPWAVEHDR, UINT) = real_("waveOutWrite");
    static short b[6][1024]; static WAVEHDR h[6]; HWAVEOUT w; HANDLE ev = CreateEventW(0, 0, 0, 0); WAVEFORMATEX f = { WAVE_FORMAT_PCM, 2, 48000, 192000, 4, 16, 0 };
    if (op(&w, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT)) return 1;
    for (int i = 0; i < 6; i++) { h[i].lpData = (char *)b[i]; h[i].dwBufferLength = 2048; pr(w, &h[i], sizeof *h); h[i].dwFlags |= WHDR_DONE; }
    for (;;) { for (int i = 0; i < 6; i++) if (h[i].dwFlags & WHDR_DONE) { mix(b[i], 512); if (dump) { fwrite(b[i], 1, 2048, dump); memset(b[i], 0, 2048); } h[i].dwFlags &= ~WHDR_DONE; wo(w, &h[i], sizeof *h); } WaitForSingleObject(ev, 50); }
}
static void keep(int write) { wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\choice.txt", MDIR); FILE *f = _wfopen(p, write ? L"w" : L"r"); if (!f) return; if (write) fprintf(f, "%d %d\n", kind, volume); else if (fscanf(f, "%d %d", &kind, &volume) != 2) kind = 0, volume = 70; fclose(f); kind &= 1; }
static void music_start(const wchar_t *dir) {
    wcscpy(MDIR, dir); wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\songs.txt", dir); FILE *f = _wfopen(p, L"r"); if (!f) return; Song *s = songs;
    while (nsongs < 64 && fscanf(f, "%3s \"%159[^\"]\" %ld %ld \"%159[^\"]\" %ld %ld", s->id, s->file[0], &s->a[0], &s->b[0], s->file[1], &s->a[1], &s->b[1]) == 7) nsongs++, s++;
    fclose(f); if (!nsongs) return; keep(0); kind = opt(O_MUSIC); own_guide(); own_look(); InitializeCriticalSection(&ML); mready = 1; CloseHandle(CreateThread(0, 0, sound, 0, 0, 0)); }
/* a level's tune, as its script sets it */
static const char *const WHERE[][2] = { { "SM64CastleStage", "04" }, { "SM64SslStage", "06" }, { "SM64DddStage", "05" }, { "SM64BitfsStage", "11" }, { "SM64Bowser2Stage", "07" }, { "SM64VcutmStage", "09" }, { "SM64TotwcStage", "09" }, { "SM64BbhStage", "0A" }, { "SM64SlStage", "08" }, { "SM64WdwStage", "0C" }, { "SM64TtmStage", "03" }, { "SM64ThiStage", "03" }, { "SM64ThiTinyStage", "03" }, { "SM64ThiCaveStage", "0C" }, { "SM64TtcStage", "09" }, { "SM64RrStage", "09" }, { "SM64WmotrStage", "09" }, { "SM64SaStage", "05" }, { "SM64BitsStage", "11" }, { "SM64Bowser3Stage", "19" }, { "SM64TtmSlideStage", "09" }, { "SM64SlIglooStage", "0C" }, { "SM64SslPyramidStage", "0C" }, { "SM64SslEyerokStage", "0C" }, { "SM64BasementStage", "04" }, { "SM64UpstairsStage", "04" }, { "SM64BobStage", "03" }, { "SM64WfStage", "03" }, { "SM64JrbStage", "05" }, { "SM64JrbShipStage", "05" }, { "SM64CcmStage", "08" }, { "SM64CcmSlideStage", "09" }, { "SM64PssStage", "09" }, { "SM64HmcStage", "0C" }, { "SM64CotmcStage", "0C" }, { "SM64LllStage", "06" }, { "SM64LllVolcanoStage", "06" }, { "SM64BitdwStage", "11" }, { "SM64Bowser1Stage", "07" } };
static int pad(void) {                                              /* MINUS and the right stick, through the game's own SDL */
    static void **(*list)(int *); static void *(*get)(unsigned); static char (*btn)(void *, int); static void (*fr)(void *); static int t; if (!t++) { HMODULE m = GetModuleHandleW(L"SDL3.dll"); if (m) { list = (void *)GetProcAddress(m, "SDL_GetGamepads"); get = (void *)GetProcAddress(m, "SDL_GetGamepadFromID"); btn = (void *)GetProcAddress(m, "SDL_GetGamepadButton"); fr = (void *)GetProcAddress(m, "SDL_free"); } }
    if (!list || !get || !btn || !fr) return 0; int n = 0, on = 0; unsigned *l = (unsigned *)list(&n); for (int i = 0; l && i < n; i++) { void *g = get(l[i]); if (g && btn(g, 4) && btn(g, 8)) on = 1; } if (l) fr(l); return on; }
static const char *over_tune;                                       /* a boss's */
static void preload(const char *id) { Song *s = song(id); int k = kind; if (s) ready(s, &k); }
static void music(const char *stage, int his) {                              /* now and then, from the director */
    if (!mready) return; static int was; DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); int mine = pid == GetCurrentProcessId(), now = (mine && GetAsyncKeyState(VK_F7) < 0) | (mine && GetAsyncKeyState(VK_F6) < 0) << 1 | pad();
    const char *flip = getenv("SM64_FLIP"); if (flip && ticks == atoi(flip)) now = 1, ticks++;
    if ((now & 1) && !(was & 1)) { OPT[O_MUSIC].v = !opt(O_MUSIC); opt_save(); }
    if (kind != opt(O_MUSIC)) { kind = opt(O_MUSIC); if (kind) { for (int i = 0; i < nsongs; i++) if (songs[i].state[1] == 3) songs[i].state[1] = 0; own_look(); } if (LOG) fprintf(LOG, "%d music: %s\n", ticks, kind ? "remastered" : "original"), fflush(LOG); }
    if ((now & 2) && !(was & 2)) { volume += GetAsyncKeyState(VK_SHIFT) < 0 ? -10 : 10; volume = volume > 100 ? 100 : volume < 0 ? 0 : volume; keep(1); }
    was = now; const char *t = over_tune; for (unsigned i = 0; !t && i < sizeof WHERE / sizeof *WHERE; i++) if (!strcmp(stage, WHERE[i][0])) t = WHERE[i][1];
    static char id[4]; if (t && his && !over_tune) { snprintf(id, 4, "%02X", his); if (song(id)) t = id; }          /* (what Mario 64 plays now: Koopa's race, a boss, a cap; the list is for when it plays nothing) */
    { static char w[4]; if (t && strcmp(w, t)) { snprintf(w, 4, "%s", t); if (LOG) fprintf(LOG, "%d tune %s in %s, his %02X\n", ticks, t, stage, his), fflush(LOG); } }
    if (ending64) t = 0; preload("01"); if (t) { strcpy(wanted, t); start(t, 0); } else { *wanted = 0; for (int i = 0; i < 3; i++) voice[i].to = 0; }
    static int n; if (!(++n % 64)) { EnterCriticalSection(&ML); drop(); LeaveCriticalSection(&ML); } }
