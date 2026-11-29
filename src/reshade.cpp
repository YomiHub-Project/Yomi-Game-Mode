// reshade.cpp - ReShade preset manager (owner: Claude). 0.0.7 (SPEC docs/SPEC_0.0.7.md E)
// Idea from Genshin-Stella-Mod/Genshin-Impact-ReShade (EULA - no files of it are used or shipped): ReShade (reshade.me) is installed by
// the user next to the game exe (dxgi.dll or d3d11.dll + ReShade.ini). Yomi only detects it, toggles it (renames the dll to
// "<dll>.yomi-off"), switches the active preset (ReShade.ini [GENERAL] PresetPath) and imports preset .ini files into
// <dir>\reshade-presets\. ReShade.ini is backed up once as ReShade.ini.yomi.bak before the first write.
#include "core.h"
#include <algorithm>

namespace yomi {

static const wchar_t* kDlls[] = { L"dxgi.dll", L"d3d11.dll", L"d3d9.dll", L"opengl32.dll" };

static std::wstring ReShadeDir(const GameDef& g) {
    const GameState& st = StateOf(g);
    if (st.exePath.empty()) return L"";
    return ParentOf(st.exePath);
}
// ReShade's dll carries "ReShade" in its version resource / strings; 3Dmigoto's d3d11.dll does not. Check cheaply: scan for the
// ASCII marker "ReShade" in the first 8 MB.
static bool LooksLikeReShade(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    std::string buf(1 << 20, '\0');
    bool found = false;
    DWORD total = 0, rd = 0;
    std::string carry;
    while (!found && total < (8u << 20) && ReadFile(h, &buf[0], (DWORD)buf.size(), &rd, nullptr) && rd) {
        std::string chunk = carry + buf.substr(0, rd);
        if (chunk.find("ReShade") != std::string::npos || chunk.find("R\0e\0S\0h\0a\0d\0e", 0, 13) != std::string::npos) found = true;
        carry = chunk.size() > 16 ? chunk.substr(chunk.size() - 16) : chunk;
        total += rd;
    }
    CloseHandle(h);
    return found;
}

// ReShade.ini is UTF-8 (ReShade writes it with its own INI code). Get/WritePrivateProfileString would use the ANSI code page and turn
// "Preset Đẹp.ini" into "Preset D?p.ini" -> small UTF-8 INI helpers that keep every other byte and the line endings.
static std::string LowerA(std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }
static std::string TrimA(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r"), b = s.find_last_not_of(" \t\r");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}
static std::wstring IniGet(const std::wstring& ini, const wchar_t* sec, const wchar_t* key) {
    std::string t;
    if (!ReadFileBytes(ini, t)) return L"";
    if (t.size() >= 3 && (unsigned char)t[0] == 0xEF && (unsigned char)t[1] == 0xBB && (unsigned char)t[2] == 0xBF) t.erase(0, 3);
    std::string want = "[" + LowerA(WToUtf8(sec)) + "]", k = LowerA(WToUtf8(key)), cur;
    size_t p = 0;
    while (p <= t.size()) {
        size_t nl = t.find('\n', p);
        std::string line = TrimA(t.substr(p, nl == std::string::npos ? std::string::npos : nl - p));
        p = nl == std::string::npos ? t.size() + 1 : nl + 1;
        if (!line.empty() && line[0] == '[') { cur = LowerA(line); continue; }
        size_t eq = line.find('=');
        if (cur == want && eq != std::string::npos && LowerA(TrimA(line.substr(0, eq))) == k) return Utf8ToW(TrimA(line.substr(eq + 1)));
    }
    return L"";
}
static bool IniSet(const std::wstring& ini, const char* sec, const char* key, const std::wstring& value) {
    std::string t;
    ReadFileBytes(ini, t);
    std::string bom;
    if (t.size() >= 3 && (unsigned char)t[0] == 0xEF && (unsigned char)t[1] == 0xBB && (unsigned char)t[2] == 0xBF) { bom = t.substr(0, 3); t.erase(0, 3); }
    std::string eol = t.find("\r\n") != std::string::npos || t.empty() ? "\r\n" : "\n";
    std::string want = "[" + LowerA(sec) + "]", k = LowerA(key), cur, out, v = WToUtf8(value);
    bool inSec = false, done = false, secSeen = false;
    size_t p = 0;
    while (p < t.size()) {
        size_t nl = t.find('\n', p);
        std::string raw = t.substr(p, nl == std::string::npos ? std::string::npos : nl - p + 1);
        p = nl == std::string::npos ? t.size() : nl + 1;
        std::string line = TrimA(raw.substr(0, raw.find('\n')));
        if (!line.empty() && line[0] == '[') {
            if (inSec && !done) { out += std::string(key) + "=" + v + eol; done = true; }
            inSec = LowerA(line) == want; if (inSec) secSeen = true;
            out += raw; continue;
        }
        size_t eq = line.find('=');
        if (inSec && !done && eq != std::string::npos && LowerA(TrimA(line.substr(0, eq))) == k) {
            out += std::string(key) + "=" + v + (raw.back() == '\n' ? eol : std::string());
            done = true; continue;
        }
        out += raw;
    }
    if (!done) {
        if (!out.empty() && out.back() != '\n') out += eol;
        if (!secSeen) out += "[" + std::string(sec) + "]" + eol;
        out += std::string(key) + "=" + v + eol;
    }
    return WriteFileBytes(ini, bom + out);
}

static bool HasTechniques(const std::wstring& path) {
    std::string t;
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a) || a.nFileSizeHigh || a.nFileSizeLow > (512u << 10)) return false;
    if (!ReadFileBytes(path, t)) return false;
    for (size_t i = 0; (i = t.find("Techniques", i)) != std::string::npos; i += 10) {
        if (i > 0 && t[i - 1] != '\n') continue;
        size_t k = i + 10; while (k < t.size() && t[k] == ' ') ++k;
        if (k < t.size() && t[k] == '=') return true;
    }
    return false;
}

ReShadeInfo DetectReShade(const GameDef& g) {
    ReShadeInfo r;
    r.dir = ReShadeDir(g);
    if (r.dir.empty() || !IsDir(r.dir)) return r;
    r.ini = JoinPath(r.dir, L"ReShade.ini");
    for (const wchar_t* d : kDlls) {
        std::wstring on = JoinPath(r.dir, d), off = on + L".yomi-off";
        if (PathExists(on) && PathExists(r.ini) && LooksLikeReShade(on)) { r.installed = true; r.enabled = true; r.dll = d; break; }
        if (PathExists(off) && LooksLikeReShade(off)) { r.installed = true; r.enabled = false; r.dll = d; break; }
    }
    if (!r.installed) { r.ini.clear(); return r; }
    std::wstring p = IniGet(r.ini, L"GENERAL", L"PresetPath");
    if (p.size() > 2 && p[0] == L'.' && (p[1] == L'\\' || p[1] == L'/')) p = p.substr(2);
    if (!p.empty()) r.activePreset = (p.size() > 1 && p[1] == L':') ? p : JoinPath(r.dir, p);
    // presets: *.ini in dir (except ReShade.ini) and reshade-presets\*.ini
    auto scan = [&](const std::wstring& dir) {
        WIN32_FIND_DATAW fd;
        HANDLE f = FindFirstFileW(JoinPath(dir, L"*.ini").c_str(), &fd);
        if (f == INVALID_HANDLE_VALUE) return;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            if (_wcsicmp(fd.cFileName, L"ReShade.ini") == 0 || _wcsicmp(fd.cFileName, L"d3dx.ini") == 0 || _wcsicmp(fd.cFileName, L"d3dx_user.ini") == 0) continue;
            std::wstring full = JoinPath(dir, fd.cFileName);
            // a preset has a "Techniques=" line (ReShade 4/5/6); everything in reshade-presets\ counts
            if (dir != r.dir || HasTechniques(full)) r.presets.push_back(full);
        } while (FindNextFileW(f, &fd));
        FindClose(f);
    };
    scan(r.dir);
    scan(JoinPath(r.dir, L"reshade-presets"));
    std::sort(r.presets.begin(), r.presets.end(), [](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
    return r;
}

bool SetReShadeEnabled(const GameDef& g, bool enable, std::wstring& err) {
    ReShadeInfo r = DetectReShade(g);
    if (!r.installed) { err = TT("reshade.none", L"Chưa thấy ReShade trong thư mục game.", L"ReShade was not found in the game folder."); return false; }
    if (r.enabled == enable) return true;
    if (IsGameRunning(g)) { err = TT("reshade.running", L"Hãy đóng game trước khi bật/tắt ReShade.", L"Close the game before toggling ReShade."); return false; }
    std::wstring on = JoinPath(r.dir, r.dll), off = on + L".yomi-off";
    BOOL ok = enable ? MoveFileExW(off.c_str(), on.c_str(), 0) : MoveFileExW(on.c_str(), off.c_str(), MOVEFILE_REPLACE_EXISTING);
    if (!ok) {
        err = L"Cannot rename " + r.dll + L" (error " + std::to_wstring(GetLastError()) + L")";
        LOGE(L"ReShade %ls: %ls", g.id, err.c_str());
        return false;
    }
    LOGI(L"ReShade %ls: %ls", g.id, enable ? L"enabled" : L"disabled");
    return true;
}

static void BackupIniOnce(const std::wstring& ini) {
    std::wstring bak = ini + L".yomi.bak";
    if (!PathExists(bak)) CopyFileW(ini.c_str(), bak.c_str(), TRUE);
}

bool SetReShadePreset(const GameDef& g, const std::wstring& presetPath, std::wstring& err) {
    ReShadeInfo r = DetectReShade(g);
    if (!r.installed) { err = TT("reshade.none", L"Chưa thấy ReShade trong thư mục game.", L"ReShade was not found in the game folder."); return false; }
    if (!PathExists(presetPath)) { err = L"Preset not found: " + presetPath; return false; }
    BackupIniOnce(r.ini);
    // relative path when inside the game folder (ReShade's own style: ".\\reshade-presets\\x.ini")
    std::wstring v = presetPath;
    if (IStartsWith(presetPath, r.dir + L"\\")) v = L".\\" + presetPath.substr(r.dir.size() + 1);
    if (!IniSet(r.ini, "GENERAL", "PresetPath", v)) {
        err = L"Cannot write ReShade.ini (error " + std::to_wstring(GetLastError()) + L")";
        LOGE(L"ReShade %ls: %ls", g.id, err.c_str());
        return false;
    }
    LOGI(L"ReShade %ls: preset -> %ls", g.id, v.c_str());
    return true;
}

bool ImportReShadePreset(const GameDef& g, const std::wstring& srcIni, std::wstring& err) {
    ReShadeInfo r = DetectReShade(g);
    if (!r.installed) { err = TT("reshade.none", L"Chưa thấy ReShade trong thư mục game.", L"ReShade was not found in the game folder."); return false; }
    std::wstring dir = JoinPath(r.dir, L"reshade-presets");
    EnsureDir(dir);
    std::wstring dst = JoinPath(dir, FileNameOf(srcIni));
    if (!CopyFileW(srcIni.c_str(), dst.c_str(), FALSE)) {
        err = L"Cannot copy preset (error " + std::to_wstring(GetLastError()) + L")";
        LOGE(L"ReShade %ls: %ls", g.id, err.c_str());
        return false;
    }
    LOGI(L"ReShade %ls: imported preset %ls", g.id, dst.c_str());
    return true;
}

} // namespace yomi
