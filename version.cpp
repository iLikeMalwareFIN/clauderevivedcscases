#include <windows.h>
#include <cstdio>

static HMODULE g_real_version = nullptr;
static HINSTANCE g_self = nullptr;

static FARPROC GetRealProc(const char* name) {
    if (!g_real_version) {
        char sys_dir[MAX_PATH];
        GetSystemDirectoryA(sys_dir, MAX_PATH);
        lstrcatA(sys_dir, "\\version.dll");
        g_real_version = LoadLibraryA(sys_dir);
    }
    return GetProcAddress(g_real_version, name);
}

static void LoadGC() {
    static bool tried = false;
    if (tried) return;
    tried = true;

    char path[MAX_PATH] = { 0 };
    GetModuleFileNameA(g_self, path, MAX_PATH);
    char* slash = strrchr(path, '\\');
    if (slash) *(slash + 1) = '\0';

    char dll_path[MAX_PATH];
    snprintf(dll_path, MAX_PATH, "%scsgo_gc\\csgo_gc.dll", path);

    HMODULE hGC = LoadLibraryA(dll_path);
    DWORD err = GetLastError();

    char log_path[MAX_PATH];
    snprintf(log_path, MAX_PATH, "%sversion_log.txt", path);
    FILE* f = fopen(log_path, "w");
    if (f) {
        fprintf(f, "Target: %s\nHandle: %p\nLastError: %lu\n", dll_path, hGC, err);
        fclose(f);
    }
}

extern "C" {
    BOOL WINAPI Proxy_GetFileVersionInfoA(LPCSTR a, DWORD b, DWORD c, LPVOID d) {
        LoadGC();
        using Fn = BOOL(WINAPI*)(LPCSTR, DWORD, DWORD, LPVOID);
        return reinterpret_cast<Fn>(GetRealProc("GetFileVersionInfoA"))(a, b, c, d);
    }
    int WINAPI Proxy_GetFileVersionInfoByHandle(int a, LPCWSTR b, int c, int d) {
        LoadGC();
        using Fn = int(WINAPI*)(int, LPCWSTR, int, int);
        return reinterpret_cast<Fn>(GetRealProc("GetFileVersionInfoByHandle"))(a, b, c, d);
    }
    BOOL WINAPI Proxy_GetFileVersionInfoExA(DWORD a, LPCSTR b, DWORD c, DWORD d, LPVOID e) {
        LoadGC();
        using Fn = BOOL(WINAPI*)(DWORD, LPCSTR, DWORD, DWORD, LPVOID);
        return reinterpret_cast<Fn>(GetRealProc("GetFileVersionInfoExA"))(a, b, c, d, e);
    }
    BOOL WINAPI Proxy_GetFileVersionInfoExW(DWORD a, LPCWSTR b, DWORD c, DWORD d, LPVOID e) {
        LoadGC();
        using Fn = BOOL(WINAPI*)(DWORD, LPCWSTR, DWORD, DWORD, LPVOID);
        return reinterpret_cast<Fn>(GetRealProc("GetFileVersionInfoExW"))(a, b, c, d, e);
    }
    DWORD WINAPI Proxy_GetFileVersionInfoSizeA(LPCSTR a, LPDWORD b) {
        LoadGC();
        using Fn = DWORD(WINAPI*)(LPCSTR, LPDWORD);
        return reinterpret_cast<Fn>(GetRealProc("GetFileVersionInfoSizeA"))(a, b);
    }
    DWORD WINAPI Proxy_GetFileVersionInfoSizeExA(DWORD a, LPCSTR b, LPDWORD c) {
        LoadGC();
        using Fn = DWORD(WINAPI*)(DWORD, LPCSTR, LPDWORD);
        return reinterpret_cast<Fn>(GetRealProc("GetFileVersionInfoSizeExA"))(a, b, c);
    }
    DWORD WINAPI Proxy_GetFileVersionInfoSizeExW(DWORD a, LPCWSTR b, LPDWORD c) {
        LoadGC();
        using Fn = DWORD(WINAPI*)(DWORD, LPCWSTR, LPDWORD);
        return reinterpret_cast<Fn>(GetRealProc("GetFileVersionInfoSizeExW"))(a, b, c);
    }
    DWORD WINAPI Proxy_GetFileVersionInfoSizeW(LPCWSTR a, LPDWORD b) {
        LoadGC();
        using Fn = DWORD(WINAPI*)(LPCWSTR, LPDWORD);
        return reinterpret_cast<Fn>(GetRealProc("GetFileVersionInfoSizeW"))(a, b);
    }
    BOOL WINAPI Proxy_GetFileVersionInfoW(LPCWSTR a, DWORD b, DWORD c, LPVOID d) {
        LoadGC();
        using Fn = BOOL(WINAPI*)(LPCWSTR, DWORD, DWORD, LPVOID);
        return reinterpret_cast<Fn>(GetRealProc("GetFileVersionInfoW"))(a, b, c, d);
    }
    DWORD WINAPI Proxy_VerFindFileA(DWORD a, LPCSTR b, LPCSTR c, LPCSTR d, LPSTR e, PUINT f, LPSTR g, PUINT h) {
        using Fn = DWORD(WINAPI*)(DWORD, LPCSTR, LPCSTR, LPCSTR, LPSTR, PUINT, LPSTR, PUINT);
        return reinterpret_cast<Fn>(GetRealProc("VerFindFileA"))(a, b, c, d, e, f, g, h);
    }
    DWORD WINAPI Proxy_VerFindFileW(DWORD a, LPCWSTR b, LPCWSTR c, LPCWSTR d, LPWSTR e, PUINT f, LPWSTR g, PUINT h) {
        using Fn = DWORD(WINAPI*)(DWORD, LPCWSTR, LPCWSTR, LPCWSTR, LPWSTR, PUINT, LPWSTR, PUINT);
        return reinterpret_cast<Fn>(GetRealProc("VerFindFileW"))(a, b, c, d, e, f, g, h);
    }
    DWORD WINAPI Proxy_VerInstallFileA(DWORD a, LPCSTR b, LPCSTR c, LPCSTR d, LPCSTR e, LPCSTR f, LPSTR g, PUINT h) {
        using Fn = DWORD(WINAPI*)(DWORD, LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPSTR, PUINT);
        return reinterpret_cast<Fn>(GetRealProc("VerInstallFileA"))(a, b, c, d, e, f, g, h);
    }
    DWORD WINAPI Proxy_VerInstallFileW(DWORD a, LPCWSTR b, LPCWSTR c, LPCWSTR d, LPCWSTR e, LPCWSTR f, LPWSTR g, PUINT h) {
        using Fn = DWORD(WINAPI*)(DWORD, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPWSTR, PUINT);
        return reinterpret_cast<Fn>(GetRealProc("VerInstallFileW"))(a, b, c, d, e, f, g, h);
    }
    DWORD WINAPI Proxy_VerLanguageNameA(DWORD a, LPSTR b, DWORD c) {
        using Fn = DWORD(WINAPI*)(DWORD, LPSTR, DWORD);
        return reinterpret_cast<Fn>(GetRealProc("VerLanguageNameA"))(a, b, c);
    }
    DWORD WINAPI Proxy_VerLanguageNameW(DWORD a, LPWSTR b, DWORD c) {
        using Fn = DWORD(WINAPI*)(DWORD, LPWSTR, DWORD);
        return reinterpret_cast<Fn>(GetRealProc("VerLanguageNameW"))(a, b, c);
    }
    BOOL WINAPI Proxy_VerQueryValueA(LPCVOID a, LPCSTR b, LPVOID* c, PUINT d) {
        using Fn = BOOL(WINAPI*)(LPCVOID, LPCSTR, LPVOID*, PUINT);
        return reinterpret_cast<Fn>(GetRealProc("VerQueryValueA"))(a, b, c, d);
    }
    BOOL WINAPI Proxy_VerQueryValueW(LPCVOID a, LPCWSTR b, LPVOID* c, PUINT d) {
        using Fn = BOOL(WINAPI*)(LPCVOID, LPCWSTR, LPVOID*, PUINT);
        return reinterpret_cast<Fn>(GetRealProc("VerQueryValueW"))(a, b, c, d);
    }
}

#pragma comment(linker, "/export:GetFileVersionInfoA=_Proxy_GetFileVersionInfoA@16")
#pragma comment(linker, "/export:GetFileVersionInfoByHandle=_Proxy_GetFileVersionInfoByHandle@16")
#pragma comment(linker, "/export:GetFileVersionInfoExA=_Proxy_GetFileVersionInfoExA@20")
#pragma comment(linker, "/export:GetFileVersionInfoExW=_Proxy_GetFileVersionInfoExW@20")
#pragma comment(linker, "/export:GetFileVersionInfoSizeA=_Proxy_GetFileVersionInfoSizeA@8")
#pragma comment(linker, "/export:GetFileVersionInfoSizeExA=_Proxy_GetFileVersionInfoSizeExA@12")
#pragma comment(linker, "/export:GetFileVersionInfoSizeExW=_Proxy_GetFileVersionInfoSizeExW@12")
#pragma comment(linker, "/export:GetFileVersionInfoSizeW=_Proxy_GetFileVersionInfoSizeW@8")
#pragma comment(linker, "/export:GetFileVersionInfoW=_Proxy_GetFileVersionInfoW@16")
#pragma comment(linker, "/export:VerFindFileA=_Proxy_VerFindFileA@32")
#pragma comment(linker, "/export:VerFindFileW=_Proxy_VerFindFileW@32")
#pragma comment(linker, "/export:VerInstallFileA=_Proxy_VerInstallFileA@32")
#pragma comment(linker, "/export:VerInstallFileW=_Proxy_VerInstallFileW@32")
#pragma comment(linker, "/export:VerLanguageNameA=_Proxy_VerLanguageNameA@12")
#pragma comment(linker, "/export:VerLanguageNameW=_Proxy_VerLanguageNameW@12")
#pragma comment(linker, "/export:VerQueryValueA=_Proxy_VerQueryValueA@16")
#pragma comment(linker, "/export:VerQueryValueW=_Proxy_VerQueryValueW@16")

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        g_self = hinstDLL;
        DisableThreadLibraryCalls(hinstDLL);
    }
    return TRUE;
}
