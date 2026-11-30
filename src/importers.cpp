// importers.cpp - 0.0.8 Model Importer catalog (owner: Claude). SPEC docs/SPEC_0.0.8.md A.
// Source of truth: https://github.com/YomiHub-Project/Yomi-Game-Mod-Model-Importer (importers.json, schema 1).
// Snapshot order: DataDir()\Extensions\importers.cache (cache, written by RefreshImporterCatalog) -> compiled-in fallback
// (importers_fallback.inc, generated from docs/importers.json). Binary packages are always downloaded from the upstream authors'
// GitHub Releases (packages.cpp InstallOrUpdateImporter -> ResolveImporterSource); nothing is re-hosted.
#include "core.h"
#include "json.h"
#include <mutex>
#include <memory>
#include <thread>
#include <map>

namespace yomi {
namespace {

#include "importers_fallback.inc"

#define YOMI_IMPORTER_CATALOG_URL L"https://raw.githubusercontent.com/YomiHub-Project/Yomi-Game-Mod-Model-Importer/main/importers.json"

struct Snapshot {
    std::vector<ImporterDef> list;
    std::wstring updated, origin;   // origin: "cache" | "fallback" | "online"
};

std::mutex g_mx;
std::vector<std::shared_ptr<const Snapshot>> g_all;   // every snapshot ever published stays alive (refs handed out are stable)
std::shared_ptr<const Snapshot> g_cur;
std::map<std::wstring, ImporterRemoteInfo> g_remote;  // key: GameDef::id

std::wstring CachePath() { return JoinPath(JoinPath(DataDir(), L"Extensions"), L"importers.cache"); }   // not under Importers\ (per-game folders)

std::wstring Slashes(std::wstring p) {
    for (auto& c : p) if (c == L'/') c = L'\\';
    return p;
}

bool ValidId(const std::wstring& id) {
    if (id.empty() || id.size() > 16) return false;
    for (wchar_t c : id) if (!((c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9'))) return false;
    return true;
}

bool SafeRel(const std::wstring& rel) {
    return rel.find(L"..") == std::wstring::npos && rel.find(L':') == std::wstring::npos && !rel.empty() && rel[0] != L'\\';
}

// Parses a catalog. Rejects unknown schema, bad ids, missing package fields, unsafe relative paths.
bool ParseCatalog(const std::string& text, Snapshot& out, std::wstring& err) {
    JVal root;
    if (!ParseJson(text, root) || root.type != JVal::Obj) { err = L"importers.json: invalid JSON"; return false; }
    auto sch = root.get("schema");
    if (!sch || sch->type != JVal::Num || (int)sch->num != 1) { err = L"importers.json: unsupported schema"; return false; }
    out.updated = root.wstr("updated");
    bool libsDefault = false;
    (void)libsDefault;
    auto arr = root.get("importers");
    if (!arr || arr->type != JVal::Arr || arr->arr.empty()) { err = L"importers.json: no importers"; return false; }
    for (auto& v : arr->arr) {
        if (v.type != JVal::Obj) continue;
        ImporterDef d;
        d.id = v.wstr("id");
        if (!ValidId(d.id)) { err = L"importers.json: bad id"; return false; }
        d.name = v.wstr("name");
        if (auto g = v.get("games"); g && g->type == JVal::Arr)
            for (auto& x : g->arr) if (x.type == JVal::Str) d.games.push_back(Utf8ToW(x.str));
        if (auto p = v.get("package"); p && p->type == JVal::Obj) {
            d.owner = p->wstr("owner"); d.repo = p->wstr("repo"); d.assetMatch = p->wstr("asset");
        }
        if (d.owner.empty() || d.repo.empty() || d.assetMatch.empty()) { err = L"importers.json: " + d.id + L" has no package"; return false; }
        if (auto x = v.get("xxmiLibs"); x && x->type == JVal::Bool) d.usesXxmiLibs = x->b;
        d.inject = v.wstr("inject");
        if (auto ver = v.get("version"); ver && ver->type == JVal::Obj) {
            d.versionFile = Slashes(ver->wstr("file")); d.versionKey = ver->wstr("key");
            if (!d.versionFile.empty() && !SafeRel(d.versionFile)) { err = L"importers.json: unsafe path"; return false; }
        }
        if (auto r = v.get("requiredFiles"); r && r->type == JVal::Arr)
            for (auto& x : r->arr) if (x.type == JVal::Str) {
                std::wstring rel = Slashes(Utf8ToW(x.str));
                if (!SafeRel(rel)) { err = L"importers.json: unsafe path"; return false; }
                d.requiredFiles.push_back(rel);
            }
        d.author = v.wstr("author"); d.license = v.wstr("license"); d.homepage = v.wstr("homepage");
        if (!d.homepage.empty() && !IStartsWith(d.homepage, L"https://")) d.homepage.clear();
        if (auto dd = v.get("d3dxDefaults"); dd && dd->type == JVal::Obj)
            for (auto& kv : dd->obj) if (kv.second.type == JVal::Str) {
                std::wstring k = Utf8ToW(kv.first), val = Utf8ToW(kv.second.str);
                if (k.find(L'.') == std::wstring::npos || val.find(L'\n') != std::wstring::npos || val.find(L'\r') != std::wstring::npos) continue;
                d.d3dxDefaults.emplace_back(k, val);
            }
        out.list.push_back(std::move(d));
    }
    if (out.list.empty()) { err = L"importers.json: no importers"; return false; }
    return true;
}

void Publish(std::shared_ptr<const Snapshot> s) {
    std::lock_guard<std::mutex> lk(g_mx);
    g_all.push_back(s);
    g_cur = s;
}

std::shared_ptr<const Snapshot> Current() {
    {
        std::lock_guard<std::mutex> lk(g_mx);
        if (g_cur) return g_cur;
    }
    auto s = std::make_shared<Snapshot>();
    std::wstring err;
    std::string raw;
    if (ReadFileBytes(CachePath(), raw) && ParseCatalog(raw, *s, err)) {
        s->origin = L"cache";
    } else {
        *s = Snapshot();
        if (!ParseCatalog(kImporterFallback, *s, err)) LOGE(L"Importer fallback catalog invalid: %ls", err.c_str());
        s->origin = L"fallback";
    }
    std::lock_guard<std::mutex> lk(g_mx);
    if (!g_cur) { g_all.push_back(s); g_cur = s; }
    return g_cur;
}

const wchar_t* OriginText(const std::wstring& o) {
    if (o == L"online") return TT("imp.origin_online", L"vừa cập nhật", L"just updated");
    if (o == L"cache") return TT("imp.origin_cache", L"bản lưu", L"cached");
    return TT("imp.origin_fallback", L"bản tích hợp sẵn", L"built-in");
}

// d3dx.ini helpers (ASCII/UTF-8; UTF-16 files are left untouched).
bool KeyPresent(const std::vector<std::string>& lines, const std::string& sec, const std::string& key, size_t& secLine) {
    auto trim = [](std::string s) {
        size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
        return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
    };
    auto low = [](std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; };
    std::string cur; secLine = (size_t)-1;
    for (size_t i = 0; i < lines.size(); ++i) {
        std::string t = trim(lines[i]);
        if (t.size() > 2 && t[0] == '[' && t.back() == ']') {
            cur = low(trim(t.substr(1, t.size() - 2)));
            if (cur == low(sec) && secLine == (size_t)-1) secLine = i;
            continue;
        }
        if (cur != low(sec)) continue;
        std::string body = t;
        if (!body.empty() && body[0] == ';') body = trim(body.substr(1));   // a commented key counts as "the user decided"
        size_t eq = body.find('=');
        if (eq != std::string::npos && low(trim(body.substr(0, eq))) == low(key)) return true;
    }
    return false;
}

} // namespace

const std::vector<ImporterDef>& ImporterCatalog() { return Current()->list; }

const ImporterDef* FindImporterDef(const std::wstring& id) {
    for (auto& d : ImporterCatalog()) if (IEquals(d.id, id)) return &d;
    return nullptr;
}

std::wstring ImporterCatalogInfo() {
    auto s = Current();
    std::wstring r = L"schema 1 · " + (s->updated.empty() ? std::wstring(L"?") : s->updated) + L" · " +
                     std::to_wstring(s->list.size()) + L" importer · " + OriginText(s->origin);
    return r;
}

bool RefreshImporterCatalog(std::wstring& err) {
    err.clear();
    std::string raw;
    if (!HttpGetString(YOMI_IMPORTER_CATALOG_URL, raw, err)) {
        if (err.empty()) err = T("err.network");
        LOGW(L"Importer catalog download failed: %ls", err.c_str());
        return false;
    }
    auto s = std::make_shared<Snapshot>();
    if (!ParseCatalog(raw, *s, err)) { LOGW(L"Importer catalog rejected: %ls", err.c_str()); return false; }
    s->origin = L"online";
    EnsureDir(JoinPath(DataDir(), L"Extensions"));
    std::wstring tmp = CachePath() + L".part";
    if (WriteFileBytes(tmp, raw)) MoveFileExW(tmp.c_str(), CachePath().c_str(), MOVEFILE_REPLACE_EXISTING);
    Publish(s);
    LOGI(L"Importer catalog updated: %u importers (%ls)", (unsigned)s->list.size(), s->updated.c_str());
    return true;
}

void ResolveImporterSource(const GameDef& g, std::wstring& owner, std::wstring& repo, std::wstring& assetMatch, bool& usesLibs) {
    owner = g.pkgOwner ? g.pkgOwner : L"";
    repo = g.pkgRepo ? g.pkgRepo : L"";
    assetMatch = g.assetMatch ? g.assetMatch : L"";
    usesLibs = g.usesXxmiLibs;
    if (Cfg().impSource != 0 || !g.importer) return;
    const ImporterDef* d = FindImporterDef(g.importer);
    if (!d) return;
    owner = d->owner; repo = d->repo; assetMatch = d->assetMatch; usesLibs = d->usesXxmiLibs;
}

void ApplyImporterD3dxDefaults(const GameDef& g, const std::wstring& d3dxPath) {
    if (!g.importer) return;
    const ImporterDef* d = FindImporterDef(g.importer);
    if (!d || d->d3dxDefaults.empty()) return;
    std::string raw;
    if (!ReadFileBytes(d3dxPath, raw)) return;
    if (raw.size() >= 2 && (unsigned char)raw[0] == 0xFF && (unsigned char)raw[1] == 0xFE) return;   // UTF-16: leave it alone
    bool crlf = raw.find("\r\n") != std::string::npos;
    std::vector<std::string> lines;
    size_t s = 0;
    while (s <= raw.size()) {
        size_t e = raw.find('\n', s);
        if (e == std::string::npos) { if (s < raw.size()) lines.push_back(raw.substr(s)); break; }
        std::string l = raw.substr(s, e - s);
        if (!l.empty() && l.back() == '\r') l.pop_back();
        lines.push_back(l);
        s = e + 1;
    }
    int added = 0;
    for (auto& kv : d->d3dxDefaults) {
        std::string full = WToUtf8(kv.first);
        size_t dot = full.find('.');
        std::string sec = full.substr(0, dot), key = full.substr(dot + 1), val = WToUtf8(kv.second);
        size_t secLine;
        if (KeyPresent(lines, sec, key, secLine)) continue;
        std::string line = key + " = " + val;
        if (secLine == (size_t)-1) { lines.push_back(""); lines.push_back("[" + sec + "]"); lines.push_back(line); }
        else lines.insert(lines.begin() + (long)secLine + 1, line);
        ++added;
    }
    if (!added) return;
    std::string out;
    for (size_t i = 0; i < lines.size(); ++i) { out += lines[i]; out += crlf ? "\r\n" : "\n"; }
    if (WriteFileBytes(d3dxPath, out)) LOGI(L"d3dx.ini: %d catalog default(s) added for %ls", added, d->id.c_str());
}

ImporterRemoteInfo CheckImporterLatest(const GameDef& g) {
    ImporterRemoteInfo r;
    if (g.modType != ModType::Migoto || !g.importer || g.inject == InjectMode::None) { r.err = L"no importer"; return r; }
    std::wstring owner, repo, match; bool libs = false;
    ResolveImporterSource(g, owner, repo, match, libs);
    ReleaseInfo rel;
    if (!GetLatestRelease(owner, repo, rel, r.err)) { if (r.err.empty()) r.err = T("err.network"); }
    else {
        r.latest = rel.tag; r.releasePage = rel.htmlUrl;
        for (auto& a : rel.assets) {
            std::wstring n = a.name;
            if (n.size() >= match.size() && _wcsnicmp(n.c_str(), match.c_str(), match.size()) == 0) {
                r.assetName = a.name; r.url = a.url; r.size = a.size; break;
            }
        }
        r.ok = !r.latest.empty();
    }
    std::lock_guard<std::mutex> lk(g_mx);
    g_remote[g.id ? g.id : L""] = r;
    return r;
}

bool ImporterUpdateAvailable(const GameDef& g, std::wstring* latest) {
    ImporterRemoteInfo r;
    {
        std::lock_guard<std::mutex> lk(g_mx);
        auto it = g_remote.find(g.id ? g.id : L"");
        if (it == g_remote.end() || !it->second.ok) return false;
        r = it->second;
    }
    if (latest) *latest = r.latest;
    ImporterStatus st = GetImporterStatus(g);
    if (!st.installed) return false;
    // 0.0.8 QA fix: compare release tag with release tag. Core\GIMI\main.ini says "$version = 8.94" while the release is
    // "v8.9.4"; comparing those would never report v8.9.5 as newer. yomi_version.txt holds the tag written at install time.
    std::string tag;
    std::wstring local;
    if (ReadFileBytes(JoinPath(ImporterDir(g), L"yomi_version.txt"), tag)) {
        local = Utf8ToW(tag);
        while (!local.empty() && (local.back() == L'\r' || local.back() == L'\n' || local.back() == L' ')) local.pop_back();
    }
    if (local.empty()) local = st.version;
    if (local.empty()) return false;
    return CompareVersions(r.latest, local) > 0;
}

void StartupImporterCheck() {
    static bool started = false;
    if (started) return;
    started = true;
    if (wcsstr(GetCommandLineW(), L"--selftest")) return;
    if (!Cfg().impCheckOnStart) return;
    std::vector<std::wstring> ids;
    for (auto& g : Games())
        if (g.modType == ModType::Migoto && g.importer && g.inject != InjectMode::None && g.id) ids.push_back(g.id);
    std::thread([ids]() {
        Sleep(4000);   // after the extension catalog / icons worker
        if (Cfg().impSource == 0) { std::wstring e; RefreshImporterCatalog(e); }
        for (auto& id : ids) {
            const GameDef* g = FindGame(id);
            if (!g || !GetImporterStatus(*g).installed) continue;
            ImporterRemoteInfo r = CheckImporterLatest(*g);
            std::wstring latest;
            if (!r.ok) { LOGW(L"Importer check %ls: %ls", id.c_str(), r.err.c_str()); continue; }
            if (!ImporterUpdateAvailable(*g, &latest)) { LOGI(L"Importer %ls up to date (%ls)", id.c_str(), r.latest.c_str()); continue; }
            LOGI(L"Importer update available for %ls: %ls", id.c_str(), latest.c_str());
            if (Cfg().impAutoUpdate && !IsGameRunning(*g)) {
                std::wstring err;
                if (InstallOrUpdateImporter(*g, nullptr, err)) LOGI(L"Importer %ls auto-updated to %ls", id.c_str(), latest.c_str());
                else LOGW(L"Importer %ls auto-update failed: %ls", id.c_str(), err.c_str());
            }
        }
    }).detach();
}

// ---------------------------------------------------------------- selftest (0.0.8)
int SelftestImporters(std::vector<std::wstring>& lines) {
    int fails = 0;
    auto check = [&](bool ok, const wchar_t* name) {
        lines.push_back(std::wstring(ok ? L"SELFTEST PASS " : L"SELFTEST FAIL ") + name);
        if (!ok) ++fails;
    };
    Snapshot fb; std::wstring err;
    bool ok = ParseCatalog(kImporterFallback, fb, err);
    check(ok && fb.list.size() == 7, L"v8 importer fallback catalog: 7 entries");
    bool allPkg = ok;
    for (auto& d : fb.list) allPkg = allPkg && !d.owner.empty() && !d.repo.empty() && !d.assetMatch.empty() && !d.author.empty() && !d.license.empty();
    check(allPkg, L"v8 importer entries: package + author + licence");
    Snapshot bad;
    check(!ParseCatalog("{\"schema\":2,\"importers\":[]}", bad, err), L"v8 importer catalog rejects schema 2");
    bad = Snapshot();
    check(!ParseCatalog("{\"schema\":1,\"importers\":[{\"id\":\"../X\",\"package\":{\"owner\":\"a\",\"repo\":\"b\",\"asset\":\"c\"}}]}", bad, err),
          L"v8 importer catalog rejects bad id");
    bad = Snapshot();
    check(!ParseCatalog("{\"schema\":1,\"importers\":[{\"id\":\"GIMI\",\"package\":{\"owner\":\"a\",\"repo\":\"b\",\"asset\":\"c\"},"
                        "\"requiredFiles\":[\"..\\\\..\\\\evil.dll\"]}]}", bad, err), L"v8 importer catalog rejects path traversal");
    // d3dx defaults: only missing keys, commented keys respected, CRLF kept
    std::wstring tmp = JoinPath(TempDir(), L"__selftest_d3dx_v8.ini");
    EnsureDir(TempDir());
    WriteFileBytes(tmp, "[Loader]\r\ntarget = GenshinImpact.exe\r\n[Logging]\r\n;show_warnings = 1\r\n");
    Snapshot t;
    ParseCatalog("{\"schema\":1,\"importers\":[{\"id\":\"ZZTEST\",\"package\":{\"owner\":\"a\",\"repo\":\"b\",\"asset\":\"c\"},"
                 "\"d3dxDefaults\":{\"Loader.target\":\"X.exe\",\"Logging.show_warnings\":\"0\",\"Rendering.cache_shaders\":\"1\"}}]}", t, err);
    auto snapSave = Current();
    Publish(std::make_shared<Snapshot>(t));
    GameDef gd{}; gd.id = L"zztest"; gd.importer = L"ZZTEST";
    ApplyImporterD3dxDefaults(gd, tmp);
    std::string after; ReadFileBytes(tmp, after);
    check(after.find("target = GenshinImpact.exe") != std::string::npos && after.find("X.exe") == std::string::npos &&
          after.find("show_warnings = 0") == std::string::npos && after.find("[Rendering]\r\ncache_shaders = 1") != std::string::npos,
          L"v8 d3dx defaults only add missing keys");
    // source resolution follows Cfg().impSource
    GameDef gi{}; gi.id = L"gi"; gi.importer = L"GIMI"; gi.pkgOwner = L"OldOwner"; gi.pkgRepo = L"OldRepo"; gi.assetMatch = L"OLD"; gi.usesXxmiLibs = false;
    Publish(std::make_shared<Snapshot>(fb));
    int saveSrc = Cfg().impSource;
    std::wstring o, r, m; bool libs = false;
    Cfg().impSource = 0; ResolveImporterSource(gi, o, r, m, libs);
    bool a = o == L"SilentNightSound" && r == L"GIMI-Package" && m == L"GIMI-PACKAGE" && libs;
    Cfg().impSource = 1; ResolveImporterSource(gi, o, r, m, libs);
    bool b = o == L"OldOwner" && r == L"OldRepo" && m == L"OLD" && !libs;
    Cfg().impSource = saveSrc;
    check(a && b, L"v8 ResolveImporterSource follows impSource");
    Publish(snapSave);
    DeleteFileW(tmp.c_str());
    return fails;
}

} // namespace yomi
