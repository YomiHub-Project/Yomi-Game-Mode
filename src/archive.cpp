// archive.cpp - mod archive extraction (owner: Claude). 0.0.2
//   .zip -> miniz (util.cpp ExtractZip)
//   .7z  -> embedded LZMA SDK decoder (public domain, third_party/lzma), read through a Win32 HANDLE so
//           Unicode paths work on every Windows version
//   .rar -> external tool already on the PC: 7-Zip (7z.exe), WinRAR (UnRAR.exe) or Windows tar.exe (libarchive).
//           unRAR source cannot be embedded in a GPL-3.0 program, so we never ship it.
// Every entry path is checked (no "..", no drive, no absolute path) before anything is written.
#include "core.h"

extern "C" {
#include "../third_party/lzma/7z.h"
#include "../third_party/lzma/7zAlloc.h"
#include "../third_party/lzma/7zCrc.h"
#include "../third_party/lzma/7zTypes.h"
}

namespace yomi {

static std::wstring Ext(const std::wstring& p) {
    size_t d = p.find_last_of(L'.'), s = p.find_last_of(L"\\/");
    if (d == std::wstring::npos || (s != std::wstring::npos && d < s)) return L"";
    std::wstring e = p.substr(d);
    for (auto& c : e) c = (wchar_t)towlower(c);
    return e;
}

bool IsArchiveFile(const std::wstring& path) {
    std::wstring e = Ext(path);
    return e == L".zip" || e == L".7z" || e == L".rar";
}

// Normalizes an archive entry name to a safe relative Windows path; returns false if it would escape destDir.
static bool SafeRelative(std::wstring name, std::wstring& out) {
    for (auto& c : name) if (c == L'/') c = L'\\';
    while (!name.empty() && name[0] == L'\\') return false;           // absolute
    if (name.find(L':') != std::wstring::npos) return false;          // drive / ADS
    std::wstring res, part;
    size_t i = 0;
    while (i <= name.size()) {
        size_t j = name.find(L'\\', i);
        if (j == std::wstring::npos) j = name.size();
        part = name.substr(i, j - i);
        i = j + 1;
        if (part.empty() || part == L".") continue;
        if (part == L"..") return false;
        for (auto& c : part) if (c < 32 || wcschr(L"<>\"|?*", c)) c = L'_';
        while (!part.empty() && (part.back() == L' ' || part.back() == L'.')) part.pop_back();  // Windows trims these
        if (part.empty()) continue;
        if (!res.empty()) res += L'\\';
        res += part;
    }
    if (res.empty()) return false;
    out = res;
    return true;
}

// ---------------------------------------------------------------- 7z (LZMA SDK)
struct HandleInStream {
    ISeekInStream vt;
    HANDLE h;
};
static SRes HRead(ISeekInStreamPtr pp, void* buf, size_t* size) {
    const HandleInStream* p = (const HandleInStream*)pp;
    size_t want = *size, done = 0;
    while (done < want) {
        DWORD chunk = (DWORD)std::min<size_t>(want - done, 1u << 20), got = 0;
        if (!ReadFile(p->h, (BYTE*)buf + done, chunk, &got, nullptr)) { *size = done; return SZ_ERROR_READ; }
        if (got == 0) break;
        done += got;
    }
    *size = done;
    return SZ_OK;
}
static SRes HSeek(ISeekInStreamPtr pp, Int64* pos, ESzSeek origin) {
    const HandleInStream* p = (const HandleInStream*)pp;
    LARGE_INTEGER d, nw; d.QuadPart = *pos;
    DWORD m = origin == SZ_SEEK_SET ? FILE_BEGIN : origin == SZ_SEEK_CUR ? FILE_CURRENT : FILE_END;
    if (!SetFilePointerEx(p->h, d, &nw, m)) return SZ_ERROR_READ;
    *pos = nw.QuadPart;
    return SZ_OK;
}

// 0.0.3: user-readable, translated (vi/en) archive errors. Technical detail stays in the log.
static const wchar_t* SzErr(SRes r) {
    switch (r) {
    case SZ_ERROR_UNSUPPORTED: return TT("archive.7z_unsupported", L"Tệp .7z dùng mật khẩu hoặc kiểu nén chưa hỗ trợ. Hãy giải nén bằng 7-Zip rồi nhập thư mục.",
                                         L"The .7z is password-protected or uses an unsupported method. Extract it with 7-Zip and import the folder.");
    case SZ_ERROR_MEM:         return TT("archive.7z_mem", L"Không đủ bộ nhớ để giải nén tệp .7z.", L"Not enough memory to extract the .7z.");
    case SZ_ERROR_CRC:
    case SZ_ERROR_DATA:        return TT("archive.damaged", L"Tệp nén bị hỏng hoặc tải về chưa đủ. Hãy tải lại.", L"The archive is damaged or incomplete. Please download it again.");
    case SZ_ERROR_NO_ARCHIVE:
    case SZ_ERROR_ARCHIVE:     return TT("archive.not_archive", L"Tệp không phải là tệp nén hợp lệ.", L"The file is not a valid archive.");
    case SZ_ERROR_READ:        return TT("archive.read_error", L"Không đọc được tệp nén (ổ đĩa lỗi hoặc tệp đang bị chiếm).", L"Cannot read the archive (disk error or file in use).");
    default:                   return TT("archive.unknown", L"Giải nén thất bại vì lỗi không xác định.", L"Extraction failed with an unknown error.");
    }
}

static bool Extract7z(const std::wstring& archive, const std::wstring& destDir, std::wstring& err, std::function<void(int)> pct) {
    HANDLE h = CreateFileW(archive.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) { err = std::wstring(TT("archive.cannot_open", L"Không mở được tệp: ", L"Cannot open file: ")) + archive; return false; }
    static const ISzAlloc alloc = { SzAlloc, SzFree };
    static bool crcInit = false;
    if (!crcInit) { CrcGenerateTable(); crcInit = true; }

    HandleInStream in{};
    in.vt.Read = HRead; in.vt.Seek = HSeek; in.h = h;
    CLookToRead2 look{};
    LookToRead2_CreateVTable(&look, False);
    const size_t kBuf = (size_t)1 << 18;
    look.buf = (Byte*)ISzAlloc_Alloc(&alloc, kBuf);
    look.bufSize = kBuf;
    look.realStream = &in.vt;
    LookToRead2_INIT(&look)

    CSzArEx db;
    SzArEx_Init(&db);
    bool ok = false;
    SRes res = look.buf ? SzArEx_Open(&db, &look.vt, &alloc, &alloc) : SZ_ERROR_MEM;
    if (res == SZ_OK) {
        UInt32 blockIndex = 0xFFFFFFFF;
        Byte* outBuf = nullptr; size_t outBufSize = 0;
        std::vector<UInt16> name;
        ok = true;
        for (UInt32 i = 0; i < db.NumFiles; ++i) {
            size_t len = SzArEx_GetFileNameUtf16(&db, i, nullptr);
            name.assign(len + 1, 0);
            SzArEx_GetFileNameUtf16(&db, i, name.data());
            std::wstring entry((const wchar_t*)name.data());
            std::wstring rel;
            if (!SafeRelative(entry, rel)) {
                if (entry.empty()) continue;
                LOGW(L"7z: unsafe entry skipped: %ls", entry.c_str());
                continue;
            }
            std::wstring target = JoinPath(destDir, rel);
            if (SzArEx_IsDir(&db, i)) { EnsureDir(target); continue; }
            size_t offset = 0, processed = 0;
            res = SzArEx_Extract(&db, &look.vt, i, &blockIndex, &outBuf, &outBufSize, &offset, &processed, &alloc, &alloc);
            if (res != SZ_OK) { err = SzErr(res); ok = false; break; }
            EnsureDir(ParentOf(target));
            HANDLE o = CreateFileW(target.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (o == INVALID_HANDLE_VALUE) { err = std::wstring(TT("archive.cannot_create", L"Không tạo được tệp (thiếu quyền ghi?): ", L"Cannot create file (no write permission?): ")) + target; ok = false; break; }
            const Byte* p = outBuf + offset; size_t left = processed; bool wok = true;
            while (left) {
                DWORD n = (DWORD)std::min<size_t>(left, 1u << 20), w = 0;
                if (!WriteFile(o, p, n, &w, nullptr) || w != n) { wok = false; break; }
                p += n; left -= n;
            }
            if (SzBitWithVals_Check(&db.MTime, i)) {
                FILETIME ft; ft.dwLowDateTime = db.MTime.Vals[i].Low; ft.dwHighDateTime = db.MTime.Vals[i].High;
                SetFileTime(o, nullptr, nullptr, &ft);
            }
            CloseHandle(o);
            if (!wok) { err = std::wstring(TT("archive.write_failed", L"Ghi tệp thất bại (ổ đĩa đầy?): ", L"Write failed (disk full?): ")) + target; ok = false; break; }
            if (pct && db.NumFiles) pct((int)((i + 1) * 100ull / db.NumFiles));
        }
        ISzAlloc_Free(&alloc, outBuf);
    } else {
        err = SzErr(res);
    }
    SzArEx_Free(&db, &alloc);
    ISzAlloc_Free(&alloc, look.buf);
    CloseHandle(h);
    if (!ok) LOGE(L"Extract 7z %ls failed: %ls", archive.c_str(), err.c_str());
    return ok;
}

// ---------------------------------------------------------------- .rar through tools already on the PC
static std::wstring RegString(HKEY root, const wchar_t* key, const wchar_t* value, REGSAM view) {
    HKEY h; std::wstring out;
    if (RegOpenKeyExW(root, key, 0, KEY_READ | view, &h) != ERROR_SUCCESS) return out;
    wchar_t buf[MAX_PATH * 2]; DWORD sz = sizeof(buf), type = 0;
    if (RegQueryValueExW(h, value, nullptr, &type, (BYTE*)buf, &sz) == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ)) {
        buf[std::min<DWORD>(sz / sizeof(wchar_t), MAX_PATH * 2 - 1)] = 0;
        out = buf;
    }
    RegCloseKey(h);
    return out;
}

struct RarTool { std::wstring exe; int kind; };  // 0 = 7z, 1 = UnRAR, 2 = tar
static bool FindRarTool(RarTool& t) {
    const REGSAM views[] = { KEY_WOW64_64KEY, KEY_WOW64_32KEY };
    for (REGSAM v : views) {
        for (HKEY root : { HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER }) {
            std::wstring p = RegString(root, L"SOFTWARE\\7-Zip", L"Path64", v);
            if (p.empty()) p = RegString(root, L"SOFTWARE\\7-Zip", L"Path", v);
            if (!p.empty() && PathExists(JoinPath(p, L"7z.exe"))) { t = { JoinPath(p, L"7z.exe"), 0 }; return true; }
        }
    }
    for (REGSAM v : views) {
        std::wstring w = RegString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WinRAR", L"exe64", v);
        if (w.empty()) w = RegString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WinRAR", L"exe32", v);
        if (!w.empty()) {
            std::wstring u = JoinPath(ParentOf(w), L"UnRAR.exe");
            if (PathExists(u)) { t = { u, 1 }; return true; }
        }
    }
    wchar_t pf[MAX_PATH];
    const wchar_t* envs[] = { L"ProgramW6432", L"ProgramFiles", L"ProgramFiles(x86)" };
    for (auto e : envs) {
        if (!GetEnvironmentVariableW(e, pf, MAX_PATH)) continue;
        if (PathExists(JoinPath(pf, L"7-Zip\\7z.exe"))) { t = { JoinPath(pf, L"7-Zip\\7z.exe"), 0 }; return true; }
        if (PathExists(JoinPath(pf, L"WinRAR\\UnRAR.exe"))) { t = { JoinPath(pf, L"WinRAR\\UnRAR.exe"), 1 }; return true; }
    }
    wchar_t sys[MAX_PATH];
    if (GetSystemDirectoryW(sys, MAX_PATH)) {
        std::wstring tar = JoinPath(sys, L"tar.exe");   // Windows 10 1803+ (libarchive reads RAR)
        if (PathExists(tar)) { t = { tar, 2 }; return true; }
    }
    return false;
}

static bool RunHidden(const std::wstring& cmdline, const std::wstring& cwd, DWORD timeoutMs, DWORD& exitCode, std::wstring& err) {
    STARTUPINFOW si{}; si.cb = sizeof(si); si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi{};
    std::vector<wchar_t> buf(cmdline.begin(), cmdline.end()); buf.push_back(0);
    if (!CreateProcessW(nullptr, buf.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, cwd.empty() ? nullptr : cwd.c_str(), &si, &pi)) {
        err = std::wstring(TT("archive.cannot_start", L"Không chạy được công cụ giải nén: ", L"Cannot start the extractor: ")) + cmdline; return false;
    }
    DWORD w = WaitForSingleObject(pi.hProcess, timeoutMs);
    if (w == WAIT_TIMEOUT) { TerminateProcess(pi.hProcess, 1); err = TT("archive.timeout", L"Giải nén quá 10 phút nên đã bị dừng.", L"Extraction took more than 10 minutes and was stopped."); }
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    return w == WAIT_OBJECT_0;
}

static bool ExtractRar(const std::wstring& archive, const std::wstring& destDir, std::wstring& err, std::function<void(int)> pct) {
    RarTool t;
    if (!FindRarTool(t)) {
        err = TT("archive.no_rar_tool", L"Không tìm thấy công cụ giải nén .rar. Hãy cài 7-Zip (miễn phí) hoặc WinRAR rồi thử lại.",
                 L"No .rar extractor found. Please install 7-Zip (free) or WinRAR and try again.");
        LOGE(L"Extract rar %ls: %ls", archive.c_str(), err.c_str());
        return false;
    }
    EnsureDir(destDir);
    std::wstring cmd;
    if (t.kind == 0)      cmd = L"\"" + t.exe + L"\" x -y -bso0 -bsp0 -o\"" + destDir + L"\" -- \"" + archive + L"\"";
    else if (t.kind == 1) cmd = L"\"" + t.exe + L"\" x -y -o+ -inul -- \"" + archive + L"\" \"" + destDir + L"\\\"";
    else                  cmd = L"\"" + t.exe + L"\" -xf \"" + archive + L"\" -C \"" + destDir + L"\"";
    LOGI(L"Extract rar with %ls", t.exe.c_str());
    if (pct) pct(10);
    DWORD code = 1;
    if (!RunHidden(cmd, destDir, 10 * 60 * 1000, code, err)) { LOGE(L"Extract rar %ls: %ls", archive.c_str(), err.c_str()); return false; }
    if (code != 0) {
        LOGW(L"Extractor %ls exit code %lu", FileNameOf(t.exe).c_str(), code);
        err = TT("archive.rar_failed", L"Tệp .rar hỏng, có mật khẩu hoặc không được hỗ trợ.", L"The .rar is damaged, password-protected or unsupported.");
        LOGE(L"Extract rar %ls: %ls", archive.c_str(), err.c_str());
        return false;
    }
    if (pct) pct(100);
    return true;
}

bool ExtractArchive(const std::wstring& archive, const std::wstring& destDir, std::wstring& err, std::function<void(int)> pct) {
    std::wstring e = Ext(archive);
    DWORD t0 = GetTickCount();
    bool ok;
    if (!EnsureDir(destDir)) { err = std::wstring(TT("archive.cannot_create_dir", L"Không tạo được thư mục: ", L"Cannot create folder: ")) + destDir; LOGE(L"%ls", err.c_str()); return false; }
    if (e == L".zip")      ok = ExtractZip(archive, destDir, err, pct);
    else if (e == L".7z")  ok = Extract7z(archive, destDir, err, pct);
    else if (e == L".rar") ok = ExtractRar(archive, destDir, err, pct);
    else {
        err = TT("archive.unsupported", L"Định dạng không hỗ trợ (chỉ .zip, .7z, .rar).", L"Unsupported format (only .zip, .7z, .rar).");
        LOGE(L"ExtractArchive %ls: %ls", archive.c_str(), err.c_str());
        return false;
    }
    if (ok) LOGI(L"Extracted %ls in %lu ms", FileNameOf(archive).c_str(), GetTickCount() - t0);
    return ok;
}

} // namespace yomi
