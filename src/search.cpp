// Yomi-Game Mod Launcher - online mod search & download (owner: Antigravity).
// Target: C++17, Win32 API only, Windows 7 SP1+ compatible, UTF-8 without BOM.
#include "core.h"
#include "json.h"

#include <winhttp.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <set>

namespace yomi {

struct GbCharCategory {
    int id = 0;
    std::wstring name;
    int count = 0;
};

namespace {

std::mutex g_thumbFallbackMtx;
std::map<std::wstring, std::wstring> g_thumbFallbacks;

std::mutex g_modFilesCacheMtx;
std::map<std::wstring, std::vector<ModFileItem>> g_thunderstoreFiles;
std::map<std::wstring, std::vector<ModFileItem>> g_spaceDockFiles;

std::mutex g_gbCharCatCacheMtx;
std::map<int, std::vector<GbCharCategory>> g_gbCharCatCache;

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
                 DWORD* outStatus = nullptr, size_t maxResponseBytes = kMaxResponseBytes) {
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
                if (outBody.size() + rd > maxResponseBytes) {
                    err = L"Response exceeds size cap";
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

bool SearchGameBanana(const GameDef& g, const std::wstring& query, int page, int sortOrder, int categoryId,
                      std::vector<ModSearchItem>& out, std::wstring& err) {
    std::wstring trimmed = TrimW(query);
    std::wstring pageStr = std::to_wstring(page);
    std::wstring url;
    const int gbId = g.gameBananaId > 0 ? g.gameBananaId : _wtoi(SearchCatalogGameKey(L"gamebanana", g.id).c_str());   // 0.0.9 catalog
    // sortOrder: 0 = LatestModified (IMM v4.8.9 default), 1 = Newest, 2 = best_match
    const wchar_t* gbIndexSort = (sortOrder == 1) ? L"Generic_Newest" : L"Generic_LatestModified";
    const wchar_t* gbSearchOrder = (sortOrder == 0 || sortOrder == 1) ? L"date" : L"best_match";
    bool usedSearchResults = false;
    if (gbId > 0) {
        std::wstring gidStr = std::to_wstring(gbId);
        if (!trimmed.empty()) {
            usedSearchResults = true;
            url = L"https://gamebanana.com/apiv11/Util/Search/Results?_sModelName=Mod&_sOrder=" +
                  std::wstring(gbSearchOrder) +
                  L"&_idGameRow=" + gidStr +
                  L"&_sSearchString=" + UrlEncodeW(trimmed) +
                  L"&_nPage=" + pageStr + L"&_nPerpage=20";
            if (categoryId > 0) {
                url += L"&_idCategoryRow=" + std::to_wstring(categoryId);
            }
        } else if (categoryId > 0) {
            url = L"https://gamebanana.com/apiv11/Mod/Index?_nPage=" + pageStr +
                  L"&_nPerpage=20&_aFilters[Generic_Category]=" + std::to_wstring(categoryId) +
                  L"&_sSort=" + gbIndexSort;
        } else {
            url = L"https://gamebanana.com/apiv11/Mod/Index?_nPage=" + pageStr +
                  L"&_nPerpage=20&_aFilters[Generic_Game]=" + gidStr +
                  L"&_sSort=" + gbIndexSort;
        }
    } else {
        std::wstring gName = GameSearchName(g);
        std::wstring qFull = TrimW(gName.empty() ? trimmed : (trimmed.empty() ? gName : (gName + L" " + trimmed)));
        if (!qFull.empty()) {
            usedSearchResults = true;
            url = L"https://gamebanana.com/apiv11/Util/Search/Results?_sModelName=Mod&_sOrder=" +
                  std::wstring(gbSearchOrder) +
                  L"&_sSearchString=" + UrlEncodeW(qFull) +
                  L"&_nPage=" + pageStr + L"&_nPerpage=20";
            if (categoryId > 0) {
                url += L"&_idCategoryRow=" + std::to_wstring(categoryId);
            }
        } else if (categoryId > 0) {
            url = L"https://gamebanana.com/apiv11/Mod/Index?_nPage=" + pageStr +
                  L"&_nPerpage=20&_aFilters[Generic_Category]=" + std::to_wstring(categoryId) +
                  L"&_sSort=" + gbIndexSort;
        } else {
            url = L"https://gamebanana.com/apiv11/Mod/Index?_nPage=" + pageStr +
                  L"&_nPerpage=20&_sSort=" + gbIndexSort;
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

    struct GbRow {
        ModSearchItem item;
        ULONGLONG sortTs = 0;
    };
    std::vector<GbRow> rows;
    rows.reserve(recs->arr.size());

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
            ULONGLONG modTs = JU64(&rec, "_tsDateModified");
            if (modTs == 0) modTs = JU64(&rec, "_tsDateAdded");
            rows.push_back({std::move(item), modTs});
        }
    }

    if (usedSearchResults && sortOrder == 0 && rows.size() > 1) {
        std::stable_sort(rows.begin(), rows.end(), [](const GbRow& a, const GbRow& b) {
            return a.sortTs > b.sortTs;
        });
    }
    for (auto& r : rows) {
        out.push_back(std::move(r.item));
    }
    return true;
}

bool FetchGbCategoriesArray(const std::wstring& url, JVal& outArr, std::wstring& err) {
    outArr = JVal{};
    std::string body;
    if (!HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, err)) {
        return false;
    }
    if (!ParseJson(body, outArr) || outArr.type != JVal::Arr) {
        err = L"Invalid JSON from GameBanana";
        LOGE(L"FetchGameBananaCharCategories(%ls): %ls", url.c_str(), err.c_str());
        return false;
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
    std::wstring domain = (g.nexusDomain && g.nexusDomain[0]) ? std::wstring(g.nexusDomain) : SearchCatalogGameKey(L"nexus", g.id);   // 0.0.9
    if (domain.empty()) {
        err = T("err.not_found");
        LOGE(L"SearchMods(Nexus): nexusDomain missing for %ls", g.id ? g.id : L"?");
        return false;
    }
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

bool GetNexusFilesInternal(const ModSearchItem& item, std::vector<ModFileItem>& out, std::wstring& err,
                           bool resolveDownloadLinks, std::vector<ModFileItem>* fallbackList = nullptr) {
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

    if (fallbackList) {
        fallbackList->clear();
        for (const NxFile& nf : candidates) {
            fallbackList->push_back({nf.name, item.url, nf.sizeBytes});
        }
    }
    if (!resolveDownloadLinks) {
        for (const NxFile& nf : candidates) {
            out.push_back({nf.name, item.url, nf.sizeBytes});
        }
        return !out.empty();
    }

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

bool GetNexusFiles(const ModSearchItem& item, std::vector<ModFileItem>& out, std::wstring& err) {
    return GetNexusFilesInternal(item, out, err, true, nullptr);
}

bool SearchCurseForge(const GameDef& g, const std::wstring& query, int page, int sortOrder,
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
    std::wstring sortParams;
    if (sortOrder == 0) sortParams = L"&sortField=3&sortOrder=desc";
    else if (sortOrder == 1) sortParams = L"&sortField=11&sortOrder=desc";
    std::wstring url = L"https://api.curseforge.com/v1/mods/search?gameId=" +
                       std::to_wstring(g.curseforgeId) +
                       L"&searchFilter=" + UrlEncodeW(TrimW(query)) +
                       sortParams +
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
        if (mf.url.empty() && !mf.name.empty()) mf.url = CurseForgeDirectUrl(JU64(&f, "id"), mf.name);   // 0.0.7 gist FaustVX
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

bool SearchModrinth(const GameDef& g, const std::wstring& query, int page, int sortOrder,
                    std::vector<ModSearchItem>& out, std::wstring& err) {
    std::wstring trimmed = TrimW(query);
    std::wstring mq = (g.modrinthQuery && g.modrinthQuery[0]) ? TrimW(g.modrinthQuery) : L"";
    std::wstring facets = L"[[\"project_type:mod\"]]";
    std::wstring qStr = trimmed;

    if (!mq.empty()) {
        if (mq.front() == L'[') {
            facets = mq;
        } else if (mq.find(L':') != std::wstring::npos) {
            if (IStartsWith(mq, L"project_type:")) {
                facets = L"[[\"" + mq + L"\"]]";
            } else {
                facets = L"[[\"project_type:mod\"],[\"" + mq + L"\"]]";
            }
        } else if (!IEquals(mq, L"minecraft") && !IEquals(mq, L"mod")) {
            qStr = TrimW(trimmed.empty() ? mq : (mq + L" " + trimmed));
        }
    } else if (trimmed.empty()) {
        qStr = GameSearchName(g);
    }

    int offset = (page - 1) * 20;
    const wchar_t* mrIndex = (sortOrder == 0) ? L"updated" : (sortOrder == 1 ? L"newest" : L"relevance");
    std::wstring url = L"https://api.modrinth.com/v2/search?query=" + UrlEncodeW(qStr) +
                       L"&facets=" + UrlEncodeW(facets) +
                       L"&index=" + mrIndex +
                       L"&limit=20&offset=" + std::to_wstring(offset);

    std::string body;
    if (!HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, err)) {
        return false;
    }

    JVal root;
    if (!ParseJson(body, root) || root.type != JVal::Obj) {
        err = L"Invalid JSON from Modrinth";
        LOGE(L"SearchMods(Modrinth): %ls", err.c_str());
        return false;
    }

    const JVal* hits = root.get("hits");
    if (!hits || hits->type != JVal::Arr) {
        return true;
    }

    for (const JVal& hit : hits->arr) {
        if (hit.type != JVal::Obj) continue;
        ModSearchItem item;
        item.src = ModSource::Modrinth;
        item.id = hit.wstr("project_id");
        std::wstring slug = hit.wstr("slug");
        if (item.id.empty()) item.id = slug;
        item.name = hit.wstr("title");
        if (item.name.empty()) item.name = slug;
        item.author = hit.wstr("author");
        item.summary = hit.wstr("description");
        item.thumbUrl = hit.wstr("icon_url");
        item.downloads = JU64(&hit, "downloads");
        item.likes = JU64(&hit, "follows");
        item.nsfw = JBool(&hit, "nsfw", false);

        std::wstring ptype = hit.wstr("project_type");
        if (ptype.empty()) ptype = L"mod";
        std::wstring pageSlug = !slug.empty() ? slug : item.id;
        if (!pageSlug.empty()) {
            item.url = L"https://modrinth.com/" + ptype + L"/" + pageSlug;
        }

        const JVal* cats = hit.get("display_categories");
        if (!cats || cats->type != JVal::Arr || cats->arr.empty()) cats = hit.get("categories");
        if (cats && cats->type == JVal::Arr) {
            int added = 0;
            for (const JVal& c : cats->arr) {
                if (c.type != JVal::Str || c.str.empty()) continue;
                if (!item.category.empty()) item.category += L", ";
                item.category += Utf8ToW(c.str);
                if (++added >= 3) break;
            }
        }

        if (!item.id.empty() && !item.name.empty()) {
            out.push_back(std::move(item));
        }
    }
    return true;
}

bool GetModrinthFiles(const ModSearchItem& item, std::vector<ModFileItem>& out, std::wstring& err) {
    if (item.id.empty()) {
        err = T("err.invalid_name");
        LOGE(L"GetModFiles(Modrinth): empty project id");
        return false;
    }

    std::wstring url = L"https://api.modrinth.com/v2/project/" + UrlEncodeW(item.id) + L"/version";
    std::string body;
    if (!HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, err)) {
        return false;
    }

    JVal root;
    if (!ParseJson(body, root) || root.type != JVal::Arr) {
        err = L"Invalid JSON from Modrinth";
        LOGE(L"GetModFiles(Modrinth): %ls", err.c_str());
        return false;
    }

    for (const JVal& ver : root.arr) {
        if (ver.type != JVal::Obj) continue;
        const JVal* files = ver.get("files");
        if (!files || files->type != JVal::Arr) continue;

        std::vector<ModFileItem> verFiles;
        for (const JVal& f : files->arr) {
            if (f.type != JVal::Obj) continue;
            ModFileItem mf;
            mf.name = f.wstr("filename");
            mf.url = f.wstr("url");
            mf.size = JU64(&f, "size");
            if (!mf.name.empty() && !mf.url.empty()) {
                if (JBool(&f, "primary", false)) {
                    verFiles.insert(verFiles.begin(), std::move(mf));
                } else {
                    verFiles.push_back(std::move(mf));
                }
            }
        }
        for (auto& mf : verFiles) {
            out.push_back(std::move(mf));
            if (out.size() >= 20) break;
        }
        if (out.size() >= 20) break;
    }

    if (out.empty()) {
        err = T("err.not_found");
        LOGE(L"GetModFiles(Modrinth): no downloadable files for %ls", item.id.c_str());
        return false;
    }
    return true;
}

bool LoadThunderstorePackageJson(const std::wstring& comm, std::string& body, std::wstring& err) {
    body.clear();
    if (comm.empty()) {
        err = T("err.not_found");
        return false;
    }

    std::wstring tempRoot = TempDir();
    std::wstring cachePath = JoinPath(tempRoot, L"thunderstore_" + SanitizeFileName(comm) + L".json");

    WIN32_FILE_ATTRIBUTE_DATA fad{};
    bool useCache = false;
    if (GetFileAttributesExW(cachePath.c_str(), GetFileExInfoStandard, &fad) &&
        !(fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
        (fad.nFileSizeHigh > 0 || fad.nFileSizeLow > 0)) {
        FILETIME nowFt{};
        GetSystemTimeAsFileTime(&nowFt);
        ULARGE_INTEGER nowUi{}, fileUi{};
        nowUi.LowPart = nowFt.dwLowDateTime;
        nowUi.HighPart = nowFt.dwHighDateTime;
        fileUi.LowPart = fad.ftLastWriteTime.dwLowDateTime;
        fileUi.HighPart = fad.ftLastWriteTime.dwHighDateTime;
        if (nowUi.QuadPart >= fileUi.QuadPart &&
            (nowUi.QuadPart - fileUi.QuadPart) < 10ULL * 60ULL * 10000000ULL) {
            useCache = true;
        }
    }

    if (useCache && ReadFileBytes(cachePath, body) && !body.empty()) {
        return true;
    }
    body.clear();

    std::wstring url = L"https://thunderstore.io/c/" + UrlEncodeW(comm) + L"/api/v1/package/";
    if (!HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, err, nullptr, 64u * 1024u * 1024u)) {
        return false;
    }

    if (!body.empty() && EnsureDir(tempRoot)) {
        std::wstring partPath = cachePath + L".part";
        if (WriteFileBytes(partPath, body)) {
            if (!MoveFileExW(partPath.c_str(), cachePath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
                DeleteFileW(partPath.c_str());
            }
        }
    }
    return true;
}

bool SearchThunderstore(const GameDef& g, const std::wstring& query, int page,
                        std::vector<ModSearchItem>& out, std::wstring& err) {
    if (!g.thunderstoreCommunity || !g.thunderstoreCommunity[0]) {
        err = T("err.not_found");
        LOGE(L"SearchMods(Thunderstore): thunderstoreCommunity missing for %ls", g.id ? g.id : L"?");
        return false;
    }

    std::wstring comm = TrimW(g.thunderstoreCommunity);
    std::string body;
    if (!LoadThunderstorePackageJson(comm, body, err)) {
        return false;
    }

    JVal root;
    if (!ParseJson(body, root) || root.type != JVal::Arr) {
        err = L"Invalid JSON from Thunderstore";
        LOGE(L"SearchMods(Thunderstore): %ls", err.c_str());
        return false;
    }

    std::wstring trimmed = TrimW(query);
    struct TsMatch {
        ModSearchItem item;
        ModFileItem latestFile;
        bool exactOrPrefix = false;
    };
    std::vector<TsMatch> matches;

    for (const JVal& pkg : root.arr) {
        if (pkg.type != JVal::Obj) continue;
        bool nsfw = JBool(&pkg, "has_nsfw_content", false);
        if (nsfw && !Cfg().showNsfw) continue;

        std::wstring name = pkg.wstr("name");
        std::wstring fullName = pkg.wstr("full_name");
        std::wstring owner = pkg.wstr("owner");
        if (name.empty() && fullName.empty()) continue;
        if (name.empty()) name = fullName;
        if (fullName.empty()) fullName = owner.empty() ? name : (owner + L"-" + name);

        const JVal* versions = pkg.get("versions");
        const JVal* v0 = (versions && versions->type == JVal::Arr && !versions->arr.empty() &&
                          versions->arr[0].type == JVal::Obj) ? &versions->arr[0] : nullptr;

        std::wstring desc = v0 ? v0->wstr("description") : L"";
        std::wstring catsJoined;
        if (const JVal* cats = pkg.get("categories"); cats && cats->type == JVal::Arr) {
            int added = 0;
            for (const JVal& c : cats->arr) {
                if (c.type != JVal::Str || c.str.empty()) continue;
                if (!catsJoined.empty()) catsJoined += L", ";
                catsJoined += Utf8ToW(c.str);
                if (++added >= 3) break;
            }
        }

        if (!trimmed.empty()) {
            bool hit = ContainsInsensitive(name, trimmed) ||
                       ContainsInsensitive(fullName, trimmed) ||
                       ContainsInsensitive(owner, trimmed) ||
                       ContainsInsensitive(desc, trimmed) ||
                       ContainsInsensitive(catsJoined, trimmed);
            if (!hit) continue;
        }

        ULONGLONG totalDl = 0;
        if (versions && versions->type == JVal::Arr) {
            for (const JVal& v : versions->arr) {
                if (v.type == JVal::Obj) totalDl += JU64(&v, "downloads");
            }
        }

        ModSearchItem item;
        item.src = ModSource::Thunderstore;
        item.id = comm + L"/" + fullName;
        item.name = name;
        item.author = owner;
        item.url = pkg.wstr("package_url");
        if (item.url.empty() && !owner.empty()) {
            item.url = L"https://thunderstore.io/c/" + UrlEncodeW(comm) + L"/p/" +
                       UrlEncodeW(owner) + L"/" + UrlEncodeW(name) + L"/";
        }
        item.thumbUrl = v0 ? v0->wstr("icon") : L"";
        item.summary = desc;
        item.category = catsJoined;
        item.likes = JU64(&pkg, "rating_score");
        item.downloads = totalDl;
        item.nsfw = nsfw;

        ModFileItem mf;
        if (v0) {
            mf.url = v0->wstr("download_url");
            std::wstring verFull = v0->wstr("full_name");
            if (verFull.empty()) {
                std::wstring verNum = v0->wstr("version_number");
                verFull = verNum.empty() ? fullName : (fullName + L"-" + verNum);
            }
            mf.name = SanitizeFileName(verFull) + L".zip";
            mf.size = JU64(v0, "file_size");
        }

        bool pref = !trimmed.empty() && IStartsWith(name, trimmed);
        matches.push_back({std::move(item), std::move(mf), pref});
    }

    std::sort(matches.begin(), matches.end(), [](const TsMatch& a, const TsMatch& b) {
        if (a.exactOrPrefix != b.exactOrPrefix) return a.exactOrPrefix > b.exactOrPrefix;
        if (a.item.downloads != b.item.downloads) return a.item.downloads > b.item.downloads;
        return a.item.likes > b.item.likes;
    });

    {
        std::lock_guard<std::mutex> lock(g_modFilesCacheMtx);
        if (g_thunderstoreFiles.size() > 4096) g_thunderstoreFiles.clear();
        for (const auto& m : matches) {
            if (!m.latestFile.url.empty()) {
                g_thunderstoreFiles[m.item.id] = {m.latestFile};
            }
        }
    }

    size_t start = static_cast<size_t>((page - 1) * 20);
    if (start < matches.size()) {
        size_t end = (std::min)(matches.size(), start + 20u);
        for (size_t i = start; i < end; ++i) {
            out.push_back(std::move(matches[i].item));
        }
    }
    return true;
}

bool GetThunderstoreFiles(const ModSearchItem& item, std::vector<ModFileItem>& out, std::wstring& err) {
    if (item.id.empty()) {
        err = T("err.invalid_name");
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(g_modFilesCacheMtx);
        auto it = g_thunderstoreFiles.find(item.id);
        if (it != g_thunderstoreFiles.end() && !it->second.empty()) {
            out = it->second;
            return true;
        }
    }

    size_t slash = item.id.find(L'/');
    if (slash == std::wstring::npos || slash == 0 || slash + 1 >= item.id.size()) {
        err = T("err.not_found");
        return false;
    }
    std::wstring comm = item.id.substr(0, slash);
    std::wstring fullName = item.id.substr(slash + 1);

    std::string body;
    if (!LoadThunderstorePackageJson(comm, body, err)) {
        return false;
    }

    JVal root;
    if (!ParseJson(body, root) || root.type != JVal::Arr) {
        err = L"Invalid JSON from Thunderstore";
        return false;
    }

    for (const JVal& pkg : root.arr) {
        if (pkg.type != JVal::Obj) continue;
        if (!IEquals(pkg.wstr("full_name"), fullName)) continue;
        const JVal* versions = pkg.get("versions");
        if (versions && versions->type == JVal::Arr && !versions->arr.empty() &&
            versions->arr[0].type == JVal::Obj) {
            const JVal& v0 = versions->arr[0];
            ModFileItem mf;
            mf.url = v0.wstr("download_url");
            std::wstring verFull = v0.wstr("full_name");
            if (verFull.empty()) verFull = fullName;
            mf.name = SanitizeFileName(verFull) + L".zip";
            mf.size = JU64(&v0, "file_size");
            if (!mf.url.empty()) {
                out.push_back(std::move(mf));
                return true;
            }
        }
        break;
    }

    err = T("err.not_found");
    LOGE(L"GetModFiles(Thunderstore): no download_url for %ls", item.id.c_str());
    return false;
}

std::wstring FixSpaceDockUrl(const std::wstring& u) {
    if (u.empty()) return L"";
    if (u.front() == L'/') return L"https://spacedock.info" + u;
    return u;
}

bool SearchSpaceDock(const GameDef& g, const std::wstring& query, int page,
                     std::vector<ModSearchItem>& out, std::wstring& err) {
    std::wstring trimmed = TrimW(query);
    if (trimmed.empty()) {
        // SpaceDock search/mod?query= works best with a keyword or empty string
        trimmed = GameSearchName(g);
        if (IEquals(trimmed, L"Kerbal Space Program")) trimmed.clear();
    }
    std::wstring url = L"https://spacedock.info/api/search/mod?query=" + UrlEncodeW(trimmed) +
                       L"&page=" + std::to_wstring(page);

    std::string body;
    if (!HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, err)) {
        return false;
    }

    JVal root;
    if (!ParseJson(body, root)) {
        err = L"Invalid JSON from SpaceDock";
        LOGE(L"SearchMods(SpaceDock): %ls", err.c_str());
        return false;
    }

    const JVal* arr = nullptr;
    if (root.type == JVal::Arr) {
        arr = &root;
    } else if (root.type == JVal::Obj) {
        arr = root.get("result");
        if (!arr) arr = root.get("mods");
        if (!arr) arr = root.get("data");
    }
    if (!arr || arr->type != JVal::Arr) {
        return true;
    }

    for (const JVal& m : arr->arr) {
        if (m.type != JVal::Obj) continue;
        ModSearchItem item;
        item.src = ModSource::SpaceDock;
        item.id = JIdStr(&m, "id");
        item.name = m.wstr("name");
        item.author = m.wstr("author");
        item.summary = m.wstr("short_description");
        if (item.summary.empty()) item.summary = m.wstr("description");
        item.downloads = JU64(&m, "downloads");
        item.likes = JU64(&m, "followers");
        item.url = FixSpaceDockUrl(m.wstr("url"));
        if (item.url.empty() && !item.id.empty()) {
            item.url = L"https://spacedock.info/mod/" + item.id;
        }
        item.thumbUrl = FixSpaceDockUrl(m.wstr("background"));
        if (item.thumbUrl.empty()) item.thumbUrl = FixSpaceDockUrl(m.wstr("background_thumb"));
        item.category = m.wstr("game_name");
        item.nsfw = JBool(&m, "nsfw", false);

        if (const JVal* versions = m.get("versions"); versions && versions->type == JVal::Arr && !versions->arr.empty()) {
            std::vector<ModFileItem> cached;
            for (const JVal& v : versions->arr) {
                if (v.type != JVal::Obj) continue;
                std::wstring fver = v.wstr("friendly_version");
                std::wstring dlPath = v.wstr("download_path");
                if (dlPath.empty() && !item.id.empty() && !fver.empty()) {
                    dlPath = L"/mod/" + item.id + L"/download/" + UrlEncodeW(fver);
                }
                ModFileItem mf;
                mf.url = FixSpaceDockUrl(dlPath);
                std::wstring baseName = !item.name.empty() ? item.name : (L"mod_" + item.id);
                mf.name = SanitizeFileName(fver.empty() ? baseName : (baseName + L"-" + fver)) + L".zip";
                mf.size = JU64(&v, "file_size");
                if (!mf.url.empty()) cached.push_back(std::move(mf));
            }
            if (!cached.empty() && !item.id.empty()) {
                std::lock_guard<std::mutex> lock(g_modFilesCacheMtx);
                if (g_spaceDockFiles.size() > 4096) g_spaceDockFiles.clear();
                g_spaceDockFiles[item.id] = std::move(cached);
            }
        }

        if (!item.id.empty() && !item.name.empty()) {
            out.push_back(std::move(item));
            if (out.size() >= 20) break;
        }
    }
    return true;
}

bool GetSpaceDockFiles(const ModSearchItem& item, std::vector<ModFileItem>& out, std::wstring& err) {
    if (item.id.empty()) {
        err = T("err.invalid_name");
        return false;
    }

    std::wstring url = L"https://spacedock.info/api/mod/" + UrlEncodeW(item.id);
    std::string body;
    std::wstring reqErr;
    if (HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, reqErr)) {
        JVal root;
        if (ParseJson(body, root) && root.type == JVal::Obj) {
            if (const JVal* versions = root.get("versions"); versions && versions->type == JVal::Arr) {
                for (const JVal& v : versions->arr) {
                    if (v.type != JVal::Obj) continue;
                    std::wstring fver = v.wstr("friendly_version");
                    std::wstring dlPath = v.wstr("download_path");
                    if (dlPath.empty() && !fver.empty()) {
                        dlPath = L"/mod/" + item.id + L"/download/" + UrlEncodeW(fver);
                    }
                    ModFileItem mf;
                    mf.url = FixSpaceDockUrl(dlPath);
                    std::wstring baseName = !item.name.empty() ? item.name : (L"mod_" + item.id);
                    mf.name = SanitizeFileName(fver.empty() ? baseName : (baseName + L"-" + fver)) + L".zip";
                    mf.size = JU64(&v, "file_size");
                    if (!mf.url.empty()) {
                        out.push_back(std::move(mf));
                        if (out.size() >= 20) break;
                    }
                }
            }
        }
    }

    if (out.empty()) {
        std::lock_guard<std::mutex> lock(g_modFilesCacheMtx);
        auto it = g_spaceDockFiles.find(item.id);
        if (it != g_spaceDockFiles.end()) {
            out = it->second;
        }
    }

    if (out.empty()) {
        err = reqErr.empty() ? T("err.not_found") : reqErr;
        LOGE(L"GetModFiles(SpaceDock): no downloadable files for %ls", item.id.c_str());
        return false;
    }
    return true;
}

bool SearchModWorkshop(const GameDef& g, const std::wstring& query, int page,
                       std::vector<ModSearchItem>& out, std::wstring& err) {
    std::wstring trimmed = TrimW(query);
    // 0.0.5 QA fix #4 (Claude integration): site-wide source -> always include the game name, else "car" returns other games' mods
    std::wstring gname = GameSearchName(g);
    std::wstring qStr = trimmed.empty() ? gname : (gname.empty() ? trimmed : gname + L" " + trimmed);
    std::wstring url = L"https://api.modworkshop.net/mods?query=" + UrlEncodeW(qStr) +
                       L"&page=" + std::to_wstring(page);

    std::string body;
    if (!HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, err)) {
        return false;
    }

    JVal root;
    if (!ParseJson(body, root)) {
        err = L"Invalid JSON from ModWorkshop";
        LOGE(L"SearchMods(ModWorkshop): %ls", err.c_str());
        return false;
    }

    const JVal* arr = nullptr;
    if (root.type == JVal::Arr) {
        arr = &root;
    } else if (root.type == JVal::Obj) {
        arr = root.get("data");
        if (!arr) arr = root.get("mods");
    }
    if (!arr || arr->type != JVal::Arr) {
        return true;
    }

    for (const JVal& m : arr->arr) {
        if (m.type != JVal::Obj) continue;
        ModSearchItem item;
        item.src = ModSource::ModWorkshop;
        item.id = JIdStr(&m, "id");
        item.name = m.wstr("name");
        if (item.name.empty()) item.name = m.wstr("title");
        item.summary = m.wstr("short_description");
        if (item.summary.empty()) item.summary = m.wstr("description");

        if (const JVal* u = m.get("user")) item.author = u->wstr("name");
        if (item.author.empty()) item.author = m.wstr("author");

        if (const JVal* c = m.get("category")) item.category = c->wstr("name");
        if (item.category.empty()) {
            if (const JVal* gm = m.get("game")) item.category = gm->wstr("name");
        }

        item.downloads = JU64(&m, "downloads");
        if (!item.downloads) item.downloads = JU64(&m, "download_count");
        item.likes = JU64(&m, "likes");
        if (!item.likes) item.likes = JU64(&m, "like_count");
        item.views = JU64(&m, "views");
        if (!item.views) item.views = JU64(&m, "view_count");
        item.nsfw = JBool(&m, "nsfw", false) || JBool(&m, "is_nsfw", false);

        item.thumbUrl = m.wstr("thumbnail");
        if (item.thumbUrl.empty()) item.thumbUrl = m.wstr("thumb_url");
        if (!item.thumbUrl.empty() && item.thumbUrl.front() == L'/') {
            item.thumbUrl = L"https://modworkshop.net" + item.thumbUrl;
        }

        item.url = m.wstr("url");
        if (!item.url.empty() && item.url.front() == L'/') {
            item.url = L"https://modworkshop.net" + item.url;
        }
        if (item.url.empty() && !item.id.empty()) {
            item.url = L"https://modworkshop.net/mod/" + item.id;
        }

        if (!item.id.empty() && !item.name.empty()) {
            out.push_back(std::move(item));
            if (out.size() >= 20) break;
        }
    }
    return true;
}

bool GetModWorkshopFiles(const ModSearchItem& item, std::vector<ModFileItem>& out, std::wstring& err) {
    if (item.id.empty()) {
        err = T("err.invalid_name");
        LOGE(L"GetModFiles(ModWorkshop): empty mod id");
        return false;
    }

    std::wstring url = L"https://api.modworkshop.net/mods/" + UrlEncodeW(item.id) + L"/files";
    std::string body;
    if (!HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, err)) {
        return false;
    }

    JVal root;
    if (!ParseJson(body, root)) {
        err = L"Invalid JSON from ModWorkshop";
        LOGE(L"GetModFiles(ModWorkshop): %ls", err.c_str());
        return false;
    }

    const JVal* arr = nullptr;
    if (root.type == JVal::Arr) {
        arr = &root;
    } else if (root.type == JVal::Obj) {
        arr = root.get("data");
        if (!arr) arr = root.get("files");
    }
    if (!arr || arr->type != JVal::Arr) {
        err = T("err.not_found");
        return false;
    }

    for (const JVal& f : arr->arr) {
        if (f.type != JVal::Obj) continue;
        std::wstring fid = JIdStr(&f, "id");
        ModFileItem mf;
        mf.name = f.wstr("name");
        if (mf.name.empty()) mf.name = f.wstr("file_name");
        if (mf.name.empty()) mf.name = f.wstr("filename");
        mf.url = f.wstr("download_url");
        if (mf.url.empty()) mf.url = f.wstr("url");
        if (mf.url.empty() && !fid.empty()) {
            mf.url = L"https://api.modworkshop.net/files/" + UrlEncodeW(fid) + L"/download";
        }
        if (!mf.url.empty() && mf.url.front() == L'/') {
            mf.url = L"https://api.modworkshop.net" + mf.url;
        }
        mf.size = JU64(&f, "file_size");
        if (!mf.size) mf.size = JU64(&f, "size");
        if (mf.name.empty() && !fid.empty()) {
            mf.name = L"mod_" + fid + L".zip";
        }
        if (!mf.name.empty() && !mf.url.empty()) {
            out.push_back(std::move(mf));
        }
    }

    if (out.empty()) {
        err = T("err.not_found");
        LOGE(L"GetModFiles(ModWorkshop): no downloadable files for %ls", item.id.c_str());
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

bool FetchGameBananaCharCategories(const GameDef& g, std::vector<GbCharCategory>& out, std::wstring& err) {
    out.clear();
    err.clear();

    const int gbId = g.gameBananaId > 0 ? g.gameBananaId : _wtoi(SearchCatalogGameKey(L"gamebanana", g.id).c_str());
    if (gbId <= 0) {
        return true;
    }

    {
        std::lock_guard<std::mutex> lock(g_gbCharCatCacheMtx);
        auto it = g_gbCharCatCache.find(gbId);
        if (it != g_gbCharCatCache.end()) {
            out = it->second;
            return true;
        }
    }

    std::wstring topUrl = L"https://gamebanana.com/apiv11/Mod/Categories?_idGameRow=" +
                          std::to_wstring(gbId) + L"&_sSort=a_to_z&_bShowEmpty=true";
    JVal topArr;
    if (!FetchGbCategoriesArray(topUrl, topArr, err)) {
        return false;
    }

    int bestRootId = 0;
    int bestRank = 99;
    for (const JVal& entry : topArr.arr) {
        if (entry.type != JVal::Obj || JBool(&entry, "_bIsObsolete", false)) continue;
        int id = static_cast<int>(JU64(&entry, "_idRow"));
        if (id <= 0) continue;
        std::wstring name = TrimW(entry.wstr("_sName"));
        int rank = 99;
        if (IEquals(name, L"Character Skins")) rank = 1;
        else if (IEquals(name, L"Skins")) rank = 2;
        else if (IEquals(name, L"Agents") || IEquals(name, L"Resonators")) rank = 3;
        else if (id == 30305) rank = 4;

        if (rank < bestRank) {
            bestRank = rank;
            bestRootId = id;
        }
    }

    if (bestRootId <= 0) {
        std::lock_guard<std::mutex> lock(g_gbCharCatCacheMtx);
        g_gbCharCatCache[gbId] = {};
        return true;
    }

    std::wstring rootUrl = L"https://gamebanana.com/apiv11/Mod/Categories?_idCategoryRow=" +
                           std::to_wstring(bestRootId) + L"&_sSort=a_to_z&_bShowEmpty=true";
    JVal rootArr;
    if (!FetchGbCategoriesArray(rootUrl, rootArr, err)) {
        return false;
    }

    std::vector<GbCharCategory> items;
    std::set<int> seenIds;
    bool allSubOk = true;

    auto readItemCount = [](const JVal& obj) -> int {
        int c = static_cast<int>(JU64(&obj, "_nItemCount"));
        if (c == 0) c = static_cast<int>(JU64(&obj, "_nRecordCount"));
        return c;
    };

    for (const JVal& entry : rootArr.arr) {
        if (entry.type != JVal::Obj || JBool(&entry, "_bIsObsolete", false)) continue;
        int entryId = static_cast<int>(JU64(&entry, "_idRow"));
        std::wstring entryName = TrimW(entry.wstr("_sName"));
        if (entryId <= 0 || entryName.empty()) continue;

        int subCatCount = static_cast<int>(JU64(&entry, "_nCategoryCount"));
        if (subCatCount > 0) {
            std::wstring subUrl = L"https://gamebanana.com/apiv11/Mod/Categories?_idCategoryRow=" +
                                  std::to_wstring(entryId) + L"&_sSort=a_to_z&_bShowEmpty=true";
            JVal subArr;
            std::wstring subErr;
            if (!FetchGbCategoriesArray(subUrl, subArr, subErr)) {
                allSubOk = false;
                LOGW(L"FetchGameBananaCharCategories sub-category %d (%ls) failed: %ls",
                     entryId, entryName.c_str(), subErr.c_str());
                continue;
            }
            for (const JVal& sub : subArr.arr) {
                if (sub.type != JVal::Obj || JBool(&sub, "_bIsObsolete", false)) continue;
                int cid = static_cast<int>(JU64(&sub, "_idRow"));
                std::wstring cname = TrimW(sub.wstr("_sName"));
                if (cid <= 0 || cname.empty()) continue;
                if (seenIds.insert(cid).second) {
                    items.push_back({cid, std::move(cname), readItemCount(sub)});
                }
            }
        } else {
            if (seenIds.insert(entryId).second) {
                items.push_back({entryId, std::move(entryName), readItemCount(entry)});
            }
        }
    }

    std::sort(items.begin(), items.end(), [](const GbCharCategory& a, const GbCharCategory& b) {
        int cmp = CompareStringW(LOCALE_INVARIANT, NORM_IGNORECASE,
                                 a.name.c_str(), -1, b.name.c_str(), -1);
        if (cmp == CSTR_LESS_THAN) return true;
        if (cmp == CSTR_GREATER_THAN) return false;
        return a.id < b.id;
    });

    if (allSubOk) {
        std::lock_guard<std::mutex> lock(g_gbCharCatCacheMtx);
        g_gbCharCatCache[gbId] = items;
    }
    out = std::move(items);
    return true;
}

bool SearchModsWithCategory(ModSource src, const GameDef& g, const std::wstring& query, int page, int sortOrder,
                            int categoryId, std::vector<ModSearchItem>& out, std::wstring& err) {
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
        ok = SearchGameBanana(g, query, page, sortOrder, categoryId, out, err);
        break;
    case ModSource::Nexus:
        ok = SearchNexus(g, query, page, out, err);
        break;
    case ModSource::CurseForge:
        ok = SearchCurseForge(g, query, page, sortOrder, out, err);
        break;
    case ModSource::Modrinth:
        ok = SearchModrinth(g, query, page, sortOrder, out, err);
        break;
    case ModSource::Thunderstore:
        ok = SearchThunderstore(g, query, page, out, err);
        break;
    case ModSource::SpaceDock:
        ok = SearchSpaceDock(g, query, page, out, err);
        break;
    case ModSource::ModWorkshop:
        ok = SearchModWorkshop(g, query, page, out, err);
        break;
    case ModSource::AyakaMods:
        if (!Cfg().showNsfw) {
            err = T("search.source_disabled");
            return false;
        }
        return false;
    case ModSource::ModDB:
    case ModSource::SteamWorkshop:
    case ModSource::Gta5Mods:
    case ModSource::ModTheSims:
    case ModSource::PlanetMinecraft:
    case ModSource::FlightsimTo:
    case ModSource::RuneForge:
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

bool SearchModsSorted(ModSource src, const GameDef& g, const std::wstring& query, int page, int sortOrder,
                      std::vector<ModSearchItem>& out, std::wstring& err) {
    return SearchModsWithCategory(src, g, query, page, sortOrder, 0, out, err);
}

bool SearchMods(ModSource src, const GameDef& g, const std::wstring& query, int page,
                std::vector<ModSearchItem>& out, std::wstring& err) {
    return SearchModsWithCategory(src, g, query, page, 0, 0, out, err);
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
    case ModSource::Modrinth:
        return GetModrinthFiles(item, out, err);
    case ModSource::Thunderstore:
        return GetThunderstoreFiles(item, out, err);
    case ModSource::SpaceDock:
        return GetSpaceDockFiles(item, out, err);
    case ModSource::ModWorkshop:
        return GetModWorkshopFiles(item, out, err);
    case ModSource::ModDB:
        err = T("search.moddb_web_only");
        return false;
    case ModSource::AyakaMods:
        err.clear();
        return false;
    case ModSource::SteamWorkshop:
    case ModSource::Gta5Mods:
    case ModSource::ModTheSims:
    case ModSource::PlanetMinecraft:
    case ModSource::FlightsimTo:
    case ModSource::RuneForge:
        err = TT("search.web_only",
                 L"Nguồn này chỉ hỗ trợ tìm kiếm trên trình duyệt.",
                 L"This source only supports web browser search.");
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
        if (const int gbWeb = g.gameBananaId > 0 ? g.gameBananaId : _wtoi(SearchCatalogGameKey(L"gamebanana", g.id).c_str()); gbWeb > 0) {   // 0.0.9
            std::wstring gid = std::to_wstring(gbWeb);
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

    case ModSource::Modrinth:
        if (q.empty()) {
            return L"https://modrinth.com/mods";
        }
        return L"https://modrinth.com/mods?q=" + encQ;

    case ModSource::Thunderstore:
        if (g.thunderstoreCommunity && g.thunderstoreCommunity[0]) {
            std::wstring base = L"https://thunderstore.io/c/" + UrlEncodeW(g.thunderstoreCommunity) + L"/";
            return q.empty() ? base : (base + L"?q=" + encQ);
        }
        return L"https://thunderstore.io/";

    case ModSource::SteamWorkshop:
        if (g.workshopAppId > 0) {
            return L"https://steamcommunity.com/workshop/browse/?appid=" +
                   std::to_wstring(g.workshopAppId) + L"&searchtext=" + encQ;
        } else {
            std::wstring gName = GameSearchName(g);
            std::wstring qFull = TrimW(gName.empty() ? q : (q.empty() ? gName : (gName + L" " + q)));
            return L"https://steamcommunity.com/workshop/browse/?searchtext=" + UrlEncodeW(qFull);
        }

    case ModSource::Gta5Mods:
        if (q.empty()) return L"https://www.gta5-mods.com/";
        return L"https://www.gta5-mods.com/search/" + encQ;

    case ModSource::ModTheSims:
        if (q.empty()) return L"https://modthesims.info/downloads/";
        return L"https://modthesims.info/downloads/?q=" + encQ;

    case ModSource::PlanetMinecraft:
        if (q.empty()) return L"https://www.planetminecraft.com/mods/";
        return L"https://www.planetminecraft.com/mods/?keywords=" + encQ;

    case ModSource::FlightsimTo:
        if (q.empty()) return L"https://flightsim.to/";
        return L"https://flightsim.to/search?q=" + encQ;

    case ModSource::SpaceDock:
        if (q.empty()) return L"https://spacedock.info/";
        return L"https://spacedock.info/search?query=" + encQ;

    case ModSource::ModWorkshop: {
        std::wstring gname = GameSearchName(g);   // 0.0.5 QA fix #4 (Claude integration)
        std::wstring qFull = q.empty() ? gname : (gname.empty() ? q : gname + L" " + q);
        if (qFull.empty()) return L"https://modworkshop.net/mods";
        return L"https://modworkshop.net/mods?query=" + UrlEncodeW(qFull);
    }

    case ModSource::RuneForge:
        if (q.empty()) return L"https://www.runeforge.io/mods";
        return L"https://www.runeforge.io/mods?search=" + encQ;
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

// Keep the API's relevance order for equally similar names.
bool FindLegacyGameBananaSource(const GameDef& game, std::wstring folder,
                               std::vector<ModSearchItem>& candidates, std::wstring& error) {
    if (IStartsWith(folder, L"disabled") &&
        (folder.size() == 8 || folder[8] == L' ' || folder[8] == L'_' || folder[8] == L'-'))
        folder.erase(0, 8);
    auto normalize = [](std::wstring name) {
        for (auto& c : name) {
            if (c == L'_' || c == L'-' || c == L'.') c = L' ';
            else c = static_cast<wchar_t>(towlower(c));
        }
        return TrimW(name);
    };
    const auto query = normalize(folder);
    if (query.empty()) return true;
    if (!SearchMods(ModSource::GameBanana, game, query, 1, candidates, error)) return false;
    candidates.erase(std::remove_if(candidates.begin(), candidates.end(), [](const ModSearchItem& item) {
        return item.id.empty() || item.id.find_first_not_of(L"0123456789") != std::wstring::npos;
    }), candidates.end());
    auto rank = [&](const ModSearchItem& item) {
        const auto title = normalize(item.name);
        if (title == query) return 0;
        if (!title.empty() && (title.find(query) != std::wstring::npos ||
                               query.find(title) != std::wstring::npos)) return 1;
        return 2;
    };
    std::stable_sort(candidates.begin(), candidates.end(), [&](const ModSearchItem& a, const ModSearchItem& b) {
        return rank(a) < rank(b);
    });
    if (candidates.size() > 15) candidates.resize(15);
    return true;
}


// ================================================================ 0.0.7 (owner: Claude) — SPEC 0.0.7 G/H/I/J
std::wstring CurseForgeDirectUrl(ULONGLONG fileId, const std::wstring& fileName) {
    // gist FaustVX/CurseForgeDDL.js: files are served from ForgeCDN as /files/<id / 1000>/<id % 1000>/<file name>
    if (!fileId || fileName.empty()) return L"";
    return L"https://mediafilez.forgecdn.net/files/" + std::to_wstring(fileId / 1000) + L"/" + std::to_wstring(fileId % 1000) + L"/" +
           UrlEncodeW(fileName);
}

const std::vector<SuggestedMod>& SuggestedMods() {
    // Installed from their GameBanana page with the normal downloader (nothing redistributed). Licences as shown on GameBanana.
    static const std::vector<SuggestedMod> k = {
        { L"gi", 500840, L"Hide/Remove UI (7.2.1)", L"fickfick", L"CC BY-NC-ND 4.0", false },
        { L"gi", 485763, L"TexFx - Texture Controlled Effect Shaders", L"SinsOfSeven", L"CC BY-SA 4.0", false },
        { L"gi", 462790, L"Remove Underwater Censorship", L"a4happy20", L"CC BY-NC-ND 4.0", true },
    };
    return k;
}

static std::wstring StripHtml(const std::wstring& h) {
    std::wstring o;
    o.reserve(h.size());
    for (size_t i = 0; i < h.size();) {
        if (h[i] == L'<') {
            size_t e = h.find(L'>', i);
            if (e == std::wstring::npos) break;
            std::wstring tag = h.substr(i + 1, std::min<size_t>(e - i - 1, 6));
            for (auto& c : tag) c = (wchar_t)towlower(c);
            if (tag.rfind(L"br", 0) == 0 || tag.rfind(L"/p", 0) == 0 || tag.rfind(L"/li", 0) == 0 || tag.rfind(L"/h", 0) == 0 ||
                tag.rfind(L"/div", 0) == 0) o += L"\r\n";
            else if (tag.rfind(L"li", 0) == 0) o += L"\x2022 ";
            i = e + 1;
            continue;
        }
        if (h[i] == L'&') {
            size_t e = h.find(L';', i);
            if (e != std::wstring::npos && e - i <= 8) {
                std::wstring ent = h.substr(i + 1, e - i - 1);
                wchar_t c = 0;
                if (ent == L"amp") c = L'&'; else if (ent == L"lt") c = L'<'; else if (ent == L"gt") c = L'>';
                else if (ent == L"quot") c = L'"'; else if (ent == L"apos" || ent == L"#39") c = L'\''; else if (ent == L"nbsp") c = L' ';
                else if (!ent.empty() && ent[0] == L'#') c = (wchar_t)wcstoul(ent.c_str() + (ent.size() > 1 && (ent[1] == L'x' || ent[1] == L'X') ? 2 : 1), nullptr, (ent.size() > 1 && (ent[1] == L'x' || ent[1] == L'X')) ? 16 : 10);
                if (c) { o += c; i = e + 1; continue; }
            }
        }
        o += h[i++];
    }
    // collapse 3+ blank lines
    std::wstring r;
    int nl = 0;
    for (wchar_t c : o) {
        if (c == L'\r') continue;
        if (c == L'\n') { if (++nl <= 2) r += L"\r\n"; continue; }
        nl = 0; r += c;
    }
    return TrimW(r);
}
static std::wstring DateFromTs(ULONGLONG ts) {
    if (!ts) return L"";
    ULONGLONG ft = (ts + 11644473600ULL) * 10000000ULL;
    FILETIME f; f.dwLowDateTime = (DWORD)ft; f.dwHighDateTime = (DWORD)(ft >> 32);
    SYSTEMTIME st; FileTimeToSystemTime(&f, &st);
    wchar_t b[16]; swprintf(b, 16, L"%04u-%02u-%02u", st.wYear, st.wMonth, st.wDay);
    return b;
}

static void AppendUniqueImage(std::vector<std::wstring>& images, const std::wstring& url) {
    if (url.empty()) return;
    for (const auto& existing : images) {
        if (IEquals(existing, url)) return;
    }
    images.push_back(url);
}

static bool DetailGameBanana(const ModSearchItem& item, ModDetail& d, std::wstring& err) {
    std::wstring url = L"https://gamebanana.com/apiv11/Mod/" + UrlEncodeW(item.id) + L"/ProfilePage";
    std::string body;
    if (!HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, err)) return false;
    JVal r;
    if (!ParseJson(body, r) || r.type != JVal::Obj) { err = L"Invalid JSON from GameBanana"; return false; }
    d.title = r.wstr("_sName");
    if (const JVal* sub = r.get("_aSubmitter")) d.author = sub->wstr("_sName");
    d.description = StripHtml(r.wstr("_sText"));
    if (d.description.empty()) d.description = StripHtml(r.wstr("_sDescription"));
    // 0.0.7 QA fix (Claude): GameBanana returns the licence as entity-encoded HTML
    // ("&lt;a rel=license ...&gt;"); decode, then strip tags, so only text is shown.
    d.license = StripHtml(StripHtml(r.wstr("_sLicense")));
    while (!d.license.empty() && iswspace(d.license.back())) d.license.pop_back();
    while (!d.license.empty() && iswspace(d.license.front())) d.license.erase(d.license.begin());
    if (d.license.empty() && r.get("_aLicenseChecklist")) d.license = TT("search.license_page", L"Xem trang mod (danh sách quyền)", L"See the mod page (permission checklist)");
    d.updated = DateFromTs(JU64(&r, "_tsDateUpdated")); if (d.updated.empty()) d.updated = DateFromTs(JU64(&r, "_tsDateAdded"));
    if (const JVal* c = r.get("_aCategory")) d.category = c->wstr("_sName");
    d.url = r.wstr("_sProfileUrl"); if (d.url.empty()) d.url = item.url;
    d.likes = JU64(&r, "_nLikeCount"); d.downloads = JU64(&r, "_nDownloadCount"); d.views = JU64(&r, "_nViewCount");
    if (const JVal* cr = r.get("_aContentRatings")) d.nsfw = (cr->type == JVal::Obj && !cr->obj.empty()) || (cr->type == JVal::Arr && !cr->arr.empty());
    d.nsfw = d.nsfw || item.nsfw;
    if (const JVal* pm = r.get("_aPreviewMedia")) if (const JVal* im = pm->get("_aImages")) if (im->type == JVal::Arr)
        for (auto& x : im->arr) {
            std::wstring b = x.wstr("_sBaseUrl"), f = x.wstr("_sFile");
            if (f.empty()) f = x.wstr("_sFile220");                       // GB 23016 build_image_url() fallbacks
            if (!b.empty() && b.back() == L'/') b.pop_back();
            if (!b.empty() && !f.empty()) AppendUniqueImage(d.images, b + L"/" + f);
            else if (!x.wstr("_sUrl").empty()) AppendUniqueImage(d.images, x.wstr("_sUrl"));
        }
    if (const JVal* files = r.get("_aFiles")) {
        struct Entry { ModFileItem file; bool archived; };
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
        for (auto& e : entries) d.files.push_back(std::move(e.file));
    }
    if (d.files.empty()) {
        std::wstring e2;
        GetModFiles(item, d.files, e2);   // non-fatal
    }
    return true;
}

static bool DetailModrinth(const ModSearchItem& item, ModDetail& d, std::wstring& err) {
    std::string body;
    if (!HttpRequest(L"GET", L"https://api.modrinth.com/v2/project/" + UrlEncodeW(item.id), "", L"Accept: application/json\r\n", body, err)) return false;
    JVal r;
    if (!ParseJson(body, r) || r.type != JVal::Obj) { err = L"Invalid JSON from Modrinth"; return false; }
    d.title = r.wstr("title");
    std::wstring md = r.wstr("body");
    d.description = md.empty() ? r.wstr("description") : StripHtml(md);
    if (const JVal* l = r.get("license")) d.license = l->type == JVal::Obj ? l->wstr("id") : L"";
    std::wstring up = r.wstr("updated"); d.updated = up.substr(0, 10);
    d.downloads = JU64(&r, "downloads"); d.likes = JU64(&r, "followers");
    if (const JVal* g = r.get("gallery")) if (g->type == JVal::Arr) for (auto& x : g->arr) { AppendUniqueImage(d.images, x.wstr("url")); }
    AppendUniqueImage(d.images, r.wstr("icon_url"));
    d.author = item.author; d.url = item.url; d.category = item.category;
    std::wstring e2; GetModFiles(item, d.files, e2);
    return true;
}

static bool DetailNexus(const ModSearchItem& item, ModDetail& d, std::wstring& err) {
    if (Cfg().nexusApiKey.empty()) return false;
    size_t slash = item.id.find(L'/');
    if (slash == std::wstring::npos || slash == 0 || slash + 1 >= item.id.size()) {
        err = T("err.invalid_name");
        return false;
    }
    std::wstring domain = item.id.substr(0, slash);
    std::wstring modId = item.id.substr(slash + 1);
    std::wstring headers = L"Accept: application/json\r\napikey: " + Cfg().nexusApiKey + L"\r\n";

    bool gotInfo = false;
    std::wstring modUrl = L"https://api.nexusmods.com/v1/games/" + UrlEncodeW(domain) +
                          L"/mods/" + UrlEncodeW(modId) + L".json";
    std::string body;
    std::wstring v1Err;
    if (HttpRequest(L"GET", modUrl, "", headers, body, v1Err)) {
        JVal r;
        if (ParseJson(body, r) && r.type == JVal::Obj) {
            gotInfo = true;
            d.title = r.wstr("name");
            d.author = r.wstr("author");
            if (d.author.empty()) d.author = r.wstr("uploaded_by");
            std::wstring desc = r.wstr("description");
            if (desc.empty()) desc = r.wstr("summary");
            d.description = StripHtml(desc);
            d.license = r.wstr("license");
            ULONGLONG ts = JU64(&r, "updated_timestamp");
            if (!ts) ts = JU64(&r, "created_timestamp");
            d.updated = DateFromTs(ts);
            d.likes = JU64(&r, "endorsement_count");
            d.downloads = JU64(&r, "mod_downloads");
            d.nsfw = JBool(&r, "contains_adult_content", item.nsfw);
            AppendUniqueImage(d.images, r.wstr("picture_url"));
        }
    }

    // Fallback/enrichment via GraphQL v2 when v1 mod info fails or misses fields
    if (!gotInfo) {
        std::string domainUtf8 = WToUtf8(domain);
        std::string modIdUtf8 = WToUtf8(modId);
        std::string gqQuery = "query { mods(filter: { gameDomainName: [{ value: \"" +
                              JsonEscapeUtf8(domainUtf8) + "\", op: EQUALS }], modId: [{ value: \"" +
                              JsonEscapeUtf8(modIdUtf8) + "\", op: EQUALS }] }, count: 1) { nodes { name author summary description pictureUrl thumbnailUrl adultContent endorsements downloads updatedAt createdAt modCategory { name } } } }";
        std::string gqBody = "{\"query\":\"" + JsonEscapeUtf8(gqQuery) + "\"}";
        std::wstring gqHeaders = L"Content-Type: application/json\r\n" + headers;
        std::string gqResp;
        std::wstring gqErr;
        if (HttpRequest(L"POST", L"https://api.nexusmods.com/v2/graphql", gqBody, gqHeaders, gqResp, gqErr)) {
            JVal root;
            if (ParseJson(gqResp, root) && root.type == JVal::Obj) {
                const JVal* data = root.get("data");
                const JVal* mods = data ? data->get("mods") : nullptr;
                const JVal* nodes = mods ? mods->get("nodes") : nullptr;
                if (nodes && nodes->type == JVal::Arr && !nodes->arr.empty() && nodes->arr[0].type == JVal::Obj) {
                    const JVal& node = nodes->arr[0];
                    gotInfo = true;
                    d.title = node.wstr("name");
                    d.author = node.wstr("author");
                    std::wstring desc = node.wstr("description");
                    if (desc.empty()) desc = node.wstr("summary");
                    d.description = StripHtml(desc);
                    std::wstring up = node.wstr("updatedAt");
                    if (up.empty()) up = node.wstr("createdAt");
                    d.updated = up.substr(0, 10);
                    d.likes = JU64(&node, "endorsements");
                    d.downloads = JU64(&node, "downloads");
                    d.nsfw = JBool(&node, "adultContent", item.nsfw);
                    if (const JVal* cat = node.get("modCategory")) d.category = cat->wstr("name");
                    AppendUniqueImage(d.images, node.wstr("pictureUrl"));
                    AppendUniqueImage(d.images, node.wstr("thumbnailUrl"));
                }
            }
        }
    }

    d.url = L"https://www.nexusmods.com/" + domain + L"/mods/" + modId;
    std::vector<ModFileItem> fallbackNames;
    std::wstring filesErr;
    bool gotFiles = GetNexusFilesInternal(item, d.files, filesErr, true, &fallbackNames);
    if (!gotFiles && d.files.empty() && !fallbackNames.empty()) {
        // Free accounts get HTTP 403 on download_link.json; still display file names from files.json.
        d.files = std::move(fallbackNames);
    }

    if (!gotInfo && d.files.empty()) {
        err = !v1Err.empty() ? v1Err : filesErr;
        return false;
    }
    return true;
}

static bool DetailCurseForge(const ModSearchItem& item, ModDetail& d, std::wstring& err) {
    if (Cfg().curseforgeApiKey.empty()) return false;
    std::wstring headers = L"Accept: application/json\r\nx-api-key: " + Cfg().curseforgeApiKey + L"\r\n";
    std::wstring url = L"https://api.curseforge.com/v1/mods/" + UrlEncodeW(item.id);
    std::string body;
    bool gotInfo = false;
    std::wstring modErr;
    if (HttpRequest(L"GET", url, "", headers, body, modErr)) {
        JVal root;
        if (ParseJson(body, root) && root.type == JVal::Obj) {
            if (const JVal* m = root.get("data"); m && m->type == JVal::Obj) {
                gotInfo = true;
                d.title = m->wstr("name");
                if (const JVal* authors = m->get("authors"); authors && authors->type == JVal::Arr && !authors->arr.empty()) {
                    d.author = authors->arr[0].wstr("name");
                }
                d.description = m->wstr("summary");
                if (const JVal* cats = m->get("categories"); cats && cats->type == JVal::Arr && !cats->arr.empty()) {
                    d.category = cats->arr[0].wstr("name");
                }
                if (const JVal* links = m->get("links")) d.url = links->wstr("websiteUrl");
                std::wstring up = m->wstr("dateModified");
                if (up.empty()) up = m->wstr("dateReleased");
                d.updated = up.substr(0, 10);
                d.downloads = JU64(m, "downloadCount");
                d.likes = JU64(m, "thumbsUpCount");
                if (const JVal* shots = m->get("screenshots"); shots && shots->type == JVal::Arr) {
                    for (const JVal& s : shots->arr) {
                        if (s.type != JVal::Obj) continue;
                        std::wstring u = s.wstr("url");
                        if (u.empty()) u = s.wstr("thumbnailUrl");
                        AppendUniqueImage(d.images, u);
                    }
                }
                if (const JVal* logo = m->get("logo"); logo && logo->type == JVal::Obj) {
                    std::wstring u = logo->wstr("url");
                    if (u.empty()) u = logo->wstr("thumbnailUrl");
                    AppendUniqueImage(d.images, u);
                }
            }
        }
    }

    // Fetch full HTML description if available
    std::string descBody;
    std::wstring descErr;
    if (HttpRequest(L"GET", url + L"/description", "", headers, descBody, descErr)) {
        JVal descRoot;
        if (ParseJson(descBody, descRoot) && descRoot.type == JVal::Obj) {
            std::wstring fullDesc = StripHtml(descRoot.wstr("data"));
            if (!fullDesc.empty()) d.description = std::move(fullDesc);
        }
    }

    std::wstring filesErr;
    bool gotFiles = GetCurseForgeFiles(item, d.files, filesErr);
    if (!gotInfo && !gotFiles) {
        err = !modErr.empty() ? modErr : filesErr;
        return false;
    }
    return true;
}

static bool DetailThunderstore(const ModSearchItem& item, ModDetail& d, std::wstring& err) {
    size_t slash = item.id.find(L'/');
    if (slash == std::wstring::npos || slash == 0 || slash + 1 >= item.id.size()) {
        err = T("err.not_found");
        return false;
    }
    std::wstring comm = item.id.substr(0, slash);
    std::wstring fullName = item.id.substr(slash + 1);

    std::string body;
    if (!LoadThunderstorePackageJson(comm, body, err)) return false;

    JVal root;
    if (!ParseJson(body, root) || root.type != JVal::Arr) {
        err = L"Invalid JSON from Thunderstore";
        return false;
    }

    for (const JVal& pkg : root.arr) {
        if (pkg.type != JVal::Obj) continue;
        std::wstring pkgFull = pkg.wstr("full_name");
        if (pkgFull.empty()) {
            std::wstring owner = pkg.wstr("owner");
            std::wstring name = pkg.wstr("name");
            pkgFull = owner.empty() ? name : (owner + L"-" + name);
        }
        if (!IEquals(pkgFull, fullName)) continue;

        d.title = pkg.wstr("name");
        d.author = pkg.wstr("owner");
        d.url = pkg.wstr("package_url");
        if (d.url.empty() && !d.author.empty() && !d.title.empty()) {
            d.url = L"https://thunderstore.io/c/" + UrlEncodeW(comm) + L"/p/" +
                    UrlEncodeW(d.author) + L"/" + UrlEncodeW(d.title) + L"/";
        }
        d.nsfw = JBool(&pkg, "has_nsfw_content", item.nsfw);
        d.likes = JU64(&pkg, "rating_score");
        d.updated = pkg.wstr("date_updated").substr(0, 10);

        if (const JVal* cats = pkg.get("categories"); cats && cats->type == JVal::Arr) {
            int added = 0;
            for (const JVal& c : cats->arr) {
                if (c.type != JVal::Str || c.str.empty()) continue;
                if (!d.category.empty()) d.category += L", ";
                d.category += Utf8ToW(c.str);
                if (++added >= 3) break;
            }
        }

        if (const JVal* versions = pkg.get("versions"); versions && versions->type == JVal::Arr) {
            for (const JVal& v : versions->arr) {
                if (v.type == JVal::Obj) d.downloads += JU64(&v, "downloads");
            }
            if (!versions->arr.empty() && versions->arr[0].type == JVal::Obj) {
                const JVal& v0 = versions->arr[0];
                d.description = v0.wstr("description");
                if (d.updated.empty()) d.updated = v0.wstr("date_created").substr(0, 10);
                AppendUniqueImage(d.images, v0.wstr("icon"));

                ModFileItem mf;
                mf.url = v0.wstr("download_url");
                std::wstring verFull = v0.wstr("full_name");
                if (verFull.empty()) {
                    std::wstring verNum = v0.wstr("version_number");
                    verFull = verNum.empty() ? fullName : (fullName + L"-" + verNum);
                }
                mf.name = SanitizeFileName(verFull) + L".zip";
                mf.size = JU64(&v0, "file_size");
                if (!mf.url.empty()) {
                    d.files.push_back(mf);
                    std::lock_guard<std::mutex> lock(g_modFilesCacheMtx);
                    if (g_thunderstoreFiles.size() > 4096) g_thunderstoreFiles.clear();
                    g_thunderstoreFiles[item.id] = {mf};
                }
            }
        }
        return true;
    }

    err = T("err.not_found");
    return false;
}

static bool DetailSpaceDock(const ModSearchItem& item, ModDetail& d, std::wstring& err) {
    std::wstring url = L"https://spacedock.info/api/mod/" + UrlEncodeW(item.id);
    std::string body;
    if (!HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, err)) return false;

    JVal r;
    if (!ParseJson(body, r) || r.type != JVal::Obj) {
        err = L"Invalid JSON from SpaceDock";
        return false;
    }

    d.title = r.wstr("name");
    d.author = r.wstr("author");
    d.description = StripHtml(r.wstr("description"));
    if (d.description.empty()) d.description = StripHtml(r.wstr("short_description"));
    d.license = r.wstr("license");
    d.url = FixSpaceDockUrl(r.wstr("url"));
    d.downloads = JU64(&r, "downloads");
    d.likes = JU64(&r, "followers");
    d.nsfw = JBool(&r, "nsfw", item.nsfw);
    std::wstring bg = FixSpaceDockUrl(r.wstr("background"));
    if (bg.empty()) bg = FixSpaceDockUrl(r.wstr("background_thumb"));
    AppendUniqueImage(d.images, bg);

    if (const JVal* versions = r.get("versions"); versions && versions->type == JVal::Arr) {
        if (!versions->arr.empty() && versions->arr[0].type == JVal::Obj) {
            d.updated = versions->arr[0].wstr("created").substr(0, 10);
        }
        for (const JVal& v : versions->arr) {
            if (v.type != JVal::Obj) continue;
            std::wstring fver = v.wstr("friendly_version");
            std::wstring dlPath = v.wstr("download_path");
            if (dlPath.empty() && !fver.empty()) {
                dlPath = L"/mod/" + item.id + L"/download/" + UrlEncodeW(fver);
            }
            ModFileItem mf;
            mf.url = FixSpaceDockUrl(dlPath);
            std::wstring baseName = !d.title.empty() ? d.title : (!item.name.empty() ? item.name : (L"mod_" + item.id));
            mf.name = SanitizeFileName(fver.empty() ? baseName : (baseName + L"-" + fver)) + L".zip";
            mf.size = JU64(&v, "file_size");
            if (!mf.url.empty()) {
                d.files.push_back(std::move(mf));
                if (d.files.size() >= 20) break;
            }
        }
        if (!d.files.empty()) {
            std::lock_guard<std::mutex> lock(g_modFilesCacheMtx);
            if (g_spaceDockFiles.size() > 4096) g_spaceDockFiles.clear();
            g_spaceDockFiles[item.id] = d.files;
        }
    }
    return true;
}

static bool DetailModWorkshop(const ModSearchItem& item, ModDetail& d, std::wstring& err) {
    std::wstring url = L"https://api.modworkshop.net/mods/" + UrlEncodeW(item.id);
    std::string body;
    bool gotInfo = false;
    std::wstring modErr;
    if (HttpRequest(L"GET", url, "", L"Accept: application/json\r\n", body, modErr)) {
        JVal root;
        if (ParseJson(body, root) && root.type == JVal::Obj) {
            const JVal* m = root.get("data");
            if (!m || m->type != JVal::Obj) m = &root;
            gotInfo = true;
            d.title = m->wstr("name");
            if (d.title.empty()) d.title = m->wstr("title");
            if (const JVal* u = m->get("user"); u && u->type == JVal::Obj) d.author = u->wstr("name");
            if (d.author.empty()) d.author = m->wstr("author");
            d.description = StripHtml(m->wstr("description"));
            if (d.description.empty()) d.description = StripHtml(m->wstr("short_description"));
            if (const JVal* lic = m->get("license")) {
                if (lic->type == JVal::Str) d.license = Utf8ToW(lic->str);
                else if (lic->type == JVal::Obj) d.license = lic->wstr("name");
            }
            std::wstring up = m->wstr("updated_at");
            if (up.empty()) up = m->wstr("created_at");
            d.updated = up.substr(0, 10);
            if (const JVal* c = m->get("category"); c && c->type == JVal::Obj) d.category = c->wstr("name");
            if (d.category.empty()) {
                if (const JVal* gm = m->get("game"); gm && gm->type == JVal::Obj) d.category = gm->wstr("name");
            }
            d.downloads = JU64(m, "downloads");
            if (!d.downloads) d.downloads = JU64(m, "download_count");
            d.likes = JU64(m, "likes");
            if (!d.likes) d.likes = JU64(m, "like_count");
            d.views = JU64(m, "views");
            if (!d.views) d.views = JU64(m, "view_count");
            d.nsfw = JBool(m, "nsfw", false) || JBool(m, "is_nsfw", item.nsfw);
            std::wstring modUrl = m->wstr("url");
            if (!modUrl.empty() && modUrl.front() == L'/') modUrl = L"https://modworkshop.net" + modUrl;
            d.url = modUrl;

            auto fixMwImg = [](std::wstring img) -> std::wstring {
                if (!img.empty() && img.front() == L'/') return L"https://modworkshop.net" + img;
                return img;
            };
            const JVal* imgs = m->get("images");
            if (!imgs || imgs->type != JVal::Arr) imgs = m->get("gallery");
            if (imgs && imgs->type == JVal::Arr) {
                for (const JVal& x : imgs->arr) {
                    if (x.type == JVal::Str) AppendUniqueImage(d.images, fixMwImg(Utf8ToW(x.str)));
                    else if (x.type == JVal::Obj) {
                        std::wstring iu = x.wstr("url");
                        if (iu.empty()) iu = x.wstr("image");
                        if (iu.empty()) iu = x.wstr("src");
                        AppendUniqueImage(d.images, fixMwImg(iu));
                    }
                }
            }
            std::wstring thumb = m->wstr("thumbnail");
            if (thumb.empty()) thumb = m->wstr("thumb_url");
            AppendUniqueImage(d.images, fixMwImg(thumb));
        }
    }

    std::wstring filesErr;
    bool gotFiles = GetModWorkshopFiles(item, d.files, filesErr);
    if (!gotInfo && !gotFiles) {
        err = !modErr.empty() ? modErr : filesErr;
        return false;
    }
    return true;
}

bool GetModDetail(const ModSearchItem& item, ModDetail& out, std::wstring& err) {
    err.clear();
    out = ModDetail();
    bool ok = false;
    if (!item.id.empty()) {
        switch (item.src) {
        case ModSource::GameBanana:   ok = DetailGameBanana(item, out, err); break;
        case ModSource::Modrinth:     ok = DetailModrinth(item, out, err); break;
        case ModSource::Nexus:        ok = DetailNexus(item, out, err); break;
        case ModSource::CurseForge:   ok = DetailCurseForge(item, out, err); break;
        case ModSource::Thunderstore: ok = DetailThunderstore(item, out, err); break;
        case ModSource::SpaceDock:    ok = DetailSpaceDock(item, out, err); break;
        case ModSource::ModWorkshop:  ok = DetailModWorkshop(item, out, err); break;
        default: break;
        }
    }
    if (!ok) {
        // other sources (and API failures): what the search result already has + files
        if (!err.empty()) LOGW(L"GetModDetail(%ls): %ls -> using search result", item.id.c_str(), err.c_str());
        err.clear();
        out.title = item.name; out.author = item.author; out.description = item.summary; out.url = item.url; out.category = item.category;
        out.likes = item.likes; out.downloads = item.downloads; out.views = item.views; out.nsfw = item.nsfw;
        AppendUniqueImage(out.images, item.thumbUrl);
        std::wstring e2; GetModFiles(item, out.files, e2);
    }
    if (out.title.empty()) out.title = item.name;
    if (out.author.empty()) out.author = item.author;
    if (out.description.empty()) out.description = item.summary;
    if (out.category.empty()) out.category = item.category;
    if (out.url.empty()) out.url = item.url;
    if (out.images.empty()) AppendUniqueImage(out.images, item.thumbUrl);
    if (out.likes == 0) out.likes = item.likes;
    if (out.downloads == 0) out.downloads = item.downloads;
    if (out.views == 0) out.views = item.views;
    out.nsfw = out.nsfw || item.nsfw;
    return true;
}

bool SaveModPageExtras(const std::wstring& modDir, const ModDetail& d, bool allShots, std::wstring& err) {
    // GB 23016 "Arknights download tool" (zzninj4) behaviour, for every game: first screenshot = preview, others "screenshot N",
    // source_url.txt = link to the mod page.
    err.clear();
    if (modDir.empty() || !IsDir(modDir)) { err = L"Mod folder not found"; return false; }
    if (!d.url.empty()) WriteFileBytes(JoinPath(modDir, L"source_url.txt"), WToUtf8(d.url + L"\r\n"));
    bool hasPreview = false;
    for (const wchar_t* n : { L"preview.png", L"preview.jpg", L"preview.jpeg", L"preview.webp", L"preview.gif" })
        if (PathExists(JoinPath(modDir, n))) hasPreview = true;
    for (size_t i = 0; i < d.images.size(); ++i) {
        if (i > 0 && !allShots) break;
        if (i == 0 && hasPreview && !allShots) break;
        std::wstring u = d.images[i];
        std::wstring ext = L".jpg";
        size_t dot = u.find_last_of(L'.'), q = u.find(L'?', dot == std::wstring::npos ? 0 : dot);
        if (dot != std::wstring::npos && dot > u.find_last_of(L'/')) { ext = u.substr(dot, (q == std::wstring::npos ? u.size() : q) - dot); if (ext.size() > 5) ext = L".jpg"; }
        std::wstring name = (i == 0 && !hasPreview) ? (L"preview" + ext) : (L"screenshot " + std::to_wstring(i + 1) + ext);
        if (i == 0 && hasPreview) continue;
        std::wstring dst = JoinPath(modDir, name), e2;
        if (!HttpDownloadFile(u, dst, e2)) { LOGW(L"SaveModPageExtras: %ls: %ls", u.c_str(), e2.c_str()); if (err.empty()) err = e2; }
    }
    LOGI(L"SaveModPageExtras: %ls (images %zu, all=%d)", modDir.c_str(), d.images.size(), allShots ? 1 : 0);
    return true;
}

} // namespace yomi
