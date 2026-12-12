// config.cpp - settings persistence + data paths (owner: Claude).
// Config is a small UTF-8 "key=value" file (no JSON dependency): DataDir()\config.ini
#include "core.h"
#include <shlobj.h>
#include <wincrypt.h>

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

// 0.0.2: Importers/Mods/Presets/Packages can live in a user-chosen folder (Settings > Storage).
std::wstring StorageDir() {
    const std::wstring& s = g_cfg.storageDir;
    if (!s.empty()) {
        static std::wstring okFor; // remember a successful check so we don't hit the disk on every call
        if (okFor == s) return s;
        if (EnsureDir(s)) { okFor = s; return s; }
        static bool warned = false;
        if (!warned) { warned = true; LOGE(L"Storage folder %ls is not available, falling back to %ls", s.c_str(), DataDir().c_str()); }
    }
    return DataDir();
}
std::wstring PackagesDir()                  { return JoinPath(StorageDir(), L"Packages"); }
std::wstring ImporterDir(const GameDef& g)  { return JoinPath(JoinPath(StorageDir(), L"Importers"), g.importer); }
std::wstring ModsDir(const GameDef& g)      { return JoinPath(ImporterDir(g), L"Mods"); }
std::wstring PresetsDir(const GameDef& g)   { return JoinPath(JoinPath(StorageDir(), L"Presets"), g.id); }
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

// API keys are stored encrypted with DPAPI (bound to the Windows user), never in plain text.
static std::wstring ProtectSecret(const std::wstring& plain) {
    if (plain.empty()) return L"";
    std::string u = WToUtf8(plain);
    DATA_BLOB in{ (DWORD)u.size(), (BYTE*)u.data() }, out{};
    if (!CryptProtectData(&in, L"Yomi", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) {
        LOGW(L"Config: DPAPI protect failed (%lu), key not saved", GetLastError());
        return L"";
    }
    static const wchar_t* hx = L"0123456789abcdef";
    std::wstring o = L"dpapi:";
    for (DWORD i = 0; i < out.cbData; ++i) { o += hx[out.pbData[i] >> 4]; o += hx[out.pbData[i] & 15]; }
    LocalFree(out.pbData);
    return o;
}
static std::wstring UnprotectSecret(const std::wstring& stored) {
    if (stored.compare(0, 6, L"dpapi:") != 0) return L"";
    std::string bin;
    for (size_t i = 6; i + 1 < stored.size(); i += 2) bin += (char)wcstoul(stored.substr(i, 2).c_str(), nullptr, 16);
    DATA_BLOB in{ (DWORD)bin.size(), (BYTE*)bin.data() }, out{};
    if (!CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) {
        LOGW(L"Config: an API key could not be decrypted (other Windows user/PC?) - please enter it again");
        return L"";
    }
    std::wstring r = Utf8ToW(std::string((char*)out.pbData, out.cbData));
    SecureZeroMemory(out.pbData, out.cbData);
    LocalFree(out.pbData);
    return r;
}
static std::vector<std::wstring> SplitList(const std::wstring& v) {
    std::vector<std::wstring> o; size_t a = 0;
    while (a <= v.size()) {
        size_t b = v.find(L'|', a); if (b == std::wstring::npos) b = v.size();
        if (b > a) o.push_back(v.substr(a, b - a));
        a = b + 1;
    }
    return o;
}
static std::wstring JoinList(const std::vector<std::wstring>& l) {
    std::wstring o;
    for (auto& x : l) { if (!o.empty()) o += L"|"; o += x; }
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
        else if (k == L"storageDir") g_cfg.storageDir = v;
        else if (k == L"autoUpdate") g_cfg.autoUpdate = v == L"1";
        else if (k == L"nexusApiKey") g_cfg.nexusApiKey = UnprotectSecret(v);
        else if (k == L"curseforgeApiKey") g_cfg.curseforgeApiKey = UnprotectSecret(v);
        else if (k == L"extRepos") g_cfg.extRepos = SplitList(v);
        else if (k == L"extDisabled") g_cfg.extDisabled = SplitList(v);
        else if (k == L"showNsfw") g_cfg.showNsfw = v == L"1";                       // 0.0.3
        else if (k == L"srcDisabled") g_cfg.srcDisabled = SplitList(v);              // 0.0.3
        else if (k == L"modAutoReload") g_cfg.modAutoReload = v == L"1";             // 0.0.3
        else if (k == L"presetHotkeys") g_cfg.presetHotkeys = v == L"1";             // 0.0.3
        else if (k == L"extIndexes") g_cfg.extIndexes = SplitList(v);                // 0.0.5
        else if (k == L"extAutoUpdate") g_cfg.extAutoUpdate = v == L"1";             // 0.0.5
        else if (k == L"spaceSaver") g_cfg.spaceSaver = v == L"1";                   // 0.0.6
        else if (k == L"remoteEnabled") g_cfg.remoteEnabled = v == L"1";             // 0.0.6
        else if (k == L"remotePort") { int pt = _wtoi(v.c_str()); g_cfg.remotePort = (pt >= 1024 && pt <= 65535) ? pt : 8642; }
        else if (k == L"remoteToken") g_cfg.remoteToken = UnprotectSecret(v);       // 0.0.6 (DPAPI like the API keys)
        else if (k == L"warnGameRunning") g_cfg.warnGameRunning = v == L"1";         // 0.0.6
        else if (k == L"giServer") { int t = _wtoi(v.c_str()); g_cfg.giServer = (t >= 0 && t <= 2) ? t : 0; }   // 0.0.7
        else if (k == L"suggestedMods") g_cfg.suggestedMods = v == L"1";            // 0.0.7
        else if (k == L"impSource") g_cfg.impSource = (v == L"1") ? 1 : 0;           // 0.0.8
        else if (k == L"impCheckOnStart") g_cfg.impCheckOnStart = v == L"1";        // 0.0.8
        else if (k == L"impAutoUpdate") g_cfg.impAutoUpdate = v == L"1";            // 0.0.8
        else if (k.compare(0, 5, L"game.") == 0) {
            // game.<id>.<field>
            size_t d = k.find(L'.', 5);
            if (d == std::wstring::npos) continue;
            std::wstring id = k.substr(5, d - 5), f = k.substr(d + 1);
            // 0.0.2: keep state of games whose extension is disabled/not loaded yet (no FindGame check here)
            if (id.empty() || id.size() > 24) continue;
            GameState& st = g_cfg.games[id];
            if (f == L"exe") st.exePath = v;
            else if (f == L"args") st.launchArgs = v;
            else if (f == L"preset") st.lastPreset = v;
            else if (f == L"fps") st.fpsUnlock = v == L"1";
            else if (f == L"icon") st.customIcon = v;   // 0.0.4
            else if (f == L"fpsTarget") { int t = _wtoi(v.c_str()); st.fpsTarget = (t >= 30 && t <= 360) ? t : 120; }
            else if (f == L"excluded") st.excluded = SplitList(v);                    // 0.0.6
            else if (f == L"companions") {                                           // 0.0.6: path<TAB>args|path<TAB>args
                st.companions.clear();
                for (auto& item : SplitList(v)) {
                    CompanionApp c; size_t tb = item.find(L'\t');
                    c.path = item.substr(0, tb); if (tb != std::wstring::npos) c.args = item.substr(tb + 1);
                    if (!c.path.empty()) st.companions.push_back(c);
                }
            }
            else if (f == L"closeCompanions") st.closeCompanions = v == L"1";
            else if (f == L"elevated") st.elevatedShortcut = v == L"1";
            else if (f == L"fpsNative") st.fpsNative = v != L"0";                     // 0.0.7
            else if (f == L"charFilter") st.charFilter = v;                           // 0.0.7
            else if (f == L"sortMode") st.sortMode = std::max(0, std::min(3, _wtoi(v.c_str())));   // 0.1.1
        }
    }
    // 0.0.5: the official catalog website is always the first extension index (it cannot be removed)
    {
        auto& ix = g_cfg.extIndexes;
        for (size_t i = 0; i < ix.size();) { if (IEquals(ix[i], YOMI_EXT_INDEX_URL)) ix.erase(ix.begin() + i); else ++i; }
        ix.insert(ix.begin(), YOMI_EXT_INDEX_URL);
    }
    if (g_cfg.lastGame < 0 || g_cfg.lastGame >= (int)Games().size()) g_cfg.lastGame = 0;
}

// ---------------------------------------------------------------- 0.0.3 mod sources on/off
// 0.0.4: + AyakaMods (index 4). 0.0.5: 15 sources = sheet "Website Game Mod". Keep this order: it is the ModSource enum and the
// config.ini key list (srcDisabled stores keys, so adding sources never changes what the user already turned off).
struct SrcDef { const wchar_t* key; const wchar_t* name; const wchar_t* home; };
static const SrcDef kSrc[] = {
    { L"gamebanana",      L"GameBanana",       L"https://gamebanana.com/" },
    { L"nexus",           L"Nexus Mods",       L"https://www.nexusmods.com/" },
    { L"moddb",           L"ModDB",            L"https://www.moddb.com/" },
    { L"curseforge",      L"CurseForge",       L"https://www.curseforge.com/" },
    { L"ayakamods",       L"AyakaMods",        L"https://ayakamods.com/" },
    { L"modrinth",        L"Modrinth",         L"https://modrinth.com/" },
    { L"thunderstore",    L"Thunderstore",     L"https://thunderstore.io/" },
    { L"steamworkshop",   L"Steam Workshop",   L"https://steamcommunity.com/workshop/" },
    { L"gta5mods",        L"GTA5-Mods",        L"https://www.gta5-mods.com/" },
    { L"modthesims",      L"Mod The Sims",     L"https://modthesims.info/" },
    { L"planetminecraft", L"Planet Minecraft", L"https://www.planetminecraft.com/" },
    { L"flightsimto",     L"Flightsim.to",     L"https://flightsim.to/" },
    { L"spacedock",       L"SpaceDock",        L"https://spacedock.info/" },
    { L"modworkshop",     L"ModWorkshop",      L"https://modworkshop.net/" },
    { L"runeforge",       L"RuneForge",        L"https://www.runeforge.io/" },
};
int ModSourceCount() { return (int)(sizeof(kSrc) / sizeof(kSrc[0])); }
const wchar_t* ModSourceKey(int src)  { return (src >= 0 && src < ModSourceCount()) ? kSrc[src].key  : L""; }
const wchar_t* ModSourceName(int src) { return (src >= 0 && src < ModSourceCount()) ? kSrc[src].name : L""; }
const wchar_t* ModSourceHome(int src) { return (src >= 0 && src < ModSourceCount()) ? kSrc[src].home : L""; }
static bool InBarList(const wchar_t* list, const wchar_t* key) {
    if (!list || !*list) return false;
    for (auto& k : SplitBar(list)) if (IEquals(k, key)) return true;
    return false;
}
bool SourceAppliesTo(int src, const GameDef& g) {
    if (!IsSourceEnabled(src)) return false;
    switch ((ModSource)src) {
    case ModSource::GameBanana:
    case ModSource::ModDB:
    case ModSource::ModWorkshop:   return true;                                   // site-wide search with the game name
    case ModSource::Nexus:         return g.nexusDomain && *g.nexusDomain;
    case ModSource::CurseForge:    return g.curseforgeId != 0 || InBarList(g.webSources, ModSourceKey(src));
    case ModSource::AyakaMods:     return g_cfg.showNsfw;                          // 18+ site: only with NSFW on
    case ModSource::Modrinth:      return (g.modrinthQuery && *g.modrinthQuery) || InBarList(g.webSources, ModSourceKey(src));
    case ModSource::Thunderstore:  return g.thunderstoreCommunity && *g.thunderstoreCommunity;
    case ModSource::SteamWorkshop: return g.workshopAppId != 0;
    default:                       return InBarList(g.webSources, ModSourceKey(src));
    }
}
bool IsSourceEnabled(int src) {
    if (src < 0 || src >= ModSourceCount()) return false;
    const wchar_t* k = ModSourceKey(src);
    for (const auto& d : g_cfg.srcDisabled) if (IEquals(d, k)) return false;
    return true;
}
void SetSourceEnabled(int src, bool on) {
    const wchar_t* k = ModSourceKey(src);
    if (!*k) return;
    auto& v = g_cfg.srcDisabled;
    for (size_t i = 0; i < v.size();) { if (IEquals(v[i], k)) v.erase(v.begin() + i); else ++i; }
    if (!on) v.push_back(k);
    LOGI(L"Mod source %ls %ls", k, on ? L"enabled" : L"disabled");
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
    o += L"storageDir=" + Escape(g_cfg.storageDir) + L"\n";
    o += L"autoUpdate=" + std::wstring(g_cfg.autoUpdate ? L"1" : L"0") + L"\n";
    o += L"nexusApiKey=" + ProtectSecret(g_cfg.nexusApiKey) + L"\n";
    o += L"curseforgeApiKey=" + ProtectSecret(g_cfg.curseforgeApiKey) + L"\n";
    o += L"extRepos=" + Escape(JoinList(g_cfg.extRepos)) + L"\n";
    o += L"extDisabled=" + Escape(JoinList(g_cfg.extDisabled)) + L"\n";
    o += L"showNsfw=" + std::wstring(g_cfg.showNsfw ? L"1" : L"0") + L"\n";
    o += L"srcDisabled=" + Escape(JoinList(g_cfg.srcDisabled)) + L"\n";
    o += L"modAutoReload=" + std::wstring(g_cfg.modAutoReload ? L"1" : L"0") + L"\n";
    o += L"presetHotkeys=" + std::wstring(g_cfg.presetHotkeys ? L"1" : L"0") + L"\n";
    o += L"extIndexes=" + Escape(JoinList(g_cfg.extIndexes)) + L"\n";                 // 0.0.5
    o += L"extAutoUpdate=" + std::wstring(g_cfg.extAutoUpdate ? L"1" : L"0") + L"\n";
    o += L"spaceSaver=" + std::wstring(g_cfg.spaceSaver ? L"1" : L"0") + L"\n";              // 0.0.6
    o += L"remoteEnabled=" + std::wstring(g_cfg.remoteEnabled ? L"1" : L"0") + L"\n";
    o += L"remotePort=" + std::to_wstring(g_cfg.remotePort) + L"\n";
    o += L"remoteToken=" + ProtectSecret(g_cfg.remoteToken) + L"\n";
    o += L"warnGameRunning=" + std::wstring(g_cfg.warnGameRunning ? L"1" : L"0") + L"\n";
    o += L"giServer=" + std::to_wstring(g_cfg.giServer) + L"\n";
    o += L"suggestedMods=" + std::wstring(g_cfg.suggestedMods ? L"1" : L"0") + L"\n";
    o += L"impSource=" + std::to_wstring(g_cfg.impSource) + L"\n";                                       // 0.0.8
    o += L"impCheckOnStart=" + std::wstring(g_cfg.impCheckOnStart ? L"1" : L"0") + L"\n";
    o += L"impAutoUpdate=" + std::wstring(g_cfg.impAutoUpdate ? L"1" : L"0") + L"\n";
    for (const auto& kv : g_cfg.games) {
        o += L"game." + kv.first + L".exe=" + Escape(kv.second.exePath) + L"\n";
        o += L"game." + kv.first + L".args=" + Escape(kv.second.launchArgs) + L"\n";
        o += L"game." + kv.first + L".preset=" + Escape(kv.second.lastPreset) + L"\n";
        o += L"game." + kv.first + L".fps=" + std::wstring(kv.second.fpsUnlock ? L"1" : L"0") + L"\n";
        o += L"game." + kv.first + L".fpsTarget=" + std::to_wstring(kv.second.fpsTarget) + L"\n";
        if (!kv.second.customIcon.empty()) o += L"game." + kv.first + L".icon=" + Escape(kv.second.customIcon) + L"\n";
        if (!kv.second.excluded.empty()) o += L"game." + kv.first + L".excluded=" + Escape(JoinList(kv.second.excluded)) + L"\n";
        if (!kv.second.companions.empty()) {
            std::vector<std::wstring> l;
            for (auto& c : kv.second.companions) l.push_back(c.path + (c.args.empty() ? L"" : L"\t" + c.args));
            o += L"game." + kv.first + L".companions=" + Escape(JoinList(l)) + L"\n";
        }
        o += L"game." + kv.first + L".closeCompanions=" + std::wstring(kv.second.closeCompanions ? L"1" : L"0") + L"\n";
        if (kv.second.elevatedShortcut) o += L"game." + kv.first + L".elevated=1\n";
        if (!kv.second.fpsNative) o += L"game." + kv.first + L".fpsNative=0\n";
        if (!kv.second.charFilter.empty()) o += L"game." + kv.first + L".charFilter=" + Escape(kv.second.charFilter) + L"\n";
        if (kv.second.sortMode) o += L"game." + kv.first + L".sortMode=" + std::to_wstring(kv.second.sortMode) + L"\n";   // 0.1.1
    }
    std::wstring tmp = ConfigPath() + L".tmp";
    if (WriteFileBytes(tmp, WToUtf8(o))) {
        if (!MoveFileExW(tmp.c_str(), ConfigPath().c_str(), MOVEFILE_REPLACE_EXISTING))
            LOGE(L"Config: cannot replace config.ini (err %lu)", GetLastError());
    } else {
        LOGE(L"Config: cannot write %ls", tmp.c_str());
    }
}

// ---------------------------------------------------------------- 0.0.2 storage move
// Copies Importers/Presets/Packages to newDir, verifies, switches Cfg().storageDir, then removes the old copies.
// Same volume -> MoveFileEx (instant). Never deletes the old data before the new copy is complete.
bool MoveStorage(const std::wstring& newDirIn, std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    std::wstring newDir = newDirIn;
    while (newDir.size() > 3 && (newDir.back() == L'\\' || newDir.back() == L'/')) newDir.pop_back();
    std::wstring oldDir = StorageDir();
    if (newDir.empty() || IEquals(newDir, oldDir)) return true;
    if (IStartsWith(newDir + L"\\", oldDir + L"\\")) { err = TT("storage.inside", L"Thư mục mới không được nằm trong thư mục cũ.", L"The new folder cannot be inside the current one."); return false; }
    if (!EnsureDir(newDir)) { err = TT("storage.cannot_create", L"Không tạo được thư mục:", L"Cannot create folder:") + std::wstring(L" ") + newDir; LOGE(L"MoveStorage: %ls", err.c_str()); return false; }
    // write test
    std::wstring probe = JoinPath(newDir, L".yomi-write-test");
    if (!WriteFileBytes(probe, "ok")) { err = TT("storage.not_writable", L"Không ghi được vào thư mục:", L"Folder is not writable:") + std::wstring(L" ") + newDir; LOGE(L"MoveStorage: %ls", err.c_str()); return false; }
    DeleteFileW(probe.c_str());
    const wchar_t* parts[] = { L"Importers", L"Presets", L"Packages", L"AssetMods", L"ModArchive", L"Tools" };  // 0.0.6 QA fix (Claude): AssetMods/Tools were left behind
    int i = 0;
    for (auto part : parts) {
        std::wstring from = JoinPath(oldDir, part), to = JoinPath(newDir, part);
        if (progress) progress(10 + i * 14, part);
        ++i;
        if (!IsDir(from)) continue;
        if (PathExists(to)) { err = TT("storage.exists", L"Thư mục đích đã có dữ liệu:", L"Destination already has data:") + std::wstring(L" ") + to; LOGE(L"MoveStorage: %ls", err.c_str()); return false; }
        if (MoveFileExW(from.c_str(), to.c_str(), 0)) { LOGI(L"MoveStorage: moved %ls -> %ls", from.c_str(), to.c_str()); continue; }
        if (!CopyDirRecursive(from, to)) {
            err = TT("storage.copy_failed", L"Sao chép thất bại:", L"Copy failed:") + std::wstring(L" ") + from;
            LOGE(L"MoveStorage: %ls (err %lu)", err.c_str(), GetLastError());
            DeleteDirRecursive(to);
            return false;
        }
        if (DirSize(to) < DirSize(from)) { err = L"Size check failed for " + to; LOGE(L"MoveStorage: %ls", err.c_str()); return false; }
        if (!DeleteDirRecursive(from)) LOGW(L"MoveStorage: old folder %ls could not be removed completely", from.c_str());
        LOGI(L"MoveStorage: copied %ls -> %ls", from.c_str(), to.c_str());
    }
    g_cfg.storageDir = IEquals(newDir, DataDir()) ? L"" : newDir;
    SaveConfig();
    if (progress) progress(100, newDir);
    LOGI(L"Storage folder is now %ls", StorageDir().c_str());
    return true;
}

} // namespace yomi
