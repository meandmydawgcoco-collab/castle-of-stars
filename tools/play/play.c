/* Play Mario 64 in Odyssey.exe: starts the port with the mod, its own save and its own settings */
#include <windows.h>
#include <stdio.h>
static wchar_t H[MAX_PATH], I[MAX_PATH];          /* H: where the game is built and saved; I: where this program, its Python and its tools are. The same folder, but not under RecompLauncher (RECOMPLAUNCHER_DATA) */
static wchar_t *at(const wchar_t *p) { static wchar_t b[8][MAX_PATH]; static int i; wchar_t *q = b[i = (i + 1) & 7]; swprintf(q, MAX_PATH, L"%ls\\%ls", H, p); return q; }
static wchar_t *in(const wchar_t *p) { static wchar_t b[4][MAX_PATH]; static int i; wchar_t *q = b[i = (i + 1) & 3]; swprintf(q, MAX_PATH, L"%ls\\%ls", I, p); return q; }
static int there(const wchar_t *p) { return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }
/* A slow start (the graphics driver builds what it needs, above all the first time) is black: after a few seconds a small window says so, until the game says that Mario stands there (director.c, CASTLE_READY) */
static LRESULT CALLBACK says(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_PAINT) { PAINTSTRUCT p; HDC c = BeginPaint(w, &p); RECT r; GetClientRect(w, &r); int k = GetDeviceCaps(c, LOGPIXELSY); HBRUSH g = CreateSolidBrush(RGB(24, 34, 74)); FillRect(c, &r, g); DeleteObject(g); SetBkMode(c, TRANSPARENT); static const wchar_t *const T[] = { L"Castle of Stars", L"Getting the pictures ready. The first start can take a few minutes,", L"later ones are quick. The game appears by itself." };
        for (int i = 0; i < 3; i++) { HFONT f = CreateFontW(-MulDiv(i ? 11 : 18, k, 72), 0, 0, 0, i ? 400 : 700, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"), o = SelectObject(c, f); SetTextColor(c, i ? RGB(235, 238, 250) : RGB(255, 214, 70)); RECT q = r; q.top = MulDiv(i ? 40 + 20 * i : 18, k, 96) ; DrawTextW(c, T[i], -1, &q, DT_CENTER | DT_SINGLELINE | DT_NOPREFIX); SelectObject(c, o); DeleteObject(f); }
        EndPaint(w, &p); return 0; }
    return DefWindowProcW(w, m, a, b); }
static void slow_start(HANDLE game, HANDLE ready, HINSTANCE in) {
    HANDLE h[2] = { ready, game }; if (WaitForMultipleObjects(2, h, FALSE, 8000) != WAIT_TIMEOUT) return;
    SetProcessDPIAware(); WNDCLASSW k = { 0 }; k.lpfnWndProc = says; k.hInstance = in; k.lpszClassName = L"CastleOfStarsReady"; k.hCursor = LoadCursorW(0, IDC_ARROW); RegisterClassW(&k); HDC c = GetDC(0); int z = GetDeviceCaps(c, LOGPIXELSY); ReleaseDC(0, c); int x = MulDiv(520, z, 96), y = MulDiv(118, z, 96);
    HWND w = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, k.lpszClassName, L"Castle of Stars", WS_POPUP, (GetSystemMetrics(SM_CXSCREEN) - x) / 2, (GetSystemMetrics(SM_CYSCREEN) - y) / 2, x, y, 0, 0, in, 0); if (!w) return; ShowWindow(w, SW_SHOWNOACTIVATE);
    for (DWORD t = GetTickCount(); GetTickCount() - t < 600000;) { DWORD r = MsgWaitForMultipleObjects(2, h, FALSE, 1000, QS_ALLINPUT); if (r == WAIT_OBJECT_0 || r == WAIT_OBJECT_0 + 1) break; MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) TranslateMessage(&m), DispatchMessageW(&m); SetWindowPos(w, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }
    DestroyWindow(w); }
/* one of our Python tools; wait: until it is done, its messages go where ours go */
static int tool(const wchar_t *exe, const wchar_t *py, const wchar_t *args, int wait) {
    static wchar_t w[32768]; if (!there(in(exe)) || !there(in(py))) return -1; if (swprintf(w, 32768, L"\"%ls\" -u \"%ls\" %ls", in(exe), in(py), args) < 0) return -1;
    SetEnvironmentVariableW(L"CASTLE_HOME", H); SetEnvironmentVariableW(L"PYTHONHOME", 0); SetEnvironmentVariableW(L"PYTHONPATH", 0); SetEnvironmentVariableW(L"PYTHONUTF8", L"1"); SetEnvironmentVariableW(L"PYTHONDONTWRITEBYTECODE", L"1");
    STARTUPINFOW s = {sizeof s}; PROCESS_INFORMATION p; s.dwFlags = STARTF_USESTDHANDLES; s.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE); s.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    HANDLE j = 0; if (wait) { j = CreateJobObjectW(0, 0); JOBOBJECT_EXTENDED_LIMIT_INFORMATION l = {0}; l.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE; SetInformationJobObject(j, JobObjectExtendedLimitInformation, &l, sizeof l); }          /* (stopped with us) */
    if (!CreateProcessW(0, w, 0, 0, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED, 0, I, &s, &p)) return -1; if (j) AssignProcessToJobObject(j, p.hProcess); ResumeThread(p.hThread); if (!wait) return 0;
    DWORD r = 1; WaitForSingleObject(p.hProcess, INFINITE); GetExitCodeProcess(p.hProcess, &r); return r; }
int WINAPI wWinMain(HINSTANCE a, HINSTANCE b, PWSTR c, int d) {
    GetModuleFileNameW(0, I, MAX_PATH); *wcsrchr(I, L'\\') = 0; DWORD n_ = GetEnvironmentVariableW(L"RECOMPLAUNCHER_DATA", H, MAX_PATH); int led = n_ > 0 && n_ < MAX_PATH; if (!led) wcscpy(H, I); for (wchar_t *q = H; *q; q++) if (*q == L'/') *q = L'\\';
    if (!wcsncmp(c, L"--prepare", 9)) return tool(L"python\\python.exe", L"tools\\builder\\launcher.py", c, 1);
    if (!led && !there(at(L"port\\SuperOdysseyRecomp.exe")) && !tool(L"python\\pythonw.exe", L"tools\\builder\\window.py", L"", 0)) return 0;          /* (not built yet, and nobody else does it: the builder's window) */
    if (!there(at(L"port\\SuperOdysseyRecomp.exe")) || !there(at(L"port\\mods\\SM64InOdyssey\\romfs"))) { MessageBoxW(0, L"The game's folder isn't complete: 'port' with the mod inside should be next to this file.", L"Castle of Stars", MB_ICONERROR); return 1; }
    wchar_t me_[MAX_PATH]; GetModuleFileNameW(0, me_, MAX_PATH); int ask = !_wcsicmp(wcsrchr(me_, L'\\') + 1, L"Choices.exe");          /* the same program under a second name opens the choices */
    if (led && !ask && !there(at(L"port\\mario64-options.txt"))) { SetEnvironmentVariableW(L"CASTLE_STARTED", L"1"); tool(L"python\\pythonw.exe", L"tools\\builder\\choices.py", L"--first", 1); if (!there(at(L"port\\mario64-options.txt"))) return 0; }          /* (the launcher waits for us, so we wait for the choices and go on) */
    if ((ask || !there(at(L"port\\mario64-options.txt"))) && there(at(L"python\\pythonw.exe")) && there(at(L"tools\\builder\\choices.py"))) {
        STARTUPINFOW s = {sizeof s}; PROCESS_INFORMATION p; wchar_t w[MAX_PATH * 3]; swprintf(w, MAX_PATH * 3, L"\"%ls\" \"%ls\"%ls", at(L"python\\pythonw.exe"), at(L"tools\\builder\\choices.py"), ask ? L"" : L" --first");
        SetEnvironmentVariableW(L"CASTLE_HOME", H); SetEnvironmentVariableW(L"PYTHONHOME", 0); SetEnvironmentVariableW(L"PYTHONPATH", 0); if (CreateProcessW(0, w, 0, 0, FALSE, 0, 0, H, &s, &p) || ask) return 0; }
    if (ask) return 1;
    CreateDirectoryW(at(L"save"), 0);
    if (!there(at(L"save\\save_0\\File1.bin"))) {                    /* the first time: a new game */
        CreateDirectoryW(at(L"save\\save_0"), 0); CopyFileW(at(L"tools\\play\\start\\Common.bin"), at(L"save\\save_0\\Common.bin"), TRUE);
        if (!CopyFileW(at(L"tools\\play\\start\\File1.bin"), at(L"save\\save_0\\File1.bin"), TRUE)) { MessageBoxW(0, L"The new game's save couldn't be made.", L"Castle of Stars", MB_ICONERROR); return 1; }
    }
    {   /* Mario 64's music plays instead of Odyssey's (music.h): that one is silent */
        char t[16384] = ""; FILE *f = _wfopen(at(L"save\\settings.ini"), L"rb"); size_t n = f ? fread(t, 1, sizeof t - 1, f) : 0; if (f) fclose(f); t[n] = 0; char *q = strstr(t, "volume_music"), *e = q ? strchr(q, '\n') : 0;
        if ((f = _wfopen(at(L"save\\settings.ini"), L"wb"))) { if (q) fwrite(t, 1, q - t, f); else fwrite(t, 1, n, f); fputs("volume_music = 0\n", f); if (e) fputs(e + 1, f); fclose(f); } }
    SetEnvironmentVariableW(L"ODYSSEY_DATA_ROOT", at(L"port")); SetEnvironmentVariableW(L"ODYSSEY_SAVE_DIR", at(L"save")); SetEnvironmentVariableW(L"ODYSSEY_SETTINGS", at(L"save\\settings.ini"));
    SetEnvironmentVariableW(L"ODYSSEY_EXTENDED_MEMORY", L"1"); SetEnvironmentVariableW(L"ODYSSEY_NO_CONFIG", L"1"); SetEnvironmentVariableW(L"ODYSSEY_NO_UPDATE_CHECK", L"1"); SetEnvironmentVariableW(L"ODYSSEY_PREPARE", L"0");
    HANDLE l = CreateFileW(at(L"save\\last-run.txt"), GENERIC_WRITE, FILE_SHARE_READ, &(SECURITY_ATTRIBUTES){sizeof(SECURITY_ATTRIBUTES), 0, TRUE}, CREATE_ALWAYS, 0, 0);
    wchar_t name[64]; swprintf(name, 64, L"Local\\CastleOfStars-%lu", GetCurrentProcessId()); HANDLE ready = CreateEventW(0, TRUE, FALSE, name); SetEnvironmentVariableW(L"CASTLE_READY", name);
    STARTUPINFOW s = {sizeof s}; PROCESS_INFORMATION p; s.dwFlags = STARTF_USESTDHANDLES; s.hStdOutput = s.hStdError = l; wchar_t cmd[MAX_PATH + 4]; swprintf(cmd, MAX_PATH + 4, L"\"%ls\"", at(L"port\\SuperOdysseyRecomp.exe"));
    if (!CreateProcessW(0, cmd, 0, 0, TRUE, CREATE_NO_WINDOW, 0, at(L"port"), &s, &p)) { MessageBoxW(0, L"The game didn't start.", L"Castle of Stars", MB_ICONERROR); return 1; }
    if (ready) slow_start(p.hProcess, ready, a);
    if (led) { DWORD r = 0; WaitForSingleObject(p.hProcess, INFINITE); GetExitCodeProcess(p.hProcess, &r); return r; }          /* (its play time ends with the game) */
    return 0;
}
