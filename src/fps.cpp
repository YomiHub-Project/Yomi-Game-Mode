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

bool PrepareFpsUnlocker(const GameDef& g, std::wstring& unlockerExe, std::wstring& err) {
    if (!g.fpsUnlock) { err = L"FPS Unlocker is not available for this game"; return false; }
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

} // namespace yomi
