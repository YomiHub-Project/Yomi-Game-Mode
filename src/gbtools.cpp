// gbtools.cpp — Yomi-Game Mod Launcher 0.0.5 update (owner: Claude)
// Native C++ ports of GameBanana 3Dmigoto community repair tools, integrated with the authors' permission
// (confirmed by the project owner on 29/11/2026). Upstream sources + attribution: https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix
//   GB 25017  ORFix Repair            — Flying Edelweiss / wonidie66   (ORFix/NNFix material rules MAT-001..007, TEX-001, FACE-001)
//   GB 21138  ORFix for Complex Mods  — Sanddino                       (run lines per selected section / branch)
//   GB 21052  Face Fix                — Sanddino                       (face ps-t0 -> this)
//   GB 20070  GI 5.7 3Dmigoto fix     — ZaRe4p3r                       (ps-t0/1/2 -> ps-t6/0/1 + undo)
//   GB 18776  Add_Skin                — beast_w11 / CODER-T101         (merge skins into one master .ini with $swapvar)
//   LeoTools  ORFix.ini / ORFixGuide  — leotorrez, AGMG (MPL-2.0)      (runtime library bundled as tools\ORFix\ORFix.ini)
//   0.0.6:
//   GB 14912  4.1 Fix All Character Mods v2.6 — SilentNightSound (+ LeoMods V2, hash collectors)  (VertexLimitRaise hash append)
//   GB 15928  Toggle merge with correct transparency v3 — golanah921 (per-skin CustomShaderTransparency; our merge keeps them)
//   GB 16145  NSFW ON/OFF Toggle for Merged Skins v2.2 — Freyzer        (global $nsfw, key N, skip NSFW skins while OFF)
// No Python, no regex: a small line-oriented 3Dmigoto .ini model that keeps every byte it does not change.
#include "core.h"
#include <algorithm>
#include <cctype>
#include <cwctype>
#include <cstring>
#include <cstdint>
#include <map>
#include <set>

namespace yomi {
namespace {

// ------------------------------------------------------------------ text helpers (UTF-8 bytes, lines keep no '\n')
std::string Lower(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a'); return s; }
std::string Trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || (unsigned char)s[a] == 0xEF || (unsigned char)s[a] == 0xBB || (unsigned char)s[a] == 0xBF)) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) --b;
    return s.substr(a, b - a);
}
std::string Code(const std::string& line) { size_t p = line.find(';'); return Trim(p == std::string::npos ? line : line.substr(0, p)); }
bool KV(const std::string& line, std::string& k, std::string& v) {
    std::string c = Code(line); size_t e = c.find('=');
    if (e == std::string::npos) return false;
    k = Lower(Trim(c.substr(0, e))); v = Trim(c.substr(e + 1)); return true;
}
std::string Indent(const std::string& line) { size_t i = 0; while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i; return line.substr(0, i); }
bool StartsI(const std::string& s, const char* p) { std::string l = Lower(s); return l.rfind(p, 0) == 0; }
bool EndsWith(const std::string& s, const std::string& t) { return s.size() >= t.size() && s.compare(s.size() - t.size(), t.size(), t) == 0; }
bool IsBranch(const std::string& code) {
    std::string l = Lower(code);
    auto word = [&](const char* w) { size_t n = strlen(w); return l.rfind(w, 0) == 0 && (l.size() == n || l[n] == ' ' || l[n] == '\t' || l[n] == '('); };
    return word("if") || word("else") || word("elif") || word("endif") || l.rfind("else if", 0) == 0;
}
bool IsDraw(const std::string& k) { return k == "draw" || k == "drawindexed" || k == "drawindexedinstanced" || k == "drawinstanced"; }
const char* kORFix = "run = CommandList\\global\\ORFix\\ORFix";
const char* kNNFix = "run = CommandList\\global\\ORFix\\NNFix";
bool IsFixRun(const std::string& code, std::string* which = nullptr) {
    std::string k, v; if (!KV(code, k, v) || k != "run") return false;
    std::string l = Lower(v);
    if (l == "commandlist\\global\\orfix\\orfix") { if (which) *which = "ORFix"; return true; }
    if (l == "commandlist\\global\\orfix\\nnfix") { if (which) *which = "NNFix"; return true; }
    return false;
}
// "ps-t12 = ResourceX" (live, not commented) -> slot / ref
bool ParseBind(const std::string& line, int& slot, std::string& ref) {
    std::string k, v; if (!KV(line, k, v)) return false;
    if (k.rfind("ps-t", 0) != 0 || k.size() < 5) return false;
    for (size_t i = 4; i < k.size(); ++i) if (k[i] < '0' || k[i] > '9') return false;
    slot = atoi(k.c_str() + 4); ref = v; return true;
}
bool IsResourceRef(const std::string& v) {
    if (!StartsI(v, "resource") || v.size() <= 8) return false;
    for (char c : v) if (!(isalnum((unsigned char)c) || c == '_' || c == '.' || c == '-' || c == '\\')) return false;
    return v.find('\\') == std::string::npos;
}
// texture semantic of a resource name: "ResourceLaylaHeadNormalMap.1" -> stem "resourcelaylahead", type "normalmap", suffix ".1"
bool Variant(const std::string& ref, std::string& stem, std::string& type, std::string& suffix) {
    std::string r = Lower(ref); size_t end = r.size();
    while (end > 0 && isdigit((unsigned char)r[end - 1])) --end;
    if (end < r.size() && end > 0 && (r[end - 1] == '.' || r[end - 1] == '_' || r[end - 1] == '-')) --end;
    suffix = r.substr(end); r = r.substr(0, end);
    static const char* kinds[] = { "normalmap", "diffuse", "lightmap", "metalmap", "shadowramp" };
    for (const char* k : kinds) if (EndsWith(r, k) && r.size() > strlen(k)) { stem = r.substr(0, r.size() - strlen(k)); type = k; return true; }
    return false;
}
std::vector<std::string> NameTokens(const std::string& s) { // CamelCase / digits split, lower-case
    std::vector<std::string> out; std::string cur;
    auto push = [&] { if (!cur.empty()) out.push_back(Lower(cur)); cur.clear(); };
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (!isalnum((unsigned char)c)) { push(); continue; }
        if (!cur.empty()) {
            char p = cur.back();
            bool split = (isupper((unsigned char)c) && islower((unsigned char)p)) || (isdigit((unsigned char)c) != isdigit((unsigned char)p)) ||
                         (isupper((unsigned char)c) && isupper((unsigned char)p) && i + 1 < s.size() && islower((unsigned char)s[i + 1]));
            if (split) push();
        }
        cur += c;
    }
    push(); return out;
}

// ------------------------------------------------------------------ ini model
struct Sec { std::string name, key; int start = 0, end = 0; };
struct Ini {
    std::wstring path, rel; std::string raw; std::vector<std::string> lines; bool crlf = false, bom = false, ok = false;
    std::vector<Sec> secs; std::map<std::string, int> by; std::set<std::string> dups;
    std::map<std::string, std::string> resFile;   // lower(resource section) -> filename
    bool Load(const std::wstring& p, const std::wstring& r) {
        path = p; rel = r;
        if (!ReadFileBytes(p, raw)) return false;
        if (raw.size() >= 2 && (unsigned char)raw[0] == 0xFF && (unsigned char)raw[1] == 0xFE) return false; // UTF-16: not supported
        bom = raw.size() >= 3 && (unsigned char)raw[0] == 0xEF && (unsigned char)raw[1] == 0xBB && (unsigned char)raw[2] == 0xBF;
        crlf = raw.find("\r\n") != std::string::npos;
        std::string body = bom ? raw.substr(3) : raw; size_t a = 0;
        while (true) {
            size_t n = body.find('\n', a);
            std::string l = body.substr(a, n == std::string::npos ? std::string::npos : n - a);
            if (!l.empty() && l.back() == '\r') l.pop_back();
            lines.push_back(l);
            if (n == std::string::npos) break;
            a = n + 1;
        }
        Index(); ok = true; return true;
    }
    void Index() {
        secs.clear(); by.clear(); dups.clear(); resFile.clear();
        for (int i = 0; i < (int)lines.size(); ++i) {
            std::string c = Trim(lines[i]);
            if (c.size() > 2 && c[0] == '[') {
                size_t e = c.find(']');
                if (e != std::string::npos) {
                    std::string rest = Trim(c.substr(e + 1));
                    if (rest.empty() || rest[0] == ';') {
                        if (!secs.empty()) secs.back().end = i;
                        Sec s; s.name = Trim(c.substr(1, e - 1)); s.key = Lower(s.name); s.start = i; s.end = (int)lines.size();
                        if (by.count(s.key)) dups.insert(s.key);
                        by[s.key] = (int)secs.size(); secs.push_back(s);
                    }
                }
            }
        }
        for (auto& s : secs) if (s.key.rfind("resource", 0) == 0) {
            std::string fn; int n = 0;
            for (int i = s.start + 1; i < s.end; ++i) { std::string k, v; if (KV(lines[i], k, v) && k == "filename") { fn = v; ++n; } }
            if (n == 1) { if (fn.size() >= 2 && fn.front() == '"' && fn.back() == '"') fn = fn.substr(1, fn.size() - 2); resFile[s.key] = fn; }
        }
    }
    std::string Namespace() const {
        for (auto& l : lines) { std::string k, v; if (KV(l, k, v) && k == "namespace") return Lower(v); if (!Trim(l).empty() && Trim(l)[0] == '[') break; }
        return "";
    }
    bool IsLibrary() const {
        std::string n = Namespace();
        return n == "texfx" || n == "gimi" || n == "orfix" || n.rfind("global\\", 0) == 0 || n.find("shaderfix") != std::string::npos;
    }
    bool HasFile(const std::string& ref) const { // resource exists, relative, inside the mod, non-empty
        auto it = resFile.find(Lower(ref)); if (it == resFile.end()) return false;
        std::wstring f = Utf8ToW(it->second);
        if (f.empty() || f.find(L':') != std::wstring::npos || f[0] == L'\\' || f[0] == L'/' || f.find(L"..") != std::wstring::npos) return false;
        std::wstring full = JoinPath(ParentOf(path), f);
        WIN32_FILE_ATTRIBUTE_DATA fa{};
        return GetFileAttributesExW(full.c_str(), GetFileExInfoStandard, &fa) && !(fa.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (fa.nFileSizeLow || fa.nFileSizeHigh);
    }
    std::string Serialize() const {
        std::string out = bom ? "\xEF\xBB\xBF" : ""; const char* nl = crlf ? "\r\n" : "\n";
        for (size_t i = 0; i < lines.size(); ++i) { out += lines[i]; if (i + 1 < lines.size()) out += nl; }
        return out;
    }
};

// Edits collected per file (indices refer to the ORIGINAL lines), applied in one pass.
struct Edit { std::map<int, std::vector<std::string>> after; std::map<int, std::string> replace; std::set<int> remove; std::vector<std::string> prepend; };
std::vector<std::string> ApplyEdit(const Ini& d, const Edit& e) {
    std::vector<std::string> out(e.prepend);
    for (int i = 0; i < (int)d.lines.size(); ++i) {
        if (!e.remove.count(i)) { auto r = e.replace.find(i); out.push_back(r == e.replace.end() ? d.lines[i] : r->second); }
        auto a = e.after.find(i); if (a != e.after.end()) for (auto& x : a->second) out.push_back(x);
    }
    return out;
}

// ------------------------------------------------------------------ files of one mod
bool SkipDir(const std::wstring& name) {
    return IEquals(name, L"_yomi_fix_backup") || IStartsWith(name, L"DISABLED") || IEquals(name, L"__MACOSX") || name == L"." || name == L"..";
}
void CollectInis(const std::wstring& root, const std::wstring& rel, std::vector<std::pair<std::wstring, std::wstring>>& out, int depth = 0) {
    if (depth > 8) return;
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(JoinPath(JoinPath(root, rel), L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring n = fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!SkipDir(n) && !(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) CollectInis(root, rel.empty() ? n : JoinPath(rel, n), out, depth + 1);
        } else if (n.size() > 4 && IEquals(n.substr(n.size() - 4), L".ini") && !IStartsWith(n, L"DISABLED")) {
            std::wstring r = rel.empty() ? n : JoinPath(rel, n);
            out.push_back({ JoinPath(root, r), r });
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(out.begin(), out.end());
}
// Unique, chronologically sortable batch name: several fixes can run in the same second (selftest, quick clicks).
std::wstring BatchStamp() {
    static LONG seq = 0;
    SYSTEMTIME st; GetLocalTime(&st); wchar_t b[48];
    swprintf_s(b, L"%04u%02u%02u-%02u%02u%02u-%03u-%04ld", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
               st.wMilliseconds, (long)(InterlockedIncrement(&seq) % 10000));
    return b;
}
std::wstring NewBatchDir(const std::wstring& root) {
    std::wstring base = JoinPath(JoinPath(root, L"_yomi_fix_backup"), BatchStamp()), dir = base;
    for (int i = 1; PathExists(dir) && i < 1000; ++i) dir = base + L"-" + std::to_wstring(i);
    return dir;
}
std::wstring W(const std::string& s) { return Utf8ToW(s); }
void AddNote(ModFixReport& rep, const std::wstring& rel, const std::wstring& txt) { rep.notes.push_back(rel.empty() ? txt : rel + L": " + txt); }

// Writes all changed files after backing up the originals (one batch for the whole operation).
bool CommitFiles(const std::wstring& modDir, const std::vector<std::pair<Ini*, std::vector<std::string>>>& changed, ModFixReport& rep, std::wstring& err) {
    if (changed.empty()) return true;
    std::wstring batch = NewBatchDir(modDir);
    for (auto& c : changed) {
        std::wstring dst = JoinPath(batch, c.first->rel);
        if (!EnsureDir(ParentOf(dst)) || !WriteFileBytes(dst, c.first->raw)) { err = L"Không sao lưu được " + c.first->rel; return false; }
    }
    std::string list;
    for (auto& c : changed) list += WToUtf8(c.first->rel) + "\n";
    WriteFileBytes(JoinPath(batch, L"_files.txt"), list);
    for (auto& c : changed) {
        Ini tmp = *c.first; tmp.lines = c.second;
        if (!WriteFileBytes(c.first->path, tmp.Serialize())) {
            err = L"Không ghi được " + c.first->rel + L" — đang khôi phục bản sao lưu";
            for (auto& r : changed) WriteFileBytes(r.first->path, r.first->raw);
            return false;
        }
    }
    rep.backupDir = batch; rep.filesChanged = (int)changed.size();
    return true;
}

// ------------------------------------------------------------------ ORFix / NNFix (GB 25017 MAT-001/002/003/007 + TEX-001, GB 21138)
const char* kBadTokens[] = { "face", "weapon", "gun", "sword", "icon", "outline", "shadow", "particle", "weaponfx", "effect", "eyebrow", "pupil", "glow", "fix" };
bool CharacterSection(const Sec& s) {
    if (s.key.rfind("textureoverride", 0) != 0 && s.key.rfind("commandlist", 0) != 0) return false;
    for (auto& t : NameTokens(s.name)) for (const char* b : kBadTokens) if (t == b) return false;
    return true;
}
struct Bind { int line, slot; std::string ref; };
// returns "ORFix" / "NNFix" / "" (+ reason)
std::string Classify(const Ini& d, const std::vector<Bind>& g, std::string& reason) {
    std::map<int, std::string> slots;
    for (auto& b : g) { if (slots.count(b.slot)) { reason = "duplicate texture slot"; return ""; } slots[b.slot] = b.ref; }
    std::vector<const char*> layout;
    if (slots.size() == 2 && slots.count(0) && slots.count(1)) layout = { "diffuse", "lightmap" };
    else if (slots.size() == 3 && slots.count(0) && slots.count(1) && slots.count(2)) layout = { "normalmap", "diffuse", "lightmap" };
    else if (slots.size() == 4 && slots.count(0) && slots.count(1) && slots.count(2) && slots.count(3)) layout = { "diffuse", "lightmap", "metalmap", "shadowramp" };
    else { reason = "unsupported map layout"; return ""; }
    std::string stem0, suf0;
    for (size_t i = 0; i < layout.size(); ++i) {
        std::string stem, type, suf;
        if (!Variant(slots[(int)i], stem, type, suf) || type != layout[i]) { reason = "texture type/order mismatch"; return ""; }
        if (i == 0) { stem0 = stem; suf0 = suf; } else if (stem != stem0 || suf != suf0) { reason = "texture stem/variant mismatch"; return ""; }
    }
    for (auto& kv : slots) if (!d.HasFile(kv.second)) { reason = "missing texture resource file"; return ""; }
    return layout.size() == 3 ? "ORFix" : "NNFix";
}
// Scans one section; appends edits. allowAll: user-selected (complex mode) — skip name heuristics.
void ScanSectionFix(const Ini& d, const Sec& s, Edit& e, ModFixReport& rep, bool hasTexFx) {
    std::vector<Bind> group; bool hasFix = false, inserted = false; int mask = -1;
    auto flush = [&]() {
        if (group.empty()) return;
        std::string reason, kind = Classify(d, group, reason);
        if (!kind.empty() && !hasFix && !inserted) {
            int anchor = std::max(group.back().line, mask);
            std::string ind = Indent(d.lines[group.front().line]);
            if (s.key.rfind("commandlist", 0) == 0 && hasTexFx && mask < 0) e.after[anchor].push_back(ind + "ps-t69 = null");
            std::string add = ind + (kind == "ORFix" ? kORFix : kNNFix);
            e.after[anchor].push_back(add);
            ModFixChange c; c.file = d.rel; c.line = anchor + 2;
            c.ruleId = group.size() == 4 ? L"MAT-003" : s.key.rfind("commandlist", 0) == 0 ? L"MAT-007" : kind == "ORFix" ? L"MAT-002" : L"MAT-001";
            c.before = W("[" + s.name + "] " + Trim(d.lines[anchor])); c.after = W(Trim(add));
            rep.changes.push_back(c); inserted = true;
        } else if (kind.empty()) {
            bool core01 = false; for (auto& b : group) if (b.slot <= 1) core01 = true;
            if (core01) AddNote(rep, d.rel, W("[" + s.name + "] bỏ qua: " + reason));
        }
        group.clear(); hasFix = false; mask = -1;
    };
    for (int i = s.start + 1; i < s.end; ++i) {
        std::string c = Code(d.lines[i]); if (c.empty()) continue;
        if (IsBranch(c)) { flush(); inserted = false; continue; }
        if (IsFixRun(c)) { hasFix = true; continue; }
        std::string k, v; bool isKv = KV(c, k, v);
        if (isKv && k == "ps-t69") { mask = i; continue; }
        int slot; std::string ref;
        if (ParseBind(c, slot, ref)) {
            if (!IsResourceRef(ref)) { group.clear(); hasFix = false; mask = -1; continue; } // opaque assignment invalidates
            if (slot == 0 && !group.empty()) { flush(); inserted = false; }
            group.push_back({ i, slot, ref }); hasFix = false; continue;
        }
        if (isKv && (k == "run" || IsDraw(k))) flush();
    }
    flush();
}

// ------------------------------------------------------------------ Face fix (GB 21052 + GB 25017 FACE-001)
bool FaceSection(const Ini& d, const Sec& s) {
    if (s.key.find("face") != std::string::npos && (s.key.rfind("textureoverride", 0) == 0 || s.key.rfind("commandlist", 0) == 0)) return true;
    for (int i = s.start + 1; i < s.end; ++i) {
        std::string k, v; if (KV(d.lines[i], k, v) && k == "run") { std::string l = Lower(v); if (l.rfind("commandlist", 0) == 0 && l.find("face") != std::string::npos && l.find("\\") == std::string::npos) return true; }
    }
    return false;
}

// ------------------------------------------------------------------ 5.7 slot remap (GB 20070)
struct Gi41Row { const wchar_t* pos; const wchar_t* oldVb; const wchar_t* newVb; const wchar_t* name; };
const Gi41Row kGi41[] = {
#include "gi41_table.inc"
};
const char* kMark57 = "; YomiFix57: ps-t0/t1/t2 -> ps-t6/t0/t1 (GB 20070 by ZaRe4p3r) - do not remove (undo uses it)";

// ------------------------------------------------------------------ helpers
bool SameDir(const std::wstring& a, const std::wstring& b) {
    auto norm = [](std::wstring s) { while (!s.empty() && (s.back() == L'\\' || s.back() == L'/')) s.pop_back(); return s; };
    return IEquals(norm(a), norm(b));
}
std::string ParseOrfixVersion(const std::string& data) {
    size_t p = Lower(data).find("orfix.ini version"); if (p == std::string::npos) return "";
    p += 17; while (p < data.size() && data[p] == ' ') ++p;
    size_t e = p; while (e < data.size() && (isdigit((unsigned char)data[e]) || data[e] == '.')) ++e;
    return data.substr(p, e - p);
}
int CmpVer(const std::string& a, const std::string& b) {
    size_t i = 0, j = 0;
    while (i < a.size() || j < b.size()) {
        long x = 0, y = 0;
        while (i < a.size() && a[i] != '.') x = x * 10 + (a[i++] - '0'); ++i;
        while (j < b.size() && b[j] != '.') y = y * 10 + (b[j++] - '0'); ++j;
        if (x != y) return x < y ? -1 : 1;
    }
    return 0;
}
std::wstring FindORFixFile(const std::wstring& dir, int depth = 0) {
    if (depth > 6) return L"";
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return L"";
    std::wstring found;
    do {
        std::wstring n = fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (!SkipDir(n)) { found = FindORFixFile(JoinPath(dir, n), depth + 1); } }
        else if (IEquals(n, L"ORFix.ini")) found = JoinPath(dir, n);
    } while (found.empty() && FindNextFileW(h, &fd));
    FindClose(h); return found;
}

} // namespace

// ================================================================== public API
std::vector<FixSection> ListFixSections(const std::wstring& modDir) {
    std::vector<FixSection> out; std::vector<std::pair<std::wstring, std::wstring>> files; CollectInis(modDir, L"", files);
    for (auto& f : files) {
        Ini d; if (!d.Load(f.first, f.second) || d.IsLibrary()) continue;
        for (auto& s : d.secs) {
            if (s.key.rfind("textureoverride", 0) != 0 && s.key.rfind("commandlist", 0) != 0) continue;
            FixSection fs; fs.file = f.second; fs.section = W(s.name);
            for (int i = s.start + 1; i < s.end; ++i) { int slot; std::string ref; std::string c = Code(d.lines[i]); if (ParseBind(c, slot, ref) && IsResourceRef(ref)) ++fs.bindings; if (IsFixRun(c)) fs.hasFix = true; }
            if (fs.bindings) out.push_back(fs);
        }
    }
    return out;
}

bool HasModFixBackup(const std::wstring& modDir) {
    std::wstring b = JoinPath(modDir, L"_yomi_fix_backup"); if (!IsDir(b)) return false;
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(JoinPath(b, L"*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return false;
    bool any = false;
    do { if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && fd.cFileName[0] != L'.' && !wcsstr(fd.cFileName, L".restored")) any = true; } while (!any && FindNextFileW(h, &fd));
    FindClose(h); return any;
}

bool RollbackModFix(const std::wstring& modDir, std::wstring& err) {
    std::wstring b = JoinPath(modDir, L"_yomi_fix_backup");
    std::vector<std::wstring> batches; WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(JoinPath(b, L"*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do { if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && fd.cFileName[0] != L'.' && !wcsstr(fd.cFileName, L".restored")) batches.push_back(fd.cFileName); } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    if (batches.empty()) { err = TT("gbfix.no_backup", L"Mod này chưa có bản sao lưu nào để khôi phục.", L"This mod has no backup to restore."); return false; }
    std::sort(batches.begin(), batches.end());
    std::wstring batch = JoinPath(b, batches.back()); std::string list;
    if (!ReadFileBytes(JoinPath(batch, L"_files.txt"), list)) { err = L"Thiếu _files.txt trong " + batch; return false; }
    size_t a = 0; int n = 0;
    while (a < list.size()) {
        size_t e = list.find('\n', a); std::string r = Trim(list.substr(a, e == std::string::npos ? std::string::npos : e - a)); a = e == std::string::npos ? list.size() : e + 1;
        if (r.empty()) continue;
        std::wstring rel = Utf8ToW(r); if (rel.find(L"..") != std::wstring::npos) continue;
        if (!CopyFileReplace(JoinPath(batch, rel), JoinPath(modDir, rel))) { err = L"Không khôi phục được " + rel; return false; }
        if (rel.size() > 4 && IEquals(rel.substr(rel.size() - 4), L".buf")) {   // 0.0.7 Gi72: VG remap undone -> allow it again
            size_t sl = rel.find_last_of(L"\\/");
            DeleteFileW(JoinPath(sl == std::wstring::npos ? modDir : JoinPath(modDir, rel.substr(0, sl)), L"_yomi_gi72_remap.txt").c_str());
        }
        ++n;
    }
    MoveFileW(batch.c_str(), (batch + L".restored").c_str());
    LOGI(L"ModFix rollback: %d file(s) restored from %ls", n, batch.c_str());
    return true;
}

// 0.0.7 GB 16433: table generated from the tool's source (gi72_table.inc). Until it is present the kind reports "not available".
#if __has_include("gi72_table.inc")
#include "gi72_table.inc"
static bool Gi72Ready() { return true; }
// Port of GIFixVersion72.py process_ini_file / update_version / apply_remap (forward direction):
//  per .ini: 4.1 hash swap -> VG remap of the *blend*.buf files next to the .ini when a remap trigger hash is present -> 4.3 -> 4.4-4.7
//  -> 5.4 -> 7.2. In each group a row with old == new that is present means "already updated" and ends that group (as the original).
//  Differences (safer): one Yomi backup batch for every touched .ini AND .buf (RollbackModFix restores all), the remap of a folder is done
//  once (marker "_yomi_gi72_remap.txt"), hashes are matched case-insensitively, nothing outside modDir is touched.
static bool RunGi72(const GameDef& g, const std::wstring& modDir, bool preview, ModFixReport& rep, std::wstring& err) {
    if (!IEquals(g.id ? g.id : L"", L"gi")) { err = TT("gbfix.gi_only", L"Công cụ này chỉ dành cho Genshin Impact.", L"This tool is for Genshin Impact only."); return false; }
    std::vector<std::pair<std::wstring, std::wstring>> files; CollectInis(modDir, L"", files);
    struct Out { std::wstring path, rel; std::string before, after; };
    std::vector<Out> outs;
    std::map<std::wstring, const Gi72Remap*> remapDirs;   // folder (relative) -> remap to apply
    for (auto& f : files) {
        std::string raw;
        if (!ReadFileBytes(f.first, raw)) { AddNote(rep, f.second, L"không đọc được — bỏ qua"); continue; }
        if (raw.size() >= 2 && (unsigned char)raw[0] == 0xFF && (unsigned char)raw[1] == 0xFE) { AddNote(rep, f.second, L"UTF-16 — bỏ qua"); continue; }
        ++rep.filesScanned;
        std::string data = raw, low = Lower(raw);
        auto lineOf = [&](size_t pos) { return 1 + (int)std::count(data.begin(), data.begin() + (std::min)(pos, data.size()), '\n'); };
        auto runGroup = [&](int gi) {
            const Gi72Group& G = kGi72Groups[gi];
            for (int r = 0; r < G.count; ++r) {
                const Gi72Hash& h = G.rows[r];
                if (!*h.oldH) continue;
                size_t pos = low.find(h.oldH);
                if (pos == std::string::npos) continue;
                if (!strcmp(h.oldH, h.newH)) { AddNote(rep, f.second, W(std::string("đã cập nhật ") + G.version)); return; }
                int line = lineOf(pos), n = 0;
                for (size_t q = pos; q != std::string::npos; q = low.find(h.oldH, q + 8)) { memcpy(&data[q], h.newH, 8); memcpy(&low[q], h.newH, 8); ++n; }
                rep.changes.push_back({ f.second, line, W(std::string("FIX-") + G.version), W(h.oldH),
                                        W(std::string(h.newH) + (*h.name ? std::string("  (") + h.name + ")" : std::string()) + (n > 1 ? " x" + std::to_string(n) : std::string())) });
            }
        };
        runGroup(0);                                                  // 4.1
        for (auto& rm : kGi72Remaps) if (low.find(rm.trigger) != std::string::npos) {   // VG remap trigger (checked after 4.1, like the original)
            size_t sl = f.second.find_last_of(L"\\/");
            std::wstring relDir = sl == std::wstring::npos ? std::wstring() : f.second.substr(0, sl);
            if (!remapDirs.count(relDir)) remapDirs[relDir] = &rm;
        }
        for (int gi = 1; gi < (int)(sizeof(kGi72Groups) / sizeof(kGi72Groups[0])); ++gi) runGroup(gi);
        if (data != raw) outs.push_back({ f.first, f.second, raw, data });
    }
    // blend buffers to remap
    struct Buf { std::wstring path, rel; std::string before, after; };
    std::vector<Buf> bufs;
    for (auto& rd : remapDirs) {
        std::wstring dir = rd.first.empty() || rd.first == L"." ? modDir : JoinPath(modDir, rd.first);
        if (PathExists(JoinPath(dir, L"_yomi_gi72_remap.txt"))) { AddNote(rep, rd.first, W(std::string("đã ánh xạ VG ") + rd.second->name + " trước đó — bỏ qua")); continue; }
        WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
        int found = 0;
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                std::wstring n = fd.cFileName, ln = n; for (auto& c : ln) c = (wchar_t)towlower(c);
                if (ln.find(L"blend") == std::wstring::npos || ln.find(L".buf") == std::wstring::npos || (ln.size() > 4 && ln.substr(ln.size() - 4) == L".bak")) continue;
                Buf b; b.path = JoinPath(dir, n); b.rel = rd.first.empty() || rd.first == L"." ? n : JoinPath(rd.first, n);
                if (!ReadFileBytes(b.path, b.before) || b.before.empty() || b.before.size() % 32) { AddNote(rep, b.rel, L"tệp blend không hợp lệ (không chia hết 32 byte) — bỏ qua"); continue; }
                b.after = b.before;
                int changed = 0;
                const Gi72Remap& rm = *rd.second;
                for (size_t i = 0; i < b.before.size(); i += 32)
                    for (int x = 0; x < 4; ++x) {
                        float w; uint32_t idx; memcpy(&w, &b.before[i + x * 4], 4); memcpy(&idx, &b.before[i + 16 + x * 4], 4);
                        if (w != 0.0f && idx < (uint32_t)rm.count) { uint32_t ni = (uint32_t)rm.map[idx]; if (ni != idx) ++changed; memcpy(&b.after[i + 16 + x * 4], &ni, 4); }
                    }
                ++found;
                rep.changes.push_back({ b.rel, 0, L"REMAP-41", W(std::string("VG ") + rm.name), std::to_wstring(changed) + L" chỉ số" });
                bufs.push_back(b);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        if (!found) AddNote(rep, rd.first, W(std::string("có hash của ") + rd.second->name + " nhưng không thấy tệp *blend*.buf"));
    }
    if (rep.changes.empty() && rep.notes.empty()) rep.notes.push_back(TT("gbfix.nothing", L"Không có gì cần sửa.", L"Nothing to fix."));
    rep.filesChanged = (int)(outs.size() + bufs.size());
    if (preview || (outs.empty() && bufs.empty())) return true;
    // one backup batch for everything, then write
    std::wstring batch = NewBatchDir(modDir); std::string list;
    for (auto& o : outs) { std::wstring d = JoinPath(batch, o.rel); if (!EnsureDir(ParentOf(d)) || !WriteFileBytes(d, o.before)) { err = L"Không sao lưu được " + o.rel; return false; } list += WToUtf8(o.rel) + "\n"; }
    for (auto& b : bufs) { std::wstring d = JoinPath(batch, b.rel); if (!EnsureDir(ParentOf(d)) || !WriteFileBytes(d, b.before)) { err = L"Không sao lưu được " + b.rel; return false; } list += WToUtf8(b.rel) + "\n"; }
    WriteFileBytes(JoinPath(batch, L"_files.txt"), list);
    bool ok = true;
    for (auto& o : outs) ok = WriteFileBytes(o.path, o.after) && ok;
    for (auto& b : bufs) ok = WriteFileBytes(b.path, b.after) && ok;
    if (!ok) {
        for (auto& o : outs) WriteFileBytes(o.path, o.before);
        for (auto& b : bufs) WriteFileBytes(b.path, b.before);
        err = L"Không ghi được tệp — đã khôi phục bản gốc"; return false;
    }
    for (auto& rd : remapDirs) {
        std::wstring dir = rd.first.empty() || rd.first == L"." ? modDir : JoinPath(modDir, rd.first);
        bool any = false; for (auto& b : bufs) if (IStartsWith(b.path, dir + L"\\")) any = true;
        if (any) WriteFileBytes(JoinPath(dir, L"_yomi_gi72_remap.txt"), std::string("GB 16433 VG remap ") + rd.second->name + " (Yomi)\n");
    }
    rep.backupDir = batch;
    LOGI(L"ModFix Gi72 on %ls: %d change(s), %zu ini + %zu buf, backup %ls", modDir.c_str(), (int)rep.changes.size(), outs.size(), bufs.size(), batch.c_str());
    return true;
}
#else
static bool Gi72Ready() { return false; }
static bool RunGi72(const GameDef&, const std::wstring&, bool, ModFixReport&, std::wstring& err) { err = L"Gi72 not built"; return false; }
#endif
bool RunModFix(const GameDef& g, const std::wstring& modDir, ModFixKind kind, bool preview, ModFixReport& rep, std::wstring& err,
               const std::vector<FixSection>* onlySections) {
    rep = ModFixReport{};
    if (modDir.empty() || !IsDir(modDir)) { err = L"Thư mục mod không tồn tại."; return false; }
    if (SameDir(modDir, ModsDir(g)) || SameDir(modDir, ImporterDir(g))) {
        err = TT("gbfix.pick_one", L"Hãy chọn đúng MỘT mod (không chạy trên cả thư mục Mods — có thể làm hỏng mọi mod).",
                 L"Pick exactly ONE mod (running on the whole Mods folder can break every mod)."); return false;
    }
    if (kind == ModFixKind::Gi72 && !Gi72Ready()) {
        err = TT("gbfix.gi72_pending", L"Sửa mod 7.2 (GB 16433) chưa có bảng hash trong bản này.", L"The 7.2 fix (GB 16433) has no hash table in this build yet.");
        return false;
    }
    if (kind == ModFixKind::Gi72) return RunGi72(g, modDir, preview, rep, err);
    std::vector<std::pair<std::wstring, std::wstring>> files; CollectInis(modDir, L"", files);
    std::vector<Ini> docs(files.size()); std::vector<std::pair<Ini*, std::vector<std::string>>> changed;
    for (size_t fi = 0; fi < files.size(); ++fi) {
        Ini& d = docs[fi];
        if (!d.Load(files[fi].first, files[fi].second)) { AddNote(rep, files[fi].second, L"không đọc được (UTF-16 hoặc lỗi I/O) — bỏ qua"); continue; }
        ++rep.filesScanned;
        if (d.IsLibrary()) { AddNote(rep, d.rel, L"thư viện dùng chung (namespace " + W(d.Namespace()) + L") — không sửa"); continue; }
        Edit e; size_t before = rep.changes.size();
        switch (kind) {
        case ModFixKind::ORFix:
        case ModFixKind::ORFixComplex: {
            if (!d.dups.empty() && kind == ModFixKind::ORFix) { AddNote(rep, d.rel, L"có section trùng tên (SAFE-001) — dùng chế độ mod phức tạp"); break; }
            bool hasTexFx = Lower(d.raw).find("commandlist\\texfx\\") != std::string::npos;
            for (auto& s : d.secs) {
                if (kind == ModFixKind::ORFixComplex) {
                    bool chosen = !onlySections;
                    if (onlySections) for (auto& o : *onlySections) if (IEquals(o.file, d.rel) && IEquals(o.section, W(s.name))) chosen = true;
                    if (!chosen) continue;
                    if (s.key.rfind("textureoverride", 0) != 0 && s.key.rfind("commandlist", 0) != 0) continue;
                } else if (!CharacterSection(s)) continue;
                ScanSectionFix(d, s, e, rep, hasTexFx);
            }
            break;
        }
        case ModFixKind::FaceFix:
            for (auto& s : d.secs) {
                if (!FaceSection(d, s)) continue;
                bool hasThis = false;
                for (int i = s.start + 1; i < s.end; ++i) { std::string k, v; if (KV(d.lines[i], k, v) && k == "this") hasThis = true; }
                if (hasThis) { AddNote(rep, d.rel, W("[" + s.name + "] đã có 'this =' — bỏ qua")); continue; }
                for (int i = s.start + 1; i < s.end; ++i) {
                    int slot; std::string ref;
                    if (!ParseBind(Code(d.lines[i]), slot, ref) || slot != 0 || !IsResourceRef(ref)) continue;
                    std::string l = d.lines[i]; size_t p = Lower(l).find("ps-t0");
                    std::string nl = l.substr(0, p) + "this" + l.substr(p + 5);
                    e.replace[i] = nl;
                    rep.changes.push_back({ d.rel, i + 1, L"FACE-001", W(Trim(l)), W(Trim(nl)) });
                }
            }
            break;
        case ModFixKind::Slot57:
        case ModFixKind::Slot57Undo: {
            // markers: ours "; YomiFix57..." or the original 57fix ";5.7modified" (GB 20070) — both are undone the same way
            bool marked = !d.lines.empty() && (d.lines[0].rfind("; YomiFix57", 0) == 0 || Trim(d.lines[0]) == ";5.7modified");
            if (kind == ModFixKind::Slot57 && marked) { AddNote(rep, d.rel, L"đã sửa 5.7 trước đó — bỏ qua"); break; }
            if (kind == ModFixKind::Slot57Undo && !marked) break;
            static const int fwd[3] = { 6, 0, 1 };
            for (auto& s : d.secs) {
                if (s.key.rfind("textureoverride", 0) != 0 && s.key.rfind("commandlist", 0) != 0) continue;
                for (int i = s.start + 1; i < s.end; ++i) {
                    int slot; std::string ref; if (!ParseBind(Code(d.lines[i]), slot, ref)) continue;
                    int to = -1;
                    if (kind == ModFixKind::Slot57) { if (slot <= 2) to = fwd[slot]; }
                    else { if (slot == 6) to = 0; else if (slot == 0) to = 1; else if (slot == 1) to = 2; }
                    if (to < 0) continue;
                    std::string l = d.lines[i]; std::string ll = Lower(l); std::string from = "ps-t" + std::to_string(slot);
                    size_t p = ll.find(from); if (p == std::string::npos) continue;
                    std::string nl = l.substr(0, p) + "ps-t" + std::to_string(to) + l.substr(p + from.size());
                    e.replace[i] = nl;
                    rep.changes.push_back({ d.rel, i + 1, kind == ModFixKind::Slot57 ? L"FIX-57" : L"FIX-57-UNDO", W(Trim(l)), W(Trim(nl)) });
                }
            }
            if (rep.changes.size() > before) { if (kind == ModFixKind::Slot57) e.prepend.push_back(kMark57); else e.remove.insert(0); }
            break;
        }
        case ModFixKind::Gi72:
            break;   // handled by Gi72Ready() above until gi72_table.inc exists
        case ModFixKind::Gi41: {
            // GB 14912: if the .ini mentions a pre-4.1 draw VB hash (or, failing that, a position hash) of a known character and the
            // 4.1 hash is not there yet, append "[TextureOverride41FixVertexLimitRaise<n>] hash = <new>". Already fixed = skipped.
            if (!IEquals(g.id ? g.id : L"", L"gi")) { AddNote(rep, d.rel, L"4.1 Fix chỉ dành cho Genshin Impact — bỏ qua"); break; }
            std::string low = Lower(d.raw);
            std::vector<const Gi41Row*> hits;
            for (auto& r : kGi41) if (low.find(WToUtf8(r.oldVb)) != std::string::npos) hits.push_back(&r);
            bool byPos = hits.empty();
            if (byPos) for (auto& r : kGi41) if (low.find(WToUtf8(r.pos)) != std::string::npos) hits.push_back(&r);
            if (hits.empty()) break;   // character not recognised (NPCs/weapons are not in the table)
            int counter = 0; for (auto& sec : d.secs) if (sec.key.rfind("textureoverride41fixvertexlimitraise", 0) == 0) ++counter;
            std::set<std::string> added;
            std::vector<std::string> extra;
            for (auto* r : hits) {
                std::string nv = WToUtf8(r->newVb);
                if (low.find(nv) != std::string::npos || added.count(nv)) { AddNote(rep, d.rel, W("đã có hash 4.1 của " + WToUtf8(r->name) + " — bỏ qua")); continue; }
                added.insert(nv);
                extra.push_back("");
                extra.push_back("; 4.1 Character Fix (" + WToUtf8(r->name) + ") - GB 14912 SilentNightSound, via Yomi");
                extra.push_back("[TextureOverride41FixVertexLimitRaise" + std::to_string(counter++) + "]");
                extra.push_back("hash = " + nv);
                rep.changes.push_back({ d.rel, (int)d.lines.size(), L"FIX-41", W(std::string(byPos ? "position " : "draw vb ") + WToUtf8(byPos ? r->pos : r->oldVb)),
                                        W("hash = " + nv + "  (" + WToUtf8(r->name) + ")") });
            }
            if (!extra.empty()) e.after[(int)d.lines.size() - 1] = extra;
            break;
        }
        }
        if (rep.changes.size() > before) changed.push_back({ &d, ApplyEdit(d, e) });
    }
    if (rep.changes.empty() && rep.notes.empty()) rep.notes.push_back(TT("gbfix.nothing", L"Không có gì cần sửa.", L"Nothing to fix."));
    if (preview) { rep.filesChanged = (int)changed.size(); return true; }
    if (!CommitFiles(modDir, changed, rep, err)) return false;
    LOGI(L"ModFix kind=%d on %ls: %d change(s) in %d file(s), backup %ls", (int)kind, modDir.c_str(), (int)rep.changes.size(), rep.filesChanged, rep.backupDir.c_str());
    return true;
}

bool EnsureORFixLibrary(const GameDef& g, std::wstring& version, std::wstring& err) {
    if (!IEquals(g.id, L"gi")) { err = TT("gbfix.orfix_gi_only", L"ORFix.ini chỉ dành cho Genshin Impact (GIMI).", L"ORFix.ini is for Genshin Impact (GIMI) only."); return false; }
    std::wstring src;
    for (const wchar_t* rel : { L"tools\\ORFix\\ORFix.ini", L"..\\tools\\ORFix\\ORFix.ini", L"..\\..\\tools\\ORFix\\ORFix.ini" }) {
        std::wstring p = JoinPath(ExeDir(), rel); if (PathExists(p)) { src = p; break; }
    }
    std::string data; if (src.empty() || !ReadFileBytes(src, data)) { err = L"Thiếu tools\\ORFix\\ORFix.ini cạnh ứng dụng."; return false; }
    std::string newVer = ParseOrfixVersion(data);
    std::wstring mods = ModsDir(g); if (!EnsureDir(mods)) { err = L"Không tạo được " + mods; return false; }
    std::wstring dst = FindORFixFile(mods); if (dst.empty()) dst = JoinPath(JoinPath(mods, L"ORFix"), L"ORFix.ini");
    std::string old; std::string oldVer = ReadFileBytes(dst, old) ? ParseOrfixVersion(old) : "";
    if (!old.empty() && !oldVer.empty() && CmpVer(oldVer, newVer) >= 0) { version = Utf8ToW(oldVer); return true; }
    if (!old.empty()) WriteFileBytes(dst + L".yomi.bak", old);
    if (!EnsureDir(ParentOf(dst)) || !WriteFileBytes(dst, data)) { err = L"Không ghi được " + dst; return false; }
    std::wstring lic = JoinPath(ParentOf(src), L"LICENSE");
    if (PathExists(lic)) CopyFileReplace(lic, JoinPath(ParentOf(dst), L"LICENSE-ORFix-MPL-2.0.txt"));
    version = Utf8ToW(newVer);
    LOGI(L"ORFix.ini %ls -> %ls (%ls)", oldVer.empty() ? L"(none)" : Utf8ToW(oldVer).c_str(), version.c_str(), dst.c_str());
    return true;
}

// ------------------------------------------------------------------ Add_Skin merge (GB 18776)
// Child k: all its sections are renamed "<Name>_YS<k>", every reference to them is renamed too, Resource filenames get the
// relative folder prefix, $vars become $<var>_ys<k>, and the body of [TextureOverride*]/[ShaderOverride*] is wrapped in
// "if $swapvar == k ... endif" (hash/match_* lines stay outside). The master owns [Constants] $swapvar + [KeySwap] cycle.
bool MergeSkinsIntoMaster(const std::wstring& masterIni, const std::vector<std::wstring>& newInis, const std::wstring& cycleKey,
                          bool preview, ModFixReport& rep, std::wstring& err) {
    rep = ModFixReport{};
    if (newInis.empty()) { err = L"Chưa chọn skin nào để gộp."; return false; }
    std::wstring masterDir = ParentOf(masterIni);
    std::string master; bool exists = ReadFileBytes(masterIni, master);
    int base = 0; // existing merged skins
    if (exists) {
        size_t p = master.find("; YomiMerge count="); if (p != std::string::npos) base = atoi(master.c_str() + p + 18);
        else if (!master.empty()) { err = L"Tệp master đã có nội dung không phải do Yomi gộp — chọn tên tệp master mới."; return false; }
    }
    std::string key = WToUtf8(cycleKey.empty() ? std::wstring(L"VK_ADD") : cycleKey);
    std::string body, consts;
    std::vector<Ini> kids(newInis.size());
    for (size_t k = 0; k < newInis.size(); ++k) {
        int idx = base + (int)k; Ini& d = kids[k];
        std::wstring rel = newInis[k];
        if (!IStartsWith(newInis[k], masterDir + L"\\")) { err = L"Skin phải nằm trong thư mục của tệp master: " + newInis[k]; return false; }
        rel = newInis[k].substr(masterDir.size() + 1);
        if (!d.Load(newInis[k], rel)) { err = L"Không đọc được " + rel; return false; }
        if (!d.Namespace().empty()) { err = L"Skin dùng namespace (" + W(d.Namespace()) + L") — chưa hỗ trợ gộp: " + rel; return false; }
        std::string sfx = "_YS" + std::to_string(idx), varSfx = "_ys" + std::to_string(idx);
        std::string folder = WToUtf8(ParentOf(rel)); if (folder == WToUtf8(rel)) folder.clear();
        std::set<std::string> names; for (auto& s : d.secs) names.insert(s.key);
        auto renameRefs = [&](std::string line) {
            // section references: tokens starting with Resource/CommandList/CustomShader that name a local section
            std::string out; size_t i = 0;
            while (i < line.size()) {
                if (isalpha((unsigned char)line[i]) && (i == 0 || !(isalnum((unsigned char)line[i - 1]) || line[i - 1] == '_' || line[i - 1] == '\\'))) {
                    size_t j = i; while (j < line.size() && (isalnum((unsigned char)line[j]) || line[j] == '_' || line[j] == '.' || line[j] == '-')) ++j;
                    std::string tok = line.substr(i, j - i); std::string lt = Lower(tok);
                    if (names.count(lt) && (lt.rfind("resource", 0) == 0 || lt.rfind("commandlist", 0) == 0 || lt.rfind("customshader", 0) == 0)) tok += sfx;
                    out += tok; i = j; continue;
                }
                if (line[i] == '$' && i + 1 < line.size() && (isalpha((unsigned char)line[i + 1]) || line[i + 1] == '_')) {
                    size_t j = i + 1; while (j < line.size() && (isalnum((unsigned char)line[j]) || line[j] == '_')) ++j;
                    std::string var = line.substr(i, j - i);
                    out += (Lower(var) == "$swapvar") ? var : var + varSfx; i = j; continue;
                }
                out += line[i++];
            }
            return out;
        };
        body += "\n; ---- skin " + std::to_string(idx) + ": " + WToUtf8(rel) + "\n";
        for (auto& s : d.secs) {
            if (s.key == "constants") {
                for (int i = s.start + 1; i < s.end; ++i) if (!Code(d.lines[i]).empty()) consts += renameRefs(d.lines[i]) + "\n";
                continue;
            }
            if (s.key == "present") { AddNote(rep, rel, L"[Present] gộp kèm điều kiện $swapvar"); }
            bool wrap = s.key.rfind("textureoverride", 0) == 0 || s.key.rfind("shaderoverride", 0) == 0 || s.key == "present";
            bool isKey = s.key.rfind("key", 0) == 0;
            body += "[" + s.name + sfx + "]\n";
            if (isKey) {
                bool hasCond = false;
                for (int i = s.start + 1; i < s.end; ++i) { std::string k, v; if (KV(d.lines[i], k, v) && k == "condition") hasCond = true; }
                for (int i = s.start + 1; i < s.end; ++i) {
                    std::string k, v, l = renameRefs(d.lines[i]);
                    if (hasCond && KV(d.lines[i], k, v) && k == "condition") l = Indent(l) + "condition = $swapvar == " + std::to_string(idx) + " && (" + renameRefs(v) + ")";
                    body += l + "\n";
                }
                if (!hasCond) body += "condition = $swapvar == " + std::to_string(idx) + "\n";
                continue;
            }
            std::vector<std::string> outside, inside;
            for (int i = s.start + 1; i < s.end; ++i) {
                std::string k, v, l = d.lines[i];
                if (KV(l, k, v) && s.key.rfind("resource", 0) == 0 && k == "filename" && !folder.empty()) {
                    std::string fn = v; bool q = fn.size() >= 2 && fn.front() == '"';
                    if (q) fn = fn.substr(1, fn.size() - 2);
                    l = Indent(l) + "filename = " + (q ? "\"" : "") + folder + "\\" + fn + (q ? "\"" : "");
                    outside.push_back(l); continue;
                }
                l = renameRefs(l);
                bool head = KV(d.lines[i], k, v) && (k == "hash" || k.rfind("match_", 0) == 0 || k == "filter_index" || k == "allow_duplicate_hash" || k == "checktextureoverride");
                if (!wrap || head || Code(l).empty()) outside.push_back(l); else inside.push_back("\t" + l);
            }
            // keep comments/blank lines in place for non-wrapped sections, but drop trailing blanks
            for (auto& l : outside) body += l + "\n";
            if (wrap && !inside.empty()) {
                body += "if $swapvar == " + std::to_string(idx) + "\n";
                for (auto& l : inside) body += l + "\n";
                body += "endif\n";
            }
        }
        ModFixChange c; c.file = rel; c.ruleId = L"MERGE"; c.before = L"(tệp riêng)"; c.after = L"skin #" + std::to_wstring(idx) + L" trong " + FileNameOf(masterIni);
        rep.changes.push_back(c); ++rep.filesScanned;
    }
    int total = base + (int)newInis.size();
    std::string cyc; for (int i = 0; i < total; ++i) cyc += (i ? "," : "") + std::to_string(i);
    std::string out;
    std::string oldBody, oldConsts;
    if (exists && base > 0) { // keep previous merged skins (between markers)
        size_t b = master.find("; ==== YomiMerge body ===="); if (b != std::string::npos) oldBody = master.substr(b + 27);
        size_t c1 = master.find("; ==== YomiMerge constants ===="), c2 = master.find("; ==== end constants ====");
        if (c1 != std::string::npos && c2 != std::string::npos) oldConsts = master.substr(c1 + 32, c2 - c1 - 32);
    }
    out += "; Merged by Yomi-Game Mod Launcher (Add_Skin idea by beast_w11 / CODER-T101, GB 18776)\n";
    out += "; YomiMerge count=" + std::to_string(total) + "\n\n[Constants]\nglobal persist $swapvar = 0\n";
    out += "; ==== YomiMerge constants ====\n" + oldConsts + consts + "; ==== end constants ====\n\n";
    out += "[KeySwap]\nkey = " + key + "\ntype = cycle\n$swapvar = " + cyc + "\n\n";
    out += "; ==== YomiMerge body ====\n" + oldBody + body;
    if (preview) { rep.filesChanged = (int)newInis.size() + 1; return true; }
    // backup originals (+ old master), write master, disable children
    std::wstring batch = NewBatchDir(masterDir); std::string list;
    for (auto& d : kids) { std::wstring dst = JoinPath(batch, d.rel); EnsureDir(ParentOf(dst)); WriteFileBytes(dst, d.raw); list += WToUtf8(d.rel) + "\n"; }
    if (exists) { std::wstring mrel = FileNameOf(masterIni); WriteFileBytes(JoinPath(batch, mrel), master); list += WToUtf8(mrel) + "\n"; }
    WriteFileBytes(JoinPath(batch, L"_files.txt"), list);
    if (!WriteFileBytes(masterIni, out)) { err = L"Không ghi được " + masterIni; return false; }
    for (auto& d : kids) {
        std::wstring dis = JoinPath(ParentOf(d.path), L"DISABLED_" + FileNameOf(d.path));
        if (!MoveFileExW(d.path.c_str(), dis.c_str(), MOVEFILE_REPLACE_EXISTING)) AddNote(rep, d.rel, L"không đổi tên được thành DISABLED_ — hãy tắt thủ công");
    }
    rep.backupDir = batch; rep.filesChanged = (int)newInis.size() + 1;
    LOGI(L"Merged %d skin(s) into %ls (total %d, key %ls)", (int)newInis.size(), masterIni.c_str(), total, Utf8ToW(key).c_str());
    return true;
}


// ------------------------------------------------------------------ 0.0.6 GB 15928: merge with per-skin transparency
// golanah921's fix renames each merged mod's [CustomShaderTransparency] to [CustomShaderTransparency.<n>] so every skin keeps its own
// blend settings. MergeSkinsIntoMaster already gives every local CustomShader*/CommandList*/Resource* section a per-skin suffix
// (_YS<n>) and renames the references, so transparency stays per skin. keepTransparency=false is kept for API symmetry (same output).
bool MergeSkinsIntoMaster2(const std::wstring& masterIni, const std::vector<std::wstring>& newInis, const std::wstring& cycleKey,
                           bool keepTransparency, bool preview, ModFixReport& rep, std::wstring& err) {
    std::vector<std::pair<std::wstring, int>> transp;
    for (auto& f : newInis) {
        std::string raw; if (!ReadFileBytes(f, raw)) continue;
        std::string low = Lower(raw); int n = 0; size_t p = 0;
        while ((p = low.find("[customshadertransparency", p)) != std::string::npos) { ++n; ++p; }
        if (n) transp.push_back({ FileNameOf(f), n });
    }
    if (!MergeSkinsIntoMaster(masterIni, newInis, cycleKey, preview, rep, err)) return false;
    for (auto& t : transp)
        AddNote(rep, t.first, std::wstring(keepTransparency ? L"giữ riêng " : L"") + std::to_wstring(t.second) +
                L" section CustomShaderTransparency (đổi tên _YS<n>, độ trong suốt riêng — GB 15928)");
    if (!transp.empty()) AddNote(rep, L"", L"Nếu phần trong suốt bị mất sau khi gộp: chép match_first_index của mod không trong suốt sang mod trong suốt rồi gộp lại (hướng dẫn GB 15928).");
    return true;
}

// ------------------------------------------------------------------ 0.0.6 GB 16145: NSFW ON/OFF toggle for merged skins (Freyzer)
static const char* kNsfwWatermark = ";NSFW Filter added by NSFW ON/OFF Toggle Script, by Freyzer (https://gamebanana.com/tools/16145) - via Yomi-Game Mod Launcher";
static const char* kNsfwToggleIni =
    "; NSFW Toggle (GameBanana 16145 by Freyzer, via Yomi-Game Mod Launcher). Press '%KEY%' to toggle the global NSFW variable.\n"
    "; It can enable or disable cycling through NSFW skins. NSFW skins need to have 'NSFW' in their folder name.\n\n"
    "namespace = NSFWtoggle\n\n[Constants]\nglobal persist $nsfw = 0\nglobal $creditinfo = 0\n\n"
    "[KeySwapNSFW]\nkey = %KEY%\ntype = cycle\n$nsfw = 0,1\n$creditinfo = 0\n\n[Present]\nrun = CommandListCreditInfo\n\n"
    "[CommandListCreditInfo]\nif $creditinfo == 0\n\tif $nsfw == 0\n\t\tpre Resource\\ShaderFixes\\help.ini\\Notification = ResourceCreditInfo.0\n"
    "\telse\n\t\tpre Resource\\ShaderFixes\\help.ini\\Notification = ResourceCreditInfo.1\n\tendif\n"
    "\tpre run = CustomShader\\ShaderFixes\\help.ini\\FormatText\n\tpre $\\ShaderFixes\\help.ini\\notification_timeout = time + 5.0\n"
    "\t$creditinfo = 1\nendif\n\n[ResourceCreditInfo.0]\ntype = Buffer\ndata = \"NSFW Filter Script - NSFW Skins: OFF\"\n\n"
    "[ResourceCreditInfo.1]\ntype = Buffer\ndata = \"NSFW Filter Script - NSFW Skins: ON\"\n";

bool ApplyNsfwToggle(const GameDef& g, const std::wstring& masterIni, const std::wstring& toggleKey, bool includeVanilla,
                     bool preview, ModFixReport& rep, std::wstring& err) {
    rep = ModFixReport{}; err.clear();
    std::wstring dir = ParentOf(masterIni);
    Ini d;
    if (!d.Load(masterIni, FileNameOf(masterIni))) { err = L"Không đọc được " + masterIni; return false; }
    rep.filesScanned = 1;
    for (size_t i = 0; i < d.lines.size() && i < 12; ++i)
        if (d.lines[i].find(";NSFW Filter added") == 0) { err = L"Tệp này đã có NSFW ON/OFF — dùng Hoàn tác trước nếu muốn làm lại."; return false; }
    // [KeySwap] / [KeySwapvar] block and its $swapvar cycle
    const Sec* ks = nullptr;
    for (auto& s : d.secs) if (s.key == "keyswap" || s.key == "keyswapvar") { ks = &s; break; }
    if (!ks) { err = L"Không thấy [KeySwap] — chọn tệp .ini của mod đã gộp (merged)."; return false; }
    std::vector<int> cycle;
    for (int i = ks->start + 1; i < ks->end; ++i) {
        std::string k, v; if (!KV(d.lines[i], k, v) || k != "$swapvar") continue;
        size_t a = 0; while (a < v.size()) { size_t c = v.find(',', a); std::string t = Trim(v.substr(a, c == std::string::npos ? std::string::npos : c - a));
            if (!t.empty() && isdigit((unsigned char)t[0])) cycle.push_back(atoi(t.c_str())); if (c == std::string::npos) break; a = c + 1; }
    }
    if (cycle.empty()) { err = L"[KeySwap] không có danh sách $swapvar."; return false; }
    // skin index -> folder name: Yomi merge comments, else folder order (merge script order), +1 when vanilla is skin 0
    std::map<int, std::string> names;
    for (auto& l : d.lines) {
        if (l.rfind("; ---- skin ", 0) != 0) continue;
        int idx = atoi(l.c_str() + 12); size_t c = l.find(": "); if (c == std::string::npos) continue;
        std::string rel = l.substr(c + 2); size_t b = rel.find('\\'); names[idx] = b == std::string::npos ? rel : rel.substr(0, b);
    }
    if (names.empty()) {
        std::vector<std::wstring> folders;
        WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                std::wstring n = fd.cFileName;
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || n == L"." || n == L"..") continue;
                std::wstring ln = n; for (auto& c : ln) c = (wchar_t)towlower(c);
                if (ln.find(L"disabled") != std::wstring::npos || ln == L"_yomi_fix_backup" || ln == L"_yomi_tex_backup") continue;
                folders.push_back(n);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        std::sort(folders.begin(), folders.end(), [](const std::wstring& a, const std::wstring& b) { return Lower(WToUtf8(a)) < Lower(WToUtf8(b)); });
        for (size_t i = 0; i < folders.size(); ++i) names[(int)i + (includeVanilla ? 1 : 0)] = WToUtf8(folders[i]);
        if (includeVanilla) names[0] = "Vanilla";
    }
    std::vector<int> sfw, all;
    std::vector<int> nsfw;
    for (int c : cycle) {
        auto it = names.find(c); if (it == names.end()) continue;
        bool isN = Lower(it->second).find("nsfw") != std::string::npos && !(includeVanilla && c == 0);
        all.push_back(c); (isN ? nsfw : sfw).push_back(c);
        rep.changes.push_back({ d.rel, 0, isN ? L"NSFW" : L"SFW", std::to_wstring(c), W(it->second) });
    }
    if (nsfw.empty()) { err = L"Không có skin NSFW: đổi tên thư mục skin NSFW sao cho có chữ \"NSFW\" rồi thử lại."; return false; }
    if (sfw.empty()) { err = L"Cần ít nhất 1 skin an toàn (SFW) để chuyển sang khi tắt NSFW."; return false; }
    auto join = [](const std::vector<int>& v) { std::string s; for (size_t i = 0; i < v.size(); ++i) s += (i ? "," : "") + std::to_string(v[i]); return s; };
    const std::string offC = " && $\\NSFWtoggle\\nsfw == 0", onC = " && $\\NSFWtoggle\\nsfw == 1";
    bool hasActive = Lower(d.raw).find("$active") != std::string::npos;
    // build the two key blocks
    std::vector<std::string> offB, onB;
    bool hadCond = false;
    for (int i = ks->start; i < ks->end; ++i) {
        std::string l = d.lines[i], k, v;
        if (i == ks->start) { offB.push_back(l); onB.push_back("[" + ks->name + "NSFW]"); continue; }
        if (KV(l, k, v) && k == "condition") { hadCond = true; offB.push_back(Indent(l) + "condition = " + v + offC); onB.push_back(Indent(l) + "condition = " + v + onC); continue; }
        if (KV(l, k, v) && k == "$swapvar") { offB.push_back(Indent(l) + "$swapvar = " + join(sfw)); onB.push_back(Indent(l) + "$swapvar = " + join(all)); continue; }
        offB.push_back(l); onB.push_back(l);
    }
    while (!offB.empty() && Trim(offB.back()).empty()) { offB.pop_back(); onB.pop_back(); }
    if (!hadCond) { offB.insert(offB.begin() + 1, "condition = $\\NSFWtoggle\\nsfw == 0"); onB.insert(onB.begin() + 1, "condition = $\\NSFWtoggle\\nsfw == 1"); }
    std::string cond; for (size_t i = 0; i < nsfw.size(); ++i) cond += (i ? " || " : "") + std::string("$swapvar == ") + std::to_string(nsfw[i]);
    std::vector<std::string> reset = { "if (" + std::string(hasActive ? "$active == 1 && " : "") + "$\\NSFWtoggle\\nsfw == 0 && (" + cond + "))",
                                       "    $swapvar = " + std::to_string(sfw.front()), "endif" };
    std::vector<std::string> out = { kNsfwWatermark };
    const Sec* present = nullptr; for (auto& s : d.secs) if (s.key == "present") { present = &s; break; }
    for (int i = 0; i < (int)d.lines.size(); ++i) {
        if (i == ks->start) { for (auto& l : offB) out.push_back(l); out.push_back(""); for (auto& l : onB) out.push_back(l); out.push_back(""); i = ks->end - 1; continue; }
        out.push_back(d.lines[i]);
        if (present && i == present->start) for (auto& l : reset) out.push_back(l);
    }
    if (!present) { out.push_back(""); out.push_back("[Present]"); for (auto& l : reset) out.push_back(l); }
    rep.changes.push_back({ d.rel, ks->start + 1, L"NSFW-TOGGLE", W("$swapvar = " + join(cycle)), W("OFF: " + join(sfw) + "   ON: " + join(all)) });
    std::wstring tog = JoinPath(ModsDir(g), L"nsfw_toggle.ini");
    bool needTog = !PathExists(tog);
    if (needTog) rep.changes.push_back({ L"Mods\\nsfw_toggle.ini", 0, L"NSFW-GLOBAL", L"(chưa có)", L"phím " + (toggleKey.empty() ? std::wstring(L"n") : toggleKey) });
    if (preview) { rep.filesChanged = 1 + (needTog ? 1 : 0); return true; }
    std::vector<std::pair<Ini*, std::vector<std::string>>> changed = { { &d, out } };
    if (!CommitFiles(dir, changed, rep, err)) return false;
    if (needTog) {
        std::string t = kNsfwToggleIni, key = WToUtf8(toggleKey.empty() ? std::wstring(L"n") : toggleKey); size_t p;
        while ((p = t.find("%KEY%")) != std::string::npos) t.replace(p, 5, key);
        EnsureDir(ModsDir(g));
        if (!WriteFileBytes(tog, t)) AddNote(rep, L"nsfw_toggle.ini", L"không ghi được vào thư mục Mods");
        else rep.filesChanged++;
    }
    AddNote(rep, L"", L"Nhấn " + (toggleKey.empty() ? std::wstring(L"N") : toggleKey) + L" trong game để bật/tắt skin NSFW, rồi F10 để nạp lại. Hoàn tác = Khôi phục bản sao lưu.");
    LOGI(L"NSFW toggle added to %ls (sfw %d, nsfw %d)", masterIni.c_str(), (int)sfw.size(), (int)nsfw.size());
    return true;
}


// ------------------------------------------------------------------ GTA V AddedPeds (DeathOverload, gta5-mods.com)
bool GenerateAddedPeds(const std::wstring& csvPath, std::wstring& iniText, int& count, std::wstring& err) {
    std::wstring text; count = 0; iniText.clear();
    if (!ReadTextFile(csvPath, text)) { err = L"Không đọc được " + csvPath; return false; }
    std::string data = WToUtf8(text); size_t a = 0; int lineNo = 0; std::string keys[4]; std::string out;
    while (a <= data.size()) {
        size_t e = data.find('\n', a); std::string l = data.substr(a, e == std::string::npos ? std::string::npos : e - a);
        a = e == std::string::npos ? data.size() + 1 : e + 1;
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (l.empty() || l[0] == ';') continue;            // .bat: eol=; (comment) ; for /f skips empty lines
        std::vector<std::string> f; size_t p = 0;
        while (true) { size_t c = l.find(',', p); f.push_back(l.substr(p, c == std::string::npos ? std::string::npos : c - p)); if (c == std::string::npos) break; p = c + 1; }
        std::vector<std::string> t; for (auto& x : f) if (!x.empty()) t.push_back(x);   // for /f delims=, collapses empty fields
        if (t.size() > 4) { std::string rest = t[3]; for (size_t i = 4; i < t.size(); ++i) rest += "," + t[i]; t.resize(3); t.push_back(rest); }
        while (t.size() < 4) t.push_back("");
        if (++lineNo == 1) { for (int i = 0; i < 4; ++i) keys[i] = Trim(t[i]); continue; }
        auto sub = [&](std::string v) {
            for (int i = 0; i < 4; ++i) { std::string ph = "%" + std::to_string(i + 1); size_t q;
                while ((q = v.find(ph)) != std::string::npos) v.replace(q, ph.size(), t[i]); }
            return v;
        };
        std::string k3 = sub(t[2]), k4 = sub(t[3]);
        out += keys[1] + t[0] + "=" + t[1] + "\r\n" + keys[2] + t[0] + "=" + k3 + "\r\n" + keys[3] + t[0] + "=" + k4 + "\r\n";
        ++count;
    }
    if (lineNo == 0) { err = L"Tệp CSV trống."; return false; }
    iniText = Utf8ToW(out); return true;
}

bool ImportAddedPeds(const std::wstring& trainerIni, const std::wstring& iniText, bool preview, std::wstring& err) {
    Ini d; if (!d.Load(trainerIni, FileNameOf(trainerIni))) { err = L"Không đọc được trainerv.ini: " + trainerIni; return false; }
    std::vector<std::string> body; std::string t = WToUtf8(iniText); size_t a = 0;
    while (a < t.size()) { size_t e = t.find('\n', a); std::string l = t.substr(a, e == std::string::npos ? std::string::npos : e - a); if (!l.empty() && l.back() == '\r') l.pop_back(); if (!l.empty()) body.push_back(l); a = e == std::string::npos ? t.size() : e + 1; }
    std::vector<std::string> out; auto it = d.by.find("addedpeds");
    if (it == d.by.end()) { out = d.lines; if (!out.empty() && !Trim(out.back()).empty()) out.push_back(""); out.push_back("[AddedPeds]"); out.insert(out.end(), body.begin(), body.end()); }
    else {
        const Sec& s = d.secs[it->second];
        out.assign(d.lines.begin(), d.lines.begin() + s.start + 1);
        out.insert(out.end(), body.begin(), body.end());
        int end = s.end; std::vector<std::string> tail(d.lines.begin() + end, d.lines.end());
        if (!tail.empty()) out.push_back("");
        out.insert(out.end(), tail.begin(), tail.end());
    }
    if (preview) return true;
    if (!WriteFileBytes(trainerIni + L".yomi.bak", d.raw)) { err = L"Không sao lưu được trainerv.ini"; return false; }
    Ini w = d; w.lines = out; if (!WriteFileBytes(trainerIni, w.Serialize())) { err = L"Không ghi được trainerv.ini"; return false; }
    LOGI(L"AddedPeds imported into %ls (%d line(s))", trainerIni.c_str(), (int)body.size());
    return true;
}

// ------------------------------------------------------------------ selftest
int SelftestGbTools(std::vector<std::wstring>& lines) {
    int fails = 0;
    auto check = [&](bool ok, const wchar_t* name, const std::wstring& extra = L"") { lines.push_back(std::wstring(ok ? L"PASS " : L"FAIL ") + name + (extra.empty() ? L"" : L" — " + extra)); if (!ok) ++fails; };
    wchar_t tmp[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
    std::wstring root = JoinPath(tmp, L"yomi_gbtools_selftest_" + std::to_wstring(GetCurrentProcessId()));
    DeleteDirRecursive(root);
    std::wstring mod = JoinPath(root, L"LaylaMod");
    EnsureDir(JoinPath(mod, L"tex"));
    for (const wchar_t* f : { L"HeadNormalMap.dds", L"HeadDiffuse.dds", L"HeadLightMap.dds", L"BodyDiffuse.dds", L"BodyLightMap.dds", L"FaceDiffuse.dds" })
        WriteFileBytes(JoinPath(JoinPath(mod, L"tex"), f), "DDS |\x00\x00\x00 test");
    std::string ini =
        "[TextureOverrideLaylaHead]\r\nhash = 8ec3c0d8\r\nmatch_first_index = 0\r\nib = ResourceLaylaHeadIB\r\n"
        "ps-t0 = ResourceLaylaHeadNormalMap\r\nps-t1 = ResourceLaylaHeadDiffuse\r\nps-t2 = ResourceLaylaHeadLightMap\r\n\r\n"
        "[TextureOverrideLaylaBody]\r\nhash = 11111111\r\nmatch_first_index = 100\r\nif $swapvar == 0\r\n"
        "\tps-t0 = ResourceLaylaBodyDiffuse\r\n\tps-t1 = ResourceLaylaBodyLightMap\r\nendif\r\n\r\n"
        "[TextureOverrideLaylaFaceHeadDiffuse]\r\nhash = 22222222\r\nps-t0 = ResourceLaylaFaceDiffuse\r\n\r\n"
        "[ResourceLaylaHeadNormalMap]\r\nfilename = tex\\HeadNormalMap.dds\r\n[ResourceLaylaHeadDiffuse]\r\nfilename = tex\\HeadDiffuse.dds\r\n"
        "[ResourceLaylaHeadLightMap]\r\nfilename = tex\\HeadLightMap.dds\r\n[ResourceLaylaBodyDiffuse]\r\nfilename = tex\\BodyDiffuse.dds\r\n"
        "[ResourceLaylaBodyLightMap]\r\nfilename = tex\\BodyLightMap.dds\r\n[ResourceLaylaFaceDiffuse]\r\nfilename = tex\\FaceDiffuse.dds\r\n";
    std::wstring iniPath = JoinPath(mod, L"Layla.ini"); WriteFileBytes(iniPath, ini);
    GameDef g{}; g.id = L"gi"; g.importer = L"GIMI";  // ModsDir(g) differs from the temp mod -> allowed
    ModFixReport rep; std::wstring err;
    bool ok = RunModFix(g, mod, ModFixKind::ORFix, true, rep, err);
    std::string after; ReadFileBytes(iniPath, after);
    check(ok && rep.changes.size() == 2 && after == ini, L"gbtools ORFix preview (2 changes, file untouched)", std::to_wstring(rep.changes.size()));
    ok = RunModFix(g, mod, ModFixKind::ORFix, false, rep, err); ReadFileBytes(iniPath, after);
    size_t p1 = after.find("ps-t2 = ResourceLaylaHeadLightMap\r\nrun = CommandList\\global\\ORFix\\ORFix");
    size_t p2 = after.find("\tps-t1 = ResourceLaylaBodyLightMap\r\n\trun = CommandList\\global\\ORFix\\NNFix\r\nendif");
    check(ok && p1 != std::string::npos && p2 != std::string::npos && HasModFixBackup(mod), L"gbtools ORFix/NNFix applied (3-slot + 2-slot in branch) + backup");
    ok = RunModFix(g, mod, ModFixKind::ORFix, true, rep, err);
    check(ok && rep.changes.empty(), L"gbtools ORFix idempotent");
    ok = RunModFix(g, mod, ModFixKind::FaceFix, false, rep, err); ReadFileBytes(iniPath, after);
    check(ok && after.find("this = ResourceLaylaFaceDiffuse") != std::string::npos && after.find("ps-t0 = ResourceLaylaFaceDiffuse") == std::string::npos, L"gbtools Face Fix ps-t0 -> this");
    ok = RunModFix(g, mod, ModFixKind::Slot57, false, rep, err); ReadFileBytes(iniPath, after);
    check(ok && after.rfind("; YomiFix57", 0) == 0 && after.find("ps-t6 = ResourceLaylaHeadNormalMap") != std::string::npos && after.find("ps-t1 = ResourceLaylaHeadLightMap") != std::string::npos, L"gbtools 5.7 remap + marker");
    ok = RunModFix(g, mod, ModFixKind::Slot57Undo, false, rep, err); std::string undone; ReadFileBytes(iniPath, undone);
    check(ok && undone.find("YomiFix57") == std::string::npos && undone.find("ps-t0 = ResourceLaylaHeadNormalMap") != std::string::npos && undone.find("ps-t2 = ResourceLaylaHeadLightMap") != std::string::npos, L"gbtools 5.7 undo");
    {   // a mod fixed by the original 57fix.py (";5.7modified" marker) can be undone too
        std::wstring legacy = JoinPath(root, L"Legacy57"); EnsureDir(legacy);
        WriteFileBytes(JoinPath(legacy, L"m.ini"), ";5.7modified\n[TextureOverrideX]\nps-t6 = ResourceXNormalMap\nps-t0 = ResourceXDiffuse\nps-t1 = ResourceXLightMap\nps-t10 = ResourceY\n");
        ModFixReport r2; bool ok2 = RunModFix(g, legacy, ModFixKind::Slot57Undo, false, r2, err); std::string u; ReadFileBytes(JoinPath(legacy, L"m.ini"), u);
        check(ok2 && u == "[TextureOverrideX]\nps-t0 = ResourceXNormalMap\nps-t1 = ResourceXDiffuse\nps-t2 = ResourceXLightMap\nps-t10 = ResourceY\n", L"gbtools undo of original 57fix (;5.7modified), ps-t10 untouched");
    }
    for (int i = 0; i < 3; ++i) RollbackModFix(mod, err);   // undo, 5.7, face
    ok = RollbackModFix(mod, err); ReadFileBytes(iniPath, after);
    check(ok && after == ini, L"gbtools rollback chain restores the original bytes");
    auto secs = ListFixSections(mod);
    check(secs.size() == 3, L"gbtools ListFixSections", std::to_wstring(secs.size()));
    std::vector<FixSection> only; for (auto& s : secs) if (s.section == L"TextureOverrideLaylaBody") only.push_back(s);
    ok = RunModFix(g, mod, ModFixKind::ORFixComplex, true, rep, err, &only);
    check(ok && rep.changes.size() == 1 && rep.changes[0].after.find(L"NNFix") != std::wstring::npos, L"gbtools ORFix complex (selected section only)");
    ok = !RunModFix(g, ModsDir(g), ModFixKind::ORFix, true, rep, err);
    check(ok, L"gbtools refuses the whole Mods folder");
    // merge two skins
    std::wstring mroot = JoinPath(root, L"Merged"); EnsureDir(JoinPath(mroot, L"Red")); EnsureDir(JoinPath(mroot, L"Blue"));
    for (const wchar_t* c : { L"Red", L"Blue" }) {
        std::string k = WToUtf8(c);
        WriteFileBytes(JoinPath(JoinPath(mroot, c), std::wstring(c) + L".ini"),
            "[Constants]\nglobal $glow = 1\n[TextureOverrideHatBody]\nhash = aaaaaaaa\nmatch_first_index = 0\nps-t0 = ResourceHatDiffuse\nrun = CommandListHat\n"
            "[CommandListHat]\nif $glow == 1\nps-t1 = ResourceHatDiffuse\nendif\n[ResourceHatDiffuse]\nfilename = " + k + ".dds\n");
    }
    std::wstring master = JoinPath(mroot, L"merged.ini"); err.clear();
    ok = MergeSkinsIntoMaster(master, { JoinPath(JoinPath(mroot, L"Red"), L"Red.ini"), JoinPath(JoinPath(mroot, L"Blue"), L"Blue.ini") }, L"VK_ADD", false, rep, err);
    std::string m; ReadFileBytes(master, m);
    check(ok && m.find("$swapvar = 0,1") != std::string::npos && m.find("[TextureOverrideHatBody_YS1]") != std::string::npos &&
          m.find("filename = Blue\\Blue.dds") != std::string::npos && m.find("run = CommandListHat_YS0") != std::string::npos &&
          m.find("global $glow_ys1 = 1") != std::string::npos && m.find("if $swapvar == 1") != std::string::npos &&
          PathExists(JoinPath(JoinPath(mroot, L"Red"), L"DISABLED_Red.ini")), L"gbtools merge skins (namespaced sections, vars, paths, cycle key)", err);
    // AddedPeds
    std::wstring csv = JoinPath(root, L"AddedPeds.csv");
    WriteFileBytes(csv, "No,Enable,ModelName,DisplayName\r\n;comment\r\n1,1,a_f_y_beach_01,In-game - %3\r\n2,0,mp_m_freemode_01,Freemode %1\r\n");
    std::wstring peds; int n = 0; ok = GenerateAddedPeds(csv, peds, n, err);
    check(ok && n == 2 && peds.find(L"Enable1=1") != std::wstring::npos && peds.find(L"DisplayName1=In-game - a_f_y_beach_01") != std::wstring::npos && peds.find(L"DisplayName2=Freemode 2") != std::wstring::npos, L"gta5 AddedPeds generator (.bat parity)");
    std::wstring tini = JoinPath(root, L"trainerv.ini");
    WriteFileBytes(tini, "[Settings]\r\nMenuKey=F4\r\n\r\n[AddedPeds]\r\nEnable1=0\r\n\r\n[Other]\r\nX=1\r\n");
    ok = ImportAddedPeds(tini, peds, false, err); std::string tr; ReadFileBytes(tini, tr);
    check(ok && tr.find("[AddedPeds]\r\nEnable1=1\r\nModelName1=a_f_y_beach_01") != std::string::npos && tr.find("[Other]\r\nX=1") != std::string::npos && tr.find("MenuKey=F4") != std::string::npos && PathExists(tini + L".yomi.bak"), L"gta5 AddedPeds import into trainerv.ini (+backup)");
    // ---- 0.0.6: GB 14912 4.1 fix, GB 16145 NSFW toggle, GB 15928 merge (temporary storage root: never the user's Mods)
    {
        std::wstring prevStorage = Cfg().storageDir;
        Cfg().storageDir = JoinPath(root, L"storage");
        EnsureDir(Cfg().storageDir);
        std::wstring m41 = JoinPath(root, L"Mod41"); EnsureDir(m41);
        std::wstring i41 = JoinPath(m41, L"Klee.ini");
        WriteFileBytes(i41, "[TextureOverrideKleePosition]\nhash = 0f5fedb4\n[TextureOverrideKleeBlend]\nhash = 6234ae22\n");
        ModFixReport r41; std::wstring e41;
        bool a = RunModFix(g, m41, ModFixKind::Gi41, false, r41, e41); std::string t41; ReadFileBytes(i41, t41);
        ModFixReport r41b; bool b = RunModFix(g, m41, ModFixKind::Gi41, false, r41b, e41); std::string t41b; ReadFileBytes(i41, t41b);
        check(a && t41.find("[TextureOverride41FixVertexLimitRaise0]") != std::string::npos && t41.find("hash = ebd18105") != std::string::npos &&
              b && t41b == t41, L"gbtools 4.1 fix (GB 14912) appends the 4.1 hash once (idempotent)", e41);
        // NSFW toggle on a Yomi-merged master: skins Red (0), Blue NSFW (1)
        std::wstring nroot = JoinPath(root, L"NsfwMerged"); EnsureDir(JoinPath(nroot, L"Red")); EnsureDir(JoinPath(nroot, L"Blue NSFW"));
        for (const wchar_t* c : { L"Red", L"Blue NSFW" })
            WriteFileBytes(JoinPath(JoinPath(nroot, c), L"skin.ini"), "[TextureOverrideHat]\nhash = bbbbbbbb\nps-t0 = ResourceHat\n[ResourceHat]\nfilename = hat.dds\n");
        std::wstring nm = JoinPath(nroot, L"merged.ini"); ModFixReport rn; std::wstring en;
        bool mg = MergeSkinsIntoMaster2(nm, { JoinPath(JoinPath(nroot, L"Red"), L"skin.ini"), JoinPath(JoinPath(nroot, L"Blue NSFW"), L"skin.ini") }, L"VK_ADD", true, false, rn, en);
        ModFixReport rp; bool pv = mg && ApplyNsfwToggle(g, nm, L"n", false, true, rp, en);
        ModFixReport ra; bool ap = pv && ApplyNsfwToggle(g, nm, L"n", false, false, ra, en);
        std::string tn; ReadFileBytes(nm, tn);
        bool shape = tn.find(";NSFW Filter added") == 0 && tn.find("[KeySwapNSFW]") != std::string::npos &&
                     tn.find("$swapvar = 0\n") != std::string::npos && tn.find("$swapvar = 0,1") != std::string::npos &&
                     tn.find("$\\NSFWtoggle\\nsfw == 0 && ($swapvar == 1)") != std::string::npos &&
                     PathExists(JoinPath(ModsDir(g), L"nsfw_toggle.ini"));
        ModFixReport rz; bool again = !ApplyNsfwToggle(g, nm, L"n", false, false, rz, en);
        std::wstring er; bool rb = RollbackModFix(nroot, er); std::string tb; ReadFileBytes(nm, tb);
        check(pv && ap && shape && again && rb && tb.find(";NSFW Filter added") == std::string::npos,
              L"gbtools NSFW ON/OFF toggle (GB 16145): preview, apply, refuse twice, rollback", en);
        // merge keeps per-skin CustomShaderTransparency
        std::wstring troot = JoinPath(root, L"TransMerged"); EnsureDir(JoinPath(troot, L"A")); EnsureDir(JoinPath(troot, L"B"));
        for (const wchar_t* c : { L"A", L"B" })
            WriteFileBytes(JoinPath(JoinPath(troot, c), L"m.ini"), std::string("[TextureOverrideDress]\nhash = cccccccc\nrun = CustomShaderTransparency\n"
                "[CustomShaderTransparency]\nblend = ADD BLEND_FACTOR INV_BLEND_FACTOR\nblend_factor[0] = ") + (c[0] == L'A' ? "0.5" : "0.8") + "\n");
        ModFixReport rt; std::wstring et;
        bool mt = MergeSkinsIntoMaster2(JoinPath(troot, L"merged.ini"), { JoinPath(JoinPath(troot, L"A"), L"m.ini"), JoinPath(JoinPath(troot, L"B"), L"m.ini") }, L"VK_ADD", true, false, rt, et);
        std::string tt; ReadFileBytes(JoinPath(troot, L"merged.ini"), tt);
        check(mt && tt.find("[CustomShaderTransparency_YS0]") != std::string::npos && tt.find("[CustomShaderTransparency_YS1]") != std::string::npos &&
              tt.find("blend_factor[0] = 0.8") != std::string::npos && tt.find("run = CustomShaderTransparency_YS1") != std::string::npos,
              L"gbtools merge keeps per-skin transparency (GB 15928)", et);
        Cfg().storageDir = prevStorage;
    }
    DeleteDirRecursive(root);
    return fails;
}

const std::vector<CommunityTool>& CommunityTools() {
    static const std::vector<CommunityTool> k = {
        { L"orfix-repair", 25017, L"ORFix Repair (Fix Green/Yellow Body Textures & Facial Makeup)", L"Flying Edelweiss (wonidie66)", L"CC BY-NC-ND 4.0",
          L"Công cụ sửa mod → ORFix/NNFix, Face Fix", L"https://gamebanana.com/tools/25017", L"https://github.com/wonidie66/ORFix-Repair" },
        { L"arg-mod-manager", 24597, L"ARG Mod Manager", L"arccotx", L"CC BY-NC-ND 4.0",
          L"", L"https://gamebanana.com/tools/24597", L"" },
        { L"orfix-complex", 21138, L"ORFix Applier Tool for Complex Toggle Mods", L"Sanddino", L"CC BY-NC-ND 4.0",
          L"Công cụ sửa mod → ORFix cho mod nhiều toggle", L"https://gamebanana.com/tools/21138", L"https://github.com/Sanddino00/ORFIX_for_Complex_Mods" },
        { L"mod-manager-pro", 22534, L"Mod Manager Pro: Browse, Batch, Resolve", L"CaffeineMod (ModuliCorvus)", L"CC BY-NC-ND 4.0",
          L"", L"https://gamebanana.com/tools/22534", L"https://modulicorvus.org" },
        { L"face-fix", 21052, L"Face Fix Updated", L"Sanddino", L"CC BY-NC-ND 4.0",
          L"Công cụ sửa mod → Face Fix", L"https://gamebanana.com/tools/21052", L"https://github.com/Sanddino00/Gi-FaceFix" },
        { L"ingame-mod-manager", 17415, L"In-Game 'Mod Manager' / Global Merger for GIMI", L"Nurarihyon", L"CC BY-NC-ND 4.0",
          L"", L"https://gamebanana.com/tools/17415", L"" },
        { L"add-skin", 18776, L"Add_Skin Script", L"beast_w11 (CODER-T101)", L"CC BY-NC-ND 4.0",
          L"Công cụ sửa mod → Gộp skin", L"https://gamebanana.com/tools/18776", L"https://github.com/CODER-T101/ADD-Skin" },
        { L"flairx", 20486, L"FlairX Mod Manager + starter pack", L"Jank8 / Goon4Life", L"GPL v3",
          L"", L"https://gamebanana.com/tools/20486", L"https://github.com/Jank8/FlairX-Mod-Manager" },
        { L"emmm", 20342, L"Enabled Model Mods Manager (EMMM)", L"reynal.ivan", L"CC BY-NC-ND 4.0",
          L"", L"https://gamebanana.com/tools/20342", L"https://github.com/reynalivan/EMMM" },
        { L"gi57-fix", 20070, L"Genshin Impact 3DMigoto Fix (GIMI 5.7)", L"ZaRe4p3r", L"CC BY-NC-ND 4.0",
          L"Công cụ sửa mod → Sửa mod 5.7 / Hoàn tác", L"https://gamebanana.com/tools/20070", L"" },
        // 0.0.6 (authors' permission confirmed by the project owner 29/11/2026)
        { L"gi41-fix", 14912, L"4.1 Fix All Character Mods! (V2.6)", L"SilentNightSound (+ LeoMods, hash collectors)", L"CC BY-NC-ND 4.0",
          L"Công cụ sửa mod → Sửa mod 4.1", L"https://gamebanana.com/tools/14912", L"" },
        { L"gimi-launcher-plus", 15208, L"3DMigoto GIMI Launcher+", L"KawaiiBiscuit", L"CC BY-NC-ND 4.0",
          L"Trang game → Ứng dụng chạy kèm (mở/đóng cùng game)", L"https://gamebanana.com/tools/15208", L"" },
        { L"merge-transparency", 15928, L"Toggle merge mod with correct transparency", L"golanah921 (gốc: SilentNightSound)", L"CC BY-NC-ND 4.0",
          L"Công cụ sửa mod → Gộp skin (giữ độ trong suốt riêng)", L"https://gamebanana.com/tools/15928", L"" },
        { L"nsfw-toggle", 16145, L"NSFW ON/OFF Toggle for Merged Skins", L"Freyzer", L"CC BY-NC-ND 4.0",
          L"Công cụ sửa mod → NSFW ON/OFF (khi bật NSFW 18+)", L"https://gamebanana.com/tools/16145", L"" },
        { L"quickmodstarter", 16627, L"QuickModStarter - Auto 3DMigoto Launcher", L"reynal.ivan", L"CC BY-NC-ND 4.0",
          L"Khởi chạy + Mod, Ứng dụng chạy kèm (bỏ qua app đang chạy)", L"https://gamebanana.com/tools/16627", L"" },
        { L"one-click-launch", 19615, L"Run 3dmigoto and Genshin in one click", L"usio0", L"GPL v3",
          L"Trang game → Lối tắt không UAC (Task Scheduler)", L"https://gamebanana.com/tools/19615", L"" },
        // 0.0.7 (sheet "Project GitHub" XXV; GameBanana authors' permission confirmed by the project owner 29/11/2026)
        { L"gi72-fix", 16433, L"7.2 Fix All Character Mods!", L"SilentNightSound, Gustav0_", L"CC BY-NC-ND 4.0",
          L"Công cụ sửa mod → Sửa mod 7.2", L"https://gamebanana.com/tools/16433", L"" },
        { L"ak-download-tool", 23016, L"Arknights download tool", L"zzninj4", L"CC BY-NC-ND 4.0",
          L"Tìm mod → lưu preview + source_url.txt (+ ảnh chụp)", L"https://gamebanana.com/tools/23016", L"" },
        { L"genshin-mod-manager", 0, L"Genshin Impact Mod Manager (nhận diện nhân vật theo hash)", L"CODER-T101", L"MIT",
          L"Trang game → cột Nhân vật", L"https://github.com/CODER-T101/genshin-mod-manager", L"https://github.com/CODER-T101/genshin-mod-manager" },
        { L"genshin-fps-unlock", 0, L"genshin-fps-unlock (C++)", L"xiaonian233 (RiceCake)", L"MIT",
          L"Cài đặt → FPS Unlocker (bản native, đi kèm)", L"https://github.com/xiaonian233/genshin-fps-unlock", L"https://github.com/xiaonian233/genshin-fps-unlock" },
        { L"genshin-impact-tools", 0, L"Genshin Impact Tools", L"tokafew420", L"MIT",
          L"Công cụ Genshin (thành tựu, nguyên liệu, lịch, tier list)", L"https://tokafew420.github.io/genshin-impact-tools/", L"https://github.com/tokafew420/genshin-impact-tools" },
        { L"blender-genshinpbr", 0, L"Blender-GenshinPBR (shader môi trường PBR cho Blender)", L"festivities", L"xem repo",
          L"", L"https://github.com/festivities/Blender-GenshinPBR", L"https://github.com/festivities/Blender-GenshinPBR" },
        { L"face-normal-mask", 0, L"mihoyo-face-normal-mask (shader mặt cho modder)", L"ACIIL", L"xem repo",
          L"", L"https://github.com/ACIIL/mihoyo-face-normal-mask", L"https://github.com/ACIIL/mihoyo-face-normal-mask" },
    };
    return k;
}

} // namespace yomi
