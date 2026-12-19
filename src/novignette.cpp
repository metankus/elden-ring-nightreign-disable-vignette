// NightreignNoVignette: me3 native DLL for ELDEN RING NIGHTREIGN that removes the vignette (darkened screen corners).
// Once per frame the engine copies the blended tone-map settings to the renderer; the first copied vignette value is
// its strength ("Vignetting Power"): mov eax,[rdx+60h] / mov [rcx+178h],eax. We turn the load into xor eax,eax,
// so the strength is always 0, the engine's own default. Found by signature; not found = log line, game untouched.
#include <windows.h>
#include <stdio.h>
#include <share.h>
#include <stdarg.h>
#include <string.h>

static const BYTE SIG[] = { 0x8B,0x42,0x60, 0x89,0x81,0x78,0x01,0x00,0x00,     // power  -> renderer+178h
                            0x8B,0x42,0x64, 0x89,0x81,0x7C,0x01,0x00,0x00,     // range  -> +17Ch
                            0x8B,0x42,0x68, 0x89,0x81,0x80,0x01,0x00,0x00 };   // shape  -> +180h
static const BYTE OFF[3] = { 0x31,0xC0,0x90 };                                 // xor eax,eax / nop
static char g_dir[MAX_PATH];
static FILE *g_log;
static BYTE *g_site;

static void Log(const char *f, ...) {
    if (!g_log) return;
    SYSTEMTIME t; GetLocalTime(&t);
    fprintf(g_log, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_list a; va_start(a, f); vfprintf(g_log, f, a); va_end(a);
    fputc('\n', g_log); fflush(g_log);
}

// Counts matches in the module's readable executable sections; *site = the first one.
static int Find(HMODULE mod, BYTE **site) {
    int hits = 0;
    __try {
        BYTE *b = (BYTE *)mod;
        auto *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
        auto *s = IMAGE_FIRST_SECTION(nt);
        for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
            if (!(s[i].Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
            BYTE *p = b + s[i].VirtualAddress, *end = p + s[i].Misc.VirtualSize;
            while (p < end) {
                MEMORY_BASIC_INFORMATION m;
                if (!VirtualQuery(p, &m, sizeof(m))) break;
                BYTE *e = (BYTE *)m.BaseAddress + m.RegionSize; if (e > end) e = end;
                const DWORD readable = PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY | PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY;
                if (m.State == MEM_COMMIT && (m.Protect & readable) && !(m.Protect & PAGE_GUARD))
                    for (BYTE *q = p; q + sizeof(SIG) <= e && (q = (BYTE *)memchr(q, SIG[0], e - q - sizeof(SIG) + 1)) != NULL; q++)
                        if (!memcmp(q, SIG, sizeof(SIG))) { if (!hits++) *site = q; }
                p = e;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
    return hits;
}

static bool IsOff() { return !memcmp(g_site, OFF, 3); }

// The 3 bytes are swapped in one atomic 8-byte write, so the render thread never sees half an instruction.
static bool Write(bool off) {
    if (!g_site || memcmp(g_site + 3, SIG + 3, sizeof(SIG) - 3) || (memcmp(g_site, SIG, 3) && !IsOff())) return false;
    size_t k = (size_t)g_site & 7; LONG64 volatile *q = (LONG64 volatile *)(g_site - k);
    if (k > 5) return false;
    MEMORY_BASIC_INFORMATION m; DWORD old = 0;
    if (!VirtualQuery(g_site, &m, sizeof(m))) return false;
    bool writable = (m.Protect & (PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;      // me3 leaves the code RWX
    if (!writable && !VirtualProtect((void *)q, 8, PAGE_EXECUTE_READWRITE, &old)) return false;
    bool ok = false;
    __try {
        LONG64 a = *q, n = a; memcpy((BYTE *)&n + k, off ? OFF : SIG, 3);
        ok = InterlockedCompareExchange64(q, n, a) == a;
    } __except (EXCEPTION_EXECUTE_HANDLER) { ok = false; }
    if (!writable) VirtualProtect((void *)q, 8, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)q, 8);
    return ok;
}

static bool Attach(HMODULE mod) {
    BYTE *s = NULL; int n = Find(mod, &s);
    if (n != 1) return false;
    g_site = s; return true;
}
static bool GameInFront() { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); return pid == GetCurrentProcessId(); }

static DWORD WINAPI Main(LPVOID) {
    char path[MAX_PATH]; snprintf(path, sizeof(path), "%s\\NightreignNoVignette.log", g_dir);
    g_log = _fsopen(path, "w", _SH_DENYWR);
    Log("NightreignNoVignette 1.0.0, pid %lu", GetCurrentProcessId());
    HMODULE game = GetModuleHandleA(NULL);
    for (int i = 0; i < 20 && !g_site; i++) { Sleep(i ? 1000 : 2000); Attach(game); }          // after me3 prepared the code
    if (!g_site) { Log("vignette code not found (new game version?), nothing changed"); return 0; }
    bool off = true, down = false, failed = false; ULONGLONG next = 0;
    for (;;) {
        bool key = (GetAsyncKeyState(VK_F9) & 0x8000) && (GetAsyncKeyState(VK_CONTROL) & 0x8000);
        if (key && !down && GameInFront()) { off = !off; next = 0; failed = false; Beep(off ? 1200 : 500, 120); }
        down = key;
        if (!failed && GetTickCount64() >= next) {
            next = GetTickCount64() + 5000;
            if (IsOff() != off) {
                bool ok = Write(off); failed = !ok;
                Log("vignette %s at nightreign.exe+0x%llx: %s", off ? "removed" : "restored", (unsigned long long)(g_site - (BYTE *)game), ok ? "ok" : "FAILED, game code not as expected");
            }
        }
        Sleep(50);
    }
}

// Test host only: work on another module (the real exe mapped as data).
extern "C" __declspec(dllexport) BYTE *NoVignette_Attach(HMODULE m) { g_site = NULL; return Attach(m) ? g_site : NULL; }
extern "C" __declspec(dllexport) int NoVignette_Set(int off) { return Write(off != 0); }

BOOL WINAPI DllMain(HMODULE self, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(self);
    char exe[MAX_PATH]; GetModuleFileNameA(NULL, exe, MAX_PATH);
    const char *n = strrchr(exe, '\\');
    if (_stricmp(n ? n + 1 : exe, "nightreign.exe")) return TRUE;          // only inside the game
    char m[64]; snprintf(m, sizeof(m), "NightreignNoVignette_%lu", GetCurrentProcessId());
    CreateMutexA(NULL, FALSE, m);
    if (GetLastError() == ERROR_ALREADY_EXISTS) return TRUE;               // listed twice in the profile
    GetModuleFileNameA(self, g_dir, MAX_PATH);
    char *e = strrchr(g_dir, '\\'); if (e) *e = 0;
    HANDLE t = CreateThread(NULL, 0, Main, NULL, 0, NULL); if (t) CloseHandle(t);
    return TRUE;
}
