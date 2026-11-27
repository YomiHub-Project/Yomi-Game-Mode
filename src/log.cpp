// log.cpp - application log, crash handler (minidump), UI hang watchdog (owner: Claude).
// When "Bat ghi nhat ky" is OFF only Error-level lines are written, so crashes, hangs and mod-load
// failures are ALWAYS recorded in the application log as required by the spec.
#include "core.h"
#include <cstdarg>
#include <cstdio>
#include <algorithm>
#include <exception>

namespace yomi {

static CRITICAL_SECTION g_logCs;
static bool g_logInit = false;
static std::wstring g_logPath;

static void InitLog() {
    if (g_logInit) return;
    InitializeCriticalSection(&g_logCs);
    g_logInit = true;
    EnsureDir(LogsDir());
    SYSTEMTIME t; GetLocalTime(&t);
    wchar_t name[64];
    swprintf(name, 64, L"yomi-%04u%02u%02u.log", t.wYear, t.wMonth, t.wDay);
    g_logPath = JoinPath(LogsDir(), name);
}

std::wstring CurrentLogPath() { InitLog(); return g_logPath; }

void Log(LogLevel lv, const wchar_t* fmt, ...) {
    InitLog();
    if (lv != LogLevel::Error && !Cfg().loggingEnabled) return;
    wchar_t msg[2048];
    va_list ap; va_start(ap, fmt);
    _vsnwprintf(msg, 2047, fmt, ap);
    va_end(ap);
    msg[2047] = 0;
    const wchar_t* tag = lv == LogLevel::Info ? L"INFO " : lv == LogLevel::Warn ? L"WARN " : L"ERROR";
    std::wstring line = L"[" + NowStamp() + L"] [" + tag + L"] [T" + std::to_wstring(GetCurrentThreadId()) + L"] " + msg + L"\r\n";
    std::string u8 = WToUtf8(line);
    EnterCriticalSection(&g_logCs);
    HANDLE h = CreateFileW(g_logPath.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD wr;
        WriteFile(h, u8.data(), (DWORD)u8.size(), &wr, nullptr);
        CloseHandle(h);
    }
    LeaveCriticalSection(&g_logCs);
#ifdef _DEBUG
    OutputDebugStringW(line.c_str());
#endif
}

static std::vector<std::wstring> ListLogFiles() {
    std::vector<std::wstring> files;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(JoinPath(LogsDir(), L"*.log").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return files;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) files.push_back(fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(files.begin(), files.end());
    return files;
}

std::wstring ReadRecentLogs(size_t maxChars) {
    InitLog();
    std::wstring all;
    auto files = ListLogFiles();
    for (auto it = files.rbegin(); it != files.rend() && all.size() < maxChars; ++it) {
        std::wstring t;
        if (!ReadTextFile(JoinPath(LogsDir(), *it), t)) continue;
        std::wstring block = L"===== " + *it + L" =====\r\n" + t + L"\r\n";
        all = block + all;
    }
    if (all.size() > maxChars) all = L"...\r\n" + all.substr(all.size() - maxChars);
    if (all.empty()) all = L"(empty)";
    return all;
}

void ClearLogs() {
    InitLog();
    EnterCriticalSection(&g_logCs);
    for (auto& f : ListLogFiles()) DeleteFileW(JoinPath(LogsDir(), f).c_str());
    LeaveCriticalSection(&g_logCs);
    LOGI(L"Logs cleared by user");
}

bool ExportLogs(HWND owner) {
    std::wstring path;
    SYSTEMTIME t; GetLocalTime(&t);
    wchar_t def[80];
    swprintf(def, 80, L"YomiGameModLauncher-log-%04u%02u%02u-%02u%02u.txt", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute);
    if (!PickSaveFile(owner, L"Text (*.txt)\0*.txt\0All files\0*.*\0", def, path)) return false;
    std::wstring header = std::wstring(YOMI_APP_NAME) + L" " + YOMI_VERSION + L"\r\n" + OsDescription() + L"\r\n\r\n";
    bool ok = WriteFileBytes(path, "\xEF\xBB\xBF" + WToUtf8(header + ReadRecentLogs(4000000)));
    if (ok) LOGI(L"Logs exported to %ls", path.c_str());
    else LOGE(L"Export logs failed: %ls", path.c_str());
    return ok;
}

// ---------------------------------------------------------------- crash handling
typedef BOOL(WINAPI* MiniDumpWriteDumpFn)(HANDLE, DWORD, HANDLE, int, void*, void*, void*);
struct MiniDumpExceptionInfo { DWORD ThreadId; EXCEPTION_POINTERS* ExceptionPointers; BOOL ClientPointers; };

static void WriteMiniDump(EXCEPTION_POINTERS* ep) {
    HMODULE dbg = LoadLibraryW(L"dbghelp.dll");
    if (!dbg) return;
    auto fn = (MiniDumpWriteDumpFn)(void*)GetProcAddress(dbg, "MiniDumpWriteDump");
    if (!fn) return;
    SYSTEMTIME t; GetLocalTime(&t);
    wchar_t name[64];
    swprintf(name, 64, L"crash-%04u%02u%02u-%02u%02u%02u.dmp", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    std::wstring path = JoinPath(LogsDir(), name);
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    MiniDumpExceptionInfo mei = { GetCurrentThreadId(), ep, FALSE };
    fn(GetCurrentProcess(), GetCurrentProcessId(), f, 0 /*MiniDumpNormal*/, ep ? &mei : nullptr, nullptr, nullptr);
    CloseHandle(f);
    Log(LogLevel::Error, L"Crash dump written: %ls", path.c_str());
}

static LONG WINAPI CrashFilter(EXCEPTION_POINTERS* ep) {
    void* addr = ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionAddress : nullptr;
    DWORD code = ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionCode : 0;
    HMODULE mod = nullptr;
    wchar_t modName[MAX_PATH] = L"?";
    if (addr && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   (LPCWSTR)addr, &mod))
        GetModuleFileNameW(mod, modName, MAX_PATH);
    Log(LogLevel::Error, L"CRASH: exception 0x%08lX at %p (module %ls + 0x%llX). App %ls, %ls",
        code, addr, FileNameOf(modName).c_str(),
        (unsigned long long)((char*)addr - (char*)mod), YOMI_VERSION, OsDescription().c_str());
    WriteMiniDump(ep);
    MessageBoxW(nullptr,
                Cfg().lang == 0 ? L"Ứng dụng gặp lỗi nghiêm trọng và phải đóng.\nChi tiết đã được ghi vào Nhật ký ứng dụng."
                                : L"The application hit a fatal error and must close.\nDetails were written to the application log.",
                YOMI_APP_NAME, MB_OK | MB_ICONERROR);
    return EXCEPTION_EXECUTE_HANDLER;
}

static void OnTerminate() {
    Log(LogLevel::Error, L"CRASH: std::terminate called (unhandled C++ exception)");
    WriteMiniDump(nullptr);
    abort();
}

void InstallCrashHandlers() {
    InitLog();
    SetUnhandledExceptionFilter(CrashFilter);
    std::set_terminate(OnTerminate);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
}

// ---------------------------------------------------------------- hang watchdog
static HWND g_watchWnd = nullptr;
static DWORD WINAPI WatchdogThread(LPVOID) {
    bool hung = false;
    ULONGLONG hungSince = 0;
    for (;;) {
        Sleep(1000);
        if (!IsWindow(g_watchWnd)) return 0;
        DWORD_PTR res;
        BOOL ok = SendMessageTimeoutW(g_watchWnd, WM_NULL, 0, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, 5000, &res) != 0;
        if (!ok && !hung) {
            hung = true;
            hungSince = GetTickCount64();
            Log(LogLevel::Error, L"HANG: main window not responding for more than 5 seconds");
        } else if (ok && hung) {
            hung = false;
            Log(LogLevel::Warn, L"HANG: main window responsive again after %llu ms", GetTickCount64() - hungSince + 5000);
        }
    }
}

void StartHangWatchdog(HWND mainWnd) {
    g_watchWnd = mainWnd;
    HANDLE t = CreateThread(nullptr, 64 * 1024, WatchdogThread, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
    if (t) CloseHandle(t);
}

} // namespace yomi
