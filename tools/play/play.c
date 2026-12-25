/* Play Mario 64 in Odyssey.exe: starts the port with the mod, its own save and its own settings */
#include <windows.h>
#include <stdio.h>
static wchar_t H[MAX_PATH];
static wchar_t *at(const wchar_t *p) { static wchar_t b[8][MAX_PATH]; static int i; wchar_t *q = b[i = (i + 1) & 7]; swprintf(q, MAX_PATH, L"%ls\\%ls", H, p); return q; }
static int there(const wchar_t *p) { return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }
int WINAPI wWinMain(HINSTANCE a, HINSTANCE b, PWSTR c, int d) {
    GetModuleFileNameW(0, H, MAX_PATH); *wcsrchr(H, L'\\') = 0;
    if (!there(at(L"port\\SuperOdysseyRecomp.exe")) || !there(at(L"port\\mods\\SM64InOdyssey\\romfs"))) { MessageBoxW(0, L"The game's folder isn't complete: 'port' with the mod inside should be next to this file.", L"Castle of Stars", MB_ICONERROR); return 1; }
    wchar_t me_[MAX_PATH]; GetModuleFileNameW(0, me_, MAX_PATH); int ask = !_wcsicmp(wcsrchr(me_, L'\\') + 1, L"Choices.exe");          /* the same program under a second name opens the choices */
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
    STARTUPINFOW s = {sizeof s}; PROCESS_INFORMATION p; s.dwFlags = STARTF_USESTDHANDLES; s.hStdOutput = s.hStdError = l; wchar_t cmd[MAX_PATH + 4]; swprintf(cmd, MAX_PATH + 4, L"\"%ls\"", at(L"port\\SuperOdysseyRecomp.exe"));
    if (!CreateProcessW(0, cmd, 0, 0, TRUE, CREATE_NO_WINDOW, 0, at(L"port"), &s, &p)) { MessageBoxW(0, L"The game didn't start.", L"Castle of Stars", MB_ICONERROR); return 1; }
    return 0;
}
