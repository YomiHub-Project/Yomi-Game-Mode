// util.cpp - file/string/shell helpers + zip extraction via miniz (owner: Claude).
#include "core.h"
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <objbase.h>
#include <commdlg.h>
#include <cstdio>
#include "../third_party/miniz/miniz.h"

namespace yomi {

std::wstring Utf8ToW(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}
std::string WToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

bool ReadFileBytes(const std::wstring& path, std::string& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart > 512LL * 1024 * 1024) { CloseHandle(h); return false; }
    out.resize((size_t)sz.QuadPart);
    DWORD rd = 0; size_t off = 0; bool ok = true;
    while (off < out.size()) {
        DWORD chunk = (DWORD)std::min<size_t>(out.size() - off, 1 << 20);
        if (!ReadFile(h, &out[off], chunk, &rd, nullptr) || rd == 0) { ok = false; break; }
        off += rd;
    }
    CloseHandle(h);
    if (!ok) out.resize(off);
    return ok;
}

bool WriteFileBytes(const std::wstring& path, const std::string& data) {
    EnsureDir(ParentOf(path));
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wr = 0; size_t off = 0; bool ok = true;
    while (off < data.size()) {
        DWORD chunk = (DWORD)std::min<size_t>(data.size() - off, 1 << 20);
        if (!WriteFile(h, data.data() + off, chunk, &wr, nullptr)) { ok = false; break; }
        off += wr;
    }
    CloseHandle(h);
    return ok;
}

static bool IsValidUtf8(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), (int)s.size(), nullptr, 0);
    return n > 0 || s.empty();
}

bool ReadTextFile(const std::wstring& path, std::wstring& out) {
    std::string b;
    if (!ReadFileBytes(path, b)) return false;
    if (b.size() >= 2 && (unsigned char)b[0] == 0xFF && (unsigned char)b[1] == 0xFE) {
        out.assign((const wchar_t*)(b.data() + 2), (b.size() - 2) / 2);
        return true;
    }
    if (b.size() >= 3 && (unsigned char)b[0] == 0xEF && (unsigned char)b[1] == 0xBB && (unsigned char)b[2] == 0xBF)
        b.erase(0, 3);
    if (IsValidUtf8(b)) { out = Utf8ToW(b); return true; }
    int n = MultiByteToWideChar(CP_ACP, 0, b.data(), (int)b.size(), nullptr, 0);
    out.assign(n, L'\0');
    MultiByteToWideChar(CP_ACP, 0, b.data(), (int)b.size(), &out[0], n);
    return true;
}

bool PathExists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
bool IsDir(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

bool EnsureDir(const std::wstring& p) {
    if (p.empty()) return false;
    if (IsDir(p)) return true;
    std::wstring parent = ParentOf(p);
    if (!parent.empty() && parent != p && !(parent.size() == 2 && parent[1] == L':')) EnsureDir(parent);
    return CreateDirectoryW(p.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS;
}

std::wstring JoinPath(const std::wstring& a, const std::wstring& b) {
    if (a.empty()) return b;
    if (b.empty()) return a;
    wchar_t last = a.back();
    if (last == L'\\' || last == L'/') return a + b;
    return a + L"\\" + b;
}
std::wstring FileNameOf(const std::wstring& p) {
    size_t s = p.find_last_of(L"\\/");
    return s == std::wstring::npos ? p : p.substr(s + 1);
}
std::wstring ParentOf(const std::wstring& p) {
    size_t s = p.find_last_of(L"\\/");
    return s == std::wstring::npos ? std::wstring() : p.substr(0, s);
}
std::vector<std::wstring> SplitBar(const wchar_t* s) {
    std::vector<std::wstring> out;
    std::wstring cur;
    for (const wchar_t* c = s; c && *c; ++c) {
        if (*c == L'|') { if (!cur.empty()) out.push_back(cur); cur.clear(); }
        else cur += *c;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}
bool IEquals(const std::wstring& a, const std::wstring& b) {
    return CompareStringW(LOCALE_INVARIANT, NORM_IGNORECASE, a.c_str(), (int)a.size(), b.c_str(), (int)b.size()) == CSTR_EQUAL;
}
bool IStartsWith(const std::wstring& s, const std::wstring& prefix) {
    return s.size() >= prefix.size() && IEquals(s.substr(0, prefix.size()), prefix);
}

ULONGLONG DirSize(const std::wstring& dir) {
    ULONGLONG total = 0;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW(JoinPath(dir, L"*").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);   // 0.1.1 perf
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) total += DirSize(JoinPath(dir, fd.cFileName));
        else total += ((ULONGLONG)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return total;
}

std::wstring FormatSize(ULONGLONG b) {
    wchar_t buf[64];
    if (b < 1024) swprintf(buf, 64, L"%llu B", b);
    else if (b < 1024ULL * 1024) swprintf(buf, 64, L"%.1f KB", b / 1024.0);
    else if (b < 1024ULL * 1024 * 1024) swprintf(buf, 64, L"%.1f MB", b / (1024.0 * 1024));
    else swprintf(buf, 64, L"%.2f GB", b / (1024.0 * 1024 * 1024));
    return buf;
}

bool CopyFileReplace(const std::wstring& from, const std::wstring& to) {
    EnsureDir(ParentOf(to));
    SetFileAttributesW(to.c_str(), FILE_ATTRIBUTE_NORMAL);
    return CopyFileW(from.c_str(), to.c_str(), FALSE) != 0;
}

bool CopyDirRecursive(const std::wstring& from, const std::wstring& to) {
    if (!EnsureDir(to)) return false;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(JoinPath(from, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return true;
    bool ok = true;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        std::wstring s = JoinPath(from, fd.cFileName), d = JoinPath(to, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (!CopyDirRecursive(s, d)) ok = false; }
        else if (!CopyFileReplace(s, d)) ok = false;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}

static bool ShellFileOp(UINT func, const std::wstring& path, FILEOP_FLAGS flags) {
    std::wstring dbl = path;
    dbl.push_back(L'\0');  // double-null terminated
    SHFILEOPSTRUCTW op = {};
    op.wFunc = func;
    op.pFrom = dbl.c_str();
    op.fFlags = flags;
    return SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted;
}
bool MoveToRecycleBin(const std::wstring& path) {
    return ShellFileOp(FO_DELETE, path, FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT);
}
bool DeleteDirRecursive(const std::wstring& dir) {
    if (!PathExists(dir)) return true;
    return ShellFileOp(FO_DELETE, dir, FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT);
}

void OpenInExplorer(const std::wstring& path) {
    if (IsDir(path)) {
        ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    } else if (PathExists(path)) {
        std::wstring args = L"/select,\"" + path + L"\"";
        ShellExecuteW(nullptr, L"open", L"explorer.exe", args.c_str(), nullptr, SW_SHOWNORMAL);
    } else {
        EnsureDir(path);
        ShellExecuteW(nullptr, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
}
void OpenUrl(const std::wstring& url) {
    LOGI(L"Open URL: %ls", url.c_str());
    ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

bool CopyTextToClipboard(HWND owner, const std::wstring& text) {
    if (!OpenClipboard(owner)) return false;
    EmptyClipboard();
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    bool ok = false;
    if (mem) {
        void* p = GlobalLock(mem);
        memcpy(p, text.c_str(), bytes);
        GlobalUnlock(mem);
        ok = SetClipboardData(CF_UNICODETEXT, mem) != nullptr;
        if (!ok) GlobalFree(mem);
    }
    CloseClipboard();
    return ok;
}

bool PickFile(HWND owner, const wchar_t* filter, std::wstring& out) {
    wchar_t buf[MAX_PATH * 4] = L"";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = buf;
    ofn.nMaxFile = (DWORD)(sizeof(buf) / sizeof(buf[0]));
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&ofn)) return false;
    out = buf;
    return true;
}
// 0.0.8 QA fix (Claude): multi-select for "Nhập mod" (before: only the first of several selected archives was imported).
bool PickFiles(HWND owner, const wchar_t* filter, std::vector<std::wstring>& out) {
    out.clear();
    std::vector<wchar_t> buf(32768, L'\0');
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = buf.data();
    ofn.nMaxFile = (DWORD)buf.size();
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_ALLOWMULTISELECT;
    if (!GetOpenFileNameW(&ofn)) return false;
    // Explorer style: "dir\0name1\0name2\0\0", or a single full path followed by "\0\0".
    std::wstring first = buf.data();
    const wchar_t* p = buf.data() + first.size() + 1;
    if (!*p) { out.push_back(first); return true; }
    while (*p) { std::wstring name = p; out.push_back(JoinPath(first, name)); p += name.size() + 1; }
    return !out.empty();
}
bool PickSaveFile(HWND owner, const wchar_t* filter, const wchar_t* defName, std::wstring& out) {
    wchar_t buf[MAX_PATH * 4] = L"";
    if (defName) wcsncpy(buf, defName, MAX_PATH);
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = buf;
    ofn.nMaxFile = (DWORD)(sizeof(buf) / sizeof(buf[0]));
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&ofn)) return false;
    out = buf;
    return true;
}

// ---------------------------------------------------------------- zip (miniz with Win32 HANDLE I/O: unicode-safe paths)
static size_t ZipReadCb(void* opaque, mz_uint64 ofs, void* buf, size_t n) {
    HANDLE h = (HANDLE)opaque;
    LARGE_INTEGER li; li.QuadPart = (LONGLONG)ofs;
    if (!SetFilePointerEx(h, li, nullptr, FILE_BEGIN)) return 0;
    size_t total = 0;
    while (total < n) {
        DWORD rd = 0, chunk = (DWORD)std::min<size_t>(n - total, 1 << 20);
        if (!ReadFile(h, (char*)buf + total, chunk, &rd, nullptr) || rd == 0) break;
        total += rd;
    }
    return total;
}
static size_t ZipWriteCb(void* opaque, mz_uint64, const void* buf, size_t n) {
    DWORD wr = 0;
    return WriteFile((HANDLE)opaque, buf, (DWORD)n, &wr, nullptr) ? wr : 0;
}

bool ExtractZip(const std::wstring& zipPath, const std::wstring& destDir, std::wstring& err, std::function<void(int)> pct) {
    HANDLE h = CreateFileW(zipPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) { err = std::wstring(TT("archive.cannot_open", L"Không mở được tệp: ", L"Cannot open file: ")) + zipPath; LOGE(L"Zip: %ls", err.c_str()); return false; }
    LARGE_INTEGER sz; GetFileSizeEx(h, &sz);
    mz_zip_archive zip; memset(&zip, 0, sizeof(zip));
    zip.m_pRead = ZipReadCb;
    zip.m_pIO_opaque = h;
    if (!mz_zip_reader_init(&zip, (mz_uint64)sz.QuadPart, 0)) {
        LOGW(L"Zip: %hs", mz_zip_get_error_string(mz_zip_get_last_error(&zip))); err = TT("archive.not_archive", L"Tệp không phải là tệp nén hợp lệ.", L"The file is not a valid archive.");
        LOGE(L"Zip: %ls: %ls", zipPath.c_str(), err.c_str());
        CloseHandle(h);
        return false;
    }
    EnsureDir(destDir);
    mz_uint count = mz_zip_reader_get_num_files(&zip);
    bool ok = true;
    for (mz_uint i = 0; i < count && ok; ++i) {
        mz_zip_archive_file_stat st;
        if (!mz_zip_reader_file_stat(&zip, i, &st)) { ok = false; err = TT("archive.damaged", L"Tệp nén bị hỏng hoặc tải về chưa đủ. Hãy tải lại.", L"The archive is damaged or incomplete. Please download it again."); break; }
        std::string raw = st.m_filename;
        std::wstring name;
        if ((st.m_bit_flag & (1 << 11)) || IsValidUtf8(raw)) name = Utf8ToW(raw);
        else {
            int n = MultiByteToWideChar(437, 0, raw.data(), (int)raw.size(), nullptr, 0);
            name.assign(n, L'\0');
            MultiByteToWideChar(437, 0, raw.data(), (int)raw.size(), &name[0], n);
        }
        for (auto& c : name) if (c == L'/') c = L'\\';
        // Zip-slip protection: no absolute paths, drive letters or ".." components.
        if (name.empty() || name[0] == L'\\' || name.find(L':') != std::wstring::npos ||
            name == L".." || name.find(L"..\\") == 0 || name.find(L"\\..\\") != std::wstring::npos ||
            (name.size() >= 3 && name.compare(name.size() - 3, 3, L"\\..") == 0)) {
            LOGW(L"Zip: skipped unsafe entry %ls", name.c_str());
            continue;
        }
        std::wstring out = JoinPath(destDir, name);
        if (mz_zip_reader_is_file_a_directory(&zip, i)) { EnsureDir(out); continue; }
        EnsureDir(ParentOf(out));
        HANDLE o = CreateFileW(out.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (o == INVALID_HANDLE_VALUE) { ok = false; err = std::wstring(TT("archive.cannot_create", L"Không tạo được tệp (thiếu quyền ghi?): ", L"Cannot create file (no write permission?): ")) + out; break; }
        if (!mz_zip_reader_extract_to_callback(&zip, i, ZipWriteCb, o, 0)) {
            ok = false;
            LOGW(L"Zip entry %ls: %hs", name.c_str(), mz_zip_get_error_string(mz_zip_get_last_error(&zip))); err = std::wstring(TT("archive.write_failed", L"Ghi tệp thất bại (ổ đĩa đầy?): ", L"Write failed (disk full?): ")) + name;
        }
        CloseHandle(o);
        if (pct && count) pct((int)((i + 1) * 100 / count));
    }
    mz_zip_reader_end(&zip);
    CloseHandle(h);
    if (!ok) LOGE(L"Zip: %ls: %ls", zipPath.c_str(), err.c_str());
    else LOGI(L"Zip: extracted %u entries from %ls", count, FileNameOf(zipPath).c_str());
    return ok;
}

std::wstring OsDescription() {
    typedef LONG(WINAPI * RtlGetVersionFn)(OSVERSIONINFOW*);
    OSVERSIONINFOW vi = {}; vi.dwOSVersionInfoSize = sizeof(vi);
    HMODULE nt = GetModuleHandleW(L"ntdll.dll");
    auto fn = nt ? (RtlGetVersionFn)(void*)GetProcAddress(nt, "RtlGetVersion") : nullptr;
    if (fn) fn(&vi);
    // Native machine (ARM64 detection uses IsWow64Process2 when available - Win10 1709+)
    std::wstring arch = L"x86";
    typedef BOOL(WINAPI * IsWow64Process2Fn)(HANDLE, USHORT*, USHORT*);
    auto w2 = (IsWow64Process2Fn)(void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "IsWow64Process2");
    USHORT procM = 0, nativeM = 0;
    if (w2 && w2(GetCurrentProcess(), &procM, &nativeM)) {
        arch = nativeM == 0xAA64 ? L"ARM64" : nativeM == 0x8664 ? L"x64" : L"x86";
    } else {
        SYSTEM_INFO si; GetNativeSystemInfo(&si);
        arch = si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64 ? L"x64" : L"x86";
    }
#if defined(_M_ARM64) || defined(__aarch64__)
    const wchar_t* build = L"ARM64";
#elif defined(_WIN64)
    const wchar_t* build = L"x64";
#else
    const wchar_t* build = L"x86";
#endif
    wchar_t buf[200];
    swprintf(buf, 200, L"Windows %lu.%lu.%lu %ls (app %ls)", vi.dwMajorVersion, vi.dwMinorVersion, vi.dwBuildNumber,
             arch.c_str(), build);
    std::wstring out = buf;
    if (IsWine()) {   // 0.0.4: Linux / macOS through Wine or Proton
        std::wstring host = WineHostSystem();
        out += L" (Wine " + WineVersion() + (host.empty() ? L"" : L" / " + host) + L")";
    }
    return out;
}

// ---------------------------------------------------------------- 0.0.4 Wine / Proton (Linux) detection
// Wine's ntdll exports wine_get_version / wine_get_host_version; real Windows never does. Loaded dynamically (Win7-safe).
bool IsWine() {
    static int cached = -1;
    if (cached < 0) {
        HMODULE nt = GetModuleHandleW(L"ntdll.dll");
        cached = (nt && GetProcAddress(nt, "wine_get_version")) ? 1 : 0;
    }
    return cached == 1;
}
std::wstring WineVersion() {
    typedef const char*(__cdecl * WineGetVersionFn)();
    HMODULE nt = GetModuleHandleW(L"ntdll.dll");
    auto fn = nt ? (WineGetVersionFn)(void*)GetProcAddress(nt, "wine_get_version") : nullptr;
    const char* v = fn ? fn() : nullptr;
    return v ? Utf8ToW(v) : std::wstring();
}
std::wstring WineHostSystem() {
    typedef void(__cdecl * WineGetHostVersionFn)(const char** sysname, const char** release);
    HMODULE nt = GetModuleHandleW(L"ntdll.dll");
    auto fn = nt ? (WineGetHostVersionFn)(void*)GetProcAddress(nt, "wine_get_host_version") : nullptr;
    if (!fn) return L"";
    const char* sys = nullptr; const char* rel = nullptr;
    fn(&sys, &rel);
    return sys ? Utf8ToW(sys) : std::wstring();
}
std::wstring UnixToWinePath(const std::wstring& unixPath) {
    if (unixPath.empty() || unixPath[0] != L'/') return unixPath;   // already a Windows path
    std::wstring w = L"Z:" + unixPath;                               // Wine maps drive Z: to "/" in every prefix
    for (auto& c : w) if (c == L'/') c = L'\\';
    while (w.size() > 3 && w.back() == L'\\') w.pop_back();
    return w;
}
std::wstring WineHomeDir() {
    if (!IsWine()) return L"";
    wchar_t buf[1024];
    // Wine sets WINEHOMEDIR="\??\Z:\home\user"; HOME (Unix form) is passed through from the Linux environment.
    DWORD n = GetEnvironmentVariableW(L"WINEHOMEDIR", buf, 1024);
    if (n > 0 && n < 1024) {
        std::wstring h = buf;
        if (h.rfind(L"\\??\\", 0) == 0) h = h.substr(4);
        if (IsDir(h)) return h;
    }
    n = GetEnvironmentVariableW(L"HOME", buf, 1024);
    if (n > 0 && n < 1024 && buf[0] == L'/') {
        std::wstring h = UnixToWinePath(buf);
        if (IsDir(h)) return h;
    }
    return L"";
}

std::wstring NowStamp() {
    SYSTEMTIME t; GetLocalTime(&t);
    wchar_t buf[32];
    swprintf(buf, 32, L"%04u-%02u-%02u %02u:%02u:%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    return buf;
}

// ---------------------------------------------------------------- 0.0.2 helpers
static int CALLBACK BrowseCb(HWND h, UINT msg, LPARAM, LPARAM data) {
    if (msg == BFFM_INITIALIZED && data) SendMessageW(h, BFFM_SETSELECTIONW, TRUE, data);
    return 0;
}
// SHBrowseForFolder works on Windows 7..11 without the IFileDialog COM dance; BIF_NEWDIALOGSTYLE gives the resizable dialog.
// 0.0.2 QA: modern Explorer-style folder picker (IFileOpenDialog + FOS_PICKFOLDERS, Vista/Win7+) with an address/path box.
// GUIDs are defined locally so no uuid.lib is needed. Falls back to SHBrowseForFolder if COM/the dialog is unavailable.
static const CLSID kClsidFileOpenDialog = {0xDC1C5A9C,0xE88A,0x4DDE,{0xA5,0xA1,0x60,0xF8,0x2A,0x20,0xAE,0xF7}};
static const IID   kIidFileOpenDialog   = {0xD57C7288,0xD4AD,0x4768,{0xBE,0x02,0x9D,0x96,0x95,0x32,0xD9,0x60}};
static const IID   kIidShellItem        = {0x43826D1E,0xE718,0x42EE,{0xBC,0x55,0xA1,0xE2,0x61,0xC3,0x7B,0xFE}};
typedef HRESULT (WINAPI *PFN_SHCreateItemFromParsingName)(PCWSTR, IBindCtx*, REFIID, void**);
static int PickFolderModern(HWND owner, const std::wstring& title, std::wstring& out) { // 1 ok, 0 cancelled, -1 unavailable
    HRESULT hrInit = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    IFileOpenDialog* dlg = nullptr;
    int result = -1;
    if (SUCCEEDED(CoCreateInstance(kClsidFileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, kIidFileOpenDialog, (void**)&dlg)) && dlg) {
        DWORD opts = 0; dlg->GetOptions(&opts);
        dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR);
        dlg->SetTitle(title.c_str());
        if (!out.empty()) {
            auto fn = (PFN_SHCreateItemFromParsingName)GetProcAddress(GetModuleHandleW(L"shell32.dll"), "SHCreateItemFromParsingName");
            IShellItem* init = nullptr;
            if (fn && SUCCEEDED(fn(out.c_str(), nullptr, kIidShellItem, (void**)&init)) && init) { dlg->SetFolder(init); init->Release(); }
        }
        HRESULT hr = dlg->Show(owner);
        if (SUCCEEDED(hr)) {
            IShellItem* item = nullptr;
            if (SUCCEEDED(dlg->GetResult(&item)) && item) {
                PWSTR path = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path) { out = path; CoTaskMemFree(path); result = out.empty() ? 0 : 1; }
                else result = 0;
                item->Release();
            } else result = 0;
        } else result = (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED)) ? 0 : -1;
        dlg->Release();
    }
    if (SUCCEEDED(hrInit)) CoUninitialize();
    return result;
}

bool PickFolder(HWND owner, const std::wstring& title, std::wstring& out) {
    int m = PickFolderModern(owner, title, out);
    if (m >= 0) return m == 1;
    LOGW(L"PickFolder: IFileOpenDialog unavailable, using SHBrowseForFolder");
    BROWSEINFOW bi{};
    bi.hwndOwner = owner;
    bi.lpszTitle = title.c_str();
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_VALIDATE | BIF_EDITBOX;
    bi.lpfn = BrowseCb;
    bi.lParam = out.empty() ? 0 : (LPARAM)out.c_str();
    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return false;
    wchar_t buf[MAX_PATH * 2] = {};
    bool ok = SHGetPathFromIDListW(pidl, buf) != FALSE;
    CoTaskMemFree(pidl);
    if (ok) out = buf;
    return ok && !out.empty();
}

// Game root = folder of the exe walked up until "<root>\<first segment of pakSubdir>" exists
// (ToF: ...\Hotta\Binaries\Win64\QRSL.exe -> root has "Hotta"; WuWa: ...\Client\Binaries\Win64\*.exe -> root has "Client").
std::wstring GameRootDir(const GameDef& g) {
    auto it = Cfg().games.find(g.id);
    if (it == Cfg().games.end() || it->second.exePath.empty()) return L"";
    std::wstring dir = ParentOf(it->second.exePath);
    if (!g.pakSubdir || !*g.pakSubdir) return dir;
    std::wstring first = g.pakSubdir;
    size_t sl = first.find_first_of(L"\\/");
    if (sl != std::wstring::npos) first.resize(sl);
    for (int up = 0; up < 6 && !dir.empty(); ++up) {
        if (IsDir(JoinPath(dir, first))) return dir;
        std::wstring parent = ParentOf(dir);
        if (parent == dir) break;
        dir = parent;
    }
    return L"";
}

bool CreateGameShortcut(const GameDef& g, bool withMods, std::wstring& err) {
    wchar_t desk[MAX_PATH];
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_DESKTOPDIRECTORY, nullptr, 0, desk))) { err = TT("shortcut.no_desktop", L"Không tìm thấy thư mục Desktop.", L"Desktop folder not found."); LOGE(L"Shortcut: %ls", err.c_str()); return false; }
    // MSIX installs cannot be started by their WindowsApps path; they expose an App Execution Alias instead.
    std::wstring target;
    if (CurrentInstallKind() == InstallKind::Msix) {
        wchar_t la[MAX_PATH];
        if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, la)))
            target = JoinPath(la, L"Microsoft\\WindowsApps\\YomiGameModLauncher.exe");
    } else {
        wchar_t me[MAX_PATH * 2]; DWORD n = GetModuleFileNameW(nullptr, me, MAX_PATH * 2);
        target.assign(me, n);
    }
    std::wstring name = std::wstring(Cfg().lang == 1 ? g.nameEn : g.nameVi) + (withMods ? L" (Yomi Mods)" : L" (Yomi)");
    for (auto& c : name) if (wcschr(L"\\/:*?\"<>|", c)) c = L'-';
    std::wstring lnk = JoinPath(desk, name + L".lnk");
    std::wstring args = std::wstring(L"--launch ") + g.id + (withMods ? L" --mods" : L"");
    IShellLinkW* sl = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&sl);
    if (FAILED(hr) || !sl) { err = TT("shortcut.failed", L"Không tạo được shortcut.", L"Cannot create the shortcut."); LOGE(L"Shortcut: %ls (0x%08lx)", err.c_str(), (unsigned long)hr); return false; }
    sl->SetPath(target.c_str());
    sl->SetArguments(args.c_str());
    sl->SetWorkingDirectory(ExeDir().c_str());
    sl->SetDescription((std::wstring(YOMI_APP_NAME) + L" - " + g.nameEn).c_str());
    const GameState& st = StateOf(g);
    if (!st.exePath.empty() && PathExists(st.exePath)) sl->SetIconLocation(st.exePath.c_str(), 0);  // the user's own game icon
    else sl->SetIconLocation(target.c_str(), 0);
    IPersistFile* pf = nullptr;
    hr = sl->QueryInterface(IID_IPersistFile, (void**)&pf);
    if (SUCCEEDED(hr) && pf) { hr = pf->Save(lnk.c_str(), TRUE); pf->Release(); }
    sl->Release();
    if (FAILED(hr)) { err = std::wstring(TT("shortcut.cannot_save", L"Không lưu được shortcut: ", L"Cannot save shortcut: ")) + lnk; LOGE(L"Shortcut: %ls (0x%08lx)", err.c_str(), (unsigned long)hr); return false; }
    SHChangeNotify(SHCNE_CREATE, SHCNF_PATHW, lnk.c_str(), nullptr);
    LOGI(L"Shortcut created: %ls -> %ls %ls", lnk.c_str(), target.c_str(), args.c_str());
    return true;
}

} // namespace yomi
