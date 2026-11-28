// extensions.cpp - game extensions (owner: Claude). 0.0.2
// Model borrowed from Aniyomi / Mangayomi / Nekoyomi: every game is an installable "extension" described by a
// small JSON manifest (extension.json) published in its own GitHub repo. The 11 official extensions (0.0.4) are compiled
// in (builtin_ext.inc) so the app works offline; newer versions can be installed from GitHub at any time.
#include "core.h"
#include "json.h"
#include "ui.h"
#include <deque>
#include <algorithm>

namespace yomi {

#include "builtin_ext.inc"

// ---------------------------------------------------------------- string pool (GameDef keeps raw pointers)
static std::deque<std::wstring>& Pool() { static std::deque<std::wstring> p; return p; }
static const wchar_t* Intern(const std::wstring& s) {
    for (auto& x : Pool()) if (x == s) return x.c_str();
    Pool().push_back(s);
    return Pool().back().c_str();
}
static const wchar_t* InternOrNull(const std::wstring& s) { return s.empty() ? nullptr : Intern(s); }

// ---------------------------------------------------------------- manifest parsing
struct Manifest {
    std::wstring id, nameVi, nameEn, descVi, descEn, version, minApp, repo, importer, pkgOwner, pkgRepo, asset,
                 exeNames, process, folderHints, pakSubdir, nexus, assetRoot;
    InjectMode inject = InjectMode::Hook;
    ModType modType = ModType::Migoto;   // 0.0.4
    bool exeAny = false;                 // 0.0.4
    COLORREF accent = RGB(0x4F, 0x7C, 0xF0);
    bool xxmi = false, fps = false;
    int gb = 0, cf = 0;
    std::string raw;  // original JSON text (saved to disk as-is)
};

static bool ValidId(const std::wstring& id) {
    if (id.empty() || id.size() > 24) return false;
    for (wchar_t c : id)
        if (!((c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9') || c == L'_' || c == L'-')) return false;
    return true;
}
static bool SafeName(const std::wstring& s) {  // exe / folder / importer names: no path tricks
    if (s.empty() || s.size() > 120) return false;
    return s.find_first_of(L"\\/:*?\"<>|") == std::wstring::npos && s != L"." && s != L"..";
}
static std::wstring JoinArr(const JVal* a, bool& ok) {
    std::wstring o;
    if (!a || a->type != JVal::Arr) return o;
    for (auto& v : a->arr) {
        if (v.type != JVal::Str) continue;
        std::wstring s = Utf8ToW(v.str);
        if (!SafeName(s)) { ok = false; continue; }
        if (!o.empty()) o += L"|";
        o += s;
    }
    return o;
}
static std::wstring Local(const JVal* v, const char* lang) {
    if (!v) return L"";
    if (v->type == JVal::Str) return Utf8ToW(v->str);
    if (v->type == JVal::Obj) return v->wstr(lang);
    return L"";
}
static COLORREF ParseColor(const std::wstring& s, COLORREF def) {
    if (s.size() != 7 || s[0] != L'#') return def;
    unsigned v = (unsigned)wcstoul(s.c_str() + 1, nullptr, 16);
    return RGB((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
}

static bool ParseManifest(const std::string& text, Manifest& m, std::wstring& err) {
    JVal root;
    if (!ParseJson(text, root) || root.type != JVal::Obj) { err = L"extension.json: invalid JSON"; return false; }
    if (auto s = root.get("schema"); s && s->type == JVal::Num && s->num > 1) { err = L"extension.json: unsupported schema"; return false; }
    m.raw = text;
    m.id = root.wstr("id");
    m.version = root.wstr("version");
    m.minApp = root.wstr("minAppVersion");
    m.repo = root.wstr("repo");
    m.nameVi = Local(root.get("name"), "vi");
    m.nameEn = Local(root.get("name"), "en");
    if (m.nameEn.empty()) m.nameEn = m.nameVi;
    if (m.nameVi.empty()) m.nameVi = m.nameEn;
    m.descVi = Local(root.get("description"), "vi");
    m.descEn = Local(root.get("description"), "en");
    m.importer = root.wstr("importer");
    if (auto p = root.get("package"); p && p->type == JVal::Obj) {
        m.pkgOwner = p->wstr("owner"); m.pkgRepo = p->wstr("repo"); m.asset = p->wstr("asset");
    }
    if (auto x = root.get("xxmiLibs"); x && x->type == JVal::Bool) m.xxmi = x->b;
    if (auto x = root.get("fpsUnlock"); x && x->type == JVal::Bool) m.fps = x->b;
    bool ok = true;
    m.exeNames = JoinArr(root.get("exe"), ok);
    m.folderHints = JoinArr(root.get("folderHints"), ok);
    m.process = root.wstr("process");
    std::wstring inj = root.wstr("inject");
    m.inject = inj == L"direct" ? InjectMode::Direct : inj == L"cbt" ? InjectMode::CbtLoader
             : inj == L"none" ? InjectMode::None : InjectMode::Hook;
    // 0.0.4: asset-mod games (no 3Dmigoto): "modType": "asset", optional "assetRoot", "exeAny"
    if (IEquals(root.wstr("modType"), L"asset")) { m.modType = ModType::Asset; m.inject = InjectMode::None; }
    m.assetRoot = root.wstr("assetRoot");
    if (auto x = root.get("exeAny"); x && x->type == JVal::Bool) m.exeAny = x->b;
    if (m.importer.empty() && m.modType == ModType::Asset) m.importer = L"NONE";
    m.accent = ParseColor(root.wstr("accent"), m.accent);
    m.pakSubdir = root.wstr("pakSubdir");
    if (auto s = root.get("search"); s && s->type == JVal::Obj) {
        if (auto g = s->get("gamebanana"); g && g->type == JVal::Num) m.gb = (int)g->num;
        if (auto c = s->get("curseforge"); c && c->type == JVal::Num) m.cf = (int)c->num;
        m.nexus = s->wstr("nexus");
    }
    // validation: data only, never code; reject anything that could escape folders
    if (!ValidId(m.id))                        { err = L"extension.json: invalid id"; return false; }
    if (m.version.empty())                     { err = L"extension.json: missing version"; return false; }
    if (!SafeName(m.importer))                 { err = L"extension.json: invalid importer"; return false; }
    if (m.exeNames.empty() || !SafeName(m.process)) { err = L"extension.json: invalid exe/process"; return false; }
    if (!ok)                                   { err = L"extension.json: invalid exe/folder name"; return false; }
    if (!m.pakSubdir.empty() && (m.pakSubdir.find(L"..") != std::wstring::npos || m.pakSubdir.find(L':') != std::wstring::npos ||
                                 m.pakSubdir[0] == L'\\' || m.pakSubdir[0] == L'/')) { err = L"extension.json: invalid pakSubdir"; return false; }
    if (!m.assetRoot.empty() && (m.assetRoot.find(L"..") != std::wstring::npos || m.assetRoot.find(L':') != std::wstring::npos ||
                                 m.assetRoot[0] == L'\\' || m.assetRoot[0] == L'/')) { err = L"extension.json: invalid assetRoot"; return false; }
    if (m.modType == ModType::Migoto && m.inject == InjectMode::None) { err = L"extension.json: inject \"none\" needs modType \"asset\""; return false; }
    if (!m.minApp.empty() && CompareVersions(m.minApp, YOMI_VERSION) > 0) {
        err = L"Extension " + m.id + L" " + m.version + L" requires app " + m.minApp; return false;
    }
    return true;
}

static GameDef ToGameDef(const Manifest& m) {
    GameDef g{};
    g.id = Intern(m.id);
    g.nameVi = Intern(m.nameVi);
    g.nameEn = Intern(m.nameEn);
    g.importer = Intern(m.importer);
    g.pkgOwner = Intern(m.pkgOwner);
    g.pkgRepo = Intern(m.pkgRepo);
    g.assetMatch = Intern(m.asset);
    g.exeNames = Intern(m.exeNames);
    g.processExe = Intern(m.process);
    g.folderHints = Intern(m.folderHints);
    g.inject = m.inject;
    g.accent = m.accent;
    g.usesXxmiLibs = m.xxmi;
    g.pakSubdir = InternOrNull(m.pakSubdir);
    g.gameBananaId = m.gb;
    g.nexusDomain = InternOrNull(m.nexus);
    g.curseforgeId = m.cf;
    g.fpsUnlock = m.fps;
    g.extRepo = InternOrNull(m.repo);
    g.extVersion = Intern(m.version);
    g.modType = m.modType;                     // 0.0.4
    g.assetRoot = InternOrNull(m.assetRoot);
    g.exeAny = m.exeAny;
    return g;
}

// ---------------------------------------------------------------- state
static CRITICAL_SECTION& Lock() {
    static CRITICAL_SECTION cs; static bool init = false;
    if (!init) { InitializeCriticalSection(&cs); init = true; }
    return cs;
}
struct Guard { Guard() { EnterCriticalSection(&Lock()); } ~Guard() { LeaveCriticalSection(&Lock()); } };

static std::vector<GameDef>& GamesVec() { static std::vector<GameDef> v; return v; }
static std::map<std::wstring, std::wstring>& LatestVersions() { static std::map<std::wstring, std::wstring> m; return m; } // id -> latest
static std::map<std::wstring, std::string>& LatestJson() { static std::map<std::wstring, std::string> m; return m; }     // id -> json
static bool g_loaded = false;

static const std::vector<std::wstring>& OfficialOrder() {
    static const std::vector<std::wstring> o = { L"gi", L"hi3", L"hsr", L"wuwa", L"zzz", L"ef", L"tof", L"ba", L"pgr", L"ag", L"sds" };
    return o;
}
static std::vector<Manifest>& Builtins() {
    static std::vector<Manifest> b;
    if (b.empty()) {
        for (const char* j : kBuiltinExtensions) {
            Manifest m; std::wstring err;
            if (ParseManifest(j, m, err)) b.push_back(m);
            else LOGE(L"Built-in extension invalid: %ls", err.c_str());
        }
    }
    return b;
}

std::wstring ExtensionsDir() { return JoinPath(DataDir(), L"Extensions"); }
static std::wstring ManifestPath(const std::wstring& id) { return JoinPath(ExtensionsDir(), id + L".json"); }
static std::wstring RemovedMarker(const std::wstring& id) { return JoinPath(ExtensionsDir(), id + L".removed"); }

static bool IsDisabled(const std::wstring& id) {
    for (auto& d : Cfg().extDisabled) if (d == id) return true;
    return false;
}

// First run / upgrade: install official manifests that are missing or older than the compiled-in copy.
static void SeedBuiltins() {
    EnsureDir(ExtensionsDir());
    for (auto& b : Builtins()) {
        if (PathExists(RemovedMarker(b.id))) continue;          // the user uninstalled it on purpose
        std::string cur; Manifest m; std::wstring err;
        bool have = ReadFileBytes(ManifestPath(b.id), cur) && ParseManifest(cur, m, err);
        if (!have || CompareVersions(b.version, m.version) > 0) {
            if (WriteFileBytes(ManifestPath(b.id), b.raw)) LOGI(L"Extension %ls %ls installed (built-in)", b.id.c_str(), b.version.c_str());
            else LOGE(L"Extension %ls: cannot write %ls", b.id.c_str(), ManifestPath(b.id).c_str());
        }
    }
}

static std::vector<Manifest> LoadInstalled() {
    std::vector<Manifest> out;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(JoinPath(ExtensionsDir(), L"*.json").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return out;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        std::string text; Manifest m; std::wstring err;
        std::wstring p = JoinPath(ExtensionsDir(), fd.cFileName);
        if (!ReadFileBytes(p, text)) continue;
        if (!ParseManifest(text, m, err)) { LOGW(L"Extension %ls skipped: %ls", fd.cFileName, err.c_str()); continue; }
        if (!IEquals(m.id + L".json", fd.cFileName)) { LOGW(L"Extension %ls: id mismatch (%ls)", fd.cFileName, m.id.c_str()); continue; }
        out.push_back(m);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    auto rank = [](const std::wstring& id) {
        auto& o = OfficialOrder();
        auto it = std::find(o.begin(), o.end(), id);
        return it == o.end() ? (int)o.size() : (int)(it - o.begin());
    };
    std::sort(out.begin(), out.end(), [&](const Manifest& a, const Manifest& b) {
        int ra = rank(a.id), rb = rank(b.id);
        return ra != rb ? ra < rb : a.id < b.id;
    });
    return out;
}

static void BuildGames() {
    SeedBuiltins();
    auto inst = LoadInstalled();
    std::vector<GameDef> v;
    for (auto& m : inst) if (!IsDisabled(m.id)) v.push_back(ToGameDef(m));
    GamesVec().swap(v);
    g_loaded = true;
    LOGI(L"Extensions: %zu installed, %zu games active", inst.size(), GamesVec().size());
}

const std::vector<GameDef>& Games() {
    if (!g_loaded) BuildGames();
    return GamesVec();
}

void ReloadGames() {
    BuildGames();
    if (Cfg().lastGame >= (int)GamesVec().size()) Cfg().lastGame = 0;
    if (HWND mw = MainWindow()) PostMessageW(mw, WM_YOMI_GAMES, 0, 0);
}

// ---------------------------------------------------------------- catalog
static std::wstring OfficialRepoOf(const std::wstring& id) {
    for (auto& b : Builtins()) if (b.id == id) return b.repo;
    return L"";
}

// "owner/name", "https://github.com/owner/name(.git)(/...)" -> "owner/name"; "" if not a GitHub repo.
static std::wstring NormalizeRepo(std::wstring s) {
    while (!s.empty() && iswspace(s.back())) s.pop_back();
    while (!s.empty() && iswspace(s.front())) s.erase(s.begin());
    const wchar_t* pre[] = { L"https://github.com/", L"http://github.com/", L"github.com/", L"https://www.github.com/" };
    for (auto p : pre) if (IStartsWith(s, p)) { s = s.substr(wcslen(p)); break; }
    if (s.find(L"://") != std::wstring::npos) return L"";
    size_t a = s.find(L'/');
    if (a == std::wstring::npos || a == 0) return L"";
    size_t b = s.find(L'/', a + 1);
    std::wstring owner = s.substr(0, a), name = s.substr(a + 1, b == std::wstring::npos ? std::wstring::npos : b - a - 1);
    if (name.size() > 4 && IEquals(name.substr(name.size() - 4), L".git")) name.resize(name.size() - 4);
    auto okPart = [](const std::wstring& x) {
        if (x.empty() || x.size() > 100) return false;
        for (wchar_t c : x) if (!(iswalnum(c) || c == L'-' || c == L'_' || c == L'.')) return false;
        return x != L"." && x != L"..";
    };
    if (!okPart(owner) || !okPart(name)) return L"";
    return owner + L"/" + name;
}

static bool FetchManifest(const std::wstring& repo, Manifest& m, std::wstring& err) {
    // main branch first, then master (older repos)
    const wchar_t* branches[] = { L"main", L"master" };
    std::wstring lastErr;
    for (auto br : branches) {
        std::string body;
        std::wstring url = L"https://raw.githubusercontent.com/" + repo + L"/" + br + L"/extension.json";
        if (!HttpGetString(url, body, lastErr)) continue;
        if (body.size() > 256 * 1024) { err = L"extension.json too large"; return false; }
        if (!ParseManifest(body, m, err)) return false;
        if (m.repo.empty()) m.repo = repo;
        return true;
    }
    err = repo + L": " + (lastErr.empty() ? L"extension.json not found" : lastErr);
    return false;
}

std::vector<ExtensionInfo> ListExtensions() {
    std::vector<ExtensionInfo> out;
    auto inst = LoadInstalled();
    auto add = [&](const ExtensionInfo& e) {
        for (auto& x : out) if (x.id == e.id) return;
        out.push_back(e);
    };
    Guard g;
    for (auto& m : inst) {
        ExtensionInfo e;
        e.id = m.id; e.nameVi = m.nameVi; e.nameEn = m.nameEn; e.version = m.version;
        e.repo = m.repo.empty() ? OfficialRepoOf(m.id) : m.repo;
        e.description = Cfg().lang == 1 ? m.descEn : m.descVi;
        e.installed = true; e.builtin = !OfficialRepoOf(m.id).empty(); e.enabled = !IsDisabled(m.id);
        auto it = LatestVersions().find(m.id);
        if (it != LatestVersions().end()) { e.latestVersion = it->second; e.updateAvailable = CompareVersions(it->second, m.version) > 0; }
        add(e);
    }
    for (auto& b : Builtins()) {               // official but uninstalled
        ExtensionInfo e;
        e.id = b.id; e.nameVi = b.nameVi; e.nameEn = b.nameEn; e.repo = b.repo; e.builtin = true;
        e.description = Cfg().lang == 1 ? b.descEn : b.descVi;
        auto it = LatestVersions().find(b.id);
        e.latestVersion = it != LatestVersions().end() ? it->second : b.version;
        add(e);
    }
    for (auto& r : Cfg().extRepos) {           // user repos not installed yet (id unknown until fetched)
        bool known = false;
        for (auto& x : out) if (IEquals(x.repo, r)) known = true;
        if (known) continue;
        ExtensionInfo e; e.id = L""; e.repo = r; e.nameVi = e.nameEn = r;
        add(e);
    }
    return out;
}

bool RefreshExtensionCatalog(std::wstring& err) {
    std::vector<std::wstring> repos;
    for (auto& b : Builtins()) repos.push_back(b.repo);
    for (auto& m : LoadInstalled()) if (!m.repo.empty()) repos.push_back(m.repo);
    for (auto& r : Cfg().extRepos) repos.push_back(r);
    std::sort(repos.begin(), repos.end());
    repos.erase(std::unique(repos.begin(), repos.end(), [](const std::wstring& a, const std::wstring& b) { return IEquals(a, b); }), repos.end());
    int ok = 0; std::wstring firstErr;
    for (auto& r : repos) {
        Manifest m; std::wstring e;
        if (FetchManifest(r, m, e)) {
            Guard g;
            LatestVersions()[m.id] = m.version;
            LatestJson()[m.id] = m.raw;
            ++ok;
        } else {
            LOGW(L"Extension catalog: %ls", e.c_str());
            if (firstErr.empty()) firstErr = e;
        }
    }
    LOGI(L"Extension catalog refreshed: %d/%zu repos", ok, repos.size());
    if (ok == 0 && !repos.empty()) { err = firstErr; return false; }
    return true;
}

bool InstallExtension(const std::wstring& repoOrUrl, std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    std::wstring repo = NormalizeRepo(repoOrUrl);
    Manifest m;
    if (progress) progress(10, repo.empty() ? repoOrUrl : repo);
    if (repo.empty()) {
        // maybe an id of an official extension (offline install from the built-in copy)
        for (auto& b : Builtins()) if (b.id == repoOrUrl) { m = b; repo = b.repo; }
        if (repo.empty()) { err = TT("ext.bad_repo", L"Repo không hợp lệ (dạng owner/tên hoặc link GitHub).", L"Invalid repo (owner/name or GitHub link)."); return false; }
    } else {
        std::wstring fe;
        if (!FetchManifest(repo, m, fe)) {
            bool fallback = false;   // offline: official extensions can still be installed from the compiled-in copy
            for (auto& b : Builtins()) if (IEquals(b.repo, repo)) { m = b; fallback = true; }
            if (!fallback) { err = fe; LOGE(L"Install extension %ls failed: %ls", repo.c_str(), fe.c_str()); return false; }
            LOGW(L"Install extension %ls: offline, using built-in copy (%ls)", repo.c_str(), fe.c_str());
        }
    }
    if (progress) progress(70, m.nameEn);
    EnsureDir(ExtensionsDir());
    // keep the repo it came from inside the stored manifest
    std::string raw = m.raw;
    if (m.repo.empty()) m.repo = repo;
    {
        JVal root;
        if (ParseJson(raw, root) && !root.get("repo")) {
            size_t brace = raw.find('{');
            if (brace != std::string::npos) raw.insert(brace + 1, "\"repo\":\"" + WToUtf8(repo) + "\",");
        }
    }
    if (!WriteFileBytes(ManifestPath(m.id), raw)) { err = L"Cannot write " + ManifestPath(m.id); LOGE(L"%ls", err.c_str()); return false; }
    DeleteFileW(RemovedMarker(m.id).c_str());
    {
        Guard g;
        LatestVersions()[m.id] = m.version;
    }
    LOGI(L"Extension %ls %ls installed from %ls", m.id.c_str(), m.version.c_str(), repo.c_str());
    if (progress) progress(100, m.nameEn);
    return true;
}

bool UninstallExtension(const std::wstring& id, std::wstring& err) {
    if (!ValidId(id)) { err = L"invalid id"; return false; }
    if (!PathExists(ManifestPath(id))) { err = TT("ext.not_installed", L"Extension chưa được cài.", L"Extension is not installed."); return false; }
    if (!DeleteFileW(ManifestPath(id).c_str())) { err = L"Cannot delete " + ManifestPath(id); LOGE(L"%ls", err.c_str()); return false; }
    if (!OfficialRepoOf(id).empty()) WriteFileBytes(RemovedMarker(id), "removed by user\n");
    auto& d = Cfg().extDisabled;
    d.erase(std::remove(d.begin(), d.end(), id), d.end());
    SaveConfig();
    LOGI(L"Extension %ls uninstalled (mods and importer files kept)", id.c_str());
    return true;
}

bool SetExtensionEnabled(const std::wstring& id, bool enabled, std::wstring& err) {
    if (!PathExists(ManifestPath(id))) { err = TT("ext.not_installed", L"Extension chưa được cài.", L"Extension is not installed."); return false; }
    auto& d = Cfg().extDisabled;
    d.erase(std::remove(d.begin(), d.end(), id), d.end());
    if (!enabled) d.push_back(id);
    SaveConfig();
    LOGI(L"Extension %ls %ls", id.c_str(), enabled ? L"enabled" : L"disabled");
    return true;
}

bool AddExtensionRepo(const std::wstring& repoOrUrl, std::wstring& err) {
    std::wstring repo = NormalizeRepo(repoOrUrl);
    if (repo.empty()) { err = TT("ext.bad_repo", L"Repo không hợp lệ (dạng owner/tên hoặc link GitHub).", L"Invalid repo (owner/name or GitHub link)."); return false; }
    for (auto& r : Cfg().extRepos) if (IEquals(r, repo)) return true;
    Manifest m;
    if (!FetchManifest(repo, m, err)) { LOGE(L"Add extension repo %ls: %ls", repo.c_str(), err.c_str()); return false; }
    Cfg().extRepos.push_back(repo);
    SaveConfig();
    { Guard g; LatestVersions()[m.id] = m.version; LatestJson()[m.id] = m.raw; }
    LOGI(L"Extension repo added: %ls (%ls %ls)", repo.c_str(), m.id.c_str(), m.version.c_str());
    return true;
}

} // namespace yomi
