// Yomi-Game Mod Launcher - Unreal .pak skin mod management (owner: Antigravity).
// Pure file management in the game's ~mods folder; no signature bypass.
// Target: C++17, Win32 API only, Windows 7 SP1+ compatible, UTF-8 without BOM.
#include "core.h"

#include <algorithm>
#include <utility>

namespace yomi {
namespace {

std::wstring ToLowerW(std::wstring s) {
    if (!s.empty()) {
        CharLowerBuffW(&s[0], static_cast<DWORD>(s.size()));
    }
    return s;
}

bool EndsWithI(const std::wstring& s, const std::wstring& suffix) {
    if (s.size() < suffix.size()) return false;
    return IEquals(s.substr(s.size() - suffix.size()), suffix);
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

std::wstring FormatWin32Error(DWORD code) {
    LPWSTR buf = nullptr;
    DWORD len = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, code, 0, reinterpret_cast<LPWSTR>(&buf), 0, nullptr);
    std::wstring msg;
    if (len > 0 && buf) {
        msg.assign(buf, len);
        LocalFree(buf);
        while (!msg.empty() && (msg.back() == L'\r' || msg.back() == L'\n' || msg.back() == L' ')) {
            msg.pop_back();
        }
    }
    if (msg.empty()) msg = L"Win32 error " + std::to_wstring(code);
    return msg;
}

bool ParsePakFileName(const std::wstring& fileName, std::wstring& outStem,
                      std::wstring& outExt, bool& outDisabled) {
    std::wstring base = fileName;
    outDisabled = false;
    if (EndsWithI(base, L".disabled")) {
        outDisabled = true;
        base.resize(base.size() - 9);
    }

    static const wchar_t* const kExts[] = {L".pak", L".utoc", L".ucas"};
    for (const wchar_t* ext : kExts) {
        if (EndsWithI(base, ext)) {
            size_t extLen = wcslen(ext);
            if (base.size() <= extLen) return false;
            outStem = base.substr(0, base.size() - extLen);
            outExt = base.substr(base.size() - extLen);
            return true;
        }
    }
    return false;
}

int ExtOrder(const std::wstring& path) {
    std::wstring base = FileNameOf(path);
    if (EndsWithI(base, L".disabled")) base.resize(base.size() - 9);
    if (EndsWithI(base, L".pak")) return 0;
    if (EndsWithI(base, L".utoc")) return 1;
    if (EndsWithI(base, L".ucas")) return 2;
    return 3;
}

bool StemConflictsInDir(const std::wstring& destDir, const std::wstring& stem) {
    static const wchar_t* const kExts[] = {L".pak", L".utoc", L".ucas"};
    for (const wchar_t* ext : kExts) {
        std::wstring p = JoinPath(destDir, stem + ext);
        if (PathExists(p) || PathExists(p + L".disabled")) return true;
    }
    return false;
}

std::wstring UniquePakStem(const std::wstring& destDir, const std::wstring& rawStem) {
    std::wstring clean = rawStem.empty() ? L"Mod" : rawStem;
    if (!StemConflictsInDir(destDir, clean)) return clean;
    for (int i = 2; ; ++i) {
        std::wstring cand = clean + L" (" + std::to_wstring(i) + L")";
        if (!StemConflictsInDir(destDir, cand)) return cand;
    }
}

struct PakGroup {
    std::wstring dir;
    std::wstring stem;
    std::vector<std::pair<std::wstring, std::wstring>> files; // (fullSrcPath, lowercaseExt)
};

bool CopyPakGroup(const std::wstring& srcDir, const std::wstring& srcStem,
                  const std::wstring& destDir, std::wstring& err) {
    std::vector<std::pair<std::wstring, std::wstring>> srcFiles;
    static const wchar_t* const kExts[] = {L".pak", L".utoc", L".ucas"};

    WIN32_FIND_DATAW fd = {};
    HANDLE h = FindFirstFileW(JoinPath(srcDir, L"*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) continue;
            std::wstring stem, ext;
            bool disabled = false;
            if (!ParsePakFileName(fd.cFileName, stem, ext, disabled) || disabled) continue;
            if (IEquals(stem, srcStem)) {
                srcFiles.push_back({JoinPath(srcDir, fd.cFileName), ToLowerW(ext)});
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }

    if (srcFiles.empty()) {
        for (const wchar_t* ext : kExts) {
            std::wstring p = JoinPath(srcDir, srcStem + ext);
            if (PathExists(p) && !IsDir(p)) {
                srcFiles.push_back({p, ext});
            }
        }
    }

    if (srcFiles.empty()) {
        err = T("err.not_found");
        LOGE(L"CopyPakGroup: no .pak/.utoc/.ucas files found for stem '%ls' in %ls",
             srcStem.c_str(), srcDir.c_str());
        return false;
    }

    std::wstring destStem = UniquePakStem(destDir, srcStem);
    std::vector<std::wstring> copied;
    for (const auto& sf : srcFiles) {
        std::wstring dst = JoinPath(destDir, destStem + sf.second);
        if (!CopyFileReplace(sf.first, dst)) {
            DWORD gle = GetLastError();
            for (const auto& c : copied) DeleteFileW(c.c_str());
            err = std::wstring(T("err.access_denied")) + L": " + FormatWin32Error(gle);
            LOGE(L"CopyPakGroup: failed copying %ls -> %ls: %ls",
                 sf.first.c_str(), dst.c_str(), err.c_str());
            return false;
        }
        copied.push_back(std::move(dst));
    }

    LOGI(L"Imported pak mod '%ls' (%lu file(s)) -> %ls",
         destStem.c_str(), static_cast<unsigned long>(copied.size()), destDir.c_str());
    return true;
}

void CollectPakFilesRecursive(const std::wstring& dir, std::vector<PakGroup>& groups) {
    WIN32_FIND_DATAW fd = {};
    HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;

    std::vector<std::wstring> subDirs;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        std::wstring full = JoinPath(dir, fd.cFileName);
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            subDirs.push_back(std::move(full));
            continue;
        }
        std::wstring stem, ext;
        bool disabled = false;
        if (!ParsePakFileName(fd.cFileName, stem, ext, disabled) || disabled) continue;

        PakGroup* target = nullptr;
        for (PakGroup& grp : groups) {
            if (IEquals(grp.dir, dir) && IEquals(grp.stem, stem)) {
                target = &grp;
                break;
            }
        }
        if (!target) {
            groups.push_back({dir, stem, {}});
            target = &groups.back();
        }
        target->files.push_back({std::move(full), ToLowerW(ext)});
    } while (FindNextFileW(h, &fd));
    FindClose(h);

    for (const auto& sub : subDirs) {
        CollectPakFilesRecursive(sub, groups);
    }
}

} // namespace

std::wstring PakModsDir(const GameDef& g) {
    if (!g.pakSubdir || !g.pakSubdir[0]) return L"";
    std::wstring root = GameRootDir(g);
    if (root.empty()) return L"";
    return JoinPath(root, g.pakSubdir);
}

std::vector<PakMod> ScanPakMods(const GameDef& g) {
    std::vector<PakMod> result;
    std::wstring dir = PakModsDir(g);
    if (dir.empty() || !IsDir(dir)) return result;

    WIN32_FIND_DATAW fd = {};
    HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) {
        DWORD gle = GetLastError();
        if (gle != ERROR_FILE_NOT_FOUND && gle != ERROR_NO_MORE_FILES) {
            LOGE(L"ScanPakMods: failed to scan %ls: %ls", dir.c_str(), FormatWin32Error(gle).c_str());
        }
        return result;
    }

    struct GroupAcc {
        PakMod mod;
        bool anyEnabled = false;
    };
    std::vector<GroupAcc> acc;

    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) continue;
        std::wstring stem, ext;
        bool disabled = false;
        if (!ParsePakFileName(fd.cFileName, stem, ext, disabled)) continue;

        GroupAcc* found = nullptr;
        for (GroupAcc& ga : acc) {
            if (IEquals(ga.mod.name, stem)) {
                found = &ga;
                break;
            }
        }
        if (!found) {
            acc.push_back({});
            found = &acc.back();
            found->mod.name = stem;
        }
        found->mod.files.push_back(JoinPath(dir, fd.cFileName));
        found->mod.size += (static_cast<ULONGLONG>(fd.nFileSizeHigh) << 32) | fd.nFileSizeLow;
        if (!disabled) found->anyEnabled = true;
    } while (FindNextFileW(h, &fd));
    FindClose(h);

    result.reserve(acc.size());
    for (auto& ga : acc) {
        ga.mod.enabled = ga.anyEnabled;
        std::sort(ga.mod.files.begin(), ga.mod.files.end(), [](const std::wstring& a, const std::wstring& b) {
            int oa = ExtOrder(a), ob = ExtOrder(b);
            if (oa != ob) return oa < ob;
            return ICompareW(a, b) < 0;
        });
        result.push_back(std::move(ga.mod));
    }

    std::sort(result.begin(), result.end(), [](const PakMod& a, const PakMod& b) {
        return ICompareW(a.name, b.name) < 0;
    });
    return result;
}

bool SetPakModEnabled(const GameDef& g, PakMod& m, bool enable, std::wstring& err) {
    (void)g;
    err.clear();

    if (m.files.empty()) {
        err = T("err.not_found");
        LOGE(L"SetPakModEnabled: no files for pak mod '%ls'", m.name.c_str());
        return false;
    }

    struct MovePlan {
        std::wstring src;
        std::wstring dst;
        bool changed;
    };
    std::vector<MovePlan> plan;
    plan.reserve(m.files.size());

    for (const std::wstring& f : m.files) {
        std::wstring dst = f;
        if (enable) {
            if (EndsWithI(f, L".disabled")) dst = f.substr(0, f.size() - 9);
        } else {
            if (!EndsWithI(f, L".disabled")) dst = f + L".disabled";
        }
        bool changed = !IEquals(f, dst);
        if (changed) {
            if (!PathExists(f)) {
                err = T("err.not_found");
                LOGE(L"SetPakModEnabled: source file missing %ls", f.c_str());
                return false;
            }
            if (PathExists(dst)) {
                err = T("err.already_exists");
                LOGE(L"SetPakModEnabled: target already exists %ls", dst.c_str());
                return false;
            }
        }
        plan.push_back({f, dst, changed});
    }

    std::vector<std::pair<std::wstring, std::wstring>> doneMoves;
    for (const auto& mp : plan) {
        if (!mp.changed) continue;
        if (!MoveFileW(mp.src.c_str(), mp.dst.c_str())) {
            DWORD gle = GetLastError();
            err = std::wstring(T("err.mod_toggle")) + L": " + FormatWin32Error(gle);
            LOGE(L"SetPakModEnabled: MoveFileW failed (%ls -> %ls): %ls",
                 mp.src.c_str(), mp.dst.c_str(), err.c_str());
            for (auto it = doneMoves.rbegin(); it != doneMoves.rend(); ++it) {
                MoveFileW(it->second.c_str(), it->first.c_str());
            }
            return false;
        }
        doneMoves.push_back({mp.src, mp.dst});
    }

    for (size_t i = 0; i < plan.size(); ++i) {
        m.files[i] = plan[i].dst;
    }
    m.enabled = enable;
    return true;
}

bool ImportPakMod(const GameDef& g, const std::wstring& pathOrArchive, std::wstring& err) {
    err.clear();

    std::wstring destDir = PakModsDir(g);
    if (destDir.empty()) {
        err = T("pak.dir_unknown");
        LOGE(L"ImportPakMod: PakModsDir is unknown for %ls", g.id ? g.id : L"?");
        return false;
    }

    if (!PathExists(pathOrArchive) || IsDir(pathOrArchive)) {
        err = T("err.not_found");
        LOGE(L"ImportPakMod: source does not exist: %ls", pathOrArchive.c_str());
        return false;
    }

    if (!EnsureDir(destDir)) {
        err = T("err.access_denied");
        LOGE(L"ImportPakMod: failed to create ~mods dir %ls", destDir.c_str());
        return false;
    }

    if (EndsWithI(pathOrArchive, L".pak")) {
        std::wstring fileName = FileNameOf(pathOrArchive);
        if (fileName.size() <= 4) {
            err = T("err.invalid_name");
            LOGE(L"ImportPakMod: invalid .pak name %ls", pathOrArchive.c_str());
            return false;
        }
        std::wstring stem = fileName.substr(0, fileName.size() - 4);
        return CopyPakGroup(ParentOf(pathOrArchive), stem, destDir, err);
    }

    if (!IsArchiveFile(pathOrArchive)) {
        err = T("err.archive_unsupported");
        LOGE(L"ImportPakMod: unsupported file type %ls", pathOrArchive.c_str());
        return false;
    }

    std::wstring tempRoot = TempDir();
    if (!EnsureDir(tempRoot)) {
        err = T("err.access_denied");
        LOGE(L"ImportPakMod: cannot create TempDir %ls", tempRoot.c_str());
        return false;
    }

    std::wstring tempExtract = JoinPath(tempRoot, L"pak_" + std::to_wstring(GetTickCount64()));
    if (!EnsureDir(tempExtract)) {
        err = T("err.extract_failed");
        LOGE(L"ImportPakMod: cannot create temp extract dir %ls", tempExtract.c_str());
        return false;
    }

    if (!ExtractArchive(pathOrArchive, tempExtract, err)) {
        if (err.empty()) err = T("err.extract_failed");
        LOGE(L"ImportPakMod: ExtractArchive failed for %ls: %ls", pathOrArchive.c_str(), err.c_str());
        DeleteDirRecursive(tempExtract);
        return false;
    }

    std::vector<PakGroup> groups;
    CollectPakFilesRecursive(tempExtract, groups);
    if (groups.empty()) {
        DeleteDirRecursive(tempExtract);
        err = T("err.not_found");
        LOGE(L"ImportPakMod: no .pak/.utoc/.ucas files found in archive %ls", pathOrArchive.c_str());
        return false;
    }

    for (const PakGroup& grp : groups) {
        std::wstring destStem = UniquePakStem(destDir, grp.stem);
        std::vector<std::wstring> copied;
        for (const auto& sf : grp.files) {
            std::wstring dst = JoinPath(destDir, destStem + sf.second);
            if (!CopyFileReplace(sf.first, dst)) {
                DWORD gle = GetLastError();
                for (const auto& c : copied) DeleteFileW(c.c_str());
                err = std::wstring(T("err.access_denied")) + L": " + FormatWin32Error(gle);
                LOGE(L"ImportPakMod: failed copying %ls -> %ls: %ls",
                     sf.first.c_str(), dst.c_str(), err.c_str());
                DeleteDirRecursive(tempExtract);
                return false;
            }
            copied.push_back(std::move(dst));
        }
        LOGI(L"Imported pak mod '%ls' (%lu file(s)) from archive",
             destStem.c_str(), static_cast<unsigned long>(copied.size()));
    }

    DeleteDirRecursive(tempExtract);
    return true;
}

bool DeletePakMod(const GameDef& g, const PakMod& m, std::wstring& err) {
    (void)g;
    err.clear();

    if (m.files.empty()) {
        err = T("err.not_found");
        LOGE(L"DeletePakMod: empty file list for '%ls'", m.name.c_str());
        return false;
    }

    for (const std::wstring& f : m.files) {
        if (!PathExists(f)) continue;
        if (!MoveToRecycleBin(f)) {
            err = T("err.mod_delete");
            LOGE(L"DeletePakMod: MoveToRecycleBin failed for %ls", f.c_str());
            return false;
        }
    }
    return true;
}

} // namespace yomi
