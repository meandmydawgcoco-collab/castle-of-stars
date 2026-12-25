/* Castle of Stars Setup.exe: unpacks the builder that hangs behind this program into a folder next to it, and opens it. Nothing else on the PC is touched. */
#include <windows.h>
#include <compressapi.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdint.h>
static wchar_t H[MAX_PATH], D[MAX_PATH]; static HWND win, bar; static volatile int state; static wchar_t why[400];
static void fail(const wchar_t *t) { if (!state) { swprintf(why, 400, L"%ls", t); state = 2; } }
static void dirs(wchar_t *p) { for (wchar_t *q = p + wcslen(D) + 1; (q = wcschr(q, L'\\')); q++) { *q = 0; CreateDirectoryW(p, 0); *q = L'\\'; } }
/* behind the program: "CASTLE64", the number of blocks, the version; each block: its size packed, its size, its bytes (LZMS). Unpacked it is one line of files: length of the name, size, name, bytes.  The last 8 bytes of the program: where it begins */
static BOOL CALLBACK other(HWND w, LPARAM l) { (void)w; (void)l; return TRUE; }
static HANDLE out = INVALID_HANDLE_VALUE; static uint64_t left; static uint8_t head[2048]; static uint32_t have;
static int put(const uint8_t *b, size_t n) {
    while (n) {
        if (left) { DWORD w, k = left < n ? (DWORD)left : (DWORD)n; if (!WriteFile(out, b, k, &w, 0) || w != k) { fail(L"A file could not be written. Is the drive full?"); return 0; } b += k; n -= k; if (!(left -= k)) CloseHandle(out), out = INVALID_HANDLE_VALUE; continue; }
        uint32_t want = have < 10 ? 10 : 10 + *(uint16_t *)head; if (want > sizeof head) { fail(L"The download is damaged. Please download it again."); return 0; } uint32_t k = want - have; if (k > n) k = (uint32_t)n; memcpy(head + have, b, k); have += k; b += k; n -= k; if (have < 10 || have < 10u + *(uint16_t *)head) continue;
        wchar_t p[MAX_PATH * 2]; int l = swprintf(p, MAX_PATH * 2, L"%ls\\", D), m = MultiByteToWideChar(CP_UTF8, 0, (char *)head + 10, *(uint16_t *)head, p + l, MAX_PATH * 2 - l - 1); p[l + m] = 0; if (wcsstr(p + l, L"..") || wcschr(p + l, L':')) { fail(L"The download is damaged. Please download it again."); return 0; }
        for (wchar_t *q = p; *q; q++) if (*q == L'/') *q = L'\\';
        dirs(p); left = *(uint64_t *)(head + 2); have = 0; out = CreateFileW(p, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (out == INVALID_HANDLE_VALUE) { swprintf(why, 400, L"This file could not be written:\n%ls\n\nIs the builder still open? Or move this program to another folder, for example a new one on your drive.", p); state = 2; return 0; }
        if (!left) CloseHandle(out), out = INVALID_HANDLE_VALUE; }
    return 1; }
static DWORD WINAPI unpack(void *x) {
    HANDLE f = x; uint64_t at; DWORD g; uint32_t n[3]; char mark[8]; DECOMPRESSOR_HANDLE d = 0; LARGE_INTEGER q; q.QuadPart = -8; SetFilePointerEx(f, q, 0, FILE_END); ReadFile(f, &at, 8, &g, 0); q.QuadPart = at; SetFilePointerEx(f, q, 0, FILE_BEGIN);
    if (!ReadFile(f, mark, 8, &g, 0) || memcmp(mark, "CASTLE64", 8) || !ReadFile(f, n, 8, &g, 0) || !CreateDecompressor(COMPRESS_ALGORITHM_LZMS, 0, &d)) { fail(L"The download is damaged. Please download it again."); return 0; }
    uint32_t blocks = n[0]; SendMessageW(bar, PBM_SETRANGE32, 0, blocks);
    for (uint32_t i = 0; i < blocks && !state; i++) { uint32_t z[2]; ReadFile(f, z, 8, &g, 0); uint8_t *a = malloc(z[0]), *b = malloc(z[1]); SIZE_T r = 0;
        if (!a || !b || !ReadFile(f, a, z[0], &g, 0) || g != z[0] || !Decompress(d, a, z[0], b, z[1], &r) || r != z[1]) fail(L"The download is damaged. Please download it again."); else put(b, z[1]); free(a); free(b); PostMessageW(bar, PBM_SETPOS, i + 1, 0); }
    CloseDecompressor(d); if (!state) state = 1; return 0; }
static void go(void) {
    wchar_t c[MAX_PATH * 3]; swprintf(c, MAX_PATH * 3, L"\"%ls\\python\\pythonw.exe\" \"%ls\\tools\\builder\\window.py\"", D, D); SetEnvironmentVariableW(L"CASTLE_HOME", D); SetEnvironmentVariableW(L"PYTHONHOME", 0); SetEnvironmentVariableW(L"PYTHONPATH", 0); SetEnvironmentVariableW(L"PYTHONNOUSERSITE", L"1"); SetEnvironmentVariableW(L"PYTHONDONTWRITEBYTECODE", L"1");
    STARTUPINFOW s = { sizeof s }; PROCESS_INFORMATION p; if (!CreateProcessW(0, c, 0, 0, FALSE, 0, 0, D, &s, &p)) MessageBoxW(0, L"The builder didn't start. Is a virus scanner holding it back?", L"Castle of Stars", MB_ICONERROR); }
int WINAPI wWinMain(HINSTANCE a, HINSTANCE b_, PWSTR c, int d) {
    (void)b_; (void)c; (void)d; (void)other; wchar_t me[MAX_PATH], v[MAX_PATH]; GetModuleFileNameW(0, me, MAX_PATH); wcscpy(H, me); *wcsrchr(H, L'\\') = 0; swprintf(D, MAX_PATH, L"%ls\\Castle of Stars", H);
    HANDLE f = CreateFileW(me, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); uint64_t at; uint32_t ver = 0, old = 1; DWORD g; LARGE_INTEGER q; q.QuadPart = -8; SetFilePointerEx(f, q, 0, FILE_END); ReadFile(f, &at, 8, &g, 0); q.QuadPart = at + 12; SetFilePointerEx(f, q, 0, FILE_BEGIN); ReadFile(f, &ver, 4, &g, 0);
    swprintf(v, MAX_PATH, L"%ls\\unpacked", D); HANDLE k = CreateFileW(v, GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0); if (k != INVALID_HANDLE_VALUE) { ReadFile(k, &old, 4, &g, 0); CloseHandle(k); if (old == ver) { go(); return 0; } }
    if (wcslen(D) > 120) { MessageBoxW(0, L"This folder's path is too long for the build. Please put this program into a shorter one, for example C:\\Games.", L"Castle of Stars", MB_ICONINFORMATION); return 1; }
    if (!CreateDirectoryW(D, 0) && GetLastError() != ERROR_ALREADY_EXISTS) { MessageBoxW(0, L"I can't write into this folder. Please put this program into a folder of its own, for example C:\\Games, and start it there.", L"Castle of Stars", MB_ICONERROR); return 1; }
    InitCommonControls(); int x = GetSystemMetrics(SM_CXSCREEN) / 2 - 220, y = GetSystemMetrics(SM_CYSCREEN) / 2 - 60; win = CreateWindowExW(WS_EX_DLGMODALFRAME, L"#32770", L"Castle of Stars", WS_CAPTION | WS_VISIBLE, x, y, 440, 120, 0, 0, a, 0);
    HWND t = CreateWindowExW(0, L"STATIC", L"Unpacking the builder (once) ...", WS_CHILD | WS_VISIBLE, 18, 14, 390, 20, win, 0, a, 0); SendMessageW(t, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), 0); bar = CreateWindowExW(0, PROGRESS_CLASSW, 0, WS_CHILD | WS_VISIBLE, 18, 40, 390, 20, win, 0, a, 0);
    CreateThread(0, 0, unpack, f, 0, 0); while (!state) { MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } Sleep(15); }
    DestroyWindow(win); if (state == 2) { MessageBoxW(0, why, L"Castle of Stars", MB_ICONERROR); return 1; }
    k = CreateFileW(v, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); WriteFile(k, &ver, 4, &g, 0); CloseHandle(k); go(); return 0; }
