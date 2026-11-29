// fps.cpp - Genshin Impact FPS Unlocker integration (owner: Claude). 0.0.2
// Same model as XXMI Launcher (GenshinFpsUnlockerPackage): download SpectrumQT/GI-FPS-Unlocker-Package
// (asset GENSHIN-FPS-UNLOCK-PACKAGE-v*.zip, which wraps 34736384/genshin-fps-unlock) into PackagesDir()\GI-FPS-Unlocker,
// write fps_config.json and start unlockfps_nc.exe instead of the game. Yomi itself never touches game memory.
#include "core.h"
#include "json.h"
#include <tlhelp32.h>
#include <cstdio>

namespace yomi {

static std::wstring FpsDir() { return JoinPath(PackagesDir(), L"GI-FPS-Unlocker"); }
static std::wstring FpsExe() { return JoinPath(FpsDir(), L"unlockfps_nc.exe"); }

FpsUnlockerStatus GetFpsUnlockerStatus() {
    FpsUnlockerStatus s;
    s.installed = PathExists(FpsExe());
    if (s.installed) {
        std::string text; JVal root;
        if (ReadFileBytes(JoinPath(FpsDir(), L"Manifest.json"), text) && ParseJson(text, root) && root.type == JVal::Obj)
            s.version = root.wstr("version");
        if (s.version.empty()) s.version = L"?";
    }
    return s;
}

bool InstallFpsUnlocker(std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    if (progress) progress(5, L"GitHub: SpectrumQT/GI-FPS-Unlocker-Package");
    ReleaseInfo rel;
    if (!GetLatestRelease(L"SpectrumQT", L"GI-FPS-Unlocker-Package", rel, err)) { LOGE(L"FPS Unlocker: %ls", err.c_str()); return false; }
    const ReleaseAsset* asset = nullptr;
    for (auto& a : rel.assets)
        if (a.name.find(L"FPS-UNLOCK") != std::wstring::npos && IEquals(a.name.substr(a.name.size() >= 4 ? a.name.size() - 4 : 0), L".zip")) asset = &a;
    if (!asset) { err = L"GI-FPS-Unlocker-Package " + rel.tag + L": no GENSHIN-FPS-UNLOCK-PACKAGE zip"; LOGE(L"%ls", err.c_str()); return false; }
    EnsureDir(TempDir());
    std::wstring zip = JoinPath(TempDir(), asset->name);
    bool ok = HttpDownloadFile(asset->url, zip, err, [&](ULONGLONG done, ULONGLONG total) {
        if (progress && total) progress(10 + (int)(done * 70 / total), asset->name);
    });
    if (!ok) { LOGE(L"FPS Unlocker download: %ls", err.c_str()); return false; }
    // keep the user's fps_config.json across updates
    std::string keepCfg; bool hadCfg = ReadFileBytes(JoinPath(FpsDir(), L"fps_config.json"), keepCfg);
    std::wstring stage = JoinPath(TempDir(), L"fps-unlock-stage");
    DeleteDirRecursive(stage);
    if (progress) progress(85, L"unzip");
    if (!ExtractZip(zip, stage, err)) { DeleteFileW(zip.c_str()); LOGE(L"FPS Unlocker extract: %ls", err.c_str()); return false; }
    DeleteFileW(zip.c_str());
    // the zip may contain a top-level folder: find unlockfps_nc.exe
    std::wstring root = stage;
    if (!PathExists(JoinPath(root, L"unlockfps_nc.exe"))) {
        WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(JoinPath(stage, L"*").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && wcscmp(fd.cFileName, L".") && wcscmp(fd.cFileName, L"..") &&
                    PathExists(JoinPath(JoinPath(stage, fd.cFileName), L"unlockfps_nc.exe"))) root = JoinPath(stage, fd.cFileName);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
    }
    if (!PathExists(JoinPath(root, L"unlockfps_nc.exe"))) { err = L"unlockfps_nc.exe not found in package"; DeleteDirRecursive(stage); LOGE(L"%ls", err.c_str()); return false; }
    DeleteDirRecursive(FpsDir());
    EnsureDir(PackagesDir());
    if (!MoveFileExW(root.c_str(), FpsDir().c_str(), MOVEFILE_COPY_ALLOWED) && !CopyDirRecursive(root, FpsDir())) {
        err = L"Cannot install to " + FpsDir(); DeleteDirRecursive(stage); LOGE(L"%ls", err.c_str()); return false;
    }
    DeleteDirRecursive(stage);
    if (hadCfg) WriteFileBytes(JoinPath(FpsDir(), L"fps_config.json"), keepCfg);
    if (progress) progress(100, rel.tag);
    LOGI(L"FPS Unlocker %ls installed to %ls", rel.tag.c_str(), FpsDir().c_str());
    return true;
}

// ---------------------------------------------------------------- tiny JSON writer (keeps unknown keys of fps_config.json)
static void Esc(std::string& o, const std::string& s) {
    o += '"';
    for (unsigned char c : s) {
        switch (c) {
        case '"': o += "\\\""; break; case '\\': o += "\\\\"; break;
        case '\n': o += "\\n"; break; case '\r': o += "\\r"; break; case '\t': o += "\\t"; break;
        default:
            if (c < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
            else o += (char)c;
        }
    }
    o += '"';
}
static void Dump(std::string& o, const JVal& v, int ind) {
    std::string pad((size_t)ind * 4, ' '), pad2((size_t)(ind + 1) * 4, ' ');
    switch (v.type) {
    case JVal::Null: o += "null"; break;
    case JVal::Bool: o += v.b ? "true" : "false"; break;
    case JVal::Num: {
        char b[64];
        if (v.num == (double)(long long)v.num) snprintf(b, sizeof(b), "%lld", (long long)v.num);
        else snprintf(b, sizeof(b), "%.17g", v.num);
        o += b; break;
    }
    case JVal::Str: Esc(o, v.str); break;
    case JVal::Arr:
        o += "[";
        for (size_t i = 0; i < v.arr.size(); ++i) { o += i ? ",\n" : "\n"; o += pad2; Dump(o, v.arr[i], ind + 1); }
        if (!v.arr.empty()) { o += "\n"; o += pad; }
        o += "]"; break;
    case JVal::Obj:
        o += "{";
        for (size_t i = 0; i < v.obj.size(); ++i) {
            o += i ? ",\n" : "\n"; o += pad2; Esc(o, v.obj[i].first); o += ": "; Dump(o, v.obj[i].second, ind + 1);
        }
        if (!v.obj.empty()) { o += "\n"; o += pad; }
        o += "}"; break;
    }
}
static JVal& Field(JVal& obj, const char* k) {
    for (auto& kv : obj.obj) if (kv.first == k) return kv.second;
    obj.obj.emplace_back(k, JVal());
    return obj.obj.back().second;
}

static bool ProcessRunning(const wchar_t* exe) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe{}; pe.dwSize = sizeof(pe);
    bool found = false;
    for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe))
        if (_wcsicmp(pe.szExeFile, exe) == 0) { found = true; break; }
    CloseHandle(snap);
    return found;
}

// ---------------------------------------------------------------- 0.0.7 native unlocker (xiaonian233/genshin-fps-unlock, MIT)
// ExeDir()\tools\FpsUnlock\unlockfps.exe is built from third_party/genshin-fps-unlock and shipped with every package (sheet: "toàn bộ
// FPS Unlocker phải tải sẵn và tích hợp sẵn"). It needs no .NET runtime. It reads fps_config.ini from its working directory
// ([Setting] Path / FPS / hide), starts the game itself (passing its own command line on) and patches only the frame-rate value.
static std::wstring NativeFpsSrc() { return JoinPath(JoinPath(JoinPath(ExeDir(), L"tools"), L"FpsUnlock"), L"unlockfps.exe"); }
static std::wstring NativeFpsDir() { return JoinPath(PackagesDir(), L"GI-FPS-Native"); }
bool NativeFpsUnlockerAvailable() { return PathExists(NativeFpsSrc()); }

bool NetDesktopRuntimeInstalled() {
    // Microsoft.WindowsDesktop.App shared framework (what unlockfps_nc.exe of the SpectrumQT package needs).
    const wchar_t* archs[] = { L"x64", L"x86", L"arm64" };
    for (const wchar_t* a : archs) {
        std::wstring key = std::wstring(L"SOFTWARE\\dotnet\\Setup\\InstalledVersions\\") + a + L"\\sharedfx\\Microsoft.WindowsDesktop.App";
        HKEY h;
        for (REGSAM view : { (REGSAM)KEY_WOW64_64KEY, (REGSAM)KEY_WOW64_32KEY }) {
            if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, key.c_str(), 0, KEY_READ | view, &h) == ERROR_SUCCESS) {
                DWORD n = 0; RegQueryInfoKeyW(h, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, &n, nullptr, nullptr, nullptr, nullptr);
                RegCloseKey(h);
                if (n > 0) return true;
            }
        }
    }
    // Fallback: dotnet\shared\Microsoft.WindowsDesktop.App folder exists and is not empty
    wchar_t pf[MAX_PATH];
    if (GetEnvironmentVariableW(L"ProgramFiles", pf, MAX_PATH)) {
        std::wstring dir = std::wstring(pf) + L"\\dotnet\\shared\\Microsoft.WindowsDesktop.App";
        if (IsDir(dir)) {
            WIN32_FIND_DATAW fd; HANDLE f = FindFirstFileW((dir + L"\\*").c_str(), &fd);
            if (f != INVALID_HANDLE_VALUE) {
                bool any = false;
                do { if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && fd.cFileName[0] != L'.') any = true; } while (!any && FindNextFileW(f, &fd));
                FindClose(f);
                if (any) return true;
            }
        }
    }
    return false;
}

// unlockfps.exe reads the game path with the ANSI API: refuse paths the ANSI code page cannot represent.
static bool ToAnsiExact(const std::wstring& w, std::string& out) {
    BOOL lost = FALSE;
    int n = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, w.c_str(), (int)w.size(), nullptr, 0, nullptr, &lost);
    if (n <= 0 || lost) return false;
    out.resize(n);
    WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, w.c_str(), (int)w.size(), &out[0], n, nullptr, &lost);
    return !lost;
}

static bool PrepareNativeFps(const GameDef& g, std::wstring& unlockerExe, std::wstring& err) {
    GameState& st = StateOf(g);
    std::string gameA;
    if (!ToAnsiExact(st.exePath, gameA)) {
        err = TT("fps.native_path", L"Đường dẫn game có ký tự mà FPS Unlocker native không đọc được. Hãy dùng gói SpectrumQT (Cài đặt → FPS Unlocker) hoặc chuyển game sang thư mục tên không dấu.",
                 L"The game path has characters the native FPS Unlocker cannot read. Use the SpectrumQT package (Settings > FPS Unlocker) or move the game to a plain-ASCII folder.");
        LOGW(L"%ls (%ls)", err.c_str(), st.exePath.c_str());
        return false;
    }
    if (ProcessRunning(L"unlockfps.exe")) {
        err = TT("fps.running", L"FPS Unlocker đang chạy. Hãy đóng nó (và game) rồi thử lại.", L"FPS Unlocker is already running. Close it (and the game) and try again.");
        LOGW(L"%ls", err.c_str());
        return false;
    }
    std::wstring dir = NativeFpsDir();
    EnsureDir(dir);
    std::wstring dst = JoinPath(dir, L"unlockfps.exe");
    // copy (or refresh) the bundled exe: the package folder is writable, the install folder may not be (fps_config.ini lives next to it)
    WIN32_FILE_ATTRIBUTE_DATA a{}, b{};
    bool fresh = GetFileAttributesExW(dst.c_str(), GetFileExInfoStandard, &b) && GetFileAttributesExW(NativeFpsSrc().c_str(), GetFileExInfoStandard, &a) &&
                 a.nFileSizeLow == b.nFileSizeLow && CompareFileTime(&a.ftLastWriteTime, &b.ftLastWriteTime) == 0;
    if (!fresh && !CopyFileW(NativeFpsSrc().c_str(), dst.c_str(), FALSE)) {
        err = L"Cannot copy unlockfps.exe (error " + std::to_wstring(GetLastError()) + L")";
        LOGE(L"%ls", err.c_str());
        return false;
    }
    int fps = st.fpsTarget < 30 ? 30 : st.fpsTarget > 360 ? 360 : st.fpsTarget;
    std::string ini = "[Setting]\nPath=" + gameA + "\nFPS=" + std::to_string(fps) + "\nhide=1\n";
    std::wstring cfg = JoinPath(dir, L"fps_config.ini");
    SetFileAttributesW(cfg.c_str(), FILE_ATTRIBUTE_NORMAL);   // the tool writes it hidden; hidden files refuse CREATE_ALWAYS with NORMAL attrs
    if (!WriteFileBytes(cfg, ini)) { err = L"Cannot write " + cfg; LOGE(L"%ls", err.c_str()); return false; }
    unlockerExe = dst;
    LOGI(L"FPS Unlocker (native, xiaonian233) configured: target %d FPS, game %ls", fps, st.exePath.c_str());
    return true;
}

static CRITICAL_SECTION* FpsWarnCs() { static CRITICAL_SECTION cs; static bool init = (InitializeCriticalSection(&cs), true); (void)init; return &cs; }
static std::wstring g_fpsWarn;
void SetLastFpsWarning(const std::wstring& w) { EnterCriticalSection(FpsWarnCs()); g_fpsWarn = w; LeaveCriticalSection(FpsWarnCs()); }
std::wstring TakeLastFpsWarning() { EnterCriticalSection(FpsWarnCs()); std::wstring w; w.swap(g_fpsWarn); LeaveCriticalSection(FpsWarnCs()); return w; }

bool IsNativeFpsExe(const std::wstring& exe) { return IEquals(FileNameOf(exe).c_str(), L"unlockfps.exe"); }

bool PrepareFpsUnlocker(const GameDef& g, std::wstring& unlockerExe, std::wstring& err) {
    if (!g.fpsUnlock) { err = L"FPS Unlocker is not available for this game"; return false; }
    {
        GameState& st0 = StateOf(g);
        if (st0.exePath.empty() || !PathExists(st0.exePath)) { err = L"Game exe not set"; LOGE(L"FPS Unlocker: %ls", err.c_str()); return false; }
        if (st0.fpsNative && NativeFpsUnlockerAvailable()) return PrepareNativeFps(g, unlockerExe, err);
        if (st0.fpsNative) LOGW(L"FPS Unlocker: bundled tools\\FpsUnlock\\unlockfps.exe missing -> SpectrumQT package");
        // ROADMAP #28: the SpectrumQT package (unlockfps_nc.exe) needs the .NET Desktop Runtime. Missing -> caller starts the game normally.
        if (PathExists(FpsExe()) && !NetDesktopRuntimeInstalled()) {
            err = TT("fps.no_dotnet", L"Gói FPS Unlocker SpectrumQT cần .NET Desktop Runtime nhưng máy chưa cài. Game sẽ chạy bình thường (không mở khoá FPS). Chọn \"Bản native\" trong Cài đặt → FPS Unlocker để không cần .NET.",
                     L"The SpectrumQT FPS Unlocker package needs the .NET Desktop Runtime, which is not installed. The game starts normally (FPS not unlocked). Choose \"Native\" in Settings > FPS Unlocker to avoid .NET.");
            LOGW(L"%ls", err.c_str());
            return false;
        }
    }
    if (!PathExists(FpsExe())) {
        err = TT("fps.not_installed", L"Chưa cài FPS Unlocker. Bấm \"Cài FPS Unlocker\" trên trang game trước.",
                 L"FPS Unlocker is not installed. Click \"Install FPS Unlocker\" on the game page first.");
        LOGE(L"%ls", err.c_str());
        return false;
    }
    GameState& st = StateOf(g);
    if (st.exePath.empty() || !PathExists(st.exePath)) { err = L"Game exe not set"; LOGE(L"FPS Unlocker: %ls", err.c_str()); return false; }
    if (ProcessRunning(L"unlockfps_nc.exe")) {
        err = TT("fps.running", L"FPS Unlocker đang chạy. Hãy đóng nó (và game) rồi thử lại.", L"FPS Unlocker is already running. Close it (and the game) and try again.");
        LOGW(L"%ls", err.c_str());
        return false;
    }
    std::wstring cfgPath = JoinPath(FpsDir(), L"fps_config.json");
    std::string text; JVal cfg;
    if (!(ReadFileBytes(cfgPath, text) && ParseJson(text, cfg) && cfg.type == JVal::Obj)) {
        cfg = JVal(); text.clear();
        if (ReadFileBytes(JoinPath(FpsDir(), L"fps_config_template.json"), text)) ParseJson(text, cfg);
        if (cfg.type != JVal::Obj) { cfg = JVal(); cfg.type = JVal::Obj; }
    }
    int fps = st.fpsTarget < 30 ? 30 : st.fpsTarget > 360 ? 360 : st.fpsTarget;
    JVal& gp = Field(cfg, "GamePath");              gp.type = JVal::Str; gp.str = WToUtf8(st.exePath);
    JVal& ft = Field(cfg, "FPSTarget");             ft.type = JVal::Num; ft.num = fps;
    JVal& ac = Field(cfg, "AdditionalCommandLine"); ac.type = JVal::Str; ac.str = WToUtf8(st.launchArgs);
    std::string out; Dump(out, cfg, 0); out += "\n";
    if (!WriteFileBytes(cfgPath, out)) { err = L"Cannot write " + cfgPath; LOGE(L"%ls", err.c_str()); return false; }
    unlockerExe = FpsExe();
    LOGI(L"FPS Unlocker configured: target %d FPS, game %ls", fps, st.exePath.c_str());
    return true;
}

// ---------------------------------------------------------------- 0.0.4 settings-level FPS (from TwintailTeam/KeqingUnlock, GPL-3.0)
// Honkai: Star Rail and Honkai Impact 3rd keep their graphics settings as JSON inside a REG_BINARY value under HKCU
// ("GraphicsSettings_Model_h<hash>" / "PersonalGraphicsSettingV2_h<hash>"). KeqingUnlock changes only the frame-rate fields of
// that JSON - the game itself then runs at that cap. No game memory is touched. We edit the number in place (everything else
// byte-identical, trailing NUL kept) and keep a one-time backup of the original value in DataDir()\Backups.
struct RegFpsDef { const wchar_t* id; const wchar_t* key; const wchar_t* valuePrefix; const char* fields[2]; int maxFps; };
static const RegFpsDef kRegFps[] = {
    { L"hsr", L"Software\\Cognosphere\\Star Rail",    L"GraphicsSettings_Model",    { "FPS", nullptr },                                          120 },
    { L"hi3", L"Software\\miHoYo\\Honkai Impact 3rd", L"PersonalGraphicsSettingV2", { "TargetFrameRateForInLevel", "TargetFrameRateForOthers" }, 120 },
};
static const RegFpsDef* RegFpsOf(const GameDef& g) {
    for (auto& d : kRegFps) if (g.id && IEquals(g.id, d.id)) return &d;
    return nullptr;
}
bool SupportsGameFpsSetting(const GameDef& g) { return RegFpsOf(g) != nullptr; }
std::vector<int> GameFpsOptions(const GameDef& g) {
    const RegFpsDef* d = RegFpsOf(g);
    if (!d) return {};
    return IEquals(g.id, L"hsr") ? std::vector<int>{ 30, 60, 120 } : std::vector<int>{ 30, 60, 90, 120 };
}

// Finds the value whose name starts with prefix (the "_h<hash>" suffix differs per install). Returns raw bytes.
static bool ReadRegFps(const RegFpsDef& d, std::wstring& valueName, std::string& raw, DWORD& type, std::wstring& err) {
    HKEY h;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, d.key, 0, KEY_READ, &h) != ERROR_SUCCESS) {
        err = TT("fpsreg.no_key", L"Chưa có cài đặt đồ hoạ của game. Hãy mở game 1 lần và chọn chất lượng đồ hoạ Tuỳ chỉnh.",
                 L"No graphics settings found. Start the game once and choose the Custom graphics preset.");
        return false;
    }
    bool found = false;
    wchar_t name[256];
    for (DWORD i = 0; ; ++i) {
        DWORD nlen = 256, dlen = 0, t = 0;
        LONG r = RegEnumValueW(h, i, name, &nlen, nullptr, &t, nullptr, &dlen);
        if (r == ERROR_NO_MORE_ITEMS) break;
        if (r != ERROR_SUCCESS && r != ERROR_MORE_DATA) continue;
        if (!IStartsWith(name, d.valuePrefix) || dlen == 0 || dlen > 1024 * 1024) continue;
        raw.resize(dlen); nlen = 256;
        if (RegQueryValueExW(h, name, nullptr, &t, (BYTE*)&raw[0], &dlen) == ERROR_SUCCESS) {
            raw.resize(dlen); valueName = name; type = t; found = true;
        }
        break;
    }
    RegCloseKey(h);
    if (!found) err = TT("fpsreg.no_value", L"Không tìm thấy mục cài đặt FPS. Hãy chọn đồ hoạ Tuỳ chỉnh trong game rồi thử lại.",
                         L"FPS setting not found. Choose the Custom graphics preset in the game and try again.");
    return found;
}
// position of the number after "field": in the JSON text, or npos
static size_t FindJsonNumber(const std::string& s, const char* field, size_t& len) {
    std::string pat = std::string("\"") + field + "\"";
    size_t p = s.find(pat);
    if (p == std::string::npos) return std::string::npos;
    p += pat.size();
    while (p < s.size() && (s[p] == ' ' || s[p] == '\t')) ++p;
    if (p >= s.size() || s[p] != ':') return std::string::npos;
    ++p;
    while (p < s.size() && (s[p] == ' ' || s[p] == '\t')) ++p;
    size_t q = p;
    while (q < s.size() && ((s[q] >= '0' && s[q] <= '9') || s[q] == '-' || s[q] == '.')) ++q;
    if (q == p) return std::string::npos;
    len = q - p;
    return p;
}

bool ReadGameFpsSetting(const GameDef& g, int& fps, std::wstring& err) {
    const RegFpsDef* d = RegFpsOf(g);
    if (!d) { err = L"unsupported"; return false; }
    std::wstring vn; std::string raw; DWORD type = 0;
    if (!ReadRegFps(*d, vn, raw, type, err)) return false;
    size_t len = 0, p = FindJsonNumber(raw, d->fields[0], len);
    if (p == std::string::npos) { err = TT("fpsreg.no_field", L"Cài đặt đồ hoạ không có trường FPS.", L"The graphics settings have no FPS field."); return false; }
    fps = atoi(raw.substr(p, len).c_str());
    return true;
}

bool ApplyGameFpsSetting(const GameDef& g, int fps, std::wstring& err) {
    const RegFpsDef* d = RegFpsOf(g);
    if (!d) { err = L"unsupported"; return false; }
    if (fps < 30) fps = 30;
    if (fps > d->maxFps) fps = d->maxFps;
    std::wstring vn; std::string raw; DWORD type = 0;
    if (!ReadRegFps(*d, vn, raw, type, err)) return false;
    // one-time backup of the untouched value (restore by importing it back with regedit if ever needed)
    std::wstring bdir = JoinPath(DataDir(), L"Backups");
    std::wstring bak = JoinPath(bdir, std::wstring(L"fps_") + d->id + L"_" + vn + L".bin");
    if (!PathExists(bak)) { EnsureDir(bdir); WriteFileBytes(bak, raw); }
    std::string out = raw;
    int changed = 0;
    for (const char* f : d->fields) {
        if (!f) continue;
        size_t len = 0, p = FindJsonNumber(out, f, len);
        if (p == std::string::npos) continue;
        out.replace(p, len, std::to_string(fps));
        ++changed;
    }
    if (!changed) { err = TT("fpsreg.no_field", L"Cài đặt đồ hoạ không có trường FPS.", L"The graphics settings have no FPS field."); return false; }
    HKEY h;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, d->key, 0, KEY_SET_VALUE, &h) != ERROR_SUCCESS) {
        err = TT("fpsreg.write_failed", L"Không ghi được cài đặt FPS vào Registry.", L"Could not write the FPS setting to the registry.");
        return false;
    }
    LONG r = RegSetValueExW(h, vn.c_str(), 0, type, (const BYTE*)out.data(), (DWORD)out.size());
    RegCloseKey(h);
    if (r != ERROR_SUCCESS) {
        err = TT("fpsreg.write_failed", L"Không ghi được cài đặt FPS vào Registry.", L"Could not write the FPS setting to the registry.");
        LOGE(L"ApplyGameFpsSetting(%ls): RegSetValueEx %ls failed %ld", g.id, vn.c_str(), r);
        return false;
    }
    LOGI(L"Game FPS setting of %ls set to %d (%ls, %d field(s)); backup %ls", g.id, fps, vn.c_str(), changed, bak.c_str());
    return true;
}

// ---------------------------------------------------------------- 0.0.4 mod creator tools (for MIMITools / MIMIBlender users)
// 3Dmigoto's own [Hunting] switch in d3dx.ini: 0 = off (normal play), 1 = on (overlay, F8 frame analysis dump used by
// MMT/MIMIBlender to extract models), 2 = on but hidden until toggled. Only that one line is changed.
static std::wstring D3dxOf(const GameDef& g) { return JoinPath(ImporterDir(g), L"d3dx.ini"); }
int GetHuntingMode(const GameDef& g) {
    std::wstring text;
    if (!ReadTextFile(D3dxOf(g), text)) return -1;
    bool inHunting = false;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t e = text.find(L'\n', pos); if (e == std::wstring::npos) e = text.size();
        std::wstring line = text.substr(pos, e - pos);
        while (!line.empty() && (line.back() == L'\r' || line.back() == L' ')) line.pop_back();
        size_t a = line.find_first_not_of(L" \t");
        if (a != std::wstring::npos) {
            line = line.substr(a);
            if (line[0] == L'[') inHunting = IStartsWith(line, L"[Hunting]");
            else if (inHunting && IStartsWith(line, L"hunting")) {
                size_t eq = line.find(L'=');
                if (eq != std::wstring::npos) return _wtoi(line.c_str() + eq + 1);
            }
        }
        pos = e + 1;
    }
    return -1;
}
bool SetHuntingMode(const GameDef& g, int mode, std::wstring& err) {
    std::string raw;
    if (g.modType == ModType::Asset || !ReadFileBytes(D3dxOf(g), raw)) {
        err = TT("hunting.no_ini", L"Chưa có d3dx.ini — hãy cài Model Importer trước.", L"d3dx.ini not found - install the Model Importer first.");
        return false;
    }
    if (mode < 0 || mode > 2) mode = 0;
    // byte-level edit of the first "hunting = N" line inside [Hunting]; keeps BOM / CRLF / comments
    size_t sec = raw.find("[Hunting]");
    if (sec == std::string::npos) { err = TT("hunting.no_section", L"d3dx.ini không có mục [Hunting].", L"d3dx.ini has no [Hunting] section."); return false; }
    size_t pos = raw.find('\n', sec);
    while (pos != std::string::npos && pos + 1 < raw.size()) {
        size_t ls = pos + 1, le = raw.find('\n', ls); if (le == std::string::npos) le = raw.size();
        size_t a = raw.find_first_not_of(" \t", ls);
        if (a < le && raw[a] == '[') break;                         // next section
        if (a < le && raw.compare(a, 7, "hunting") == 0 && (a + 7 >= le || raw[a + 7] == ' ' || raw[a + 7] == '=' || raw[a + 7] == '\t')) {
            size_t eq = raw.find('=', a);
            if (eq < le) {
                size_t v = raw.find_first_not_of(" \t", eq + 1), ve = v;
                while (ve < le && raw[ve] >= '0' && raw[ve] <= '9') ++ve;
                if (v < le && ve > v) {
                    std::wstring bakPath = D3dxOf(g) + L".yomi.bak";
                    if (!PathExists(bakPath)) CopyFileReplace(D3dxOf(g), bakPath);
                    raw.replace(v, ve - v, std::to_string(mode));
                    if (!WriteFileBytes(D3dxOf(g), raw)) { err = TT("hunting.write_failed", L"Không ghi được d3dx.ini.", L"Could not write d3dx.ini."); return false; }
                    LOGI(L"Hunting mode of %ls set to %d", g.id, mode);
                    return true;
                }
            }
        }
        pos = le;
    }
    err = TT("hunting.no_line", L"Không tìm thấy dòng hunting = trong [Hunting].", L"No \"hunting =\" line in [Hunting].");
    return false;
}
std::wstring FrameAnalysisDir(const GameDef& g) {   // newest FrameAnalysis-* folder written by F8, or ImporterDir(g)
    std::wstring best = ImporterDir(g); FILETIME bestT{};
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(JoinPath(ImporterDir(g), L"FrameAnalysis-*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return best;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && CompareFileTime(&fd.ftLastWriteTime, &bestT) > 0) {
            bestT = fd.ftLastWriteTime; best = JoinPath(ImporterDir(g), fd.cFileName);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return best;
}

} // namespace yomi
