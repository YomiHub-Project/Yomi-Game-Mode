// config.cpp - settings persistence + data paths (owner: Claude).
// Config is a small UTF-8 "key=value" file (no JSON dependency): DataDir()\config.ini
#include "core.h"
#include <shlobj.h>

namespace yomi {

static AppConfig g_cfg;
AppConfig& Cfg() { return g_cfg; }

std::wstring ExeDir() {
    static std::wstring dir;
    if (dir.empty()) {
        wchar_t buf[MAX_PATH * 4];
        DWORD n = GetModuleFileNameW(nullptr, buf, (DWORD)(sizeof(buf) / sizeof(buf[0])));
        dir.assign(buf, n);
        size_t p = dir.find_last_of(L"\\/");
        if (p != std::wstring::npos) dir.resize(p);
    }
    return dir;
}

bool IsPortable() {
    static int cached = -1;
    if (cached < 0) cached = PathExists(JoinPath(ExeDir(), L"portable.txt")) ? 1 : 0;
    return cached == 1;
}

std::wstring DataDir() {
    static std::wstring dir;
    if (dir.empty()) {
        if (IsPortable()) {
            dir = JoinPath(ExeDir(), L"Data");
        } else {
            wchar_t buf[MAX_PATH];
            if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA | CSIDL_FLAG_CREATE, nullptr, 0, buf)))
                dir = JoinPath(buf, L"YomiGameModLauncher");
            else
                dir = JoinPath(ExeDir(), L"Data");
        }
        EnsureDir(dir);
    }
    return dir;
}

std::wstring PackagesDir()                  { return JoinPath(DataDir(), L"Packages"); }
std::wstring ImporterDir(const GameDef& g)  { return JoinPath(JoinPath(DataDir(), L"Importers"), g.importer); }
std::wstring ModsDir(const GameDef& g)      { return JoinPath(ImporterDir(g), L"Mods"); }
std::wstring PresetsDir(const GameDef& g)   { return JoinPath(JoinPath(DataDir(), L"Presets"), g.id); }
std::wstring LogsDir()                      { return JoinPath(DataDir(), L"Logs"); }
std::wstring TempDir()                      { return JoinPath(DataDir(), L"Temp"); }

GameState& StateOf(const GameDef& g) { return g_cfg.games[g.id]; }

static std::wstring ConfigPath() { return JoinPath(DataDir(), L"config.ini"); }

static std::wstring Escape(const std::wstring& s) {
    std::wstring o;
    for (wchar_t c : s) {
        if (c == L'\\') o += L"\\\\";
        else if (c == L'\n') o += L"\\n";
        else if (c == L'\r') {}
        else o += c;
    }
    return o;
}
static std::wstring Unescape(const std::wstring& s) {
    std::wstring o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'\\' && i + 1 < s.size()) {
            wchar_t n = s[++i];
            o += (n == L'n') ? L'\n' : n;
        } else o += s[i];
    }
    return o;
}

void LoadConfig() {
    std::wstring text;
    if (!ReadTextFile(ConfigPath(), text)) {
        LOGI(L"Config: no config.ini yet, using defaults");
        return;
    }
    size_t pos = 0;
    while (pos < text.size()) {
        size_t e = text.find(L'\n', pos);
        if (e == std::wstring::npos) e = text.size();
        std::wstring line = text.substr(pos, e - pos);
        pos = e + 1;
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        if (line.empty() || line[0] == L'#' || line[0] == L';') continue;
        size_t eq = line.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring k = line.substr(0, eq), v = Unescape(line.substr(eq + 1));
        if (k == L"lang") g_cfg.lang = _wtoi(v.c_str()) ? 1 : 0;
        else if (k == L"theme") { int t = _wtoi(v.c_str()); g_cfg.theme = (t >= 0 && t <= 2) ? t : 0; }
        else if (k == L"checkUpdateOnStart") g_cfg.checkUpdateOnStart = v == L"1";
        else if (k == L"loggingEnabled") g_cfg.loggingEnabled = v == L"1";
        else if (k == L"confirmDelete") g_cfg.confirmDelete = v == L"1";
        else if (k == L"lastGame") g_cfg.lastGame = _wtoi(v.c_str());
        else if (k.compare(0, 5, L"game.") == 0) {
            // game.<id>.<field>
            size_t d = k.find(L'.', 5);
            if (d == std::wstring::npos) continue;
            std::wstring id = k.substr(5, d - 5), f = k.substr(d + 1);
            if (!FindGame(id)) continue;
            GameState& st = g_cfg.games[id];
            if (f == L"exe") st.exePath = v;
            else if (f == L"args") st.launchArgs = v;
            else if (f == L"preset") st.lastPreset = v;
        }
    }
    if (g_cfg.lastGame < 0 || g_cfg.lastGame >= (int)Games().size()) g_cfg.lastGame = 0;
}

void SaveConfig() {
    std::wstring o = L"# Yomi-Game Mod Launcher config (UTF-8)\n";
    o += L"version=" YOMI_VERSION L"\n";
    o += L"lang=" + std::to_wstring(g_cfg.lang) + L"\n";
    o += L"theme=" + std::to_wstring(g_cfg.theme) + L"\n";
    o += L"checkUpdateOnStart=" + std::wstring(g_cfg.checkUpdateOnStart ? L"1" : L"0") + L"\n";
    o += L"loggingEnabled=" + std::wstring(g_cfg.loggingEnabled ? L"1" : L"0") + L"\n";
    o += L"confirmDelete=" + std::wstring(g_cfg.confirmDelete ? L"1" : L"0") + L"\n";
    o += L"lastGame=" + std::to_wstring(g_cfg.lastGame) + L"\n";
    for (const auto& kv : g_cfg.games) {
        o += L"game." + kv.first + L".exe=" + Escape(kv.second.exePath) + L"\n";
        o += L"game." + kv.first + L".args=" + Escape(kv.second.launchArgs) + L"\n";
        o += L"game." + kv.first + L".preset=" + Escape(kv.second.lastPreset) + L"\n";
    }
    std::wstring tmp = ConfigPath() + L".tmp";
    if (WriteFileBytes(tmp, WToUtf8(o))) {
        if (!MoveFileExW(tmp.c_str(), ConfigPath().c_str(), MOVEFILE_REPLACE_EXISTING))
            LOGE(L"Config: cannot replace config.ini (err %lu)", GetLastError());
    } else {
        LOGE(L"Config: cannot write %ls", tmp.c_str());
    }
}

} // namespace yomi
