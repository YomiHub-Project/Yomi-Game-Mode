// Yomi-Game Mod Launcher - 0.0.3 Mod Menu (skin-only), F10 reload, conflicts, integrity (owner: Antigravity).
#include "core.h"
#include <set>
#include "json.h"

#include <tlhelp32.h>
#include <algorithm>
#include <cwctype>
#include <map>
#include <string>
#include <vector>

namespace yomi {
namespace {

std::wstring TrimW(const std::wstring& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r' || s[a] == L'\n')) {
        ++a;
    }
    size_t b = s.size();
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == L'\r' || s[b - 1] == L'\n')) {
        --b;
    }
    return s.substr(a, b - a);
}

std::wstring ToLowerW(std::wstring s) {
    if (!s.empty()) {
        CharLowerBuffW(&s[0], static_cast<DWORD>(s.size()));
    }
    return s;
}

std::wstring ToUpperW(std::wstring s) {
    if (!s.empty()) {
        CharUpperBuffW(&s[0], static_cast<DWORD>(s.size()));
    }
    return s;
}

int ICompareW(const std::wstring& a, const std::wstring& b) {
    int cmp = CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE);
    if (cmp == 0) {
        std::wstring la = ToLowerW(a);
        std::wstring lb = ToLowerW(b);
        return (la < lb) ? -1 : (la > lb ? 1 : 0);
    }
    return cmp - 2;
}

bool EndsWithI(const std::wstring& s, const std::wstring& suffix) {
    if (s.size() < suffix.size()) return false;
    return IEquals(s.substr(s.size() - suffix.size()), suffix);
}

bool IsValidUtf8Bytes(const std::string& s) {
    if (s.empty()) return true;
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), nullptr, 0);
    return n > 0;
}

enum class TextEncoding {
    Utf8NoBom,
    Utf8Bom,
    Utf16LeBom,
    Acp
};

bool DecodeBytesToWide(const std::string& raw, std::wstring& outText, TextEncoding& outEnc, std::string& outTailByte) {
    outText.clear();
    outTailByte.clear();

    if (raw.size() >= 2 &&
        static_cast<unsigned char>(raw[0]) == 0xFF &&
        static_cast<unsigned char>(raw[1]) == 0xFE) {
        outEnc = TextEncoding::Utf16LeBom;
        size_t payloadBytes = raw.size() - 2;
        size_t wcount = payloadBytes / 2;
        outText.resize(wcount);
        for (size_t i = 0; i < wcount; ++i) {
            unsigned char lo = static_cast<unsigned char>(raw[2 + i * 2]);
            unsigned char hi = static_cast<unsigned char>(raw[2 + i * 2 + 1]);
            outText[i] = static_cast<wchar_t>(lo | (hi << 8));
        }
        if ((payloadBytes % 2) != 0) {
            outTailByte.push_back(raw.back());
        }
        return true;
    }

    if (raw.size() >= 3 &&
        static_cast<unsigned char>(raw[0]) == 0xEF &&
        static_cast<unsigned char>(raw[1]) == 0xBB &&
        static_cast<unsigned char>(raw[2]) == 0xBF) {
        outEnc = TextEncoding::Utf8Bom;
        std::string payload = raw.substr(3);
        if (IsValidUtf8Bytes(payload)) {
            outText = Utf8ToW(payload);
            return true;
        }
        outEnc = TextEncoding::Acp;
        int n = MultiByteToWideChar(CP_ACP, 0, raw.data(), static_cast<int>(raw.size()), nullptr, 0);
        outText.assign(static_cast<size_t>(n), L'\0');
        if (n > 0) {
            MultiByteToWideChar(CP_ACP, 0, raw.data(), static_cast<int>(raw.size()), &outText[0], n);
        }
        return true;
    }

    if (IsValidUtf8Bytes(raw)) {
        outEnc = TextEncoding::Utf8NoBom;
        outText = Utf8ToW(raw);
        return true;
    }

    outEnc = TextEncoding::Acp;
    if (!raw.empty()) {
        int n = MultiByteToWideChar(CP_ACP, 0, raw.data(), static_cast<int>(raw.size()), nullptr, 0);
        outText.assign(static_cast<size_t>(n), L'\0');
        if (n > 0) {
            MultiByteToWideChar(CP_ACP, 0, raw.data(), static_cast<int>(raw.size()), &outText[0], n);
        }
    }
    return true;
}

std::string EncodeWideToBytes(const std::wstring& text, TextEncoding enc, const std::string& tailByte) {
    std::string out;
    if (enc == TextEncoding::Utf16LeBom) {
        out.reserve(2 + text.size() * 2 + tailByte.size());
        out.push_back(static_cast<char>(0xFF));
        out.push_back(static_cast<char>(0xFE));
        for (wchar_t wc : text) {
            out.push_back(static_cast<char>(wc & 0xFF));
            out.push_back(static_cast<char>((wc >> 8) & 0xFF));
        }
        out += tailByte;
        return out;
    }
    if (enc == TextEncoding::Utf8Bom) {
        out.push_back(static_cast<char>(0xEF));
        out.push_back(static_cast<char>(0xBB));
        out.push_back(static_cast<char>(0xBF));
        out += WToUtf8(text);
        return out;
    }
    if (enc == TextEncoding::Utf8NoBom) {
        return WToUtf8(text);
    }
    if (!text.empty()) {
        int n = WideCharToMultiByte(CP_ACP, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
        if (n > 0) {
            out.assign(static_cast<size_t>(n), '\0');
            WideCharToMultiByte(CP_ACP, 0, text.data(), static_cast<int>(text.size()), &out[0], n, nullptr, nullptr);
        }
    }
    return out;
}

struct WideLine {
    std::wstring text;
    std::wstring eol;
};

std::vector<WideLine> SplitLinesPreserveEol(const std::wstring& text) {
    std::vector<WideLine> lines;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t i = pos;
        while (i < text.size() && text[i] != L'\r' && text[i] != L'\n') {
            ++i;
        }
        std::wstring lineText = text.substr(pos, i - pos);
        std::wstring eol;
        if (i < text.size()) {
            if (text[i] == L'\r') {
                if (i + 1 < text.size() && text[i + 1] == L'\n') {
                    eol = L"\r\n";
                    pos = i + 2;
                } else {
                    eol = L"\r";
                    pos = i + 1;
                }
            } else {
                eol = L"\n";
                pos = i + 1;
            }
        } else {
            pos = i;
        }
        lines.push_back({std::move(lineText), std::move(eol)});
    }
    return lines;
}

std::wstring StripCommentAndTrim(const std::wstring& line) {
    size_t semi = line.find(L';');
    std::wstring active = (semi == std::wstring::npos) ? line : line.substr(0, semi);
    return TrimW(active);
}

bool TryParseSectionHeader(const std::wstring& activeTrimmed, std::wstring& outName) {
    if (activeTrimmed.size() >= 2 && activeTrimmed.front() == L'[' && activeTrimmed.back() == L']') {
        outName = TrimW(activeTrimmed.substr(1, activeTrimmed.size() - 2));
        return true;
    }
    return false;
}

bool TryParseGlobalVarLine(const std::wstring& activeTrimmed, std::wstring& outVar, std::wstring& outVal) {
    if (!IStartsWith(activeTrimmed, L"global")) return false;
    if (activeTrimmed.size() <= 6 || (activeTrimmed[6] != L' ' && activeTrimmed[6] != L'\t')) {
        return false;
    }
    size_t pos = 6;
    while (pos < activeTrimmed.size() && (activeTrimmed[pos] == L' ' || activeTrimmed[pos] == L'\t')) {
        ++pos;
    }
    std::wstring rest = activeTrimmed.substr(pos);
    if (IStartsWith(rest, L"persist") && rest.size() > 7 && (rest[7] == L' ' || rest[7] == L'\t')) {
        size_t p = 7;
        while (p < rest.size() && (rest[p] == L' ' || rest[p] == L'\t')) {
            ++p;
        }
        rest = rest.substr(p);
    }

    size_t eq = rest.find(L'=');
    if (eq == std::wstring::npos) return false;
    std::wstring lhs = TrimW(rest.substr(0, eq));
    if (lhs.size() < 2 || lhs[0] != L'$') return false;
    outVar = lhs;
    outVal = TrimW(rest.substr(eq + 1));
    return true;
}

void CollectActiveIniFiles(const std::wstring& dir, int depth, int maxDepth, std::vector<std::wstring>& out) {
    if (dir.empty() || !IsDir(dir)) return;

    WIN32_FIND_DATAW fd = {};
    HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;

    std::vector<std::wstring> subdirs;
    do {
        if (lstrcmpW(fd.cFileName, L".") == 0 || lstrcmpW(fd.cFileName, L"..") == 0) {
            continue;
        }
        if (fd.cFileName[0] == L'.') {
            continue;
        }
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
            continue;
        }
        std::wstring name = fd.cFileName;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (depth < maxDepth) {
                subdirs.push_back(JoinPath(dir, name));
            }
        } else {
            if (EndsWithI(name, L".ini") &&
                !IStartsWith(name, L"DISABLED") &&
                !IEquals(name, L"desktop.ini")) {
                out.push_back(JoinPath(dir, name));
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);

    std::sort(subdirs.begin(), subdirs.end(), [](const std::wstring& a, const std::wstring& b) {
        return ICompareW(a, b) < 0;
    });
    for (const auto& sd : subdirs) {
        CollectActiveIniFiles(sd, depth + 1, maxDepth, out);
    }
}

void CollectBakFiles(const std::wstring& dir, int depth, int maxDepth, std::vector<std::wstring>& out) {
    if (dir.empty() || !IsDir(dir)) return;

    WIN32_FIND_DATAW fd = {};
    HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;

    do {
        if (lstrcmpW(fd.cFileName, L".") == 0 || lstrcmpW(fd.cFileName, L"..") == 0) {
            continue;
        }
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
            continue;
        }
        std::wstring name = fd.cFileName;
        std::wstring full = JoinPath(dir, name);
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (depth < maxDepth) {
                CollectBakFiles(full, depth + 1, maxDepth, out);
            }
        } else if (EndsWithI(name, L".ini.yomi.bak")) {
            out.push_back(full);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

bool IsValid3DmigotoKeyToken(const std::wstring& tok) {
    if (tok.empty()) return false;
    std::wstring u = ToUpperW(tok);

    if (u.size() > 3 && u.compare(0, 3, L"VK_") == 0) {
        for (size_t i = 3; i < u.size(); ++i) {
            wchar_t c = u[i];
            bool ok = (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9') || (c == L'_');
            if (!ok) return false;
        }
        return true;
    }

    if (u.size() == 1) {
        wchar_t c = u[0];
        return (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9');
    }

    if (u[0] == L'F' && (u.size() == 2 || u.size() == 3)) {
        bool allDigits = true;
        int num = 0;
        for (size_t i = 1; i < u.size(); ++i) {
            if (u[i] < L'0' || u[i] > L'9') {
                allDigits = false;
                break;
            }
            num = num * 10 + (u[i] - L'0');
        }
        if (allDigits && num >= 1 && num <= 24) {
            return true;
        }
    }

    static const wchar_t* const kKnownTokens[] = {
        L"NO_MODIFIERS", L"NO_CTRL", L"NO_ALT", L"NO_SHIFT",
        L"CTRL", L"ALT", L"SHIFT",
        L"LCTRL", L"RCTRL", L"LALT", L"RALT", L"LSHIFT", L"RSHIFT",
        L"SPACE", L"RETURN", L"ENTER", L"TAB", L"ESC", L"ESCAPE", L"BACK", L"BACKSPACE",
        L"UP", L"DOWN", L"LEFT", L"RIGHT",
        L"INSERT", L"DELETE", L"HOME", L"END", L"PGUP", L"PGDN", L"PRIOR", L"NEXT",
        L"NUMPAD0", L"NUMPAD1", L"NUMPAD2", L"NUMPAD3", L"NUMPAD4",
        L"NUMPAD5", L"NUMPAD6", L"NUMPAD7", L"NUMPAD8", L"NUMPAD9"
    };
    for (const wchar_t* known : kKnownTokens) {
        if (u == known) return true;
    }
    return false;
}

bool Validate3DmigotoKey(const std::wstring& keySpec) {
    for (wchar_t c : keySpec) {
        if (static_cast<unsigned int>(c) < 32u || static_cast<unsigned int>(c) >= 127u) {
            return false;
        }
    }

    std::vector<std::wstring> tokens;
    size_t i = 0;
    const size_t n = keySpec.size();
    while (i < n) {
        while (i < n && (keySpec[i] == L' ' || keySpec[i] == L'\t')) ++i;
        if (i >= n) break;
        size_t start = i;
        while (i < n && keySpec[i] != L' ' && keySpec[i] != L'\t') ++i;
        tokens.push_back(keySpec.substr(start, i - start));
    }
    if (tokens.empty()) return false;

    for (const auto& tok : tokens) {
        if (!IsValid3DmigotoKeyToken(tok)) return false;
    }
    return true;
}

std::wstring ReplaceValueAfterEquals(const std::wstring& origLine, const std::wstring& newVal) {
    size_t semi = origLine.find(L';');
    std::wstring codePart = (semi == std::wstring::npos) ? origLine : origLine.substr(0, semi);
    std::wstring commentPart = (semi == std::wstring::npos) ? L"" : origLine.substr(semi);

    size_t eq = codePart.find(L'=');
    if (eq == std::wstring::npos) return origLine;

    size_t valStart = eq + 1;
    while (valStart < codePart.size() && (codePart[valStart] == L' ' || codePart[valStart] == L'\t')) {
        ++valStart;
    }
    std::wstring prefix = codePart.substr(0, valStart);
    if (valStart == eq + 1) {
        // Keep exact spacing if original had no space after '=' unless we want as-is
    }

    std::wstring trailingWs;
    if (!commentPart.empty()) {
        size_t ws = codePart.size();
        while (ws > valStart && (codePart[ws - 1] == L' ' || codePart[ws - 1] == L'\t')) {
            --ws;
        }
        trailingWs = (ws < codePart.size()) ? codePart.substr(ws) : L" ";
    }

    return prefix + TrimW(newVal) + trailingWs + commentPart;
}

std::vector<DWORD> FindGamePids(const GameDef& g) {
    std::vector<std::wstring> targets;
    if (g.processExe && g.processExe[0]) {
        targets.push_back(FileNameOf(g.processExe));
    }
    std::wstring stateExe = FileNameOf(StateOf(g).exePath);
    if (!stateExe.empty()) {
        bool dup = false;
        for (const auto& t : targets) {
            if (IEquals(t, stateExe)) {
                dup = true;
                break;
            }
        }
        if (!dup) targets.push_back(stateExe);
    }

    std::vector<DWORD> pids;
    if (targets.empty()) return pids;

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return pids;

    PROCESSENTRY32W pe = {};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            for (const auto& t : targets) {
                if (IEquals(pe.szExeFile, t)) {
                    pids.push_back(pe.th32ProcessID);
                    break;
                }
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pids;
}

struct EnumGameWindowCtx {
    const std::vector<DWORD>* pids = nullptr;
    HWND primaryWnd = nullptr;
    DWORD primaryPid = 0;
    HWND fallbackWnd = nullptr;
    DWORD fallbackPid = 0;
};

BOOL CALLBACK EnumGameWindowProc(HWND hwnd, LPARAM lParam) {
    auto* ctx = reinterpret_cast<EnumGameWindowCtx*>(lParam);
    if (!IsWindowVisible(hwnd)) return TRUE;

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == 0) return TRUE;

    bool match = false;
    for (DWORD p : *ctx->pids) {
        if (p == pid) {
            match = true;
            break;
        }
    }
    if (!match) return TRUE;

    if (GetWindow(hwnd, GW_OWNER) == nullptr) {
        ctx->primaryWnd = hwnd;
        ctx->primaryPid = pid;
        return FALSE;
    }
    if (!ctx->fallbackWnd) {
        ctx->fallbackWnd = hwnd;
        ctx->fallbackPid = pid;
    }
    return TRUE;
}

} // namespace

std::vector<ModKeyBind> ReadModKeyBinds(const ModInfo& m) {
    std::vector<ModKeyBind> result;
    if (m.path.empty() || !IsDir(m.path)) {
        return result;
    }

    std::vector<std::wstring> iniFiles;
    CollectActiveIniFiles(m.path, 0, 4, iniFiles);
    std::sort(iniFiles.begin(), iniFiles.end(), [](const std::wstring& a, const std::wstring& b) {
        return ICompareW(a, b) < 0;
    });

    for (const auto& iniPath : iniFiles) {
        std::wstring text;
        if (!ReadTextFile(iniPath, text)) {
            LOGW(L"ReadModKeyBinds: failed to read %ls", iniPath.c_str());
            continue;
        }

        std::map<std::wstring, std::wstring> constants;
        struct RawKeySection {
            std::wstring section;
            std::wstring key;
            std::wstring type;
            std::wstring varName;
            std::wstring values;
            bool hasKey = false;
        };
        std::vector<RawKeySection> keySections;

        std::wstring currentSec;
        RawKeySection* curKeySec = nullptr;

        auto lines = SplitLinesPreserveEol(text);
        for (const auto& l : lines) {
            std::wstring active = StripCommentAndTrim(l.text);
            if (active.empty()) continue;

            std::wstring secName;
            if (TryParseSectionHeader(active, secName)) {
                currentSec = secName;
                curKeySec = nullptr;
                if (IStartsWith(secName, L"Key")) {
                    keySections.push_back(RawKeySection{secName, L"", L"", L"", L"", false});
                    curKeySec = &keySections.back();
                }
                continue;
            }

            if (IEquals(currentSec, L"Constants")) {
                std::wstring varName, val;
                if (TryParseGlobalVarLine(active, varName, val)) {
                    constants[ToLowerW(varName)] = val;
                }
                continue;
            }

            if (curKeySec) {
                size_t eq = active.find(L'=');
                if (eq == std::wstring::npos) continue;
                std::wstring lhs = TrimW(active.substr(0, eq));
                std::wstring rhs = TrimW(active.substr(eq + 1));

                if (IEquals(lhs, L"key")) {
                    curKeySec->key = rhs;
                    curKeySec->hasKey = true;
                } else if (IEquals(lhs, L"type")) {
                    curKeySec->type = ToLowerW(rhs);
                } else if (curKeySec->varName.empty() && lhs.size() >= 2 && lhs[0] == L'$') {
                    curKeySec->varName = lhs;
                    curKeySec->values = rhs;
                }
            }
        }

        for (auto& ks : keySections) {
            if (ks.varName.empty() || !ks.hasKey) {
                continue;
            }
            if (ks.type.empty()) {
                ks.type = (ks.values.find(L',') != std::wstring::npos) ? L"cycle" : L"activate";
            }
            ModKeyBind b;
            b.iniPath = iniPath;
            b.section = ks.section;
            b.key = ks.key;
            b.type = ks.type;
            b.varName = ks.varName;
            b.values = ks.values;
            auto it = constants.find(ToLowerW(ks.varName));
            if (it != constants.end()) {
                b.defaultValue = it->second;
            }
            result.push_back(std::move(b));
        }
    }

    return result;
}

bool WriteModKeyBind(const ModKeyBind& b, const std::wstring& newKey, const std::wstring& newDefault, std::wstring& err) {
    err.clear();

    if (!newKey.empty() && !Validate3DmigotoKey(newKey)) {
        err = T("modmenu.bad_key");
        LOGW(L"WriteModKeyBind: rejected invalid key '%ls' for %ls", newKey.c_str(), b.iniPath.c_str());
        return false;
    }

    if (!newDefault.empty()) {
        for (wchar_t c : newDefault) {
            if (static_cast<unsigned int>(c) < 32u) {
                err = T("err.invalid_name");
                LOGW(L"WriteModKeyBind: rejected invalid default value for %ls", b.iniPath.c_str());
                return false;
            }
        }
    }

    std::string raw;
    if (!ReadFileBytes(b.iniPath, raw)) {
        err = T("err.not_found");
        LOGE(L"WriteModKeyBind: failed to read %ls", b.iniPath.c_str());
        return false;
    }

    if (newKey.empty() && (newDefault.empty() || b.varName.empty())) {
        return true;
    }

    std::wstring wText;
    TextEncoding enc = TextEncoding::Utf8NoBom;
    std::string tailByte;
    DecodeBytesToWide(raw, wText, enc, tailByte);

    std::vector<WideLine> lines = SplitLinesPreserveEol(wText);
    std::wstring currentSec;
    bool editedKey = false;

    for (auto& l : lines) {
        std::wstring active = StripCommentAndTrim(l.text);
        if (active.empty()) continue;

        std::wstring secName;
        if (TryParseSectionHeader(active, secName)) {
            currentSec = secName;
            continue;
        }

        if (!newKey.empty() && !editedKey && IEquals(currentSec, b.section)) {
            size_t eq = active.find(L'=');
            if (eq != std::wstring::npos && IEquals(TrimW(active.substr(0, eq)), L"key")) {
                l.text = ReplaceValueAfterEquals(l.text, newKey);
                editedKey = true;
            }
        } else if (!newDefault.empty() && !b.varName.empty() && IEquals(currentSec, L"Constants")) {
            std::wstring varName, oldVal;
            if (TryParseGlobalVarLine(active, varName, oldVal) && IEquals(varName, b.varName)) {
                l.text = ReplaceValueAfterEquals(l.text, newDefault);
            }
        }
    }

    std::wstring outW;
    outW.reserve(wText.size() + 64);
    for (const auto& l : lines) {
        outW += l.text;
        outW += l.eol;
    }

    std::string outBytes = EncodeWideToBytes(outW, enc, tailByte);
    if (outBytes == raw) {
        return true;
    }

    std::wstring bakPath = b.iniPath + L".yomi.bak";
    if (!PathExists(bakPath)) {
        if (!CopyFileReplace(b.iniPath, bakPath)) {
            err = T("err.access_denied");
            LOGE(L"WriteModKeyBind: failed to create backup %ls", bakPath.c_str());
            return false;
        }
    }

    if (!WriteFileBytes(b.iniPath, outBytes)) {
        err = T("err.access_denied");
        LOGE(L"WriteModKeyBind: failed to write %ls", b.iniPath.c_str());
        return false;
    }

    LOGI(L"WriteModKeyBind: updated [%ls] in %ls", b.section.c_str(), b.iniPath.c_str());
    return true;
}

bool RestoreModIniBackup(const ModInfo& m, std::wstring& err) {
    err.clear();
    if (m.path.empty() || !IsDir(m.path)) {
        err = T("err.not_found");
        LOGE(L"RestoreModIniBackup: mod path missing: %ls", m.path.c_str());
        return false;
    }

    std::vector<std::wstring> baks;
    CollectBakFiles(m.path, 0, 6, baks);
    if (baks.empty()) {
        err = T("err.not_found");
        LOGW(L"RestoreModIniBackup: no .yomi.bak found in %ls", m.path.c_str());
        return false;
    }

    const size_t kBakSuffixLen = 9; // L".yomi.bak"
    int restored = 0;
    for (const auto& bakPath : baks) {
        if (bakPath.size() <= kBakSuffixLen) continue;
        std::wstring origPath = bakPath.substr(0, bakPath.size() - kBakSuffixLen);
        if (!CopyFileReplace(bakPath, origPath)) {
            err = T("err.access_denied");
            LOGE(L"RestoreModIniBackup: failed to restore %ls -> %ls", bakPath.c_str(), origPath.c_str());
            return false;
        }
        if (!DeleteFileW(bakPath.c_str())) {
            LOGW(L"RestoreModIniBackup: restored %ls but failed to delete backup %ls",
                 origPath.c_str(), bakPath.c_str());
        }
        ++restored;
    }

    if (restored == 0) {
        err = T("err.not_found");
        return false;
    }
    LOGI(L"RestoreModIniBackup: restored %d ini file(s) in %ls", restored, m.path.c_str());
    return true;
}

bool IsGameRunning(const GameDef& g) {
    return !FindGamePids(g).empty();
}

bool SendReloadKey(const GameDef& g) {
    std::vector<DWORD> pids = FindGamePids(g);
    if (pids.empty()) {
        return false;
    }

    EnumGameWindowCtx ctx;
    ctx.pids = &pids;
    EnumWindows(EnumGameWindowProc, reinterpret_cast<LPARAM>(&ctx));

    HWND targetWnd = ctx.primaryWnd ? ctx.primaryWnd : ctx.fallbackWnd;
    DWORD targetPid = ctx.primaryWnd ? ctx.primaryPid : ctx.fallbackPid;
    if (!targetWnd || targetPid == 0) {
        LOGW(L"SendReloadKey(%ls): game running (pid=%lu) but no visible top-level window",
             g.id ? g.id : L"?", pids[0]);
        return false;
    }

    AllowSetForegroundWindow(targetPid);
    if (IsIconic(targetWnd)) {
        ShowWindow(targetWnd, SW_RESTORE);
    }

    HWND fg = GetForegroundWindow();
    if (fg != targetWnd) {
        DWORD fgThread = fg ? GetWindowThreadProcessId(fg, nullptr) : 0;
        DWORD curThread = GetCurrentThreadId();
        bool attached = false;
        if (fgThread != 0 && fgThread != curThread) {
            attached = (AttachThreadInput(curThread, fgThread, TRUE) != FALSE);
        }
        BringWindowToTop(targetWnd);
        SetForegroundWindow(targetWnd);
        if (attached) {
            AttachThreadInput(curThread, fgThread, FALSE);
        }
    }

    Sleep(150);

    WORD vsc = static_cast<WORD>(MapVirtualKeyW(VK_F10, MAPVK_VK_TO_VSC));
    INPUT inputs[2] = {};
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = VK_F10;
    inputs[0].ki.wScan = vsc;
    inputs[0].ki.dwFlags = 0;

    inputs[1].type = INPUT_KEYBOARD;
    inputs[1].ki.wVk = VK_F10;
    inputs[1].ki.wScan = vsc;
    inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;

    UINT sent = SendInput(2, inputs, sizeof(INPUT));
    LOGI(L"SendReloadKey(%ls): sent F10 to hwnd=0x%p (pid=%lu, sent=%u)",
         g.id ? g.id : L"?", targetWnd, targetPid, sent);
    return sent == 2;
}

std::vector<ModConflict> FindModConflicts(const GameDef& g) {
    std::vector<ModConflict> result;
    std::vector<ModInfo> mods = ScanMods(g);
    std::map<std::wstring, std::vector<std::wstring>> hashToMods;

    for (const auto& m : mods) {
        if (!m.enabled) continue;
        std::vector<std::wstring> iniFiles;
        CollectActiveIniFiles(m.path, 0, 4, iniFiles);

        for (const auto& iniPath : iniFiles) {
            std::wstring text;
            if (!ReadTextFile(iniPath, text)) continue;

            // 0.1.1 (IMM PR #174 idea): a [TextureOverride*]/[ShaderOverride*] section only conflicts when it really overrides
            // something (ps-t*, vb*, ib, draw, run, handling, ...). Sections with just hash/match_* lines, or with
            // allow_duplicate_hash, are not reported (fewer false "conflicts").
            bool inOverrideSec = false, secAction = false, secAllowDup = false;
            std::wstring secHash;
            auto commitSection = [&]() {
                if (inOverrideSec && secAction && !secAllowDup && !secHash.empty()) {
                    auto& modList = hashToMods[secHash];
                    bool dup = false;
                    for (const auto& existing : modList) if (IEquals(existing, m.displayName)) { dup = true; break; }
                    if (!dup) modList.push_back(m.displayName);
                }
                inOverrideSec = secAction = secAllowDup = false;
                secHash.clear();
            };
            auto lines = SplitLinesPreserveEol(text);
            for (const auto& l : lines) {
                std::wstring active = StripCommentAndTrim(l.text);
                if (active.empty()) continue;

                std::wstring secName;
                if (TryParseSectionHeader(active, secName)) {
                    commitSection();
                    inOverrideSec = IStartsWith(secName, L"TextureOverride") ||
                                    IStartsWith(secName, L"ShaderOverride");
                    continue;
                }

                if (!inOverrideSec) continue;
                size_t eq = active.find(L'=');
                std::wstring lhs = ToLowerW(TrimW(eq == std::wstring::npos ? active : active.substr(0, eq)));
                std::wstring rhs = eq == std::wstring::npos ? L"" : ToLowerW(TrimW(active.substr(eq + 1)));
                if (lhs == L"hash") { secHash = rhs; continue; }
                if (lhs == L"allow_duplicate_hash") { secAllowDup = (rhs == L"true" || rhs == L"1" || rhs == L"overrule"); continue; }
                if (lhs == L"match_first_index" || lhs == L"match_index_count" || lhs == L"match_priority" ||
                    lhs == L"filter_index" || lhs == L"match_type" || lhs == L"format") continue;
                secAction = true;   // any other statement (ps-t0 = ..., vb0 = ..., ib = ..., handling = skip, drawindexed, run = ...)
            }
            commitSection();
        }
    }

    for (auto& kv : hashToMods) {
        if (kv.second.size() >= 2) {
            ModConflict c;
            c.hash = kv.first;
            c.mods = std::move(kv.second);
            result.push_back(std::move(c));
        }
    }
    return result;
}

IntegrityReport CheckImporterIntegrity(const GameDef& g) {
    IntegrityReport rep;
    std::wstring impDir = ImporterDir(g);
    std::wstring impName = g.importer ? g.importer : L"";

    std::wstring d3dxPath = JoinPath(impDir, L"d3dx.ini");
    if (!PathExists(d3dxPath) || IsDir(d3dxPath)) {
        rep.missing.push_back(L"d3dx.ini");
    }
    if (!IsDir(JoinPath(impDir, L"Mods"))) {
        rep.missing.push_back(L"Mods\\");
    }
    if (!IsDir(JoinPath(impDir, L"ShaderFixes"))) {
        rep.missing.push_back(L"ShaderFixes\\");
    }

    if (!impName.empty() && !IEquals(impName, L"3DMIGOTO")) {
        std::wstring coreSub = JoinPath(JoinPath(impDir, L"Core"), impName);
        if (IEquals(impName, L"WWMI")) {
            std::wstring wwmiMain = JoinPath(coreSub, L"WuWa-Model-Importer.ini");
            std::wstring fallbackMain = JoinPath(coreSub, L"main.ini");
            if (!PathExists(wwmiMain) && !PathExists(fallbackMain)) {
                rep.missing.push_back(L"Core\\WWMI\\WuWa-Model-Importer.ini");
            }
        } else {
            std::wstring mainIni = JoinPath(coreSub, L"main.ini");
            std::wstring altIni = JoinPath(coreSub, impName + L".ini");
            if (!PathExists(mainIni) && !PathExists(altIni)) {
                rep.missing.push_back(L"Core\\" + impName + L"\\main.ini");
            }
        }
    }

    if (g.usesXxmiLibs) {
        std::wstring xxmiDir = JoinPath(PackagesDir(), L"XXMI");
        if (!PathExists(JoinPath(impDir, L"d3d11.dll")) &&
            !PathExists(JoinPath(xxmiDir, L"d3d11.dll"))) {
            rep.missing.push_back(L"d3d11.dll");
        }
        if (!PathExists(JoinPath(impDir, L"d3dcompiler_47.dll")) &&
            !PathExists(JoinPath(xxmiDir, L"d3dcompiler_47.dll"))) {
            rep.missing.push_back(L"d3dcompiler_47.dll");
        }
        if (!PathExists(JoinPath(xxmiDir, L"3dmloader.dll"))) {
            rep.missing.push_back(L"Packages\\XXMI\\3dmloader.dll");
        }
    } else {
        if (!PathExists(JoinPath(impDir, L"d3d11.dll"))) {
            rep.missing.push_back(L"d3d11.dll");
        }
    }

    // 0.0.8 (Claude): extra files listed by the Model Importer catalog (Yomi-Game-Mod-Model-Importer requiredFiles)
    if (const ImporterDef* def = FindImporterDef(impName)) {
        for (auto& rel : def->requiredFiles) {
            bool listed = false;
            for (auto& m : rep.missing) if (IEquals(m, rel)) listed = true;
            if (listed || IEquals(rel, L"d3d11.dll") || IEquals(rel, L"d3dx.ini")) continue;   // handled above (XXMI libs may live in Packages)
            if (!PathExists(JoinPath(impDir, rel))) {
                bool alt = IEquals(impName, L"WWMI") || PathExists(JoinPath(JoinPath(JoinPath(impDir, L"Core"), impName), impName + L".ini"));
                if (!alt) rep.missing.push_back(rel);
            }
        }
    }
    rep.ok = rep.missing.empty();
    return rep;
}

bool CyclePreset(const GameDef& g, int dir, std::wstring& outName, std::wstring& err) {
    outName.clear();
    err.clear();

    std::vector<std::wstring> presets = ListPresets(g);
    if (presets.empty()) {
        err = T("err.not_found");
        return false;
    }

    std::wstring cur = StateOf(g).lastPreset;
    int curIdx = -1;
    for (int i = 0; i < static_cast<int>(presets.size()); ++i) {
        if (IEquals(presets[static_cast<size_t>(i)], cur)) {
            curIdx = i;
            break;
        }
    }

    int n = static_cast<int>(presets.size());
    int step = (dir >= 0) ? 1 : -1;
    int nextIdx = (curIdx < 0) ? ((step > 0) ? 0 : (n - 1)) : ((curIdx + step + n) % n);

    const std::wstring& next = presets[static_cast<size_t>(nextIdx)];
    if (!ApplyPreset(g, next, err)) {
        return false;
    }

    StateOf(g).lastPreset = next;
    SaveConfig();
    outName = next;
    return true;
}

namespace {

bool IsValidHashToken(const std::wstring& s) {
    if (s.empty() || s.size() > 64) return false;
    for (wchar_t c : s) {
        if (!std::iswalnum(c) && c != L'_' && c != L'-') return false;
    }
    return true;
}

std::wstring UnquoteCsvField(std::wstring s) {
    s = TrimW(s);
    if (s.size() >= 2 && s.front() == L'"' && s.back() == L'"') {
        s = TrimW(s.substr(1, s.size() - 2));
    }
    return s;
}

bool RecyclePathWithAttrRetry(const std::wstring& path) {
    if (MoveToRecycleBin(path)) return true;
    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
    return MoveToRecycleBin(path);
}

bool IsJunkModFileName(const std::wstring& name) {
    return IEquals(name, L"Thumbs.db") ||
           IEquals(name, L"desktop.ini") ||
           IEquals(name, L".DS_Store") ||
           EndsWithI(name, L".tmp");
}

struct CleanupFileEntry {
    std::wstring fullPath;
    std::wstring relPath;
    FILETIME writeTime{};
};

void ScanModsForCleanup(const std::wstring& rootDir, const std::wstring& relPrefix, int depth, bool isAsset,
                        std::vector<std::wstring>& junkDirs,
                        std::vector<CleanupFileEntry>& junkFiles,
                        std::vector<CleanupFileEntry>& iniFiles,
                        std::vector<CleanupFileEntry>& bakFiles) {
    if (depth > 10) return;
    std::wstring curDir = relPrefix.empty() ? rootDir : JoinPath(rootDir, relPrefix);

    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(curDir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;

    std::vector<std::pair<std::wstring, std::wstring>> subdirs;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) continue;

        std::wstring name = fd.cFileName;
        std::wstring rel = relPrefix.empty() ? name : (relPrefix + L"\\" + name);
        std::wstring full = JoinPath(curDir, name);

        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (isAsset && depth == 0 && (IEquals(name, L"_backup") || IEquals(name, L"_applied"))) {
                continue;
            }
            if (IEquals(name, L"__MACOSX")) {
                junkDirs.push_back(rel);
                continue;
            }
            subdirs.emplace_back(std::move(full), std::move(rel));
        } else {
            CleanupFileEntry e{ full, rel, fd.ftLastWriteTime };
            if (IsJunkModFileName(name)) {
                junkFiles.push_back(std::move(e));
            } else if (EndsWithI(name, L".yomi.bak")) {
                bakFiles.push_back(std::move(e));
            } else if (EndsWithI(name, L".ini")) {
                iniFiles.push_back(std::move(e));
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);

    std::sort(subdirs.begin(), subdirs.end(), [](const auto& a, const auto& b) {
        return ICompareW(a.second, b.second) < 0;
    });
    for (const auto& sd : subdirs) {
        ScanModsForCleanup(rootDir, sd.second, depth + 1, isAsset, junkDirs, junkFiles, iniFiles, bakFiles);
    }
}

bool DirHasAnyNonReparseFile(const std::wstring& dir, int depth = 0) {
    if (depth > 10) return true;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return false;

    bool hasFile = false;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (DirHasAnyNonReparseFile(JoinPath(dir, fd.cFileName), depth + 1)) {
                hasFile = true;
                break;
            }
        } else {
            hasFile = true;
            break;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return hasFile;
}

bool DirHasDirectIniFile(const std::wstring& dir) {
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool found = false;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) continue;
        if (EndsWithI(fd.cFileName, L".ini") && !IEquals(fd.cFileName, L"desktop.ini")) {
            found = true;
            break;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return found;
}

} // namespace

static std::vector<HashFix> ManifestJsonHashFixes(const GameDef& g) {
    std::vector<HashFix> result;
    if (!g.id || !*g.id) return result;

    std::wstring manifestPath = JoinPath(ExtensionsDir(), std::wstring(g.id) + L".json");
    std::string raw;
    if (!ReadFileBytes(manifestPath, raw)) return result;

    JVal root;
    if (!ParseJson(raw, root) || root.type != JVal::Obj) return result;

    const JVal* arr = root.get("hashFixes");
    if (!arr || arr->type != JVal::Arr) return result;

    for (const auto& item : arr->arr) {
        if (item.type != JVal::Obj) continue;
        std::wstring oldH = TrimW(item.wstr("old"));
        std::wstring newH = TrimW(item.wstr("new"));
        std::wstring note = TrimW(item.wstr("note"));
        if (!IsValidHashToken(oldH) || !IsValidHashToken(newH)) continue;
        result.push_back(HashFix{std::move(oldH), std::move(newH), std::move(note)});
    }
    return result;
}

std::vector<HashFix> ManifestHashFixes(const GameDef& g) {
    std::vector<HashFix> result = ManifestJsonHashFixes(g);
    if (!g.id || !*g.id) return result;
    // 0.1.0: hash pairs shipped in the extension package (data/hashfix.csv, content store) are merged after the manifest's own list
    std::wstring pkg = ExtFileByRole(g.id, L"hashfix");
    if (!pkg.empty()) {
        std::vector<HashFix> extra; std::wstring perr;
        if (LoadHashFixFile(pkg, extra, perr)) {
            std::set<std::wstring> seen;
            for (auto& f : result) seen.insert(f.oldHash + L">" + f.newHash);
            for (auto& f : extra) if (seen.insert(f.oldHash + L">" + f.newHash).second) result.push_back(std::move(f));
        }
    }
    return result;
}

bool LoadHashFixFile(const std::wstring& path, std::vector<HashFix>& out, std::wstring& err) {
    out.clear();
    err.clear();

    if (path.empty() || !PathExists(path) || IsDir(path)) {
        err = T("err.not_found");
        return false;
    }

    std::wstring text;
    if (!ReadTextFile(path, text)) {
        err = T("err.not_found");
        return false;
    }

    auto lines = SplitLinesPreserveEol(text);
    for (const auto& l : lines) {
        std::wstring line = TrimW(l.text);
        if (line.empty()) continue;
        if (line[0] == L'#' || line[0] == L';' || IStartsWith(line, L"//")) continue;

        std::wstring oldH, newH, note;
        size_t c1 = line.find(L',');
        if (c1 != std::wstring::npos) {
            oldH = UnquoteCsvField(line.substr(0, c1));
            std::wstring rest = line.substr(c1 + 1);
            size_t c2 = rest.find(L',');
            if (c2 != std::wstring::npos) {
                newH = UnquoteCsvField(rest.substr(0, c2));
                note = UnquoteCsvField(rest.substr(c2 + 1));
            } else {
                newH = UnquoteCsvField(rest);
            }
        } else {
            // Also accept tab/arrow/whitespace two-column plain text pairs
            size_t arrow = line.find(L"->");
            if (arrow != std::wstring::npos) {
                oldH = TrimW(line.substr(0, arrow));
                newH = TrimW(line.substr(arrow + 2));
            } else {
                size_t ws = 0;
                while (ws < line.size() && line[ws] != L' ' && line[ws] != L'\t' && line[ws] != L';') ++ws;
                if (ws < line.size()) {
                    oldH = TrimW(line.substr(0, ws));
                    size_t ws2 = ws;
                    while (ws2 < line.size() && (line[ws2] == L' ' || line[ws2] == L'\t')) ++ws2;
                    newH = TrimW(line.substr(ws2));
                }
            }
        }

        if ((IEquals(oldH, L"old") || IEquals(oldH, L"old_hash") || IEquals(oldH, L"oldHash")) &&
            (IEquals(newH, L"new") || IEquals(newH, L"new_hash") || IEquals(newH, L"newHash"))) {
            continue;
        }
        if (!IsValidHashToken(oldH) || !IsValidHashToken(newH)) continue;
        out.push_back(HashFix{std::move(oldH), std::move(newH), std::move(note)});
    }

    if (out.empty()) {
        err = TT("hashfix.empty_file",
                 L"Không tìm thấy cặp hash hợp lệ nào trong tệp.",
                 L"No valid hash pairs found in the file.");
        return false;
    }
    return true;
}

bool ApplyHashFixes(const GameDef& g, const ModInfo& m, const std::vector<HashFix>& fixes, int& replaced, std::wstring& err) {
    (void)g;
    replaced = 0;
    err.clear();

    if (m.path.empty() || !IsDir(m.path)) {
        err = T("err.not_found");
        LOGE(L"ApplyHashFixes: mod path missing: %ls", m.path.c_str());
        return false;
    }
    if (fixes.empty()) {
        return true;
    }

    std::map<std::wstring, std::wstring> fixMap;
    for (const auto& f : fixes) {
        std::wstring oldH = TrimW(f.oldHash);
        std::wstring newH = TrimW(f.newHash);
        if (!IsValidHashToken(oldH) || !IsValidHashToken(newH)) continue;
        if (IEquals(oldH, newH)) continue;
        fixMap[ToLowerW(oldH)] = newH;
    }
    if (fixMap.empty()) {
        return true;
    }

    std::vector<std::wstring> iniFiles;
    CollectActiveIniFiles(m.path, 0, 5, iniFiles);
    std::sort(iniFiles.begin(), iniFiles.end(), [](const std::wstring& a, const std::wstring& b) {
        return ICompareW(a, b) < 0;
    });

    for (const auto& iniPath : iniFiles) {
        std::string raw;
        if (!ReadFileBytes(iniPath, raw)) {
            LOGW(L"ApplyHashFixes: failed to read %ls", iniPath.c_str());
            continue;
        }

        std::wstring wText;
        TextEncoding enc = TextEncoding::Utf8NoBom;
        std::string tailByte;
        DecodeBytesToWide(raw, wText, enc, tailByte);

        std::vector<WideLine> lines = SplitLinesPreserveEol(wText);
        int fileReplaced = 0;

        for (auto& l : lines) {
            std::wstring active = StripCommentAndTrim(l.text);
            if (active.empty()) continue;

            size_t eq = active.find(L'=');
            if (eq == std::wstring::npos) continue;

            std::wstring lhs = TrimW(active.substr(0, eq));
            if (!IEquals(lhs, L"hash")) continue;

            std::wstring rhs = TrimW(active.substr(eq + 1));
            auto it = fixMap.find(ToLowerW(rhs));
            if (it == fixMap.end()) continue;
            if (IEquals(rhs, it->second)) continue;

            l.text = ReplaceValueAfterEquals(l.text, it->second);
            ++fileReplaced;
        }

        if (fileReplaced > 0) {
            std::wstring outW;
            outW.reserve(wText.size() + 64);
            for (const auto& l : lines) {
                outW += l.text;
                outW += l.eol;
            }
            std::string outBytes = EncodeWideToBytes(outW, enc, tailByte);
            if (outBytes != raw) {
                std::wstring bakPath = iniPath + L".yomi.bak";
                if (!PathExists(bakPath)) {
                    if (!CopyFileReplace(iniPath, bakPath)) {
                        err = T("err.access_denied");
                        LOGE(L"ApplyHashFixes: failed to create backup %ls", bakPath.c_str());
                        return false;
                    }
                }
                if (!WriteFileBytes(iniPath, outBytes)) {
                    err = T("err.access_denied");
                    LOGE(L"ApplyHashFixes: failed to write %ls", iniPath.c_str());
                    return false;
                }
                replaced += fileReplaced;
                LOGI(L"ApplyHashFixes: updated %d hash line(s) in %ls", fileReplaced, iniPath.c_str());
            }
        }
    }

    return true;
}

std::vector<std::wstring> CleanupMods(const GameDef& g, bool fix, std::wstring& err) {
    err.clear();
    std::vector<std::wstring> report;

    bool isAsset = (g.modType == ModType::Asset);
    std::wstring rootDir = isAsset ? AssetModsDir(g) : ModsDir(g);
    if (rootDir.empty() || !IsDir(rootDir)) {
        return report;
    }

    std::vector<std::wstring> junkDirs;
    std::vector<CleanupFileEntry> junkFiles;
    std::vector<CleanupFileEntry> iniFiles;
    std::vector<CleanupFileEntry> bakFiles;
    ScanModsForCleanup(rootDir, L"", 0, isAsset, junkDirs, junkFiles, iniFiles, bakFiles);

    std::sort(junkDirs.begin(), junkDirs.end(), [](const auto& a, const auto& b) { return ICompareW(a, b) < 0; });
    std::sort(junkFiles.begin(), junkFiles.end(), [](const auto& a, const auto& b) { return ICompareW(a.relPath, b.relPath) < 0; });
    std::sort(iniFiles.begin(), iniFiles.end(), [](const auto& a, const auto& b) { return ICompareW(a.relPath, b.relPath) < 0; });
    std::sort(bakFiles.begin(), bakFiles.end(), [](const auto& a, const auto& b) { return ICompareW(a.relPath, b.relPath) < 0; });

    for (const auto& rel : junkDirs) {
        std::wstring full = JoinPath(rootDir, rel);
        if (fix) {
            if (RecyclePathWithAttrRetry(full)) {
                report.push_back(std::wstring(TT("cleanup.removed_junk", L"Đã chuyển rác vào Thùng rác: ", L"Moved junk to Recycle Bin: ")) + rel + L"\\");
            } else {
                if (err.empty()) err = T("err.access_denied");
                report.push_back(std::wstring(TT("cleanup.remove_failed", L"Không thể xoá: ", L"Failed to remove: ")) + rel + L"\\");
                LOGW(L"CleanupMods: failed to recycle %ls", full.c_str());
            }
        } else {
            report.push_back(std::wstring(TT("cleanup.found_junk", L"Thư mục/tệp rác: ", L"Junk item: ")) + rel + L"\\");
        }
    }

    for (const auto& jf : junkFiles) {
        if (fix) {
            if (RecyclePathWithAttrRetry(jf.fullPath)) {
                report.push_back(std::wstring(TT("cleanup.removed_junk", L"Đã chuyển rác vào Thùng rác: ", L"Moved junk to Recycle Bin: ")) + jf.relPath);
            } else {
                if (err.empty()) err = T("err.access_denied");
                report.push_back(std::wstring(TT("cleanup.remove_failed", L"Không thể xoá: ", L"Failed to remove: ")) + jf.relPath);
                LOGW(L"CleanupMods: failed to recycle %ls", jf.fullPath.c_str());
            }
        } else {
            report.push_back(std::wstring(TT("cleanup.found_junk", L"Thư mục/tệp rác: ", L"Junk item: ")) + jf.relPath);
        }
    }

    // Empty mod folders (checked after junk removal when fix=true)
    std::vector<std::pair<std::wstring, std::wstring>> emptyDirs;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(rootDir, L"*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) continue;

            std::wstring d1Name = fd.cFileName;
            if (isAsset && (IEquals(d1Name, L"_backup") || IEquals(d1Name, L"_applied"))) continue;
            if (IEquals(d1Name, L"__MACOSX")) continue;

            std::wstring d1Full = JoinPath(rootDir, d1Name);
            if (!DirHasAnyNonReparseFile(d1Full)) {
                emptyDirs.emplace_back(d1Full, d1Name);
            } else if (!isAsset && !DirHasDirectIniFile(d1Full)) {
                WIN32_FIND_DATAW fd2{};
                HANDLE h2 = FindFirstFileW(JoinPath(d1Full, L"*").c_str(), &fd2);
                if (h2 != INVALID_HANDLE_VALUE) {
                    do {
                        if (wcscmp(fd2.cFileName, L".") == 0 || wcscmp(fd2.cFileName, L"..") == 0) continue;
                        if ((fd2.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
                        if ((fd2.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) continue;
                        std::wstring d2Name = fd2.cFileName;
                        if (IEquals(d2Name, L"__MACOSX")) continue;
                        std::wstring d2Full = JoinPath(d1Full, d2Name);
                        if (!DirHasAnyNonReparseFile(d2Full)) {
                            emptyDirs.emplace_back(d2Full, d1Name + L"\\" + d2Name);
                        }
                    } while (FindNextFileW(h2, &fd2));
                    FindClose(h2);
                }
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }

    std::sort(emptyDirs.begin(), emptyDirs.end(), [](const auto& a, const auto& b) {
        return ICompareW(a.second, b.second) < 0;
    });
    for (const auto& ed : emptyDirs) {
        if (fix) {
            if (RecyclePathWithAttrRetry(ed.first)) {
                report.push_back(std::wstring(TT("cleanup.removed_empty", L"Đã xoá thư mục mod rỗng: ", L"Removed empty mod folder: ")) + ed.second + L"\\");
            } else {
                if (err.empty()) err = T("err.access_denied");
                report.push_back(std::wstring(TT("cleanup.remove_failed", L"Không thể xoá: ", L"Failed to remove: ")) + ed.second + L"\\");
            }
        } else {
            report.push_back(std::wstring(TT("cleanup.found_empty", L"Thư mục mod rỗng: ", L"Empty mod folder: ")) + ed.second + L"\\");
        }
    }

    // Duplicate [TextureOverride*] section names within one .ini (report only)
    for (const auto& ini : iniFiles) {
        std::wstring text;
        if (!ReadTextFile(ini.fullPath, text)) continue;
        struct SecEntry {
            std::wstring display;
            int count = 0;
        };
        std::map<std::wstring, SecEntry> seen;
        std::vector<std::wstring> order;
        auto lines = SplitLinesPreserveEol(text);
        for (const auto& l : lines) {
            std::wstring active = StripCommentAndTrim(l.text);
            if (active.empty()) continue;
            std::wstring secName;
            if (TryParseSectionHeader(active, secName) && IStartsWith(secName, L"TextureOverride")) {
                std::wstring key = ToLowerW(secName);
                auto it = seen.find(key);
                if (it == seen.end()) {
                    seen.emplace(key, SecEntry{secName, 1});
                    order.push_back(key);
                } else {
                    ++it->second.count;
                }
            }
        }
        for (const auto& key : order) {
            const auto& se = seen[key];
            if (se.count >= 2) {
                report.push_back(
                    std::wstring(TT("cleanup.dup_section", L"Trùng section trong INI (chỉ báo cáo): ", L"Duplicate INI section (report only): ")) +
                    ini.relPath + L" -> [" + se.display + L"] (x" + std::to_wstring(se.count) + L")");
            }
        }
    }

    // *.yomi.bak older than current .ini (report only)
    const size_t kBakLen = 9; // L".yomi.bak"
    for (const auto& bak : bakFiles) {
        if (bak.fullPath.size() <= kBakLen) continue;
        std::wstring origPath = bak.fullPath.substr(0, bak.fullPath.size() - kBakLen);
        WIN32_FILE_ATTRIBUTE_DATA fad{};
        if (!GetFileAttributesExW(origPath.c_str(), GetFileExInfoStandard, &fad)) continue;
        if ((fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) continue;
        if (CompareFileTime(&bak.writeTime, &fad.ftLastWriteTime) < 0) {
            report.push_back(
                std::wstring(TT("cleanup.old_bak", L"Bản sao lưu .yomi.bak cũ hơn .ini (chỉ báo cáo): ", L"Backup .yomi.bak older than .ini (report only): ")) +
                bak.relPath);
        }
    }


    // 0.1.1 (IMM v4.8.11 PR #173 idea): Arknights: Endfield compatibility check, READ-ONLY (never edits a file).
    // Reports: resource files that do not exist, match_first_index without match_index_count, override sections with no statement.
    if (g.id && IEquals(g.id, L"ef")) {
        const wchar_t* tag = TT("cleanup.ef", L"Endfield (chỉ báo cáo): ", L"Endfield (report only): ");
        for (const auto& ini : iniFiles) {
            std::wstring text;
            if (!ReadTextFile(ini.fullPath, text)) continue;
            const std::wstring iniDir = ParentOf(ini.fullPath);
            std::wstring sec;
            bool secIsOverride = false, secHasStmt = false, hasFirst = false, hasCount = false;
            auto endSection = [&]() {
                if (!sec.empty() && secIsOverride) {
                    if (!secHasStmt)
                        report.push_back(std::wstring(tag) + ini.relPath + L" -> [" + sec + L"] " +
                                         TT("cleanup.ef_empty", L"không có lệnh nào", L"has no statement"));
                    if (hasFirst && !hasCount)
                        report.push_back(std::wstring(tag) + ini.relPath + L" -> [" + sec + L"] " +
                                         TT("cleanup.ef_count", L"có match_first_index nhưng thiếu match_index_count",
                                            L"has match_first_index without match_index_count"));
                }
                secIsOverride = secHasStmt = hasFirst = hasCount = false;
            };
            for (const auto& l : SplitLinesPreserveEol(text)) {
                std::wstring a = StripCommentAndTrim(l.text);
                if (a.empty()) continue;
                std::wstring name;
                if (TryParseSectionHeader(a, name)) {
                    endSection();
                    sec = name;
                    secIsOverride = IStartsWith(name, L"TextureOverride") || IStartsWith(name, L"ShaderOverride");
                    continue;
                }
                size_t eq = a.find(L'=');
                std::wstring lhs = ToLowerW(TrimW(eq == std::wstring::npos ? a : a.substr(0, eq)));
                std::wstring rhs = eq == std::wstring::npos ? L"" : TrimW(a.substr(eq + 1));
                if (lhs == L"match_first_index") hasFirst = true;
                else if (lhs == L"match_index_count") hasCount = true;
                else if (lhs != L"hash") secHasStmt = true;
                if (lhs == L"filename" && !rhs.empty() && IStartsWith(sec, L"Resource")) {
                    std::wstring rel = rhs;
                    if (rel.size() >= 2 && rel.front() == L'"' && rel.back() == L'"') rel = rel.substr(1, rel.size() - 2);
                    std::wstring full = (rel.size() > 1 && rel[1] == L':') ? rel : JoinPath(iniDir, rel);
                    if (!PathExists(full))
                        report.push_back(std::wstring(tag) + ini.relPath + L" -> [" + sec + L"] " +
                                         TT("cleanup.ef_missing", L"thiếu tệp ", L"missing file ") + rel);
                }
            }
            endSection();
        }
    }
    return report;
}

} // namespace yomi
