// platforms.cpp - find games installed through Steam / Epic Games (owner: Claude). 0.0.2
// Idea taken from XXMI Launcher "platforms": read the launchers' own library files instead of scanning disks.
//   Steam: <Steam>\steamapps\libraryfolders.vdf -> every library -> steamapps\common\<game folder>
//   Epic : %ProgramData%\Epic\EpicGamesLauncher\Data\Manifests\*.item (JSON: InstallLocation, LaunchExecutable)
// Results are existing exe paths whose file name is listed in GameDef::exeNames. Hard time limit 2 s.
#include "core.h"
#include "json.h"
#include <shlobj.h>

namespace yomi {

static std::wstring RegStr(HKEY root, const wchar_t* key, const wchar_t* val, REGSAM view = 0) {
    HKEY h; std::wstring out;
    if (RegOpenKeyExW(root, key, 0, KEY_READ | view, &h) != ERROR_SUCCESS) return out;
    wchar_t buf[1024]; DWORD sz = sizeof(buf) - sizeof(wchar_t), type = 0;
    if (RegQueryValueExW(h, val, nullptr, &type, (BYTE*)buf, &sz) == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ)) {
        buf[sz / sizeof(wchar_t)] = 0; out = buf;
    }
    RegCloseKey(h);
    for (auto& c : out) if (c == L'/') c = L'\\';
    return out;
}

static bool NameMatches(const std::wstring& file, const std::vector<std::wstring>& names) {
    for (auto& n : names) if (IEquals(file, n)) return true;
    return false;
}

// Depth-limited search for one of the exe names below dir (game exes sit at most 4 levels deep, e.g. Hotta\Binaries\Win64).
static void FindExe(const std::wstring& dir, const std::vector<std::wstring>& names, int depth, DWORD deadline, std::vector<std::wstring>& out) {
    if (depth < 0 || GetTickCount() > deadline) return;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileExW(JoinPath(dir, L"*").c_str(), FindExInfoStandard, &fd, FindExSearchNameMatch, nullptr, 0);
    if (h == INVALID_HANDLE_VALUE) return;
    std::vector<std::wstring> subdirs;
    do {
        std::wstring n = fd.cFileName;
        if (n == L"." || n == L"..") continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) subdirs.push_back(n);
        } else if (NameMatches(n, names)) {
            out.push_back(JoinPath(dir, n));
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    for (auto& s : subdirs) FindExe(JoinPath(dir, s), names, depth - 1, deadline, out);
}

// Reads <steamRoot>\\steamapps\\libraryfolders.vdf and appends every library (deduplicated). 0.0.4: Linux paths ("/mnt/x")
// written by the native Linux Steam client are converted to Wine paths (Z:\\mnt\\x).
static void AddSteamRoot(const std::wstring& steam, std::vector<std::wstring>& libs) {
    if (steam.empty() || !IsDir(steam)) return;
    for (auto& l : libs) if (IEquals(l, steam)) return;
    libs.push_back(steam);
    std::wstring vdf;
    if (ReadTextFile(JoinPath(steam, L"steamapps\\libraryfolders.vdf"), vdf)) {
        // lines like:   "path"		"D:\\SteamLibrary"
        size_t pos = 0;
        while ((pos = vdf.find(L"\"path\"", pos)) != std::wstring::npos) {
            pos += 6;
            size_t a = vdf.find(L'"', pos); if (a == std::wstring::npos) break;
            size_t b = vdf.find(L'"', a + 1); if (b == std::wstring::npos) break;
            std::wstring p = vdf.substr(a + 1, b - a - 1), clean;
            for (size_t i = 0; i < p.size(); ++i) {
                if (p[i] == L'\\' && i + 1 < p.size() && p[i + 1] == L'\\') ++i;
                clean += p[i];
            }
            clean = UnixToWinePath(clean);   // no-op for Windows paths
            bool dup = false;
            for (auto& l : libs) if (IEquals(l, clean)) dup = true;
            if (!dup && IsDir(clean)) libs.push_back(clean);
            pos = b + 1;
        }
    }
}

static std::vector<std::wstring> SteamLibraries() {
    std::vector<std::wstring> libs;
    std::wstring steam = RegStr(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath");
    if (steam.empty()) steam = RegStr(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Valve\\Steam", L"InstallPath", KEY_WOW64_32KEY);
    if (steam.empty()) steam = RegStr(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Valve\\Steam", L"InstallPath", KEY_WOW64_64KEY);
    AddSteamRoot(steam, libs);
    // 0.0.4 Linux: the launcher runs inside a Wine/Proton prefix; the native Steam client lives in the Unix home.
    std::wstring home = WineHomeDir();
    if (!home.empty()) {
        static const wchar_t* const kLinuxSteam[] = {
            L".local\\share\\Steam", L".steam\\steam", L".steam\\root",
            L".var\\app\\com.valvesoftware.Steam\\.local\\share\\Steam",   // Flatpak
            L"snap\\steam\\common\\.local\\share\\Steam" };              // Snap
        for (auto rel : kLinuxSteam) AddSteamRoot(JoinPath(home, rel), libs);
        LOGI(L"Wine %ls (%ls): %zu Steam libraries from %ls", WineVersion().c_str(), WineHostSystem().c_str(), libs.size(), home.c_str());
    }
    return libs;
}

std::vector<std::wstring> DetectFromLaunchers(const GameDef& g) {
    std::vector<std::wstring> found;
    DWORD deadline = GetTickCount() + 2000;
    auto names = SplitBar(g.exeNames);
    auto hints = SplitBar(g.folderHints);

    // ---- Steam
    for (auto& lib : SteamLibraries()) {
        std::wstring common = JoinPath(lib, L"steamapps\\common");
        for (auto& hnt : hints) {
            std::wstring d = JoinPath(common, hnt);
            if (IsDir(d)) FindExe(d, names, 4, deadline, found);
        }
    }

    // ---- Epic Games
    wchar_t pd[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_COMMON_APPDATA, nullptr, 0, pd))) {
        std::wstring man = JoinPath(pd, L"Epic\\EpicGamesLauncher\\Data\\Manifests");
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(JoinPath(man, L"*.item").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (GetTickCount() > deadline) break;
                std::string text; JVal root;
                if (!ReadFileBytes(JoinPath(man, fd.cFileName), text) || text.size() > 512 * 1024) continue;
                if (!ParseJson(text, root) || root.type != JVal::Obj) continue;
                std::wstring loc = root.wstr("InstallLocation"), exe = root.wstr("LaunchExecutable"), name = root.wstr("DisplayName");
                for (auto& c : loc) if (c == L'/') c = L'\\';
                for (auto& c : exe) if (c == L'/') c = L'\\';
                if (loc.empty() || !IsDir(loc)) continue;
                bool relevant = NameMatches(FileNameOf(exe), names);
                for (auto& hnt : hints) if (IEquals(name, hnt) || IEquals(FileNameOf(loc), hnt)) relevant = true;
                if (relevant) FindExe(loc, names, 4, deadline, found);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
    }

    // de-duplicate (case-insensitive)
    std::vector<std::wstring> uniq;
    for (auto& f : found) {
        bool dup = false;
        for (auto& u : uniq) if (IEquals(u, f)) dup = true;
        if (!dup) uniq.push_back(f);
    }
    if (!uniq.empty()) LOGI(L"Launchers: %zu exe found for %ls (first: %ls)", uniq.size(), g.id, uniq[0].c_str());
    return uniq;
}

} // namespace yomi
