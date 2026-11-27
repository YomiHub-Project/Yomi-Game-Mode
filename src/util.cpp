// util.cpp - file/string/shell helpers + zip extraction via miniz (owner: Claude).
#include "core.h"
#include <shellapi.h>
#include <shlobj.h>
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
    HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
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
    if (h == INVALID_HANDLE_VALUE) { err = L"Cannot open archive: " + zipPath; LOGE(L"Zip: %ls", err.c_str()); return false; }
    LARGE_INTEGER sz; GetFileSizeEx(h, &sz);
    mz_zip_archive zip; memset(&zip, 0, sizeof(zip));
    zip.m_pRead = ZipReadCb;
    zip.m_pIO_opaque = h;
    if (!mz_zip_reader_init(&zip, (mz_uint64)sz.QuadPart, 0)) {
        err = L"Not a valid .zip archive (" + Utf8ToW(mz_zip_get_error_string(mz_zip_get_last_error(&zip))) + L")";
        LOGE(L"Zip: %ls: %ls", zipPath.c_str(), err.c_str());
        CloseHandle(h);
        return false;
    }
    EnsureDir(destDir);
    mz_uint count = mz_zip_reader_get_num_files(&zip);
    bool ok = true;
    for (mz_uint i = 0; i < count && ok; ++i) {
        mz_zip_archive_file_stat st;
        if (!mz_zip_reader_file_stat(&zip, i, &st)) { ok = false; err = L"Corrupted zip entry"; break; }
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
        if (o == INVALID_HANDLE_VALUE) { ok = false; err = L"Cannot write " + out; break; }
        if (!mz_zip_reader_extract_to_callback(&zip, i, ZipWriteCb, o, 0)) {
            ok = false;
            err = L"Extract failed: " + name + L" (" + Utf8ToW(mz_zip_get_error_string(mz_zip_get_last_error(&zip))) + L")";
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
    wchar_t buf[160];
    swprintf(buf, 160, L"Windows %lu.%lu.%lu %ls (app %ls)", vi.dwMajorVersion, vi.dwMinorVersion, vi.dwBuildNumber,
             arch.c_str(), build);
    return buf;
}

std::wstring NowStamp() {
    SYSTEMTIME t; GetLocalTime(&t);
    wchar_t buf[32];
    swprintf(buf, 32, L"%04u-%02u-%02u %02u:%02u:%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    return buf;
}

} // namespace yomi
