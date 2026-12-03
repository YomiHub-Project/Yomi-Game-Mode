// Yomi-Game Mod Launcher - 0.0.9 FPS + Search catalogs (owner: Claude).
// Feature sheet "Update Apps": FPS Unlocker settings live in repo YomiHub-Project/Yomi-Game-Mod-FPS (fps.json) and the mod-search
// sources in YomiHub-Project/Yomi-Game-Mode-Search (sources.json); the app reads them like the Model Importer catalog (0.0.8):
// DataDir()\Extensions\<name>.cache (written by Refresh*) -> compiled-in fallback (catalogs_fallback.inc).
// Catalogs are data only: they never add code paths. FPS methods stay the ones implemented in fps.cpp (native / registry / dotnet);
// search keeps the per-source code in search.cpp and only takes the per-game category/domain from the catalog when the extension
// manifest leaves it empty. Target: C++17, Win32, Windows 7 SP1+.
#include "core.h"
#include <wincrypt.h>
#include "json.h"
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <cwctype>

namespace yomi {
namespace {

#include "catalogs_fallback.inc"

#define YOMI_FPS_CATALOG_URL    L"https://raw.githubusercontent.com/YomiHub-Project/Yomi-Game-Mod-FPS/main/fps.json"
#define YOMI_SEARCH_CATALOG_URL L"https://raw.githubusercontent.com/YomiHub-Project/Yomi-Game-Mode-Search/main/sources.json"

struct CatSnap {
    std::vector<FpsUnlockerInfo> fps;
    std::vector<SearchSourceInfo> sources;
    std::wstring updated, origin;   // origin: "online" | "cache" | "fallback"
    std::map<std::wstring, std::pair<std::wstring, std::wstring>> gameState;   // 0.1.0 fps.json "games": id -> (state, note)
};

std::mutex g_mx;
std::shared_ptr<const CatSnap> g_fps, g_src;

std::wstring CacheFile(const wchar_t* name) { return JoinPath(JoinPath(DataDir(), L"Extensions"), name); }

bool KeyOk(const std::wstring& s, size_t maxLen) {
    if (s.empty() || s.size() > maxLen) return false;
    for (wchar_t c : s)
        if (!((c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9') || c == L'-' || c == L'_')) return false;
    return true;
}

std::wstring Clip(std::wstring s, size_t n) { if (s.size() > n) s.resize(n); return s; }

bool ParseFps(const std::string& text, CatSnap& out, std::wstring& err) {
    JVal root;
    if (!ParseJson(text, root) || root.type != JVal::Obj) { err = L"fps.json: not JSON"; return false; }
    auto sc = root.get("schema");
    if (!sc || sc->type != JVal::Num || (int)sc->num != 1) { err = L"fps.json: unsupported schema"; return false; }
    auto arr = root.get("unlockers");
    if (!arr || arr->type != JVal::Arr) { err = L"fps.json: missing unlockers"; return false; }
    out.updated = Clip(root.wstr("updated"), 32);
    for (auto& v : arr->arr) {
        if (v.type != JVal::Obj || out.fps.size() >= 64) continue;
        FpsUnlockerInfo f;
        f.id = v.wstr("id");
        if (!KeyOk(f.id, 40)) { err = L"fps.json: invalid id"; return false; }
        if (auto g = v.get("games"); g && g->type == JVal::Arr)
            for (auto& x : g->arr) if (x.type == JVal::Str) {
                std::wstring gid = Utf8ToW(x.str);
                if (KeyOk(gid, 24)) { if (!f.games.empty()) f.games += L","; f.games += gid; }
            }
        f.name = Clip(v.wstr("name"), 120); f.author = Clip(v.wstr("author"), 120); f.repo = Clip(v.wstr("repo"), 120);
        f.method = v.wstr("method"); f.license = Clip(v.wstr("license"), 40); f.note = Clip(v.wstr("note"), 600);
        if (f.method != L"native" && f.method != L"registry" && f.method != L"dotnet") { err = L"fps.json: unknown method " + f.method; return false; }
        if (f.games.empty() || f.name.empty()) { err = L"fps.json: entry without games/name"; return false; }
        out.fps.push_back(std::move(f));
    }
    if (out.fps.empty()) { err = L"fps.json: empty"; return false; }
    // 0.1.0: "games": {"<id>": {"state": "unlocker|ingame|unsupported", "vi": "...", "en": "..."}} - status for every game (0.0.9 ignores it)
    if (auto g = root.get("games"); g && g->type == JVal::Obj) {
        for (auto& kv : g->obj) {
            std::wstring id = Utf8ToW(kv.first);
            if (!KeyOk(id, 24) || kv.second.type != JVal::Obj || out.gameState.size() >= 64) continue;
            std::wstring st = kv.second.wstr("state");
            if (st != L"unlocker" && st != L"ingame" && st != L"unsupported") continue;
            out.gameState[id] = { st, Clip(kv.second.wstr(Cfg().lang == 1 ? "en" : "vi"), 300) };
        }
    }
    return true;
}

bool ParseSources(const std::string& text, CatSnap& out, std::wstring& err) {
    JVal root;
    if (!ParseJson(text, root) || root.type != JVal::Obj) { err = L"sources.json: not JSON"; return false; }
    auto sc = root.get("schema");
    if (!sc || sc->type != JVal::Num || (int)sc->num != 1) { err = L"sources.json: unsupported schema"; return false; }
    auto arr = root.get("sources");
    if (!arr || arr->type != JVal::Arr) { err = L"sources.json: missing sources"; return false; }
    out.updated = Clip(root.wstr("updated"), 32);
    for (auto& v : arr->arr) {
        if (v.type != JVal::Obj || out.sources.size() >= 64) continue;
        SearchSourceInfo s;
        s.id = v.wstr("id");
        if (!KeyOk(s.id, 32)) { err = L"sources.json: invalid id"; return false; }
        s.name = Clip(v.wstr("name"), 60); s.url = v.wstr("url"); s.type = v.wstr("type");
        if (!IStartsWith(s.url, L"https://")) { err = L"sources.json: url must be https"; return false; }
        if (auto k = v.get("apiKeyRequired"); k && k->type == JVal::Bool) s.apiKeyRequired = k->b;
        if (auto k = v.get("nsfw"); k && k->type == JVal::Bool) s.nsfw = k->b;
        if (auto g = v.get("games"); g && g->type == JVal::Obj) {
            for (auto& kv : g->obj) {
                std::wstring gid = Utf8ToW(kv.first), val;
                if (!KeyOk(gid, 24)) continue;
                if (kv.second.type == JVal::Num && kv.second.num > 0 && kv.second.num < 1e9) val = std::to_wstring((long long)kv.second.num);
                else if (kv.second.type == JVal::Str) val = Utf8ToW(kv.second.str);
                if (!KeyOk(val, 64)) continue;   // digits / domain-like keys only
                s.games[gid] = val;
            }
        }
        out.sources.push_back(std::move(s));
    }
    if (out.sources.empty()) { err = L"sources.json: empty"; return false; }
    return true;
}

// kind 0 = fps, 1 = search
std::shared_ptr<const CatSnap> LoadInitial(int kind) {
    auto s = std::make_shared<CatSnap>();
    std::wstring err;
    std::string raw;
    const wchar_t* cache = kind == 0 ? L"fps.cache" : L"sources.cache";
    if (ReadFileBytes(CacheFile(cache), raw) && (kind == 0 ? ParseFps(raw, *s, err) : ParseSources(raw, *s, err))) {
        s->origin = L"cache";
        return s;
    }
    s = std::make_shared<CatSnap>();
    std::string fb = kind == 0 ? kFpsCatalogFallback : kSearchCatalogFallback;
    if (kind == 0 ? ParseFps(fb, *s, err) : ParseSources(fb, *s, err)) s->origin = L"fallback";
    else LOGE(L"Catalog fallback (%d) invalid: %ls", kind, err.c_str());
    return s;
}

std::shared_ptr<const CatSnap> Get(int kind) {
    std::lock_guard<std::mutex> lk(g_mx);
    auto& p = kind == 0 ? g_fps : g_src;
    if (!p) p = LoadInitial(kind);
    return p;
}

bool Refresh(int kind, std::wstring& err) {
    err.clear();
    std::string raw;
    if (!HttpGetString(kind == 0 ? YOMI_FPS_CATALOG_URL : YOMI_SEARCH_CATALOG_URL, raw, err)) {
        if (err.empty()) err = T("err.network");
        LOGW(L"%ls catalog download failed: %ls", kind == 0 ? L"FPS" : L"Search", err.c_str());
        return false;
    }
    auto s = std::make_shared<CatSnap>();
    if (!(kind == 0 ? ParseFps(raw, *s, err) : ParseSources(raw, *s, err))) {
        LOGW(L"%ls catalog rejected: %ls", kind == 0 ? L"FPS" : L"Search", err.c_str());
        return false;
    }
    s->origin = L"online";
    EnsureDir(JoinPath(DataDir(), L"Extensions"));
    std::wstring file = CacheFile(kind == 0 ? L"fps.cache" : L"sources.cache"), tmp = file + L".part";
    if (WriteFileBytes(tmp, raw)) MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING);
    {
        std::lock_guard<std::mutex> lk(g_mx);
        (kind == 0 ? g_fps : g_src) = s;
    }
    LOGI(L"%ls catalog updated: %u entries (%ls)", kind == 0 ? L"FPS" : L"Search",
         (unsigned)(kind == 0 ? s->fps.size() : s->sources.size()), s->updated.c_str());
    return true;
}

}  // namespace

std::vector<FpsUnlockerInfo> FpsCatalog() { return Get(0)->fps; }
std::vector<SearchSourceInfo> SearchCatalog() { return Get(1)->sources; }
std::wstring FpsCatalogOrigin() { return Get(0)->origin; }
std::wstring SearchCatalogOrigin() { return Get(1)->origin; }
bool RefreshFpsCatalog(std::wstring& err) { return Refresh(0, err); }
bool RefreshSearchCatalog(std::wstring& err) { return Refresh(1, err); }

std::wstring SearchCatalogGameKey(const wchar_t* sourceId, const wchar_t* gameId) {
    if (!sourceId || !gameId) return L"";
    auto s = Get(1);
    for (const auto& src : s->sources) {
        if (!IEquals(src.id, sourceId)) continue;
        auto it = src.games.find(gameId);
        return it == src.games.end() ? L"" : it->second;
    }
    return L"";
}

std::wstring FpsCatalogSummary() {
    auto s = Get(0);
    // 0.1.0 QA fix #5 (Claude): the Settings label is one line -> per-game status first (all games), unlocker repos after.
    std::wstring unl, ing, uns;
    auto add = [](std::wstring& t, std::wstring id) { for (auto& c : id) c = (wchar_t)towupper(c); t += (t.empty() ? L"" : L"/") + id; };
    for (const auto& kv : s->gameState) {
        if (kv.second.first == L"unlocker") add(unl, kv.first);
        else if (kv.second.first == L"ingame") add(ing, kv.first);
        else if (kv.second.first == L"unsupported") add(uns, kv.first);
    }
    std::wstring o;
    if (!s->gameState.empty()) {
        o = std::to_wstring(s->gameState.size()) + TT("cat.fps_games", L" game — Bộ mở khoá: ", L" games — Unlocker: ") + unl;
        if (!ing.empty()) o += TT("cat.fps_ingame2", L" · Tuỳ chọn trong game: ", L" · In-game setting: ") + ing;
        if (!uns.empty()) o += TT("cat.fps_unsupported2", L" · Không hỗ trợ (anti-cheat): ", L" · Not supported (anti-cheat): ") + uns;
        o += L" · ";
    }
    for (const auto& f : s->fps) {
        std::wstring games = f.games;
        for (auto& c : games) c = (c == L',') ? L'/' : (wchar_t)towupper(c);
        o += games + L": " + f.repo + L" (" + f.method + L", " + f.license + L"); ";
    }
    const wchar_t* org = s->origin == L"online" ? TT("cat.online", L"trực tuyến", L"online")
                       : s->origin == L"cache" ? TT("cat.cache", L"bộ nhớ đệm", L"cache") : TT("cat.fallback", L"tích hợp sẵn", L"built-in");
    return std::wstring(L"[") + org + (s->updated.empty() ? L"" : L", " + s->updated) + L"] " + o;
}

void StartupCatalogRefresh() {
    std::thread([] {
        std::wstring e1, e2;
        RefreshFpsCatalog(e1);
        RefreshSearchCatalog(e2);
        std::wstring e3; RefreshExternalTools(e3);   // 0.0.9 Yomi-Game-Mod-Fix tools.json
    }).detach();
}

// ---------------------------------------------------------------- selftest (offline: fallback + validation only)
int SelftestCatalogs(std::vector<std::wstring>& lines) {
    int fails = 0;
    auto check = [&](bool ok, const wchar_t* what) {
        lines.push_back(std::wstring(ok ? L"[PASS] v9 " : L"[FAIL] v9 ") + what);
        if (!ok) ++fails;
    };
    CatSnap a, b; std::wstring err;
    bool okF = ParseFps(kFpsCatalogFallback, a, err);
    check(okF && a.fps.size() >= 3, L"fps catalog fallback parses (>= 3 unlockers)");
    bool giNative = false, honkai = false;
    for (auto& f : a.fps) {
        if (f.method == L"native" && f.games.find(L"gi") != std::wstring::npos) giNative = true;
        if (f.method == L"registry" && f.games.find(L"hsr") != std::wstring::npos) honkai = true;
    }
    check(giNative && honkai, L"fps catalog: GI native + HSR/HI3 registry present");
    bool okS = ParseSources(kSearchCatalogFallback, b, err);
    check(okS && b.sources.size() == 15, L"search catalog fallback parses (15 sources)");
    bool gbGi = false;
    for (auto& s : b.sources) if (s.id == L"gamebanana") { auto it = s.games.find(L"gi"); gbGi = it != s.games.end() && it->second == L"8552"; }
    check(gbGi, L"search catalog: gamebanana gi -> 8552");
    CatSnap c;
    check(!ParseFps(R"({"schema":2,"unlockers":[]})", c, err) && !ParseFps(R"({"schema":1,"unlockers":[{"id":"x","games":["gi"],"name":"n","method":"inject"}]})", c, err),
          L"fps catalog rejects schema 2 and unknown method");
    CatSnap d;
    check(!ParseSources(R"({"schema":1,"sources":[{"id":"x","name":"X","url":"http://x.example","type":"web"}]})", d, err),
          L"search catalog rejects non-https url");
    return fails;
}

// ---------------------------------------------------------------- 0.0.9: external mod-fix tools (repo Yomi-Game-Mod-Fix, tools.json)
// Some GameBanana fix tools only work when started INSIDE the mod folder (they scan os.getcwd()): GamingFix, HSR 2.0 Fix, 4.1/7.2
// updaters. The app downloads the exe from the Yomi-Game-Mod-Fix GitHub Release listed in tools.json, checks SHA-256, backs the mod
// folder up, then starts the tool with the mod folder as working directory. Nothing is downloaded from other hosts.
#define YOMI_EXTTOOLS_CATALOG_URL L"https://raw.githubusercontent.com/YomiHub-Project/Yomi-Game-Mod-Fix/main/tools.json"
namespace {
std::mutex g_extMx;
std::shared_ptr<const std::vector<ExternalToolInfo>> g_ext;
std::wstring g_extOrigin = L"none";

bool HexOk(const std::wstring& h) {
    if (h.size() != 64) return false;
    for (wchar_t c : h) if (!((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f'))) return false;
    return true;
}
bool SafeFile(const std::wstring& n) {
    return !n.empty() && n.size() <= 120 && n.find_first_of(L"\\/:*?\"<>|") == std::wstring::npos && n != L"." && n != L"..";
}
bool ParseExtTools(const std::string& text, std::vector<ExternalToolInfo>& out, std::wstring& err) {
    JVal root;
    if (!ParseJson(text, root) || root.type != JVal::Obj) { err = L"tools.json: not JSON"; return false; }
    auto sc = root.get("schema");
    if (!sc || sc->type != JVal::Num || (int)sc->num != 1) { err = L"tools.json: unsupported schema"; return false; }
    auto arr = root.get("tools");
    if (!arr || arr->type != JVal::Arr) { err = L"tools.json: missing tools"; return false; }
    for (auto& v : arr->arr) {
        if (v.type != JVal::Obj || out.size() >= 64) continue;
        ExternalToolInfo t;
        t.id = v.wstr("id");
        if (!KeyOk(t.id, 40)) { err = L"tools.json: invalid id"; return false; }
        if (auto g = v.get("games"); g && g->type == JVal::Arr)
            for (auto& x : g->arr) if (x.type == JVal::Str) {
                std::wstring gid = Utf8ToW(x.str);
                if (KeyOk(gid, 24)) { if (!t.games.empty()) t.games += L","; t.games += gid; }
            }
        auto loc = [&](const char* k, const char* lang) -> std::wstring {
            auto x = v.get(k);
            if (!x) return L"";
            if (x->type == JVal::Str) return Utf8ToW(x->str);
            if (x->type == JVal::Obj) return x->wstr(lang);
            return L"";
        };
        t.nameVi = Clip(loc("name", "vi"), 120); t.nameEn = Clip(loc("name", "en"), 120);
        if (t.nameEn.empty()) t.nameEn = t.nameVi;
        if (t.nameVi.empty()) t.nameVi = t.nameEn;
        t.noteVi = Clip(loc("note", "vi"), 600); t.noteEn = Clip(loc("note", "en"), 600);
        t.author = Clip(v.wstr("author"), 120); t.source = Clip(v.wstr("source"), 300); t.license = Clip(v.wstr("license"), 60);
        t.url = v.wstr("url"); t.sha256 = v.wstr("sha256"); t.exe = v.wstr("exe"); t.args = Clip(v.wstr("args"), 200);
        for (auto& c : t.sha256) c = (wchar_t)towlower(c);
        if (auto b = v.get("archive"); b && b->type == JVal::Bool) t.archive = b->b;
        if (auto b = v.get("runInModFolder"); b && b->type == JVal::Bool) t.runInModFolder = b->b;
        if (auto b = v.get("console"); b && b->type == JVal::Bool) t.console = b->b;
        if (!IStartsWith(t.url, L"https://github.com/YomiHub-Project/")) { err = L"tools.json: url must be a YomiHub-Project GitHub release"; return false; }
        if (!HexOk(t.sha256)) { err = L"tools.json: invalid sha256 for " + t.id; return false; }
        if (!SafeFile(t.exe) || !IEquals(t.exe.size() > 4 ? t.exe.substr(t.exe.size() - 4) : L"", L".exe")) { err = L"tools.json: invalid exe for " + t.id; return false; }
        if (t.args.find_first_of(L"&|<>^%") != std::wstring::npos) { err = L"tools.json: invalid args for " + t.id; return false; }
        if (t.games.empty() || t.nameEn.empty()) { err = L"tools.json: entry without games/name"; return false; }
        out.push_back(std::move(t));
    }
    return true;
}
std::shared_ptr<const std::vector<ExternalToolInfo>> GetExt() {
    std::lock_guard<std::mutex> lk(g_extMx);
    if (!g_ext) {
        auto v = std::make_shared<std::vector<ExternalToolInfo>>();
        std::string raw; std::wstring err;
        if (ReadFileBytes(CacheFile(L"exttools.cache"), raw) && ParseExtTools(raw, *v, err)) g_extOrigin = L"cache";
        else { v->clear(); g_extOrigin = L"none"; }
        g_ext = v;
    }
    return g_ext;
}
bool Sha256FileHex(const std::wstring& path, std::wstring& hex) {
    hex.clear();
    HCRYPTPROV prov = 0; HCRYPTHASH hh = 0;
    if (!CryptAcquireContextW(&prov, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) return false;
    bool ok = false;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f != INVALID_HANDLE_VALUE && CryptCreateHash(prov, CALG_SHA_256, 0, 0, &hh)) {
        std::vector<BYTE> buf(1 << 16); DWORD got = 0; ok = true;
        while (ReadFile(f, buf.data(), (DWORD)buf.size(), &got, nullptr) && got) if (!CryptHashData(hh, buf.data(), got, 0)) { ok = false; break; }
        BYTE dig[32]; DWORD dl = 32;
        if (ok && CryptGetHashParam(hh, HP_HASHVAL, dig, &dl, 0) && dl == 32) {
            static const wchar_t* hx = L"0123456789abcdef";
            for (DWORD i = 0; i < 32; ++i) { hex += hx[dig[i] >> 4]; hex += hx[dig[i] & 15]; }
        } else ok = false;
        CryptDestroyHash(hh);
    }
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    CryptReleaseContext(prov, 0);
    return ok && hex.size() == 64;
}
}  // namespace

bool RefreshExternalTools(std::wstring& err) {
    err.clear();
    std::string raw;
    if (!HttpGetString(YOMI_EXTTOOLS_CATALOG_URL, raw, err)) { LOGW(L"External tools catalog download failed: %ls", err.c_str()); return false; }
    auto v = std::make_shared<std::vector<ExternalToolInfo>>();
    if (!ParseExtTools(raw, *v, err)) { LOGW(L"External tools catalog rejected: %ls", err.c_str()); return false; }
    EnsureDir(JoinPath(DataDir(), L"Extensions"));
    std::wstring file = CacheFile(L"exttools.cache"), tmp = file + L".part";
    if (WriteFileBytes(tmp, raw)) MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING);
    { std::lock_guard<std::mutex> lk(g_extMx); g_ext = v; g_extOrigin = L"online"; }
    LOGI(L"External tools catalog updated: %u tools", (unsigned)v->size());
    return true;
}

std::vector<ExternalToolInfo> ExternalToolsFor(const GameDef& g) {
    std::vector<ExternalToolInfo> out;
    if (!g.id) return out;
    for (const auto& t : *GetExt()) {
        std::wstring list = L"," + t.games + L",";
        if (list.find(L"," + std::wstring(g.id) + L",") != std::wstring::npos) out.push_back(t);
    }
    return out;
}

bool RunExternalTool(const ExternalToolInfo& t, const std::wstring& modDir, std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    err.clear();
    if (modDir.empty() || !IsDir(modDir)) { err = T("err.not_found"); return false; }
    std::wstring dir = JoinPath(JoinPath(JoinPath(DataDir(), L"Tools"), L"External"), t.id);
    std::wstring exe = JoinPath(dir, t.exe), hex;
    EnsureDir(dir);
    // 1. download (or reuse a verified copy)
    bool have = PathExists(exe) && (t.archive || (Sha256FileHex(exe, hex) && hex == t.sha256));
    if (have && t.archive) have = PathExists(JoinPath(dir, L".sha256")) && [&]{ std::string r; return ReadFileBytes(JoinPath(dir, L".sha256"), r) && r == WToUtf8(t.sha256); }();
    if (!have) {
        std::wstring dl = JoinPath(TempDir(), L"yomi_ext_" + t.id + (t.archive ? L".zip" : L".exe"));
        EnsureDir(TempDir());
        if (progress) progress(5, TT("ext.downloading", L"Đang tải công cụ…", L"Downloading tool…"));
        if (!HttpDownloadFile(t.url, dl, err, [&](ULONGLONG done, ULONGLONG total) { if (progress && total) progress(5 + (int)(done * 60 / total), t.nameEn); })) {
            LOGE(L"External tool %ls download failed: %ls", t.id.c_str(), err.c_str()); return false;
        }
        if (!Sha256FileHex(dl, hex) || hex != t.sha256) {
            DeleteFileW(dl.c_str());
            err = TT("ext.bad_hash", L"Tệp tải về không khớp SHA-256 trong danh mục — đã huỷ.", L"Downloaded file does not match the catalog SHA-256 - cancelled.");
            LOGE(L"External tool %ls: SHA-256 mismatch (%ls)", t.id.c_str(), hex.c_str()); return false;
        }
        if (t.archive) {
            if (!ExtractArchive(dl, dir, err)) { DeleteFileW(dl.c_str()); return false; }
            DeleteFileW(dl.c_str());
            WriteFileBytes(JoinPath(dir, L".sha256"), WToUtf8(t.sha256));
            if (!PathExists(exe)) { err = L"exe not found in archive: " + t.exe; return false; }
        } else {
            DeleteFileW(exe.c_str());
            if (!MoveFileExW(dl.c_str(), exe.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) { err = T("err.access_denied"); return false; }
        }
        LOGI(L"External tool %ls ready: %ls (sha256 %ls)", t.id.c_str(), exe.c_str(), t.sha256.c_str());
    }
    // 2. back the mod folder up (the tools edit files in place)
    if (progress) progress(70, TT("ext.backup", L"Đang sao lưu thư mục mod…", L"Backing up the mod folder…"));
    std::wstring stamp = NowStamp();
    for (auto& c : stamp) if (c == L':' || c == L' ') c = L'-';
    std::wstring bak = JoinPath(JoinPath(JoinPath(DataDir(), L"Backups"), L"ExternalTools"), FileNameOf(modDir) + L"_" + t.id + L"_" + stamp);
    EnsureDir(ParentOf(bak));
    if (!CopyDirRecursive(modDir, bak)) { err = TT("ext.backup_failed", L"Không sao lưu được thư mục mod — đã huỷ.", L"Could not back up the mod folder - cancelled."); return false; }
    LOGI(L"External tool %ls: backup %ls", t.id.c_str(), bak.c_str());
    // 3. start it with the mod folder as working directory
    if (progress) progress(90, TT("ext.starting", L"Đang chạy công cụ trong thư mục mod…", L"Starting the tool in the mod folder…"));
    std::wstring cmd = L"\"" + exe + L"\"" + (t.args.empty() ? L"" : L" " + t.args);
    std::vector<wchar_t> cl(cmd.begin(), cmd.end()); cl.push_back(0);
    STARTUPINFOW si{ sizeof(si) }; PROCESS_INFORMATION pi{};
    DWORD flags = t.console ? CREATE_NEW_CONSOLE : 0;
    std::wstring cwd = t.runInModFolder ? modDir : dir;
    if (!CreateProcessW(exe.c_str(), cl.data(), nullptr, nullptr, FALSE, flags, nullptr, cwd.c_str(), &si, &pi)) {
        DWORD e = GetLastError();
        err = L"CreateProcess failed (" + std::to_wstring(e) + L")";
        if (e == ERROR_ELEVATION_REQUIRED) err = TT("ext.needs_admin", L"Công cụ cần quyền quản trị — hãy chạy launcher bằng quyền admin.", L"The tool needs administrator rights - run the launcher as administrator.");
        LOGE(L"External tool %ls: %ls", t.id.c_str(), err.c_str()); return false;
    }
    LOGI(L"External tool %ls started (pid %lu) in %ls", t.id.c_str(), pi.dwProcessId, cwd.c_str());
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    if (progress) progress(100, bak);
    err = bak;   // caller shows the backup folder
    return true;
}

int SelftestExternalTools(std::vector<std::wstring>& lines) {
    int fails = 0;
    auto check = [&](bool ok, const wchar_t* what) { lines.push_back(std::wstring(ok ? L"[PASS] v9 " : L"[FAIL] v9 ") + what); if (!ok) ++fails; };
    std::vector<ExternalToolInfo> v; std::wstring err;
    const std::string good = R"({"schema":1,"tools":[{"id":"gamingfix","games":["gi"],"name":{"vi":"GamingFix","en":"GamingFix"},"author":"Gustav0",
        "url":"https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix/releases/download/t/GamingFix.exe","sha256":"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef",
        "exe":"GamingFix.exe","runInModFolder":true,"console":true}]})";
    check(ParseExtTools(good, v, err) && v.size() == 1 && v[0].runInModFolder && v[0].games == L"gi", L"tools.json: valid entry parsed");
    std::vector<ExternalToolInfo> w;
    std::string badHost = good; badHost.replace(badHost.find("https://github.com/YomiHub-Project/"), 35, "https://evil.example.com/xxxxxxxxx/");
    std::string badExe = good; badExe.replace(badExe.find("\"exe\":\"GamingFix.exe\""), 21, "\"exe\":\"..\\\\x.bat\"   ");
    check(!ParseExtTools(badHost, w, err) && !ParseExtTools(badExe, w, err), L"tools.json: rejects foreign host and unsafe exe name");
    std::wstring tmp = JoinPath(TempDir(), L"selftest_v9_sha.txt"), hex;
    EnsureDir(TempDir()); WriteFileBytes(tmp, "abc");
    check(Sha256FileHex(tmp, hex) && hex == L"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", L"SHA-256 (CryptoAPI) of \"abc\"");
    DeleteFileW(tmp.c_str());
    return fails;
}

}  // namespace yomi
