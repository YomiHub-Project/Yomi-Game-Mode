// hashdb.cpp - character hash database (owner: Claude). 0.0.7 (SPEC docs/SPEC_0.0.7.md B/C)
// Idea: CODER-T101/genshin-mod-manager (MIT) "automatic character detection using VB hash scanning". Data: hash -> character from the
// file names of SilentNightSound / leotorrez *-Model-Importer-Assets (<Character>/<Part>-ib|vb0=<hash>.txt), HI3 skin ids
// (heqyoufree/HonkaiImpactSkinID) and 7DS names (freevps2021/The-Seven-Deadly-Sins-Datamining), published as TSV on Yomi-Website
// game-mod/hashdb/<id>.tsv. Nothing is bundled in the exe; the table is downloaded on demand and cached for 7 days.
#include "core.h"
#include <unordered_map>
#include <algorithm>

namespace yomi {

static std::wstring HashDbDir() { return JoinPath(DataDir(), L"Cache"); }
static std::wstring HashDbFile(const GameDef& g) { return JoinPath(HashDbDir(), std::wstring(L"hashdb_") + g.id + L".tsv"); }
static std::wstring ModCharFile(const GameDef& g) { return JoinPath(HashDbDir(), std::wstring(L"modchar_") + g.id + L".tsv"); }

struct HashDbData {
    FILETIME stamp{};                                     // mtime of the cache file it was parsed from
    std::unordered_map<std::wstring, std::vector<size_t>> byHash;
    std::vector<HashDbEntry> rows;
    // mod detection cache: path -> (mtime, name)
    std::map<std::wstring, std::pair<ULONGLONG, std::wstring>> modChar;
    bool modCharLoaded = false, modCharDirty = false;
};
static CRITICAL_SECTION* Cs() { static CRITICAL_SECTION cs; static bool init = (InitializeCriticalSection(&cs), true); (void)init; return &cs; }
static std::map<std::wstring, HashDbData> g_db;   // key = game id

static bool IsHex8(const std::wstring& h) {
    if (h.size() != 8) return false;
    for (wchar_t c : h) if (!((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f'))) return false;
    return true;
}
static std::wstring TrimHd(const std::wstring& s) {
    size_t a = s.find_first_not_of(L" \t\r\n"), b = s.find_last_not_of(L" \t\r\n");
    return a == std::wstring::npos ? std::wstring() : s.substr(a, b - a + 1);
}
static std::wstring LowerW(std::wstring s) { for (auto& c : s) c = (wchar_t)towlower(c); return s; }

static bool FileStamp(const std::wstring& p, FILETIME& ft, ULONGLONG* size = nullptr) {
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) return false;
    ft = a.ftLastWriteTime;
    if (size) *size = ((ULONGLONG)a.nFileSizeHigh << 32) | a.nFileSizeLow;
    return true;
}
static ULONGLONG FtU(const FILETIME& f) { return ((ULONGLONG)f.dwHighDateTime << 32) | f.dwLowDateTime; }

// Parses TSV text: "hash\tname\tkind\tpart", '#' comments. Returns rows (hash lowercased).
static void ParseTsv(const std::string& text, std::vector<HashDbEntry>& rows) {
    std::wstring w = Utf8ToW(text);
    size_t pos = 0;
    while (pos < w.size()) {
        size_t nl = w.find(L'\n', pos);
        std::wstring line = w.substr(pos, nl == std::wstring::npos ? std::wstring::npos : nl - pos);
        pos = nl == std::wstring::npos ? w.size() : nl + 1;
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        if (line.empty() || line[0] == L'#') continue;
        HashDbEntry e;
        std::wstring* f[4] = { &e.hash, &e.name, &e.kind, &e.part };
        size_t s = 0; int i = 0;
        while (i < 4) {
            size_t t = line.find(L'\t', s);
            *f[i++] = line.substr(s, t == std::wstring::npos ? std::wstring::npos : t - s);
            if (t == std::wstring::npos) break;
            s = t + 1;
        }
        e.hash = LowerW(TrimHd(e.hash));
        e.name = TrimHd(e.name);
        if (e.hash.empty() || e.name.empty()) continue;
        if (e.kind.empty()) e.kind = L"char";
        rows.push_back(e);
    }
}

// Loads (or reloads when the cache file changed) under Cs(). Returns nullptr when no cache.
static HashDbData* LoadLocked(const GameDef& g) {
    FILETIME ft;
    std::wstring file = HashDbFile(g);
    if (!FileStamp(file, ft)) return nullptr;
    HashDbData& d = g_db[g.id];
    if (FtU(d.stamp) == FtU(ft) && !d.rows.empty()) return &d;
    std::string text;
    if (!ReadFileBytes(file, text)) return nullptr;
    d.rows.clear(); d.byHash.clear();
    ParseTsv(text, d.rows);
    for (size_t i = 0; i < d.rows.size(); ++i) d.byHash[d.rows[i].hash].push_back(i);
    d.stamp = ft;
    LOGI(L"Hash db %ls: %zu entries", g.id, d.rows.size());
    return &d;
}

bool HashDbAvailable(const GameDef& g) { return g.id && PathExists(HashDbFile(g)); }

bool RefreshHashDb(const GameDef& g, bool force, std::wstring& err) {
    err.clear();
    if (!g.id) return false;
    std::wstring file = HashDbFile(g);
    FILETIME ft;
    if (!force && FileStamp(file, ft)) {
        FILETIME now; GetSystemTimeAsFileTime(&now);
        if (FtU(now) > FtU(ft) && FtU(now) - FtU(ft) < 7ULL * 24 * 3600 * 10000000ULL) return true;
    }
    std::string body;
    // 0.1.0: the extension package ships data/hashdb.tsv (content store, SHA-256 verified). Without "force" it is used directly
    // (no network); "Cập nhật bảng nhân vật" (force) still asks the website for the newest table and falls back to the package.
    std::string pkgBody;
    std::wstring pkg = ExtFileByRole(g.id, L"hashdb");
    bool havePkg = !pkg.empty() && ReadFileBytes(pkg, pkgBody) && !pkgBody.empty();
    std::wstring url = std::wstring(YOMI_HASHDB_BASE) + g.id + L".tsv";
    bool online = false;
    if (havePkg && !force) body = pkgBody;
    else online = HttpGetString(url, body, err) && !body.empty() && body.size() <= (16u << 20) && body.find("<html") == std::string::npos &&
                  body.find("<!DOCTYPE") == std::string::npos;
    if (!online && body != pkgBody) {
        if (havePkg) { body = pkgBody; err.clear(); LOGI(L"Hash db %ls: using extension package table", g.id); }
        else {
            if (err.empty()) err = TT("hashdb.none", L"Chưa có bảng nhân vật cho game này.", L"No character table for this game yet.");
            LOGW(L"Hash db %ls: %ls", g.id, err.c_str());
            return PathExists(file);   // an older cache is still usable
        }
    }
    std::vector<HashDbEntry> test;
    ParseTsv(body, test);
    if (test.empty()) { err = L"Empty hash table"; LOGW(L"Hash db %ls: %ls", g.id, err.c_str()); return PathExists(file); }
    EnsureDir(HashDbDir());
    std::wstring tmp = file + L".part";
    if (!WriteFileBytes(tmp, body) || !MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        err = L"Cannot write " + file; LOGE(L"%ls", err.c_str()); return false;
    }
    EnterCriticalSection(Cs());
    auto it = g_db.find(g.id);
    if (it != g_db.end()) { it->second.modChar.clear(); it->second.modCharLoaded = false; }   // new table -> re-detect
    LeaveCriticalSection(Cs());
    DeleteFileW(ModCharFile(g).c_str());
    LOGI(L"Hash db %ls downloaded: %zu entries", g.id, test.size());
    return true;
}

std::wstring HashDbLookup(const GameDef& g, const std::wstring& hash, const wchar_t* kind) {
    std::wstring h = LowerW(TrimHd(hash));
    std::wstring out;
    EnterCriticalSection(Cs());
    if (HashDbData* d = LoadLocked(g)) {
        auto it = d->byHash.find(h);
        if (it != d->byHash.end())
            for (size_t i : it->second)
                if (!kind || d->rows[i].kind == kind) { out = d->rows[i].name; break; }
    }
    LeaveCriticalSection(Cs());
    return out;
}

std::vector<std::wstring> HashDbNames(const GameDef& g, const wchar_t* kind) {
    std::vector<std::wstring> out;
    EnterCriticalSection(Cs());
    if (HashDbData* d = LoadLocked(g)) {
        for (auto& r : d->rows) if (!kind || r.kind == kind) out.push_back(r.name);
    }
    LeaveCriticalSection(Cs());
    std::sort(out.begin(), out.end(), [](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
    out.erase(std::unique(out.begin(), out.end(), [](const std::wstring& a, const std::wstring& b) { return IEquals(a, b); }), out.end());
    return out;
}

// ---- mod -> character
static void LoadModCharLocked(const GameDef& g, HashDbData& d) {
    if (d.modCharLoaded) return;
    d.modCharLoaded = true;
    std::string text;
    if (!ReadFileBytes(ModCharFile(g), text)) return;
    std::wstring w = Utf8ToW(text);
    size_t pos = 0;
    while (pos < w.size()) {
        size_t nl = w.find(L'\n', pos);
        std::wstring line = w.substr(pos, nl == std::wstring::npos ? std::wstring::npos : nl - pos);
        pos = nl == std::wstring::npos ? w.size() : nl + 1;
        size_t a = line.find(L'\t'); if (a == std::wstring::npos) continue;
        size_t b = line.find(L'\t', a + 1); if (b == std::wstring::npos) continue;
        d.modChar[line.substr(0, a)] = { _wcstoui64(line.substr(a + 1, b - a - 1).c_str(), nullptr, 10), line.substr(b + 1) };
    }
}
static void SaveModCharLocked(const GameDef& g, HashDbData& d) {
    if (!d.modCharDirty) return;
    std::wstring o;
    for (auto& kv : d.modChar) o += kv.first + L"\t" + std::to_wstring(kv.second.first) + L"\t" + kv.second.second + L"\n";
    EnsureDir(HashDbDir());
    if (WriteFileBytes(ModCharFile(g), WToUtf8(o))) d.modCharDirty = false;
}

// Collects "hash = xxxxxxxx" values of up to 64 .ini files (<= 1 MB each), recursing at most 4 levels.
static void CollectIniHashes(const std::wstring& dir, int depth, int& files, std::vector<std::wstring>& out, ULONGLONG& newest) {
    if (depth > 4 || files >= 64) return;
    WIN32_FIND_DATAW fd;
    HANDLE f = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
    if (f == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.cFileName[0] == L'.') continue;
        std::wstring p = JoinPath(dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (_wcsnicmp(fd.cFileName, L"_yomi", 5) == 0) continue;     // our backups
            CollectIniHashes(p, depth + 1, files, out, newest);
            continue;
        }
        size_t n = wcslen(fd.cFileName);
        if (n < 4 || _wcsicmp(fd.cFileName + n - 4, L".ini") != 0) continue;
        if (_wcsnicmp(fd.cFileName, L"DISABLED", 8) == 0) continue;
        if (fd.nFileSizeHigh || fd.nFileSizeLow > (1u << 20)) continue;
        newest = std::max(newest, FtU(fd.ftLastWriteTime));
        if (++files > 64) break;
        std::string text;
        if (!ReadFileBytes(p, text)) continue;
        // fast ASCII scan: "hash" [spaces] "=" [spaces] 8 hex
        for (size_t i = 0; (i = text.find("hash", i)) != std::string::npos; i += 4) {
            if (i > 0 && (isalnum((unsigned char)text[i - 1]) || text[i - 1] == '_' || text[i - 1] == '$')) continue;
            size_t k = i + 4;
            while (k < text.size() && (text[k] == ' ' || text[k] == '\t')) ++k;
            if (k >= text.size() || text[k] != '=') continue;
            ++k;
            while (k < text.size() && (text[k] == ' ' || text[k] == '\t')) ++k;
            if (k + 8 > text.size()) continue;
            std::wstring h;
            for (size_t j = 0; j < 8; ++j) h += (wchar_t)tolower((unsigned char)text[k + j]);
            if (IsHex8(h) && (k + 8 == text.size() || !isxdigit((unsigned char)text[k + 8]))) out.push_back(h);
        }
    } while (FindNextFileW(f, &fd));
    FindClose(f);
}

std::wstring DetectModCharacter(const GameDef& g, const ModInfo& m) {
    if (!g.id || m.packed || m.path.empty() || !IsDir(m.path)) return L"";
    FILETIME dft; ULONGLONG dirStamp = FileStamp(m.path, dft) ? FtU(dft) : 0;
    EnterCriticalSection(Cs());
    HashDbData* d = LoadLocked(g);
    if (!d) { LeaveCriticalSection(Cs()); return L""; }
    LoadModCharLocked(g, *d);
    std::wstring key = LowerW(m.path);
    auto it = d->modChar.find(key);
    if (it != d->modChar.end() && it->second.first == dirStamp && dirStamp) {
        std::wstring r = it->second.second;
        LeaveCriticalSection(Cs());
        return r;
    }
    LeaveCriticalSection(Cs());

    std::vector<std::wstring> hashes; int files = 0; ULONGLONG newest = 0;
    CollectIniHashes(m.path, 0, files, hashes, newest);
    std::wstring best;
    EnterCriticalSection(Cs());
    d = LoadLocked(g);
    if (d) {
        std::map<std::wstring, int> votes;
        for (auto& h : hashes) {
            auto f = d->byHash.find(h);
            if (f == d->byHash.end()) continue;
            std::wstring name;
            for (size_t i : f->second) if (d->rows[i].kind == L"char") { name = d->rows[i].name; break; }
            if (name.empty()) name = d->rows[f->second[0]].name;
            ++votes[name];
        }
        int bestN = 0;
        for (auto& v : votes) if (v.second > bestN) { bestN = v.second; best = v.first; }
        d->modChar[key] = { dirStamp, best };
        d->modCharDirty = true;
        if (d->modChar.size() % 16 == 0 || !best.empty()) SaveModCharLocked(g, *d);
    }
    LeaveCriticalSection(Cs());
    return best;
}

} // namespace yomi
