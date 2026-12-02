// archive.cpp - mod archive extraction (owner: Claude). 0.0.2
//   .zip -> miniz (util.cpp ExtractZip)
//   .7z  -> embedded LZMA SDK decoder (public domain, third_party/lzma), read through a Win32 HANDLE so
//           Unicode paths work on every Windows version
//   .rar -> external tool already on the PC: 7-Zip (7z.exe), WinRAR (UnRAR.exe) or Windows tar.exe (libarchive).
//           unRAR source cannot be embedded in a GPL-3.0 program, so we never ship it.
// Every entry path is checked (no "..", no drive, no absolute path) before anything is written.
// 0.0.5 (sheet "Rar/Zip Unpack Project": PeaZip, libarchive, mholt/archiver, ratarmount, ZipXtract, Keka, MacPacker, HatchZip):
//   - format from magic bytes (DetectArchiveFormat), not only from the extension
//   - .tar/.gz/.tgz/.xz/.txz/.bz2/.tbz2/.cab/.iso/.zipx via 7-Zip / PeaZip's 7z.exe or Windows tar.exe (libarchive)
//   - split archives (.7z.001, .zip.001, .part1.rar) via 7z.exe / UnRAR.exe; a later part picked by mistake -> clear message
//   - built-in decoder failed (zip64/deflate64/zipx, 7z with BCJ2/PPMd/password) -> retried with 7z.exe when present
//   - an archive that only contains one inner archive is extracted once more (nested)
//   External tools are run with their own path-safety (7-Zip drops "..", bsdtar refuses ".."/absolute paths without -P) and the
//   result is checked afterwards: anything that is a reparse point is removed.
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

static bool EndsWithI(const std::wstring& s, const wchar_t* suf) {
    size_t n = wcslen(suf);
    return s.size() >= n && IEquals(s.substr(s.size() - n), suf);
}
bool IsArchiveFile(const std::wstring& path) {
    std::wstring e = Ext(path);
    static const wchar_t* const exts[] = { L".zip", L".7z", L".rar", L".tar", L".gz", L".tgz", L".xz", L".txz", L".bz2", L".tbz2",
                                           L".tbz", L".cab", L".iso", L".zipx", L".001", L".fantome" /* 0.0.9 LoL (zip) */,
                                           // 0.0.5 (ip7z/7zip bundled 7zz.exe): more formats 7-Zip reads
                                           L".zst", L".tzst", L".lzma", L".wim", L".lzh", L".lha", L".arj", L".z", L".taz", L".dmg", L".vhd",
                                           L".msi", L".rpm", L".deb", L".cpio", L".squashfs" };
    for (auto x : exts) if (e == x) return true;
    // 0.0.5 QA fix (Claude): later volumes (".002", ".r00") must reach ExtractArchive so the user gets "pick the first part",
    // and a renamed archive ("mod.bin" that is really a zip) is recognised by its magic bytes.
    if (e.size() == 4 && ((iswdigit(e[1]) && iswdigit(e[2]) && iswdigit(e[3])) || (e[1] == L'r' && iswdigit(e[2]) && iswdigit(e[3]))))
        return true;
    if (e == L".pak" || e == L".exe" || e == L".dll" || IsDir(path)) return false;
    return PathExists(path) && DetectArchiveFormat(path) != ArchiveFormat::Unknown;
}

std::wstring ArchiveBaseName(const std::wstring& path) {
    std::wstring n = FileNameOf(path);
    auto cut = [&](const wchar_t* suf) {
        size_t k = wcslen(suf);
        if (n.size() > k && EndsWithI(n, suf)) { n.resize(n.size() - k); return true; }
        return false;
    };
    // split volume suffix: ".001", ".part1.rar" / ".part01.rar"
    size_t d = n.find_last_of(L'.');
    if (d != std::wstring::npos && n.size() - d == 4 && iswdigit(n[d + 1]) && iswdigit(n[d + 2]) && iswdigit(n[d + 3])) n.resize(d);
    else {
        size_t p = n.rfind(L".part");
        if (p != std::wstring::npos && EndsWithI(n, L".rar") && p > 0) {
            bool digits = p + 5 < n.size() - 4;
            for (size_t i = p + 5; i < n.size() - 4; ++i) if (!iswdigit(n[i])) digits = false;
            if (digits) n.resize(p + 0), n += L".rar";
        }
    }
    const wchar_t* dbl[] = { L".tar.gz", L".tar.xz", L".tar.bz2", L".tar.zst", L".tar.lzma", L".tar.z" };
    for (auto x : dbl) if (cut(x)) return n;
    d = n.find_last_of(L'.');
    if (d != std::wstring::npos && d > 0) {
        std::wstring e = n.substr(d);
        for (auto& c : e) c = (wchar_t)towlower(c);
        if (e.size() <= 9) n.resize(d);
    }
    return n.empty() ? FileNameOf(path) : n;
}

ArchiveFormat DetectArchiveFormat(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return ArchiveFormat::Unknown;
    std::vector<unsigned char> b(0x8010, 0);
    DWORD got = 0;
    ReadFile(h, b.data(), (DWORD)b.size(), &got, nullptr);
    CloseHandle(h);
    auto at = [&](size_t off, const char* sig, size_t n) { return got >= off + n && memcmp(b.data() + off, sig, n) == 0; };
    if (at(0, "PK\x03\x04", 4) || at(0, "PK\x05\x06", 4) || at(0, "PK\x07\x08", 4)) return ArchiveFormat::Zip;
    if (at(0, "7z\xBC\xAF\x27\x1C", 6))   return ArchiveFormat::SevenZip;
    if (at(0, "Rar!\x1A\x07", 6))           return ArchiveFormat::Rar;
    if (at(257, "ustar", 5))                 return ArchiveFormat::Tar;
    if (at(0, "\x1F\x8B", 2))               return ArchiveFormat::Gzip;
    if (at(0, "\xFD" "7zXZ\x00", 6))         return ArchiveFormat::Xz;
    if (at(0, "BZh", 3))                     return ArchiveFormat::Bzip2;
    if (at(0, "MSCF", 4))                    return ArchiveFormat::Cab;
    if (at(0x8001, "CD001", 5))              return ArchiveFormat::Iso;
    return ArchiveFormat::Unknown;
}

// ".7z.002", ".zip.003", ".part2.rar", ".r00" -> this is NOT the first volume.
static bool IsLaterVolume(const std::wstring& path) {
    std::wstring n = FileNameOf(path);
    for (auto& c : n) c = (wchar_t)towlower(c);
    size_t d = n.find_last_of(L'.');
    if (d != std::wstring::npos && n.size() - d == 4 && iswdigit(n[d + 1]) && iswdigit(n[d + 2]) && iswdigit(n[d + 3]))
        return n.substr(d) != L".001";
    size_t p = n.rfind(L".part");
    if (p != std::wstring::npos && EndsWithI(n, L".rar")) {
        int num = _wtoi(n.c_str() + p + 5);
        return num > 1;
    }
    if (d != std::wstring::npos && n.size() - d == 4 && n[d + 1] == L'r' && iswdigit(n[d + 2]) && iswdigit(n[d + 3])) return true;
    return false;
}
static bool IsSplitFirst(const std::wstring& path) {
    std::wstring n = FileNameOf(path);
    for (auto& c : n) c = (wchar_t)towlower(c);
    return EndsWithI(n, L".001") || (n.find(L".part1.rar") != std::wstring::npos) || (n.find(L".part01.rar") != std::wstring::npos) ||
           (n.find(L".part001.rar") != std::wstring::npos);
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

struct ExtTools { std::wstring sevenZip, unrar, tar; };
// 0.0.5 (chủ dự án 23:54: tích hợp https://github.com/ip7z/7zip): 7zz.exe built from 7-Zip's Alone2 bundle ships next to the app
// in ExeDir()\7z\ (separate LGPL program + License.txt, not linked into this GPL exe). It is preferred over anything on the PC.
static std::wstring BundledSevenZip() {
    const wchar_t* names[] = { L"7z\\7zz.exe", L"7z\\7za.exe", L"7z\\7z.exe" };
    for (auto n : names) { std::wstring p = JoinPath(ExeDir(), n); if (PathExists(p)) return p; }
    return L"";
}
// 0.0.6 (gist dansmith65/Install-7zip.ps1): version of the bundled 7zz.exe (third_party/7zip, ip7z/7zip tag) and of a 7-Zip installed
// on the PC (Uninstall "DisplayVersion"). A newer installed 7-Zip (e.g. after "Cập nhật 7-Zip") is preferred over the bundled one.
static const wchar_t* kBundled7zVersion = L"26.06";
static std::wstring Installed7zVersion(std::wstring* dirOut = nullptr) {
    const REGSAM views[] = { KEY_WOW64_64KEY, KEY_WOW64_32KEY };
    for (REGSAM v : views) {
        std::wstring ver = RegString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\7-Zip", L"DisplayVersion", v);
        if (ver.empty()) continue;
        std::wstring dir = RegString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\7-Zip", L"Path64", v);
        if (dir.empty()) dir = RegString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\7-Zip", L"Path", v);
        if (dirOut) *dirOut = dir;
        size_t sp = ver.find(L' '); if (sp != std::wstring::npos) ver.resize(sp);   // "26.06 (x64)"
        return ver;
    }
    return L"";
}
static ExtTools FindTools() {
    ExtTools t;
    t.sevenZip = BundledSevenZip();
    {   // 0.0.6: a newer system 7-Zip wins over the bundled copy
        std::wstring dir, iv = Installed7zVersion(&dir);
        if (!iv.empty() && !dir.empty() && PathExists(JoinPath(dir, L"7z.exe")) && (t.sevenZip.empty() || CompareVersions(iv, kBundled7zVersion) > 0))
            t.sevenZip = JoinPath(dir, L"7z.exe");
    }
    const REGSAM views[] = { KEY_WOW64_64KEY, KEY_WOW64_32KEY };
    for (REGSAM v : views) {
        for (HKEY root : { HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER }) {
            if (!t.sevenZip.empty()) break;
            std::wstring p = RegString(root, L"SOFTWARE\\7-Zip", L"Path64", v);
            if (p.empty()) p = RegString(root, L"SOFTWARE\\7-Zip", L"Path", v);
            if (!p.empty() && PathExists(JoinPath(p, L"7z.exe"))) t.sevenZip = JoinPath(p, L"7z.exe");
        }
        if (t.unrar.empty()) {
            std::wstring w = RegString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WinRAR", L"exe64", v);
            if (w.empty()) w = RegString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WinRAR", L"exe32", v);
            if (!w.empty() && PathExists(JoinPath(ParentOf(w), L"UnRAR.exe"))) t.unrar = JoinPath(ParentOf(w), L"UnRAR.exe");
        }
    }
    wchar_t pf[MAX_PATH];
    const wchar_t* envs[] = { L"ProgramW6432", L"ProgramFiles", L"ProgramFiles(x86)", L"LOCALAPPDATA" };
    for (auto e : envs) {
        if (!GetEnvironmentVariableW(e, pf, MAX_PATH)) continue;
        const wchar_t* sz[] = { L"7-Zip\\7z.exe", L"PeaZip\\res\\bin\\7z\\7z.exe", L"Programs\\PeaZip\\res\\bin\\7z\\7z.exe" };
        for (auto x : sz) if (t.sevenZip.empty() && PathExists(JoinPath(pf, x))) t.sevenZip = JoinPath(pf, x);
        if (t.unrar.empty() && PathExists(JoinPath(pf, L"WinRAR\\UnRAR.exe"))) t.unrar = JoinPath(pf, L"WinRAR\\UnRAR.exe");
    }
    wchar_t sys[MAX_PATH];
    if (GetSystemDirectoryW(sys, MAX_PATH)) {
        std::wstring tar = JoinPath(sys, L"tar.exe");   // Windows 10 1803+ (libarchive: tar, gz, xz, bz2, rar, cab, iso, zip)
        if (PathExists(tar)) t.tar = tar;
    }
    return t;
}
std::wstring ArchiveToolsStatus() {
    ExtTools t = FindTools();
    std::wstring none = TT("archive.tool_none", L"không có", L"none");
    std::wstring bundled = BundledSevenZip();
    if (!bundled.empty())
        return std::wstring(TT("archive.bundled_7z", L"7-Zip (đi kèm, ip7z/7zip): ", L"7-Zip (bundled, ip7z/7zip): ")) + bundled +
               L" · " + TT("archive.builtin", L"tích hợp: zip, 7z", L"built-in: zip, 7z") +
               L" · WinRAR: " + (t.unrar.empty() ? none : t.unrar) + L" · tar.exe: " + (t.tar.empty() ? none : t.tar);
    return L"7-Zip/PeaZip: " + (t.sevenZip.empty() ? none : t.sevenZip) + L" · WinRAR: " + (t.unrar.empty() ? none : t.unrar) +
           L" · tar.exe (libarchive): " + (t.tar.empty() ? none : t.tar) + L" · " + TT("archive.builtin", L"tích hợp: zip, 7z", L"built-in: zip, 7z");
}

// ---------------------------------------------------------------- 0.0.6 7-Zip updater (ip7z/7zip GitHub releases, official installer /S)
bool CheckSevenZipUpdate(std::wstring& bundled, std::wstring& installed, std::wstring& latest, std::wstring& err) {
    err.clear();
    bundled = BundledSevenZip().empty() ? L"" : kBundled7zVersion;
    installed = Installed7zVersion();
    ReleaseInfo rel;
    if (!GetLatestRelease(L"ip7z", L"7zip", rel, err)) { latest.clear(); return false; }
    latest = rel.tag;
    if (!latest.empty() && (latest[0] == L'v' || latest[0] == L'V')) latest.erase(0, 1);
    LOGI(L"7-Zip: bundled %ls, installed %ls, latest %ls", bundled.c_str(), installed.empty() ? L"-" : installed.c_str(), latest.c_str());
    return true;
}
bool InstallSevenZipLatest(std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    err.clear();
    ReleaseInfo rel;
    if (!GetLatestRelease(L"ip7z", L"7zip", rel, err)) return false;
    SYSTEM_INFO si; GetNativeSystemInfo(&si);
    std::wstring want = si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64 ? L"-x64.exe" : si.wProcessorArchitecture == 12 /* ARM64 */ ? L"-arm64.exe" : L".exe";
    const ReleaseAsset* pick = nullptr;
    for (auto& a : rel.assets) {
        std::wstring n = a.name; for (auto& c : n) c = (wchar_t)towlower(c);
        if (n.compare(0, 2, L"7z") != 0 || n.size() < want.size() || n.compare(n.size() - want.size(), want.size(), want) != 0) continue;
        if (want == L".exe" && (n.find(L"-x64") != std::wstring::npos || n.find(L"-arm") != std::wstring::npos || n.find(L"extra") != std::wstring::npos)) continue;
        pick = &a; break;
    }
    if (!pick) { err = TT("7z.no_asset", L"Không tìm thấy bộ cài 7-Zip phù hợp trong bản phát hành mới nhất.", L"No matching 7-Zip installer in the latest release."); return false; }
    std::wstring dst = JoinPath(TempDir(), pick->name);
    if (progress) progress(5, pick->name);
    if (!HttpDownloadFile(pick->url, dst, err, [&](ULONGLONG d, ULONGLONG t) { if (progress && t) progress(5 + (int)(d * 80 / t), pick->name); })) return false;
    if (progress) progress(88, TT("7z.installing", L"Đang cài 7-Zip (cần quyền Administrator)…", L"Installing 7-Zip (Administrator rights needed)…"));
    SHELLEXECUTEINFOW se = { sizeof(se) };
    se.fMask = SEE_MASK_NOCLOSEPROCESS; se.lpVerb = L"runas"; se.lpFile = dst.c_str(); se.lpParameters = L"/S"; se.nShow = SW_HIDE;
    if (!ShellExecuteExW(&se) || !se.hProcess) { err = TT("hmm.uac_cancel", L"Đã huỷ hoặc không được cấp quyền Administrator.", L"Cancelled or Administrator rights were not granted."); DeleteFileW(dst.c_str()); return false; }
    WaitForSingleObject(se.hProcess, 300000);
    DWORD code = 1; GetExitCodeProcess(se.hProcess, &code); CloseHandle(se.hProcess);
    DeleteFileW(dst.c_str());
    if (code != 0) { err = TT("7z.install_fail", L"Bộ cài 7-Zip báo lỗi.", L"The 7-Zip installer reported an error."); LOGE(L"7-Zip installer exit %lu", code); return false; }
    if (progress) progress(100, L"7-Zip " + rel.tag);
    LOGI(L"7-Zip %ls installed (%ls)", rel.tag.c_str(), pick->name.c_str());
    return true;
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

// kind: 0 = 7z.exe, 1 = UnRAR.exe, 2 = tar.exe
static bool RunTool(int kind, const std::wstring& exe, const std::wstring& archive, const std::wstring& destDir, std::wstring& err) {
    std::wstring cmd, tarSrc;
    if (kind == 0)      cmd = L"\"" + exe + L"\" x -y -bso0 -bsp0 -p- -o\"" + destDir + L"\" -- \"" + archive + L"\"";
    else if (kind == 1) cmd = L"\"" + exe + L"\" x -y -o+ -p- -inul -- \"" + archive + L"\" \"" + destDir + L"\\\"";
    else {
        // 0.0.5 QA fix (Claude): Windows tar.exe (bsdtar 3.8) converts its arguments through the ANSI code page, so an archive named
        // "Skin … đỏ.tar.gz" fails with "Failed to open 'Skin … d?.tar.gz'", and "-C <dir>" fails when the folder has non-ANSI
        // characters. -> give tar an ASCII-only relative name inside destDir (hard link, else copy) and use destDir as the working
        // directory (CreateProcessW passes it as Unicode). The link/copy is deleted right after extraction.
        std::wstring ext = Ext(archive);
        std::wstring n = FileNameOf(archive);
        if (n.size() > 7 && EndsWithI(n, L".tar.gz")) ext = L".tar.gz";
        else if (n.size() > 7 && EndsWithI(n, L".tar.xz")) ext = L".tar.xz";
        else if (n.size() > 8 && EndsWithI(n, L".tar.bz2")) ext = L".tar.bz2";
        std::wstring asciiName = L"yomi-src-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount()) + ext;
        tarSrc = JoinPath(destDir, asciiName);
        if (!CreateHardLinkW(tarSrc.c_str(), archive.c_str(), nullptr) && !CopyFileW(archive.c_str(), tarSrc.c_str(), FALSE)) {
            err = std::wstring(TT("archive.cannot_copy", L"Không chuẩn bị được tệp nén để giải nén: ", L"Cannot prepare the archive for extraction: ")) + archive;
            return false;
        }
        cmd = L"\"" + exe + L"\" -xf \"" + asciiName + L"\"";
    }
    LOGI(L"Extract %ls with %ls", FileNameOf(archive).c_str(), exe.c_str());
    DWORD code = 1;
    bool ran = RunHidden(cmd, destDir, 10 * 60 * 1000, code, err);
    if (!tarSrc.empty()) DeleteFileW(tarSrc.c_str());
    if (!ran) return false;
    if (code != 0) {
        LOGW(L"Extractor %ls exit code %lu", FileNameOf(exe).c_str(), code);
        err = TT("archive.tool_failed", L"Tệp nén hỏng, có mật khẩu, thiếu phần (tệp chia nhỏ) hoặc không được hỗ trợ.",
                 L"The archive is damaged, password-protected, missing a part (split archive) or unsupported.");
        return false;
    }
    return true;
}

// Removes reparse points (symlinks/junctions) an external tool may have created - they could point outside destDir.
static void StripReparsePoints(const std::wstring& dir) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring n = fd.cFileName;
        if (n == L"." || n == L"..") continue;
        std::wstring p = JoinPath(dir, n);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
            LOGW(L"Archive: link entry removed: %ls", p.c_str());
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) RemoveDirectoryW(p.c_str()); else DeleteFileW(p.c_str());
        } else if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            StripReparsePoints(p);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static bool ExtractExternal(ArchiveFormat f, const std::wstring& archive, const std::wstring& destDir, std::wstring& err) {
    ExtTools t = FindTools();
    std::vector<std::pair<int, std::wstring>> order;
    bool split = IsSplitFirst(archive);
    if (!t.sevenZip.empty()) order.push_back({ 0, t.sevenZip });
    if (f == ArchiveFormat::Rar && !t.unrar.empty()) order.push_back({ 1, t.unrar });
    if (!split && !t.tar.empty() && f != ArchiveFormat::SevenZip) order.push_back({ 2, t.tar });
    if (order.empty()) {
        err = f == ArchiveFormat::Rar
            ? TT("archive.no_rar_tool", L"Không tìm thấy công cụ giải nén .rar. Hãy cài 7-Zip (miễn phí), PeaZip hoặc WinRAR rồi thử lại.",
                 L"No .rar extractor found. Please install 7-Zip (free), PeaZip or WinRAR and try again.")
            : TT("archive.need_7zip", L"Định dạng này cần 7-Zip hoặc PeaZip (miễn phí). Hãy cài rồi thử lại.",
                 L"This format needs 7-Zip or PeaZip (free). Please install one and try again.");
        return false;
    }
    std::wstring lastErr;
    for (auto& o : order) {
        if (RunTool(o.first, o.second, archive, destDir, lastErr)) { StripReparsePoints(destDir); return true; }
    }
    err = lastErr;
    return false;
}

// Counts real entries (ignores junk) and returns the single file when there is exactly one.
static int CountEntries(const std::wstring& dir, std::wstring& single) {
    int n = 0;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        std::wstring nm = fd.cFileName;
        if (nm == L"." || nm == L".." || IEquals(nm, L"__MACOSX") || IEquals(nm, L"Thumbs.db") || IEquals(nm, L"desktop.ini") ||
            IEquals(nm, L".DS_Store")) continue;
        ++n;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) single.clear(); else single = JoinPath(dir, nm);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return n;
}

static bool ExtractOne(const std::wstring& archive, const std::wstring& destDir, std::wstring& err, std::function<void(int)> pct) {
    if (IsLaterVolume(archive)) {
        err = TT("archive.not_first_part", L"Đây là phần sau của tệp nén chia nhỏ. Hãy chọn phần đầu (.001 hoặc .part1.rar) và để các phần cùng thư mục.",
                 L"This is a later part of a split archive. Pick the first part (.001 or .part1.rar) and keep all parts in the same folder.");
        return false;
    }
    ArchiveFormat f = DetectArchiveFormat(archive);
    std::wstring e = Ext(archive);
    if (f == ArchiveFormat::Unknown) {   // split .001 has the magic of the inner format only in part 1 (zip/7z/rar ok); else by ext
        if (e == L".zip" || e == L".zipx") f = ArchiveFormat::Zip;
        else if (e == L".7z") f = ArchiveFormat::SevenZip;
        else if (e == L".rar") f = ArchiveFormat::Rar;
    }
    bool split = IsSplitFirst(archive);
    if (pct) pct(5);
    bool ok = false;
    if (!split && f == ArchiveFormat::Zip && e != L".zipx") {
        ok = ExtractZip(archive, destDir, err, pct);
        if (!ok) { std::wstring e2; if (ExtractExternal(f, archive, destDir, e2)) { ok = true; err.clear(); LOGI(L"zip retried with external tool"); } }
    } else if (!split && f == ArchiveFormat::SevenZip) {
        ok = Extract7z(archive, destDir, err, pct);
        if (!ok) { std::wstring e2; if (ExtractExternal(f, archive, destDir, e2)) { ok = true; err.clear(); LOGI(L"7z retried with external tool"); } }
    } else if (f != ArchiveFormat::Unknown || split) {
        ok = ExtractExternal(f, archive, destDir, err);
    } else if (IsArchiveFile(archive) && !FindTools().sevenZip.empty()) {
        // 0.0.5: zst / wim / lzh / arj / dmg … -> 7-Zip decides (bundled 7zz.exe reads ~50 formats)
        ok = ExtractExternal(f, archive, destDir, err);
    } else {
        err = TT("archive.unsupported", L"Định dạng không hỗ trợ (zip, 7z, rar, tar, gz, xz, bz2, cab, iso, tệp chia phần).",
                 L"Unsupported format (zip, 7z, rar, tar, gz, xz, bz2, cab, iso, split archives).");
    }
    if (pct) pct(100);
    return ok;
}

bool ExtractArchive(const std::wstring& archive, const std::wstring& destDir, std::wstring& err, std::function<void(int)> pct) {
    DWORD t0 = GetTickCount();
    if (!EnsureDir(destDir)) { err = std::wstring(TT("archive.cannot_create_dir", L"Không tạo được thư mục: ", L"Cannot create folder: ")) + destDir; LOGE(L"%ls", err.c_str()); return false; }
    bool ok = ExtractOne(archive, destDir, err, pct);
    if (ok) {
        // nested: "mod.zip" that only contains "mod.7z" (or a .tar inside a .gz) -> extract the inner one once
        std::wstring single;
        if (CountEntries(destDir, single) == 1 && !single.empty() &&
            (IsArchiveFile(single) || DetectArchiveFormat(single) != ArchiveFormat::Unknown)) {
            std::wstring innerErr;
            std::wstring tmp = single + L".yomi-inner";
            if (MoveFileExW(single.c_str(), tmp.c_str(), MOVEFILE_REPLACE_EXISTING)) {
                std::wstring keepName = single;
                // keep the original name for format detection by extension
                std::wstring inner = JoinPath(TempDir(), FileNameOf(keepName));
                EnsureDir(TempDir());
                if (MoveFileExW(tmp.c_str(), inner.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED) &&
                    ExtractOne(inner, destDir, innerErr, nullptr)) {
                    DeleteFileW(inner.c_str());
                    LOGI(L"Nested archive %ls extracted", FileNameOf(keepName).c_str());
                } else {
                    MoveFileExW(PathExists(inner) ? inner.c_str() : tmp.c_str(), keepName.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED);
                    LOGW(L"Nested archive %ls kept as a file: %ls", FileNameOf(keepName).c_str(), innerErr.c_str());
                }
            }
        }
        LOGI(L"Extracted %ls in %lu ms", FileNameOf(archive).c_str(), GetTickCount() - t0);
    } else {
        LOGE(L"ExtractArchive %ls: %ls", archive.c_str(), err.c_str());
    }
    return ok;
}

} // namespace yomi
