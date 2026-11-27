// net.cpp - WinHTTP client (TLS 1.2 forced for Windows 7), tiny JSON reader, GitHub releases, update check (owner: Claude).
#include "core.h"
#include <winhttp.h>
#include <cstdio>
#include <algorithm>

namespace yomi {

// Fallback-aware translation used by Claude's files: if i18n has no key, use the given vi/en text.
const wchar_t* TT(const char* key, const wchar_t* vi, const wchar_t* en) {
    const wchar_t* r = T(key);
    std::wstring k(key, key + strlen(key));
    if (!r || k == r) return Cfg().lang == 0 ? vi : en;
    return r;
}

#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 0x00000800
#endif
#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1 0x00000200
#endif
#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3 0x00002000
#endif

static HINTERNET OpenSession() {
    std::wstring ua = L"YomiGameModLauncher/" YOMI_VERSION L" (+https://github.com/YomiHub-Project/Yomi-Game-Mode)";
    // 4 = WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY (Win 8.1+); fall back to default proxy on Windows 7.
    HINTERNET s = WinHttpOpen(ua.c_str(), 4, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) s = WinHttpOpen(ua.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) return nullptr;
    DWORD proto = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3;
    if (!WinHttpSetOption(s, WINHTTP_OPTION_SECURE_PROTOCOLS, &proto, sizeof(proto))) {
        proto = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1;
        if (!WinHttpSetOption(s, WINHTTP_OPTION_SECURE_PROTOCOLS, &proto, sizeof(proto)))
            LOGW(L"Net: cannot enable TLS 1.2 (Windows 7 needs update KB3140245), err %lu", GetLastError());
    }
    WinHttpSetTimeouts(s, 10000, 15000, 20000, 60000);
    return s;
}

// Performs GET; sink receives body chunks. Returns HTTP status (0 on transport error).
static DWORD HttpGet(const std::wstring& url, std::wstring& err,
                     const std::function<bool(const char*, DWORD, ULONGLONG, ULONGLONG)>& sink) {
    URL_COMPONENTS uc = {}; uc.dwStructSize = sizeof(uc);
    wchar_t host[256], path[4096];
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;  uc.dwUrlPathLength = 4096;
    wchar_t extra[4096]; uc.lpszExtraInfo = extra; uc.dwExtraInfoLength = 4096;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) { err = L"Invalid URL: " + url; return 0; }
    std::wstring fullPath = std::wstring(path, uc.dwUrlPathLength) + std::wstring(extra, uc.dwExtraInfoLength);
    HINTERNET s = OpenSession();
    if (!s) { err = L"WinHttpOpen failed (" + std::to_wstring(GetLastError()) + L")"; return 0; }
    HINTERNET c = WinHttpConnect(s, std::wstring(host, uc.dwHostNameLength).c_str(), uc.nPort, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", fullPath.c_str(), nullptr, WINHTTP_NO_REFERER,
                                         WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : nullptr;
    DWORD status = 0;
    if (!r) {
        err = L"Connection failed (" + std::to_wstring(GetLastError()) + L")";
    } else {
        const wchar_t* hdr = L"Accept: application/vnd.github+json, application/octet-stream, */*\r\n";
        DWORD redir = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
        WinHttpSetOption(r, WINHTTP_OPTION_REDIRECT_POLICY, &redir, sizeof(redir));
        if (!WinHttpSendRequest(r, hdr, (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(r, nullptr)) {
            DWORD e = GetLastError();
            err = L"Network error " + std::to_wstring(e);
            if (e == 12175 || e == 12157) err += L" (TLS/SSL - Windows 7: install KB3140245 + KB2533623)";
            else if (e == 12007) err += L" (DNS - no internet?)";
            else if (e == 12002) err += L" (timeout)";
        } else {
            DWORD sz = sizeof(status);
            WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &sz, nullptr);
            ULONGLONG total = 0;
            wchar_t lenBuf[32]; DWORD lenSz = sizeof(lenBuf);
            if (WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_LENGTH, nullptr, lenBuf, &lenSz, nullptr))
                total = _wcstoui64(lenBuf, nullptr, 10);
            std::vector<char> buf(256 * 1024);
            ULONGLONG done = 0;
            for (;;) {
                DWORD avail = 0, rd = 0;
                if (!WinHttpQueryDataAvailable(r, &avail)) { err = L"Read error " + std::to_wstring(GetLastError()); status = 0; break; }
                if (avail == 0) break;
                if (!WinHttpReadData(r, buf.data(), std::min<DWORD>(avail, (DWORD)buf.size()), &rd) || rd == 0) break;
                done += rd;
                if (!sink(buf.data(), rd, done, total)) { err = L"Write error"; status = 0; break; }
            }
        }
    }
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return status;
}

bool HttpGetString(const std::wstring& url, std::string& out, std::wstring& err) {
    out.clear();
    DWORD st = HttpGet(url, err, [&](const char* d, DWORD n, ULONGLONG, ULONGLONG) { out.append(d, n); return out.size() < 32 * 1024 * 1024; });
    if (st == 200) return true;
    if (st) err = L"HTTP " + std::to_wstring(st);
    LOGW(L"Net: GET %ls failed: %ls", url.c_str(), err.c_str());
    return false;
}

bool HttpDownloadFile(const std::wstring& url, const std::wstring& dest, std::wstring& err,
                      std::function<void(ULONGLONG, ULONGLONG)> progress) {
    EnsureDir(ParentOf(dest));
    std::wstring part = dest + L".part";
    HANDLE f = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) { err = L"Cannot create " + part; LOGE(L"Download: %ls", err.c_str()); return false; }
    DWORD st = HttpGet(url, err, [&](const char* d, DWORD n, ULONGLONG done, ULONGLONG total) {
        DWORD wr = 0;
        if (!WriteFile(f, d, n, &wr, nullptr) || wr != n) return false;
        if (progress) progress(done, total);
        return true;
    });
    CloseHandle(f);
    if (st != 200) {
        if (st) err = L"HTTP " + std::to_wstring(st);
        DeleteFileW(part.c_str());
        LOGE(L"Download failed %ls: %ls", url.c_str(), err.c_str());
        return false;
    }
    if (!MoveFileExW(part.c_str(), dest.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        err = L"Cannot rename downloaded file";
        LOGE(L"Download: %ls", err.c_str());
        return false;
    }
    LOGI(L"Downloaded %ls -> %ls", url.c_str(), dest.c_str());
    return true;
}

// ---------------------------------------------------------------- minimal JSON (enough for GitHub API)
struct JVal {
    enum Type { Null, Bool, Num, Str, Arr, Obj } type = Null;
    std::string str; double num = 0; bool b = false;
    std::vector<JVal> arr;
    std::vector<std::pair<std::string, JVal>> obj;
    const JVal* get(const char* k) const {
        for (auto& kv : obj) if (kv.first == k) return &kv.second;
        return nullptr;
    }
    std::wstring wstr(const char* k) const { auto v = get(k); return v && v->type == Str ? Utf8ToW(v->str) : L""; }
};

struct JParser {
    const char* p; const char* e; int depth = 0;
    void ws() { while (p < e && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) ++p; }
    bool parse(JVal& v) {
        ws();
        if (p >= e || ++depth > 64) return false;
        bool ok = false;
        if (*p == '{') {
            v.type = JVal::Obj; ++p; ws();
            if (p < e && *p == '}') { ++p; ok = true; }
            else for (;;) {
                JVal k; if (!str(k.str)) break;
                ws(); if (p >= e || *p != ':') break; ++p;
                JVal val; if (!parse(val)) break;
                v.obj.emplace_back(std::move(k.str), std::move(val));
                ws(); if (p < e && *p == ',') { ++p; ws(); continue; }
                if (p < e && *p == '}') { ++p; ok = true; }
                break;
            }
        } else if (*p == '[') {
            v.type = JVal::Arr; ++p; ws();
            if (p < e && *p == ']') { ++p; ok = true; }
            else for (;;) {
                JVal val; if (!parse(val)) break;
                v.arr.push_back(std::move(val));
                ws(); if (p < e && *p == ',') { ++p; continue; }
                if (p < e && *p == ']') { ++p; ok = true; }
                break;
            }
        } else if (*p == '"') {
            v.type = JVal::Str; ok = str(v.str);
        } else if (!strncmp(p, "true", std::min<size_t>(4, e - p))) { v.type = JVal::Bool; v.b = true; p += 4; ok = true; }
        else if (!strncmp(p, "false", std::min<size_t>(5, e - p))) { v.type = JVal::Bool; p += 5; ok = true; }
        else if (!strncmp(p, "null", std::min<size_t>(4, e - p))) { p += 4; ok = true; }
        else {
            char* end = nullptr; v.type = JVal::Num; v.num = strtod(p, &end);
            ok = end && end > p; if (ok) p = end;
        }
        --depth;
        return ok;
    }
    static void putUtf8(std::string& o, unsigned cp) {
        if (cp < 0x80) o += (char)cp;
        else if (cp < 0x800) { o += (char)(0xC0 | (cp >> 6)); o += (char)(0x80 | (cp & 0x3F)); }
        else if (cp < 0x10000) { o += (char)(0xE0 | (cp >> 12)); o += (char)(0x80 | ((cp >> 6) & 0x3F)); o += (char)(0x80 | (cp & 0x3F)); }
        else { o += (char)(0xF0 | (cp >> 18)); o += (char)(0x80 | ((cp >> 12) & 0x3F)); o += (char)(0x80 | ((cp >> 6) & 0x3F)); o += (char)(0x80 | (cp & 0x3F)); }
    }
    bool hex4(unsigned& cp) {
        if (e - p < 4) return false;
        cp = 0;
        for (int i = 0; i < 4; ++i) {
            char c = *p++; cp <<= 4;
            if (c >= '0' && c <= '9') cp |= c - '0';
            else if (c >= 'a' && c <= 'f') cp |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') cp |= c - 'A' + 10;
            else return false;
        }
        return true;
    }
    bool str(std::string& o) {
        ws(); if (p >= e || *p != '"') return false; ++p;
        while (p < e && *p != '"') {
            if (*p == '\\') {
                if (++p >= e) return false;
                char c = *p++;
                switch (c) {
                case 'n': o += '\n'; break; case 't': o += '\t'; break; case 'r': o += '\r'; break;
                case 'b': o += '\b'; break; case 'f': o += '\f'; break;
                case 'u': {
                    unsigned cp; if (!hex4(cp)) return false;
                    if (cp >= 0xD800 && cp < 0xDC00 && e - p >= 6 && p[0] == '\\' && p[1] == 'u') {
                        p += 2; unsigned lo; if (!hex4(lo)) return false;
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    }
                    putUtf8(o, cp); break;
                }
                default: o += c;
                }
            } else o += *p++;
        }
        if (p >= e) return false;
        ++p;
        return true;
    }
};

bool GetLatestRelease(const std::wstring& owner, const std::wstring& repo, ReleaseInfo& out, std::wstring& err) {
    std::wstring url = L"https://api.github.com/repos/" + owner + L"/" + repo + L"/releases/latest";
    std::string body;
    if (!HttpGetString(url, body, err)) {
        if (err == L"HTTP 404") err = L"404";  // repo has no published release yet
        else if (err == L"HTTP 403") err = L"GitHub API rate limit (HTTP 403) - try again later";
        return false;
    }
    JVal root; JParser jp{ body.data(), body.data() + body.size() };
    if (!jp.parse(root) || root.type != JVal::Obj) { err = L"Invalid JSON from GitHub"; LOGE(L"Release %ls/%ls: %ls", owner.c_str(), repo.c_str(), err.c_str()); return false; }
    out.tag = root.wstr("tag_name");
    out.name = root.wstr("name");
    out.htmlUrl = root.wstr("html_url");
    out.body = root.wstr("body");
    out.assets.clear();
    if (auto a = root.get("assets"); a && a->type == JVal::Arr) {
        for (auto& it : a->arr) {
            ReleaseAsset ra;
            ra.name = it.wstr("name");
            ra.url = it.wstr("browser_download_url");
            if (auto s = it.get("size")) ra.size = (ULONGLONG)s->num;
            if (!ra.url.empty()) out.assets.push_back(ra);
        }
    }
    LOGI(L"Release %ls/%ls latest = %ls (%zu assets)", owner.c_str(), repo.c_str(), out.tag.c_str(), out.assets.size());
    return !out.tag.empty();
}

static std::vector<int> VersionParts(const std::wstring& v) {
    std::vector<int> parts; int cur = -1;
    for (wchar_t c : v) {
        if (c >= L'0' && c <= L'9') cur = (cur < 0 ? 0 : cur * 10) + (c - L'0');
        else { if (cur >= 0) parts.push_back(cur); cur = -1; if (c == L'-' || c == L'+') break; }
    }
    if (cur >= 0) parts.push_back(cur);
    return parts;
}
int CompareVersions(const std::wstring& a, const std::wstring& b) {
    auto x = VersionParts(a), y = VersionParts(b);
    size_t n = std::max(x.size(), y.size());
    for (size_t i = 0; i < n; ++i) {
        int p = i < x.size() ? x[i] : 0, q = i < y.size() ? y[i] : 0;
        if (p != q) return p < q ? -1 : 1;
    }
    return 0;
}

struct UpdateJob { HWND notify; bool silent; };
static DWORD WINAPI UpdateThread(LPVOID param) {
    UpdateJob* job = (UpdateJob*)param;
    auto* r = new ReleaseResult();
    r->silent = job->silent;
    LOGI(L"Update check started (%ls)", YOMI_RELEASES_URL);
    r->ok = GetLatestRelease(YOMI_REPO_OWNER, YOMI_REPO_NAME, r->info, r->err);
    if (!r->ok && r->err == L"404") { r->ok = true; r->newer = false; r->err.clear(); r->info.tag = YOMI_VERSION; }
    else if (r->ok) r->newer = CompareVersions(r->info.tag, YOMI_VERSION) > 0;
    LOGI(L"Update check finished: ok=%d newer=%d tag=%ls err=%ls", r->ok, r->newer, r->info.tag.c_str(), r->err.c_str());
    if (!IsWindow(job->notify) || !PostMessageW(job->notify, WM_YOMI_UPDATE, 0, (LPARAM)r)) delete r;
    delete job;
    return 0;
}

void CheckAppUpdateAsync(HWND notify, bool silent) {
    HANDLE t = CreateThread(nullptr, 0, UpdateThread, new UpdateJob{ notify, silent }, 0, nullptr);
    if (t) CloseHandle(t);
}

void ShowUpdateResult(HWND owner, ReleaseResult* r) {
    if (!r) return;
    if (!r->ok) {
        if (!r->silent) {
            std::wstring m = std::wstring(TT("update.error", L"Không kiểm tra được cập nhật:", L"Could not check for updates:")) + L"\n" + r->err;
            MessageBoxW(owner, m.c_str(), YOMI_APP_NAME, MB_OK | MB_ICONWARNING);
        }
    } else if (r->newer) {
        std::wstring m = std::wstring(TT("update.available", L"Đã có phiên bản mới", L"A new version is available")) + L": " + r->info.tag +
                         L"\n" + TT("update.current", L"Phiên bản hiện tại", L"Current version") + L": " YOMI_VERSION L"\n\n" +
                         TT("update.open", L"Mở trang tải về (GitHub Releases)?", L"Open the download page (GitHub Releases)?");
        if (MessageBoxW(owner, m.c_str(), YOMI_APP_NAME, MB_YESNO | MB_ICONINFORMATION) == IDYES)
            OpenUrl(r->info.htmlUrl.empty() ? YOMI_RELEASES_URL : r->info.htmlUrl);
    } else if (!r->silent) {
        std::wstring m = std::wstring(TT("update.latest", L"Bạn đang dùng phiên bản mới nhất", L"You are using the latest version")) + L" (" YOMI_VERSION L").";
        MessageBoxW(owner, m.c_str(), YOMI_APP_NAME, MB_OK | MB_ICONINFORMATION);
    }
    delete r;
}

} // namespace yomi
