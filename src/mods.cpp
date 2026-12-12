// Yomi-Game Mod Launcher - mod & preset management (owner: Antigravity).
#include "ui.h"

#include <algorithm>
#include <cwctype>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace yomi {
namespace {

thread_local bool t_inBatchPreset = false;
}  // namespace
ModBatchScope::ModBatchScope() : prev(t_inBatchPreset) { t_inBatchPreset = true; }   // 0.0.8 QA fix (Claude)
ModBatchScope::~ModBatchScope() { t_inBatchPreset = prev; }
namespace {

std::wstring TrimW(const std::wstring& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == L' ' || s[start] == L'\t' || s[start] == L'\r' || s[start] == L'\n')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == L' ' || s[end - 1] == L'\t' || s[end - 1] == L'\r' || s[end - 1] == L'\n')) {
        --end;
    }
    return s.substr(start, end - start);
}

std::wstring ToUpperW(std::wstring s) {
    if (!s.empty()) {
        CharUpperBuffW(&s[0], static_cast<DWORD>(s.size()));
    }
    return s;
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

std::wstring StripTrailingSlashes(std::wstring p) {
    while (p.size() > 3 && (p.back() == L'\\' || p.back() == L'/')) {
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

std::wstring StripDisabledPrefixRaw(const std::wstring& name) {
    if (!IStartsWith(name, L"DISABLED")) {
        return name;
    }
    std::wstring rest = name.substr(8);
    if (!rest.empty() && (rest[0] == L' ' || rest[0] == L'_')) {
        rest.erase(0, 1);
    }
    return rest;
}

std::wstring MakeDisplayName(const std::wstring& folderName) {
    std::wstring stripped = StripDisabledPrefixRaw(folderName);
    return stripped.empty() ? folderName : stripped;
}

bool EnumDirEntries(const std::wstring& dir, std::vector<WIN32_FIND_DATAW>& out, bool skipDotPrefix) {
    out.clear();
    std::wstring pattern = JoinPath(dir, L"*");
    WIN32_FIND_DATAW fd{};
    // 0.1.1 perf (Claude): FindExInfoBasic (no 8.3 short names) + FIND_FIRST_EX_LARGE_FETCH, both Windows 7+
    HANDLE h = FindFirstFileExW(pattern.c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) {
        DWORD gle = GetLastError();
        if (gle != ERROR_FILE_NOT_FOUND && gle != ERROR_NO_MORE_FILES) {
            LOGW(L"EnumDirEntries failed for %s: %s", dir.c_str(), FormatWin32Error(gle).c_str());
            return false;
        }
        return true;
    }
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) {
            continue;
        }
        if (skipDotPrefix && fd.cFileName[0] == L'.') {
            continue;
        }
        out.push_back(fd);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return true;
}

bool HasDirectIni(const std::wstring& dir) {
    std::vector<WIN32_FIND_DATAW> entries;
    EnumDirEntries(dir, entries, true);
    for (const auto& fd : entries) {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            if (EndsWithI(fd.cFileName, L".ini")) {
                return true;
            }
        }
    }
    return false;
}

bool IsBackupDirName(const wchar_t* name) {
    return name && (IEquals(name, L"_yomi_fix_backup") || IEquals(name, L"_yomi_tex_backup"));
}

bool IsImageOrTextureFile(const wchar_t* name) {
    if (!name) return false;
    std::wstring fn(name);
    return EndsWithI(fn, L".png") || EndsWithI(fn, L".jpg") ||
           EndsWithI(fn, L".jpeg") || EndsWithI(fn, L".bmp") ||
           EndsWithI(fn, L".webp") || EndsWithI(fn, L".dds") ||
           EndsWithI(fn, L".tga") || EndsWithI(fn, L".tif") ||
           EndsWithI(fn, L".tiff") || EndsWithI(fn, L".gif");
}

bool HasImageOrTextureRecursive(const std::wstring& dir, int maxSubdirDepth) {
    std::vector<WIN32_FIND_DATAW> entries;
    EnumDirEntries(dir, entries, true);
    for (const auto& fd : entries) {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            if (IsImageOrTextureFile(fd.cFileName)) {
                return true;
            }
        }
    }
    if (maxSubdirDepth <= 0) {
        return false;
    }
    for (const auto& fd : entries) {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (IsBackupDirName(fd.cFileName)) continue;
            if (HasImageOrTextureRecursive(JoinPath(dir, fd.cFileName), maxSubdirDepth - 1)) {
                return true;
            }
        }
    }
    return false;
}

bool HasIniRecursive(const std::wstring& dir, int maxSubdirDepth) {
    std::vector<WIN32_FIND_DATAW> entries;
    EnumDirEntries(dir, entries, true);
    for (const auto& fd : entries) {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            if (EndsWithI(fd.cFileName, L".ini")) {
                return true;
            }
        }
    }
    if (maxSubdirDepth <= 0) {
        return false;
    }
    for (const auto& fd : entries) {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (IsBackupDirName(fd.cFileName)) continue;
            if (HasIniRecursive(JoinPath(dir, fd.cFileName), maxSubdirDepth - 1)) {
                return true;
            }
        }
    }
    return false;
}

void CollectIniFiles(const std::wstring& dir, int maxSubdirDepth, std::vector<std::wstring>& out) {
    std::vector<WIN32_FIND_DATAW> entries;
    EnumDirEntries(dir, entries, true);
    for (const auto& fd : entries) {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            if (EndsWithI(fd.cFileName, L".ini")) {
                out.push_back(JoinPath(dir, fd.cFileName));
            }
        }
    }
    if (maxSubdirDepth <= 0) {
        return;
    }
    for (const auto& fd : entries) {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (IsBackupDirName(fd.cFileName)) continue;
            CollectIniFiles(JoinPath(dir, fd.cFileName), maxSubdirDepth - 1, out);
        }
    }
}

// 0.1.1 (Claude, IMM v4.8.11 idea): previews = images meant for people, not game textures that some mods keep as .png
static bool IsPreviewExt(const std::wstring& fn) {
    return EndsWithI(fn, L".png") || EndsWithI(fn, L".jpg") || EndsWithI(fn, L".jpeg") || EndsWithI(fn, L".bmp") || EndsWithI(fn, L".gif");
}
static bool IsJunkTextureName(const std::wstring& fn) {
    std::wstring low = fn;
    for (auto& c : low) c = (wchar_t)towlower(c);
    // keyword list aligned with IMM v4.8.11 PR #183 (+ Yomi extras for _d/_n suffix textures)
    static const wchar_t* const kJunk[] = { L"diffuse", L"lightmap", L"normalmap", L"materialmap", L"metalmap", L"texcoord",
        L"shadowramp", L"shadow_ramp", L"position", L"blend", L"_ib", L"_vb", L"lut",
        L"_d.", L"_n.", L"_lm.", L"_mm.", L"_sm.", L"-d.", L"-n.", L"normal.", L"mask." };
    for (const wchar_t* k : kJunk) if (low.find(k) != std::wstring::npos) return true;
    size_t dot = low.rfind(L'.');
    std::wstring base = low.substr(0, dot);
    if (base.size() >= 8 && base.find_first_not_of(L"0123456789abcdef-_") == std::wstring::npos) return true;   // hash-named texture
    return false;
}
static void AddPreviewFiles(const std::wstring& dir, std::vector<std::wstring>& out, bool preferNamed) {
    std::vector<WIN32_FIND_DATAW> entries;
    EnumDirEntries(dir, entries, true);
    std::vector<std::wstring> files;
    for (const auto& fd : entries) {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (!IsPreviewExt(fd.cFileName) || IsJunkTextureName(fd.cFileName)) continue;
        if (fd.nFileSizeHigh == 0 && fd.nFileSizeLow < 1024) continue;   // icons/dummies
        files.emplace_back(fd.cFileName);
    }
    std::sort(files.begin(), files.end(), [preferNamed](const std::wstring& a, const std::wstring& b) {
        if (preferNamed) {
            // 0.1.1 QA #2 (Claude): preview.* first, then thumb.*, then cover.*, then the rest (was: all three tied -> cover.jpg first)
            auto rank = [](const std::wstring& f) { return IStartsWith(f, L"preview") ? 0 : IStartsWith(f, L"thumb") ? 1 : IStartsWith(f, L"cover") ? 2 : 3; };
            int ra = rank(a), rb = rank(b);
            if (ra != rb) return ra < rb;
        }
        return ICompareW(a, b) < 0;
    });
    for (auto& f : files) if (out.size() < 12) out.push_back(JoinPath(dir, f));
}

std::vector<std::wstring> FindPreviewImagesImpl(const std::wstring& modDir) {
    std::vector<std::wstring> out;
    AddPreviewFiles(modDir, out, true);
    for (const wchar_t* sub : { L"preview", L"previews", L"screenshots", L"images" }) {
        std::wstring d = JoinPath(modDir, sub);
        if (out.size() < 12 && IsDir(d)) AddPreviewFiles(d, out, false);
    }
    return out;
}

std::wstring FindPreviewImage(const std::wstring& modDir) {
    auto all = FindPreviewImagesImpl(modDir);
    return all.empty() ? std::wstring() : all.front();
}

std::wstring NormalizeKeyRhs(const std::wstring& rhs) {
    std::vector<std::wstring> tokens;
    size_t i = 0;
    const size_t n = rhs.size();
    while (i < n) {
        while (i < n && std::iswspace(rhs[i])) {
            ++i;
        }
        if (i >= n) break;
        size_t start = i;
        while (i < n && !std::iswspace(rhs[i])) {
            ++i;
        }
        std::wstring tok = ToUpperW(rhs.substr(start, i - start));
        if (tok == L"NO_MODIFIERS" || tok == L"NO_CTRL" || tok == L"NO_SHIFT" || tok == L"NO_ALT") {
            continue;
        }
        if (tok.size() > 3 && tok.compare(0, 3, L"VK_") == 0) {
            tok.erase(0, 3);
        }
        if (!tok.empty()) {
            tokens.push_back(std::move(tok));
        }
    }
    std::wstring joined;
    for (size_t k = 0; k < tokens.size(); ++k) {
        if (k > 0) joined += L' ';
        joined += tokens[k];
    }
    return joined;
}

void ParseIniKeys(const std::wstring& text, std::vector<std::wstring>& keys) {
    if (keys.size() >= 8) return;

    size_t pos = 0;
    while (pos < text.size() && keys.size() < 8) {
        size_t eol = text.find(L'\n', pos);
        std::wstring line = (eol == std::wstring::npos) ? text.substr(pos) : text.substr(pos, eol - pos);
        pos = (eol == std::wstring::npos) ? text.size() : (eol + 1);

        size_t semi = line.find(L';');
        if (semi != std::wstring::npos) {
            line.erase(semi);
        }
        line = TrimW(line);
        if (line.empty()) continue;

        size_t eq = line.find(L'=');
        if (eq == std::wstring::npos) continue;

        std::wstring lhs = TrimW(line.substr(0, eq));
        if (!IEquals(lhs, L"key")) continue;

        std::wstring rhs = TrimW(line.substr(eq + 1));
        std::wstring norm = NormalizeKeyRhs(rhs);
        if (norm.empty()) continue;

        bool dup = false;
        for (const auto& existing : keys) {
            if (IEquals(existing, norm)) {
                dup = true;
                break;
            }
        }
        if (!dup) {
            keys.push_back(std::move(norm));
        }
    }
}

ModInfo BuildModInfo(const GameDef& g, const std::wstring& modPath, const std::wstring& folderName, const std::wstring& category) {
    ModInfo m;
    m.folderName = folderName;
    m.enabled = !IStartsWith(folderName, L"DISABLED");
    m.displayName = m.enabled ? folderName : MakeDisplayName(folderName);
    m.path = modPath;
    m.category = category;
    m.previews = FindPreviewImagesImpl(modPath);   // 0.1.1
    m.preview = m.previews.empty() ? std::wstring() : m.previews.front();
    {
        WIN32_FILE_ATTRIBUTE_DATA fa{};
        if (GetFileAttributesExW(modPath.c_str(), GetFileExInfoStandard, &fa))
            m.mtime = ((ULONGLONG)fa.ftLastWriteTime.dwHighDateTime << 32) | fa.ftLastWriteTime.dwLowDateTime;
    }
    m.excluded = IsModExcluded(g, folderName);

    std::vector<std::wstring> iniFiles;
    CollectIniFiles(modPath, 3, iniFiles);
    std::sort(iniFiles.begin(), iniFiles.end(), [](const std::wstring& a, const std::wstring& b) {
        return ICompareW(a, b) < 0;
    });

    for (const auto& iniPath : iniFiles) {
        ++m.iniCount;
        std::wstring text;
        if (!ReadTextFile(iniPath, text)) {
            if (m.iniError.empty()) {
                m.iniError = std::wstring(T("err.mod_load")) + L": " + FileNameOf(iniPath);
            }
            LOGW(L"Failed to read mod .ini: %s", iniPath.c_str());
            continue;
        }
        ParseIniKeys(text, m.keys);
    }

    if (m.iniCount == 0 && m.iniError.empty()) {
        if (!m.preview.empty() || HasImageOrTextureRecursive(modPath, 3)) {
            m.noIni = true;
            m.iniError.clear();
        } else {
            m.iniError = T("err.mod_load");
            LOGW(L"Mod contains no .ini files: %s", modPath.c_str());
        }
    }

    m.size = DirSize(modPath);
    return m;
}

std::wstring UniqueTargetPath(const std::wstring& parentDir, const std::wstring& baseName) {
    std::wstring cleanBase = baseName.empty() ? L"Mod" : baseName;
    std::wstring candidate = JoinPath(parentDir, cleanBase);
    if (!PathExists(candidate)) {
        return candidate;
    }
    for (int i = 2; ; ++i) {
        candidate = JoinPath(parentDir, cleanBase + L" (" + std::to_wstring(i) + L")");
        if (!PathExists(candidate)) {
            return candidate;
        }
    }
}

bool IsValidPresetName(const std::wstring& name) {
    if (name.empty() || TrimW(name).empty()) return false;
    if (name == L"." || name == L"..") return false;
    if (name.find_first_of(L"\\/:*?\"<>|") != std::wstring::npos) return false;
    for (wchar_t ch : name) {
        if (static_cast<unsigned int>(ch) < 32u) return false;
    }
    return true;
}

} // namespace

std::vector<ModInfo> ScanMods(const GameDef& g) {
    std::vector<ModInfo> result;
    if (g.modType == ModType::Asset) {
        return result;
    }
    try {
        std::wstring modsRoot = ModsDir(g);
        if (!EnsureDir(modsRoot)) {
            LOGE(L"ScanMods: failed to ensure ModsDir %s", modsRoot.c_str());
            return result;
        }

        std::vector<WIN32_FIND_DATAW> d1Entries;
        EnumDirEntries(modsRoot, d1Entries, true);

        for (const auto& d1 : d1Entries) {
            if ((d1.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
                continue;
            }
            std::wstring d1Name = d1.cFileName;
            if (IsBackupDirName(d1Name.c_str())) {
                continue;
            }
            std::wstring d1Path = JoinPath(modsRoot, d1Name);

            if (HasDirectIni(d1Path)) {
                result.push_back(BuildModInfo(g, d1Path, d1Name, L""));
                continue;
            }

            std::vector<WIN32_FIND_DATAW> d2Entries;
            EnumDirEntries(d1Path, d2Entries, true);

            std::vector<std::wstring> childModNames;
            for (const auto& d2 : d2Entries) {
                if ((d2.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
                    continue;
                }
                std::wstring d2Name = d2.cFileName;
                if (IsBackupDirName(d2Name.c_str())) {
                    continue;
                }
                std::wstring d2Path = JoinPath(d1Path, d2Name);
                if (HasIniRecursive(d2Path, 2)) {
                    childModNames.push_back(std::move(d2Name));
                }
            }

            if (!childModNames.empty()) {
                for (const auto& d2Name : childModNames) {
                    result.push_back(BuildModInfo(g, JoinPath(d1Path, d2Name), d2Name, d1Name));
                }
            } else {
                result.push_back(BuildModInfo(g, d1Path, d1Name, L""));
            }
        }

        const std::wstring archiveDir = ModArchiveDir(g);
        for (const auto& packedName : ListPackedMods(g)) {
            bool alreadyListed = false;
            for (const auto& existing : result) {
                if (IEquals(existing.folderName, packedName)) {
                    alreadyListed = true;
                    break;
                }
            }
            if (alreadyListed) continue;

            ModInfo m;
            m.folderName = packedName;
            m.enabled = false;
            m.packed = true;
            m.displayName = MakeDisplayName(packedName);
            m.path = JoinPath(archiveDir, packedName + L".zip");
            m.excluded = IsModExcluded(g, packedName);
            WIN32_FILE_ATTRIBUTE_DATA fad{};
            if (GetFileAttributesExW(m.path.c_str(), GetFileExInfoStandard, &fad)) {
                m.size = (static_cast<ULONGLONG>(fad.nFileSizeHigh) << 32) | fad.nFileSizeLow;
            }
            result.push_back(std::move(m));
        }

        // 0.0.7: character column (hashdb.cpp). Only when the game's table is cached; detection itself is cached by (path, mtime).
        if (HashDbAvailable(g)) {
            for (auto& m : result) if (!m.packed) m.character = DetectModCharacter(g, m);
        }

        std::sort(result.begin(), result.end(), [](const ModInfo& a, const ModInfo& b) {
            int catCmp = ICompareW(a.category, b.category);
            if (catCmp != 0) return catCmp < 0;
            int nameCmp = ICompareW(a.displayName, b.displayName);
            if (nameCmp != 0) return nameCmp < 0;
            return ICompareW(a.folderName, b.folderName) < 0;
        });
    } catch (...) {
        LOGE(L"ScanMods: unexpected error while scanning mods for %s", g.id ? g.id : L"");
    }
    return result;
}

bool SetModEnabled(const GameDef& g, ModInfo& m, bool enable, std::wstring& err) {
    err.clear();

    if (!enable && m.packed) {
        m.enabled = false;
        m.displayName = MakeDisplayName(m.folderName);
        return true;
    }

    bool unpackedNow = false;
    if (enable && m.packed) {
        if (!UnpackMod(g, m.folderName, err)) {
            return false;
        }
        unpackedNow = true;
        m.packed = false;
        m.path = JoinPath(ModsDir(g), m.folderName);
        m.size = DirSize(m.path);
        m.previews = FindPreviewImagesImpl(m.path);
        m.preview = m.previews.empty() ? std::wstring() : m.previews.front();
    }

    std::wstring newName;
    if (enable) {
        if (IStartsWith(m.folderName, L"DISABLED")) {
            newName = StripDisabledPrefixRaw(m.folderName);
            if (newName.empty()) {
                err = T("err.invalid_name");
                LOGE(L"SetModEnabled: cannot strip DISABLED prefix from %s", m.folderName.c_str());
                return false;
            }
        } else {
            newName = m.folderName;
        }
    } else {
        if (IStartsWith(m.folderName, L"DISABLED")) {
            newName = m.folderName;
        } else {
            newName = L"DISABLED " + m.folderName;
        }
    }

    std::wstring parent = ParentOf(m.path);
    std::wstring newPath = JoinPath(parent, newName);

    bool toggled = unpackedNow;
    if (!IEquals(m.path, newPath)) {
        if (PathExists(newPath)) {
            err = T("err.already_exists");
            LOGE(L"SetModEnabled: target path already exists: %s", newPath.c_str());
            return false;
        }

        if (!MoveFileW(m.path.c_str(), newPath.c_str())) {
            DWORD gle = GetLastError();
            err = std::wstring(T("err.mod_toggle")) + L": " + FormatWin32Error(gle);
            LOGE(L"SetModEnabled: MoveFileW failed (%s -> %s): %s",
                 m.path.c_str(), newPath.c_str(), err.c_str());
            return false;
        }

        std::wstring oldPath = m.path;
        m.folderName = newName;
        m.path = newPath;
        m.enabled = enable;
        m.displayName = MakeDisplayName(newName);
        if (!m.preview.empty() && IStartsWith(m.preview, oldPath)) {
            if (m.preview.size() > oldPath.size() &&
                (m.preview[oldPath.size()] == L'\\' || m.preview[oldPath.size()] == L'/')) {
                m.preview = newPath + m.preview.substr(oldPath.size());
            }
        }
        for (auto& pv : m.previews) {   // 0.1.1: keep every preview path valid after the rename
            if (pv.size() > oldPath.size() && IStartsWith(pv, oldPath) && (pv[oldPath.size()] == L'\\' || pv[oldPath.size()] == L'/'))
                pv = newPath + pv.substr(oldPath.size());
        }
        toggled = true;
    } else {
        m.enabled = enable;
        m.displayName = MakeDisplayName(m.folderName);
    }

    if (!enable && Cfg().spaceSaver && !IsModExcluded(g, m.folderName)) {
        std::wstring packErr;
        if (PackMod(g, m.folderName, packErr)) {
            m.packed = true;
            m.path = JoinPath(ModArchiveDir(g), m.folderName + L".zip");
            m.preview.clear();
            WIN32_FILE_ATTRIBUTE_DATA fad{};
            if (GetFileAttributesExW(m.path.c_str(), GetFileExInfoStandard, &fad)) {
                m.size = (static_cast<ULONGLONG>(fad.nFileSizeHigh) << 32) | fad.nFileSizeLow;
            }
        } else {
            LOGW(L"SetModEnabled: PackMod failed for %s: %s", m.folderName.c_str(), packErr.c_str());
        }
    }

    if (toggled && !t_inBatchPreset && Cfg().modAutoReload && IsGameRunning(g)) {
        GameDef gCopy = g;
        std::thread([gCopy]() { SendReloadKey(gCopy); }).detach();
    }
    return true;
}

bool ImportModArchive(const GameDef& g, const std::wstring& archivePath, std::wstring& err) {
    err.clear();

    if (!PathExists(archivePath) || IsDir(archivePath)) {
        err = T("err.not_found");
        LOGE(L"ImportModArchive: archive not found: %s", archivePath.c_str());
        return false;
    }

    std::wstring fileName = FileNameOf(archivePath);
    (void)fileName;

    if (!IsArchiveFile(archivePath)) {
        err = T("err.archive_unsupported");
        LOGE(L"ImportModArchive: unsupported archive format: %s", archivePath.c_str());
        return false;
    }

    std::wstring tempRoot = TempDir();
    if (!EnsureDir(tempRoot)) {
        err = T("err.extract_failed");
        LOGE(L"ImportModArchive: failed to create TempDir %s", tempRoot.c_str());
        return false;
    }

    std::wstring tempExtract = JoinPath(tempRoot, L"import_" + std::to_wstring(GetTickCount64()));
    if (!EnsureDir(tempExtract)) {
        err = T("err.extract_failed");
        LOGE(L"ImportModArchive: failed to create temp extract dir %s", tempExtract.c_str());
        return false;
    }

    if (!ExtractArchive(archivePath, tempExtract, err)) {
        if (err.empty()) {
            err = T("err.extract_failed");
        }
        LOGE(L"ImportModArchive: ExtractArchive failed for %s: %s", archivePath.c_str(), err.c_str());
        DeleteDirRecursive(tempExtract);
        return false;
    }

    std::vector<WIN32_FIND_DATAW> entries;
    EnumDirEntries(tempExtract, entries, true);

    int dirCount = 0;
    int fileCount = 0;
    std::wstring singleDirName;
    for (const auto& fd : entries) {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            ++dirCount;
            if (dirCount == 1) {
                singleDirName = fd.cFileName;
            }
        } else {
            ++fileCount;
        }
    }

    if (dirCount == 0 && fileCount == 0) {
        DeleteDirRecursive(tempExtract);
        err = T("err.extract_failed");
        LOGE(L"ImportModArchive: archive extracted empty: %s", archivePath.c_str());
        return false;
    }

    std::wstring sourceDir;
    std::wstring baseName;
    if (dirCount == 1 && fileCount == 0 && !IEquals(singleDirName, L"fomod")) {
        sourceDir = JoinPath(tempExtract, singleDirName);
        baseName = singleDirName;
    } else {
        sourceDir = tempExtract;
        baseName = ArchiveBaseName(archivePath);   // 0.0.5 QA fix #7 (Claude integration)
    }

    std::wstring fomodOutDir;
    if (g.fomod && HasFomod(sourceDir)) {
        FomodConfig fomodCfg;
        if (!ParseFomod(sourceDir, fomodCfg, err)) {
            if (err.empty()) {
                err = TT("fomod.parse_failed",
                         L"Không đọc được cấu hình FOMOD (XML không hợp lệ).",
                         L"Failed to parse FOMOD configuration (invalid XML).");
            }
            LOGE(L"ImportModArchive: ParseFomod failed for %s: %s", archivePath.c_str(), err.c_str());
            DeleteDirRecursive(tempExtract);
            return false;
        }
        if (baseName.empty() && !fomodCfg.moduleName.empty()) {
            baseName = fomodCfg.moduleName;
        }

        std::vector<std::vector<std::vector<int>>> selection;
        if (!ShowFomodWizard(MainWindow(), sourceDir, fomodCfg, selection)) {
            err = TT("fomod.cancelled",
                     L"Đã huỷ cài đặt FOMOD.",
                     L"FOMOD installation cancelled.");
            LOGI(L"ImportModArchive: FOMOD wizard cancelled for %s", archivePath.c_str());
            DeleteDirRecursive(tempExtract);
            return false;
        }

        fomodOutDir = JoinPath(tempRoot, L"fomod_out_" + std::to_wstring(GetTickCount64()));
        if (!EnsureDir(fomodOutDir)) {
            err = T("err.extract_failed");
            LOGE(L"ImportModArchive: failed to create fomod temp dir %s", fomodOutDir.c_str());
            DeleteDirRecursive(tempExtract);
            return false;
        }

        if (!ApplyFomod(sourceDir, fomodCfg, selection, fomodOutDir, err)) {
            if (err.empty()) {
                err = TT("fomod.apply_failed",
                         L"Không thể sao chép tệp đã chọn từ gói FOMOD.",
                         L"Failed to copy selected files from the FOMOD package.");
            }
            LOGE(L"ImportModArchive: ApplyFomod failed for %s: %s", archivePath.c_str(), err.c_str());
            DeleteDirRecursive(fomodOutDir);
            DeleteDirRecursive(tempExtract);
            return false;
        }
        sourceDir = fomodOutDir;
    }

    std::wstring modsRoot = ModsDir(g);
    if (!EnsureDir(modsRoot)) {
        if (!fomodOutDir.empty()) DeleteDirRecursive(fomodOutDir);
        DeleteDirRecursive(tempExtract);
        err = T("err.access_denied");
        LOGE(L"ImportModArchive: failed to create ModsDir %s", modsRoot.c_str());
        return false;
    }

    std::wstring destDir = UniqueTargetPath(modsRoot, baseName);
    if (!MoveFileW(sourceDir.c_str(), destDir.c_str())) {
        if (!CopyDirRecursive(sourceDir, destDir)) {
            DeleteDirRecursive(destDir);
            if (!fomodOutDir.empty()) DeleteDirRecursive(fomodOutDir);
            DeleteDirRecursive(tempExtract);
            err = T("err.extract_failed");
            LOGE(L"ImportModArchive: failed to move/copy %s -> %s", sourceDir.c_str(), destDir.c_str());
            return false;
        }
    }

    if (!fomodOutDir.empty() && PathExists(fomodOutDir)) {
        DeleteDirRecursive(fomodOutDir);
    }
    if (PathExists(tempExtract)) {
        DeleteDirRecursive(tempExtract);
    }
    return true;
}

bool ImportModFolder(const GameDef& g, const std::wstring& folderPath, std::wstring& err) {
    err.clear();

    std::wstring cleanSrc = StripTrailingSlashes(folderPath);
    if (!IsDir(cleanSrc)) {
        err = T("err.not_found");
        LOGE(L"ImportModFolder: source is not a directory: %s", folderPath.c_str());
        return false;
    }

    std::wstring modsRoot = ModsDir(g);
    if (!EnsureDir(modsRoot)) {
        err = T("err.access_denied");
        LOGE(L"ImportModFolder: failed to create ModsDir %s", modsRoot.c_str());
        return false;
    }

    std::wstring baseName = FileNameOf(cleanSrc);
    if (baseName.empty()) {
        err = T("err.invalid_name");
        LOGE(L"ImportModFolder: invalid folder name for %s", folderPath.c_str());
        return false;
    }

    std::wstring destDir = UniqueTargetPath(modsRoot, baseName);
    if (IStartsWith(destDir, cleanSrc + L"\\") || IEquals(destDir, cleanSrc)) {
        err = T("err.invalid_name");
        LOGE(L"ImportModFolder: destination cannot be inside source (%s)", cleanSrc.c_str());
        return false;
    }

    if (!CopyDirRecursive(cleanSrc, destDir)) {
        DeleteDirRecursive(destDir);
        err = T("err.unknown");
        LOGE(L"ImportModFolder: CopyDirRecursive failed (%s -> %s)", cleanSrc.c_str(), destDir.c_str());
        return false;
    }
    return true;
}

bool DeleteMod(const GameDef& g, const ModInfo& m, std::wstring& err) {
    (void)g;
    err.clear();

    if (!PathExists(m.path)) {
        err = T("err.not_found");
        LOGE(L"DeleteMod: path does not exist: %s", m.path.c_str());
        return false;
    }

    if (!MoveToRecycleBin(m.path)) {
        err = T("err.mod_delete");
        LOGE(L"DeleteMod: MoveToRecycleBin failed for %s", m.path.c_str());
        return false;
    }
    return true;
}

std::vector<std::wstring> ListPresets(const GameDef& g) {
    std::vector<std::wstring> names;
    std::wstring dir = PresetsDir(g);
    if (!EnsureDir(dir)) {
        LOGE(L"ListPresets: failed to ensure PresetsDir %s", dir.c_str());
        return names;
    }

    std::vector<WIN32_FIND_DATAW> entries;
    EnumDirEntries(dir, entries, true);
    for (const auto& fd : entries) {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            continue;
        }
        std::wstring fn = fd.cFileName;
        if (EndsWithI(fn, L".txt") && fn.size() > 4) {
            names.push_back(fn.substr(0, fn.size() - 4));
        }
    }

    std::sort(names.begin(), names.end(), [](const std::wstring& a, const std::wstring& b) {
        return ICompareW(a, b) < 0;
    });
    return names;
}

bool SavePreset(const GameDef& g, const std::wstring& name, std::wstring& err) {
    err.clear();

    if (!IsValidPresetName(name)) {
        err = T("err.invalid_name");
        LOGE(L"SavePreset: invalid preset name '%s'", name.c_str());
        return false;
    }

    std::wstring dir = PresetsDir(g);
    if (!EnsureDir(dir)) {
        err = T("err.access_denied");
        LOGE(L"SavePreset: failed to ensure PresetsDir %s", dir.c_str());
        return false;
    }

    std::vector<ModInfo> mods = ScanMods(g);
    std::string utf8;
    for (const auto& m : mods) {
        if (m.enabled) {
            utf8 += WToUtf8(m.displayName);
            utf8 += '\n';
        }
    }

    std::wstring filePath = JoinPath(dir, name + L".txt");
    if (!WriteFileBytes(filePath, utf8)) {
        err = T("err.access_denied");
        LOGE(L"SavePreset: failed to write %s", filePath.c_str());
        return false;
    }
    return true;
}

bool ApplyPreset(const GameDef& g, const std::wstring& name, std::wstring& err) {
    err.clear();

    if (!IsValidPresetName(name)) {
        err = T("err.invalid_name");
        LOGE(L"ApplyPreset: invalid preset name '%s'", name.c_str());
        return false;
    }

    std::wstring filePath = JoinPath(PresetsDir(g), name + L".txt");
    std::wstring content;
    if (!ReadTextFile(filePath, content)) {
        err = T("err.not_found");
        LOGE(L"ApplyPreset: failed to read preset %s", filePath.c_str());
        return false;
    }

    std::set<std::wstring> wanted;
    size_t pos = 0;
    while (pos < content.size()) {
        size_t eol = content.find(L'\n', pos);
        std::wstring line = (eol == std::wstring::npos) ? content.substr(pos) : content.substr(pos, eol - pos);
        pos = (eol == std::wstring::npos) ? content.size() : (eol + 1);
        line = TrimW(line);
        if (!line.empty()) {
            wanted.insert(ToLowerW(line));
        }
    }

    std::vector<ModInfo> mods = ScanMods(g);
    int attempted = 0;
    int failed = 0;
    std::wstring firstErr;

    {
        struct BatchPresetGuard {
            bool prev;
            BatchPresetGuard() : prev(t_inBatchPreset) { t_inBatchPreset = true; }
            ~BatchPresetGuard() { t_inBatchPreset = prev; }
        } batchGuard;

        for (auto& m : mods) {
            if (m.excluded || IsModExcluded(g, m.folderName)) {
                continue;
            }
            bool desired = wanted.find(ToLowerW(TrimW(m.displayName))) != wanted.end();
            if (m.enabled != desired) {
                ++attempted;
                std::wstring perErr;
                if (!SetModEnabled(g, m, desired, perErr)) {
                    ++failed;
                    if (firstErr.empty()) {
                        firstErr = perErr;
                    }
                    LOGE(L"ApplyPreset: failed to %s '%s': %s",
                         desired ? L"enable" : L"disable",
                         m.displayName.c_str(),
                         perErr.c_str());
                }
            }
        }
    }

    if (attempted > 0 && failed == attempted) {
        err = firstErr.empty() ? std::wstring(T("err.mod_toggle")) : firstErr;
        return false;
    }
    if (Cfg().modAutoReload && IsGameRunning(g)) {
        SendReloadKey(g);
    }
    return true;
}

bool DeletePreset(const GameDef& g, const std::wstring& name, std::wstring& err) {
    err.clear();

    if (!IsValidPresetName(name)) {
        err = T("err.invalid_name");
        LOGE(L"DeletePreset: invalid preset name '%s'", name.c_str());
        return false;
    }

    std::wstring filePath = JoinPath(PresetsDir(g), name + L".txt");
    if (!DeleteFileW(filePath.c_str())) {
        DWORD gle = GetLastError();
        err = (gle == ERROR_FILE_NOT_FOUND) ? std::wstring(T("err.not_found")) : FormatWin32Error(gle);
        LOGE(L"DeletePreset: DeleteFileW failed for %s: %s", filePath.c_str(), err.c_str());
        return false;
    }
    return true;
}

// 0.1.1 public wrapper (core.h); the implementation lives in the file-local namespace with FindPreviewImage
std::vector<std::wstring> FindPreviewImages(const std::wstring& modDir) { return FindPreviewImagesImpl(modDir); }

} // namespace yomi
