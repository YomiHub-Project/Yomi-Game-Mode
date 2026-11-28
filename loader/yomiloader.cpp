// Yomi-Game Mod Launcher - elevated 3Dmigoto loader (owner: Antigravity).
// Pure Win32 C++17 without <string>/<vector> to keep YomiLoader64.exe tiny (< 80 KB).
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef WINVER
#define WINVER 0x0601
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <stdarg.h>
#include <wchar.h>

namespace {

HANDLE g_logFile = INVALID_HANDLE_VALUE;

wchar_t* WHeapAlloc(size_t count) {
    return static_cast<wchar_t*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, count * sizeof(wchar_t)));
}

void WFree(void* p) {
    if (p) HeapFree(GetProcessHeap(), 0, p);
}

bool IsEmpty(const wchar_t* s) {
    return !s || !s[0];
}

const wchar_t* SafeStr(const wchar_t* s) {
    return s ? s : L"";
}

wchar_t* ParentOfAlloc(const wchar_t* path) {
    if (IsEmpty(path)) return nullptr;
    const wchar_t* lastSlash = nullptr;
    for (const wchar_t* p = path; *p; ++p) {
        if (*p == L'\\' || *p == L'/') lastSlash = p;
    }
    if (!lastSlash) return nullptr;

    size_t len = static_cast<size_t>(lastSlash - path);
    if (len == 2 && path[1] == L':') {
        len = 3;
    } else if (len == 0) {
        len = 1;
    }
    wchar_t* out = WHeapAlloc(len + 1);
    if (!out) return nullptr;
    wmemcpy(out, path, len);
    out[len] = L'\0';
    return out;
}

const wchar_t* BaseNameOf(const wchar_t* path) {
    if (IsEmpty(path)) return L"";
    const wchar_t* base = path;
    for (const wchar_t* p = path; *p; ++p) {
        if (*p == L'\\' || *p == L'/') base = p + 1;
    }
    return base;
}

void EnsureDirRecursive(const wchar_t* dir) {
    if (IsEmpty(dir)) return;
    DWORD attr = GetFileAttributesW(dir);
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
        return;
    }
    size_t len = wcslen(dir);
    if (len <= 3 && len >= 2 && dir[1] == L':') {
        return;
    }
    wchar_t* parent = ParentOfAlloc(dir);
    if (parent && wcscmp(parent, dir) != 0) {
        EnsureDirRecursive(parent);
    }
    WFree(parent);
    CreateDirectoryW(dir, nullptr);
}

void OpenLogFile(const wchar_t* logPath) {
    if (IsEmpty(logPath)) return;
    wchar_t* parent = ParentOfAlloc(logPath);
    if (parent) {
        EnsureDirRecursive(parent);
        WFree(parent);
    }
    g_logFile = CreateFileW(
        logPath,
        GENERIC_WRITE,
        FILE_SHARE_READ,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);
}

void CloseLogFile() {
    if (g_logFile != INVALID_HANDLE_VALUE) {
        FlushFileBuffers(g_logFile);
        CloseHandle(g_logFile);
        g_logFile = INVALID_HANDLE_VALUE;
    }
}

void WriteUtf8Line(const wchar_t* line, size_t wcharCount) {
    if (g_logFile == INVALID_HANDLE_VALUE || !line || wcharCount == 0) return;
    int needed = WideCharToMultiByte(CP_UTF8, 0, line, static_cast<int>(wcharCount),
                                     nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return;

    char stackBuf[4096];
    char* utf8 = (needed <= static_cast<int>(sizeof(stackBuf)))
        ? stackBuf
        : static_cast<char*>(HeapAlloc(GetProcessHeap(), 0, static_cast<size_t>(needed)));
    if (!utf8) return;

    WideCharToMultiByte(CP_UTF8, 0, line, static_cast<int>(wcharCount),
                        utf8, needed, nullptr, nullptr);
    DWORD written = 0;
    WriteFile(g_logFile, utf8, static_cast<DWORD>(needed), &written, nullptr);
    FlushFileBuffers(g_logFile);

    if (utf8 != stackBuf) {
        HeapFree(GetProcessHeap(), 0, utf8);
    }
}

void LogFmt(const wchar_t* fmt, ...) {
    if (g_logFile == INVALID_HANDLE_VALUE || !fmt) return;

    SYSTEMTIME st = {};
    GetLocalTime(&st);

    wchar_t stackBuf[2048];
    const size_t cap = sizeof(stackBuf) / sizeof(stackBuf[0]);
    int prefixLen = swprintf(stackBuf, cap, L"[%04u-%02u-%02u %02u:%02u:%02u] ",
                             st.wYear, st.wMonth, st.wDay,
                             st.wHour, st.wMinute, st.wSecond);
    if (prefixLen < 0) prefixLen = 0;

    va_list ap;
    va_start(ap, fmt);
    int msgLen = vswprintf(stackBuf + prefixLen, cap - static_cast<size_t>(prefixLen) - 3, fmt, ap);
    va_end(ap);

    size_t totalLen = static_cast<size_t>(prefixLen);
    if (msgLen >= 0) {
        totalLen += static_cast<size_t>(msgLen);
    } else {
        stackBuf[cap - 3] = L'\0';
        totalLen = wcslen(stackBuf);
    }
    stackBuf[totalLen++] = L'\r';
    stackBuf[totalLen++] = L'\n';
    stackBuf[totalLen] = L'\0';

    WriteUtf8Line(stackBuf, totalLen);
}

void FormatWin32Error(DWORD err, wchar_t* out, size_t cap) {
    if (!out || cap == 0) return;
    if (err == 0) {
        swprintf(out, cap, L"0");
        return;
    }

    LPWSTR buf = nullptr;
    DWORD len = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        err,
        0,
        reinterpret_cast<LPWSTR>(&buf),
        0,
        nullptr);

    if (len > 0 && buf) {
        while (len > 0 && (buf[len - 1] == L'\r' || buf[len - 1] == L'\n' || buf[len - 1] == L' ')) {
            buf[--len] = L'\0';
        }
        if (len > 0) {
            swprintf(out, cap, L"%lu (%ls)", err, buf);
        } else {
            swprintf(out, cap, L"%lu", err);
        }
    } else {
        swprintf(out, cap, L"%lu", err);
    }

    if (buf) LocalFree(buf);
}

bool FileExists(const wchar_t* path) {
    if (IsEmpty(path)) return false;
    DWORD attr = GetFileAttributesW(path);
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool LaunchExe(const wchar_t* exe, const wchar_t* args, DWORD& outErr) {
    outErr = 0;
    if (!FileExists(exe)) {
        outErr = ERROR_FILE_NOT_FOUND;
        LogFmt(L"ERROR: Game executable does not exist: %ls", SafeStr(exe));
        return false;
    }

    wchar_t* workDir = ParentOfAlloc(exe);
    SHELLEXECUTEINFOW sei = {};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
    sei.lpVerb = nullptr;
    sei.lpFile = exe;
    sei.lpParameters = IsEmpty(args) ? nullptr : args;
    sei.lpDirectory = IsEmpty(workDir) ? nullptr : workDir;
    sei.nShow = SW_SHOWNORMAL;

    LogFmt(L"Launching game: exe=\"%ls\" workDir=\"%ls\" args=\"%ls\"",
           SafeStr(exe), SafeStr(workDir), SafeStr(args));
    BOOL ok = ShellExecuteExW(&sei);
    WFree(workDir);

    if (!ok) {
        outErr = GetLastError();
        wchar_t errBuf[512];
        FormatWin32Error(outErr, errBuf, 512);
        LogFmt(L"ERROR: ShellExecuteExW failed: %ls", errBuf);
        return false;
    }

    if (sei.hProcess) {
        DWORD launchedPid = GetProcessId(sei.hProcess);
        LogFmt(L"ShellExecuteExW succeeded, initial process PID=%lu", launchedPid);
        CloseHandle(sei.hProcess);
    } else {
        LogFmt(L"ShellExecuteExW succeeded (no process handle returned)");
    }
    return true;
}

DWORD FindProcessByName(const wchar_t* procName) {
    if (IsEmpty(procName)) return 0;
    const wchar_t* target = BaseNameOf(procName);
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32W pe = {};
    pe.dwSize = sizeof(pe);
    DWORD foundPid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, target) == 0) {
                foundPid = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }

    CloseHandle(snap);
    return foundPid;
}

void PumpMessages() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

struct LoaderArgs {
    const wchar_t* mode = nullptr;
    const wchar_t* exe = nullptr;
    const wchar_t* process = nullptr;
    const wchar_t* dll = nullptr;
    const wchar_t* loader = nullptr;
    const wchar_t* args = nullptr;
    const wchar_t* log = nullptr;
};

LPWSTR* ParseCli(LoaderArgs& out) {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return nullptr;

    for (int i = 1; i + 1 < argc; ++i) {
        const wchar_t* k = argv[i];
        if (wcscmp(k, L"--mode") == 0) {
            out.mode = argv[++i];
        } else if (wcscmp(k, L"--exe") == 0 || wcscmp(k, L"--game") == 0) {
            out.exe = argv[++i];
        } else if (wcscmp(k, L"--process") == 0) {
            out.process = argv[++i];
        } else if (wcscmp(k, L"--dll") == 0) {
            out.dll = argv[++i];
        } else if (wcscmp(k, L"--loader") == 0) {
            out.loader = argv[++i];
        } else if (wcscmp(k, L"--args") == 0) {
            out.args = argv[++i];
        } else if (wcscmp(k, L"--log") == 0) {
            out.log = argv[++i];
        }
    }
    return argv;
}

int RunHookMode(const LoaderArgs& cfg) {
    if (IsEmpty(cfg.loader) || IsEmpty(cfg.dll) || IsEmpty(cfg.exe) || IsEmpty(cfg.process)) {
        LogFmt(L"ERROR: hook mode missing required arguments (--loader/--dll/--exe/--process)");
        return 2;
    }
    if (!FileExists(cfg.loader)) {
        LogFmt(L"ERROR: 3dmloader DLL not found: %ls", cfg.loader);
        return 2;
    }
    if (!FileExists(cfg.dll)) {
        LogFmt(L"ERROR: d3d11 DLL not found: %ls", cfg.dll);
        return 2;
    }

    HMODULE hLoader = LoadLibraryW(cfg.loader);
    if (!hLoader) {
        wchar_t errBuf[512];
        FormatWin32Error(GetLastError(), errBuf, 512);
        LogFmt(L"ERROR: LoadLibraryW failed for loader \"%ls\": %ls", cfg.loader, errBuf);
        return 2;
    }

    using FnHookLibrary = int (*)(LPCWSTR, HHOOK*, HANDLE*);
    using FnWaitForInjection = int (*)(LPCWSTR, LPCWSTR, int);
    using FnUnhookLibrary = void (*)(HHOOK*, HANDLE*);

    auto fnHook = reinterpret_cast<FnHookLibrary>(reinterpret_cast<void*>(GetProcAddress(hLoader, "HookLibrary")));
    auto fnWait = reinterpret_cast<FnWaitForInjection>(reinterpret_cast<void*>(GetProcAddress(hLoader, "WaitForInjection")));
    auto fnUnhook = reinterpret_cast<FnUnhookLibrary>(reinterpret_cast<void*>(GetProcAddress(hLoader, "UnhookLibrary")));

    if (!fnHook || !fnWait || !fnUnhook) {
        wchar_t errBuf[512];
        FormatWin32Error(GetLastError(), errBuf, 512);
        LogFmt(L"ERROR: Failed to resolve exports from 3dmloader.dll (HookLibrary=%ls, WaitForInjection=%ls, UnhookLibrary=%ls): %ls",
               fnHook ? L"ok" : L"null",
               fnWait ? L"ok" : L"null",
               fnUnhook ? L"ok" : L"null",
               errBuf);
        FreeLibrary(hLoader);
        return 2;
    }

    HHOOK hHook = nullptr;
    HANDLE hMutex = nullptr;
    LogFmt(L"Calling HookLibrary(dll=\"%ls\")", cfg.dll);
    int hookRc = fnHook(cfg.dll, &hHook, &hMutex);
    if (hookRc != 0) {
        wchar_t errBuf[512];
        FormatWin32Error(GetLastError(), errBuf, 512);
        LogFmt(L"ERROR: HookLibrary failed with code=%d (XXMI codes: 100/200/300/400), lastError=%ls",
               hookRc, errBuf);
        FreeLibrary(hLoader);
        return 2;
    }
    LogFmt(L"HookLibrary succeeded");

    DWORD launchErr = 0;
    if (!LaunchExe(cfg.exe, cfg.args, launchErr)) {
        LogFmt(L"Unhooking after launch failure");
        fnUnhook(&hHook, &hMutex);
        FreeLibrary(hLoader);
        return 3;
    }

    LogFmt(L"Calling WaitForInjection(process=\"%ls\", timeout=60s)", cfg.process);
    int waitRc = fnWait(cfg.dll, cfg.process, 60);

    LogFmt(L"Calling UnhookLibrary");
    fnUnhook(&hHook, &hMutex);
    FreeLibrary(hLoader);

    if (waitRc != 0) {
        LogFmt(L"ERROR: WaitForInjection failed/timed out with code=%d", waitRc);
        return 4;
    }

    LogFmt(L"Hook injection succeeded");
    return 0;
}

int RunDirectMode(const LoaderArgs& cfg) {
    if (IsEmpty(cfg.loader) || IsEmpty(cfg.dll) || IsEmpty(cfg.exe) || IsEmpty(cfg.process)) {
        LogFmt(L"ERROR: direct mode missing required arguments (--loader/--dll/--exe/--process)");
        return 2;
    }
    if (!FileExists(cfg.loader)) {
        LogFmt(L"ERROR: 3dmloader DLL not found: %ls", cfg.loader);
        return 2;
    }
    if (!FileExists(cfg.dll)) {
        LogFmt(L"ERROR: d3d11 DLL not found: %ls", cfg.dll);
        return 2;
    }

    HMODULE hLoader = LoadLibraryW(cfg.loader);
    if (!hLoader) {
        wchar_t errBuf[512];
        FormatWin32Error(GetLastError(), errBuf, 512);
        LogFmt(L"ERROR: LoadLibraryW failed for loader \"%ls\": %ls", cfg.loader, errBuf);
        return 2;
    }

    using FnInject = int (*)(DWORD, LPCWSTR, int);
    auto fnInject = reinterpret_cast<FnInject>(reinterpret_cast<void*>(GetProcAddress(hLoader, "Inject")));
    if (!fnInject) {
        wchar_t errBuf[512];
        FormatWin32Error(GetLastError(), errBuf, 512);
        LogFmt(L"ERROR: Failed to resolve Inject export from 3dmloader.dll: %ls", errBuf);
        FreeLibrary(hLoader);
        return 2;
    }

    DWORD launchErr = 0;
    if (!LaunchExe(cfg.exe, cfg.args, launchErr)) {
        FreeLibrary(hLoader);
        return 3;
    }

    LogFmt(L"Polling for process \"%ls\" (up to 60s)...", cfg.process);
    DWORD pid = 0;
    const ULONGLONG startTick = GetTickCount64();
    while (GetTickCount64() - startTick < 60000ULL) {
        pid = FindProcessByName(cfg.process);
        if (pid != 0) break;
        Sleep(100);
    }

    if (pid == 0) {
        LogFmt(L"ERROR: Timed out after 60s waiting for process \"%ls\"", cfg.process);
        FreeLibrary(hLoader);
        return 4;
    }

    LogFmt(L"Found target process \"%ls\" PID=%lu, calling Inject(timeout=30s)", cfg.process, pid);
    int injectRc = fnInject(pid, cfg.dll, 30);
    FreeLibrary(hLoader);

    if (injectRc != 0) {
        LogFmt(L"ERROR: Inject failed with code=%d", injectRc);
        return 4;
    }

    LogFmt(L"Direct injection succeeded");
    return 0;
}

int RunCbtMode(const LoaderArgs& cfg) {
    if (IsEmpty(cfg.dll) || IsEmpty(cfg.exe) || IsEmpty(cfg.process)) {
        LogFmt(L"ERROR: cbt mode missing required arguments (--dll/--exe/--process)");
        return 2;
    }
    if (!FileExists(cfg.dll)) {
        LogFmt(L"ERROR: d3d11 DLL not found: %ls", cfg.dll);
        return 2;
    }

    HMODULE hDll = LoadLibraryW(cfg.dll);
    if (!hDll) {
        wchar_t errBuf[512];
        FormatWin32Error(GetLastError(), errBuf, 512);
        LogFmt(L"ERROR: LoadLibraryW failed for \"%ls\": %ls", cfg.dll, errBuf);
        return 2;
    }

    HOOKPROC cbtProc = reinterpret_cast<HOOKPROC>(reinterpret_cast<void*>(GetProcAddress(hDll, "CBTProc")));
    if (!cbtProc) {
        wchar_t errBuf[512];
        FormatWin32Error(GetLastError(), errBuf, 512);
        LogFmt(L"ERROR: Failed to resolve CBTProc from \"%ls\": %ls", cfg.dll, errBuf);
        FreeLibrary(hDll);
        return 2;
    }

    HHOOK hHook = SetWindowsHookExW(WH_CBT, cbtProc, hDll, 0);
    if (!hHook) {
        wchar_t errBuf[512];
        FormatWin32Error(GetLastError(), errBuf, 512);
        LogFmt(L"ERROR: SetWindowsHookExW(WH_CBT) failed: %ls", errBuf);
        FreeLibrary(hDll);
        return 2;
    }
    LogFmt(L"SetWindowsHookExW(WH_CBT) installed");

    DWORD launchErr = 0;
    if (!LaunchExe(cfg.exe, cfg.args, launchErr)) {
        UnhookWindowsHookEx(hHook);
        FreeLibrary(hDll);
        return 3;
    }

    LogFmt(L"Waiting up to 60s for process \"%ls\" while pumping messages...", cfg.process);
    const ULONGLONG startTick = GetTickCount64();
    const ULONGLONG maxTotalMs = 60000ULL;
    const ULONGLONG minKeepMs = 15000ULL;

    DWORD foundPid = 0;
    ULONGLONG seenTick = 0;

    while (GetTickCount64() - startTick < maxTotalMs) {
        PumpMessages();
        DWORD pid = FindProcessByName(cfg.process);
        if (foundPid == 0) {
            if (pid != 0) {
                foundPid = pid;
                seenTick = GetTickCount64();
                LogFmt(L"Target process \"%ls\" appeared PID=%lu; keeping WH_CBT active for 15s",
                       cfg.process, foundPid);
            }
        } else {
            ULONGLONG heldMs = GetTickCount64() - seenTick;
            if (pid == 0) {
                LogFmt(L"Target process exited after %llums", heldMs);
                break;
            }
            if (heldMs >= minKeepMs) {
                LogFmt(L"WH_CBT held for %llums; unhooking", heldMs);
                break;
            }
        }
        Sleep(100);
    }

    UnhookWindowsHookEx(hHook);
    FreeLibrary(hDll);

    if (foundPid == 0) {
        LogFmt(L"ERROR: Process \"%ls\" did not appear within 60s", cfg.process);
        return 4;
    }

    LogFmt(L"CBT hook session completed");
    return 0;
}

} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    LoaderArgs cfg;
    LPWSTR* argv = ParseCli(cfg);
    if (!argv) {
        return 1;
    }

    OpenLogFile(cfg.log);
    LogFmt(L"YomiLoader64 started: mode=%ls exe=\"%ls\" process=\"%ls\" dll=\"%ls\" loader=\"%ls\"",
           SafeStr(cfg.mode), SafeStr(cfg.exe), SafeStr(cfg.process),
           SafeStr(cfg.dll), SafeStr(cfg.loader));

    int rc = 1;
    if (!IsEmpty(cfg.mode) && _wcsicmp(cfg.mode, L"hook") == 0) {
        rc = RunHookMode(cfg);
    } else if (!IsEmpty(cfg.mode) && _wcsicmp(cfg.mode, L"direct") == 0) {
        rc = RunDirectMode(cfg);
    } else if (!IsEmpty(cfg.mode) && _wcsicmp(cfg.mode, L"cbt") == 0) {
        rc = RunCbtMode(cfg);
    } else {
        LogFmt(L"ERROR: Unknown or missing --mode: \"%ls\"", SafeStr(cfg.mode));
        rc = 2;
    }

    LogFmt(L"YomiLoader64 exiting with code=%d", rc);
    CloseLogFile();
    LocalFree(argv);
    return rc;
}
