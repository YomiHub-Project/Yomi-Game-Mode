// gitools.cpp - "Công cụ Genshin" core (owner: Claude). 0.0.7 (SPEC docs/SPEC_0.0.7.md D)
// Data: tokafew420/genshin-impact-tools (MIT) — achievements, characters, weapons, resources, ascension/level/talent tables — mirrored
// (fields trimmed) on Yomi-Website genshin-tools/*.json, downloaded on demand into DataDir()\GenshinTools\data\ and refreshed weekly.
// Artifact upgrade odds: own math (YJX-01/genshin-artifact-up-model has no licence; only the idea is used).
// UI: ui_gitools.cpp (Codex). All functions here are pure / file based; GiToolsRefresh does network I/O and must run on a worker thread.
#include "core.h"
#include "json.h"
#include <algorithm>
#include <cmath>

namespace yomi {

static const char* kGiFiles[] = { "achievements", "characters", "weapons", "resources", "character-ascension", "character-level",
                                  "character-talent-level-up", "weapon-ascension", "weapon-level" };
static std::wstring GiDir() { return JoinPath(DataDir(), L"GenshinTools"); }
static std::wstring GiDataDir() { return JoinPath(GiDir(), L"data"); }
static std::wstring GiDataFile(const char* n) { return JoinPath(GiDataDir(), Utf8ToW(n) + L".json"); }

struct GiData {
    bool loaded = false;
    std::vector<GiAchievement> ach;
    std::vector<GiCharacter> chars;
    std::vector<GiWeapon> weapons;
    JVal res, charAsc, charLv, charTal, wAsc, wLv;      // raw tables used by the calculators
    std::map<std::wstring, std::wstring> itemGroup;     // resource name -> group ("Freedom Book")
};
static GiData g_gi;
static std::map<std::wstring, bool> g_done;   // achievement id -> done
static bool g_doneLoaded = false;
static CRITICAL_SECTION* Cs() { static CRITICAL_SECTION cs; static bool init = (InitializeCriticalSection(&cs), true); (void)init; return &cs; }
static const std::vector<GiAchievement> kNoAch;

static const JVal* DataArr(const JVal& root) {
    const JVal* d = root.get("data");
    return d && d->type == JVal::Arr ? d : nullptr;
}
static int JInt(const JVal& o, const char* k, int def = 0) { const JVal* v = o.get(k); return v && v->type == JVal::Num ? (int)v->num : def; }
static long long JLong(const JVal& o, const char* k) { const JVal* v = o.get(k); return v && v->type == JVal::Num ? (long long)v->num : 0; }

// Finds the per-character/weapon "...-materials" entry named `name` inside table `t`.
static const JVal* MaterialsFor(const JVal& t, const char* objType, const std::wstring& name) {
    const JVal* d = DataArr(t); if (!d) return nullptr;
    std::string n = WToUtf8(name);
    for (auto& e : d->arr) {
        const JVal* ot = e.get("object_type"); const JVal* nm = e.get("name");
        if (ot && ot->str == objType && nm && nm->str == n) { const JVal* m = e.get("materials"); return m && m->type == JVal::Arr ? m : nullptr; }
    }
    return nullptr;
}
static std::wstring MatName(const JVal* mats, const std::string& type, int rarity) {
    if (!mats) return L"";
    for (auto& m : mats->arr) {
        const JVal* t = m.get("type");
        if (t && t->str == type && JInt(m, "rarity") == rarity) return m.wstr("name");
    }
    return L"";
}

static bool LoadLocked() {
    if (g_gi.loaded) return true;
    JVal roots[9];
    for (int i = 0; i < 9; ++i) {
        std::string text;
        if (!ReadFileBytes(GiDataFile(kGiFiles[i]), text) || !ParseJson(text, roots[i]) || !DataArr(roots[i])) return false;
    }
    GiData d;
    for (auto& a : DataArr(roots[0])->arr) {
        GiAchievement x; x.name = a.wstr("name"); x.category = a.wstr("category"); x.desc = a.wstr("description"); x.primos = JInt(a, "reward");
        x.id = x.category + L"/" + x.name;
        if (!x.name.empty()) d.ach.push_back(x);
    }
    d.res = std::move(roots[3]); d.charAsc = std::move(roots[4]); d.charLv = std::move(roots[5]); d.charTal = std::move(roots[6]);
    d.wAsc = std::move(roots[7]); d.wLv = std::move(roots[8]);
    for (auto& r : DataArr(d.res)->arr) d.itemGroup[r.wstr("name")] = r.wstr("group");
    for (auto& c : DataArr(roots[1])->arr) {
        GiCharacter x; x.id = c.wstr("name"); x.name = c.wstr("display_name"); if (x.name.empty()) x.name = x.id;
        x.element = c.wstr("element"); x.weapon = c.wstr("weapon"); x.rarity = JInt(c, "rarity");
        const JVal* am = MaterialsFor(d.charAsc, "ascension-materials", x.id);
        const JVal* tm = MaterialsFor(d.charTal, "talent-level-up-materials", x.id);
        x.ascensionGem = MatName(am, "Character Ascension Materials", 5);
        x.ascensionBoss = MatName(am, "Boss Material", 4);
        x.localSpecialty = MatName(am, "Local Specialties", 1);
        x.common = MatName(am, "Common Ascension Materials", 1);
        std::wstring book = MatName(tm, "Talent Level-Up Material", 2);
        x.talentBook = d.itemGroup.count(book) ? d.itemGroup[book] : book;
        x.weeklyBoss = MatName(tm, "Elite Boss Material", 5);
        if (!x.id.empty()) d.chars.push_back(x);
    }
    for (auto& w : DataArr(roots[2])->arr) {
        GiWeapon x; x.id = w.wstr("name"); x.name = x.id; x.type = w.wstr("type"); x.rarity = JInt(w, "rarity");
        const JVal* am = MaterialsFor(d.wAsc, "ascension-materials", x.id);
        std::wstring dm = MatName(am, "Weapon Ascension Materials", 2);
        x.domainMaterial = d.itemGroup.count(dm) ? d.itemGroup[dm] : dm;
        x.eliteMaterial = MatName(am, "Elite Common Ascension Materials", 2);
        x.common = MatName(am, "Common Ascension Materials", 1);
        if (!x.id.empty()) d.weapons.push_back(x);
    }
    std::sort(d.chars.begin(), d.chars.end(), [](const GiCharacter& a, const GiCharacter& b) { return _wcsicmp(a.name.c_str(), b.name.c_str()) < 0; });
    std::sort(d.weapons.begin(), d.weapons.end(), [](const GiWeapon& a, const GiWeapon& b) {
        return a.rarity != b.rarity ? a.rarity > b.rarity : _wcsicmp(a.name.c_str(), b.name.c_str()) < 0; });
    d.loaded = true;
    g_gi = std::move(d);
    LOGI(L"Genshin tools data: %zu achievements, %zu characters, %zu weapons", g_gi.ach.size(), g_gi.chars.size(), g_gi.weapons.size());
    return true;
}

bool GiToolsRefresh(bool force, std::wstring& err) {
    err.clear();
    bool stale = force;
    FILETIME now; GetSystemTimeAsFileTime(&now);
    ULONGLONG n = ((ULONGLONG)now.dwHighDateTime << 32) | now.dwLowDateTime;
    for (const char* f : kGiFiles) {
        WIN32_FILE_ATTRIBUTE_DATA a;
        if (!GetFileAttributesExW(GiDataFile(f).c_str(), GetFileExInfoStandard, &a)) { stale = true; break; }
        ULONGLONG t = ((ULONGLONG)a.ftLastWriteTime.dwHighDateTime << 32) | a.ftLastWriteTime.dwLowDateTime;
        if (n > t && n - t > 7ULL * 24 * 3600 * 10000000ULL) stale = true;
    }
    if (stale) {
        EnsureDir(GiDataDir());
        int ok = 0;
        for (const char* f : kGiFiles) {
            std::string body; std::wstring e;
            std::wstring url = std::wstring(YOMI_GITOOLS_BASE) + Utf8ToW(f) + L".json";
            JVal test;
            if (HttpGetString(url, body, e) && ParseJson(body, test) && DataArr(test)) {
                std::wstring dst = GiDataFile(f), tmp = dst + L".part";
                if (WriteFileBytes(tmp, body) && MoveFileExW(tmp.c_str(), dst.c_str(), MOVEFILE_REPLACE_EXISTING)) ++ok;
            } else if (err.empty()) {
                err = e.empty() ? (L"Invalid data: " + url) : e;
            }
        }
        LOGI(L"Genshin tools: downloaded %d/%d data files", ok, (int)(sizeof(kGiFiles) / sizeof(kGiFiles[0])));
        if (ok) { EnterCriticalSection(Cs()); g_gi = GiData(); LeaveCriticalSection(Cs()); }
    }
    EnterCriticalSection(Cs());
    bool loaded = LoadLocked();
    LeaveCriticalSection(Cs());
    if (!loaded) {
        if (err.empty()) err = TT("gitools.no_data", L"Chưa tải được dữ liệu Công cụ Genshin. Kiểm tra kết nối mạng rồi thử lại.",
                                  L"Could not load the Genshin tools data. Check your connection and try again.");
        LOGW(L"Genshin tools: %ls", err.c_str());
        return false;
    }
    err.clear();   // partial download failures are fine when a full cache exists
    return true;
}

bool GiToolsLoaded() { EnterCriticalSection(Cs()); bool b = g_gi.loaded || LoadLocked(); LeaveCriticalSection(Cs()); return b; }
const std::vector<GiAchievement>& GiAchievements() { return GiToolsLoaded() ? g_gi.ach : kNoAch; }
const std::vector<GiCharacter>& GiCharacters() { static const std::vector<GiCharacter> none; return GiToolsLoaded() ? g_gi.chars : none; }
const std::vector<GiWeapon>& GiWeapons() { static const std::vector<GiWeapon> none; return GiToolsLoaded() ? g_gi.weapons : none; }

// ---- achievements done (one id per line, UTF-8)
static std::wstring DoneFile() { return JoinPath(GiDir(), L"achievements.txt"); }
static void LoadDoneLocked() {
    if (g_doneLoaded) return;
    g_doneLoaded = true;
    std::string t;
    if (!ReadFileBytes(DoneFile(), t)) return;
    std::wstring w = Utf8ToW(t);
    size_t p = 0;
    while (p < w.size()) {
        size_t nl = w.find(L'\n', p);
        std::wstring l = w.substr(p, nl == std::wstring::npos ? std::wstring::npos : nl - p);
        p = nl == std::wstring::npos ? w.size() : nl + 1;
        if (!l.empty() && l.back() == L'\r') l.pop_back();
        if (!l.empty()) g_done[l] = true;
    }
}
bool GiAchievementDone(const std::wstring& id) {
    EnterCriticalSection(Cs()); LoadDoneLocked(); bool b = g_done.count(id) > 0; LeaveCriticalSection(Cs()); return b;
}
void GiSetAchievementDone(const std::wstring& id, bool done) {
    EnterCriticalSection(Cs());
    LoadDoneLocked();
    if (done) g_done[id] = true; else g_done.erase(id);
    std::wstring o;
    for (auto& kv : g_done) o += kv.first + L"\n";
    EnsureDir(GiDir());
    if (!WriteFileBytes(DoneFile(), WToUtf8(o))) LOGE(L"Genshin tools: cannot save %ls", DoneFile().c_str());
    LeaveCriticalSection(Cs());
}

// ---- calculators
static void AddItem(std::vector<GiItemCount>& v, const std::wstring& item, long long n) {
    if (n <= 0 || item.empty()) return;
    for (auto& x : v) if (x.item == item) { x.count += n; return; }
    v.push_back({ item, n });
}
static std::wstring ResolveMat(const JVal& m, const JVal* mats) {
    std::wstring name = m.wstr("name");
    if (!name.empty()) return name;
    std::string type; const JVal* t = m.get("type"); if (t) type = t->str;
    int r = JInt(m, "rarity");
    std::wstring n2 = MatName(mats, type, r);
    if (!n2.empty()) return n2;
    return Utf8ToW(type) + L" " + std::to_wstring(r) + L"\x2605";
}
// ascension phase k (min_level) is needed going from (lv, asc) to (toLv, toAsc)
static bool NeedPhase(int minLevel, int lv, bool asc, int toLv, bool toAsc) {
    bool notYet = lv < minLevel || (lv == minLevel && !asc);
    bool target = toLv > minLevel || (toLv == minLevel && toAsc);
    return notYet && target;
}
static const JVal* ByObjType(const JVal& t, const char* objType, int rarity = -1) {
    const JVal* d = DataArr(t); if (!d) return nullptr;
    for (auto& e : d->arr) {
        const JVal* ot = e.get("object_type");
        if (ot && ot->str == objType && (rarity < 0 || JInt(e, "rarity") == rarity)) return &e;
    }
    return nullptr;
}
static long long ResourcePoints(const wchar_t* name, long long def) {
    const JVal* d = DataArr(g_gi.res); if (!d) return def;
    std::string n = WToUtf8(name);
    for (auto& r : d->arr) { const JVal* nm = r.get("name"); if (nm && nm->str == n) { long long p = JLong(r, "points"); return p > 0 ? p : def; } }
    return def;
}

std::vector<GiItemCount> GiCharacterCost(const std::wstring& charId, int fromLv, bool fromAsc, int toLv, bool toAsc,
                                         const int talentFrom[3], const int talentTo[3]) {
    std::vector<GiItemCount> out;
    EnterCriticalSection(Cs());
    if (!LoadLocked()) { LeaveCriticalSection(Cs()); return out; }
    fromLv = std::max(1, std::min(fromLv, 90)); toLv = std::max(fromLv, std::min(toLv, 90));
    // EXP: sum of to_next from fromLv to toLv-1 -> Hero's Wit (20000) + Mora (1 per 5 EXP)
    long long exp = 0;
    if (const JVal* d = DataArr(g_gi.charLv))
        for (auto& l : d->arr) { int lv = JInt(l, "level"); if (lv >= fromLv && lv < toLv) exp += JLong(l, "to_next"); }
    if (exp > 0) {
        long long wit = ResourcePoints(L"Hero's Wit", 20000);
        long long n = (exp + wit - 1) / wit;
        AddItem(out, L"Hero's Wit", n);
        AddItem(out, L"Mora", exp / 5);
    }
    const JVal* am = MaterialsFor(g_gi.charAsc, "ascension-materials", charId);
    if (const JVal* phases = ByObjType(g_gi.charAsc, "ascension-phases")) {
        if (const JVal* ps = phases->get("phases"))
            for (auto& p : ps->arr)
                if (NeedPhase(JInt(p, "min_level"), fromLv, fromAsc, toLv, toAsc))
                    if (const JVal* mats = p.get("materials")) for (auto& m : mats->arr) AddItem(out, ResolveMat(m, am), JLong(m, "count"));
    }
    const JVal* tm = MaterialsFor(g_gi.charTal, "talent-level-up-materials", charId);
    if (const JVal* tl = ByObjType(g_gi.charTal, "talent-level-up-levels")) {
        if (const JVal* lv = tl->get("levels"))
            for (int t = 0; t < 3; ++t) {
                int a = std::max(1, std::min(talentFrom ? talentFrom[t] : 1, 10)), b = std::max(a, std::min(talentTo ? talentTo[t] : 1, 10));
                for (auto& l : lv->arr) {
                    int from = JInt(l, "min_level");
                    if (from >= a && from < b)
                        if (const JVal* mats = l.get("materials")) for (auto& m : mats->arr) AddItem(out, ResolveMat(m, tm), JLong(m, "count"));
                }
            }
    }
    LeaveCriticalSection(Cs());
    std::stable_sort(out.begin(), out.end(), [](const GiItemCount& a, const GiItemCount& b) { return a.item == L"Mora" && b.item != L"Mora"; });
    return out;
}

std::vector<GiItemCount> GiWeaponCost(const std::wstring& weaponId, int fromLv, bool fromAsc, int toLv, bool toAsc) {
    std::vector<GiItemCount> out;
    EnterCriticalSection(Cs());
    if (!LoadLocked()) { LeaveCriticalSection(Cs()); return out; }
    int rarity = 5;
    for (auto& w : g_gi.weapons) if (w.id == weaponId) { rarity = w.rarity; break; }
    int maxLv = rarity <= 2 ? 70 : 90;
    fromLv = std::max(1, std::min(fromLv, maxLv)); toLv = std::max(fromLv, std::min(toLv, maxLv));
    long long exp = 0, mora = 0;
    if (const JVal* wl = ByObjType(g_gi.wLv, "weapon-level", rarity))
        if (const JVal* lv = wl->get("levels"))
            for (auto& l : lv->arr) { int x = JInt(l, "level"); if (x >= fromLv && x < toLv) { exp += JLong(l, "to_next"); mora += JLong(l, "mora_to_next"); } }
    if (exp > 0) {
        long long ore = ResourcePoints(L"Mystic Enhancement Ore", 10000);
        AddItem(out, L"Mystic Enhancement Ore", (exp + ore - 1) / ore);
        AddItem(out, L"Mora", mora);
    }
    const JVal* am = MaterialsFor(g_gi.wAsc, "ascension-materials", weaponId);
    if (const JVal* phases = ByObjType(g_gi.wAsc, "ascension-phases", rarity))
        if (const JVal* ps = phases->get("phases"))
            for (auto& p : ps->arr)
                if (NeedPhase(JInt(p, "min_level"), fromLv, fromAsc, toLv, toAsc))
                    if (const JVal* mats = p.get("materials")) for (auto& m : mats->arr) AddItem(out, ResolveMat(m, am), JLong(m, "count"));
    LeaveCriticalSection(Cs());
    std::stable_sort(out.begin(), out.end(), [](const GiItemCount& a, const GiItemCount& b) { return a.item == L"Mora" && b.item != L"Mora"; });
    return out;
}

// ---- domain schedule
std::vector<GiDomainDay> GiDomainsToday(SYSTEMTIME when) {
    std::vector<GiDomainDay> out;
    // local -> UTC -> server time (Asia +8, America -5, Europe +1) - 4 h reset
    FILETIME lft, uft; SystemTimeToFileTime(&when, &lft);
    LocalFileTimeToFileTime(&lft, &uft);
    ULONGLONG t = ((ULONGLONG)uft.dwHighDateTime << 32) | uft.dwLowDateTime;
    static const int offs[3] = { 8, -5, 1 };
    long long shift = (long long)(offs[std::max(0, std::min(Cfg().giServer, 2))] - 4) * 3600LL * 10000000LL;
    t = (ULONGLONG)((long long)t + shift);
    FILETIME sft; sft.dwLowDateTime = (DWORD)t; sft.dwHighDateTime = (DWORD)(t >> 32);
    SYSTEMTIME st; FileTimeToSystemTime(&sft, &st);
    static const char* days[7] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
    const char* day = days[st.wDayOfWeek % 7];
    EnterCriticalSection(Cs());
    if (!LoadLocked()) { LeaveCriticalSection(Cs()); return out; }
    const JVal* d = DataArr(g_gi.res);
    std::map<std::wstring, size_t> idx;
    if (d) for (auto& r : d->arr) {
        const JVal* ds = r.get("days"); if (!ds || ds->type != JVal::Arr) continue;
        bool today = false; for (auto& x : ds->arr) if (x.str == day) today = true;
        if (!today) continue;
        std::wstring group = r.wstr("group"); if (group.empty()) group = r.wstr("name");
        if (idx.count(group)) continue;
        GiDomainDay dd;
        dd.material = group;
        const JVal* src = r.get("source");
        if (src && src->type == JVal::Arr && !src->arr.empty()) dd.domain = Utf8ToW(src->arr[0].str);
        const JVal* ty = r.get("type");
        dd.kind = (ty && ty->str == "Talent Level-Up Material") ? L"talent" : L"weapon";
        if (dd.kind == L"talent") { for (auto& c : g_gi.chars) if (c.talentBook == group) dd.users.push_back(c.name); }
        else { for (auto& w : g_gi.weapons) if (w.domainMaterial == group && w.rarity >= 4) dd.users.push_back(w.name); }
        idx[group] = out.size();
        out.push_back(dd);
    }
    LeaveCriticalSection(Cs());
    std::stable_sort(out.begin(), out.end(), [](const GiDomainDay& a, const GiDomainDay& b) { return a.kind > b.kind; });   // talent first
    return out;
}

// ---- tier list: {"S":["Aino",...],"A":[...],...}
static std::wstring TierFile() { return JoinPath(GiDir(), L"tierlist.json"); }
std::map<std::wstring, std::vector<std::wstring>> GiLoadTierList() {
    std::map<std::wstring, std::vector<std::wstring>> t;
    std::string text; JVal root;
    if (ReadFileBytes(TierFile(), text) && ParseJson(text, root) && root.type == JVal::Obj)
        for (auto& kv : root.obj) {
            auto& v = t[Utf8ToW(kv.first)];
            if (kv.second.type == JVal::Arr) for (auto& x : kv.second.arr) if (x.type == JVal::Str) v.push_back(Utf8ToW(x.str));
        }
    return t;
}
static std::string JsonEsc(const std::wstring& w) {
    std::string s = WToUtf8(w), o;
    for (char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += c; }
        else if ((unsigned char)c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", (unsigned char)c); o += b; }
        else o += c;
    }
    return o;
}
bool GiSaveTierList(const std::map<std::wstring, std::vector<std::wstring>>& t, std::wstring& err) {
    std::string o = "{";
    bool first = true;
    for (auto& kv : t) {
        if (!first) o += ",";
        first = false;
        o += "\n  \"" + JsonEsc(kv.first) + "\": [";
        for (size_t i = 0; i < kv.second.size(); ++i) o += (i ? ", \"" : "\"") + JsonEsc(kv.second[i]) + "\"";
        o += "]";
    }
    o += "\n}\n";
    EnsureDir(GiDir());
    if (!WriteFileBytes(TierFile(), o)) { err = L"Cannot write " + TierFile(); LOGE(L"%ls", err.c_str()); return false; }
    return true;
}

// ---- artifact upgrade odds (5-star). Score in tenths of a max roll: each roll of a target substat adds 7, 8, 9 or 10.
// Substat weights of the game (main stat excluded from the pool): HP/ATK/DEF flat 6, HP%/ATK%/DEF%/ER/EM 4, CR/CD 3.
static int SubWeight(const std::wstring& k) {
    if (k == L"HP" || k == L"ATK" || k == L"DEF") return 6;
    if (k == L"CR" || k == L"CD") return 3;
    return 4;   // HP_P ATK_P DEF_P ER EM
}
double GiArtifactChance(const std::vector<std::wstring>& subs, int level, const std::wstring& mainStat,
                        const std::vector<std::wstring>& targets, double currentScore, double threshold) {
    level = std::max(0, std::min(level, 20));
    int upgrades = 5 - level / 4;                       // +4 +8 +12 +16 +20 still to come
    if (upgrades <= 0) return currentScore + 1e-9 >= threshold ? 1.0 : 0.0;
    auto isTarget = [&](const std::wstring& k) { return std::find(targets.begin(), targets.end(), k) != targets.end(); };
    int need = (int)std::ceil((threshold - currentScore) * 10.0 - 1e-6);   // in tenths
    if (need <= 0) return 1.0;
    const int MAXS = 10 * 6 + 1;
    // dist over (score gained so far) for a given number of target substats among the 4
    auto run = [&](int targetSubs, int rolls, const std::vector<double>& start) {
        std::vector<double> cur = start;
        double p = targetSubs / 4.0;
        for (int r = 0; r < rolls; ++r) {
            std::vector<double> nxt(MAXS, 0.0);
            for (int s = 0; s < MAXS; ++s) {
                if (cur[s] == 0) continue;
                nxt[s] += cur[s] * (1 - p);
                for (int v = 7; v <= 10; ++v) nxt[std::min(MAXS - 1, s + v)] += cur[s] * p * 0.25;
            }
            cur.swap(nxt);
        }
        return cur;
    };
    std::vector<double> init(MAXS, 0.0); init[0] = 1.0;
    std::vector<double> fin(MAXS, 0.0);
    int curTargets = 0;
    for (auto& s : subs) if (isTarget(s)) ++curTargets;
    if (subs.size() >= 4) {
        fin = run(curTargets, upgrades, init);
    } else {
        // first upgrade adds the 4th substat from the remaining pool (weights), then (upgrades-1) normal rolls
        int wTot = 0, wTarget = 0;
        static const wchar_t* pool[] = { L"HP", L"ATK", L"DEF", L"HP_P", L"ATK_P", L"DEF_P", L"ER", L"EM", L"CR", L"CD" };
        for (const wchar_t* k : pool) {
            if (k == mainStat || std::find(subs.begin(), subs.end(), k) != subs.end()) continue;
            wTot += SubWeight(k);
            if (isTarget(k)) wTarget += SubWeight(k);
        }
        double pNewT = wTot ? (double)wTarget / wTot : 0.0;
        // branch A: new substat is a target (initial value 7..10)
        std::vector<double> a(MAXS, 0.0);
        for (int v = 7; v <= 10; ++v) a[v] += 0.25;
        std::vector<double> ra = run(curTargets + 1, upgrades - 1, a);
        std::vector<double> rb = run(curTargets, upgrades - 1, init);
        for (int s = 0; s < MAXS; ++s) fin[s] = pNewT * ra[s] + (1 - pNewT) * rb[s];
    }
    double ok = 0;
    for (int s = 0; s < MAXS; ++s) if (s >= need) ok += fin[s];
    return std::max(0.0, std::min(1.0, ok));
}

} // namespace yomi
