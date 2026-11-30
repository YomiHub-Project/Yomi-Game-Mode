// Yomi-Game Mod Launcher - Importer packages, auto-detection, d3dx.ini loader patching, and game launch.
// Target: C++17, Win32 API only (Windows 7 SP1+), mingw-w64 GCC 13 / llvm-mingw clang / MSVC v143.
#include "core.h"
#include "ui.h"
#include <shellapi.h>
#include <algorithm>
#include <cctype>
#include <cwctype>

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

std::string TrimA(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) {
        ++a;
    }
    size_t b = s.size();
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) {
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

bool IContainsW(const std::wstring& haystack, const std::wstring& needle) {
    if (needle.empty()) return true;
    std::wstring h = ToLowerW(haystack);
    std::wstring n = ToLowerW(needle);
    return h.find(n) != std::wstring::npos;
}

bool IEndsWithW(const std::wstring& s, const std::wstring& suffix) {
    if (s.size() < suffix.size()) return false;
    return IEquals(s.substr(s.size() - suffix.size()), suffix);
}

bool IEqualsA(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

std::wstring FormatWin32Error(DWORD code) {
    wchar_t* msgBuf = nullptr;
    DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
    DWORD len = FormatMessageW(flags, nullptr, code, 0, reinterpret_cast<LPWSTR>(&msgBuf), 0, nullptr);
    std::wstring res;
    if (len > 0 && msgBuf) {
        res = TrimW(std::wstring(msgBuf, len));
    }
    if (msgBuf) {
        LocalFree(msgBuf);
    }
    if (res.empty()) {
        res = L"Win32 error " + std::to_wstring(code);
    }
    return res;
}

std::wstring ReadVersionTxt(const std::wstring& dir) {
    std::wstring content;
    if (!ReadTextFile(JoinPath(dir, L"yomi_version.txt"), content)) {
        return L"";
    }
    return TrimW(content);
}

// Parses lines such as:
//   global $version = 0.81
//   global $version = 1.2.3
//   global persist $wwmi_version = 0.7.5 ; comment
bool ParseIniVersion(const std::wstring& iniPath, const std::wstring& varName, std::wstring& outVer) {
    std::wstring text;
    if (!ReadTextFile(iniPath, text)) {
        return false;
    }

    size_t pos = 0;
    while (pos <= text.size()) {
        size_t nl = text.find(L'\n', pos);
        std::wstring line = (nl == std::wstring::npos) ? text.substr(pos) : text.substr(pos, nl - pos);
        if (!line.empty() && line.back() == L'\r') {
            line.pop_back();
        }

        size_t semi = line.find(L';');
        if (semi != std::wstring::npos) {
            line = line.substr(0, semi);
        }
        line = TrimW(line);

        if (IStartsWith(line, L"global")) {
            size_t i = 6;
            if (i < line.size() && (line[i] == L' ' || line[i] == L'\t')) {
                while (i < line.size() && (line[i] == L' ' || line[i] == L'\t')) ++i;
                std::wstring rest = line.substr(i);
                if (IStartsWith(rest, L"persist")) {
                    size_t p = 7;
                    if (p < rest.size() && (rest[p] == L' ' || rest[p] == L'\t')) {
                        while (p < rest.size() && (rest[p] == L' ' || rest[p] == L'\t')) ++p;
                        rest = rest.substr(p);
                    }
                }
                if (IStartsWith(rest, varName)) {
                    size_t k = varName.size();
                    while (k < rest.size() && (rest[k] == L' ' || rest[k] == L'\t')) ++k;
                    if (k < rest.size() && rest[k] == L'=') {
                        std::wstring val = TrimW(rest.substr(k + 1));
                        if (val.size() >= 2 && val.front() == L'"' && val.back() == L'"') {
                            val = TrimW(val.substr(1, val.size() - 2));
                        }
                        if (!val.empty()) {
                            outVer = val;
                            return true;
                        }
                    }
                }
            }
        }

        if (nl == std::wstring::npos) break;
        pos = nl + 1;
    }
    return false;
}

const ReleaseAsset* FindMatchingAsset(const ReleaseInfo& rel, const std::wstring& match) {
    for (const auto& asset : rel.assets) {
        if (!IEndsWithW(asset.name, L".zip")) continue;
        if (match.empty() || IContainsW(asset.name, match)) {
            return &asset;
        }
    }
    return nullptr;
}

std::wstring LocatePayloadRoot(const std::wstring& extractDir, const std::wstring& importerName) {
    if (PathExists(JoinPath(extractDir, L"d3dx.ini"))) {
        return extractDir;
    }

    if (IEquals(importerName, L"3DMIGOTO") && IsDir(JoinPath(extractDir, L"x64"))) {
        return JoinPath(extractDir, L"x64");
    }

    WIN32_FIND_DATAW fd = {};
    HANDLE hFind = FindFirstFileW(JoinPath(extractDir, L"*").c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE) {
        return extractDir;
    }

    int dirCount = 0;
    int fileCount = 0;
    std::wstring onlyDirName;
    do {
        std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            ++dirCount;
            onlyDirName = name;
        } else {
            ++fileCount;
        }
    } while (FindNextFileW(hFind, &fd));
    FindClose(hFind);

    if (dirCount == 1 && fileCount == 0) {
        std::wstring unwrapped = JoinPath(extractDir, onlyDirName);
        if (IEquals(importerName, L"3DMIGOTO") && IsDir(JoinPath(unwrapped, L"x64"))) {
            return JoinPath(unwrapped, L"x64");
        }
        return unwrapped;
    }

    return extractDir;
}

bool CopyDirPreservingUserDirs(const std::wstring& src, const std::wstring& dst,
                               bool isTopLevel, std::wstring& err) {
    if (!EnsureDir(dst)) {
        err = L"Failed to create directory: " + dst;
        LOGE(L"%ls", err.c_str());
        return false;
    }

    WIN32_FIND_DATAW fd = {};
    HANDLE hFind = FindFirstFileW(JoinPath(src, L"*").c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE) {
        DWORD gle = GetLastError();
        if (gle == ERROR_FILE_NOT_FOUND || gle == ERROR_NO_MORE_FILES) {
            return true;
        }
        err = L"Failed to enumerate " + src + L": " + FormatWin32Error(gle);
        LOGE(L"%ls", err.c_str());
        return false;
    }

    bool ok = true;
    do {
        std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;

        std::wstring srcChild = JoinPath(src, name);
        std::wstring dstChild = JoinPath(dst, name);
        bool isSubDir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;

        if (isSubDir) {
            if (isTopLevel && (IEquals(name, L"Mods") || IEquals(name, L"ShaderFixes")) && IsDir(dstChild)) {
                LOGI(L"Preserving existing user directory: %ls", dstChild.c_str());
                continue;
            }
            if (!CopyDirPreservingUserDirs(srcChild, dstChild, false, err)) {
                ok = false;
                break;
            }
        } else {
            if (!CopyFileReplace(srcChild, dstChild)) {
                err = L"Failed to copy file to " + dstChild + L": " + FormatWin32Error(GetLastError());
                LOGE(L"%ls", err.c_str());
                ok = false;
                break;
            }
        }
    } while (FindNextFileW(hFind, &fd));

    FindClose(hFind);
    return ok;
}

struct IniLine {
    std::string text;
    std::string eol;
};

bool UpdateD3dxBytesUtf8(const std::string& raw, const std::string& targetUtf8,
                         const std::string& loaderUtf8, std::string& out) {
    std::string defaultEol = "\r\n";
    if (raw.find("\r\n") != std::string::npos) {
        defaultEol = "\r\n";
    } else if (raw.find('\n') != std::string::npos) {
        defaultEol = "\n";
    }

    std::vector<IniLine> lines;
    size_t pos = 0;
    while (pos < raw.size()) {
        size_t i = pos;
        while (i < raw.size() && raw[i] != '\r' && raw[i] != '\n') {
            ++i;
        }
        std::string text = raw.substr(pos, i - pos);
        std::string eol;
        if (i < raw.size()) {
            if (raw[i] == '\r') {
                if (i + 1 < raw.size() && raw[i + 1] == '\n') {
                    eol = "\r\n";
                    pos = i + 2;
                } else {
                    eol = "\r";
                    pos = i + 1;
                }
            } else {
                eol = "\n";
                pos = i + 1;
            }
        } else {
            pos = i;
        }
        lines.push_back({std::move(text), std::move(eol)});
    }

    const size_t npos = static_cast<size_t>(-1);
    size_t loaderHeaderIdx = npos;
    size_t loaderEndIdx = npos;
    bool inLoader = false;
    bool foundTarget = false;
    bool foundLoader = false;

    for (size_t i = 0; i < lines.size(); ++i) {
        std::string check = lines[i].text;
        if (i == 0 && check.size() >= 3 &&
            static_cast<unsigned char>(check[0]) == 0xEF &&
            static_cast<unsigned char>(check[1]) == 0xBB &&
            static_cast<unsigned char>(check[2]) == 0xBF) {
            check = check.substr(3);
        }

        std::string trimmed = TrimA(check);
        if (trimmed.empty() || trimmed[0] == ';') {
            continue;
        }

        // Strip inline comment when testing section headers or key=value lines.
        size_t semi = trimmed.find(';');
        std::string active = (semi == std::string::npos) ? trimmed : TrimA(trimmed.substr(0, semi));
        if (active.empty()) {
            continue;
        }

        if (active.size() >= 2 && active.front() == '[' && active.back() == ']') {
            std::string secName = TrimA(active.substr(1, active.size() - 2));
            if (IEqualsA(secName, "loader")) {
                if (!inLoader && loaderHeaderIdx == npos) {
                    loaderHeaderIdx = i;
                    inLoader = true;
                }
            } else if (inLoader) {
                loaderEndIdx = i;
                inLoader = false;
            }
            continue;
        }

        if (inLoader) {
            size_t eq = active.find('=');
            if (eq != std::string::npos) {
                std::string key = TrimA(active.substr(0, eq));
                if (IEqualsA(key, "target")) {
                    lines[i].text = "target = " + targetUtf8;
                    foundTarget = true;
                } else if (IEqualsA(key, "loader")) {
                    lines[i].text = "loader = " + loaderUtf8;
                    foundLoader = true;
                }
            }
        }
    }

    if (loaderHeaderIdx != npos) {
        size_t endIdx = (loaderEndIdx != npos) ? loaderEndIdx : lines.size();
        size_t insertIdx = endIdx;
        while (insertIdx > loaderHeaderIdx + 1 && TrimA(lines[insertIdx - 1].text).empty()) {
            --insertIdx;
        }

        std::vector<IniLine> toInsert;
        if (!foundTarget) {
            toInsert.push_back({"target = " + targetUtf8, defaultEol});
        }
        if (!foundLoader) {
            toInsert.push_back({"loader = " + loaderUtf8, defaultEol});
        }
        if (!toInsert.empty()) {
            if (insertIdx > 0 && lines[insertIdx - 1].eol.empty()) {
                lines[insertIdx - 1].eol = defaultEol;
            }
            lines.insert(lines.begin() + static_cast<std::vector<IniLine>::difference_type>(insertIdx),
                         toInsert.begin(), toInsert.end());
        }
    } else {
        if (!lines.empty()) {
            if (lines.back().eol.empty()) {
                lines.back().eol = defaultEol;
            }
            if (!TrimA(lines.back().text).empty()) {
                lines.push_back({"", defaultEol});
            }
        }
        lines.push_back({"[Loader]", defaultEol});
        lines.push_back({"target = " + targetUtf8, defaultEol});
        lines.push_back({"loader = " + loaderUtf8, defaultEol});
    }

    out.clear();
    out.reserve(raw.size() + 128);
    for (const auto& l : lines) {
        out += l.text;
        out += l.eol;
    }
    return true;
}

std::wstring NormalizePathW(std::wstring p) {
    p = TrimW(p);
    for (wchar_t& ch : p) {
        if (ch == L'/') ch = L'\\';
    }
    while (p.size() > 3 && p.back() == L'\\') {
        p.pop_back();
    }
    return p;
}

void AddUniqueExe(std::vector<std::wstring>& results, const std::wstring& candidate) {
    std::wstring norm = NormalizePathW(candidate);
    if (norm.empty() || !PathExists(norm) || IsDir(norm)) {
        return;
    }
    for (const auto& existing : results) {
        if (IEquals(existing, norm)) {
            return;
        }
    }
    results.push_back(norm);
}

bool MatchesAnyExeName(const std::wstring& fileName, const std::vector<std::wstring>& exeNames) {
    for (const auto& ex : exeNames) {
        if (IEquals(fileName, ex)) {
            return true;
        }
    }
    return false;
}

void SearchDirForExes(const std::wstring& dir, const std::vector<std::wstring>& exeNames,
                      int depth, int maxDepth, ULONGLONG startTick,
                      std::vector<std::wstring>& results) {
    if ((GetTickCount64() - startTick) >= 2500) return;
    if (dir.empty() || !IsDir(dir)) return;

    for (const auto& ex : exeNames) {
        AddUniqueExe(results, JoinPath(dir, ex));
    }
    if (depth >= maxDepth) return;

    WIN32_FIND_DATAW fd = {};
    HANDLE hFind = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE) return;

    do {
        if ((GetTickCount64() - startTick) >= 2500) break;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
        std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;
        SearchDirForExes(JoinPath(dir, name), exeNames, depth + 1, maxDepth, startTick, results);
    } while (FindNextFileW(hFind, &fd));

    FindClose(hFind);
}

std::wstring RegReadString(HKEY hKey, const wchar_t* valueName) {
    DWORD type = 0;
    DWORD cb = 0;
    if (RegQueryValueExW(hKey, valueName, nullptr, &type, nullptr, &cb) != ERROR_SUCCESS || cb == 0) {
        return L"";
    }
    if (type != REG_SZ && type != REG_EXPAND_SZ) {
        return L"";
    }
    std::vector<wchar_t> buf(cb / sizeof(wchar_t) + 2, L'\0');
    DWORD cbRead = cb;
    if (RegQueryValueExW(hKey, valueName, nullptr, &type,
                         reinterpret_cast<LPBYTE>(buf.data()), &cbRead) != ERROR_SUCCESS) {
        return L"";
    }
    buf.back() = L'\0';
    std::wstring val(buf.data());
    if (type == REG_EXPAND_SZ && !val.empty()) {
        DWORD needed = ExpandEnvironmentStringsW(val.c_str(), nullptr, 0);
        if (needed > 0) {
            std::vector<wchar_t> expBuf(needed + 1, L'\0');
            if (ExpandEnvironmentStringsW(val.c_str(), expBuf.data(), needed + 1) > 0) {
                val = expBuf.data();
            }
        }
    }
    return TrimW(val);
}

std::wstring CleanUninstallPath(std::wstring s, bool stripCommaIndex) {
    s = TrimW(s);
    if (s.empty()) return L"";
    if (s.front() == L'"') {
        size_t endQ = s.find(L'"', 1);
        if (endQ != std::wstring::npos) {
            s = s.substr(1, endQ - 1);
        } else {
            s = s.substr(1);
        }
    } else if (stripCommaIndex) {
        size_t comma = s.rfind(L',');
        if (comma != std::wstring::npos) {
            std::wstring tail = TrimW(s.substr(comma + 1));
            bool numeric = !tail.empty();
            for (size_t i = 0; i < tail.size(); ++i) {
                if (i == 0 && tail[i] == L'-') {
                    if (tail.size() == 1) numeric = false;
                    continue;
                }
                if (!std::iswdigit(tail[i])) {
                    numeric = false;
                    break;
                }
            }
            if (numeric) {
                s = s.substr(0, comma);
            }
        }
    }
    return NormalizePathW(s);
}

void ScanUninstallHive(HKEY rootHive, REGSAM wowFlag, const std::vector<std::wstring>& exeNames,
                       ULONGLONG startTick, std::vector<std::wstring>& results) {
    if ((GetTickCount64() - startTick) >= 2500) return;

    HKEY hUninst = nullptr;
    const wchar_t* subPath = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall";
    if (RegOpenKeyExW(rootHive, subPath, 0, KEY_READ | wowFlag, &hUninst) != ERROR_SUCCESS) {
        return;
    }

    DWORD index = 0;
    wchar_t keyName[260] = {};
    while ((GetTickCount64() - startTick) < 2500) {
        DWORD keyLen = 260;
        LONG rc = RegEnumKeyExW(hUninst, index++, keyName, &keyLen, nullptr, nullptr, nullptr, nullptr);
        if (rc == ERROR_NO_MORE_ITEMS) break;
        if (rc != ERROR_SUCCESS) continue;

        HKEY hApp = nullptr;
        if (RegOpenKeyExW(hUninst, keyName, 0, KEY_READ | wowFlag, &hApp) != ERROR_SUCCESS) {
            continue;
        }

        std::wstring loc = CleanUninstallPath(RegReadString(hApp, L"InstallLocation"), false);
        if (!loc.empty() && IsDir(loc)) {
            SearchDirForExes(loc, exeNames, 0, 2, startTick, results);
        }

        std::wstring icon = CleanUninstallPath(RegReadString(hApp, L"DisplayIcon"), true);
        if (!icon.empty() && MatchesAnyExeName(FileNameOf(icon), exeNames)) {
            AddUniqueExe(results, icon);
        }

        RegCloseKey(hApp);
    }

    RegCloseKey(hUninst);
}

void AppendQuotedArg(std::wstring& cmd, const std::wstring& flag, const std::wstring& val) {
    if (!cmd.empty()) cmd += L' ';
    cmd += flag;
    cmd += L" \"";
    size_t backslashes = 0;
    for (wchar_t ch : val) {
        if (ch == L'\\') {
            ++backslashes;
            cmd += ch;
        } else if (ch == L'"') {
            cmd.append(backslashes, L'\\');
            cmd += L"\\\"";
            backslashes = 0;
        } else {
            backslashes = 0;
            cmd += ch;
        }
    }
    cmd.append(backslashes, L'\\');
    cmd += L'"';
}

void LaunchCompanionsIfAny(const GameDef& g) {
    if (!StateOf(g).companions.empty()) {
        std::wstring compErr;
        if (!StartCompanions(g, compErr)) {
            LOGW(L"StartCompanions(%ls) warning: %ls", g.id ? g.id : L"?", compErr.c_str());
        }
        WatchCompanions(g);
    }
}

template <typename ReportFn>
bool DownloadWithBar(const std::wstring& label, const std::wstring& url, ULONGLONG assetSize,
                     const std::wstring& destPath, int pctStart, int pctSpan,
                     const std::wstring& statusText, ReportFn& report, std::wstring& err) {
    // 0.0.6 Claude integration: HttpDownloadFile already reports to the Download bar (name, speed, time left, Cancel);
    // this wrapper only maps the progress into the installer's own percentage range.
    (void)label;
    bool ok = HttpDownloadFile(url, destPath, err, [&](ULONGLONG done, ULONGLONG total) {
        ULONGLONG denom = total > 0 ? total : assetSize;
        if (denom > 0) {
            int pct = pctStart + static_cast<int>((std::min<ULONGLONG>)(
                static_cast<ULONGLONG>(pctSpan), (done * static_cast<ULONGLONG>(pctSpan)) / denom));
            report(pct, statusText);
        }
    });
    if (!ok && err.empty()) err = T("err.network");
    return ok;
}

} // namespace

ImporterStatus GetImporterStatus(const GameDef& g) {
    ImporterStatus st;
    if (g.modType == ModType::Asset || g.inject == InjectMode::None) {
        return st;
    }
    std::wstring impDir = ImporterDir(g);
    std::wstring impName = g.importer ? g.importer : L"";
    std::wstring d3d11Path = JoinPath(impDir, L"d3d11.dll");

    st.d3dxIni = PathExists(JoinPath(impDir, L"d3dx.ini"));

    if (IEquals(impName, L"WWMI")) {
        std::wstring wwmiIni = JoinPath(JoinPath(JoinPath(impDir, L"Core"), L"WWMI"), L"WuWa-Model-Importer.ini");
        if (!ParseIniVersion(wwmiIni, L"$wwmi_version", st.version)) {
            st.version = ReadVersionTxt(impDir);
        }
        st.installed = !st.version.empty() || (st.d3dxIni && PathExists(d3d11Path));
    } else if (IEquals(impName, L"3DMIGOTO")) {
        st.installed = st.d3dxIni && PathExists(d3d11Path);
        st.version = ReadVersionTxt(impDir);
        if (st.installed && st.version.empty()) {
            st.version = L"3Dmigoto";
        }
    } else {
        std::wstring coreDir = JoinPath(JoinPath(impDir, L"Core"), impName);
        if (!ParseIniVersion(JoinPath(coreDir, L"main.ini"), L"$version", st.version)) {
            if (!ParseIniVersion(JoinPath(coreDir, impName + L".ini"), L"$version", st.version)) {
                st.version = ReadVersionTxt(impDir);
            }
        }
        st.installed = !st.version.empty() || (st.d3dxIni && PathExists(d3d11Path));
    }

    if (g.usesXxmiLibs) {
        std::wstring xxmiDir = JoinPath(PackagesDir(), L"XXMI");
        st.libsInstalled = PathExists(JoinPath(xxmiDir, L"3dmloader.dll")) &&
                           PathExists(JoinPath(xxmiDir, L"d3d11.dll"));
        st.libsVersion = ReadVersionTxt(xxmiDir);
    }

    return st;
}

bool InstallOrUpdateImporter(const GameDef& g,
                             std::function<void(int, const std::wstring&)> progress,
                             std::wstring& err) {
    err.clear();
    auto report = [&](int pct, const std::wstring& text) {
        if (progress) {
            progress(pct, text);
        }
    };
    if (g.modType == ModType::Asset || g.inject == InjectMode::None) {
        report(100, L"");
        return true;
    }

    std::wstring gid = g.id ? g.id : L"game";
    std::wstring impName = g.importer ? g.importer : L"";
    // 0.0.8 (Claude): release source from the Model Importer catalog (Yomi-Game-Mod-Model-Importer) or the manifest (Cfg().impSource)
    std::wstring srcOwner, srcRepo, srcMatch; bool usesLibs = g.usesXxmiLibs;
    ResolveImporterSource(g, srcOwner, srcRepo, srcMatch, usesLibs);
    std::wstring tempDir = TempDir();
    EnsureDir(tempDir);

    std::wstring xxmiZip = JoinPath(tempDir, L"xxmi_libs.zip");
    std::wstring impZip = JoinPath(tempDir, L"importer_" + gid + L".zip");
    std::wstring extractDir = JoinPath(tempDir, L"pkg_" + gid + L"_" + std::to_wstring(GetTickCount64()));

    auto cleanup = [&]() {
        DeleteDirRecursive(extractDir);
        DeleteFileW(impZip.c_str());
        if (usesLibs) {
            DeleteFileW(xxmiZip.c_str());
        }
    };

    // Step 1 (0..35%): XXMI libs if required
    if (usesLibs) {
        report(2, T("pkg.fetch_xxmi"));
        LOGI(L"Fetching latest XXMI-Libs-Package release...");
        ReleaseInfo xxmiRel;
        if (!GetLatestRelease(L"SpectrumQT", L"XXMI-Libs-Package", xxmiRel, err)) {
            if (err.empty()) err = T("err.network");
            LOGE(L"GetLatestRelease(XXMI-Libs-Package) failed: %ls", err.c_str());
            cleanup();
            return false;
        }

        const ReleaseAsset* xxmiAsset = FindMatchingAsset(xxmiRel, L"XXMI-PACKAGE");
        if (!xxmiAsset) {
            err = std::wstring(T("err.not_found")) + L" (XXMI-PACKAGE*.zip)";
            LOGE(L"%ls", err.c_str());
            cleanup();
            return false;
        }

        report(8, T("pkg.download_xxmi"));
        LOGI(L"Downloading XXMI libs: %ls", xxmiAsset->url.c_str());
        if (!DownloadWithBar(xxmiAsset->name.empty() ? L"XXMI-PACKAGE.zip" : xxmiAsset->name,
                             xxmiAsset->url, xxmiAsset->size, xxmiZip, 8, 17,
                             T("pkg.download_xxmi"), report, err)) {
            LOGE(L"HttpDownloadFile(XXMI libs) failed: %ls", err.c_str());
            cleanup();
            return false;
        }

        report(25, T("pkg.extract_xxmi"));
        std::wstring xxmiDir = JoinPath(PackagesDir(), L"XXMI");
        EnsureDir(xxmiDir);
        if (!ExtractZip(xxmiZip, xxmiDir, err, [&](int pct) {
                report(25 + (pct * 10) / 100, T("pkg.extract_xxmi"));
            })) {
            if (err.empty()) err = T("err.extract_failed");
            LOGE(L"ExtractZip(XXMI libs) failed: %ls", err.c_str());
            cleanup();
            return false;
        }

        WriteFileBytes(JoinPath(xxmiDir, L"yomi_version.txt"), WToUtf8(xxmiRel.tag));
        LOGI(L"Installed XXMI libs version %ls", xxmiRel.tag.c_str());
    }

    // Step 2 (35..75%): Fetch, download, extract game importer package
    report(35, T("pkg.fetch_importer"));
    std::wstring owner = srcOwner;
    std::wstring repo = srcRepo;
    LOGI(L"Fetching latest importer release from %ls/%ls...", owner.c_str(), repo.c_str());

    ReleaseInfo impRel;
    if (!GetLatestRelease(owner, repo, impRel, err)) {
        if (err.empty()) err = T("err.network");
        LOGE(L"GetLatestRelease(%ls/%ls) failed: %ls", owner.c_str(), repo.c_str(), err.c_str());
        cleanup();
        return false;
    }

    std::wstring matchStr = srcMatch;
    const ReleaseAsset* impAsset = FindMatchingAsset(impRel, matchStr);
    if (!impAsset) {
        err = std::wstring(T("err.not_found")) + L" (" + matchStr + L"*.zip)";
        LOGE(L"%ls", err.c_str());
        cleanup();
        return false;
    }

    report(42, T("pkg.download_importer"));
    LOGI(L"Downloading importer %ls (%ls): %ls",
         impAsset->name.c_str(), impRel.tag.c_str(), impAsset->url.c_str());
    if (!DownloadWithBar(impAsset->name.empty() ? (gid + L"_importer.zip") : impAsset->name,
                         impAsset->url, impAsset->size, impZip, 42, 18,
                         T("pkg.download_importer"), report, err)) {
        LOGE(L"HttpDownloadFile(importer) failed: %ls", err.c_str());
        cleanup();
        return false;
    }

    report(60, T("pkg.extract_importer"));
    EnsureDir(extractDir);
    if (!ExtractZip(impZip, extractDir, err, [&](int pct) {
            report(60 + (pct * 15) / 100, T("pkg.extract_importer"));
        })) {
        if (err.empty()) err = T("err.extract_failed");
        LOGE(L"ExtractZip(importer) failed: %ls", err.c_str());
        cleanup();
        return false;
    }

    std::wstring payloadRoot = LocatePayloadRoot(extractDir, impName);
    LOGI(L"Importer payload root resolved to: %ls", payloadRoot.c_str());

    // Step 3 (75..90%): Backup d3dx.ini and deploy preserving user Mods/ and ShaderFixes/
    report(75, T("pkg.deploy_files"));
    std::wstring impDir = ImporterDir(g);
    if (!EnsureDir(impDir)) {
        err = L"Failed to create importer directory: " + impDir;
        LOGE(L"%ls", err.c_str());
        cleanup();
        return false;
    }

    std::wstring d3dxPath = JoinPath(impDir, L"d3dx.ini");
    if (PathExists(d3dxPath)) {
        std::wstring backupPath = JoinPath(impDir, L"d3dx.ini.yomi-backup");
        if (!CopyFileReplace(d3dxPath, backupPath)) {
            LOGW(L"Could not backup existing d3dx.ini to %ls", backupPath.c_str());
        } else {
            LOGI(L"Backed up existing d3dx.ini to %ls", backupPath.c_str());
        }
    }

    if (!CopyDirPreservingUserDirs(payloadRoot, impDir, true, err)) {
        cleanup();
        return false;
    }

    if (!WriteFileBytes(JoinPath(impDir, L"yomi_version.txt"), WToUtf8(impRel.tag))) {
        LOGW(L"Failed to write yomi_version.txt in %ls", impDir.c_str());
    }
    report(88, T("pkg.deploy_files"));

    // Step 4 (90..100%): Deploy XXMI DLLs, update [Loader] in d3dx.ini, ensure Mods dir, cleanup
    report(90, T("pkg.deploy_files"));
    if (usesLibs) {
        std::wstring xxmiDir = JoinPath(PackagesDir(), L"XXMI");
        const wchar_t* dlls[] = {L"d3d11.dll", L"d3dcompiler_47.dll"};
        for (const wchar_t* dll : dlls) {
            std::wstring srcDll = JoinPath(xxmiDir, dll);
            std::wstring dstDll = JoinPath(impDir, dll);
            if (!CopyFileReplace(srcDll, dstDll)) {
                err = L"Failed to deploy " + std::wstring(dll) + L": " + FormatWin32Error(GetLastError());
                LOGE(L"%ls", err.c_str());
                cleanup();
                return false;
            }
        }
    }

    std::wstring procExe = g.processExe ? g.processExe : L"";
    if (!UpdateD3dxLoaderSection(d3dxPath, procExe, YOMI_LOADER_EXE, err)) {
        cleanup();
        return false;
    }
    ApplyImporterD3dxDefaults(g, d3dxPath);   // 0.0.8: catalog defaults, only for keys the user does not have

    EnsureDir(ModsDir(g));
    cleanup();

    LOGI(L"Importer %ls (%ls) installation completed.", impName.c_str(), impRel.tag.c_str());
    report(100, T("pkg.done"));
    return true;
}

bool UpdateD3dxLoaderSection(const std::wstring& d3dxIniPath, const std::wstring& target,
                             const std::wstring& loader, std::wstring& err) {
    err.clear();
    std::string raw;
    if (!ReadFileBytes(d3dxIniPath, raw)) {
        err = L"Failed to read d3dx.ini: " + d3dxIniPath;
        LOGE(L"%ls", err.c_str());
        return false;
    }

    std::string targetUtf8 = WToUtf8(target);
    std::string loaderUtf8 = WToUtf8(loader);
    std::string outBytes;

    // Preserve UTF-16LE BOM files if encountered, otherwise operate directly on raw UTF-8/ANSI bytes.
    if (raw.size() >= 2 &&
        static_cast<unsigned char>(raw[0]) == 0xFF &&
        static_cast<unsigned char>(raw[1]) == 0xFE) {
        std::wstring wText;
        size_t wcharCount = (raw.size() - 2) / 2;
        wText.resize(wcharCount);
        for (size_t i = 0; i < wcharCount; ++i) {
            unsigned char lo = static_cast<unsigned char>(raw[2 + i * 2]);
            unsigned char hi = static_cast<unsigned char>(raw[2 + i * 2 + 1]);
            wText[i] = static_cast<wchar_t>(lo | (hi << 8));
        }
        std::string utf8Modified;
        UpdateD3dxBytesUtf8(WToUtf8(wText), targetUtf8, loaderUtf8, utf8Modified);
        std::wstring wOut = Utf8ToW(utf8Modified);
        outBytes.reserve(2 + wOut.size() * 2);
        outBytes.push_back(static_cast<char>(0xFF));
        outBytes.push_back(static_cast<char>(0xFE));
        for (wchar_t wc : wOut) {
            outBytes.push_back(static_cast<char>(wc & 0xFF));
            outBytes.push_back(static_cast<char>((wc >> 8) & 0xFF));
        }
    } else {
        UpdateD3dxBytesUtf8(raw, targetUtf8, loaderUtf8, outBytes);
    }

    if (!WriteFileBytes(d3dxIniPath, outBytes)) {
        err = L"Failed to write d3dx.ini: " + d3dxIniPath;
        LOGE(L"%ls", err.c_str());
        return false;
    }

    LOGI(L"Updated [Loader] section in %ls (target=%ls, loader=%ls)",
         d3dxIniPath.c_str(), target.c_str(), loader.c_str());
    return true;
}

std::vector<std::wstring> AutoDetectGameExe(const GameDef& g) {
    std::vector<std::wstring> results;
    std::vector<std::wstring> exeNames = SplitBar(g.exeNames);
    std::vector<std::wstring> hints = SplitBar(g.folderHints);
    if (exeNames.empty()) {
        return results;
    }

    ULONGLONG startTick = GetTickCount64();

    // 0. Check installed game launchers (Steam / Epic / HoYoPlay / Kuro)
    for (const auto& candidate : DetectFromLaunchers(g)) {
        AddUniqueExe(results, candidate);
    }

    // 1. Scan Registry Uninstall keys (HKLM & HKCU, 64-bit & 32-bit views)
    const HKEY hives[] = {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER};
    const REGSAM views[] = {KEY_WOW64_64KEY, KEY_WOW64_32KEY};
    for (HKEY hive : hives) {
        for (REGSAM view : views) {
            if ((GetTickCount64() - startTick) >= 2500) break;
            ScanUninstallHive(hive, view, exeNames, startTick, results);
        }
    }

    // 2. Scan common folders across fixed drives
    if ((GetTickCount64() - startTick) < 2500 && !hints.empty()) {
        wchar_t drives[512] = {};
        DWORD len = GetLogicalDriveStringsW(static_cast<DWORD>(sizeof(drives) / sizeof(drives[0]) - 1), drives);
        const wchar_t* patterns[] = {
            L"\\Program Files\\",
            L"\\Program Files (x86)\\",
            L"\\Games\\",
            L"\\HoYoPlay\\games\\",
            L"\\Program Files\\HoYoPlay\\games\\",
            L"\\Program Files\\Epic Games\\",
            L"\\SteamLibrary\\steamapps\\common\\",
            L"\\Program Files (x86)\\Steam\\steamapps\\common\\",
            L"\\"
        };

        for (const wchar_t* p = drives; p < drives + len && *p; ) {
            std::wstring driveRoot(p);
            p += driveRoot.size() + 1;
            if ((GetTickCount64() - startTick) >= 2500) break;
            if (GetDriveTypeW(driveRoot.c_str()) != DRIVE_FIXED) continue;

            while (!driveRoot.empty() && driveRoot.back() == L'\\') {
                driveRoot.pop_back();
            }

            for (const auto& hint : hints) {
                if ((GetTickCount64() - startTick) >= 2500) break;
                for (const wchar_t* pat : patterns) {
                    if ((GetTickCount64() - startTick) >= 2500) break;
                    std::wstring candidate = driveRoot + pat + hint;
                    if (IsDir(candidate)) {
                        SearchDirForExes(candidate, exeNames, 0, 2, startTick, results);
                    }
                }
            }
        }
    }

    LOGI(L"AutoDetectGameExe(%ls): found %lu candidate(s) in %llu ms",
         g.id ? g.id : L"?",
         static_cast<unsigned long>(results.size()),
         static_cast<unsigned long long>(GetTickCount64() - startTick));
    return results;
}

bool LaunchGame(const GameDef& g, bool withMods, std::wstring& err) {
    err.clear();
    GameState& st = StateOf(g);
    std::wstring exePath = TrimW(st.exePath);

    if (exePath.empty() || !PathExists(exePath) || IsDir(exePath)) {
        err = T("err.game_exe_missing");
        LOGE(L"LaunchGame failed (%ls): game exe missing (%ls)", g.id ? g.id : L"?", exePath.c_str());
        return false;
    }

    if (SupportsGameFpsSetting(g) && st.fpsUnlock) {
        std::wstring fpsErr;
        if (!ApplyGameFpsSetting(g, st.fpsTarget, fpsErr)) {
            LOGW(L"ApplyGameFpsSetting(%ls) failed: %ls", g.id ? g.id : L"?", fpsErr.c_str());
        }
    }

    std::wstring launchExe = exePath;
    bool usedFps = false;
    if (g.fpsUnlock && st.fpsUnlock) {
        if (!PrepareFpsUnlocker(g, launchExe, err)) {
            // 0.0.7 (ROADMAP #28): FPS Unlocker unusable (no .NET for the SpectrumQT package, path the native exe cannot read...) ->
            // start the game normally; the UI shows err as a warning after a successful launch.
            LOGW(L"LaunchGame: FPS Unlocker skipped (%ls): %ls", g.id ? g.id : L"?", err.c_str());
            SetLastFpsWarning(err);
            err.clear();
            launchExe = exePath;
        } else {
            usedFps = true;
        }
    }

    if (g.inject == InjectMode::None || !withMods) {
        std::wstring workDir = ParentOf(launchExe);
        // SpectrumQT unlocker reads AdditionalCommandLine from its json; the native one forwards its own command line to the game.
        std::wstring launchArgs = (usedFps && !IsNativeFpsExe(launchExe)) ? std::wstring() : TrimW(EffectiveLaunchArgs(g));
        std::wstring cmdLine = L"\"" + launchExe + L"\"";
        if (!launchArgs.empty()) {
            cmdLine += L" " + launchArgs;
        }
        std::vector<wchar_t> cmdBuf(cmdLine.begin(), cmdLine.end());
        cmdBuf.push_back(L'\0');

        STARTUPINFOW si = {};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi = {};

        if (CreateProcessW(launchExe.c_str(), cmdBuf.data(), nullptr, nullptr, FALSE,
                           0, nullptr, workDir.empty() ? nullptr : workDir.c_str(), &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            LOGI(L"Launched game directly: %ls", launchExe.c_str());
            LaunchCompanionsIfAny(g);
            return true;
        }

        DWORD gle = GetLastError();
        if (gle == ERROR_ELEVATION_REQUIRED) {
            SHELLEXECUTEINFOW sei = {};
            sei.cbSize = sizeof(sei);
            sei.fMask = SEE_MASK_FLAG_NO_UI;
            sei.lpVerb = nullptr;
            sei.lpFile = launchExe.c_str();
            sei.lpParameters = launchArgs.empty() ? nullptr : launchArgs.c_str();
            sei.lpDirectory = workDir.empty() ? nullptr : workDir.c_str();
            sei.nShow = SW_SHOWNORMAL;

            if (ShellExecuteExW(&sei)) {
                LOGI(L"Launched game directly (ShellExecuteExW): %ls", launchExe.c_str());
                LaunchCompanionsIfAny(g);
                return true;
            }
            gle = GetLastError();
        }

        err = std::wstring(T("err.launch_failed")) + L": " + FormatWin32Error(gle);
        LOGE(L"LaunchGame (direct) failed for %ls: %ls", launchExe.c_str(), err.c_str());
        return false;
    }

    if (!GetImporterStatus(g).installed) {
        err = T("err.importer_missing");
        LOGE(L"LaunchGame (+mods) failed (%ls): importer not installed", g.id ? g.id : L"?");
        return false;
    }

    IntegrityReport rep = CheckImporterIntegrity(g);
    if (!rep.ok) {
        std::wstring missingList;
        for (size_t i = 0; i < rep.missing.size(); ++i) {
            if (i > 0) missingList += L", ";
            missingList += rep.missing[i];
        }
        err = std::wstring(T("game.integrity_missing")) + L" " + missingList;
        LOGE(L"LaunchGame (+mods) failed (%ls): importer integrity check failed (%ls)",
             g.id ? g.id : L"?", missingList.c_str());
        return false;
    }

    std::wstring loaderExe = JoinPath(ExeDir(), YOMI_LOADER_EXE);
    if (!PathExists(loaderExe) || IsDir(loaderExe)) {
        err = T("err.loader_missing");
        LOGE(L"LaunchGame (+mods) failed: missing %ls", loaderExe.c_str());
        return false;
    }

    const wchar_t* modeStr = L"hook";
    switch (g.inject) {
        case InjectMode::Hook:      modeStr = L"hook"; break;
        case InjectMode::Direct:    modeStr = L"direct"; break;
        case InjectMode::CbtLoader: modeStr = L"cbt"; break;
        case InjectMode::None:      break;
    }

    EnsureDir(LogsDir());
    std::wstring impDll = JoinPath(ImporterDir(g), L"d3d11.dll");
    std::wstring xxmiLoaderDll = JoinPath(JoinPath(PackagesDir(), L"XXMI"), L"3dmloader.dll");
    std::wstring logPath = JoinPath(LogsDir(), L"loader.log");
    std::wstring procExe = g.processExe ? g.processExe : L"";
    std::wstring loaderArgs = (usedFps && !IsNativeFpsExe(launchExe)) ? std::wstring() : TrimW(EffectiveLaunchArgs(g));

    std::wstring cmdArgs = L"--mode ";
    cmdArgs += modeStr;
    AppendQuotedArg(cmdArgs, L"--exe", launchExe);
    AppendQuotedArg(cmdArgs, L"--process", procExe);
    AppendQuotedArg(cmdArgs, L"--dll", impDll);
    AppendQuotedArg(cmdArgs, L"--loader", xxmiLoaderDll);
    AppendQuotedArg(cmdArgs, L"--args", loaderArgs);
    AppendQuotedArg(cmdArgs, L"--log", logPath);

    std::wstring loaderDir = ExeDir();
    SHELLEXECUTEINFOW sei = {};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
    sei.lpVerb = L"runas";
    sei.lpFile = loaderExe.c_str();
    sei.lpParameters = cmdArgs.c_str();
    sei.lpDirectory = loaderDir.empty() ? nullptr : loaderDir.c_str();
    sei.nShow = SW_HIDE;

    LOGI(L"Launching %ls (%ls) via %ls", launchExe.c_str(), modeStr, loaderExe.c_str());

    if (!ShellExecuteExW(&sei)) {
        DWORD gle = GetLastError();
        err = std::wstring(T("err.launch_failed")) + L": " + FormatWin32Error(gle);
        LOGE(L"ShellExecuteExW(runas) failed for YomiLoader64.exe: %ls", err.c_str());
        return false;
    }

    if (!sei.hProcess) {
        err = T("err.launch_failed");
        LOGE(L"ShellExecuteExW(runas) returned null process handle");
        return false;
    }

    DWORD waitRes = WaitForSingleObject(sei.hProcess, 120000);
    DWORD exitCode = 1;
    if (waitRes == WAIT_OBJECT_0) {
        if (!GetExitCodeProcess(sei.hProcess, &exitCode)) {
            exitCode = 1;
        }
    }
    CloseHandle(sei.hProcess);

    if (waitRes != WAIT_OBJECT_0 || exitCode != 0) {
        std::wstring loaderLog;
        ReadTextFile(logPath, loaderLog);
        loaderLog = TrimW(loaderLog);

        if (waitRes == WAIT_TIMEOUT) {
            err = std::wstring(T("err.launch_failed")) + L" (timeout)";
        } else {
            err = std::wstring(T("err.launch_failed")) + L" (code " + std::to_wstring(exitCode) + L")";
        }

        if (!loaderLog.empty()) {
            LOGE(L"YomiLoader64 failed (%ls):\n%ls", err.c_str(), loaderLog.c_str());
            size_t lastNl = loaderLog.rfind(L'\n');
            std::wstring lastLine = TrimW(lastNl == std::wstring::npos ? loaderLog : loaderLog.substr(lastNl + 1));
            if (!lastLine.empty()) {
                err += L" - " + lastLine;
            }
        } else {
            LOGE(L"YomiLoader64 failed (%ls), loader.log empty or missing", err.c_str());
        }
        return false;
    }

    LOGI(L"Game launched with mods successfully (%ls)", exePath.c_str());
    LaunchCompanionsIfAny(g);
    return true;
}

} // namespace yomi
