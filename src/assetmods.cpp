// Yomi-Game Mod Launcher - asset-replacement skin mod management (owner: Antigravity).
// For games with GameDef::modType == ModType::Asset (0.0.4).
// Target: C++17, Win32 API only, Windows 7 SP1+ compatible, UTF-8 without BOM.
#include "ui.h"
#include "../third_party/miniz/miniz.h"

#include <algorithm>
#include <cstring>
#include <cwctype>
#include <map>
#include <utility>

namespace yomi {
namespace {

std::wstring TrimW(const std::wstring& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r' || s[a] == L'\n')) {
        ++a;
    }
    size_t b = s.size();
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == L'\r' || s[b - 1] == L'\n')) {
        --b;
    }
    return s.substr(a, b - a);
}

std::wstring ToLowerW(std::wstring s) {
    if (!s.empty()) {
        CharLowerBuffW(&s[0], static_cast<DWORD>(s.size()));
    }
    return s;
}

int ICompareW(const std::wstring& a, const std::wstring& b) {
    int cmp = CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE);
    if (cmp == 0) {
        std::wstring la = ToLowerW(a);
        std::wstring lb = ToLowerW(b);
        return (la < lb) ? -1 : (la > lb ? 1 : 0);
    }
    return cmp - 2;
}

bool EndsWithI(const std::wstring& s, const std::wstring& suffix) {
    if (s.size() < suffix.size()) return false;
    return IEquals(s.substr(s.size() - suffix.size()), suffix);
}

std::wstring NormalizeSlashes(std::wstring p) {
    for (wchar_t& ch : p) {
        if (ch == L'/') ch = L'\\';
    }
    return p;
}

std::wstring StripTrailingSlashes(std::wstring p) {
    p = NormalizeSlashes(std::move(p));
    while (p.size() > 3 && p.back() == L'\\') {
        p.pop_back();
    }
    if (p.size() == 2 && p[1] == L'\\') {
        p.pop_back();
    }
    return p;
}

std::wstring FormatWin32Error(DWORD code) {
    LPWSTR buf = nullptr;
    DWORD len = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, code, 0, reinterpret_cast<LPWSTR>(&buf), 0, nullptr);
    std::wstring msg;
    if (len > 0 && buf != nullptr) {
        msg.assign(buf, len);
        LocalFree(buf);
        msg = TrimW(msg);
    }
    if (msg.empty()) {
        msg = L"Win32 error " + std::to_wstring(code);
    }
    return msg;
}

// Validates a relative path inside a mod or target directory.
// Normalizes '/' -> '\' and rejects empty, rooted/UNC, drive letters/ADS, '.', '..', empty segments, and illegal chars.
bool IsSafeRelPath(const std::wstring& rawRel, std::wstring* outNormalized = nullptr) {
    if (rawRel.empty()) return false;
    std::wstring norm = NormalizeSlashes(rawRel);
    if (norm.empty() || norm[0] == L'\\' || norm.back() == L'\\') return false;
    if (norm.find(L':') != std::wstring::npos) return false;

    size_t pos = 0;
    while (pos <= norm.size()) {
        size_t next = norm.find(L'\\', pos);
        if (next == std::wstring::npos) next = norm.size();
        std::wstring seg = norm.substr(pos, next - pos);
        if (seg.empty() || seg == L"." || seg == L"..") return false;
        for (wchar_t c : seg) {
            if (static_cast<unsigned int>(c) < 32u || wcschr(L"<>\"|?*", c) != nullptr) {
                return false;
            }
        }
        bool onlyDotsOrSpaces = true;
        for (wchar_t c : seg) {
            if (c != L'.' && c != L' ') {
                onlyDotsOrSpaces = false;
                break;
            }
        }
        if (onlyDotsOrSpaces) return false;
        if (next == norm.size()) break;
        pos = next + 1;
    }

    if (outNormalized) *outNormalized = std::move(norm);
    return true;
}

std::wstring ResolveFullPath(const std::wstring& path) {
    if (path.empty()) return L"";
    DWORD needed = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
    if (needed == 0) return StripTrailingSlashes(path);
    std::vector<wchar_t> buf(needed + 1, L'\0');
    DWORD got = GetFullPathNameW(path.c_str(), needed + 1, buf.data(), nullptr);
    if (got == 0 || got > needed) return StripTrailingSlashes(path);
    return StripTrailingSlashes(std::wstring(buf.data(), got));
}

bool IsPathInsideDir(const std::wstring& baseDir, const std::wstring& candidatePath) {
    std::wstring base = ResolveFullPath(baseDir);
    std::wstring cand = ResolveFullPath(candidatePath);
    if (base.empty() || cand.empty()) return false;
    std::wstring prefix = base;
    if (prefix.back() != L'\\') prefix += L'\\';
    return IStartsWith(cand, prefix);
}

bool IsIgnoredAssetFile(const std::wstring& relPath) {
    std::wstring name = FileNameOf(relPath);
    if (name.empty()) return true;
    if (IStartsWith(name, L"preview.")) return true;
    if (IStartsWith(name, L"readme")) return true;
    if (EndsWithI(name, L".txt") || EndsWithI(name, L".md")) return true;
    return false;
}

std::wstring FindAssetPreview(const std::wstring& modDir) {
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(modDir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return L"";

    std::vector<std::wstring> files;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) continue;
        files.emplace_back(fd.cFileName);
    } while (FindNextFileW(h, &fd));
    FindClose(h);

    static const wchar_t* const kPreferred[] = {
        L"preview.png", L"preview.jpg", L"preview.jpeg", L"preview.bmp"
    };
    for (const wchar_t* pref : kPreferred) {
        for (const auto& fn : files) {
            if (IEquals(fn, pref)) {
                return JoinPath(modDir, fn);
            }
        }
    }
    return L"";
}

bool GetFileSize64(const std::wstring& path, ULONGLONG& outSize) {
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad)) {
        return false;
    }
    if ((fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        return false;
    }
    LARGE_INTEGER li;
    li.LowPart = fad.nFileSizeLow;
    li.HighPart = static_cast<LONG>(fad.nFileSizeHigh);
    outSize = static_cast<ULONGLONG>(li.QuadPart);
    return true;
}

struct FileEntryInfo {
    std::wstring rel;
    ULONGLONG size = 0;
};

bool CollectFilesRecursive(const std::wstring& rootDir, const std::wstring& relPrefix,
                           std::vector<FileEntryInfo>& out, bool& foundUnsafe) {
    WIN32_FIND_DATAW fd{};
    std::wstring curDir = relPrefix.empty() ? rootDir : JoinPath(rootDir, relPrefix);
    HANDLE h = FindFirstFileW(JoinPath(curDir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) {
        DWORD gle = GetLastError();
        return gle == ERROR_FILE_NOT_FOUND || gle == ERROR_NO_MORE_FILES;
    }

    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
            foundUnsafe = true;
            continue;
        }
        std::wstring seg = fd.cFileName;
        std::wstring rel = relPrefix.empty() ? seg : (relPrefix + L"\\" + seg);
        std::wstring normRel;
        if (!IsSafeRelPath(rel, &normRel)) {
            foundUnsafe = true;
            continue;
        }
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (!CollectFilesRecursive(rootDir, normRel, out, foundUnsafe)) {
                FindClose(h);
                return false;
            }
        } else {
            ULONGLONG sz = (static_cast<ULONGLONG>(fd.nFileSizeHigh) << 32) | fd.nFileSizeLow;
            out.push_back({std::move(normRel), sz});
        }
    } while (FindNextFileW(h, &fd));

    FindClose(h);
    return true;
}

bool IsReservedModFolderName(const std::wstring& name) {
    if (name.empty() || name[0] == L'.') return true;
    if (IEquals(name, L"_backup") || IEquals(name, L"_applied")) return true;
    if (IStartsWith(name, L"DISABLED")) return true;
    return false;
}

std::wstring SanitizeModFolderName(std::wstring raw) {
    raw = TrimW(raw);
    for (wchar_t& c : raw) {
        if (static_cast<unsigned int>(c) < 32u || wcschr(L"\\/:*?\"<>|", c) != nullptr) {
            c = L'_';
        }
    }
    while (!raw.empty() && (raw.back() == L' ' || raw.back() == L'.')) {
        raw.pop_back();
    }
    if (raw.empty() || IsReservedModFolderName(raw)) {
        raw = raw.empty() ? L"Mod" : (L"Mod_" + raw);
    }
    if (IsReservedModFolderName(raw)) {
        raw = L"Mod";
    }
    return raw;
}

std::wstring UniqueModFolderName(const std::wstring& modsRoot, const std::wstring& rawBase) {
    std::wstring cleanBase = SanitizeModFolderName(rawBase);
    std::wstring candidate = cleanBase;
    if (!PathExists(JoinPath(modsRoot, candidate))) {
        return candidate;
    }
    for (int i = 2; ; ++i) {
        candidate = cleanBase + L" (" + std::to_wstring(i) + L")";
        if (!PathExists(JoinPath(modsRoot, candidate))) {
            return candidate;
        }
    }
}

void CleanupEmptyParentDirs(std::wstring dir, const std::wstring& stopAtDir) {
    std::wstring stop = ResolveFullPath(stopAtDir);
    while (!dir.empty()) {
        std::wstring cur = ResolveFullPath(dir);
        if (cur.empty() || IEquals(cur, stop) || !IsPathInsideDir(stop, cur)) {
            break;
        }
        if (!RemoveDirectoryW(cur.c_str())) {
            break;
        }
        std::wstring parent = ParentOf(cur);
        if (parent == cur) break;
        dir = std::move(parent);
    }
}

// Pre-scans .zip archive entries so zip-slip attempts (e.g. "..\evil.dll") are rejected explicitly
// rather than silently skipped by ExtractZip.
bool ZipHasUnsafeEntry(const std::wstring& zipPath, std::wstring& badEntry) {
    if (!EndsWithI(zipPath, L".zip") && !EndsWithI(zipPath, L".fantome")) return false;   // 0.0.9: LoL .fantome = zip
    HANDLE h = CreateFileW(zipPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;

    auto readCb = [](void* opaque, mz_uint64 ofs, void* buf, size_t n) -> size_t {
        HANDLE fh = static_cast<HANDLE>(opaque);
        LARGE_INTEGER li;
        li.QuadPart = static_cast<LONGLONG>(ofs);
        if (!SetFilePointerEx(fh, li, nullptr, FILE_BEGIN)) return 0;
        size_t total = 0;
        while (total < n) {
            DWORD rd = 0;
            DWORD chunk = static_cast<DWORD>(std::min<size_t>(n - total, 1u << 20));
            if (!ReadFile(fh, static_cast<char*>(buf) + total, chunk, &rd, nullptr) || rd == 0) break;
            total += rd;
        }
        return total;
    };

    LARGE_INTEGER sz{};
    GetFileSizeEx(h, &sz);
    mz_zip_archive zip{};
    zip.m_pRead = readCb;
    zip.m_pIO_opaque = h;
    if (!mz_zip_reader_init(&zip, static_cast<mz_uint64>(sz.QuadPart), 0)) {
        CloseHandle(h);
        return false;
    }

    bool unsafe = false;
    mz_uint count = mz_zip_reader_get_num_files(&zip);
    for (mz_uint i = 0; i < count; ++i) {
        mz_zip_archive_file_stat st{};
        if (!mz_zip_reader_file_stat(&zip, i, &st)) continue;
        std::string raw = st.m_filename;
        std::wstring name;
        if ((st.m_bit_flag & (1u << 11)) != 0 ||
            MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, raw.data(), static_cast<int>(raw.size()), nullptr, 0) > 0) {
            name = Utf8ToW(raw);
        } else {
            int n = MultiByteToWideChar(437, 0, raw.data(), static_cast<int>(raw.size()), nullptr, 0);
            if (n > 0) {
                name.assign(static_cast<size_t>(n), L'\0');
                MultiByteToWideChar(437, 0, raw.data(), static_cast<int>(raw.size()), &name[0], n);
            }
        }
        std::wstring norm = NormalizeSlashes(name);
        while (!norm.empty() && norm.back() == L'\\') norm.pop_back();
        if (norm.empty()) continue;

        if (norm[0] == L'\\' || norm.find(L':') != std::wstring::npos) {
            badEntry = name;
            unsafe = true;
            break;
        }
        size_t pos = 0;
        while (pos <= norm.size()) {
            size_t next = norm.find(L'\\', pos);
            if (next == std::wstring::npos) next = norm.size();
            std::wstring seg = norm.substr(pos, next - pos);
            if (seg == L"..") {
                badEntry = name;
                unsafe = true;
                break;
            }
            if (next == norm.size()) break;
            pos = next + 1;
        }
        if (unsafe) break;
    }

    mz_zip_reader_end(&zip);
    CloseHandle(h);
    return unsafe;
}

struct AppliedLine {
    wchar_t kind = L'R';
    std::wstring rel;
};

bool ReadAppliedManifest(const std::wstring& appliedFile, std::vector<AppliedLine>& out, std::wstring& err) {
    out.clear();
    std::wstring content;
    if (!ReadTextFile(appliedFile, content)) {
        err = T("err.not_found");
        return false;
    }

    size_t pos = 0;
    while (pos < content.size()) {
        size_t nl = content.find(L'\n', pos);
        std::wstring line = (nl == std::wstring::npos) ? content.substr(pos) : content.substr(pos, nl - pos);
        pos = (nl == std::wstring::npos) ? content.size() : (nl + 1);
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        if (line.empty()) continue;
        if (line.size() < 3 || line[1] != L'\t' || (line[0] != L'R' && line[0] != L'N')) {
            continue;
        }
        std::wstring normRel;
        if (!IsSafeRelPath(line.substr(2), &normRel)) {
            err = TT("asset.bad_path", L"Mod chứa đường dẫn tệp không an toàn.", L"Mod contains an unsafe file path.");
            return false;
        }
        out.push_back({line[0], std::move(normRel)});
    }
    return true;
}

bool WriteAppliedManifest(const std::wstring& appliedFile, const std::vector<AppliedLine>& lines) {
    std::string utf8;
    for (const auto& l : lines) {
        utf8.push_back(l.kind == L'N' ? 'N' : 'R');
        utf8.push_back('\t');
        utf8 += WToUtf8(l.rel);
        utf8.push_back('\n');
    }
    return WriteFileBytes(appliedFile, utf8);
}

void PopulateModFilesFromDisk(AssetMod& m) {
    m.files.clear();
    m.size = 0;
    std::vector<FileEntryInfo> entries;
    bool foundUnsafe = false;
    CollectFilesRecursive(m.path, L"", entries, foundUnsafe);
    for (const auto& e : entries) {
        if (IsIgnoredAssetFile(e.rel)) continue;
        m.files.push_back(e.rel);
        m.size += e.size;
    }
    std::sort(m.files.begin(), m.files.end(), [](const std::wstring& a, const std::wstring& b) {
        return ICompareW(a, b) < 0;
    });
}

} // namespace

// ---- 0.0.9: assetWrap rules (The Witcher 3 mods\ / dlc\, cslol-manager installed\<mod>\)
static bool WildMatchI(const wchar_t* p, const wchar_t* s) {
    while (*p) {
        if (*p == L'*') {
            while (*p == L'*') ++p;
            if (!*p) return true;
            for (; *s; ++s) if (WildMatchI(p, s)) return true;
            return false;
        }
        if (!*s) return false;
        if (*p != L'?' && towlower(*p) != towlower(*s)) return false;
        ++p; ++s;
    }
    return *s == 0;
}

static std::vector<std::pair<std::wstring, std::wstring>> WrapRules(const GameDef& g) {
    std::vector<std::pair<std::wstring, std::wstring>> out;
    if (!g.assetWrap || !*g.assetWrap) return out;
    std::wstring all = g.assetWrap;
    size_t a = 0;
    while (a <= all.size()) {
        size_t b = all.find(L'|', a);
        if (b == std::wstring::npos) b = all.size();
        std::wstring item = all.substr(a, b - a);
        size_t eq = item.find(L'=');
        if (eq != std::wstring::npos && eq > 0 && eq + 1 < item.size()) out.emplace_back(item.substr(0, eq), item.substr(eq + 1));
        a = b + 1;
    }
    return out;
}

bool AssetWrapMatches(const GameDef& g, const std::wstring& topName, bool includeModWrap) {
    for (const auto& r : WrapRules(g)) {
        if (r.second == L"{mod}" && !includeModWrap) continue;
        if (IEquals(topName, r.second)) continue;
        if (WildMatchI(r.first.c_str(), topName.c_str())) return true;
    }
    return false;
}

int ApplyAssetWrap(const GameDef& g, const std::wstring& modDir, const std::wstring& modName) {
    auto rules = WrapRules(g);
    if (rules.empty() || !IsDir(modDir)) return 0;
    std::vector<std::pair<std::wstring, bool>> tops;   // name, isDir
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(modDir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        tops.emplace_back(fd.cFileName, (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    int moved = 0;
    for (const auto& r : rules) {
        if (r.second == L"{mod}") {
            // wrap everything once (skip when the mod already is a single folder named like the mod)
            std::wstring folder = SanitizeModFolderName(modName);
            if (folder.empty()) folder = L"Mod";
            if (tops.size() == 1 && tops[0].second && IEquals(tops[0].first, folder)) return moved;
            std::wstring tmp = JoinPath(modDir, L"_yomi_wrap_tmp");
            if (!EnsureDir(tmp)) return -1;
            for (const auto& t : tops) {
                if (!MoveFileW(JoinPath(modDir, t.first).c_str(), JoinPath(tmp, t.first).c_str())) { LOGE(L"ApplyAssetWrap: move %ls failed", t.first.c_str()); return -1; }
                ++moved;
            }
            if (!MoveFileW(tmp.c_str(), JoinPath(modDir, folder).c_str())) return -1;
            LOGI(L"ApplyAssetWrap: wrapped %d entr(y/ies) into '%ls'", moved, folder.c_str());
            return moved;
        }
    }
    for (const auto& t : tops) {
        for (const auto& r : rules) {
            if (r.second == L"{mod}" || IEquals(t.first, r.second) || !WildMatchI(r.first.c_str(), t.first.c_str())) continue;
            std::wstring dstRoot = JoinPath(modDir, r.second);
            if (!EnsureDir(dstRoot)) return -1;
            std::wstring dst = JoinPath(dstRoot, t.first);
            if (PathExists(dst)) { LOGW(L"ApplyAssetWrap: %ls already exists, kept", dst.c_str()); break; }
            if (!MoveFileW(JoinPath(modDir, t.first).c_str(), dst.c_str())) { LOGE(L"ApplyAssetWrap: move %ls failed", t.first.c_str()); return -1; }
            LOGI(L"ApplyAssetWrap: %ls -> %ls\\%ls", t.first.c_str(), r.second.c_str(), t.first.c_str());
            ++moved;
            break;
        }
    }
    return moved;
}

std::wstring AssetModsDir(const GameDef& g) {
    if (!g.id || !*g.id) return L"";
    return JoinPath(JoinPath(StorageDir(), L"AssetMods"), g.id);
}

std::wstring AssetTargetDir(const GameDef& g) {
    std::wstring exePath = TrimW(StateOf(g).exePath);
    if (exePath.empty()) return L"";
    std::wstring exeDir = StripTrailingSlashes(ParentOf(exePath));
    if (exeDir.empty()) return L"";
    for (int up = 0; up < g.assetRootUp && up < 3; ++up) {   // 0.0.9: The Witcher 3 exe lives in <game>\bin\x64
        std::wstring p = StripTrailingSlashes(ParentOf(exeDir));
        if (p.empty() || p.size() >= exeDir.size()) return L"";
        exeDir = p;
    }
    if (g.assetRoot && *g.assetRoot) {
        std::wstring sub = NormalizeSlashes(TrimW(g.assetRoot));
        while (!sub.empty() && sub.front() == L'\\') sub.erase(0, 1);
        while (!sub.empty() && sub.back() == L'\\') sub.pop_back();
        if (!sub.empty()) {
            return StripTrailingSlashes(JoinPath(exeDir, sub));
        }
    }
    return exeDir;
}

std::vector<AssetMod> ScanAssetMods(const GameDef& g) {
    std::vector<AssetMod> result;
    std::wstring modsRoot = AssetModsDir(g);
    if (modsRoot.empty() || !IsDir(modsRoot)) return result;

    std::wstring targetDir = AssetTargetDir(g);
    std::wstring appliedDir = JoinPath(modsRoot, L"_applied");

    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(modsRoot, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) {
        DWORD gle = GetLastError();
        if (gle != ERROR_FILE_NOT_FOUND && gle != ERROR_NO_MORE_FILES) {
            LOGW(L"ScanAssetMods: FindFirstFileW failed for %ls: %ls", modsRoot.c_str(), FormatWin32Error(gle).c_str());
        }
        return result;
    }

    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) continue;

        std::wstring name = fd.cFileName;
        if (IsReservedModFolderName(name)) continue;

        AssetMod m;
        m.name = name;
        m.path = JoinPath(modsRoot, name);
        m.preview = FindAssetPreview(m.path);
        PopulateModFilesFromDisk(m);

        std::wstring appliedFile = JoinPath(appliedDir, m.name + L".txt");
        m.enabled = PathExists(appliedFile) && !IsDir(appliedFile);
        m.outdated = false;

        if (m.enabled && !targetDir.empty()) {
            for (const auto& rel : m.files) {
                ULONGLONG modSz = 0;
                ULONGLONG gameSz = 0;
                if (!GetFileSize64(JoinPath(m.path, rel), modSz) ||
                    !GetFileSize64(JoinPath(targetDir, rel), gameSz) ||
                    modSz != gameSz) {
                    m.outdated = true;
                    break;
                }
            }
        }

        result.push_back(std::move(m));
    } while (FindNextFileW(h, &fd));
    FindClose(h);

    std::sort(result.begin(), result.end(), [](const AssetMod& a, const AssetMod& b) {
        return ICompareW(a.name, b.name) < 0;
    });
    return result;
}

bool ImportAssetMod(const GameDef& g, const std::wstring& pathOrArchive, std::wstring& err) {
    err.clear();

    std::wstring cleanSrc = StripTrailingSlashes(TrimW(pathOrArchive));
    if (cleanSrc.empty() || !PathExists(cleanSrc)) {
        err = T("err.not_found");
        LOGE(L"ImportAssetMod: source not found: %ls", pathOrArchive.c_str());
        return false;
    }

    bool isDir = IsDir(cleanSrc);
    bool isArc = !isDir && IsArchiveFile(cleanSrc);
    if (!isDir && !isArc) {
        err = T("err.archive_unsupported");
        LOGE(L"ImportAssetMod: unsupported source %ls", cleanSrc.c_str());
        return false;
    }

    std::wstring modsRoot = AssetModsDir(g);
    if (modsRoot.empty() || !EnsureDir(modsRoot)) {
        err = T("err.access_denied");
        LOGE(L"ImportAssetMod: failed to ensure AssetModsDir %ls", modsRoot.c_str());
        return false;
    }

    std::wstring tempExtract;
    std::wstring sourceDir;
    std::wstring baseName;

    std::wstring fomodRoot;
    if (isArc) {
        std::wstring badEntry;
        if (ZipHasUnsafeEntry(cleanSrc, badEntry)) {
            err = TT("asset.bad_path",
                     L"Mod chứa đường dẫn tệp không an toàn (chặn zip-slip).",
                     L"Mod contains an unsafe file path (zip-slip blocked).");
            LOGE(L"ImportAssetMod: blocked unsafe zip entry '%ls' in %ls", badEntry.c_str(), cleanSrc.c_str());
            return false;
        }

        std::wstring tempRoot = TempDir();
        if (!EnsureDir(tempRoot)) {
            err = T("err.extract_failed");
            LOGE(L"ImportAssetMod: cannot create TempDir %ls", tempRoot.c_str());
            return false;
        }

        ULONGLONG tick = GetTickCount64();
        for (int n = 0; ; ++n) {
            std::wstring cand = JoinPath(tempRoot, L"yomi_asset_" + std::to_wstring(tick) +
                                                   (n == 0 ? L"" : (L"_" + std::to_wstring(n))));
            if (!PathExists(cand)) {
                tempExtract = std::move(cand);
                break;
            }
        }
        if (!EnsureDir(tempExtract)) {
            err = T("err.extract_failed");
            LOGE(L"ImportAssetMod: cannot create temp dir %ls", tempExtract.c_str());
            return false;
        }

        if (!ExtractArchive(cleanSrc, tempExtract, err)) {
            if (err.empty()) err = T("err.extract_failed");
            LOGE(L"ImportAssetMod: ExtractArchive failed for %ls: %ls", cleanSrc.c_str(), err.c_str());
            DeleteDirRecursive(tempExtract);
            return false;
        }

        // Unwrap 1-folder archive wrapper if root contains exactly 1 directory and 0 files.
        WIN32_FIND_DATAW fd{};
        HANDLE h = FindFirstFileW(JoinPath(tempExtract, L"*").c_str(), &fd);
        int dirCount = 0;
        int fileCount = 0;
        std::wstring singleDir;
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
                if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
                    ++dirCount;
                    if (dirCount == 1) singleDir = fd.cFileName;
                } else {
                    ++fileCount;
                }
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }

        if (g.fomod && HasFomod(tempExtract)) {
            fomodRoot = tempExtract;
            sourceDir = tempExtract;
            baseName = ArchiveBaseName(cleanSrc);   // 0.0.5 QA fix #7 (Claude integration): ".tar.gz", ".zip.001"…
        } else {
            // 0.0.4 QA fix (Claude): a single top folder is only a *wrapper* when it is not itself a folder of the game
            // (e.g. "BlueArchive_Data\..." mirrors the game root and must be kept, otherwise every path loses one level).
            bool isGameFolder = false;
            if (dirCount == 1 && fileCount == 0) {
                std::wstring target = AssetTargetDir(g);
                if (!target.empty()) isGameFolder = IsDir(JoinPath(target, singleDir));
                else isGameFolder = EndsWithI(singleDir, L"_Data") || IEquals(singleDir, L"Content") || IEquals(singleDir, L"Paks");
                if (!isGameFolder && AssetWrapMatches(g, singleDir, false)) isGameFolder = true;   // 0.0.9: "modXXX" (The Witcher 3)
                if (isGameFolder) LOGI(L"ImportAssetMod: top folder '%ls' is a game folder - kept as part of the paths", singleDir.c_str());
            }
            if (dirCount == 1 && fileCount == 0 && !isGameFolder) {
                sourceDir = JoinPath(tempExtract, singleDir);
                baseName = singleDir;
            } else {
                sourceDir = tempExtract;
                baseName = ArchiveBaseName(cleanSrc);   // 0.0.5 QA fix #7 (Claude integration)
            }
            if (g.fomod && HasFomod(sourceDir)) {
                fomodRoot = sourceDir;
            }
        }
    } else {
        sourceDir = cleanSrc;
        baseName = FileNameOf(cleanSrc);
        if (g.fomod && HasFomod(sourceDir)) {
            fomodRoot = sourceDir;
        }
    }

    if (!fomodRoot.empty()) {
        FomodConfig fcfg;
        if (!ParseFomod(fomodRoot, fcfg, err)) {
            if (!tempExtract.empty()) DeleteDirRecursive(tempExtract);
            LOGE(L"ImportAssetMod: ParseFomod failed in %ls: %ls", fomodRoot.c_str(), err.c_str());
            return false;
        }

        std::vector<std::vector<std::vector<int>>> selection;
        bool accepted = false;
        HWND mw = MainWindow();
        if (mw && IsWindow(mw) && GetWindowThreadProcessId(mw, nullptr) != GetCurrentThreadId()) {
            std::function<void()> fn = [&]() {
                accepted = ShowFomodWizard(mw, fomodRoot, fcfg, selection);
            };
            SendMessageW(mw, WM_APP + 15, 0, reinterpret_cast<LPARAM>(&fn));
        } else {
            accepted = ShowFomodWizard(mw, fomodRoot, fcfg, selection);
        }

        if (!accepted) {
            if (!tempExtract.empty()) DeleteDirRecursive(tempExtract);
            err = TT("fomod.cancelled", L"Đã huỷ cài đặt FOMOD.", L"FOMOD installation cancelled.");
            LOGI(L"ImportAssetMod: FOMOD wizard cancelled for %ls", cleanSrc.c_str());
            return false;
        }

        std::wstring tempRoot = TempDir();
        if (!EnsureDir(tempRoot)) {
            if (!tempExtract.empty()) DeleteDirRecursive(tempExtract);
            err = T("err.extract_failed");
            return false;
        }

        std::wstring fomodOut;
        ULONGLONG tick = GetTickCount64();
        for (int n = 0; ; ++n) {
            std::wstring cand = JoinPath(tempRoot, L"yomi_fomod_" + std::to_wstring(tick) +
                                                   (n == 0 ? L"" : (L"_" + std::to_wstring(n))));
            if (!PathExists(cand)) {
                fomodOut = std::move(cand);
                break;
            }
        }
        if (!EnsureDir(fomodOut)) {
            if (!tempExtract.empty()) DeleteDirRecursive(tempExtract);
            err = T("err.extract_failed");
            return false;
        }

        if (!ApplyFomod(fomodRoot, fcfg, selection, fomodOut, err)) {
            DeleteDirRecursive(fomodOut);
            if (!tempExtract.empty()) DeleteDirRecursive(tempExtract);
            LOGE(L"ImportAssetMod: ApplyFomod failed for %ls: %ls", fomodRoot.c_str(), err.c_str());
            return false;
        }

        if (!tempExtract.empty()) {
            DeleteDirRecursive(tempExtract);
        }
        tempExtract = fomodOut;
        sourceDir = fomodOut;
    }

    std::vector<FileEntryInfo> entries;
    bool foundUnsafe = false;
    if (!CollectFilesRecursive(sourceDir, L"", entries, foundUnsafe) || foundUnsafe) {
        if (!tempExtract.empty()) DeleteDirRecursive(tempExtract);
        err = TT("asset.bad_path",
                 L"Mod chứa đường dẫn tệp không an toàn (chặn zip-slip).",
                 L"Mod contains an unsafe file path (zip-slip blocked).");
        LOGE(L"ImportAssetMod: unsafe relative path detected in %ls", cleanSrc.c_str());
        return false;
    }

    size_t validAssetCount = 0;
    for (const auto& e : entries) {
        if (!IsIgnoredAssetFile(e.rel)) {
            ++validAssetCount;
        }
    }
    if (validAssetCount == 0) {
        if (!tempExtract.empty()) DeleteDirRecursive(tempExtract);
        err = TT("asset.no_files",
                 L"Không tìm thấy tệp asset hợp lệ nào trong mod.",
                 L"No valid asset files found in the mod.");
        LOGW(L"ImportAssetMod: no valid asset files in %ls", cleanSrc.c_str());
        return false;
    }

    std::wstring destName = UniqueModFolderName(modsRoot, baseName);
    std::wstring destDir = JoinPath(modsRoot, destName);
    if (isDir && (IEquals(destDir, cleanSrc) || IsPathInsideDir(cleanSrc, destDir))) {
        err = TT("asset.bad_path",
                 L"Mod chứa đường dẫn tệp không an toàn.",
                 L"Mod contains an unsafe file path.");
        LOGE(L"ImportAssetMod: destination %ls inside source %ls", destDir.c_str(), cleanSrc.c_str());
        return false;
    }

    bool copied = false;
    if (!tempExtract.empty() && MoveFileW(sourceDir.c_str(), destDir.c_str())) {
        copied = true;
    } else {
        copied = CopyDirRecursive(sourceDir, destDir);
    }

    if (!tempExtract.empty()) {
        DeleteDirRecursive(tempExtract);
    }

    if (!copied) {
        DeleteDirRecursive(destDir);
        err = T("err.access_denied");
        LOGE(L"ImportAssetMod: failed storing mod to %ls", destDir.c_str());
        return false;
    }

    if (ApplyAssetWrap(g, destDir, destName) < 0) {   // 0.0.9
        DeleteDirRecursive(destDir);
        err = T("err.access_denied");
        LOGE(L"ImportAssetMod: assetWrap failed for %ls", destDir.c_str());
        return false;
    }

    LOGI(L"Imported asset mod '%ls' (%lu asset file(s)) -> %ls",
         destName.c_str(), static_cast<unsigned long>(validAssetCount), destDir.c_str());
    return true;
}

bool SetAssetModEnabled(const GameDef& g, AssetMod& m, bool enable, std::wstring& err) {
    err.clear();

    std::wstring targetDir = AssetTargetDir(g);
    if (targetDir.empty() || !IsDir(ParentOf(TrimW(StateOf(g).exePath)))) {
        err = TT("asset.target_unknown",
                 L"Chưa chọn file game (.exe) nên không xác định được thư mục đích.",
                 L"Game executable is not set, cannot determine target folder.");
        LOGE(L"SetAssetModEnabled: target dir unknown for %ls", g.id ? g.id : L"?");
        return false;
    }

    std::wstring modsRoot = AssetModsDir(g);
    if (modsRoot.empty()) {
        err = T("err.not_found");
        return false;
    }

    std::wstring safeName;
    if (!IsSafeRelPath(m.name, &safeName) || safeName.find(L'\\') != std::wstring::npos ||
        IsReservedModFolderName(safeName)) {
        err = T("err.invalid_name");
        LOGE(L"SetAssetModEnabled: invalid mod name '%ls'", m.name.c_str());
        return false;
    }

    std::wstring appliedDir = JoinPath(modsRoot, L"_applied");
    std::wstring appliedFile = JoinPath(appliedDir, safeName + L".txt");
    std::wstring backupDir = JoinPath(JoinPath(modsRoot, L"_backup"), safeName);

    if (enable) {
        if (m.enabled || PathExists(appliedFile)) {
            m.enabled = true;
            return true;
        }

        if (!IsDir(m.path)) {
            err = T("err.not_found");
            LOGE(L"SetAssetModEnabled: mod folder missing %ls", m.path.c_str());
            return false;
        }
        if (m.files.empty()) {
            PopulateModFilesFromDisk(m);
        }
        if (m.files.empty()) {
            err = TT("asset.no_files",
                     L"Không tìm thấy tệp asset hợp lệ nào trong mod.",
                     L"No valid asset files found in the mod.");
            LOGW(L"SetAssetModEnabled: mod '%ls' has no asset files", m.name.c_str());
            return false;
        }

        // Check conflicts against currently enabled mods.
        std::vector<AssetMod> allMods = ScanAssetMods(g);
        for (const auto& other : allMods) {
            if (!other.enabled || IEquals(other.name, safeName)) continue;
            for (const auto& f1 : m.files) {
                std::wstring n1;
                if (!IsSafeRelPath(f1, &n1)) continue;
                for (const auto& f2 : other.files) {
                    std::wstring n2;
                    if (!IsSafeRelPath(f2, &n2)) continue;
                    if (IEquals(n1, n2)) {
                        err = std::wstring(TT("asset.conflict_enable",
                                              L"Không thể bật: trùng tệp với mod đang bật.",
                                              L"Cannot enable: file conflict with an enabled mod.")) +
                              L" (" + other.name + L" — " + n1 + L")";
                        LOGW(L"SetAssetModEnabled(%ls): conflict with '%ls' on '%ls'",
                             safeName.c_str(), other.name.c_str(), n1.c_str());
                        return false;
                    }
                }
            }
        }

        // Validate every path up front before touching the game directory.
        std::vector<std::wstring> normFiles;
        normFiles.reserve(m.files.size());
        for (const auto& rel : m.files) {
            std::wstring normRel;
            if (!IsSafeRelPath(rel, &normRel)) {
                err = TT("asset.bad_path",
                         L"Mod chứa đường dẫn tệp không an toàn.",
                         L"Mod contains an unsafe file path.");
                LOGE(L"SetAssetModEnabled(%ls): unsafe path '%ls'", safeName.c_str(), rel.c_str());
                return false;
            }
            std::wstring src = JoinPath(m.path, normRel);
            std::wstring dst = JoinPath(targetDir, normRel);
            if (!IsPathInsideDir(targetDir, dst)) {
                err = TT("asset.bad_path",
                         L"Mod chứa đường dẫn tệp vượt ra ngoài thư mục game.",
                         L"Mod contains a path outside the game folder.");
                LOGE(L"SetAssetModEnabled(%ls): path escaped targetDir: %ls", safeName.c_str(), dst.c_str());
                return false;
            }
            if (!PathExists(src) || IsDir(src)) {
                err = T("err.not_found");
                LOGE(L"SetAssetModEnabled(%ls): source file missing %ls", safeName.c_str(), src.c_str());
                return false;
            }
            normFiles.push_back(std::move(normRel));
        }

        if (!EnsureDir(targetDir)) {
            err = T("err.access_denied");
            LOGE(L"SetAssetModEnabled(%ls): cannot create targetDir %ls", safeName.c_str(), targetDir.c_str());
            return false;
        }

        struct AppliedStep {
            wchar_t kind;
            std::wstring rel;
            std::wstring dst;
            std::wstring bak;
            bool createdBak = false;
        };
        std::vector<AppliedStep> doneSteps;
        doneSteps.reserve(normFiles.size());
        bool backupDirExisted = IsDir(backupDir);

        auto rollback = [&]() {
            for (auto it = doneSteps.rbegin(); it != doneSteps.rend(); ++it) {
                if (it->kind == L'R') {
                    if (PathExists(it->bak)) {
                        CopyFileReplace(it->bak, it->dst);
                    }
                    if (it->createdBak) {
                        DeleteFileW(it->bak.c_str());
                    }
                } else {
                    DeleteFileW(it->dst.c_str());
                    CleanupEmptyParentDirs(ParentOf(it->dst), targetDir);
                }
            }
            if (!backupDirExisted) {
                DeleteDirRecursive(backupDir);
            }
        };

        for (const auto& normRel : normFiles) {
            std::wstring src = JoinPath(m.path, normRel);
            std::wstring dst = JoinPath(targetDir, normRel);
            std::wstring bak = JoinPath(backupDir, normRel);

            AppliedStep step;
            step.rel = normRel;
            step.dst = dst;
            step.bak = bak;

            if (PathExists(dst)) {
                if (IsDir(dst)) {
                    rollback();
                    err = T("err.already_exists");
                    LOGE(L"SetAssetModEnabled(%ls): target path is a directory: %ls", safeName.c_str(), dst.c_str());
                    return false;
                }
                step.kind = L'R';
                if (!PathExists(bak)) {
                    if (!CopyFileReplace(dst, bak)) {
                        DWORD gle = GetLastError();
                        rollback();
                        err = std::wstring(T("err.access_denied")) + L": " + FormatWin32Error(gle);
                        LOGE(L"SetAssetModEnabled(%ls): failed backing up %ls -> %ls: %ls",
                             safeName.c_str(), dst.c_str(), bak.c_str(), err.c_str());
                        return false;
                    }
                    step.createdBak = true;
                }
            } else {
                step.kind = L'N';
            }

            if (!CopyFileReplace(src, dst)) {
                DWORD gle = GetLastError();
                if (step.kind == L'R' && step.createdBak) {
                    DeleteFileW(bak.c_str());
                }
                rollback();
                err = std::wstring(T("err.access_denied")) + L": " + FormatWin32Error(gle);
                LOGE(L"SetAssetModEnabled(%ls): failed copying %ls -> %ls: %ls",
                     safeName.c_str(), src.c_str(), dst.c_str(), err.c_str());
                return false;
            }

            doneSteps.push_back(std::move(step));
        }

        std::vector<AppliedLine> manifest;
        manifest.reserve(doneSteps.size());
        for (const auto& s : doneSteps) {
            manifest.push_back({s.kind, s.rel});
        }
        if (!WriteAppliedManifest(appliedFile, manifest)) {
            DWORD gle = GetLastError();
            rollback();
            err = std::wstring(T("err.access_denied")) + L": " + FormatWin32Error(gle);
            LOGE(L"SetAssetModEnabled(%ls): failed writing %ls: %ls",
                 safeName.c_str(), appliedFile.c_str(), err.c_str());
            return false;
        }

        m.enabled = true;
        m.outdated = false;
        LOGI(L"Enabled asset mod '%ls' (%lu file(s))", safeName.c_str(), static_cast<unsigned long>(doneSteps.size()));
        return true;
    }

    // disable
    if (!PathExists(appliedFile)) {
        m.enabled = false;
        m.outdated = false;
        return true;
    }

    std::vector<AppliedLine> manifest;
    if (!ReadAppliedManifest(appliedFile, manifest, err)) {
        LOGE(L"SetAssetModEnabled(%ls, off): failed reading %ls: %ls",
             safeName.c_str(), appliedFile.c_str(), err.c_str());
        return false;
    }

    bool allOk = true;
    for (const auto& entry : manifest) {
        std::wstring dst = JoinPath(targetDir, entry.rel);
        if (!IsPathInsideDir(targetDir, dst)) {
            if (err.empty()) {
                err = TT("asset.bad_path", L"Mod chứa đường dẫn tệp không an toàn.", L"Mod contains an unsafe file path.");
            }
            LOGE(L"SetAssetModEnabled(%ls, off): unsafe target %ls", safeName.c_str(), dst.c_str());
            allOk = false;
            continue;
        }

        if (entry.kind == L'R') {
            std::wstring bak = JoinPath(backupDir, entry.rel);
            if (PathExists(bak) && !IsDir(bak)) {
                if (!CopyFileReplace(bak, dst)) {
                    DWORD gle = GetLastError();
                    if (err.empty()) {
                        err = std::wstring(T("err.access_denied")) + L": " + FormatWin32Error(gle);
                    }
                    LOGE(L"SetAssetModEnabled(%ls, off): failed restoring %ls -> %ls: %ls",
                         safeName.c_str(), bak.c_str(), dst.c_str(), FormatWin32Error(gle).c_str());
                    allOk = false;
                }
            } else {
                LOGW(L"SetAssetModEnabled(%ls, off): backup missing for %ls", safeName.c_str(), entry.rel.c_str());
            }
        } else {
            if (PathExists(dst) && !IsDir(dst)) {
                SetFileAttributesW(dst.c_str(), FILE_ATTRIBUTE_NORMAL);
                if (!DeleteFileW(dst.c_str())) {
                    DWORD gle = GetLastError();
                    if (err.empty()) {
                        err = std::wstring(T("err.access_denied")) + L": " + FormatWin32Error(gle);
                    }
                    LOGE(L"SetAssetModEnabled(%ls, off): failed deleting added file %ls: %ls",
                         safeName.c_str(), dst.c_str(), FormatWin32Error(gle).c_str());
                    allOk = false;
                    continue;
                }
            }
            CleanupEmptyParentDirs(ParentOf(dst), targetDir);
        }
    }

    if (!allOk) {
        return false;
    }

    if (!DeleteFileW(appliedFile.c_str())) {
        DWORD gle = GetLastError();
        if (gle != ERROR_FILE_NOT_FOUND) {
            err = std::wstring(T("err.access_denied")) + L": " + FormatWin32Error(gle);
            LOGE(L"SetAssetModEnabled(%ls, off): failed removing %ls", safeName.c_str(), appliedFile.c_str());
            return false;
        }
    }
    DeleteDirRecursive(backupDir);

    m.enabled = false;
    m.outdated = false;
    LOGI(L"Disabled asset mod '%ls' (%lu entry/entries)", safeName.c_str(), static_cast<unsigned long>(manifest.size()));
    return true;
}

bool ReapplyAssetMods(const GameDef& g, std::wstring& err) {
    err.clear();
    std::vector<AssetMod> mods = ScanAssetMods(g);

    bool anyEnabled = false;
    for (const auto& m : mods) {
        if (m.enabled) {
            anyEnabled = true;
            break;
        }
    }
    if (!anyEnabled) return true;

    std::wstring targetDir = AssetTargetDir(g);
    if (targetDir.empty() || !IsDir(ParentOf(TrimW(StateOf(g).exePath)))) {
        err = TT("asset.target_unknown",
                 L"Chưa chọn file game (.exe) nên không xác định được thư mục đích.",
                 L"Game executable is not set, cannot determine target folder.");
        LOGE(L"ReapplyAssetMods: target dir unknown for %ls", g.id ? g.id : L"?");
        return false;
    }

    std::wstring modsRoot = AssetModsDir(g);
    std::wstring appliedDir = JoinPath(modsRoot, L"_applied");
    std::wstring backupRoot = JoinPath(modsRoot, L"_backup");

    bool allOk = true;
    for (const auto& m : mods) {
        if (!m.enabled) continue;

        std::wstring appliedFile = JoinPath(appliedDir, m.name + L".txt");
        std::wstring backupDir = JoinPath(backupRoot, m.name);

        std::vector<AppliedLine> existing;
        std::wstring readErr;
        if (PathExists(appliedFile)) {
            if (!ReadAppliedManifest(appliedFile, existing, readErr)) {
                if (err.empty()) err = readErr;
                LOGE(L"ReapplyAssetMods(%ls): failed reading manifest: %ls", m.name.c_str(), readErr.c_str());
                allOk = false;
                continue;
            }
        }

        std::map<std::wstring, wchar_t> kindMap;
        for (const auto& l : existing) {
            kindMap[ToLowerW(l.rel)] = l.kind;
        }

        std::vector<AppliedLine> updated;
        updated.reserve(m.files.size());
        bool modOk = true;

        for (const auto& rel : m.files) {
            std::wstring normRel;
            if (!IsSafeRelPath(rel, &normRel)) {
                if (err.empty()) {
                    err = TT("asset.bad_path", L"Mod chứa đường dẫn tệp không an toàn.", L"Mod contains an unsafe file path.");
                }
                modOk = false;
                break;
            }
            std::wstring src = JoinPath(m.path, normRel);
            std::wstring dst = JoinPath(targetDir, normRel);
            std::wstring bak = JoinPath(backupDir, normRel);
            if (!IsPathInsideDir(targetDir, dst)) {
                if (err.empty()) {
                    err = TT("asset.bad_path", L"Mod chứa đường dẫn tệp vượt ra ngoài thư mục game.", L"Mod contains a path outside the game folder.");
                }
                modOk = false;
                break;
            }

            std::wstring key = ToLowerW(normRel);
            auto kit = kindMap.find(key);
            wchar_t kind = (kit != kindMap.end()) ? kit->second : (PathExists(dst) ? L'R' : L'N');

            ULONGLONG srcSz = 0;
            ULONGLONG dstSz = 0;
            bool hasSrcSz = GetFileSize64(src, srcSz);
            bool hasDst = PathExists(dst) && !IsDir(dst);
            bool hasDstSz = hasDst && GetFileSize64(dst, dstSz);

            // If game update replaced or newly added dst with a different file, refresh the backup before overwriting.
            if (hasDst && (!hasSrcSz || !hasDstSz || dstSz != srcSz)) {
                if (!PathExists(bak) || kit != kindMap.end()) {
                    if (!CopyFileReplace(dst, bak)) {
                        DWORD gle = GetLastError();
                        if (err.empty()) {
                            err = std::wstring(T("err.access_denied")) + L": " + FormatWin32Error(gle);
                        }
                        LOGE(L"ReapplyAssetMods(%ls): backup update failed %ls -> %ls", m.name.c_str(), dst.c_str(), bak.c_str());
                        modOk = false;
                        break;
                    }
                    kind = L'R';
                }
            }

            if (!CopyFileReplace(src, dst)) {
                DWORD gle = GetLastError();
                if (err.empty()) {
                    err = std::wstring(T("err.access_denied")) + L": " + FormatWin32Error(gle);
                }
                LOGE(L"ReapplyAssetMods(%ls): copy failed %ls -> %ls: %ls",
                     m.name.c_str(), src.c_str(), dst.c_str(), FormatWin32Error(gle).c_str());
                modOk = false;
                break;
            }

            updated.push_back({kind, normRel});
        }

        if (modOk) {
            if (!WriteAppliedManifest(appliedFile, updated)) {
                if (err.empty()) err = T("err.access_denied");
                LOGE(L"ReapplyAssetMods(%ls): failed updating manifest %ls", m.name.c_str(), appliedFile.c_str());
                allOk = false;
            } else {
                LOGI(L"Reapplied asset mod '%ls' (%lu file(s))", m.name.c_str(), static_cast<unsigned long>(updated.size()));
            }
        } else {
            allOk = false;
        }
    }

    return allOk;
}

bool RestoreAllAssetMods(const GameDef& g, std::wstring& err) {
    err.clear();
    std::vector<AssetMod> mods = ScanAssetMods(g);
    bool allOk = true;
    for (auto& m : mods) {
        if (!m.enabled) continue;
        std::wstring perErr;
        if (!SetAssetModEnabled(g, m, false, perErr)) {
            if (err.empty()) err = perErr;
            allOk = false;
        }
    }
    return allOk;
}

bool DeleteAssetMod(const GameDef& g, const AssetMod& m, std::wstring& err) {
    err.clear();
    if (m.path.empty() || !PathExists(m.path)) {
        err = T("err.not_found");
        LOGE(L"DeleteAssetMod: path does not exist: %ls", m.path.c_str());
        return false;
    }

    std::wstring appliedFile = JoinPath(JoinPath(AssetModsDir(g), L"_applied"), m.name + L".txt");
    if (m.enabled || PathExists(appliedFile)) {
        AssetMod copy = m;
        copy.enabled = true;
        if (!SetAssetModEnabled(g, copy, false, err)) {
            return false;
        }
    }

    if (!MoveToRecycleBin(m.path)) {
        err = T("err.mod_delete");
        LOGE(L"DeleteAssetMod: MoveToRecycleBin failed for %ls", m.path.c_str());
        return false;
    }

    LOGI(L"Deleted asset mod '%ls'", m.name.c_str());
    return true;
}

std::vector<ModConflict> FindAssetConflicts(const GameDef& g) {
    std::vector<ModConflict> result;
    std::vector<AssetMod> mods = ScanAssetMods(g);

    struct Entry {
        std::wstring displayRel;
        std::vector<std::wstring> modNames;
    };
    std::map<std::wstring, Entry> byRel;

    for (const auto& m : mods) {
        for (const auto& rel : m.files) {
            std::wstring normRel;
            if (!IsSafeRelPath(rel, &normRel)) continue;
            std::wstring key = ToLowerW(normRel);
            Entry& entry = byRel[key];
            if (entry.displayRel.empty()) {
                entry.displayRel = normRel;
            }
            bool dup = false;
            for (const auto& existing : entry.modNames) {
                if (IEquals(existing, m.name)) {
                    dup = true;
                    break;
                }
            }
            if (!dup) {
                entry.modNames.push_back(m.name);
            }
        }
    }

    for (auto& kv : byRel) {
        if (kv.second.modNames.size() >= 2) {
            ModConflict c;
            c.hash = std::move(kv.second.displayRel);
            c.mods = std::move(kv.second.modNames);
            result.push_back(std::move(c));
        }
    }
    return result;
}

std::vector<SkinSlot> AssetSkinSlots(const GameDef& g) {
    std::vector<SkinSlot> slots;
    std::vector<AssetMod> allMods = ScanAssetMods(g);

    std::vector<AssetMod> validMods;
    validMods.reserve(allMods.size());
    for (auto& m : allMods) {
        if (!m.files.empty()) {
            validMods.push_back(std::move(m));
        }
    }
    if (validMods.empty()) return slots;

    const size_t n = validMods.size();
    std::vector<size_t> parent(n);
    for (size_t i = 0; i < n; ++i) parent[i] = i;

    auto findRoot = [&](size_t x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    };
    auto unite = [&](size_t a, size_t b) {
        size_t ra = findRoot(a);
        size_t rb = findRoot(b);
        if (ra != rb) parent[rb] = ra;
    };

    std::map<std::wstring, size_t> fileOwner;
    for (size_t i = 0; i < n; ++i) {
        for (const auto& rel : validMods[i].files) {
            std::wstring normRel;
            if (!IsSafeRelPath(rel, &normRel)) continue;
            std::wstring key = ToLowerW(normRel);
            auto it = fileOwner.find(key);
            if (it == fileOwner.end()) {
                fileOwner.emplace(std::move(key), i);
            } else {
                unite(it->second, i);
            }
        }
    }

    std::map<size_t, std::vector<size_t>> groups;
    for (size_t i = 0; i < n; ++i) {
        groups[findRoot(i)].push_back(i);
    }

    for (auto& kv : groups) {
        auto& idxs = kv.second;
        std::sort(idxs.begin(), idxs.end(), [&](size_t a, size_t b) {
            return ICompareW(validMods[a].name, validMods[b].name) < 0;
        });

        struct FileStat {
            std::wstring displayRel;
            size_t count = 0;
        };
        std::map<std::wstring, FileStat> counts;
        for (size_t idx : idxs) {
            std::map<std::wstring, bool> seenInMod;
            for (const auto& rel : validMods[idx].files) {
                std::wstring normRel;
                if (!IsSafeRelPath(rel, &normRel)) continue;
                std::wstring key = ToLowerW(normRel);
                if (seenInMod.count(key)) continue;
                seenInMod[key] = true;
                auto& fs = counts[key];
                if (fs.displayRel.empty()) fs.displayRel = normRel;
                ++fs.count;
            }
        }

        std::wstring bestSlot;
        size_t bestCount = 0;
        for (const auto& fkv : counts) {
            const auto& fs = fkv.second;
            if (fs.count > bestCount ||
                (fs.count == bestCount && !bestSlot.empty() && ICompareW(fs.displayRel, bestSlot) < 0)) {
                bestCount = fs.count;
                bestSlot = fs.displayRel;
            }
        }
        if (bestSlot.empty()) continue;

        SkinSlot s;
        s.slot = std::move(bestSlot);
        s.active = -1;
        s.variants.reserve(idxs.size());
        for (size_t v = 0; v < idxs.size(); ++v) {
            const auto& m = validMods[idxs[v]];
            s.variants.push_back(m.name);
            if (m.enabled && s.active < 0) {
                s.active = static_cast<int>(v);
            }
        }
        slots.push_back(std::move(s));
    }

    std::sort(slots.begin(), slots.end(), [](const SkinSlot& a, const SkinSlot& b) {
        return ICompareW(a.slot, b.slot) < 0;
    });
    return slots;
}

bool SelectAssetSkin(const GameDef& g, const std::wstring& slot, int variant, std::wstring& err) {
    err.clear();

    std::vector<SkinSlot> slots = AssetSkinSlots(g);
    const SkinSlot* targetSlot = nullptr;
    for (const auto& s : slots) {
        if (IEquals(s.slot, slot)) {
            targetSlot = &s;
            break;
        }
    }
    if (!targetSlot) {
        err = T("err.not_found");
        LOGW(L"SelectAssetSkin: slot not found '%ls'", slot.c_str());
        return false;
    }

    if (variant < -1 || variant >= static_cast<int>(targetSlot->variants.size())) {
        err = T("err.invalid_name");
        LOGW(L"SelectAssetSkin: invalid variant index %d for slot '%ls'", variant, slot.c_str());
        return false;
    }

    std::vector<AssetMod> allMods = ScanAssetMods(g);
    auto findMod = [&](const std::wstring& name) -> AssetMod* {
        for (auto& m : allMods) {
            if (IEquals(m.name, name)) return &m;
        }
        return nullptr;
    };

    std::wstring desiredName = (variant >= 0) ? targetSlot->variants[static_cast<size_t>(variant)] : L"";

    bool anyOtherEnabled = false;
    bool targetAlreadyEnabled = (variant < 0);
    for (const auto& vName : targetSlot->variants) {
        AssetMod* mp = findMod(vName);
        if (!mp) continue;
        if (variant >= 0 && IEquals(vName, desiredName)) {
            targetAlreadyEnabled = mp->enabled;
        } else if (mp->enabled) {
            anyOtherEnabled = true;
        }
    }
    if (!anyOtherEnabled && targetAlreadyEnabled) {
        return true;
    }

    // Disable currently enabled other variants first, remembering them for rollback.
    std::vector<AssetMod*> disabledMods;
    auto rollback = [&]() {
        for (auto it = disabledMods.rbegin(); it != disabledMods.rend(); ++it) {
            std::wstring rbErr;
            if (!SetAssetModEnabled(g, **it, true, rbErr)) {
                LOGE(L"SelectAssetSkin rollback failed for '%ls': %ls", (*it)->name.c_str(), rbErr.c_str());
            }
        }
    };

    for (const auto& vName : targetSlot->variants) {
        if (variant >= 0 && IEquals(vName, desiredName)) continue;
        AssetMod* mp = findMod(vName);
        if (!mp || !mp->enabled) continue;
        if (!SetAssetModEnabled(g, *mp, false, err)) {
            rollback();
            return false;
        }
        disabledMods.push_back(mp);
    }

    if (variant >= 0) {
        AssetMod* targetMod = findMod(desiredName);
        if (!targetMod) {
            err = T("err.not_found");
            rollback();
            return false;
        }
        if (!targetMod->enabled) {
            if (!SetAssetModEnabled(g, *targetMod, true, err)) {
                rollback();
                return false;
            }
        }
    }

    LOGI(L"SelectAssetSkin(%ls): slot '%ls' -> %ls",
         g.id ? g.id : L"?", slot.c_str(), desiredName.empty() ? L"<original>" : desiredName.c_str());
    return true;
}

} // namespace yomi
