// extensions.cpp - game extensions (owner: Claude). 0.0.2
// Model borrowed from Aniyomi / Mangayomi / Nekoyomi: every game is an installable "extension" described by a
// small JSON manifest (extension.json) published in its own GitHub repo.
// 0.0.5 (sheet "Update" line 16/30): NOTHING is compiled in any more. The catalog comes from extension index websites
// (Cfg().extIndexes, default YOMI_EXT_INDEX_URL = Yomi-Website/game-mod/extensions.json) and from GitHub repos the user added.
// The last downloaded catalog is cached in DataDir()\Extensions\catalog.json so the list still shows offline.
#include "core.h"
#include "json.h"
#include "ui.h"
#include <deque>
#include <algorithm>
#include <thread>

namespace yomi {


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
                 exeNames, process, folderHints, pakSubdir, nexus, assetRoot,
                 icon, launchArgs, contentNoteVi, contentNoteEn, modrinth, thunderstore, webSources,   // 0.0.5
                 assetWrap, toolLinks;                                                                                // 0.0.9
    int assetRootUp = 0;                                                                                 // 0.0.9
    InjectMode inject = InjectMode::Hook;
    ModType modType = ModType::Migoto;   // 0.0.4
    bool exeAny = false;                 // 0.0.4
    COLORREF accent = RGB(0x4F, 0x7C, 0xF0);
    bool xxmi = false, fps = false;
    int gb = 0, cf = 0;
    bool singlePlayerOnly = false, fomod = false;   // 0.0.5
    int steamAppId = 0, workshop = 0;               // 0.0.5
    std::vector<HashFix> hashFixes;                 // 0.0.5
    std::vector<ExtFile> files;                     // 0.1.0 schema 2 "files" (content store)
    std::wstring codeRepo, codeCommit;              // 0.1.0 schema 2 "code" (source of the game-specific code)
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
    if (auto s = root.get("schema"); s && s->type == JVal::Num && s->num > 2) { err = L"extension.json: unsupported schema"; return false; }   // 0.1.0: schema 2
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
    // 0.0.9: "assetRootUp": 0..3, "assetWrap": [{"match":"mod*","prefix":"mods"}, {"match":"*","prefix":"{mod}"}]
    if (auto x = root.get("assetRootUp"); x && x->type == JVal::Num) m.assetRootUp = (int)x->num;
    if (auto a = root.get("assetWrap"); a && a->type == JVal::Arr) {
        for (auto& v : a->arr) {
            if (v.type != JVal::Obj) continue;
            std::wstring pat = v.wstr("match"), pre = v.wstr("prefix");
            bool okPat = !pat.empty() && pat.size() <= 64 && pat.find_first_of(L"\\/:\"<>|=") == std::wstring::npos;
            bool okPre = pre == L"{mod}" || (SafeName(pre) && pre.find(L'=') == std::wstring::npos);
            if (!okPat || !okPre || m.assetWrap.size() > 1024) { err = L"extension.json: invalid assetWrap"; return false; }
            if (!m.assetWrap.empty()) m.assetWrap += L"|";
            m.assetWrap += pat + L"=" + pre;
        }
    }
    if (m.importer.empty() && m.modType == ModType::Asset) m.importer = L"NONE";
    m.accent = ParseColor(root.wstr("accent"), m.accent);
    m.pakSubdir = root.wstr("pakSubdir");
    if (auto s = root.get("search"); s && s->type == JVal::Obj) {
        if (auto g = s->get("gamebanana"); g && g->type == JVal::Num) m.gb = (int)g->num;
        if (auto c = s->get("curseforge"); c && c->type == JVal::Num) m.cf = (int)c->num;
        m.nexus = s->wstr("nexus");
        // 0.0.5
        m.modrinth = s->wstr("modrinth");
        m.thunderstore = s->wstr("thunderstore");
        if (auto w = s->get("steamWorkshop"); w && w->type == JVal::Num) m.workshop = (int)w->num;
        bool okWeb = true;
        m.webSources = JoinArr(s->get("web"), okWeb);
        if (!okWeb) m.webSources.clear();
    }
    // 0.0.5 fields (all optional)
    m.icon = root.wstr("icon");
    if (!m.icon.empty() && !IStartsWith(m.icon, L"https://")) m.icon.clear();   // https only
    m.launchArgs = root.wstr("launchArgs");
    if (m.launchArgs.size() > 512) m.launchArgs.resize(512);
    m.contentNoteVi = Local(root.get("contentNote"), "vi");
    m.contentNoteEn = Local(root.get("contentNote"), "en");
    if (auto x = root.get("singlePlayerOnly"); x && x->type == JVal::Bool) m.singlePlayerOnly = x->b;
    if (auto x = root.get("fomod"); x && x->type == JVal::Bool) m.fomod = x->b;
    if (auto a = root.get("steamAppIds"); a && a->type == JVal::Arr)
        for (auto& v : a->arr) if (v.type == JVal::Num && v.num > 0) { m.steamAppId = (int)v.num; break; }
    if (auto a = root.get("hashFixes"); a && a->type == JVal::Arr) {
        for (auto& v : a->arr) {
            if (v.type != JVal::Obj) continue;
            HashFix f; f.oldHash = v.wstr("old"); f.newHash = v.wstr("new"); f.note = v.wstr("note");
            auto hex8 = [](const std::wstring& h) {
                if (h.size() != 8) return false;
                for (wchar_t c : h) if (!iswxdigit(c)) return false;
                return true;
            };
            if (hex8(f.oldHash) && hex8(f.newHash) && m.hashFixes.size() < 20000) m.hashFixes.push_back(f);
        }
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
    // 0.0.9: "toolLinks": [{"name": "Script Merger" | {"vi":..,"en":..}, "url": "https://..."}] (max 8, https only)
    if (auto a = root.get("toolLinks"); a && a->type == JVal::Arr) {
        int cnt = 0;
        for (auto& v : a->arr) {
            if (v.type != JVal::Obj || ++cnt > 8) continue;
            std::wstring nm = Local(v.get("name"), Cfg().lang == 0 ? "vi" : "en");
            if (nm.empty()) nm = Local(v.get("name"), "en");
            std::wstring url = v.wstr("url");
            if (nm.empty() || nm.size() > 80 || !IStartsWith(url, L"https://") || url.size() > 400 ||
                nm.find_first_of(L"\t\n") != std::wstring::npos || url.find_first_of(L"\t\n \"") != std::wstring::npos) continue;
            if (!m.toolLinks.empty()) m.toolLinks += L"\n";
            m.toolLinks += nm + L"\t" + url;
        }
    }
    // 0.1.0 schema 2: "files": [{path, sha256, size, url, role}] -> content store (extstore.cpp); "code": {repo, commit}
    if (auto a = root.get("files"); a && a->type == JVal::Arr) {
        for (auto& v : a->arr) {
            if (v.type != JVal::Obj) continue;
            ExtFile f; f.path = v.wstr("path"); f.sha256 = v.wstr("sha256"); f.url = v.wstr("url"); f.role = v.wstr("role");
            if (auto z = v.get("size"); z && z->type == JVal::Num && z->num >= 0) f.size = (ULONGLONG)z->num;
            for (auto& c : f.sha256) c = (wchar_t)towlower(c);
            bool hexOk = f.sha256.size() == 64 && f.sha256.find_first_not_of(L"0123456789abcdef") == std::wstring::npos;
            bool pathOk = !f.path.empty() && f.path.size() <= 200 && f.path.find(L"..") == std::wstring::npos && f.path.find(L':') == std::wstring::npos &&
                          f.path[0] != L'/' && f.path[0] != L'\\' && f.path.find_first_of(L"*?\"<>|") == std::wstring::npos;
            if (!hexOk || !pathOk || !IStartsWith(f.url, L"https://") || f.role.size() > 16 || m.files.size() >= 512) {
                err = L"extension.json: invalid files[] entry " + f.path; return false;
            }
            m.files.push_back(f);
        }
    }
    if (auto c = root.get("code"); c && c->type == JVal::Obj) { m.codeRepo = c->wstr("repo"); m.codeCommit = c->wstr("commit"); }
    if (m.assetRootUp < 0 || m.assetRootUp > 3) { err = L"extension.json: assetRootUp must be 0..3"; return false; }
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
    g.assetRootUp = m.assetRootUp;             // 0.0.9
    g.assetWrap = InternOrNull(m.assetWrap);
    g.toolLinks = InternOrNull(m.toolLinks);
    g.contentNoteVi = InternOrNull(m.contentNoteVi);   // 0.0.9
    g.contentNoteEn = InternOrNull(m.contentNoteEn);
    // 0.0.5
    g.iconUrl = InternOrNull(m.icon);
    g.defaultLaunchArgs = InternOrNull(m.launchArgs);
    g.singlePlayerOnly = m.singlePlayerOnly;
    g.fomod = m.fomod;
    g.steamAppId = m.steamAppId;
    g.modrinthQuery = InternOrNull(m.modrinth);
    g.thunderstoreCommunity = InternOrNull(m.thunderstore);
    g.workshopAppId = m.workshop;
    g.webSources = InternOrNull(m.webSources);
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

// 0.0.5: id -> official repo (strings only, no manifests). Used for sorting, the "official" label and the removed marker.
struct OfficialExt { const wchar_t* id; const wchar_t* repo; };
static const OfficialExt kOfficial[] = {
    { L"gi",   L"YomiHub-Project/Genshin-Impact-Mod-Tool-Yomi" },       { L"hi3",  L"YomiHub-Project/Honkai-Impact-Mod-Tool-Yomi" },
    { L"hsr",  L"YomiHub-Project/Honkai-Star-Rail-Mod-Tool-Yomi" },     { L"wuwa", L"YomiHub-Project/Wuthering-Waves-Mod-Tool-Yomi" },
    { L"zzz",  L"YomiHub-Project/Zenless-Zone-Zero-Mod-Tool-Yomi" },    { L"ef",   L"YomiHub-Project/Arknight-Endfield-Mod-Tool-Yomi" },
    { L"tof",  L"YomiHub-Project/Tower-Of-Fantasy-Mod-Tool-Yomi" },     { L"ba",   L"YomiHub-Project/Blue-Archive-Mod-Tool-Yomi" },
    { L"pgr",  L"YomiHub-Project/Punishing-Gray-Raven-Mod-Tool-Yomi" }, { L"ag",   L"YomiHub-Project/Aether-Gazer-Mod-Tool-Yomi" },
    { L"sds",  L"YomiHub-Project/The-Seven-Deadly-Sins-Mod-Tool-Yomi" },{ L"gta5", L"YomiHub-Project/Grand-Theft-Auto-V-Mod-Tool-Yomi" },
};
static int OfficialRank(const std::wstring& id) {
    int n = (int)(sizeof(kOfficial) / sizeof(kOfficial[0]));
    for (int i = 0; i < n; ++i) if (id == kOfficial[i].id) return i;
    return n;
}
static std::wstring OfficialRepoOf(const std::wstring& id) {
    for (auto& o : kOfficial) if (id == o.id) return o.repo;
    return L"";
}

static std::wstring NormalizeRepo(std::wstring s);
static void StartupCatalogAndIcons();   // 0.0.5 QA fix #8
// ---------------------------------------------------------------- catalog (extension index websites)
struct CatalogEntry {
    std::wstring id, repo, version, nameVi, nameEn, iconUrl, manifestUrl, index, descVi, descEn, noteVi, noteEn;   // 0.0.5 QA: + desc/note
    bool nsfw = false;
};
static std::vector<CatalogEntry>& Catalog() { static std::vector<CatalogEntry> c; return c; }
static bool g_catalogLoaded = false;
std::wstring ExtensionsDir() { return JoinPath(DataDir(), L"Extensions"); }
static std::wstring ManifestPath(const std::wstring& id) { return JoinPath(ExtensionsDir(), id + L".json"); }
static std::wstring RemovedMarker(const std::wstring& id) { return JoinPath(ExtensionsDir(), id + L".removed"); }

static bool IsDisabled(const std::wstring& id) {
    for (auto& d : Cfg().extDisabled) if (d == id) return true;
    return false;
}

static std::wstring CatalogCachePath() { return JoinPath(ExtensionsDir(), L"catalog.cache"); }   // not *.json (not a manifest)
static std::wstring IconPath(const std::wstring& id) { return JoinPath(JoinPath(JoinPath(DataDir(), L"Icons"), L"ext"), id + L".png"); }

// URL helpers for index files: relative "icons/gi.png" is resolved against the index URL's folder.
static std::wstring ResolveUrl(const std::wstring& base, const std::wstring& rel) {
    if (rel.empty()) return L"";
    if (IStartsWith(rel, L"https://")) return rel;
    if (rel.find(L"://") != std::wstring::npos || rel.find(L"..") != std::wstring::npos) return L"";   // http:, file:, traversal
    size_t slash = base.rfind(L'/');
    if (slash == std::wstring::npos) return L"";
    return base.substr(0, slash + 1) + (rel[0] == L'/' ? rel.substr(1) : rel);
}
static std::wstring NormalizeIndexUrl(std::wstring u) {
    while (!u.empty() && iswspace(u.back())) u.pop_back();
    while (!u.empty() && iswspace(u.front())) u.erase(u.begin());
    if (IStartsWith(u, L"http://")) u = L"https://" + u.substr(7);
    if (!IStartsWith(u, L"https://") || u.size() > 1000 || u.find_first_of(L" \"<>|") != std::wstring::npos) return L"";
    size_t q = u.find_first_of(L"?#");
    std::wstring path = q == std::wstring::npos ? u : u.substr(0, q);
    if (path.size() < 5 || !IEquals(path.substr(path.size() - 5), L".json")) {
        if (path.back() != L'/') path += L'/';
        path += L"extensions.json";
        u = path;
    }
    return u;
}
static bool ParseIndex(const std::string& text, const std::wstring& indexUrl, std::vector<CatalogEntry>& out, std::wstring& err) {
    JVal root;
    if (!ParseJson(text, root) || root.type != JVal::Obj) { err = L"extensions.json: invalid JSON"; return false; }
    if (auto s = root.get("schema"); s && s->type == JVal::Num && s->num > 1) { err = L"extensions.json: unsupported schema"; return false; }
    auto arr = root.get("extensions");
    if (!arr || arr->type != JVal::Arr) { err = L"extensions.json: missing \"extensions\""; return false; }
    for (auto& v : arr->arr) {
        if (v.type != JVal::Obj) continue;
        CatalogEntry e;
        e.id = v.wstr("id");
        if (!ValidId(e.id)) continue;
        e.repo = NormalizeRepo(v.wstr("repo"));
        e.version = v.wstr("version");
        e.nameVi = Local(v.get("name"), "vi"); e.nameEn = Local(v.get("name"), "en");
        if (e.nameEn.empty()) e.nameEn = e.nameVi.empty() ? e.id : e.nameVi;
        if (e.nameVi.empty()) e.nameVi = e.nameEn;
        e.descVi = Local(v.get("description"), "vi"); e.descEn = Local(v.get("description"), "en");   // 0.0.5 QA fix #2
        e.noteVi = Local(v.get("contentNote"), "vi"); e.noteEn = Local(v.get("contentNote"), "en");
        e.iconUrl = ResolveUrl(indexUrl, v.wstr("icon"));
        e.manifestUrl = ResolveUrl(indexUrl, v.wstr("manifest"));
        if (e.manifestUrl.empty() && !e.repo.empty())
            e.manifestUrl = L"https://raw.githubusercontent.com/" + e.repo + L"/main/extension.json";
        if (e.manifestUrl.empty()) continue;
        if (auto n = v.get("nsfw"); n && n->type == JVal::Bool) e.nsfw = n->b;
        e.index = indexUrl;
        out.push_back(e);
    }
    return true;
}
// Cache format: one index per block "#index <url>\n<json>\n#end\n" (UTF-8).
static void SaveCatalogCache(const std::vector<std::pair<std::wstring, std::string>>& blocks) {
    std::string o;
    for (auto& b : blocks) o += "#index " + WToUtf8(b.first) + "\n" + b.second + "\n#end\n";
    EnsureDir(ExtensionsDir());
    WriteFileBytes(CatalogCachePath(), o);
}
static void LoadCatalogCache() {
    if (g_catalogLoaded) return;
    g_catalogLoaded = true;
    std::string all;
    if (!ReadFileBytes(CatalogCachePath(), all)) return;
    size_t pos = 0;
    std::vector<CatalogEntry> c;
    while ((pos = all.find("#index ", pos)) != std::string::npos) {
        size_t nl = all.find('\n', pos); if (nl == std::string::npos) break;
        std::wstring url = Utf8ToW(all.substr(pos + 7, nl - pos - 7));
        size_t end = all.find("\n#end\n", nl); if (end == std::string::npos) break;
        std::wstring e;
        ParseIndex(all.substr(nl + 1, end - nl - 1), url, c, e);
        pos = end + 6;
    }
    Catalog().swap(c);
}
static const CatalogEntry* CatalogFind(const std::wstring& id) {
    for (auto& e : Catalog()) if (e.id == id) return &e;
    return nullptr;
}
// Downloads the logo (PNG/JPG/BMP/ICO; the official site serves PNG) to DataDir()\Icons\ext\<id>.png. Best effort.
static void DownloadExtensionIcon(const std::wstring& id, const std::wstring& url) {
    if (url.empty() || !IStartsWith(url, L"https://")) return;
    std::wstring dir = ParentOf(IconPath(id)), tmp = IconPath(id) + L".part", err;
    EnsureDir(dir);
    if (!HttpDownloadFile(url, tmp, err)) { LOGW(L"Extension %ls icon: %ls", id.c_str(), err.c_str()); return; }
    WIN32_FILE_ATTRIBUTE_DATA fa{};
    bool sizeOk = GetFileAttributesExW(tmp.c_str(), GetFileExInfoStandard, &fa) && fa.nFileSizeHigh == 0 && fa.nFileSizeLow <= 512 * 1024;
    if (!sizeOk) { DeleteFileW(tmp.c_str()); LOGW(L"Extension %ls icon too large", id.c_str()); return; }
    MoveFileExW(tmp.c_str(), IconPath(id).c_str(), MOVEFILE_REPLACE_EXISTING);
    // no ClearGameIconCache() here: this runs on worker threads; games.cpp keys the cache by path + mtime instead
}
std::wstring ExtensionIconPath(const std::wstring& id) {   // games.cpp
    std::wstring p = IconPath(id);
    return PathExists(p) ? p : L"";
}

std::wstring ExtensionGuideUrl() {
    std::wstring local = JoinPath(JoinPath(ExeDir(), L"docs"), L"EXTENSION_GUIDE.html");
    if (PathExists(local)) return local;
    return YOMI_REPO_URL L"/blob/main/docs/EXTENSION_GUIDE.md";
}

// selftest (0.0.5): manifests come from the repo's extensions\ folder, never from the exe.
static bool g_selftestExt = false;
static std::wstring SelftestExtDir() {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::wstring dir;
    bool st = false;
    for (int i = 1; argv && i < argc; ++i) {
        if (IEquals(argv[i], L"--selftest")) st = true;
        if (IEquals(argv[i], L"--ext-dir") && i + 1 < argc) dir = argv[i + 1];
    }
    if (argv) LocalFree(argv);
    if (!st) return L"";
    if (dir.empty()) {
        const wchar_t* cands[] = { L"extensions", L"..\\extensions", L"..\\..\\extensions" };
        for (auto c : cands) { std::wstring p = JoinPath(ExeDir(), c); if (IsDir(p)) { dir = p; break; } }
    }
    return dir;
}
void SelftestInstallTestExtensions() {
    std::wstring dir = SelftestExtDir();
    EnsureDir(ExtensionsDir());
    int n = 0;
    if (!dir.empty()) {
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(JoinPath(dir, L"*.json").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                std::string text; Manifest m; std::wstring err;
                if (!ReadFileBytes(JoinPath(dir, fd.cFileName), text) || !ParseManifest(text, m, err)) continue;
                if (WriteFileBytes(ManifestPath(m.id), text)) ++n;
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        LOGI(L"Selftest: %d extension manifests installed from %ls", n, dir.c_str());
    } else {
        std::wstring err;
        InstallAllFromCatalog(nullptr, err);
        LOGI(L"Selftest: extensions installed from the catalog website (%ls)", err.empty() ? L"ok" : err.c_str());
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
    auto rank = [](const std::wstring& id) { return OfficialRank(id); };
    std::sort(out.begin(), out.end(), [&](const Manifest& a, const Manifest& b) {
        int ra = rank(a.id), rb = rank(b.id);
        return ra != rb ? ra < rb : a.id < b.id;
    });
    return out;
}

static void BuildGames() {
    if (!g_selftestExt) {
        g_selftestExt = true;
        if (!SelftestExtDir().empty() || [](){ int c=0; LPWSTR* a=CommandLineToArgvW(GetCommandLineW(), &c); bool st=false;
                for (int i=1;a&&i<c;++i) if (IEquals(a[i], L"--selftest")) st=true; if (a) LocalFree(a); return st; }())
            SelftestInstallTestExtensions();
    }
    auto inst = LoadInstalled();
    std::vector<GameDef> v;
    for (auto& m : inst) if (!IsDisabled(m.id)) v.push_back(ToGameDef(m));
    GamesVec().swap(v);
    g_loaded = true;
    StartupCatalogAndIcons();                // 0.0.5 QA fix #8 (background, once)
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

// ---------------------------------------------------------------- catalog: GitHub repos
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

// Downloads a manifest from a direct URL (catalog entries). https only, <= 256 KB.
static bool FetchManifestUrl(const std::wstring& url, Manifest& m, std::wstring& err) {
    std::string body;
    if (!IStartsWith(url, L"https://")) { err = L"manifest URL must be https"; return false; }
    if (!HttpGetString(url, body, err)) return false;
    if (body.size() > 256 * 1024) { err = L"extension.json too large"; return false; }
    return ParseManifest(body, m, err);
}

std::wstring ExtensionStatusText(const ExtensionInfo& e) {
    if (!e.installed)
        return std::wstring(TT("ext.st_not_installed", L"Chưa cài", L"Not installed")) +
               (e.latestVersion.empty() ? L"" : L" · " + e.latestVersion);
    if (!e.enabled) {   // 0.0.4 ROADMAP #19: a disabled extension must say so even when an update exists
        std::wstring s = TT("ext.st_disabled", L"Đã tắt", L"Disabled");
        s += L" · " + e.version;
        if (e.updateAvailable) s += std::wstring(L" · ") + TT("ext.st_has_update", L"có bản", L"update") + L" " + e.latestVersion;
        return s;
    }
    if (e.updateAvailable)
        return std::wstring(TT("ext.st_update", L"Có bản cập nhật", L"Update available")) + L" " + e.version + L" → " + e.latestVersion;
    return std::wstring(TT("ext.st_installed", L"Đã cài", L"Installed")) + L" · " + e.version;
}

std::vector<ExtensionInfo> ListExtensions() {
    std::vector<ExtensionInfo> out;
    auto inst = LoadInstalled();
    auto add = [&](const ExtensionInfo& e) {
        for (auto& x : out) if (!e.id.empty() && x.id == e.id) return;
        out.push_back(e);
    };
    Guard g;
    LoadCatalogCache();
    for (auto& m : inst) {
        ExtensionInfo e;
        e.id = m.id; e.nameVi = m.nameVi; e.nameEn = m.nameEn; e.version = m.version;
        e.repo = m.repo.empty() ? OfficialRepoOf(m.id) : m.repo;
        e.description = Cfg().lang == 1 ? m.descEn : m.descVi;
        e.nsfwNote = Cfg().lang == 1 ? m.contentNoteEn : m.contentNoteVi;
        e.installed = true; e.enabled = !IsDisabled(m.id);
        const CatalogEntry* c = CatalogFind(m.id);
        e.builtin = !OfficialRepoOf(m.id).empty() || (c && IEquals(c->index, YOMI_EXT_INDEX_URL));
        if (c) e.catalog = c->index;
        e.iconPath = ExtensionIconPath(m.id);
        auto it = LatestVersions().find(m.id);
        std::wstring latest = it != LatestVersions().end() ? it->second : (c ? c->version : L"");
        if (!latest.empty()) { e.latestVersion = latest; e.updateAvailable = CompareVersions(latest, m.version) > 0; }
        add(e);
    }
    for (auto& c : Catalog()) {               // listed by a catalog website, not installed
        if (c.nsfw && !Cfg().showNsfw) continue;
        ExtensionInfo e;
        e.id = c.id; e.nameVi = c.nameVi; e.nameEn = c.nameEn; e.repo = c.repo; e.catalog = c.index;
        e.builtin = IEquals(c.index, YOMI_EXT_INDEX_URL);
        e.description = Cfg().lang == 1 ? (c.descEn.empty() ? c.descVi : c.descEn) : (c.descVi.empty() ? c.descEn : c.descVi);
        e.nsfwNote = Cfg().lang == 1 ? c.noteEn : c.noteVi;
        auto it = LatestVersions().find(c.id);
        e.latestVersion = it != LatestVersions().end() ? it->second : c.version;
        e.iconPath = ExtensionIconPath(c.id);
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

// Downloads every index of Cfg().extIndexes (official one first, fallback mirror for it) -> Catalog() + cache.
static bool RefreshIndexes(int& okCount, std::wstring& firstErr) {
    std::vector<CatalogEntry> all;
    std::vector<std::pair<std::wstring, std::string>> blocks;
    okCount = 0;
    std::vector<std::wstring> idx = Cfg().extIndexes;
    if (idx.empty()) idx.push_back(YOMI_EXT_INDEX_URL);
    for (auto& url : idx) {
        std::string body; std::wstring e;
        bool got = HttpGetString(url, body, e);
        if (!got && IEquals(url, YOMI_EXT_INDEX_URL)) got = HttpGetString(YOMI_EXT_INDEX_FALLBACK, body, e);
        if (got && body.size() > 1024 * 1024) { got = false; e = L"extensions.json too large"; }
        std::vector<CatalogEntry> part;
        if (got && ParseIndex(body, url, part, e)) {
            for (auto& c : part) {
                bool dup = false;
                for (auto& x : all) if (x.id == c.id) dup = true;   // first index wins (official first)
                if (!dup) all.push_back(c);
            }
            blocks.push_back({ url, body });
            ++okCount;
        } else {
            LOGW(L"Extension index %ls: %ls", url.c_str(), e.c_str());
            if (firstErr.empty()) firstErr = url + L": " + e;
        }
    }
    if (okCount > 0) {
        Guard g;
        Catalog().swap(all);
        g_catalogLoaded = true;
        SaveCatalogCache(blocks);
    }
    return okCount > 0;
}

// 0.0.5 QA fix #8 (chủ dự án 00:00 "Theme tối lỗi hết logo icon"): users upgrading from <= 0.0.4 have manifests without "icon"
// (seeded from the old built-in copy) and never downloaded a logo -> sidebar showed letter badges. Download every missing logo
// from the catalog entry (or the manifest "icon") and repaint. Called after each catalog refresh and once at startup.
static void BackfillExtensionIcons() {
    int got = 0;
    for (auto& m : LoadInstalled()) {
        if (!ExtensionIconPath(m.id).empty()) continue;
        std::wstring url;
        { Guard g; if (const CatalogEntry* c = CatalogFind(m.id)) url = c->iconUrl; }
        if (url.empty()) url = m.icon;
        if (url.empty()) continue;
        DownloadExtensionIcon(m.id, url);
        if (!ExtensionIconPath(m.id).empty()) ++got;
    }
    if (got > 0) {
        LOGI(L"Extension icons backfilled: %d", got);
        if (HWND mw = MainWindow()) {   // repaint sidebar + pages with the new logos (QA: WM_YOMI_THEME alone did not repaint the sidebar)
            PostMessageW(mw, WM_YOMI_THEME, 0, 0);
            RedrawWindow(mw, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
        }
    }
}
static void StartupCatalogAndIcons() {
    static bool started = false;
    if (started) return;
    started = true;
    if (wcsstr(GetCommandLineW(), L"--selftest")) return;
    std::thread([]() {
        Sleep(1500);                         // let the main window appear first
        int ok = 0; std::wstring e;
        RefreshIndexes(ok, e);               // fresh catalog (versions + logos); offline -> cached catalog is used
        if (ok == 0) LoadCatalogCache();
        BackfillExtensionIcons();
    }).detach();
}

bool RefreshExtensionCatalog(std::wstring& err) {
    int okIdx = 0; std::wstring idxErr;
    RefreshIndexes(okIdx, idxErr);
    BackfillExtensionIcons();                // 0.0.5 QA fix #8
    std::vector<std::wstring> repos;
    for (auto& m : LoadInstalled()) {          // installed ones not covered by a catalog: ask their repo
        if (CatalogFind(m.id)) continue;
        if (!m.repo.empty()) repos.push_back(m.repo);
    }
    for (auto& r : Cfg().extRepos) repos.push_back(r);
    std::sort(repos.begin(), repos.end());
    repos.erase(std::unique(repos.begin(), repos.end(), [](const std::wstring& a, const std::wstring& b) { return IEquals(a, b); }), repos.end());
    int ok = 0; std::wstring firstErr = idxErr;
    {
        Guard g;
        for (auto& c : Catalog()) LatestVersions()[c.id] = c.version;
    }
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
    LOGI(L"Extension catalog refreshed: %d index(es), %zu catalog entries, %d/%zu repos", okIdx, Catalog().size(), ok, repos.size());
    if (okIdx == 0 && ok == 0) { err = firstErr.empty() ? L"offline" : firstErr; return false; }
    // 0.0.5: optional automatic update of installed extensions
    if (Cfg().extAutoUpdate) {
        for (auto& e : ListExtensions()) {
            if (!e.installed || !e.updateAvailable) continue;
            std::wstring ue;
            if (InstallExtension(e.repo.empty() ? e.id : e.repo, nullptr, ue)) LOGI(L"Extension %ls auto-updated", e.id.c_str());
            else LOGW(L"Extension %ls auto-update: %ls", e.id.c_str(), ue.c_str());
        }
    }
    return true;
}

static bool StoreManifest(Manifest& m, const std::wstring& repo, std::wstring& err) {
    EnsureDir(ExtensionsDir());
    std::string raw = m.raw;
    if (m.repo.empty()) m.repo = repo;
    if (!repo.empty()) {   // keep the repo it came from inside the stored manifest
        JVal root;
        if (ParseJson(raw, root) && !root.get("repo")) {
            size_t brace = raw.find('{');
            if (brace != std::string::npos) raw.insert(brace + 1, "\"repo\":\"" + WToUtf8(repo) + "\",");
        }
    }
    if (!WriteFileBytes(ManifestPath(m.id), raw)) { err = L"Cannot write " + ManifestPath(m.id); LOGE(L"%ls", err.c_str()); return false; }
    DeleteFileW(RemovedMarker(m.id).c_str());
    { Guard g; LatestVersions()[m.id] = m.version; }
    return true;
}

// repoOrUrl: catalog id ("gi"), GitHub "owner/name" / URL, or a direct https manifest URL ending in .json.
bool InstallExtension(const std::wstring& repoOrUrl, std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    Manifest m;
    std::wstring repo, iconUrl, src = repoOrUrl;
    if (progress) progress(10, repoOrUrl);
    LoadCatalogCache();
    const CatalogEntry* c = ValidId(repoOrUrl) ? CatalogFind(repoOrUrl) : nullptr;
    if (!c) for (auto& x : Catalog()) if (!x.repo.empty() && IEquals(x.repo, NormalizeRepo(repoOrUrl))) { c = &x; break; }
    std::wstring fe;
    if (c) {
        repo = c->repo; iconUrl = c->iconUrl;
        if (!FetchManifestUrl(c->manifestUrl, m, fe) && (repo.empty() || !FetchManifest(repo, m, fe))) {
            err = fe; LOGE(L"Install extension %ls failed: %ls", repoOrUrl.c_str(), fe.c_str()); return false;
        }
    } else if (IStartsWith(repoOrUrl, L"https://") && repoOrUrl.size() > 5 &&
               IEquals(repoOrUrl.substr(repoOrUrl.size() - 5), L".json") && NormalizeRepo(repoOrUrl).empty()) {
        if (!FetchManifestUrl(repoOrUrl, m, fe)) { err = fe; LOGE(L"Install extension %ls failed: %ls", repoOrUrl.c_str(), fe.c_str()); return false; }
        repo = NormalizeRepo(m.repo);
    } else {
        repo = NormalizeRepo(repoOrUrl);
        if (repo.empty()) {
            err = TT("ext.bad_repo", L"Repo không hợp lệ (dạng owner/tên, link GitHub hoặc link extension.json).",
                     L"Invalid repo (owner/name, GitHub link or extension.json link).");
            return false;
        }
        if (!FetchManifest(repo, m, fe)) { err = fe; LOGE(L"Install extension %ls failed: %ls", repo.c_str(), fe.c_str()); return false; }
    }
    if (progress) progress(40, m.nameEn);
    // 0.1.0: package files go through the content store first (dedup by SHA-256); manifest is stored only when all files are ok
    if (!m.files.empty()) {
        auto sub = [&](int pct, const std::wstring& name) { if (progress) progress(40 + pct / 5, name); };
        if (!ExtInstallFiles(m.id, m.files, sub, err)) { LOGE(L"Install extension %ls files: %ls", m.id.c_str(), err.c_str()); return false; }
    } else {
        DeleteFileW(JoinPath(ExtensionsDir(), m.id + L".files").c_str());   // downgrade to schema 1: drop the old index
    }
    if (progress) progress(60, m.nameEn);
    if (!StoreManifest(m, repo, err)) return false;
    ExtStoreGc();   // objects only used by the previous version of this extension
    if (iconUrl.empty()) iconUrl = m.icon;
    if (progress) progress(80, m.nameEn);
    DownloadExtensionIcon(m.id, iconUrl);
    LOGI(L"Extension %ls %ls installed from %ls", m.id.c_str(), m.version.c_str(), (repo.empty() ? src : repo).c_str());
    if (progress) progress(100, m.nameEn);
    return true;
}

bool InstallAllFromCatalog(std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    int okIdx = 0; std::wstring idxErr;
    if (!RefreshIndexes(okIdx, idxErr)) { LoadCatalogCache(); if (Catalog().empty()) { err = idxErr; return false; } }
    std::vector<CatalogEntry> todo;
    {
        Guard g;
        for (auto& c : Catalog())
            if (IEquals(c.index, YOMI_EXT_INDEX_URL) && !c.nsfw && !PathExists(ManifestPath(c.id)) && !PathExists(RemovedMarker(c.id)))
                todo.push_back(c);
    }
    int done = 0, fails = 0;
    for (auto& c : todo) {
        if (progress) progress((int)(done * 100 / (todo.empty() ? 1 : todo.size())), Cfg().lang == 1 ? c.nameEn : c.nameVi);
        std::wstring e;
        if (!InstallExtension(c.id, nullptr, e)) { ++fails; if (err.empty()) err = c.id + L": " + e; }
        ++done;
    }
    if (progress) progress(100, L"");
    LOGI(L"Install all from catalog: %d installed, %d failed", done - fails, fails);
    return fails == 0;
}

bool UninstallExtension(const std::wstring& id, std::wstring& err) {
    if (!ValidId(id)) { err = L"invalid id"; return false; }
    if (!PathExists(ManifestPath(id))) { err = TT("ext.not_installed", L"Extension chưa được cài.", L"Extension is not installed."); return false; }
    if (!DeleteFileW(ManifestPath(id).c_str())) { err = L"Cannot delete " + ManifestPath(id); LOGE(L"%ls", err.c_str()); return false; }
    WriteFileBytes(RemovedMarker(id), "removed by user\n");   // "Install all" will not bring it back
    DeleteFileW(JoinPath(ExtensionsDir(), id + L".files").c_str());   // 0.1.0: drop the file index, then free unshared store objects
    ExtStoreGc();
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
    // 0.0.5: one box for both: a website / index URL or a GitHub repo
    std::wstring repo = NormalizeRepo(repoOrUrl);
    if (repo.empty() && IStartsWith(repoOrUrl, L"http")) return AddExtensionIndex(repoOrUrl, err);
    if (repo.empty()) { err = TT("ext.bad_repo", L"Repo không hợp lệ (dạng owner/tên, link GitHub hoặc link website).", L"Invalid repo (owner/name, GitHub link or website link)."); return false; }
    for (auto& r : Cfg().extRepos) if (IEquals(r, repo)) return true;
    Manifest m;
    if (!FetchManifest(repo, m, err)) { LOGE(L"Add extension repo %ls: %ls", repo.c_str(), err.c_str()); return false; }
    Cfg().extRepos.push_back(repo);
    SaveConfig();
    { Guard g; LatestVersions()[m.id] = m.version; LatestJson()[m.id] = m.raw; }
    LOGI(L"Extension repo added: %ls (%ls %ls)", repo.c_str(), m.id.c_str(), m.version.c_str());
    return true;
}

bool AddExtensionIndex(const std::wstring& urlIn, std::wstring& err) {
    std::wstring url = NormalizeIndexUrl(urlIn);
    if (url.empty()) { err = TT("ext.bad_index", L"Link website không hợp lệ (cần https://…/extensions.json hoặc thư mục website).", L"Invalid website link (needs https://…/extensions.json or a site folder)."); return false; }
    for (auto& r : Cfg().extIndexes) if (IEquals(r, url)) return true;
    std::string body; std::vector<CatalogEntry> part;
    if (!HttpGetString(url, body, err)) { LOGE(L"Add extension index %ls: %ls", url.c_str(), err.c_str()); return false; }
    if (!ParseIndex(body, url, part, err)) { LOGE(L"Add extension index %ls: %ls", url.c_str(), err.c_str()); return false; }
    if (part.empty()) { err = TT("ext.index_empty", L"Website không liệt kê extension nào.", L"The website lists no extensions."); return false; }
    Cfg().extIndexes.push_back(url);
    SaveConfig();
    {
        Guard g;
        for (auto& c : part) { bool dup = false; for (auto& x : Catalog()) if (x.id == c.id) dup = true; if (!dup) Catalog().push_back(c); }
    }
    LOGI(L"Extension index added: %ls (%zu extensions)", url.c_str(), part.size());
    return true;
}

bool RemoveExtensionIndex(const std::wstring& url, std::wstring& err) {
    if (IEquals(url, YOMI_EXT_INDEX_URL)) { err = TT("ext.index_default", L"Không thể xoá kho extension chính thức.", L"The official extension catalog cannot be removed."); return false; }
    auto& v = Cfg().extIndexes;
    size_t before = v.size();
    v.erase(std::remove_if(v.begin(), v.end(), [&](const std::wstring& x) { return IEquals(x, url); }), v.end());
    if (v.size() == before) { err = L"not found"; return false; }
    SaveConfig();
    { Guard g; auto& c = Catalog(); c.erase(std::remove_if(c.begin(), c.end(), [&](const CatalogEntry& e) { return IEquals(e.index, url); }), c.end()); }
    LOGI(L"Extension index removed: %ls", url.c_str());
    return true;
}

// ---------------------------------------------------------------- 0.0.9 selftest (Claude)
// The Witcher 3 (assetRootUp + assetWrap mods/dlc), League of Legends (cslol-manager installed\<mod>), toolLinks, validation.
int SelftestV9(std::vector<std::wstring>& lines) {
    int fails = 0;
    auto check = [&](bool ok, const wchar_t* what) {
        lines.push_back(std::wstring(ok ? L"[PASS] v9 " : L"[FAIL] v9 ") + what);
        if (!ok) ++fails;
    };
    check(CompareVersions(YOMI_VERSION, L"0.0.9") >= 0, L"YOMI_VERSION >= 0.0.9");
    const std::string w3 = R"J({"schema":1,"id":"w3","version":"1.0.0","name":{"vi":"The Witcher 3","en":"The Witcher 3"},
        "minAppVersion":"0.0.9","modType":"asset","assetRoot":"","assetRootUp":2,
        "assetWrap":[{"match":"mod*","prefix":"mods"},{"match":"dlc*","prefix":"dlc"}],"importer":"NONE",
        "exe":["witcher3.exe"],"process":"witcher3.exe","folderHints":["The Witcher 3"],"inject":"none","fomod":true,
        "toolLinks":[{"name":{"vi":"Script Merger","en":"Script Merger"},"url":"https://github.com/AnotherSymbiote/WitcherScriptMerger/releases"},
                     {"name":"bad","url":"http://insecure.example"}],
        "search":{"nexus":"witcher3","web":["moddb","modworkshop"]}})J";
    const std::string lol = R"J({"schema":1,"id":"lol","version":"1.0.0","name":"League of Legends","minAppVersion":"0.0.9",
        "modType":"asset","assetRoot":"installed","assetWrap":[{"match":"*","prefix":"{mod}"}],"importer":"NONE",
        "exe":["cslol-manager.exe"],"process":"League of Legends.exe","folderHints":["cslol-manager"],"inject":"none",
        "search":{"nexus":"leagueoflegends","web":["runeforge"]}})J";
    Manifest mw, ml; std::wstring err;
    bool okW = ParseManifest(w3, mw, err), okL = ParseManifest(lol, ml, err);
    check(okW && mw.assetRootUp == 2 && mw.assetWrap == L"mod*=mods|dlc*=dlc" && mw.modType == ModType::Asset, L"w3 manifest: assetRootUp 2 + assetWrap mods/dlc");
    check(okW && mw.toolLinks.find(L"Script Merger\thttps://github.com/AnotherSymbiote/") == 0 && mw.toolLinks.find(L"insecure") == std::wstring::npos,
          L"toolLinks: https kept, http dropped");
    check(okL && ml.assetRoot == L"installed" && ml.assetWrap == L"*={mod}", L"lol manifest: installed + {mod} wrap");
    {
        Manifest bad;
        std::string b1 = w3; size_t k = b1.find("\"assetRootUp\":2"); b1.replace(k, 15, "\"assetRootUp\":7");
        std::string b2 = lol; size_t q = b2.find("{mod}"); b2.replace(q, 5, "..\\\\x");
        bool r1 = ParseManifest(b1, bad, err), r2 = ParseManifest(b2, bad, err);
        check(!r1 && !r2, L"reject assetRootUp 7 and unsafe assetWrap prefix");
    }
    GameDef gw = ToGameDef(mw), gl = ToGameDef(ml);
    gw.id = L"selftest_v9_w3"; gl.id = L"selftest_v9_lol";
    std::wstring root = JoinPath(TempDir(), L"selftest_v9_" + std::to_wstring(GetTickCount64()));
    EnsureDir(JoinPath(root, L"game\\bin\\x64"));
    std::wstring prevW = StateOf(gw).exePath, prevL = StateOf(gl).exePath;
    StateOf(gw).exePath = JoinPath(root, L"game\\bin\\x64\\witcher3.exe");
    StateOf(gl).exePath = JoinPath(root, L"cslol\\cslol-manager.exe");
    check(IEquals(AssetTargetDir(gw), JoinPath(root, L"game")), L"AssetTargetDir: witcher3.exe in bin\\x64 -> game root");
    check(IEquals(AssetTargetDir(gl), JoinPath(root, L"cslol\\installed")), L"AssetTargetDir: cslol-manager -> installed");
    // w3 wrap: modFoo -> mods\modFoo, dlcBar -> dlc\dlcBar, bin\ and an existing mods\ stay
    std::wstring m1 = JoinPath(root, L"w3mod");
    EnsureDir(JoinPath(m1, L"modFoo\\content")); WriteFileBytes(JoinPath(m1, L"modFoo\\content\\a.txt"), "a");
    EnsureDir(JoinPath(m1, L"dlcBar")); WriteFileBytes(JoinPath(m1, L"dlcBar\\b.txt"), "b");
    EnsureDir(JoinPath(m1, L"bin\\config")); WriteFileBytes(JoinPath(m1, L"bin\\config\\c.xml"), "c");
    EnsureDir(JoinPath(m1, L"mods\\modOld")); WriteFileBytes(JoinPath(m1, L"mods\\modOld\\d.txt"), "d");
    int mv = ApplyAssetWrap(gw, m1, L"w3mod");
    check(mv == 2 && PathExists(JoinPath(m1, L"mods\\modFoo\\content\\a.txt")) && PathExists(JoinPath(m1, L"dlc\\dlcBar\\b.txt")) &&
          PathExists(JoinPath(m1, L"bin\\config\\c.xml")) && PathExists(JoinPath(m1, L"mods\\modOld\\d.txt")),
          L"ApplyAssetWrap w3: modFoo->mods, dlcBar->dlc, bin + mods kept");
    check(AssetWrapMatches(gw, L"modFoo", false) && !AssetWrapMatches(gw, L"mods", false) && !AssetWrapMatches(gw, L"bin", false),
          L"AssetWrapMatches: modFoo yes, mods/bin no");
    // lol wrap: META + WAD -> <mod>\META, <mod>\WAD; second run does nothing
    std::wstring m2 = JoinPath(root, L"Ahri Skin");
    EnsureDir(JoinPath(m2, L"META")); WriteFileBytes(JoinPath(m2, L"META\\info.json"), "{}");
    EnsureDir(JoinPath(m2, L"WAD")); WriteFileBytes(JoinPath(m2, L"WAD\\x.wad.client"), "w");
    int mv2 = ApplyAssetWrap(gl, m2, L"Ahri Skin");
    int mv3 = ApplyAssetWrap(gl, m2, L"Ahri Skin");
    check(mv2 == 2 && mv3 == 0 && PathExists(JoinPath(m2, L"Ahri Skin\\META\\info.json")) && PathExists(JoinPath(m2, L"Ahri Skin\\WAD\\x.wad.client")),
          L"ApplyAssetWrap lol: META/WAD wrapped once into <mod>\\");
    check(IsArchiveFile(L"skin.fantome"), L".fantome recognised as archive");
    (void)prevW; (void)prevL;
    Cfg().games.erase(gw.id); Cfg().games.erase(gl.id);   // selftest ids must not reach config.ini
    DeleteDirRecursive(root);
    return fails;
}

// 0.1.0: schema 2 manifests (files[] + code{}) and the content store
int SelftestV10(std::vector<std::wstring>& lines) {
    int fails = 0;
    auto check = [&](bool ok, const wchar_t* what) {
        lines.push_back(std::wstring(ok ? L"[PASS] v10 " : L"[FAIL] v10 ") + what);
        if (!ok) ++fails;
    };
    check(CompareVersions(YOMI_VERSION, L"0.1.0") >= 0, L"YOMI_VERSION >= 0.1.0");
    const std::string base = R"J({"schema":2,"id":"zz","version":"1.1.0","name":"Test","minAppVersion":"0.1.0","importer":"GIMI",
        "exe":["Test.exe"],"process":"Test.exe","folderHints":["Test"],"inject":"hook",
        "code":{"repo":"YomiHub-Project/Genshin-Impact-Mod-Tool-Yomi","commit":"0123456789abcdef0123456789abcdef01234567"},
        "files":[)J";
    const std::string good = base + R"J({"path":"data/hashdb.json","sha256":"AB0000000000000000000000000000000000000000000000000000000000000c","size":12,
        "url":"https://raw.githubusercontent.com/YomiHub-Project/x/main/data/hashdb.json","role":"hashdb"}]})J";
    Manifest m; std::wstring err;
    bool ok = ParseManifest(good, m, err);
    check(ok && m.files.size() == 1 && m.files[0].sha256.substr(0, 2) == L"ab" && m.files[0].role == L"hashdb" && m.files[0].size == 12,
          L"schema 2 files[] parsed (sha256 lower-cased)");
    check(ok && m.codeRepo == L"YomiHub-Project/Genshin-Impact-Mod-Tool-Yomi" && m.codeCommit.size() == 40, L"schema 2 code{} parsed");
    auto rejects = [&](const std::string& entry) { Manifest b; std::wstring e; return !ParseManifest(base + entry + "]}", b, e); };
    check(rejects(R"J({"path":"../x.dll","sha256":"0000000000000000000000000000000000000000000000000000000000000000","url":"https://a.b/c"})J"),
          L"files[]: ../ path rejected");
    check(rejects(R"J({"path":"x.json","sha256":"1234","url":"https://a.b/c"})J"), L"files[]: bad sha256 rejected");
    check(rejects(R"J({"path":"x.json","sha256":"0000000000000000000000000000000000000000000000000000000000000000","url":"http://a.b/c"})J"),
          L"files[]: http url rejected");
    check(rejects(R"J({"path":"C:/x.json","sha256":"0000000000000000000000000000000000000000000000000000000000000000","url":"https://a.b/c"})J"),
          L"files[]: drive path rejected");
    Manifest s3; std::wstring e3;
    check(!ParseManifest(R"J({"schema":3,"id":"zz","version":"1"})J", s3, e3), L"schema 3 rejected");
    fails += SelftestExtStore(lines);
    return fails;
}

} // namespace yomi
