// Yomi-Game Mod Launcher - FOMOD installer (owner: Antigravity).
// Minimal self-written XML parser (no MSXML/COM, Win7 SP1+ compatible, UTF-8/UTF-16 BOM),
// zip-slip safe file/folder application, and multi-step modal Win32 wizard.
#include "ui.h"

#include <dwmapi.h>
#include <windowsx.h>

namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace yomi {
namespace {

// ---------------------------------------------------------------- string & path helpers
std::wstring TrimW(const std::wstring& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r' || s[a] == L'\n')) ++a;
    size_t b = s.size();
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == L'\r' || s[b - 1] == L'\n')) --b;
    return s.substr(a, b - a);
}

std::wstring NormalizeSlashes(std::wstring p) {
    for (wchar_t& c : p) {
        if (c == L'/') c = L'\\';
    }
    return p;
}

std::wstring NormalizeNewlines(const std::wstring& s) {
    std::wstring out;
    out.reserve(s.size() + 16);
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'\r') {
            out += L"\r\n";
            if (i + 1 < s.size() && s[i + 1] == L'\n') ++i;
        } else if (s[i] == L'\n') {
            out += L"\r\n";
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

int ICompareW(const std::wstring& a, const std::wstring& b) {
    int cmp = CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE);
    if (cmp != 0) return cmp - 2;
    return a < b ? -1 : (a > b ? 1 : 0);
}

std::wstring ResolveFullPath(const std::wstring& path) {
    if (path.empty()) return L"";
    DWORD needed = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
    if (needed == 0) return NormalizeSlashes(path);
    std::vector<wchar_t> buf(needed + 1, L'\0');
    DWORD got = GetFullPathNameW(path.c_str(), needed + 1, buf.data(), nullptr);
    if (got == 0 || got > needed) return NormalizeSlashes(path);
    std::wstring res(buf.data(), got);
    while (res.size() > 3 && res.back() == L'\\') res.pop_back();
    return res;
}

bool IsPathInsideDir(const std::wstring& baseDir, const std::wstring& candidatePath) {
    std::wstring base = ResolveFullPath(baseDir);
    std::wstring cand = ResolveFullPath(candidatePath);
    if (base.empty() || cand.empty()) return false;
    if (IEquals(base, cand)) return true;
    std::wstring prefix = base;
    if (prefix.back() != L'\\') prefix += L'\\';
    return IStartsWith(cand, prefix);
}

// Strict zip-slip check: rejects "..", ".", ":", leading slashes/UNC, control chars, invalid Windows chars.
bool IsSafeFomodRelPath(const std::wstring& raw, bool allowEmpty, bool allowTrailingSlash, std::wstring& outNorm) {
    outNorm.clear();
    std::wstring trimmed = TrimW(raw);
    if (trimmed.empty()) return allowEmpty;
    if (trimmed.find(L':') != std::wstring::npos) return false;

    std::wstring norm = NormalizeSlashes(trimmed);
    if (norm[0] == L'\\') return false;

    bool hadTrailing = (norm.back() == L'\\');
    if (hadTrailing && !allowTrailingSlash) {
        while (!norm.empty() && norm.back() == L'\\') norm.pop_back();
        if (norm.empty()) return allowEmpty;
    }

    std::wstring rebuilt;
    size_t pos = 0;
    while (pos <= norm.size()) {
        size_t next = norm.find(L'\\', pos);
        if (next == std::wstring::npos) next = norm.size();
        std::wstring seg = norm.substr(pos, next - pos);
        if (seg.empty()) {
            if (next == norm.size() && hadTrailing && allowTrailingSlash) {
                break;
            }
            return false;
        }
        if (seg == L"." || seg == L"..") return false;
        bool onlyDotsOrSpaces = true;
        for (wchar_t c : seg) {
            if (static_cast<unsigned int>(c) < 32u || wcschr(L"<>\"|?*", c) != nullptr) {
                return false;
            }
            if (c != L'.' && c != L' ') onlyDotsOrSpaces = false;
        }
        if (onlyDotsOrSpaces) return false;
        if (!rebuilt.empty()) rebuilt += L'\\';
        rebuilt += seg;
        if (next == norm.size()) break;
        pos = next + 1;
    }

    if (rebuilt.empty()) return allowEmpty;
    if (hadTrailing && allowTrailingSlash) rebuilt += L'\\';
    outNorm = std::move(rebuilt);
    return true;
}

std::wstring FindChildCaseInsensitive(const std::wstring& dir, const std::wstring& name, bool wantDir) {
    if (dir.empty() || name.empty()) return L"";
    std::wstring direct = JoinPath(dir, name);
    if (wantDir ? IsDir(direct) : (PathExists(direct) && !IsDir(direct))) {
        return direct;
    }
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return L"";
    std::wstring found;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        bool isD = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (isD != wantDir) continue;
        if (IEquals(fd.cFileName, name)) {
            found = JoinPath(dir, fd.cFileName);
            break;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return found;
}

// Resolves a safe relative path under baseDir, falling back to case-insensitive segment lookup (for Wine/Linux).
std::wstring ResolveRelPath(const std::wstring& baseDir, const std::wstring& normRel, bool wantDir) {
    if (normRel.empty()) return baseDir;
    std::wstring direct = JoinPath(baseDir, normRel);
    if (wantDir ? IsDir(direct) : (PathExists(direct) && !IsDir(direct))) {
        return direct;
    }
    std::wstring cur = baseDir;
    size_t pos = 0;
    while (pos < normRel.size()) {
        size_t next = normRel.find(L'\\', pos);
        bool last = (next == std::wstring::npos);
        std::wstring seg = last ? normRel.substr(pos) : normRel.substr(pos, next - pos);
        cur = FindChildCaseInsensitive(cur, seg, last ? wantDir : true);
        if (cur.empty()) return L"";
        if (last) break;
        pos = next + 1;
    }
    return cur;
}

bool CopyDirSafeRecursive(const std::wstring& srcRoot, const std::wstring& srcDir,
                          const std::wstring& dstRoot, const std::wstring& dstDir, std::wstring& err) {
    if (!IsPathInsideDir(srcRoot, srcDir) || !IsPathInsideDir(dstRoot, dstDir)) {
        err = TT("fomod.bad_path",
                 L"Gói FOMOD chứa đường dẫn không an toàn (chặn zip-slip).",
                 L"FOMOD package contains an unsafe path (zip-slip blocked).");
        return false;
    }
    if (!EnsureDir(dstDir)) {
        err = T("err.access_denied");
        return false;
    }
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(srcDir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return true;
    bool ok = true;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
            err = TT("fomod.bad_path",
                     L"Gói FOMOD chứa liên kết tệp không an toàn.",
                     L"FOMOD package contains an unsafe symlink/reparse point.");
            ok = false;
            break;
        }
        std::wstring segNorm;
        if (!IsSafeFomodRelPath(fd.cFileName, false, false, segNorm) ||
            segNorm.find(L'\\') != std::wstring::npos) {
            err = TT("fomod.bad_path",
                     L"Gói FOMOD chứa đường dẫn không an toàn (chặn zip-slip).",
                     L"FOMOD package contains an unsafe path (zip-slip blocked).");
            ok = false;
            break;
        }
        std::wstring s = JoinPath(srcDir, fd.cFileName);
        std::wstring d = JoinPath(dstDir, segNorm);
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (!CopyDirSafeRecursive(srcRoot, s, dstRoot, d, err)) {
                ok = false;
                break;
            }
        } else {
            if (!CopyFileReplace(s, d)) {
                err = TT("fomod.apply_failed",
                         L"Không thể sao chép tệp đã chọn từ gói FOMOD.",
                         L"Failed to copy selected files from the FOMOD package.");
                ok = false;
                break;
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return ok;
}

// ---------------------------------------------------------------- encoding & minimal XML parser
bool ReadXmlFileText(const std::wstring& path, std::wstring& out) {
    out.clear();
    std::string b;
    if (!ReadFileBytes(path, b)) return false;
    if (b.empty()) return true;

    const auto* u = reinterpret_cast<const unsigned char*>(b.data());
    if (b.size() >= 2 && u[0] == 0xFF && u[1] == 0xFE) {
        size_t count = (b.size() - 2) / 2;
        out.resize(count);
        for (size_t i = 0; i < count; ++i) {
            out[i] = static_cast<wchar_t>(u[2 + i * 2] | (static_cast<wchar_t>(u[2 + i * 2 + 1]) << 8));
        }
        return true;
    }
    if (b.size() >= 2 && u[0] == 0xFE && u[1] == 0xFF) {
        size_t count = (b.size() - 2) / 2;
        out.resize(count);
        for (size_t i = 0; i < count; ++i) {
            out[i] = static_cast<wchar_t>((static_cast<wchar_t>(u[2 + i * 2]) << 8) | u[2 + i * 2 + 1]);
        }
        return true;
    }
    if (b.size() >= 3 && u[0] == 0xEF && u[1] == 0xBB && u[2] == 0xBF) {
        b.erase(0, 3);
    }

    int utf8Len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, b.data(), static_cast<int>(b.size()), nullptr, 0);
    if (utf8Len > 0 || b.empty()) {
        out = Utf8ToW(b);
        return true;
    }
    int acpLen = MultiByteToWideChar(CP_ACP, 0, b.data(), static_cast<int>(b.size()), nullptr, 0);
    if (acpLen <= 0) return false;
    out.resize(acpLen);
    MultiByteToWideChar(CP_ACP, 0, b.data(), static_cast<int>(b.size()), &out[0], acpLen);
    return true;
}

void AppendCodePoint(std::wstring& out, unsigned int cp) {
    if (cp == 0 || cp > 0x10FFFFu) return;
    if (cp >= 0xD800u && cp <= 0xDFFFu) return;
    if (cp <= 0xFFFFu) {
        out.push_back(static_cast<wchar_t>(cp));
    } else {
        cp -= 0x10000u;
        out.push_back(static_cast<wchar_t>(0xD800u + (cp >> 10)));
        out.push_back(static_cast<wchar_t>(0xDC00u + (cp & 0x3FFu)));
    }
}

std::wstring DecodeXmlEntities(const std::wstring& s) {
    std::wstring out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] != L'&') {
            out.push_back(s[i]);
            continue;
        }
        size_t semi = s.find(L';', i + 1);
        if (semi == std::wstring::npos || semi - i > 16) {
            out.push_back(L'&');
            continue;
        }
        std::wstring ent = s.substr(i + 1, semi - i - 1);
        if (ent == L"amp") {
            out.push_back(L'&');
            i = semi;
        } else if (ent == L"lt") {
            out.push_back(L'<');
            i = semi;
        } else if (ent == L"gt") {
            out.push_back(L'>');
            i = semi;
        } else if (ent == L"quot") {
            out.push_back(L'"');
            i = semi;
        } else if (ent == L"apos") {
            out.push_back(L'\'');
            i = semi;
        } else if (!ent.empty() && ent[0] == L'#') {
            unsigned int cp = 0;
            bool valid = false;
            if (ent.size() >= 2 && (ent[1] == L'x' || ent[1] == L'X')) {
                valid = (ent.size() > 2);
                for (size_t k = 2; k < ent.size() && valid; ++k) {
                    wchar_t c = ent[k];
                    cp <<= 4;
                    if (c >= L'0' && c <= L'9') cp |= static_cast<unsigned int>(c - L'0');
                    else if (c >= L'a' && c <= L'f') cp |= static_cast<unsigned int>(c - L'a' + 10);
                    else if (c >= L'A' && c <= L'F') cp |= static_cast<unsigned int>(c - L'A' + 10);
                    else valid = false;
                }
            } else {
                valid = (ent.size() > 1);
                for (size_t k = 1; k < ent.size() && valid; ++k) {
                    wchar_t c = ent[k];
                    if (c >= L'0' && c <= L'9') cp = cp * 10u + static_cast<unsigned int>(c - L'0');
                    else valid = false;
                }
            }
            if (valid) {
                AppendCodePoint(out, cp);
                i = semi;
            } else {
                out.push_back(L'&');
            }
        } else {
            out.push_back(L'&');
        }
    }
    return out;
}

struct XmlNode {
    std::wstring tag;
    std::vector<std::pair<std::wstring, std::wstring>> attrs;
    std::wstring text;
    std::vector<XmlNode> children;
};

bool IsXmlSpace(wchar_t c) {
    return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n';
}

bool IsXmlNameChar(wchar_t c) {
    if (IsXmlSpace(c)) return false;
    return c != L'<' && c != L'>' && c != L'/' && c != L'=' && c != L'"' && c != L'\'';
}

std::wstring StripXmlPrefix(const std::wstring& name) {
    size_t colon = name.find(L':');
    return (colon == std::wstring::npos) ? name : name.substr(colon + 1);
}

bool ParseXmlDocument(const std::wstring& src, XmlNode& rootOut, std::wstring& err) {
    rootOut = XmlNode{};
    std::vector<XmlNode> stack;
    bool hasRoot = false;
    size_t pos = 0;
    const size_t n = src.size();

    auto skipSpace = [&]() {
        while (pos < n && IsXmlSpace(src[pos])) ++pos;
    };

    while (pos < n) {
        size_t lt = src.find(L'<', pos);
        if (lt == std::wstring::npos) {
            if (!stack.empty()) {
                stack.back().text += DecodeXmlEntities(src.substr(pos));
            }
            break;
        }
        if (lt > pos && !stack.empty()) {
            stack.back().text += DecodeXmlEntities(src.substr(pos, lt - pos));
        }
        pos = lt;

        if (src.compare(pos, 4, L"<!--") == 0) {
            size_t end = src.find(L"-->", pos + 4);
            if (end == std::wstring::npos) {
                err = TT("fomod.parse_failed", L"Không đọc được cấu hình FOMOD (XML không hợp lệ).", L"Failed to parse FOMOD configuration (invalid XML).");
                return false;
            }
            pos = end + 3;
            continue;
        }
        if (src.compare(pos, 9, L"<![CDATA[") == 0) {
            size_t end = src.find(L"]]>", pos + 9);
            if (end == std::wstring::npos) {
                err = TT("fomod.parse_failed", L"Không đọc được cấu hình FOMOD (XML không hợp lệ).", L"Failed to parse FOMOD configuration (invalid XML).");
                return false;
            }
            if (!stack.empty()) {
                stack.back().text.append(src, pos + 9, end - (pos + 9));
            }
            pos = end + 3;
            continue;
        }
        if (src.compare(pos, 2, L"<?") == 0) {
            size_t end = src.find(L"?>", pos + 2);
            if (end == std::wstring::npos) {
                err = TT("fomod.parse_failed", L"Không đọc được cấu hình FOMOD (XML không hợp lệ).", L"Failed to parse FOMOD configuration (invalid XML).");
                return false;
            }
            pos = end + 2;
            continue;
        }
        if (src.compare(pos, 2, L"<!") == 0) {
            pos += 2;
            int bracketDepth = 0;
            wchar_t quote = 0;
            while (pos < n) {
                wchar_t c = src[pos++];
                if (quote) {
                    if (c == quote) quote = 0;
                } else if (c == L'"' || c == L'\'') {
                    quote = c;
                } else if (c == L'[') {
                    ++bracketDepth;
                } else if (c == L']' && bracketDepth > 0) {
                    --bracketDepth;
                } else if (c == L'>' && bracketDepth == 0) {
                    break;
                }
            }
            continue;
        }
        if (src.compare(pos, 2, L"</") == 0) {
            pos += 2;
            skipSpace();
            size_t start = pos;
            while (pos < n && IsXmlNameChar(src[pos])) ++pos;
            std::wstring closeName = StripXmlPrefix(src.substr(start, pos - start));
            skipSpace();
            if (pos >= n || src[pos] != L'>' || stack.empty() || !IEquals(stack.back().tag, closeName)) {
                err = TT("fomod.parse_failed", L"Không đọc được cấu hình FOMOD (XML không hợp lệ).", L"Failed to parse FOMOD configuration (invalid XML).");
                return false;
            }
            ++pos;
            XmlNode finished = std::move(stack.back());
            stack.pop_back();
            if (stack.empty()) {
                rootOut = std::move(finished);
                hasRoot = true;
            } else {
                stack.back().children.push_back(std::move(finished));
            }
            continue;
        }

        // Opening tag
        ++pos;
        size_t nameStart = pos;
        while (pos < n && IsXmlNameChar(src[pos])) ++pos;
        if (pos == nameStart) {
            err = TT("fomod.parse_failed", L"Không đọc được cấu hình FOMOD (XML không hợp lệ).", L"Failed to parse FOMOD configuration (invalid XML).");
            return false;
        }
        if (stack.size() >= 128) {
            err = TT("fomod.parse_failed", L"Không đọc được cấu hình FOMOD (XML quá sâu).", L"Failed to parse FOMOD configuration (XML too deep).");
            return false;
        }

        XmlNode node;
        node.tag = StripXmlPrefix(src.substr(nameStart, pos - nameStart));
        bool selfClosing = false;

        while (pos < n) {
            skipSpace();
            if (pos >= n) {
                err = TT("fomod.parse_failed", L"Không đọc được cấu hình FOMOD (XML không hợp lệ).", L"Failed to parse FOMOD configuration (invalid XML).");
                return false;
            }
            if (src[pos] == L'>') {
                ++pos;
                break;
            }
            if (src.compare(pos, 2, L"/>") == 0) {
                selfClosing = true;
                pos += 2;
                break;
            }
            size_t attrStart = pos;
            while (pos < n && IsXmlNameChar(src[pos])) ++pos;
            std::wstring attrName = src.substr(attrStart, pos - attrStart);
            skipSpace();
            if (attrName.empty() || pos >= n || src[pos] != L'=') {
                err = TT("fomod.parse_failed", L"Không đọc được cấu hình FOMOD (XML không hợp lệ).", L"Failed to parse FOMOD configuration (invalid XML).");
                return false;
            }
            ++pos;
            skipSpace();
            if (pos >= n || (src[pos] != L'"' && src[pos] != L'\'')) {
                err = TT("fomod.parse_failed", L"Không đọc được cấu hình FOMOD (XML không hợp lệ).", L"Failed to parse FOMOD configuration (invalid XML).");
                return false;
            }
            wchar_t quote = src[pos++];
            size_t valStart = pos;
            size_t valEnd = src.find(quote, valStart);
            if (valEnd == std::wstring::npos) {
                err = TT("fomod.parse_failed", L"Không đọc được cấu hình FOMOD (XML không hợp lệ).", L"Failed to parse FOMOD configuration (invalid XML).");
                return false;
            }
            std::wstring attrVal = DecodeXmlEntities(src.substr(valStart, valEnd - valStart));
            pos = valEnd + 1;
            node.attrs.emplace_back(std::move(attrName), std::move(attrVal));
        }

        if (selfClosing) {
            if (stack.empty()) {
                rootOut = std::move(node);
                hasRoot = true;
            } else {
                stack.back().children.push_back(std::move(node));
            }
        } else {
            stack.push_back(std::move(node));
        }
    }

    if (!stack.empty() || !hasRoot) {
        err = TT("fomod.parse_failed", L"Không đọc được cấu hình FOMOD (XML không hợp lệ).", L"Failed to parse FOMOD configuration (invalid XML).");
        return false;
    }
    return true;
}

const XmlNode* FindChild(const XmlNode& parent, const wchar_t* tag) {
    for (const auto& ch : parent.children) {
        if (IEquals(ch.tag, tag)) return &ch;
    }
    return nullptr;
}

bool HasAttr(const XmlNode& node, const wchar_t* name, std::wstring& outVal) {
    for (const auto& kv : node.attrs) {
        if (IEquals(kv.first, name)) {
            outVal = kv.second;
            return true;
        }
    }
    return false;
}

std::wstring GetAttr(const XmlNode& node, const wchar_t* name) {
    std::wstring v;
    HasAttr(node, name, v);
    return v;
}

bool ParseFileList(const XmlNode& filesNode,
                   std::vector<std::pair<std::wstring, std::wstring>>& outFiles,
                   std::wstring& err) {
    for (const auto& ch : filesNode.children) {
        bool isFolder = IEquals(ch.tag, L"folder");
        bool isFile = IEquals(ch.tag, L"file");
        if (!isFolder && !isFile) continue;

        std::wstring rawSrc;
        if (!HasAttr(ch, L"source", rawSrc)) {
            err = TT("fomod.parse_failed", L"Thiếu thuộc tính source trong FOMOD XML.", L"Missing source attribute in FOMOD XML.");
            return false;
        }
        std::wstring normSrc;
        if (!IsSafeFomodRelPath(rawSrc, false, false, normSrc)) {
            err = TT("fomod.bad_path",
                     L"Gói FOMOD chứa đường dẫn không an toàn (chặn zip-slip).",
                     L"FOMOD package contains an unsafe path (zip-slip blocked).");
            return false;
        }

        std::wstring rawDst;
        bool hasDst = HasAttr(ch, L"destination", rawDst);
        std::wstring normDst;
        if (!hasDst) {
            normDst = normSrc;
        } else if (!IsSafeFomodRelPath(rawDst, true, true, normDst)) {
            err = TT("fomod.bad_path",
                     L"Gói FOMOD chứa đường dẫn đích không an toàn (chặn zip-slip).",
                     L"FOMOD package contains an unsafe destination path (zip-slip blocked).");
            return false;
        }

        if (isFolder) {
            if (normSrc.back() != L'\\') normSrc += L'\\';
            while (!normDst.empty() && normDst.back() == L'\\') normDst.pop_back();
        }
        outFiles.emplace_back(std::move(normSrc), std::move(normDst));
    }
    return true;
}

std::wstring NormalizeGroupType(const std::wstring& raw) {
    if (IEquals(raw, L"SelectExactlyOne")) return L"SelectExactlyOne";
    if (IEquals(raw, L"SelectAtMostOne")) return L"SelectAtMostOne";
    if (IEquals(raw, L"SelectAtLeastOne")) return L"SelectAtLeastOne";
    if (IEquals(raw, L"SelectAll")) return L"SelectAll";
    return L"SelectAny";
}

void ApplyTypeDescriptorName(const std::wstring& typeName, FomodPlugin& p) {
    if (IEquals(typeName, L"Required")) {
        p.required = true;
    } else if (IEquals(typeName, L"Recommended")) {
        p.recommended = true;
    } else if (IEquals(typeName, L"NotUsable")) {
        p.notUsable = true;
    }
}

template <typename T, typename NameGetter>
void ApplyOrderAttr(std::vector<T>& items, const std::wstring& order, NameGetter getter) {
    if (IEquals(order, L"Ascending")) {
        std::stable_sort(items.begin(), items.end(), [&](const T& a, const T& b) {
            return ICompareW(getter(a), getter(b)) < 0;
        });
    } else if (IEquals(order, L"Descending")) {
        std::stable_sort(items.begin(), items.end(), [&](const T& a, const T& b) {
            return ICompareW(getter(a), getter(b)) > 0;
        });
    }
}

// ---------------------------------------------------------------- GDI+ image loading without locking file
Gdiplus::Image* LoadFomodImageNoLock(const std::wstring& baseDir, const std::wstring& relPath) {
    if (relPath.empty()) return nullptr;
    std::wstring norm;
    if (!IsSafeFomodRelPath(relPath, false, false, norm)) return nullptr;
    std::wstring full = ResolveRelPath(baseDir, norm, false);
    if (full.empty() || !IsPathInsideDir(baseDir, full)) return nullptr;

    std::string bytes;
    if (!ReadFileBytes(full, bytes) || bytes.empty()) return nullptr;
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes.size());
    if (!hMem) return nullptr;
    void* ptr = GlobalLock(hMem);
    if (!ptr) {
        GlobalFree(hMem);
        return nullptr;
    }
    memcpy(ptr, bytes.data(), bytes.size());
    GlobalUnlock(hMem);

    IStream* stream = nullptr;
    if (FAILED(CreateStreamOnHGlobal(hMem, TRUE, &stream)) || !stream) {
        GlobalFree(hMem);
        return nullptr;
    }
    Gdiplus::Image* img = Gdiplus::Image::FromStream(stream);
    stream->Release();
    if (!img || img->GetLastStatus() != Gdiplus::Ok || img->GetWidth() == 0 || img->GetHeight() == 0) {
        delete img;
        return nullptr;
    }
    return img;
}

// ---------------------------------------------------------------- FOMOD Wizard UI
constexpr int ID_FOMOD_BACK   = 101;
constexpr int ID_FOMOD_NEXT   = 102;
constexpr int ID_FOMOD_CANCEL = 103;
constexpr int ID_FOMOD_DESC   = 104;
constexpr int ID_FOMOD_OPT_BASE = 1000;
constexpr wchar_t kWizardClass[] = L"YomiFomodWizard";
constexpr wchar_t kPanelClass[]  = L"YomiFomodOptionsPanel";
constexpr wchar_t kOptProp[]     = L"YomiFomodOpt";

struct WizardOptData {
    int groupIdx = 0;
    int pluginIdx = -1;   // -1 = synthetic "(None)" radio in SelectAtMostOne
    bool isRadio = false;
    bool checked = false;
    bool locked = false;
    bool notUsable = false;
    bool required = false;
    bool recommended = false;
    bool hover = false;
    bool tracking = false;
    std::wstring title;
    std::wstring description;
    std::wstring image;
    HWND wizardHwnd = nullptr;
};

struct WizardCtx {
    const FomodConfig* cfg = nullptr;
    std::wstring extractedDir;
    std::vector<std::vector<std::vector<int>>>* outSelection = nullptr;
    // picked[step][group][plugin] = selected
    std::vector<std::vector<std::vector<bool>>> picked;

    int curStep = 0;
    bool ok = false;
    bool done = false;

    HWND hwnd = nullptr;
    HWND panel = nullptr;
    HWND lblTitle = nullptr;
    HWND lblMeta = nullptr;
    HWND lblStep = nullptr;
    HWND lblWarn = nullptr;
    HWND lblDescHdr = nullptr;
    HWND editDesc = nullptr;
    HWND btnBack = nullptr;
    HWND btnNext = nullptr;
    HWND btnCancel = nullptr;

    VStack stack;
    std::vector<HWND> stepControls;
    std::vector<HWND> optButtons;

    RECT previewRect{};
    Gdiplus::Image* previewImg = nullptr;
    std::wstring previewRelPath;
};

void FreeWizardPreview(WizardCtx* ctx) {
    if (ctx && ctx->previewImg) {
        delete ctx->previewImg;
        ctx->previewImg = nullptr;
    }
    if (ctx) ctx->previewRelPath.clear();
}

void ShowPluginInfo(WizardCtx* ctx, const std::wstring& desc, const std::wstring& imgRel) {
    if (!ctx) return;
    std::wstring d = TrimW(desc).empty()
        ? std::wstring(TT("fomod.no_description", L"(Không có mô tả)", L"(No description)"))
        : NormalizeNewlines(desc);
    SetWindowTextW(ctx->editDesc, d.c_str());

    std::wstring targetImg = !imgRel.empty() ? imgRel : ctx->cfg->image;
    if (targetImg != ctx->previewRelPath) {
        FreeWizardPreview(ctx);
        ctx->previewRelPath = targetImg;
        if (!targetImg.empty()) {
            ctx->previewImg = LoadFomodImageNoLock(ctx->extractedDir, targetImg);
        }
        InvalidateRect(ctx->hwnd, &ctx->previewRect, FALSE);
    }
}

bool ValidateCurrentStep(const WizardCtx* ctx) {
    if (!ctx || !ctx->cfg || ctx->curStep < 0 || ctx->curStep >= static_cast<int>(ctx->cfg->steps.size())) {
        return true;
    }
    const auto& step = ctx->cfg->steps[ctx->curStep];
    for (size_t g = 0; g < step.groups.size(); ++g) {
        const auto& grp = step.groups[g];
        bool anyUsable = false;
        int chosen = 0;
        for (size_t p = 0; p < grp.plugins.size(); ++p) {
            if (!grp.plugins[p].notUsable) anyUsable = true;
            if (ctx->picked[ctx->curStep][g][p]) ++chosen;
        }
        if (!anyUsable) continue;
        if (grp.type == L"SelectExactlyOne" && chosen != 1) return false;
        if (grp.type == L"SelectAtLeastOne" && chosen < 1) return false;
    }
    return true;
}

void UpdateStepButtonsAndWarn(WizardCtx* ctx) {
    if (!ctx || !ctx->cfg) return;
    bool valid = ValidateCurrentStep(ctx);
    int totalSteps = static_cast<int>(ctx->cfg->steps.size());
    bool isLast = (ctx->curStep + 1 >= totalSteps);

    SetRowEnabled(ctx->btnBack, ctx->curStep > 0);
    SetRowEnabled(ctx->btnNext, valid);
    SetRowTitle(ctx->btnNext, isLast
        ? TT("fomod.btn_install", L"Cài đặt", L"Install")
        : TT("fomod.btn_next", L"Tiếp theo", L"Next"));
    SetWindowTextW(ctx->lblWarn, valid ? L""
        : TT("fomod.need_selection",
             L"Vui lòng chọn ít nhất 1 mục trong nhóm bắt buộc.",
             L"Please select at least one option in required groups."));
}

static LRESULT CALLBACK FomodOptSubclass(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    auto* d = reinterpret_cast<WizardOptData*>(GetPropW(h, kOptProp));
    switch (msg) {
        case WM_MOUSEMOVE:
            if (d) {
                if (!d->tracking) {
                    TRACKMOUSEEVENT tme{ sizeof(tme), TME_LEAVE, h, 0 };
                    TrackMouseEvent(&tme);
                    d->tracking = true;
                    d->hover = true;
                    InvalidateRect(h, nullptr, FALSE);
                }
                auto* ctx = reinterpret_cast<WizardCtx*>(GetWindowLongPtrW(d->wizardHwnd, GWLP_USERDATA));
                if (ctx && d->pluginIdx >= 0) {
                    ShowPluginInfo(ctx, d->description, d->image);
                }
            }
            break;
        case WM_MOUSELEAVE:
            if (d) {
                d->tracking = false;
                d->hover = false;
                InvalidateRect(h, nullptr, FALSE);
            }
            break;
        case WM_SETFOCUS:
            if (d) {
                auto* ctx = reinterpret_cast<WizardCtx*>(GetWindowLongPtrW(d->wizardHwnd, GWLP_USERDATA));
                if (ctx && d->pluginIdx >= 0) {
                    ShowPluginInfo(ctx, d->description, d->image);
                }
            }
            break;
        case WM_ERASEBKGND:
            return 1;
        case WM_NCDESTROY:
            RemoveWindowSubclass(h, FomodOptSubclass, 1);
            delete d;
            RemovePropW(h, kOptProp);
            break;
    }
    return DefSubclassProc(h, msg, wp, lp);
}

void DrawFomodOption(LPDRAWITEMSTRUCT dis, WizardOptData* d) {
    RECT rc = dis->rcItem;
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    HDC mem = CreateCompatibleDC(dis->hDC);
    HBITMAP bmp = CreateCompatibleBitmap(dis->hDC, w, h);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);

    RECT local{ 0, 0, w, h };
    FillRect(mem, &local, Th().bgBrush);

    bool enabled = !(dis->itemState & ODS_DISABLED) && !d->notUsable;
    bool focused = (dis->itemState & ODS_FOCUS) != 0 && !(dis->itemState & ODS_NOFOCUSRECT);
    COLORREF cardFill = d->hover && enabled ? Th().panelHover : Th().panel;
    COLORREF borderCol = focused ? Th().accent : (d->checked ? Blend(Th().border, Th().accent, 0.55) : Th().border);
    COLORREF textCol = enabled ? Th().text : Blend(Th().text, Th().panel, 0.55);

    {
        Gdiplus::Graphics g(mem);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        float r = static_cast<float>(S(7));
        Gdiplus::GraphicsPath path;
        float x = 0.5f, y = 0.5f, fw = static_cast<float>(w) - 1.5f, fh = static_cast<float>(h) - 1.5f;
        float dia = (std::min)(r * 2.0f, (std::min)(fw, fh));
        path.AddArc(x, y, dia, dia, 180, 90);
        path.AddArc(x + fw - dia, y, dia, dia, 270, 90);
        path.AddArc(x + fw - dia, y + fh - dia, dia, dia, 0, 90);
        path.AddArc(x, y + fh - dia, dia, dia, 90, 90);
        path.CloseFigure();

        Gdiplus::Color fillG(255, GetRValue(cardFill), GetGValue(cardFill), GetBValue(cardFill));
        Gdiplus::Color borderG(255, GetRValue(borderCol), GetGValue(borderCol), GetBValue(borderCol));
        Gdiplus::SolidBrush br(fillG);
        Gdiplus::Pen pen(borderG, focused ? 1.5f : 1.0f);
        g.FillPath(&br, &path);
        g.DrawPath(&pen, &path);

        // Indicator (radio circle or checkbox square)
        float sz = static_cast<float>(S(16));
        float ix = static_cast<float>(S(12));
        float iy = (static_cast<float>(h) - sz) / 2.0f;
        COLORREF indCol = d->checked ? (enabled ? Th().accent : Blend(Th().accent, Th().panel, 0.5)) : Th().border;
        Gdiplus::Color indG(255, GetRValue(indCol), GetGValue(indCol), GetBValue(indCol));
        Gdiplus::Pen indPen(indG, 1.5f);
        Gdiplus::SolidBrush indBr(indG);

        if (d->isRadio) {
            g.DrawEllipse(&indPen, ix, iy, sz, sz);
            if (d->checked) {
                float pad = static_cast<float>(S(4));
                g.FillEllipse(&indBr, ix + pad, iy + pad, sz - pad * 2.0f, sz - pad * 2.0f);
            }
        } else {
            float cr = static_cast<float>(S(4));
            Gdiplus::GraphicsPath cb;
            float cd = (std::min)(cr * 2.0f, sz);
            cb.AddArc(ix, iy, cd, cd, 180, 90);
            cb.AddArc(ix + sz - cd, iy, cd, cd, 270, 90);
            cb.AddArc(ix + sz - cd, iy + sz - cd, cd, cd, 0, 90);
            cb.AddArc(ix, iy + sz - cd, cd, cd, 90, 90);
            cb.CloseFigure();
            if (d->checked) {
                g.FillPath(&indBr, &cb);
                Gdiplus::Pen tick(Gdiplus::Color(255, 255, 255, 255), 2.0f);
                g.DrawLine(&tick, ix + sz * 0.24f, iy + sz * 0.52f, ix + sz * 0.43f, iy + sz * 0.72f);
                g.DrawLine(&tick, ix + sz * 0.43f, iy + sz * 0.72f, ix + sz * 0.78f, iy + sz * 0.30f);
            } else {
                g.DrawPath(&indPen, &cb);
            }
        }
    }

    // Badge on right if required / recommended / notUsable
    std::wstring badge;
    COLORREF badgeCol = Th().subtext;
    if (d->notUsable) {
        badge = TT("fomod.badge_not_usable", L"Không khả dụng", L"Not usable");
        badgeCol = Th().danger;
    } else if (d->required) {
        badge = TT("fomod.badge_required", L"Bắt buộc", L"Required");
        badgeCol = Th().accent;
    } else if (d->recommended) {
        badge = TT("fomod.badge_recommended", L"Khuyên dùng", L"Recommended");
        badgeCol = Th().success;
    }

    SetBkMode(mem, TRANSPARENT);
    int rightPad = w - S(12);
    if (!badge.empty()) {
        SelectObject(mem, Th().fontSmall);
        SetTextColor(mem, badgeCol);
        SIZE bsz{};
        GetTextExtentPoint32W(mem, badge.c_str(), static_cast<int>(badge.size()), &bsz);
        int bw = (std::min)(static_cast<int>(bsz.cx), w / 3);
        RECT brc{ rightPad - bw, 0, rightPad, h };
        DrawTextW(mem, badge.c_str(), -1, &brc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        rightPad -= bw + S(10);
    }

    SelectObject(mem, d->checked ? Th().fontBold : Th().font);
    SetTextColor(mem, textCol);
    RECT trc{ S(38), 0, rightPad, h };
    DrawTextW(mem, d->title.c_str(), -1, &trc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

    BitBlt(dis->hDC, rc.left, rc.top, w, h, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

std::wstring GroupTypeHint(const std::wstring& type) {
    if (type == L"SelectExactlyOne") return TT("fomod.group_exactly_one", L"Chọn 1", L"Select one");
    if (type == L"SelectAtMostOne")  return TT("fomod.group_at_most_one", L"Chọn tối đa 1", L"Select at most one");
    if (type == L"SelectAtLeastOne") return TT("fomod.group_at_least_one", L"Chọn ít nhất 1", L"Select at least one");
    if (type == L"SelectAll")        return TT("fomod.group_all", L"Tất cả", L"All");
    return TT("fomod.group_any", L"Tùy chọn", L"Optional");
}

void BuildCurrentStepControls(WizardCtx* ctx) {
    if (!ctx || !ctx->cfg || !ctx->panel) return;

    for (HWND h : ctx->stepControls) {
        DestroyWindow(h);
    }
    ctx->stepControls.clear();
    ctx->optButtons.clear();
    ctx->stack.Clear();

    int totalSteps = static_cast<int>(ctx->cfg->steps.size());
    if (ctx->curStep < 0 || ctx->curStep >= totalSteps) return;
    const auto& step = ctx->cfg->steps[ctx->curStep];

    wchar_t stepBuf[512]{};
    swprintf(stepBuf, 512,
             TT("fomod.step_fmt", L"Bước %d / %d: %ls", L"Step %d of %d: %ls"),
             ctx->curStep + 1, totalSteps, step.name.c_str());
    SetWindowTextW(ctx->lblStep, stepBuf);

    int nextId = ID_FOMOD_OPT_BASE;
    const FomodPlugin* firstPreviewPlugin = nullptr;
    const FomodPlugin* firstUsablePlugin = nullptr;

    for (size_t g = 0; g < step.groups.size(); ++g) {
        const auto& grp = step.groups[g];
        std::wstring grpCaption = grp.name + L"  (" + GroupTypeHint(grp.type) + L")";
        HWND lblGrp = CreateLabel(ctx->panel, 0, grpCaption, Th().fontBold);
        ctx->stepControls.push_back(lblGrp);
        ctx->stack.Add(lblGrp, S(24), S(4));

        bool isRadio = (grp.type == L"SelectExactlyOne" || grp.type == L"SelectAtMostOne");
        bool isAllGroup = (grp.type == L"SelectAll");
        bool hasReqInGroup = false;
        for (const auto& p : grp.plugins) {
            if (p.required && !p.notUsable) {
                hasReqInGroup = true;
                break;
            }
        }

        bool anyPluginPicked = false;
        for (size_t p = 0; p < grp.plugins.size(); ++p) {
            const auto& plug = grp.plugins[p];
            bool checked = ctx->picked[ctx->curStep][g][p];
            if (checked) anyPluginPicked = true;
            if (!firstUsablePlugin && !plug.notUsable) firstUsablePlugin = &plug;
            if (!firstPreviewPlugin && checked) firstPreviewPlugin = &plug;

            bool locked = plug.notUsable || plug.required || isAllGroup || (isRadio && hasReqInGroup);
            HWND btn = CreateWindowExW(
                0, L"BUTTON", plug.name.c_str(),
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW | (locked ? WS_DISABLED : 0),
                0, 0, 100, S(34), ctx->panel,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(nextId++)),
                GetModuleHandleW(nullptr), nullptr);
            SetFont(btn, Th().font);

            auto* d = new WizardOptData();
            d->groupIdx = static_cast<int>(g);
            d->pluginIdx = static_cast<int>(p);
            d->isRadio = isRadio;
            d->checked = checked;
            d->locked = locked;
            d->notUsable = plug.notUsable;
            d->required = plug.required;
            d->recommended = plug.recommended;
            d->title = plug.name;
            d->description = plug.description;
            d->image = plug.image;
            d->wizardHwnd = ctx->hwnd;
            SetPropW(btn, kOptProp, d);
            SetWindowSubclass(btn, FomodOptSubclass, 1, 0);

            ctx->stepControls.push_back(btn);
            ctx->optButtons.push_back(btn);
            ctx->stack.Add(btn, S(34), S(4));
        }

        if (grp.type == L"SelectAtMostOne" && !hasReqInGroup) {
            HWND btnNone = CreateWindowExW(
                0, L"BUTTON", TT("fomod.none_option", L"(Không chọn)", L"(None)"),
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                0, 0, 100, S(34), ctx->panel,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(nextId++)),
                GetModuleHandleW(nullptr), nullptr);
            SetFont(btnNone, Th().font);

            auto* d = new WizardOptData();
            d->groupIdx = static_cast<int>(g);
            d->pluginIdx = -1;
            d->isRadio = true;
            d->checked = !anyPluginPicked;
            d->title = TT("fomod.none_option", L"(Không chọn)", L"(None)");
            d->wizardHwnd = ctx->hwnd;
            SetPropW(btnNone, kOptProp, d);
            SetWindowSubclass(btnNone, FomodOptSubclass, 1, 0);

            ctx->stepControls.push_back(btnNone);
            ctx->optButtons.push_back(btnNone);
            ctx->stack.Add(btnNone, S(34), S(4));
        }

        if (!ctx->stack.items.empty()) {
            ctx->stack.items.back().gapAfter = S(12);
        }
    }

    RECT prc{};
    GetClientRect(ctx->panel, &prc);
    ctx->stack.Layout(ctx->panel, S(4), S(4), (std::max)(S(120), static_cast<int>(prc.right) - S(12)), prc.bottom - S(8));

    const FomodPlugin* initial = firstPreviewPlugin ? firstPreviewPlugin : firstUsablePlugin;
    if (initial) {
        ShowPluginInfo(ctx, initial->description, initial->image);
    } else {
        ShowPluginInfo(ctx, L"", ctx->cfg->image);
    }
    UpdateStepButtonsAndWarn(ctx);
}

void HandleOptionClick(WizardCtx* ctx, HWND btn) {
    auto* d = reinterpret_cast<WizardOptData*>(GetPropW(btn, kOptProp));
    if (!ctx || !d || d->locked || d->notUsable) return;
    const auto& step = ctx->cfg->steps[ctx->curStep];
    if (d->groupIdx < 0 || d->groupIdx >= static_cast<int>(step.groups.size())) return;
    const auto& grp = step.groups[d->groupIdx];

    if (d->isRadio) {
        for (size_t p = 0; p < grp.plugins.size(); ++p) {
            ctx->picked[ctx->curStep][d->groupIdx][p] = (static_cast<int>(p) == d->pluginIdx);
        }
    } else if (d->pluginIdx >= 0 && d->pluginIdx < static_cast<int>(grp.plugins.size())) {
        ctx->picked[ctx->curStep][d->groupIdx][d->pluginIdx] = !ctx->picked[ctx->curStep][d->groupIdx][d->pluginIdx];
    }

    for (HWND ob : ctx->optButtons) {
        auto* od = reinterpret_cast<WizardOptData*>(GetPropW(ob, kOptProp));
        if (!od || od->groupIdx != d->groupIdx) continue;
        if (od->pluginIdx >= 0) {
            od->checked = ctx->picked[ctx->curStep][d->groupIdx][od->pluginIdx];
        } else {
            bool any = false;
            for (bool b : ctx->picked[ctx->curStep][d->groupIdx]) {
                if (b) { any = true; break; }
            }
            od->checked = !any;
        }
        InvalidateRect(ob, nullptr, FALSE);
    }

    if (d->pluginIdx >= 0) {
        ShowPluginInfo(ctx, d->description, d->image);
    } else {
        ShowPluginInfo(ctx, L"", ctx->cfg->image);
    }
    UpdateStepButtonsAndWarn(ctx);
}

void LayoutWizard(WizardCtx* ctx) {
    if (!ctx || !ctx->hwnd) return;
    RECT rc{};
    GetClientRect(ctx->hwnd, &rc);
    int W = rc.right;
    int H = rc.bottom;
    int pad = S(16);
    int top = S(14);

    int hdrW = (std::max)(S(200), W - pad * 2);
    MoveWindow(ctx->lblTitle, pad, top, hdrW, S(24), FALSE);
    top += S(24);
    if (GetWindowTextLengthW(ctx->lblMeta) > 0) {
        MoveWindow(ctx->lblMeta, pad, top, hdrW, S(18), FALSE);
        ShowWindow(ctx->lblMeta, SW_SHOW);
        top += S(20);
    } else {
        ShowWindow(ctx->lblMeta, SW_HIDE);
    }
    MoveWindow(ctx->lblStep, pad, top, hdrW, S(20), FALSE);
    top += S(28);

    int footerH = S(52);
    int warnH = S(20);
    int bodyH = (std::max)(S(160), H - top - footerH - warnH - S(10));
    int leftW = (std::max)(S(240), (W - pad * 3) * 53 / 100);
    int rightX = pad * 2 + leftW;
    int rightW = (std::max)(S(200), W - rightX - pad);

    MoveWindow(ctx->panel, pad, top, leftW, bodyH, TRUE);
    ctx->stack.Layout(ctx->panel, S(4), S(4), (std::max)(S(120), leftW - S(12)), bodyH - S(8));

    int previewH = (std::max)(S(120), bodyH * 48 / 100);
    ctx->previewRect = { rightX, top, rightX + rightW, top + previewH };

    int descLblY = top + previewH + S(10);
    MoveWindow(ctx->lblDescHdr, rightX, descLblY, rightW, S(18), FALSE);
    int descY = descLblY + S(22);
    int descH = (std::max)(S(60), top + bodyH - descY);
    MoveWindow(ctx->editDesc, rightX, descY, rightW, descH, TRUE);

    int warnY = top + bodyH + S(6);
    MoveWindow(ctx->lblWarn, pad, warnY, hdrW, warnH, FALSE);

    int btnY = H - S(42);
    int btnW = S(108);
    int btnH = S(32);
    int gap = S(8);
    MoveWindow(ctx->btnCancel, W - pad - btnW, btnY, btnW, btnH, FALSE);
    MoveWindow(ctx->btnNext,   W - pad - btnW * 2 - gap, btnY, btnW, btnH, FALSE);
    MoveWindow(ctx->btnBack,   W - pad - btnW * 3 - gap * 2, btnY, btnW, btnH, FALSE);

    InvalidateRect(ctx->hwnd, nullptr, TRUE);
}

static LRESULT CALLBACK FomodPanelProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto* ctx = reinterpret_cast<WizardCtx*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_VSCROLL:
        case WM_MOUSEWHEEL:
            if (ctx && ctx->stack.HandleScroll(hwnd, msg, wp, lp)) return 0;
            break;
        case WM_COMMAND:
            if (ctx && HIWORD(wp) == BN_CLICKED && lp) {
                HandleOptionClick(ctx, reinterpret_cast<HWND>(lp));
                return 0;
            }
            break;
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lp);
            if (dis && dis->CtlType == ODT_BUTTON) {
                auto* od = reinterpret_cast<WizardOptData*>(GetPropW(dis->hwndItem, kOptProp));
                if (od) {
                    DrawFomodOption(dis, od);
                    return TRUE;
                }
            }
            break;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
            return HandleCtlColor(msg, wp, lp);
        case WM_ERASEBKGND: {
            RECT rc{};
            GetClientRect(hwnd, &rc);
            FillRect(reinterpret_cast<HDC>(wp), &rc, Th().bgBrush);
            return 1;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK FomodWizardProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto* ctx = reinterpret_cast<WizardCtx*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            ctx = reinterpret_cast<WizardCtx*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));
            ctx->hwnd = hwnd;

            BOOL dark = Th().dark ? TRUE : FALSE;
            if (FAILED(DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark)))) {
                DwmSetWindowAttribute(hwnd, 19, &dark, sizeof(dark));
            }

            std::wstring modTitle = ctx->cfg->moduleName.empty()
                ? std::wstring(TT("fomod.title", L"Trình cài đặt tùy chọn (FOMOD)", L"FOMOD Option Installer"))
                : ctx->cfg->moduleName;
            ctx->lblTitle = CreateLabel(hwnd, 0, modTitle, Th().fontBold);

            std::wstring meta;
            if (!ctx->cfg->author.empty() && !ctx->cfg->version.empty()) {
                wchar_t buf[256]{};
                swprintf(buf, 256,
                         TT("fomod.author_ver", L"Tác giả: %ls · Phiên bản: %ls", L"Author: %ls · Version: %ls"),
                         ctx->cfg->author.c_str(), ctx->cfg->version.c_str());
                meta = buf;
            } else if (!ctx->cfg->author.empty()) {
                meta = ctx->cfg->author;
            } else if (!ctx->cfg->version.empty()) {
                meta = ctx->cfg->version;
            }
            ctx->lblMeta = CreateLabel(hwnd, 0, meta, Th().fontSmall);
            ctx->lblStep = CreateLabel(hwnd, 0, L"", Th().fontBold);

            ctx->panel = CreateWindowExW(
                0, kPanelClass, L"",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_CLIPCHILDREN,
                0, 0, 100, 100, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
            SetWindowLongPtrW(ctx->panel, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(ctx));

            ctx->lblDescHdr = CreateLabel(hwnd, 0, TT("search.description", L"Mô tả", L"Description"), Th().fontBold);
            ctx->editDesc = CreateEdit(hwnd, ID_FOMOD_DESC, L"", true, true);
            MakeRoundedInput(ctx->editDesc);

            ctx->lblWarn = CreateLabel(hwnd, 0, L"", Th().fontSmall);

            ctx->btnBack   = CreateRow(hwnd, ID_FOMOD_BACK,   RowKind::Button, TT("fomod.btn_back",   L"Quay lại",  L"Back"));
            ctx->btnNext   = CreateRow(hwnd, ID_FOMOD_NEXT,   RowKind::Button, TT("fomod.btn_next",   L"Tiếp theo", L"Next"), L"", true);
            ctx->btnCancel = CreateRow(hwnd, ID_FOMOD_CANCEL, RowKind::Button, TT("fomod.btn_cancel", L"Huỷ",       L"Cancel"));

            BuildCurrentStepControls(ctx);
            LayoutWizard(ctx);
            return 0;
        }
        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lp);
            mmi->ptMinTrackSize.x = S(660);
            mmi->ptMinTrackSize.y = S(460);
            return 0;
        }
        case WM_SIZE:
            LayoutWizard(ctx);
            return 0;
        case WM_MOUSEWHEEL:
            if (ctx && ctx->panel) {
                POINT pt{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
                RECT prc{};
                GetWindowRect(ctx->panel, &prc);
                if (PtInRect(&prc, pt)) {
                    SendMessageW(ctx->panel, WM_MOUSEWHEEL, wp, lp);
                    return 0;
                }
            }
            break;
        case WM_COMMAND:
            if (!ctx) break;
            if (LOWORD(wp) == ID_FOMOD_BACK) {
                if (ctx->curStep > 0) {
                    --ctx->curStep;
                    BuildCurrentStepControls(ctx);
                }
                return 0;
            }
            if (LOWORD(wp) == ID_FOMOD_NEXT) {
                if (!ValidateCurrentStep(ctx)) return 0;
                int totalSteps = static_cast<int>(ctx->cfg->steps.size());
                if (ctx->curStep + 1 < totalSteps) {
                    ++ctx->curStep;
                    BuildCurrentStepControls(ctx);
                } else {
                    ctx->ok = true;
                    ctx->done = true;
                }
                return 0;
            }
            if (LOWORD(wp) == ID_FOMOD_CANCEL) {
                ctx->ok = false;
                ctx->done = true;
                return 0;
            }
            break;
        case WM_CLOSE:
            if (ctx) {
                ctx->ok = false;
                ctx->done = true;
            }
            return 0;
        case WM_YOMI_THEME:
            if (ctx) {
                BOOL dark = Th().dark ? TRUE : FALSE;
                if (FAILED(DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark)))) {
                    DwmSetWindowAttribute(hwnd, 19, &dark, sizeof(dark));
                }
                BuildCurrentStepControls(ctx);
                LayoutWizard(ctx);
                InvalidateRect(hwnd, nullptr, TRUE);
            }
            return 0;
        case WM_DRAWITEM:
            if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lp))) return TRUE;
            break;
        case WM_CTLCOLORSTATIC:
            if (ctx && reinterpret_cast<HWND>(lp) == ctx->lblWarn) {
                HDC dc = reinterpret_cast<HDC>(wp);
                SetTextColor(dc, Th().danger);
                SetBkColor(dc, Th().bg);
                SetBkMode(dc, TRANSPARENT);
                return reinterpret_cast<LRESULT>(Th().bgBrush);
            }
            return HandleCtlColor(msg, wp, lp);
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLORBTN:
            return HandleCtlColor(msg, wp, lp);
        case WM_ERASEBKGND: {
            RECT rc{};
            GetClientRect(hwnd, &rc);
            FillRect(reinterpret_cast<HDC>(wp), &rc, Th().bgBrush);
            return 1;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            if (ctx) {
                RECT rc = ctx->previewRect;
                int pw = rc.right - rc.left;
                int ph = rc.bottom - rc.top;
                if (pw > 4 && ph > 4) {
                    HDC mem = CreateCompatibleDC(hdc);
                    HBITMAP bmp = CreateCompatibleBitmap(hdc, pw, ph);
                    HGDIOBJ oldBmp = SelectObject(mem, bmp);

                    Gdiplus::Graphics gfx(mem);
                    gfx.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                    gfx.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);

                    Gdiplus::Color panelC(255, GetRValue(Th().panel), GetGValue(Th().panel), GetBValue(Th().panel));
                    Gdiplus::Color borderC(255, GetRValue(Th().border), GetGValue(Th().border), GetBValue(Th().border));
                    Gdiplus::SolidBrush pbr(panelC);
                    Gdiplus::Pen bpen(borderC, 1.0f);
                    gfx.FillRectangle(&pbr, 0, 0, pw, ph);
                    gfx.DrawRectangle(&bpen, 0, 0, pw - 1, ph - 1);

                    if (ctx->previewImg) {
                        UINT iw = ctx->previewImg->GetWidth();
                        UINT ih = ctx->previewImg->GetHeight();
                        if (iw > 0 && ih > 0) {
                            int pad = S(6);
                            double sx = static_cast<double>((std::max)(1, pw - pad * 2)) / static_cast<double>(iw);
                            double sy = static_cast<double>((std::max)(1, ph - pad * 2)) / static_cast<double>(ih);
                            double sc = (std::min)(sx, sy);
                            int dw = (std::max)(1, static_cast<int>(iw * sc));
                            int dh = (std::max)(1, static_cast<int>(ih * sc));
                            int dx = (pw - dw) / 2;
                            int dy = (ph - dh) / 2;
                            gfx.DrawImage(ctx->previewImg, dx, dy, dw, dh);
                        }
                    } else {
                        SetBkMode(mem, TRANSPARENT);
                        SetTextColor(mem, Th().subtext);
                        HFONT oldF = reinterpret_cast<HFONT>(SelectObject(mem, Th().fontSmall));
                        RECT tr{ S(8), S(8), pw - S(8), ph - S(8) };
                        DrawTextW(mem, TT("fomod.no_preview", L"Không có ảnh xem trước", L"No preview image"),
                                  -1, &tr, DT_CENTER | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
                        SelectObject(mem, oldF);
                    }

                    BitBlt(hdc, rc.left, rc.top, pw, ph, mem, 0, 0, SRCCOPY);
                    SelectObject(mem, oldBmp);
                    DeleteObject(bmp);
                    DeleteDC(mem);
                }
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            FreeWizardPreview(ctx);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void InitDefaultPicked(const FomodConfig& cfg, std::vector<std::vector<std::vector<bool>>>& picked) {
    picked.resize(cfg.steps.size());
    for (size_t s = 0; s < cfg.steps.size(); ++s) {
        const auto& step = cfg.steps[s];
        picked[s].resize(step.groups.size());
        for (size_t g = 0; g < step.groups.size(); ++g) {
            const auto& grp = step.groups[g];
            picked[s][g].assign(grp.plugins.size(), false);
            if (grp.plugins.empty()) continue;

            if (grp.type == L"SelectAll") {
                for (size_t p = 0; p < grp.plugins.size(); ++p) {
                    if (!grp.plugins[p].notUsable) picked[s][g][p] = true;
                }
            } else if (grp.type == L"SelectExactlyOne" || grp.type == L"SelectAtMostOne") {
                int chosen = -1;
                for (size_t p = 0; p < grp.plugins.size(); ++p) {
                    if (grp.plugins[p].required && !grp.plugins[p].notUsable) {
                        chosen = static_cast<int>(p);
                        break;
                    }
                }
                if (chosen < 0) {
                    for (size_t p = 0; p < grp.plugins.size(); ++p) {
                        if (grp.plugins[p].recommended && !grp.plugins[p].notUsable) {
                            chosen = static_cast<int>(p);
                            break;
                        }
                    }
                }
                if (chosen < 0 && grp.type == L"SelectExactlyOne") {
                    for (size_t p = 0; p < grp.plugins.size(); ++p) {
                        if (!grp.plugins[p].notUsable) {
                            chosen = static_cast<int>(p);
                            break;
                        }
                    }
                }
                if (chosen >= 0) picked[s][g][chosen] = true;
            } else {
                // SelectAtLeastOne or SelectAny
                bool any = false;
                for (size_t p = 0; p < grp.plugins.size(); ++p) {
                    if ((grp.plugins[p].required || grp.plugins[p].recommended) && !grp.plugins[p].notUsable) {
                        picked[s][g][p] = true;
                        any = true;
                    }
                }
                if (!any && grp.type == L"SelectAtLeastOne") {
                    for (size_t p = 0; p < grp.plugins.size(); ++p) {
                        if (!grp.plugins[p].notUsable) {
                            picked[s][g][p] = true;
                            break;
                        }
                    }
                }
            }
        }
    }
}

void EnsureWizardClassesRegistered() {
    static bool registered = false;
    if (registered) return;
    HINSTANCE hi = GetModuleHandleW(nullptr);
    HCURSOR arrow = LoadCursorW(nullptr, IDC_ARROW);
    HICON icon = LoadIconW(hi, MAKEINTRESOURCEW(1));
    if (!icon) icon = LoadIconW(nullptr, IDI_APPLICATION);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.hInstance = hi;
    wc.hCursor = arrow;

    wc.lpfnWndProc = FomodPanelProc;
    wc.lpszClassName = kPanelClass;
    RegisterClassExW(&wc);

    wc.lpfnWndProc = FomodWizardProc;
    wc.lpszClassName = kWizardClass;
    wc.hIcon = icon;
    wc.hIconSm = icon;
    RegisterClassExW(&wc);

    registered = true;
}

} // namespace

// ---------------------------------------------------------------- Public FOMOD API (core.h)
bool HasFomod(const std::wstring& extractedDir) {
    if (extractedDir.empty() || !IsDir(extractedDir)) return false;
    std::wstring fomodDir = FindChildCaseInsensitive(extractedDir, L"fomod", true);
    if (fomodDir.empty()) return false;
    std::wstring cfgPath = FindChildCaseInsensitive(fomodDir, L"ModuleConfig.xml", false);
    return !cfgPath.empty();
}

bool ParseFomod(const std::wstring& extractedDir, FomodConfig& out, std::wstring& err) {
    out = FomodConfig{};
    err.clear();

    if (extractedDir.empty() || !IsDir(extractedDir)) {
        err = TT("fomod.not_found",
                 L"Không tìm thấy tệp cấu hình FOMOD (fomod\\ModuleConfig.xml).",
                 L"FOMOD configuration (fomod\\ModuleConfig.xml) was not found.");
        return false;
    }

    std::wstring fomodDir = FindChildCaseInsensitive(extractedDir, L"fomod", true);
    std::wstring cfgPath = fomodDir.empty() ? L"" : FindChildCaseInsensitive(fomodDir, L"ModuleConfig.xml", false);
    if (cfgPath.empty()) {
        err = TT("fomod.not_found",
                 L"Không tìm thấy tệp cấu hình FOMOD (fomod\\ModuleConfig.xml).",
                 L"FOMOD configuration (fomod\\ModuleConfig.xml) was not found.");
        return false;
    }

    // Optional info.xml
    std::wstring infoName;
    std::wstring infoPath = FindChildCaseInsensitive(fomodDir, L"info.xml", false);
    if (!infoPath.empty()) {
        std::wstring infoXml;
        XmlNode infoRoot;
        std::wstring infoErr;
        if (ReadXmlFileText(infoPath, infoXml) && ParseXmlDocument(infoXml, infoRoot, infoErr)) {
            if (const XmlNode* n = FindChild(infoRoot, L"Name")) infoName = TrimW(n->text);
            if (const XmlNode* a = FindChild(infoRoot, L"Author")) out.author = TrimW(a->text);
            if (const XmlNode* v = FindChild(infoRoot, L"Version")) {
                out.version = TrimW(v->text);
                if (out.version.empty()) out.version = TrimW(GetAttr(*v, L"MachineVersion"));
            }
        }
    }

    std::wstring xmlText;
    if (!ReadXmlFileText(cfgPath, xmlText)) {
        err = TT("fomod.parse_failed",
                 L"Không đọc được cấu hình FOMOD (XML không hợp lệ).",
                 L"Failed to parse FOMOD configuration (invalid XML).");
        return false;
    }

    XmlNode root;
    if (!ParseXmlDocument(xmlText, root, err)) {
        return false;
    }

    if (const XmlNode* modNameNode = FindChild(root, L"moduleName")) {
        out.moduleName = TrimW(modNameNode->text);
    }
    if (out.moduleName.empty()) out.moduleName = infoName;

    if (const XmlNode* modImgNode = FindChild(root, L"moduleImage")) {
        std::wstring rawImg = GetAttr(*modImgNode, L"path");
        if (!TrimW(rawImg).empty()) {
            if (!IsSafeFomodRelPath(rawImg, false, false, out.image)) {
                err = TT("fomod.bad_path",
                         L"Gói FOMOD chứa đường dẫn ảnh không an toàn (chặn zip-slip).",
                         L"FOMOD package contains an unsafe image path (zip-slip blocked).");
                return false;
            }
        }
    }

    if (const XmlNode* reqNode = FindChild(root, L"requiredInstallFiles")) {
        if (!ParseFileList(*reqNode, out.requiredFiles, err)) {
            return false;
        }
    }

    if (const XmlNode* stepsNode = FindChild(root, L"installSteps")) {
        for (const auto& stepNode : stepsNode->children) {
            if (!IEquals(stepNode.tag, L"installStep")) continue;
            FomodStep step;
            step.name = TrimW(GetAttr(stepNode, L"name"));

            if (const XmlNode* groupsNode = FindChild(stepNode, L"optionalFileGroups")) {
                for (const auto& grpNode : groupsNode->children) {
                    if (!IEquals(grpNode.tag, L"group")) continue;
                    FomodGroup grp;
                    grp.name = TrimW(GetAttr(grpNode, L"name"));
                    grp.type = NormalizeGroupType(GetAttr(grpNode, L"type"));

                    if (const XmlNode* plugsNode = FindChild(grpNode, L"plugins")) {
                        for (const auto& plugNode : plugsNode->children) {
                            if (!IEquals(plugNode.tag, L"plugin")) continue;
                            FomodPlugin plug;
                            plug.name = TrimW(GetAttr(plugNode, L"name"));

                            if (const XmlNode* descNode = FindChild(plugNode, L"description")) {
                                plug.description = TrimW(descNode->text);
                            }
                            if (const XmlNode* imgNode = FindChild(plugNode, L"image")) {
                                std::wstring rawImg = GetAttr(*imgNode, L"path");
                                if (!TrimW(rawImg).empty()) {
                                    if (!IsSafeFomodRelPath(rawImg, false, false, plug.image)) {
                                        err = TT("fomod.bad_path",
                                                 L"Gói FOMOD chứa đường dẫn ảnh không an toàn (chặn zip-slip).",
                                                 L"FOMOD package contains an unsafe image path (zip-slip blocked).");
                                        return false;
                                    }
                                }
                            }
                            if (const XmlNode* filesNode = FindChild(plugNode, L"files")) {
                                if (!ParseFileList(*filesNode, plug.files, err)) {
                                    return false;
                                }
                            }
                            if (const XmlNode* tdNode = FindChild(plugNode, L"typeDescriptor")) {
                                if (const XmlNode* typeNode = FindChild(*tdNode, L"type")) {
                                    ApplyTypeDescriptorName(GetAttr(*typeNode, L"name"), plug);
                                } else if (const XmlNode* depNode = FindChild(*tdNode, L"dependencyType")) {
                                    if (const XmlNode* defNode = FindChild(*depNode, L"defaultType")) {
                                        ApplyTypeDescriptorName(GetAttr(*defNode, L"name"), plug);
                                    }
                                }
                            }
                            grp.plugins.push_back(std::move(plug));
                        }
                        ApplyOrderAttr(grp.plugins, GetAttr(*plugsNode, L"order"),
                                       [](const FomodPlugin& p) -> const std::wstring& { return p.name; });
                    }
                    step.groups.push_back(std::move(grp));
                }
                ApplyOrderAttr(step.groups, GetAttr(*groupsNode, L"order"),
                               [](const FomodGroup& g) -> const std::wstring& { return g.name; });
            }
            out.steps.push_back(std::move(step));
        }
        ApplyOrderAttr(out.steps, GetAttr(*stepsNode, L"order"),
                       [](const FomodStep& s) -> const std::wstring& { return s.name; });
    }

    return true;
}

bool ApplyFomod(const std::wstring& extractedDir, const FomodConfig& cfg,
                const std::vector<std::vector<std::vector<int>>>& selection,
                const std::wstring& outDir, std::wstring& err) {
    err.clear();
    if (extractedDir.empty() || !IsDir(extractedDir) || outDir.empty()) {
        err = T("err.not_found");
        return false;
    }
    if (!EnsureDir(outDir)) {
        err = T("err.access_denied");
        return false;
    }

    auto copyItem = [&](const std::pair<std::wstring, std::wstring>& item) -> bool {
        const std::wstring& rawSrc = item.first;
        const std::wstring& rawDst = item.second;
        bool isFolder = !rawSrc.empty() && (rawSrc.back() == L'\\' || rawSrc.back() == L'/');

        std::wstring normSrc;
        if (!IsSafeFomodRelPath(rawSrc, false, false, normSrc)) {
            err = TT("fomod.bad_path",
                     L"Gói FOMOD chứa đường dẫn không an toàn (chặn zip-slip).",
                     L"FOMOD package contains an unsafe path (zip-slip blocked).");
            return false;
        }
        std::wstring normDst;
        if (!IsSafeFomodRelPath(rawDst, true, true, normDst)) {
            err = TT("fomod.bad_path",
                     L"Gói FOMOD chứa đường dẫn đích không an toàn (chặn zip-slip).",
                     L"FOMOD package contains an unsafe destination path (zip-slip blocked).");
            return false;
        }

        if (isFolder) {
            while (!normDst.empty() && normDst.back() == L'\\') normDst.pop_back();
            std::wstring srcFull = ResolveRelPath(extractedDir, normSrc, true);
            if (srcFull.empty() || !IsDir(srcFull) || !IsPathInsideDir(extractedDir, srcFull)) {
                err = std::wstring(T("err.not_found")) + L" (" + normSrc + L")";
                return false;
            }
            std::wstring dstFull = normDst.empty() ? outDir : JoinPath(outDir, normDst);
            if (!IsPathInsideDir(outDir, dstFull)) {
                err = TT("fomod.bad_path",
                         L"Gói FOMOD chứa đường dẫn đích không an toàn (chặn zip-slip).",
                         L"FOMOD package contains an unsafe destination path (zip-slip blocked).");
                return false;
            }
            return CopyDirSafeRecursive(extractedDir, srcFull, outDir, dstFull, err);
        }

        std::wstring srcFull = ResolveRelPath(extractedDir, normSrc, false);
        if (srcFull.empty() || !PathExists(srcFull) || IsDir(srcFull) || !IsPathInsideDir(extractedDir, srcFull)) {
            err = std::wstring(T("err.not_found")) + L" (" + normSrc + L")";
            return false;
        }

        std::wstring finalDstRel;
        if (normDst.empty()) {
            finalDstRel = FileNameOf(normSrc);
        } else if (normDst.back() == L'\\') {
            finalDstRel = normDst + FileNameOf(normSrc);
        } else {
            finalDstRel = normDst;
        }
        std::wstring safeFinalDst;
        if (!IsSafeFomodRelPath(finalDstRel, false, false, safeFinalDst)) {
            err = TT("fomod.bad_path",
                     L"Gói FOMOD chứa đường dẫn đích không an toàn (chặn zip-slip).",
                     L"FOMOD package contains an unsafe destination path (zip-slip blocked).");
            return false;
        }
        std::wstring dstFull = JoinPath(outDir, safeFinalDst);
        if (!IsPathInsideDir(outDir, dstFull)) {
            err = TT("fomod.bad_path",
                     L"Gói FOMOD chứa đường dẫn đích không an toàn (chặn zip-slip).",
                     L"FOMOD package contains an unsafe destination path (zip-slip blocked).");
            return false;
        }
        if (!CopyFileReplace(srcFull, dstFull)) {
            err = TT("fomod.apply_failed",
                     L"Không thể sao chép tệp đã chọn từ gói FOMOD.",
                     L"Failed to copy selected files from the FOMOD package.");
            return false;
        }
        return true;
    };

    for (const auto& reqItem : cfg.requiredFiles) {
        if (!copyItem(reqItem)) return false;
    }

    for (size_t s = 0; s < cfg.steps.size(); ++s) {
        const auto& step = cfg.steps[s];
        for (size_t g = 0; g < step.groups.size(); ++g) {
            const auto& grp = step.groups[g];
            std::vector<int> chosen;
            if (s < selection.size() && g < selection[s].size()) {
                for (int idx : selection[s][g]) {
                    if (idx >= 0 && idx < static_cast<int>(grp.plugins.size()) &&
                        !grp.plugins[idx].notUsable &&
                        std::find(chosen.begin(), chosen.end(), idx) == chosen.end()) {
                        chosen.push_back(idx);
                    }
                }
            }
            // Required usable plugins are always installed
            for (int p = 0; p < static_cast<int>(grp.plugins.size()); ++p) {
                if (grp.plugins[p].required && !grp.plugins[p].notUsable &&
                    std::find(chosen.begin(), chosen.end(), p) == chosen.end()) {
                    chosen.push_back(p);
                }
            }
            for (int pIdx : chosen) {
                for (const auto& fItem : grp.plugins[pIdx].files) {
                    if (!copyItem(fItem)) return false;
                }
            }
        }
    }

    return true;
}

bool ShowFomodWizard(HWND owner, const std::wstring& extractedDir, const FomodConfig& cfg,
                     std::vector<std::vector<std::vector<int>>>& selection) {
    HWND mainWnd = MainWindow();
    if (!owner) owner = mainWnd;
    DWORD ownerTid = owner ? GetWindowThreadProcessId(owner, nullptr) : 0;
    DWORD curTid = GetCurrentThreadId();
    if (ownerTid != 0 && ownerTid != curTid) {
        HWND target = mainWnd ? mainWnd : owner;
        bool result = false;
        std::function<void()> fn = [&]() {
            result = ShowFomodWizard(owner, extractedDir, cfg, selection);
        };
        SendMessageW(target, WM_APP + 15, 0, reinterpret_cast<LPARAM>(&fn));
        return result;
    }

    selection.assign(cfg.steps.size(), {});
    if (cfg.steps.empty()) {
        LOGI(L"FOMOD: '%ls' has no install steps; applying required files directly", cfg.moduleName.c_str());
        return true;
    }

    EnsureWizardClassesRegistered();

    WizardCtx ctx;
    ctx.cfg = &cfg;
    ctx.extractedDir = extractedDir;
    ctx.outSelection = &selection;
    InitDefaultPicked(cfg, ctx.picked);

    int W = S(840);
    int H = S(580);
    RECT orc{};
    GetWindowRect(owner ? owner : GetDesktopWindow(), &orc);
    int x = orc.left + ((orc.right - orc.left) - W) / 2;
    int y = orc.top + ((orc.bottom - orc.top) - H) / 2;

    std::wstring title = cfg.moduleName.empty()
        ? std::wstring(TT("fomod.title", L"Trình cài đặt tùy chọn (FOMOD)", L"FOMOD Option Installer"))
        : (std::wstring(TT("fomod.title", L"Trình cài đặt tùy chọn (FOMOD)", L"FOMOD Option Installer")) + L" — " + cfg.moduleName);

    HWND h = CreateWindowExW(
        WS_EX_DLGMODALFRAME, kWizardClass, title.c_str(),
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MAXIMIZEBOX | WS_CLIPCHILDREN,
        x, y, W, H, owner, nullptr, GetModuleHandleW(nullptr), &ctx);
    if (!h) {
        LOGE(L"ShowFomodWizard: CreateWindowExW failed (%lu)", GetLastError());
        return false;
    }

    if (owner) EnableWindow(owner, FALSE);
    ShowWindow(h, SW_SHOW);
    UpdateWindow(h);

    MSG m{};
    while (!ctx.done) {
        BOOL gm = GetMessageW(&m, nullptr, 0, 0);
        if (gm <= 0) {
            if (gm == 0) PostQuitMessage(static_cast<int>(m.wParam));
            ctx.ok = false;
            ctx.done = true;
            break;
        }
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE &&
            (m.hwnd == h || IsChild(h, m.hwnd))) {
            ctx.ok = false;
            ctx.done = true;
            continue;
        }
        if (!IsDialogMessageW(h, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }

    if (owner) {
        EnableWindow(owner, TRUE);
        SetForegroundWindow(owner);
    }
    DestroyWindow(h);

    if (!ctx.ok) return false;

    for (size_t s = 0; s < cfg.steps.size(); ++s) {
        selection[s].resize(cfg.steps[s].groups.size());
        for (size_t g = 0; g < cfg.steps[s].groups.size(); ++g) {
            for (size_t p = 0; p < cfg.steps[s].groups[g].plugins.size(); ++p) {
                if (ctx.picked[s][g][p]) {
                    selection[s][g].push_back(static_cast<int>(p));
                }
            }
        }
    }
    return true;
}

} // namespace yomi
