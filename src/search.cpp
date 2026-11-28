// Yomi-Game Mod Launcher - online mod search & download (owner: Antigravity).
// Target: C++17, Win32 API only, Windows 7 SP1+ compatible, UTF-8 without BOM.
#include "core.h"
#include "json.h"

#include <winhttp.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <mutex>

namespace yomi {
namespace {

std::mutex g_thumbFallbackMtx;
std::map<std::wstring, std::wstring> g_thumbFallbacks;

constexpr size_t kMaxThumbBytes = 4u * 1024u * 1024u;

bool ContainsInsensitive(const std::wstring& hay, const std::wstring& needle) {
    if (needle.empty()) return true;
    if (hay.size() < needle.size()) return false;
    for (size_t i = 0; i + needle.size() <= hay.size(); ++i) {
        if (IEquals(hay.substr(i, needle.size()), needle)) return true;
    }
    return false;
}

#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1 0x00000200
#endif
#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 0x00000800
#endif
#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3 0x00002000
#endif
#ifndef WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY
#define WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY 4
#endif

constexpr size_t kMaxResponseBytes = 2u * 1024u * 1024u;

bool EndsWithI(const std::wstring& s, const std::wstring& suffix) {
    if (s.size() < suffix.size()) return false;
    return IEquals(s.substr(s.size() - suffix.size()), suffix);
}

std::wstring TrimW(const std::wstring& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r' || s[a] == L'\n')) ++a;
    size_t b = s.size();
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == L'\r' || s[b - 1] == L'\n')) --b;
    return s.substr(a, b - a);
}

std::wstring UrlEncodeW(const std::wstring& w) {
    std::string u8 = WToUtf8(w);
    static const wchar_t kHex[] = L"0123456789ABCDEF";
    std::wstring out;
    out.reserve(u8.size() * 2);
    for (unsigned char c : u8) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
            out.push_back(static_cast<wchar_t>(c));
        } else {
            out.push_back(L'%');
            out.push_back(kHex[(c >> 4) & 0xF]);
            out.push_back(kHex[c & 0xF]);
        }
    }
    return out;
}

std::string JsonEscapeUtf8(const std::string& s) {
    static const char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                out += "\\u00";
                out.push_back(kHex[(c >> 4) & 0xF]);
                out.push_back(kHex[c & 0xF]);
            } else {
                out.push_back(static_cast<char>(c));
            }
            break;
        }
    }
    return out;
}

std::wstring SanitizeFileName(const std::wstring& name) {
    std::wstring base = FileNameOf(name);
    std::wstring out;
    out.reserve(base.size());
    for (wchar_t ch : base) {
        if (ch < 32 || ch == L'\\' || ch == L'/' || ch == L':' || ch == L'*' ||
            ch == L'?' || ch == L'"' || ch == L'<' || ch == L'>' || ch == L'|') {
            out.push_back(L'_');
        } else {
            out.push_back(ch);
        }
    }
    while (!out.empty() && (out.front() == L' ' || out.front() == L'.')) out.erase(out.begin());
    while (!out.empty() && (out.back() == L' ' || out.back() == L'.')) out.pop_back();
    if (out.empty() || out == L"." || out == L"..") {
        return L"mod_download.zip";
    }
    return out;
}

bool HttpRequest(const wchar_t* method, const std::wstring& url, const std::string& body,
                 const std::wstring& headers, std::string& outBody, std::wstring& err,
                 DWORD* outStatus = nullptr) {
    outBody.clear();
    err.clear();
    if (outStatus) *outStatus = 0;

    URL_COMPONENTS uc = {};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = {};
    wchar_t path[4096] = {};
    wchar_t extra[4096] = {};
    uc.lpszHostName = host;
    uc.dwHostNameLength = static_cast<DWORD>(sizeof(host) / sizeof(host[0]));
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = static_cast<DWORD>(sizeof(path) / sizeof(path[0]));
    uc.lpszExtraInfo = extra;
    uc.dwExtraInfoLength = static_cast<DWORD>(sizeof(extra) / sizeof(extra[0]));

    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) {
        err = L"Invalid URL: " + url;
        LOGE(L"Search HttpRequest: %ls", err.c_str());
        return false;
    }

    std::wstring hostStr(host, uc.dwHostNameLength);
    std::wstring fullPath = std::wstring(path, uc.dwUrlPathLength) + std::wstring(extra, uc.dwExtraInfoLength);
    if (fullPath.empty()) fullPath = L"/";

    std::wstring ua = L"YomiGameModLauncher/" YOMI_VERSION L" (+https://github.com/YomiHub-Project/Yomi-Game-Mode)";
    HINTERNET s = WinHttpOpen(ua.c_str(), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                              WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) {
        s = WinHttpOpen(ua.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    }
    if (!s) {
        err = L"WinHttpOpen failed (" + std::to_wstring(GetLastError()) + L")";
        LOGE(L"Search HttpRequest: %ls", err.c_str());
        return false;
    }

    DWORD proto = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3;
    if (!WinHttpSetOption(s, WINHTTP_OPTION_SECURE_PROTOCOLS, &proto, sizeof(proto))) {
        proto = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1;
        if (!WinHttpSetOption(s, WINHTTP_OPTION_SECURE_PROTOCOLS, &proto, sizeof(proto))) {
            LOGW(L"Search HttpRequest: cannot enable TLS 1.2 (Win7 needs KB3140245), err %lu", GetLastError());
        }
    }
    WinHttpSetTimeouts(s, 10000, 15000, 20000, 30000);

    HINTERNET c = WinHttpConnect(s, hostStr.c_str(), uc.nPort, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, method, fullPath.c_str(), nullptr, WINHTTP_NO_REFERER,
                                         WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : nullptr;
    bool ok = false;
    if (!r) {
        err = L"Connection failed (" + std::to_wstring(GetLastError()) + L")";
        LOGE(L"Search HttpRequest %ls %ls: %ls", method, url.c_str(), err.c_str());
    } else {
        DWORD redir = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
        WinHttpSetOption(r, WINHTTP_OPTION_REDIRECT_POLICY, &redir, sizeof(redir));

        LPCWSTR hdrPtr = headers.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : headers.c_str();
        DWORD hdrLen = headers.empty() ? 0 : static_cast<DWORD>(-1L);
        LPVOID bodyPtr = body.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char*>(body.data());
        DWORD bodyLen = static_cast<DWORD>(body.size());

        if (!WinHttpSendRequest(r, hdrPtr, hdrLen, bodyPtr, bodyLen, bodyLen, 0) ||
            !WinHttpReceiveResponse(r, nullptr)) {
            DWORD gle = GetLastError();
            err = L"Network error " + std::to_wstring(gle);
            if (gle == 12175 || gle == 12157) err += L" (TLS/SSL)";
            else if (gle == 12007) err += L" (DNS)";
            else if (gle == 12002) err += L" (timeout)";
            LOGE(L"Search HttpRequest %ls %ls: %ls", method, url.c_str(), err.c_str());
        } else {
            DWORD status = 0;
            DWORD sz = sizeof(status);
            WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                nullptr, &status, &sz, nullptr);
            if (outStatus) *outStatus = status;

            char buf[65536];
            bool readOk = true;
            for (;;) {
                DWORD avail = 0;
                if (!WinHttpQueryDataAvailable(r, &avail)) {
                    err = L"Read error " + std::to_wstring(GetLastError());
                    LOGE(L"Search HttpRequest %ls %ls: %ls", method, url.c_str(), err.c_str());
                    readOk = false;
                    break;
                }
                if (avail == 0) break;
                DWORD toRead = (std::min<DWORD>)(avail, static_cast<DWORD>(sizeof(buf)));
                DWORD rd = 0;
                if (!WinHttpReadData(r, buf, toRead, &rd) || rd == 0) break;
                if (outBody.size() + rd > kMaxResponseBytes) {
                    err = L"Response exceeds 2 MB cap";
                    LOGE(L"Search HttpRequest %ls %ls: %ls", method, url.c_str(), err.c_str());
                    readOk = false;
                    break;
                }
                outBody.append(buf, rd);
            }

            if (readOk) {
                if (status >= 200 && status < 300) {
                    ok = true;
                } else {
                    err = L"HTTP " + std::to_wstring(status);
                    LOGE(L"Search HttpRequest %ls %ls -> %ls", method, url.c_str(), err.c_str());
                }
            }
        }
    }

    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return ok;
}

std::wstring JIdStr(const JVal* obj, const char* key) {
    if (!obj) return L"";
    const JVal* v = obj->get(key);
    if (!v) return L"";
    if (v->type == JVal::Str) return Utf8ToW(v->str);
    if (v->type == JVal::Num && v->num >= 0) {
        return std::to_wstring(static_cast<ULONGLONG>(v->num + 0.5));
    }
    return L"";
}

ULONGLONG JU64(const JVal* obj, const char* key) {
    if (!obj) return 0;
    const JVal* v = obj->get(key);
    if (!v) return 0;
    if (v->type == JVal::Num && v->num >= 0) {
        return static_cast<ULONGLONG>(v->num + 0.5);
    }
    if (v->type == JVal::Str && !v->str.empty()) {
        return _wcstoui64(Utf8ToW(v->str).c_str(), nullptr, 10);
    }
    return 0;
}

bool JBool(const JVal* obj, const char* key, bool defVal = false) {
    if (!obj) return defVal;
    const JVal* v = obj->get(key);
    if (!v) return defVal;
    if (v->type == JVal::Bool) return v->b;
    if (v->type == JVal::Num) return v->num != 0.0;
    return defVal;
}

std::wstring GameSearchName(const GameDef& g) {
    if (g.nameEn && g.nameEn[0]) return g.nameEn;
    if (g.nameVi && g.nameVi[0]) return g.nameVi;
    return L"";
}

bool SearchGameBanana(const GameDef& g, const std::wstring& query, int page,
                      std::vector<ModSearchItem>& out, std::wstring& err) {
    std::wstring trimmed = TrimW(query);
    std::wstring pageStr = std::to_wstring(page);
    std::wstring url;
    if (g.gameBananaId > 0) {
        std::wstring gidStr = std::to_wstring(g.gameBananaId);
        if (!trimmed.empty()) {
            url = L"https://gamebanana.com/apiv11/Util/Search/Results?_sModelName=Mod&_sOrder=best_match"
                  L"&_idGameRow=" + gidStr +
                  L"&_sSearchString=" + UrlEncodeW(trimmed) +
                  L"&_nPage=" + pageStr + L"&_nPerpage=20";
        } else {
            url = L"https://gamebanana.com/apiv11/Mod/Index?_nPage=" + pageStr +
                  L"&_nPerpage=20&_aFilters[Generic_Game]=" + gidStr +
                  L"&_sSort=Generic_Newest";
        }
    } else {
        std::wstring gName = GameSearchName(g);
        std::wstring qFull = TrimW(gName.empty() ? trimmed : (trimmed.empty() ? gName : (gName + L" " + trimmed)));
        if (!qFull.empty()) {
            url = L"https://gamebanana.com/apiv11/Util/Search/Results?_sModelName=Mod&_sOrder=best_match"
                  L"&_sSearchString=" + UrlEncodeW(qFull) +
                  L"&_nPage=" + pageStr + L"&_nPerpage=20";
        } else {
            url = L"https://gamebanana.com/apiv11/Mod/Index?_nPage=" + pageStr +
                  L"&_nPerpage=20&_sSort=Generic_Newest";
        }
    }

    std::string body;
    if (!HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, err)) {
        return false;
    }

    JVal root;
    if (!ParseJson(body, root) || root.type != JVal::Obj) {
        err = L"Invalid JSON from GameBanana";
        LOGE(L"SearchMods(GameBanana): %ls", err.c_str());
        return false;
    }

    const JVal* recs = root.get("_aRecords");
    if (!recs || recs->type != JVal::Arr) {
        return true;
    }

    for (const JVal& rec : recs->arr) {
        if (rec.type != JVal::Obj) continue;
        ModSearchItem item;
        item.src = ModSource::GameBanana;
        item.id = JIdStr(&rec, "_idRow");
        item.name = rec.wstr("_sName");
        item.url = rec.wstr("_sProfileUrl");
        if (item.url.empty() && !item.id.empty()) {
            item.url = L"https://gamebanana.com/mods/" + item.id;
        }
        if (const JVal* sub = rec.get("_aSubmitter")) {
            item.author = sub->wstr("_sName");
        }
        item.likes = JU64(&rec, "_nLikeCount");
        item.downloads = JU64(&rec, "_nDownloadCount");
        item.views = JU64(&rec, "_nViewCount");
        item.summary = rec.wstr("_sDescription");
        if (item.summary.empty()) item.summary = rec.wstr("_sText");

        bool isNsfw = JBool(&rec, "_bHasContentRatings", false);
        if (!isNsfw) {
            if (const JVal* cr = rec.get("_aContentRatings")) {
                if ((cr->type == JVal::Obj && !cr->obj.empty()) ||
                    (cr->type == JVal::Arr && !cr->arr.empty())) {
                    isNsfw = true;
                }
            }
        }
        if (!isNsfw) {
            std::wstring vis = rec.wstr("_sInitialVisibility");
            if (IEquals(vis, L"hide") || IEquals(vis, L"warn")) {
                isNsfw = true;
            }
        }
        item.nsfw = isNsfw;

        std::wstring rootCat;
        std::wstring subCat;
        if (const JVal* rc = rec.get("_aRootCategory")) rootCat = rc->wstr("_sName");
        if (const JVal* sc = rec.get("_aSubCategory")) subCat = sc->wstr("_sName");
        if (!rootCat.empty() && !subCat.empty() && !IEquals(rootCat, subCat)) {
            item.category = rootCat + L" / " + subCat;
        } else {
            item.category = !subCat.empty() ? subCat : rootCat;
        }

        if (const JVal* pm = rec.get("_aPreviewMedia")) {
            if (const JVal* imgs = pm->get("_aImages"); imgs && imgs->type == JVal::Arr && !imgs->arr.empty()) {
                const JVal& img = imgs->arr[0];
                std::wstring baseUrl = img.wstr("_sBaseUrl");
                std::wstring file = img.wstr("_sFile530");
                if (file.empty()) file = img.wstr("_sFile220");
                if (file.empty()) file = img.wstr("_sFile");
                if (!baseUrl.empty() && !file.empty()) {
                    item.thumbUrl = baseUrl + L"/" + file;
                }
            }
        }

        if (!item.id.empty() && !item.name.empty()) {
            out.push_back(std::move(item));
        }
    }
    return true;
}

bool GetGameBananaFiles(const ModSearchItem& item, std::vector<ModFileItem>& out, std::wstring& err) {
    if (item.id.empty()) {
        err = T("err.invalid_name");
        LOGE(L"GetModFiles(GameBanana): empty mod id");
        return false;
    }

    std::wstring url = L"https://gamebanana.com/apiv11/Mod/" + UrlEncodeW(item.id) +
                       L"?_csvProperties=_aFiles,_sName,_aSubmitter";
    std::string body;
    if (!HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, err)) {
        return false;
    }

    JVal root;
    if (!ParseJson(body, root) || root.type != JVal::Obj) {
        err = L"Invalid JSON from GameBanana";
        LOGE(L"GetModFiles(GameBanana): %ls", err.c_str());
        return false;
    }

    const JVal* files = root.get("_aFiles");
    if (!files) {
        err = T("err.not_found");
        LOGE(L"GetModFiles(GameBanana): missing _aFiles for mod %ls", item.id.c_str());
        return false;
    }

    struct Entry {
        ModFileItem file;
        bool archived;
    };
    std::vector<Entry> entries;

    auto addFileObj = [&](const JVal& fObj) {
        if (fObj.type != JVal::Obj) return;
        ModFileItem mf;
        mf.name = fObj.wstr("_sFile");
        mf.url = fObj.wstr("_sDownloadUrl");
        mf.size = JU64(&fObj, "_nFilesize");
        if (!mf.name.empty() && !mf.url.empty()) {
            entries.push_back({std::move(mf), JBool(&fObj, "_bIsArchived", false)});
        }
    };

    if (files->type == JVal::Arr) {
        for (const JVal& fObj : files->arr) addFileObj(fObj);
    } else if (files->type == JVal::Obj) {
        for (const auto& kv : files->obj) addFileObj(kv.second);
    }

    std::stable_partition(entries.begin(), entries.end(), [](const Entry& e) { return !e.archived; });
    for (auto& e : entries) {
        out.push_back(std::move(e.file));
    }

    if (out.empty()) {
        err = T("err.not_found");
        LOGE(L"GetModFiles(GameBanana): no downloadable files for mod %ls", item.id.c_str());
        return false;
    }
    return true;
}

bool SearchNexus(const GameDef& g, const std::wstring& query, int page,
                 std::vector<ModSearchItem>& out, std::wstring& err) {
    if (!g.nexusDomain || !g.nexusDomain[0]) {
        err = T("err.not_found");
        LOGE(L"SearchMods(Nexus): nexusDomain missing for %ls", g.id ? g.id : L"?");
        return false;
    }

    std::wstring domain = g.nexusDomain;
    std::string domainUtf8 = WToUtf8(domain);
    std::string queryUtf8 = WToUtf8(TrimW(query));
    int offset = (page - 1) * 20;

    std::string gqQuery = "query { mods(filter: { gameDomainName: [{ value: \"" +
                          JsonEscapeUtf8(domainUtf8) + "\", op: EQUALS }]";
    if (!queryUtf8.empty()) {
        gqQuery += ", name: [{ value: \"" + JsonEscapeUtf8(JsonEscapeUtf8(queryUtf8)) + "\", op: WILDCARD }]";
    }
    if (!Cfg().showNsfw) {
        gqQuery += ", adultContent: [{ value: false, op: EQUALS }]";
    }
    gqQuery += " }, count: 20, offset: " + std::to_string(offset) +
               ") { nodes { modId name author summary thumbnailUrl pictureUrl adultContent endorsements downloads modCategory { name } game { domainName } } totalCount } }";

    std::string jsonBody = "{\"query\":\"" + JsonEscapeUtf8(gqQuery) + "\"}";
    std::wstring headers = L"Content-Type: application/json\r\nAccept: application/json\r\n";
    if (!Cfg().nexusApiKey.empty()) {
        headers += L"apikey: " + Cfg().nexusApiKey + L"\r\n";
    }

    std::string body;
    if (!HttpRequest(L"POST", L"https://api.nexusmods.com/v2/graphql", jsonBody, headers, body, err)) {
        return false;
    }

    JVal root;
    if (!ParseJson(body, root) || root.type != JVal::Obj) {
        err = L"Invalid JSON from Nexus Mods";
        LOGE(L"SearchMods(Nexus): %ls", err.c_str());
        return false;
    }

    const JVal* data = root.get("data");
    const JVal* mods = data ? data->get("mods") : nullptr;
    const JVal* nodes = mods ? mods->get("nodes") : nullptr;
    if (!nodes || nodes->type != JVal::Arr) {
        if (const JVal* errs = root.get("errors"); errs && errs->type == JVal::Arr && !errs->arr.empty()) {
            err = errs->arr[0].wstr("message");
            if (err.empty()) err = L"Nexus GraphQL error";
            LOGE(L"SearchMods(Nexus): %ls", err.c_str());
            return false;
        }
        return true;
    }

    for (const JVal& node : nodes->arr) {
        if (node.type != JVal::Obj) continue;
        std::wstring modId = JIdStr(&node, "modId");
        if (modId.empty()) continue;

        std::wstring nodeDomain;
        if (const JVal* gm = node.get("game")) nodeDomain = gm->wstr("domainName");
        if (nodeDomain.empty()) nodeDomain = domain;

        ModSearchItem item;
        item.src = ModSource::Nexus;
        item.id = nodeDomain + L"/" + modId;
        item.name = node.wstr("name");
        item.author = node.wstr("author");
        item.summary = node.wstr("summary");
        item.nsfw = JBool(&node, "adultContent", false);

        std::wstring thumb = node.wstr("thumbnailUrl");
        std::wstring pic = node.wstr("pictureUrl");
        item.thumbUrl = !thumb.empty() ? thumb : pic;
        if (!thumb.empty() && !pic.empty() && thumb != pic) {
            std::lock_guard<std::mutex> lock(g_thumbFallbackMtx);
            if (g_thumbFallbacks.size() > 4096) g_thumbFallbacks.clear();
            g_thumbFallbacks[thumb] = pic;
        }

        item.likes = JU64(&node, "endorsements");
        item.downloads = JU64(&node, "downloads");
        if (const JVal* cat = node.get("modCategory")) item.category = cat->wstr("name");
        item.url = L"https://www.nexusmods.com/" + nodeDomain + L"/mods/" + modId;
        out.push_back(std::move(item));
    }
    return true;
}

bool GetNexusFiles(const ModSearchItem& item, std::vector<ModFileItem>& out, std::wstring& err) {
    if (Cfg().nexusApiKey.empty()) {
        err = T("search.nexus_key_needed");
        LOGE(L"GetModFiles(Nexus): API key not configured");
        return false;
    }

    size_t slash = item.id.find(L'/');
    if (slash == std::wstring::npos || slash == 0 || slash + 1 >= item.id.size()) {
        err = T("err.invalid_name");
        LOGE(L"GetModFiles(Nexus): invalid item.id '%ls'", item.id.c_str());
        return false;
    }
    std::wstring domain = item.id.substr(0, slash);
    std::wstring modId = item.id.substr(slash + 1);

    std::wstring headers = L"Accept: application/json\r\napikey: " + Cfg().nexusApiKey + L"\r\n";
    std::wstring filesUrl = L"https://api.nexusmods.com/v1/games/" + UrlEncodeW(domain) +
                            L"/mods/" + UrlEncodeW(modId) + L"/files.json";

    std::string body;
    DWORD status = 0;
    if (!HttpRequest(L"GET", filesUrl, "", headers, body, err, &status)) {
        if (status == 403) {
            err = T("search.nexus_premium_needed");
            LOGE(L"GetModFiles(Nexus): HTTP 403 on files.json for %ls", item.id.c_str());
        }
        return false;
    }

    JVal root;
    if (!ParseJson(body, root) || root.type != JVal::Obj) {
        err = L"Invalid JSON from Nexus Mods";
        LOGE(L"GetModFiles(Nexus): %ls", err.c_str());
        return false;
    }

    const JVal* files = root.get("files");
    if (!files || files->type != JVal::Arr) {
        err = T("err.not_found");
        LOGE(L"GetModFiles(Nexus): files array missing for %ls", item.id.c_str());
        return false;
    }

    struct NxFile {
        std::wstring fileId;
        std::wstring name;
        ULONGLONG sizeBytes;
        ULONGLONG uploaded;
        bool isPrimary;
    };
    std::vector<NxFile> candidates;

    for (const JVal& f : files->arr) {
        if (f.type != JVal::Obj) continue;
        std::wstring catName = f.wstr("category_name");
        ULONGLONG catId = JU64(&f, "category_id");
        if (IEquals(catName, L"ARCHIVED") || catId == 6) continue;

        NxFile nf;
        nf.fileId = JIdStr(&f, "file_id");
        nf.name = f.wstr("file_name");
        if (nf.name.empty()) nf.name = f.wstr("name");
        ULONGLONG szBytes = JU64(&f, "size_in_bytes");
        if (szBytes == 0) szBytes = JU64(&f, "size_kb") * 1024ULL;
        nf.sizeBytes = szBytes;
        nf.uploaded = JU64(&f, "uploaded_timestamp");
        nf.isPrimary = JBool(&f, "is_primary", false);
        if (!nf.fileId.empty() && !nf.name.empty()) {
            candidates.push_back(std::move(nf));
        }
    }

    std::sort(candidates.begin(), candidates.end(), [](const NxFile& a, const NxFile& b) {
        if (a.isPrimary != b.isPrimary) return a.isPrimary > b.isPrimary;
        if (a.uploaded != b.uploaded) return a.uploaded > b.uploaded;
        return _wcstoui64(a.fileId.c_str(), nullptr, 10) > _wcstoui64(b.fileId.c_str(), nullptr, 10);
    });
    if (candidates.size() > 6) candidates.resize(6);

    for (const NxFile& nf : candidates) {
        std::wstring dlUrl = L"https://api.nexusmods.com/v1/games/" + UrlEncodeW(domain) +
                             L"/mods/" + UrlEncodeW(modId) + L"/files/" + UrlEncodeW(nf.fileId) +
                             L"/download_link.json";
        std::string dlBody;
        DWORD dlStatus = 0;
        std::wstring dlErr;
        if (!HttpRequest(L"GET", dlUrl, "", headers, dlBody, dlErr, &dlStatus)) {
            if (dlStatus == 403) {
                err = T("search.nexus_premium_needed");
                LOGE(L"GetModFiles(Nexus): HTTP 403 on download_link.json (Premium required) for %ls",
                     item.id.c_str());
                return false;
            }
            LOGW(L"GetModFiles(Nexus): download_link failed for %ls file %ls: %ls",
                 item.id.c_str(), nf.fileId.c_str(), dlErr.c_str());
            if (err.empty()) err = dlErr;
            continue;
        }

        JVal dlJson;
        if (ParseJson(dlBody, dlJson) && dlJson.type == JVal::Arr && !dlJson.arr.empty()) {
            std::wstring uri = dlJson.arr[0].wstr("URI");
            if (!uri.empty()) {
                out.push_back({nf.name, uri, nf.sizeBytes});
            }
        }
    }

    if (out.empty()) {
        if (err.empty()) err = T("err.not_found");
        LOGE(L"GetModFiles(Nexus): no download links available for %ls: %ls", item.id.c_str(), err.c_str());
        return false;
    }
    err.clear();
    return true;
}

bool SearchCurseForge(const GameDef& g, const std::wstring& query, int page,
                      std::vector<ModSearchItem>& out, std::wstring& err) {
    if (Cfg().curseforgeApiKey.empty()) {
        err = T("search.cf_key_needed");
        LOGE(L"SearchMods(CurseForge): API key not configured");
        return false;
    }
    if (g.curseforgeId <= 0) {
        err = T("err.not_found");
        LOGE(L"SearchMods(CurseForge): curseforgeId is 0 for %ls", g.id ? g.id : L"?");
        return false;
    }

    int index = (page - 1) * 20;
    std::wstring url = L"https://api.curseforge.com/v1/mods/search?gameId=" +
                       std::to_wstring(g.curseforgeId) +
                       L"&searchFilter=" + UrlEncodeW(TrimW(query)) +
                       L"&index=" + std::to_wstring(index) + L"&pageSize=20";
    std::wstring headers = L"Accept: application/json\r\nx-api-key: " + Cfg().curseforgeApiKey + L"\r\n";

    std::string body;
    if (!HttpRequest(L"GET", url, "", headers, body, err)) {
        return false;
    }

    JVal root;
    if (!ParseJson(body, root) || root.type != JVal::Obj) {
        err = L"Invalid JSON from CurseForge";
        LOGE(L"SearchMods(CurseForge): %ls", err.c_str());
        return false;
    }

    const JVal* data = root.get("data");
    if (!data || data->type != JVal::Arr) {
        return true;
    }

    for (const JVal& m : data->arr) {
        if (m.type != JVal::Obj) continue;
        ModSearchItem item;
        item.src = ModSource::CurseForge;
        item.id = JIdStr(&m, "id");
        item.name = m.wstr("name");
        item.summary = m.wstr("summary");
        item.downloads = JU64(&m, "downloadCount");
        item.likes = JU64(&m, "thumbsUpCount");

        if (const JVal* links = m.get("links")) item.url = links->wstr("websiteUrl");
        if (const JVal* logo = m.get("logo")) {
            item.thumbUrl = logo->wstr("thumbnailUrl");
            if (item.thumbUrl.empty()) item.thumbUrl = logo->wstr("url");
        }
        if (const JVal* authors = m.get("authors"); authors && authors->type == JVal::Arr && !authors->arr.empty()) {
            item.author = authors->arr[0].wstr("name");
        }
        if (const JVal* cats = m.get("categories"); cats && cats->type == JVal::Arr && !cats->arr.empty()) {
            item.category = cats->arr[0].wstr("name");
        }

        if (!item.id.empty() && !item.name.empty()) {
            out.push_back(std::move(item));
        }
    }
    return true;
}

bool GetCurseForgeFiles(const ModSearchItem& item, std::vector<ModFileItem>& out, std::wstring& err) {
    if (Cfg().curseforgeApiKey.empty()) {
        err = T("search.cf_key_needed");
        LOGE(L"GetModFiles(CurseForge): API key not configured");
        return false;
    }
    if (item.id.empty()) {
        err = T("err.invalid_name");
        LOGE(L"GetModFiles(CurseForge): empty mod id");
        return false;
    }

    std::wstring url = L"https://api.curseforge.com/v1/mods/" + UrlEncodeW(item.id) + L"/files?pageSize=20";
    std::wstring headers = L"Accept: application/json\r\nx-api-key: " + Cfg().curseforgeApiKey + L"\r\n";

    std::string body;
    if (!HttpRequest(L"GET", url, "", headers, body, err)) {
        return false;
    }

    JVal root;
    if (!ParseJson(body, root) || root.type != JVal::Obj) {
        err = L"Invalid JSON from CurseForge";
        LOGE(L"GetModFiles(CurseForge): %ls", err.c_str());
        return false;
    }

    const JVal* data = root.get("data");
    if (!data || data->type != JVal::Arr) {
        err = T("err.not_found");
        LOGE(L"GetModFiles(CurseForge): data missing for %ls", item.id.c_str());
        return false;
    }

    for (const JVal& f : data->arr) {
        if (f.type != JVal::Obj) continue;
        ModFileItem mf;
        mf.name = f.wstr("fileName");
        mf.url = f.wstr("downloadUrl");
        mf.size = JU64(&f, "fileLength");
        if (!mf.name.empty() && !mf.url.empty()) {
            out.push_back(std::move(mf));
        }
    }

    if (out.empty()) {
        err = T("err.not_found");
        LOGE(L"GetModFiles(CurseForge): no downloadable files for %ls", item.id.c_str());
        return false;
    }
    return true;
}

} // namespace

std::wstring LookupThumbFallbackUrl(const std::wstring& url) {
    if (url.empty()) return L"";
    std::lock_guard<std::mutex> lock(g_thumbFallbackMtx);
    auto it = g_thumbFallbacks.find(url);
    return (it != g_thumbFallbacks.end()) ? it->second : L"";
}

bool DownloadThumbImage(const std::wstring& url, const std::wstring& destPath, DWORD& outStatus, std::wstring& err) {
    outStatus = 0;
    err.clear();
    if (url.empty() || destPath.empty()) {
        err = L"Empty thumbnail URL or path";
        return false;
    }

    URL_COMPONENTS uc = {};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = {};
    wchar_t path[4096] = {};
    wchar_t extra[4096] = {};
    uc.lpszHostName = host;
    uc.dwHostNameLength = static_cast<DWORD>(sizeof(host) / sizeof(host[0]));
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = static_cast<DWORD>(sizeof(path) / sizeof(path[0]));
    uc.lpszExtraInfo = extra;
    uc.dwExtraInfoLength = static_cast<DWORD>(sizeof(extra) / sizeof(extra[0]));

    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) {
        err = L"Invalid URL: " + url;
        return false;
    }

    std::wstring hostStr(host, uc.dwHostNameLength);
    std::wstring fullPath = std::wstring(path, uc.dwUrlPathLength) + std::wstring(extra, uc.dwExtraInfoLength);
    if (fullPath.empty()) fullPath = L"/";

    std::wstring ua = L"YomiGameModLauncher/" YOMI_VERSION L" (+https://github.com/YomiHub-Project/Yomi-Game-Mode)";
    HINTERNET s = WinHttpOpen(ua.c_str(), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                              WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) {
        s = WinHttpOpen(ua.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    }
    if (!s) {
        err = L"WinHttpOpen failed (" + std::to_wstring(GetLastError()) + L")";
        return false;
    }

    DWORD proto = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3;
    if (!WinHttpSetOption(s, WINHTTP_OPTION_SECURE_PROTOCOLS, &proto, sizeof(proto))) {
        proto = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1;
        WinHttpSetOption(s, WINHTTP_OPTION_SECURE_PROTOCOLS, &proto, sizeof(proto));
    }
    WinHttpSetTimeouts(s, 10000, 15000, 20000, 30000);

    HINTERNET c = WinHttpConnect(s, hostStr.c_str(), uc.nPort, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", fullPath.c_str(), nullptr, WINHTTP_NO_REFERER,
                                         WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : nullptr;
    bool ok = false;
    std::wstring partPath = destPath + L".part";

    if (!r) {
        err = L"Connection failed (" + std::to_wstring(GetLastError()) + L")";
    } else {
        DWORD redir = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
        WinHttpSetOption(r, WINHTTP_OPTION_REDIRECT_POLICY, &redir, sizeof(redir));

        std::wstring headers = L"Accept: image/webp,image/png,image/jpeg,image/*;q=0.8,*/*;q=0.5\r\n";
        if (ContainsInsensitive(url, L"nexusmods.com")) {
            headers += L"Referer: https://www.nexusmods.com/\r\n";
        }

        if (!WinHttpSendRequest(r, headers.c_str(), static_cast<DWORD>(-1L), WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
            !WinHttpReceiveResponse(r, nullptr)) {
            err = L"Network error " + std::to_wstring(GetLastError());
        } else {
            DWORD status = 0;
            DWORD sz = sizeof(status);
            WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                nullptr, &status, &sz, nullptr);
            outStatus = status;

            if (status < 200 || status >= 300) {
                err = L"HTTP " + std::to_wstring(status);
            } else if (!EnsureDir(ParentOf(destPath))) {
                err = L"Cannot create thumbnail cache directory";
            } else {
                HANDLE hFile = CreateFileW(partPath.c_str(), GENERIC_WRITE, 0, nullptr,
                                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
                if (hFile == INVALID_HANDLE_VALUE) {
                    err = L"Cannot create temp thumbnail file (" + std::to_wstring(GetLastError()) + L")";
                } else {
                    char buf[65536];
                    size_t totalWritten = 0;
                    bool writeOk = true;
                    for (;;) {
                        DWORD avail = 0;
                        if (!WinHttpQueryDataAvailable(r, &avail)) {
                            err = L"Read error " + std::to_wstring(GetLastError());
                            writeOk = false;
                            break;
                        }
                        if (avail == 0) break;
                        DWORD toRead = (std::min<DWORD>)(avail, static_cast<DWORD>(sizeof(buf)));
                        DWORD rd = 0;
                        if (!WinHttpReadData(r, buf, toRead, &rd) || rd == 0) break;
                        if (totalWritten + rd > kMaxThumbBytes) {
                            err = L"Thumbnail exceeds 4 MB cap";
                            writeOk = false;
                            break;
                        }
                        DWORD written = 0;
                        if (!WriteFile(hFile, buf, rd, &written, nullptr) || written != rd) {
                            err = L"Write error " + std::to_wstring(GetLastError());
                            writeOk = false;
                            break;
                        }
                        totalWritten += rd;
                    }
                    CloseHandle(hFile);

                    if (writeOk && totalWritten > 0) {
                        if (MoveFileExW(partPath.c_str(), destPath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
                            ok = true;
                        } else {
                            err = L"MoveFileExW failed (" + std::to_wstring(GetLastError()) + L")";
                        }
                    } else if (writeOk && totalWritten == 0) {
                        err = L"Empty thumbnail response";
                    }
                    if (!ok) {
                        DeleteFileW(partPath.c_str());
                    }
                }
            }
        }
    }

    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return ok;
}

bool SearchMods(ModSource src, const GameDef& g, const std::wstring& query, int page,
                std::vector<ModSearchItem>& out, std::wstring& err) {
    out.clear();
    err.clear();
    if (page < 1) page = 1;

    if (!IsSourceEnabled(static_cast<int>(src))) {
        err = T("search.source_disabled");
        LOGW(L"SearchMods: source %ls is disabled", ModSourceKey(static_cast<int>(src)));
        return false;
    }

    bool ok = false;
    switch (src) {
    case ModSource::GameBanana:
        ok = SearchGameBanana(g, query, page, out, err);
        break;
    case ModSource::Nexus:
        ok = SearchNexus(g, query, page, out, err);
        break;
    case ModSource::CurseForge:
        ok = SearchCurseForge(g, query, page, out, err);
        break;
    case ModSource::ModDB:
    case ModSource::AyakaMods:
        return false;
    default:
        err = T("err.unknown");
        LOGE(L"SearchMods: unknown ModSource %d", static_cast<int>(src));
        return false;
    }

    if (ok && !Cfg().showNsfw) {
        out.erase(std::remove_if(out.begin(), out.end(),
                                 [](const ModSearchItem& m) { return m.nsfw; }),
                  out.end());
    }
    return ok;
}

bool GetModFiles(const ModSearchItem& item, std::vector<ModFileItem>& out, std::wstring& err) {
    out.clear();
    err.clear();

    switch (item.src) {
    case ModSource::GameBanana:
        return GetGameBananaFiles(item, out, err);
    case ModSource::Nexus:
        return GetNexusFiles(item, out, err);
    case ModSource::CurseForge:
        return GetCurseForgeFiles(item, out, err);
    case ModSource::ModDB:
        err = T("search.moddb_web_only");
        return false;
    case ModSource::AyakaMods:
        err.clear();
        return false;
    }
    err = T("err.unknown");
    LOGE(L"GetModFiles: unknown ModSource %d", static_cast<int>(item.src));
    return false;
}

std::wstring ModSearchWebUrl(ModSource src, const GameDef& g, const std::wstring& query) {
    std::wstring q = TrimW(query);
    std::wstring encQ = UrlEncodeW(q);

    switch (src) {
    case ModSource::GameBanana:
        if (g.gameBananaId > 0) {
            std::wstring gid = std::to_wstring(g.gameBananaId);
            if (!q.empty()) {
                return L"https://gamebanana.com/search?_sModelName=Mod&_idGameRow=" + gid +
                       L"&_sSearchString=" + encQ;
            }
            return L"https://gamebanana.com/mods/games/" + gid;
        } else {
            std::wstring gName = GameSearchName(g);
            std::wstring qFull = TrimW(gName.empty() ? q : (q.empty() ? gName : (gName + L" " + q)));
            return L"https://gamebanana.com/search?_sModelName=Mod&_sSearchString=" + UrlEncodeW(qFull);
        }

    case ModSource::Nexus:
        if (g.nexusDomain && g.nexusDomain[0]) {
            std::wstring dom = g.nexusDomain;
            if (!q.empty()) {
                return L"https://www.nexusmods.com/" + dom + L"/search/?gsearch=" + encQ + L"&gsearchtype=mods";
            }
            return L"https://www.nexusmods.com/" + dom + L"/mods/";
        }
        return L"https://www.nexusmods.com/search/?gsearch=" + encQ;

    case ModSource::ModDB: {
        std::wstring kw = GameSearchName(g);
        if (!q.empty()) {
            if (!kw.empty()) kw += L" ";
            kw += q;
        }
        return L"https://www.moddb.com/mods?filter=t&kw=" + UrlEncodeW(kw);
    }

    case ModSource::CurseForge:
        if (q.empty() && g.nameEn) {
            return L"https://www.curseforge.com/search?page=1&pageSize=20&sortBy=relevancy&class=mods&search=" +
                   UrlEncodeW(g.nameEn);
        }
        return L"https://www.curseforge.com/search?page=1&pageSize=20&sortBy=relevancy&class=mods&search=" + encQ;

    case ModSource::AyakaMods: {
        if (q.empty()) {
            return L"https://ayakamods.com/mods/";
        }
        std::wstring gName = GameSearchName(g);
        std::wstring qFull = TrimW(gName.empty() ? q : (gName + L" " + q));
        return L"https://ayakamods.com/search/?q=" + UrlEncodeW(qFull) + L"&t=resource&o=relevance";
    }
    }
    return L"https://gamebanana.com/";
}

bool DownloadAndInstallMod(const GameDef& g, const ModFileItem& f,
                         std::function<void(int, const std::wstring&)> progress,
                         std::wstring& err) {
    err.clear();
    auto report = [&](int pct, const std::wstring& text) {
        if (progress) progress(pct, text);
    };

    if (f.url.empty()) {
        err = T("err.not_found");
        LOGE(L"DownloadAndInstallMod: empty download URL for '%ls'", f.name.c_str());
        return false;
    }

    std::wstring tempRoot = TempDir();
    if (!EnsureDir(tempRoot)) {
        err = T("err.access_denied");
        LOGE(L"DownloadAndInstallMod: cannot create TempDir %ls", tempRoot.c_str());
        return false;
    }

    std::wstring dlDir = JoinPath(tempRoot, L"dl_" + std::to_wstring(GetTickCount64()));
    if (!EnsureDir(dlDir)) {
        err = T("err.access_denied");
        LOGE(L"DownloadAndInstallMod: cannot create temp dir %ls", dlDir.c_str());
        return false;
    }

    std::wstring safeName = SanitizeFileName(f.name);
    std::wstring tmpPath = JoinPath(dlDir, safeName);

    LOGI(L"Downloading online mod '%ls' from %ls", safeName.c_str(), f.url.c_str());
    report(0, T("search.downloading"));

    if (!HttpDownloadFile(f.url, tmpPath, err, [&](ULONGLONG done, ULONGLONG total) {
            ULONGLONG denom = total > 0 ? total : f.size;
            if (denom > 0) {
                int pct = static_cast<int>((std::min<ULONGLONG>)(80ULL, (done * 80ULL) / denom));
                report(pct, T("search.downloading"));
            }
        })) {
        if (err.empty()) err = T("err.network");
        LOGE(L"DownloadAndInstallMod: download failed (%ls): %ls", f.url.c_str(), err.c_str());
        DeleteDirRecursive(dlDir);
        return false;
    }

    report(85, T("search.installing"));
    bool ok = false;
    if (g.modType == ModType::Asset) {
        ok = ImportAssetMod(g, tmpPath, err);
    } else if (EndsWithI(tmpPath, L".pak")) {
        ok = ImportPakMod(g, tmpPath, err);
    } else {
        ok = ImportModArchive(g, tmpPath, err);
    }

    DeleteDirRecursive(dlDir);

    if (!ok) {
        if (err.empty()) err = T("err.extract_failed");
        LOGE(L"DownloadAndInstallMod: import failed for '%ls': %ls", safeName.c_str(), err.c_str());
        return false;
    }

    LOGI(L"Installed online mod '%ls' for game '%ls'", safeName.c_str(), g.id ? g.id : L"?");
    report(100, T("search.install_ok"));
    return true;
}

} // namespace yomi
