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
#include <wchar.h>
#include <string>
#include <vector>

namespace {

HANDLE g_logFile = INVALID_HANDLE_VALUE;

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int needed = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                                     nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string out(static_cast<size_t>(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                        &out[0], needed, nullptr, nullptr);
    return out;
}

std::wstring Pad2(WORD v) {
    wchar_t buf[4];
    buf[0] = static_cast<wchar_t>(L'0' + (v / 10) % 10);
    buf[1] = static_cast<wchar_t>(L'0' + (v % 10));
    buf[2] = L'\0';
    return buf;
}

std::wstring Pad4(WORD v) {
    wchar_t buf[8];
    buf[0] = static_cast<wchar_t>(L'0' + (v / 1000) % 10);
    buf[1] = static_cast<wchar_t>(L'0' + (v / 100) % 10);
    buf[2] = static_cast<wchar_t>(L'0' + (v / 10) % 10);
    buf[3] = static_cast<wchar_t>(L'0' + (v % 10));
    buf[4] = L'\0';
    return buf;
}

std::wstring TimestampNow() {
    SYSTEMTIME st = {};
    GetLocalTime(&st);
    return Pad4(st.wYear) + L"-" + Pad2(st.wMonth) + L"-" + Pad2(st.wDay) + L" " +
           Pad2(st.wHour) + L":" + Pad2(st.wMinute) + L":" + Pad2(st.wSecond);
}

std::wstring ParentOf(const std::wstring& path) {
    size_t pos = path.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return {};
    if (pos == 2 && path.size() >= 3 && path[1] == L':') {
        return path.substr(0, 3);
    }
    if (pos == 0) {
        return path.substr(0, 1);
    }
    return path.substr(0, pos);
}

std::wstring BaseNameOf(const std::wstring& path) {
    size_t pos = path.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return path;
    return path.substr(pos + 1);
}

void EnsureDirRecursive(const std::wstring& dir) {
    if (dir.empty()) return;
    DWORD attr = GetFileAttributesW(dir.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
        return;
    }
    if (dir.size() <= 3 && dir.size() >= 2 && dir[1] == L':') {
        return;
    }
    std::wstring parent = ParentOf(dir);
    if (!parent.empty() && parent != dir) {
        EnsureDirRecursive(parent);
    }
    CreateDirectoryW(dir.c_str(), nullptr);
}

void OpenLogFile(const std::wstring& logPath) {
    if (logPath.empty()) return;
    std::wstring parent = ParentOf(logPath);
    if (!parent.empty()) {
        EnsureDirRecursive(parent);
    }
    g_logFile = CreateFileW(
        logPath.c_str(),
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

void LogLine(const std::wstring& msg) {
    if (g_logFile == INVALID_HANDLE_VALUE) return;
    std::wstring line = L"[" + TimestampNow() + L"] " + msg + L"\r\n";
    std::string utf8 = WideToUtf8(line);
    if (!utf8.empty()) {
        DWORD written = 0;
        WriteFile(g_logFile, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
        FlushFileBuffers(g_logFile);
    }
}

std::wstring FormatWin32Error(DWORD err) {
    if (err == 0) return L"0";
    LPWSTR buf = nullptr;
    DWORD len = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        err,
        0,
        reinterpret_cast<LPWSTR>(&buf),
        0,
        nullptr);
    std::wstring text = std::to_wstring(err);
    if (len > 0 && buf != nullptr) {
        std::wstring msg(buf, len);
        while (!msg.empty() && (msg.back() == L'\r' || msg.back() == L'\n' || msg.back() == L' ')) {
            msg.pop_back();
        }
        if (!msg.empty()) {
            text += L" (" + msg + L")";
        }
    }
    if (buf != nullptr) {
        LocalFree(buf);
    }
    return text;
}

bool FileExists(const std::wstring& path) {
    if (path.empty()) return false;
    DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool LaunchExe(const std::wstring& exe, const std::wstring& args, DWORD& outErr) {
    outErr = 0;
    if (!FileExists(exe)) {
        outErr = ERROR_FILE_NOT_FOUND;
        LogLine(L"ERROR: Game executable does not exist: " + exe);
        return false;
    }

    std::wstring workDir = ParentOf(exe);
    SHELLEXECUTEINFOW sei = {};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
    sei.lpVerb = nullptr;
    sei.lpFile = exe.c_str();
    sei.lpParameters = args.empty() ? nullptr : args.c_str();
    sei.lpDirectory = workDir.empty() ? nullptr : workDir.c_str();
    sei.nShow = SW_SHOWNORMAL;

    LogLine(L"Launching game: exe=\"" + exe + L"\" workDir=\"" + workDir + L"\" args=\"" + args + L"\"");
    if (!ShellExecuteExW(&sei)) {
        outErr = GetLastError();
        LogLine(L"ERROR: ShellExecuteExW failed: " + FormatWin32Error(outErr));
        return false;
    }

    if (sei.hProcess != nullptr) {
        DWORD launchedPid = GetProcessId(sei.hProcess);
        LogLine(L"ShellExecuteExW succeeded, initial process PID=" + std::to_wstring(launchedPid));
        CloseHandle(sei.hProcess);
    } else {
        LogLine(L"ShellExecuteExW succeeded (no process handle returned)");
    }
    return true;
}

DWORD FindProcessByName(const std::wstring& procName) {
    if (procName.empty()) return 0;
    std::wstring target = BaseNameOf(procName);
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) {
        return 0;
    }

    PROCESSENTRY32W pe = {};
    pe.dwSize = sizeof(pe);
    DWORD foundPid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, target.c_str()) == 0) {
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
    std::wstring mode;
    std::wstring exe;
    std::wstring process;
    std::wstring dll;
    std::wstring loader;
    std::wstring args;
    std::wstring log;
};

bool ParseCli(LoaderArgs& out) {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) {
        return false;
    }

    std::vector<std::wstring> tokens;
    tokens.reserve(static_cast<size_t>(argc));
    for (int i = 0; i < argc; ++i) {
        tokens.emplace_back(argv[i]);
    }
    LocalFree(argv);

    for (size_t i = 1; i < tokens.size(); ++i) {
        const std::wstring& k = tokens[i];
        if (i + 1 >= tokens.size()) {
            break;
        }
        if (k == L"--mode") {
            out.mode = tokens[++i];
        } else if (k == L"--exe") {
            out.exe = tokens[++i];
        } else if (k == L"--process") {
            out.process = tokens[++i];
        } else if (k == L"--dll") {
            out.dll = tokens[++i];
        } else if (k == L"--loader") {
            out.loader = tokens[++i];
        } else if (k == L"--args") {
            out.args = tokens[++i];
        } else if (k == L"--log") {
            out.log = tokens[++i];
        }
    }
    return true;
}

int RunHookMode(const LoaderArgs& cfg) {
    if (cfg.loader.empty() || cfg.dll.empty() || cfg.exe.empty() || cfg.process.empty()) {
        LogLine(L"ERROR: hook mode missing required arguments (--loader/--dll/--exe/--process)");
        return 2;
    }
    if (!FileExists(cfg.loader)) {
        LogLine(L"ERROR: 3dmloader DLL not found: " + cfg.loader);
        return 2;
    }
    if (!FileExists(cfg.dll)) {
        LogLine(L"ERROR: d3d11 DLL not found: " + cfg.dll);
        return 2;
    }

    HMODULE hLoader = LoadLibraryW(cfg.loader.c_str());
    if (!hLoader) {
        LogLine(L"ERROR: LoadLibraryW failed for loader \"" + cfg.loader + L"\": " +
                FormatWin32Error(GetLastError()));
        return 2;
    }

    using FnHookLibrary = int (*)(LPCWSTR, HHOOK*, HANDLE*);
    using FnWaitForInjection = int (*)(LPCWSTR, LPCWSTR, int);
    using FnUnhookLibrary = void (*)(HHOOK*, HANDLE*);

    auto fnHook = reinterpret_cast<FnHookLibrary>(GetProcAddress(hLoader, "HookLibrary"));
    auto fnWait = reinterpret_cast<FnWaitForInjection>(GetProcAddress(hLoader, "WaitForInjection"));
    auto fnUnhook = reinterpret_cast<FnUnhookLibrary>(GetProcAddress(hLoader, "UnhookLibrary"));

    if (!fnHook || !fnWait || !fnUnhook) {
        LogLine(L"ERROR: Failed to resolve exports from 3dmloader.dll (HookLibrary=" +
                std::wstring(fnHook ? L"ok" : L"null") + L", WaitForInjection=" +
                std::wstring(fnWait ? L"ok" : L"null") + L", UnhookLibrary=" +
                std::wstring(fnUnhook ? L"ok" : L"null") + L"): " +
                FormatWin32Error(GetLastError()));
        FreeLibrary(hLoader);
        return 2;
    }

    HHOOK hHook = nullptr;
    HANDLE hMutex = nullptr;
    LogLine(L"Calling HookLibrary(dll=\"" + cfg.dll + L"\")");
    int hookRc = fnHook(cfg.dll.c_str(), &hHook, &hMutex);
    if (hookRc != 0) {
        LogLine(L"ERROR: HookLibrary failed with code=" + std::to_wstring(hookRc) +
                L" (XXMI codes: 100/200/300/400), lastError=" + FormatWin32Error(GetLastError()));
        FreeLibrary(hLoader);
        return 2;
    }
    LogLine(L"HookLibrary succeeded");

    DWORD launchErr = 0;
    if (!LaunchExe(cfg.exe, cfg.args, launchErr)) {
        LogLine(L"Unhooking after launch failure");
        fnUnhook(&hHook, &hMutex);
        FreeLibrary(hLoader);
        return 3;
    }

    LogLine(L"Calling WaitForInjection(process=\"" + cfg.process + L"\", timeout=60s)");
    int waitRc = fnWait(cfg.dll.c_str(), cfg.process.c_str(), 60);

    LogLine(L"Calling UnhookLibrary");
    fnUnhook(&hHook, &hMutex);
    FreeLibrary(hLoader);

    if (waitRc != 0) {
        LogLine(L"ERROR: WaitForInjection failed/timed out with code=" + std::to_wstring(waitRc));
        return 4;
    }

    LogLine(L"Hook injection succeeded");
    return 0;
}

int RunDirectMode(const LoaderArgs& cfg) {
    if (cfg.loader.empty() || cfg.dll.empty() || cfg.exe.empty() || cfg.process.empty()) {
        LogLine(L"ERROR: direct mode missing required arguments (--loader/--dll/--exe/--process)");
        return 2;
    }
    if (!FileExists(cfg.loader)) {
        LogLine(L"ERROR: 3dmloader DLL not found: " + cfg.loader);
        return 2;
    }
    if (!FileExists(cfg.dll)) {
        LogLine(L"ERROR: d3d11 DLL not found: " + cfg.dll);
        return 2;
    }

    HMODULE hLoader = LoadLibraryW(cfg.loader.c_str());
    if (!hLoader) {
        LogLine(L"ERROR: LoadLibraryW failed for loader \"" + cfg.loader + L"\": " +
                FormatWin32Error(GetLastError()));
        return 2;
    }

    using FnInject = int (*)(DWORD, LPCWSTR, int);
    auto fnInject = reinterpret_cast<FnInject>(GetProcAddress(hLoader, "Inject"));
    if (!fnInject) {
        LogLine(L"ERROR: Failed to resolve Inject export from 3dmloader.dll: " +
                FormatWin32Error(GetLastError()));
        FreeLibrary(hLoader);
        return 2;
    }

    DWORD launchErr = 0;
    if (!LaunchExe(cfg.exe, cfg.args, launchErr)) {
        FreeLibrary(hLoader);
        return 3;
    }

    LogLine(L"Polling for process \"" + cfg.process + L"\" (up to 60s)...");
    DWORD pid = 0;
    const ULONGLONG startTick = GetTickCount64();
    while (GetTickCount64() - startTick < 60000ULL) {
        pid = FindProcessByName(cfg.process);
        if (pid != 0) {
            break;
        }
        Sleep(100);
    }

    if (pid == 0) {
        LogLine(L"ERROR: Timed out after 60s waiting for process \"" + cfg.process + L"\"");
        FreeLibrary(hLoader);
        return 4;
    }

    LogLine(L"Found target process \"" + cfg.process + L"\" PID=" + std::to_wstring(pid) +
            L", calling Inject(timeout=30s)");
    int injectRc = fnInject(pid, cfg.dll.c_str(), 30);
    FreeLibrary(hLoader);

    if (injectRc != 0) {
        LogLine(L"ERROR: Inject failed with code=" + std::to_wstring(injectRc));
        return 4;
    }

    LogLine(L"Direct injection succeeded");
    return 0;
}

int RunCbtMode(const LoaderArgs& cfg) {
    if (cfg.dll.empty() || cfg.exe.empty() || cfg.process.empty()) {
        LogLine(L"ERROR: cbt mode missing required arguments (--dll/--exe/--process)");
        return 2;
    }
    if (!FileExists(cfg.dll)) {
        LogLine(L"ERROR: d3d11 DLL not found: " + cfg.dll);
        return 2;
    }

    HMODULE hDll = LoadLibraryW(cfg.dll.c_str());
    if (!hDll) {
        LogLine(L"ERROR: LoadLibraryW failed for \"" + cfg.dll + L"\": " +
                FormatWin32Error(GetLastError()));
        return 2;
    }

    HOOKPROC cbtProc = reinterpret_cast<HOOKPROC>(GetProcAddress(hDll, "CBTProc"));
    if (!cbtProc) {
        LogLine(L"ERROR: Failed to resolve CBTProc from \"" + cfg.dll + L"\": " +
                FormatWin32Error(GetLastError()));
        FreeLibrary(hDll);
        return 2;
    }

    HHOOK hHook = SetWindowsHookExW(WH_CBT, cbtProc, hDll, 0);
    if (!hHook) {
        LogLine(L"ERROR: SetWindowsHookExW(WH_CBT) failed: " + FormatWin32Error(GetLastError()));
        FreeLibrary(hDll);
        return 2;
    }
    LogLine(L"SetWindowsHookExW(WH_CBT) installed");

    DWORD launchErr = 0;
    if (!LaunchExe(cfg.exe, cfg.args, launchErr)) {
        UnhookWindowsHookEx(hHook);
        FreeLibrary(hDll);
        return 3;
    }

    LogLine(L"Waiting up to 60s for process \"" + cfg.process + L"\" while pumping messages...");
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
                LogLine(L"Target process \"" + cfg.process + L"\" appeared PID=" +
                        std::to_wstring(foundPid) + L"; keeping WH_CBT active for 15s");
            }
        } else {
            ULONGLONG heldMs = GetTickCount64() - seenTick;
            if (pid == 0) {
                LogLine(L"Target process exited after " + std::to_wstring(heldMs) + L"ms");
                break;
            }
            if (heldMs >= minKeepMs) {
                LogLine(L"WH_CBT held for " + std::to_wstring(heldMs) + L"ms; unhooking");
                break;
            }
        }
        Sleep(100);
    }

    UnhookWindowsHookEx(hHook);
    FreeLibrary(hDll);

    if (foundPid == 0) {
        LogLine(L"ERROR: Process \"" + cfg.process + L"\" did not appear within 60s");
        return 4;
    }

    LogLine(L"CBT hook session completed");
    return 0;
}

} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    LoaderArgs cfg;
    if (!ParseCli(cfg)) {
        return 1;
    }

    OpenLogFile(cfg.log);
    LogLine(L"YomiLoader64 started: mode=" + cfg.mode +
            L" exe=\"" + cfg.exe +
            L"\" process=\"" + cfg.process +
            L"\" dll=\"" + cfg.dll +
            L"\" loader=\"" + cfg.loader + L"\"");

    int rc = 1;
    if (_wcsicmp(cfg.mode.c_str(), L"hook") == 0) {
        rc = RunHookMode(cfg);
    } else if (_wcsicmp(cfg.mode.c_str(), L"direct") == 0) {
        rc = RunDirectMode(cfg);
    } else if (_wcsicmp(cfg.mode.c_str(), L"cbt") == 0) {
        rc = RunCbtMode(cfg);
    } else {
        LogLine(L"ERROR: Unknown or missing --mode: \"" + cfg.mode + L"\"");
        rc = 2;
    }

    LogLine(L"YomiLoader64 exiting with code=" + std::to_wstring(rc));
    CloseLogFile();
    return rc;
}
