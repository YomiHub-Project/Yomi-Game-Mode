// Yomi-Game Mod Launcher - Online mod search page (owner: Antigravity)
// Target: C++17, Win32 API only (Win7 SP1+ x86/x64, Win10+ ARM64), mingw-w64 GCC 13 / llvm-mingw clang / MSVC v143.
#include "ui.h"
#include "json.h"
#include <uxtheme.h>
#include <commctrl.h>
#include <shellapi.h>
#include <windowsx.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include <ole2.h>
#include <wincodec.h>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

namespace yomi {

struct GbCharCategory {
    int id = 0;
    std::wstring name;
    int count = 0;
};

extern void NotifyGamePageRefresh();
extern bool DownloadThumbImage(const std::wstring& url, const std::wstring& destPath, DWORD& outStatus, std::wstring& err);
extern std::wstring LookupThumbFallbackUrl(const std::wstring& url);
extern bool FetchGameBananaCharCategories(const GameDef& g, std::vector<GbCharCategory>& out, std::wstring& err);
extern bool SearchModsWithCategory(ModSource src, const GameDef& g, const std::wstring& query, int page, int sortOrder,
                                   int categoryId, std::vector<ModSearchItem>& out, std::wstring& err);
extern bool SearchModsSorted(ModSource src, const GameDef& g, const std::wstring& query, int page, int sortOrder,
                             std::vector<ModSearchItem>& out, std::wstring& err);

namespace {

enum { ID_V7_SUGGEST = 6100, ID_V7_INSTALL_SUGGEST, ID_V7_SHOTS, ID_V7_IMAGE_PREV, ID_V7_IMAGE_NEXT, ID_V7_DETAIL };

HWND g_searchPageHwnd = nullptr;

// Local GUIDs so ui_search.cpp never requires linking windowscodecs.lib or uuid.lib.
const GUID kCLSID_WICImagingFactory = {
    0xcacaf262, 0x9370, 0x4615, { 0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a }
};
const GUID kIID_IWICImagingFactory = {
    0xec5ec8a9, 0xc395, 0x4314, { 0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70 }
};
const GUID kGUID_WICPixelFormat32bppPBGRA = {
    0x6fddc324, 0x4e03, 0x4bfe, { 0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x10 }
};

constexpr wchar_t kSearchPageClass[] = L"YomiSearchPage";

enum ControlId {
    ID_LBL_GAME = 2000,
    ID_CMB_GAME,
    ID_LBL_SOURCE,
    ID_CMB_SOURCE,
    ID_LBL_SOURCE_HOME,
    ID_EDIT_QUERY,
    ID_CMB_SORT,
    ID_CMB_CAT,
    ID_BTN_SEARCH,
    ID_BTN_OPEN_WEB,
    ID_BTN_BACK,
    ID_LV_RESULTS,
    ID_BTN_INSTALL,
    ID_BTN_OPEN_IN_APP,
    ID_BTN_OPEN_PAGE,
    ID_BTN_PREV,
    ID_LBL_PAGE,
    ID_BTN_NEXT,
    ID_PROGRESS,
    ID_LBL_STATUS,
    ID_BTN_OPEN_SETTINGS
};

enum PrivateMsg : UINT {
    WM_SEARCH_FILES_DONE   = WM_APP + 20,
    WM_SEARCH_INSTALL_DONE = WM_APP + 21,
    WM_SEARCH_THUMB_DONE   = WM_APP + 22,
    WM_SEARCH_DETAIL_DONE = WM_APP + 23,
    WM_SEARCH_CATS_DONE    = WM_APP + 24
};

struct SearchWorkerResult {
    int gameIndex = -1;
    uint64_t gen = 0;
    ModSource src = ModSource::GameBanana;
    int page = 1;
    bool ok = false;
    std::vector<ModSearchItem> items;
    std::wstring err;
};

struct FilesWorkerResult {
    int gameIndex = -1;
    uint64_t gen = 0;
    ModSearchItem item;
    bool ok = false;
    std::vector<ModFileItem> files;
    std::wstring err;
};

struct InstallWorkerResult {
    int gameIndex = -1;
    bool ok = false;
    std::wstring err;
};

struct ThumbWorkerResult {
    std::wstring url;
    std::wstring localPath;
    DWORD status = 0;
    bool ok = false;
};

struct DetailResult {
    uint64_t generation = 0;
    bool ok = false;
    ModDetail detail;
    std::wstring error;
};

struct CatWorkerResult {
    int gameIndex = -1;
    int gbId = 0;
    uint64_t gen = 0;
    bool ok = false;
    std::vector<GbCharCategory> categories;
    std::wstring err;
};

struct SearchPageState {
    HWND suggestionLabel = nullptr, suggestionCombo = nullptr, suggestionInstall = nullptr;
    bool rebuildingResults = false;
    HWND fullDetail = nullptr, allShots = nullptr, previousImage = nullptr, nextImage = nullptr;
    std::vector<const SuggestedMod*> suggestions;
    ModDetail detail;
    bool detailReady = false;
    size_t image = 0;
    uint64_t detailGeneration = 0;
    std::wstring detailKey;
    HWND hwnd = nullptr;
    int gameIndex = -1;
    std::wstring gameId;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    uint64_t searchGen = 0;
    bool busy = false;
    bool hasEnabledSource = true;

    ModSource currentSrc = ModSource::GameBanana;
    int sortOrder = 0; // 0 = LatestModified (IMM v4.8.9), 1 = Newest, 2 = Best match
    int categoryId = 0;
    int catGbId = 0;
    uint64_t catGen = 0;
    std::vector<GbCharCategory> charCategories;
    int page = 1;
    std::wstring lastQuery;
    std::vector<ModSearchItem> items;
    int selectedIdx = -1;

    std::wstring statusText;
    int progressPct = 0;

    Gdiplus::Image* thumbImg = nullptr;
    std::wstring thumbUrl;
    std::wstring thumbLocalPath;
    bool thumbFailed = false;
    std::set<std::wstring> thumbsInFlight;
    std::set<std::wstring> failedThumbs;

    RECT headerRect{};
    RECT detailRect{};
    RECT thumbRect{};

    HWND lblGame = nullptr;
    HWND cmbGame = nullptr;
    HWND lblSource = nullptr;
    HWND cmbSource = nullptr;
    HWND lblSourceHome = nullptr;
    HWND editQuery = nullptr;
    HWND cmbSort = nullptr;
    HWND cmbCat = nullptr;
    HWND btnSearch = nullptr;
    HWND btnOpenWeb = nullptr;
    HWND btnBack = nullptr;

    HWND lvResults = nullptr;
    HWND btnInstall = nullptr;
    HWND btnOpenInApp = nullptr;
    HWND btnOpenPage = nullptr;
    HWND btnOpenSettings = nullptr;

    HWND btnPrev = nullptr;
    HWND lblPage = nullptr;
    HWND btnNext = nullptr;
    HWND lblStatus = nullptr;
    HWND progressBar = nullptr;
};

SearchPageState* GetState(HWND hwnd) {
    return reinterpret_cast<SearchPageState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
}

void StyleSearchProgressBar(HWND pb, COLORREF accent) {
    if (!pb) return;
    SetWindowTheme(pb, L"", L"");
    SendMessageW(pb, PBM_SETBKCOLOR, 0, (LPARAM)Th().panel);
    SendMessageW(pb, PBM_SETBARCOLOR, 0, (LPARAM)accent);
}

COLORREF CurrentGameAccent(const SearchPageState* st) {
    const auto& gs = Games();
    if (st && st->gameIndex >= 0 && st->gameIndex < (int)gs.size()) {
        return gs[st->gameIndex].accent;
    }
    return Th().accent;
}

void PostProgressMsg(const std::shared_ptr<std::atomic<bool>>& alive, HWND hwnd, int pct, const std::wstring& msg) {
    if (!*alive) return;
    auto* txt = new std::wstring(msg);
    if (!PostMessageW(hwnd, WM_YOMI_PROGRESS, (WPARAM)std::max(0, std::min(100, pct)), (LPARAM)txt)) {
        delete txt;
    }
}

std::wstring GetWindowTextStr(HWND h) {
    if (!h) return L"";
    int len = GetWindowTextLengthW(h);
    if (len <= 0) return L"";
    std::wstring s((size_t)len + 1, L'\0');
    GetWindowTextW(h, &s[0], len + 1);
    s.resize((size_t)len);
    return s;
}

std::wstring ToLowerStr(std::wstring s) {
    if (!s.empty()) {
        CharLowerBuffW(&s[0], static_cast<DWORD>(s.size()));
    }
    return s;
}

bool EndsWithStrI(const std::wstring& s, const std::wstring& suffix) {
    if (s.size() < suffix.size()) return false;
    return IEquals(s.substr(s.size() - suffix.size()), suffix);
}

ULONGLONG ParseStrictU64(const std::wstring& s) {
    if (s.empty()) return 0;
    for (wchar_t ch : s) {
        if (ch < L'0' || ch > L'9') return 0;
    }
    return _wcstoui64(s.c_str(), nullptr, 10);
}

ULONGLONG JsonU64Val(const JVal* obj, const char* key) {
    if (!obj) return 0;
    const JVal* v = obj->get(key);
    if (!v) return 0;
    if (v->type == JVal::Num && v->num >= 0) {
        return static_cast<ULONGLONG>(v->num + 0.5);
    }
    if (v->type == JVal::Str && !v->str.empty()) {
        return ParseStrictU64(Utf8ToW(v->str));
    }
    return 0;
}

ULONGLONG ExtractGbFileIdFromUrl(const std::wstring& url) {
    if (url.empty()) return 0;
    std::wstring lower = ToLowerStr(url);
    size_t pos = lower.find(L"/dl/");
    if (pos == std::wstring::npos) return 0;
    pos += 4;
    size_t start = pos;
    while (pos < url.size() && url[pos] >= L'0' && url[pos] <= L'9') {
        ++pos;
    }
    if (pos == start) return 0;
    if (pos < url.size() && url[pos] != L'/' && url[pos] != L'?' && url[pos] != L'#') {
        return 0;
    }
    return ParseStrictU64(url.substr(start, pos - start));
}

ULONGLONG FindGbFileIdInProfile(const JVal* root, const std::wstring& fileUrl, const std::wstring& fileName) {
    if (!root) return 0;
    const JVal* files = root->get("_aFiles");
    if (!files) return 0;

    ULONGLONG matched = 0;
    auto checkFileObj = [&](const JVal& fObj) {
        if (matched != 0 || fObj.type != JVal::Obj) return;
        std::wstring dlUrl = fObj.wstr("_sDownloadUrl");
        std::wstring fname = fObj.wstr("_sFile");
        if ((!fileUrl.empty() && IEquals(dlUrl, fileUrl)) ||
            (!fileName.empty() && IEquals(fname, fileName))) {
            matched = JsonU64Val(&fObj, "_idRow");
            if (matched == 0) matched = JsonU64Val(&fObj, "_idFile");
        }
    };

    if (files->type == JVal::Arr) {
        for (const JVal& fObj : files->arr) checkFileObj(fObj);
    } else if (files->type == JVal::Obj) {
        for (const auto& kv : files->obj) checkFileObj(kv.second);
    }
    return matched;
}

std::vector<std::pair<std::wstring, ULONGLONG>> CollectModTopDirs(const std::wstring& modsRoot) {
    std::vector<std::pair<std::wstring, ULONGLONG>> dirs;
    if (modsRoot.empty() || !IsDir(modsRoot)) return dirs;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(modsRoot, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return dirs;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if (fd.cFileName[0] == L'.') continue;
        if (IEquals(fd.cFileName, L"_yomi_fix_backup")) continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) continue;
        ULONGLONG mtime = (static_cast<ULONGLONG>(fd.ftLastWriteTime.dwHighDateTime) << 32) |
                          static_cast<ULONGLONG>(fd.ftLastWriteTime.dwLowDateTime);
        dirs.emplace_back(JoinPath(modsRoot, fd.cFileName), mtime);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return dirs;
}

void SnapshotModInstallTargets(const GameDef& g,
                               std::set<std::wstring>& outScanPaths,
                               std::set<std::wstring>& outTopDirs) {
    outScanPaths.clear();
    outTopDirs.clear();
    if (g.modType == ModType::Migoto) for (const auto& m : ScanMods(g)) {
        if (!m.path.empty()) {
            outScanPaths.insert(ToLowerStr(m.path));
        }
    }
    for (const auto& entry : CollectModTopDirs(g.modType == ModType::Asset ? AssetModsDir(g) : ModsDir(g))) {
        outTopDirs.insert(ToLowerStr(entry.first));
    }
}

std::vector<std::wstring> FindNewModInstallDirs(const GameDef& g,
                                                const std::set<std::wstring>& beforeScanPaths,
                                                const std::set<std::wstring>& beforeTopDirs) {
    std::vector<std::wstring> out;
    if (g.modType == ModType::Migoto) for (const auto& m : ScanMods(g)) {
        if (!m.path.empty() && beforeScanPaths.find(ToLowerStr(m.path)) == beforeScanPaths.end()) {
            out.push_back(m.path);
        }
    }
    if (!out.empty()) return out;

    auto topDirs = CollectModTopDirs(g.modType == ModType::Asset ? AssetModsDir(g) : ModsDir(g));
    for (const auto& entry : topDirs) {
        if (beforeTopDirs.find(ToLowerStr(entry.first)) == beforeTopDirs.end()) {
            out.push_back(entry.first);
        }
    }
    return out;
}

void WriteGameBananaSourceMetadata(const std::vector<std::wstring>& modDirs,
                                   ULONGLONG modId, ULONGLONG fileId, ULONGLONG updatedTs) {
    if (modDirs.empty() || modId == 0) return;
    std::string json = "{\"source\":\"gamebanana\",\"id\":" + std::to_string(modId) +
                       ",\"fileId\":" + std::to_string(fileId) +
                       ",\"updated\":" + std::to_string(updatedTs) + "}\n";
    for (const auto& dir : modDirs) {
        if (dir.empty() || !IsDir(dir)) continue;
        std::wstring metaPath = JoinPath(dir, L".yomi_source.json");
        if (!WriteFileBytes(metaPath, json)) {
            LOGW(L"Failed to write GameBanana source metadata: %ls", metaPath.c_str());
        } else {
            LOGI(L"Saved GameBanana source metadata -> %ls (id=%llu, fileId=%llu, updated=%llu)",
                 metaPath.c_str(), modId, fileId, updatedTs);
        }
    }
}

std::wstring FormatWithInt(const char* key, int val) {
    std::wstring tmpl = T(key);
    std::wstring num = std::to_wstring(val);
    size_t pos = tmpl.find(L"%d");
    if (pos != std::wstring::npos) {
        tmpl.replace(pos, 2, num);
        return tmpl;
    }
    pos = tmpl.find(L"%zu");
    if (pos != std::wstring::npos) {
        tmpl.replace(pos, 3, num);
        return tmpl;
    }
    pos = tmpl.find(L"%s");
    if (pos != std::wstring::npos) {
        tmpl.replace(pos, 2, num);
        return tmpl;
    }
    if (tmpl.empty()) return num;
    return tmpl + L" " + num;
}

std::wstring ThumbHashHex(const std::wstring& url) {
    uint64_t h = 14695981039346656037ULL;
    for (wchar_t ch : url) {
        h ^= (uint64_t)(uint16_t)ch;
        h *= 1099511628211ULL;
    }
    static const wchar_t kHex[] = L"0123456789abcdef";
    std::wstring out(16, L'0');
    for (int i = 15; i >= 0; --i) {
        out[(size_t)i] = kHex[h & 0xF];
        h >>= 4;
    }
    return out;
}

std::wstring ThumbCachePath(const std::wstring& url) {
    if (url.empty()) return L"";
    return JoinPath(JoinPath(TempDir(), L"thumbs"), ThumbHashHex(url) + L".img");
}

void FreeThumbImage(SearchPageState* st) {
    if (st->thumbImg) {
        delete st->thumbImg;
        st->thumbImg = nullptr;
    }
    st->thumbUrl.clear();
    st->thumbLocalPath.clear();
    st->thumbFailed = false;
}

Gdiplus::Image* LoadImageWithWic(const std::string& bytes) {
    if (bytes.empty() || bytes.size() > 4u * 1024u * 1024u) return nullptr;

    HRESULT hrCo = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool shouldUninit = (hrCo == S_OK || hrCo == S_FALSE);

    Gdiplus::Bitmap* result = nullptr;
    IWICImagingFactory* factory = nullptr;
    IWICStream* wicStream = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* converter = nullptr;

    HRESULT hr = CoCreateInstance(kCLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                  kIID_IWICImagingFactory, reinterpret_cast<void**>(&factory));
    if (SUCCEEDED(hr) && factory) {
        hr = factory->CreateStream(&wicStream);
        if (SUCCEEDED(hr) && wicStream) {
            hr = wicStream->InitializeFromMemory(
                reinterpret_cast<BYTE*>(const_cast<char*>(bytes.data())),
                static_cast<DWORD>(bytes.size()));
            if (SUCCEEDED(hr)) {
                hr = factory->CreateDecoderFromStream(wicStream, nullptr, WICDecodeMetadataCacheOnDemand, &decoder);
                if (SUCCEEDED(hr) && decoder) {
                    hr = decoder->GetFrame(0, &frame);
                    if (SUCCEEDED(hr) && frame) {
                        hr = factory->CreateFormatConverter(&converter);
                        if (SUCCEEDED(hr) && converter) {
                            hr = converter->Initialize(
                                frame, kGUID_WICPixelFormat32bppPBGRA,
                                WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
                            UINT w = 0, h = 0;
                            if (SUCCEEDED(hr) && SUCCEEDED(converter->GetSize(&w, &h)) &&
                                w > 0 && h > 0 && w <= 8192 && h <= 8192) {
                                auto* bmp = new Gdiplus::Bitmap(static_cast<INT>(w), static_cast<INT>(h), PixelFormat32bppPARGB);
                                if (bmp->GetLastStatus() == Gdiplus::Ok) {
                                    Gdiplus::BitmapData bd{};
                                    Gdiplus::Rect rect(0, 0, static_cast<INT>(w), static_cast<INT>(h));
                                    if (bmp->LockBits(&rect, Gdiplus::ImageLockModeWrite, PixelFormat32bppPARGB, &bd) == Gdiplus::Ok) {
                                        UINT stride = static_cast<UINT>(bd.Stride);
                                        HRESULT hrCopy = converter->CopyPixels(
                                            nullptr, stride, stride * h, static_cast<BYTE*>(bd.Scan0));
                                        bmp->UnlockBits(&bd);
                                        if (SUCCEEDED(hrCopy)) {
                                            result = bmp;
                                            bmp = nullptr;
                                        }
                                    }
                                }
                                delete bmp;
                            }
                        }
                    }
                }
            }
        }
    }

    if (converter) converter->Release();
    if (frame) frame->Release();
    if (decoder) decoder->Release();
    if (wicStream) wicStream->Release();
    if (factory) factory->Release();
    if (shouldUninit) CoUninitialize();
    return result;
}

Gdiplus::Image* LoadImageNoLock(const std::wstring& path) {
    if (path.empty() || !PathExists(path)) return nullptr;
    std::string bytes;
    if (!ReadFileBytes(path, bytes) || bytes.empty()) return nullptr;

    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes.size());
    if (hMem) {
        void* ptr = GlobalLock(hMem);
        if (!ptr) {
            GlobalFree(hMem);
        } else {
            memcpy(ptr, bytes.data(), bytes.size());
            GlobalUnlock(hMem);

            IStream* stream = nullptr;
            if (SUCCEEDED(CreateStreamOnHGlobal(hMem, TRUE, &stream)) && stream) {
                Gdiplus::Image* img = Gdiplus::Image::FromStream(stream);
                stream->Release();
                if (img && img->GetLastStatus() == Gdiplus::Ok && img->GetWidth() > 0 && img->GetHeight() > 0) {
                    return img;
                }
                delete img;
            } else {
                GlobalFree(hMem);
            }
        }
    }

    return LoadImageWithWic(bytes);
}

void SetStatus(SearchPageState* st, const std::wstring& msg, int pct = -1) {
    st->statusText = msg;
    if (st->lblStatus) {
        SetWindowTextW(st->lblStatus, msg.c_str());
    }
    if (pct >= 0 && st->progressBar) {
        st->progressPct = std::max(0, std::min(100, pct));
        SendMessageW(st->progressBar, PBM_SETPOS, (WPARAM)st->progressPct, 0);
    }
}

ModSource GetSelectedSource(const SearchPageState* st) {
    if (!st || !st->cmbSource) return ModSource::ModDB;
    LRESULT idx = SendMessageW(st->cmbSource, CB_GETCURSEL, 0, 0);
    if (idx == CB_ERR) return st->currentSrc;
    LRESULT data = SendMessageW(st->cmbSource, CB_GETITEMDATA, (WPARAM)idx, 0);
    if (data == CB_ERR) return st->currentSrc;
    return static_cast<ModSource>(data);
}

void PopulateResultsListView(SearchPageState* st);

bool IsWebOnlySource(ModSource src) {
    switch (src) {
    case ModSource::ModDB:
    case ModSource::AyakaMods:
    case ModSource::SteamWorkshop:
    case ModSource::Gta5Mods:
    case ModSource::ModTheSims:
    case ModSource::PlanetMinecraft:
    case ModSource::FlightsimTo:
    case ModSource::RuneForge:
        return true;
    default:
        return false;
    }
}

bool IsWebOnlyForGame(ModSource src, const GameDef& g) {
    if (IsWebOnlySource(src)) return true;
    switch (src) {
    case ModSource::Nexus:   // 0.0.9: domain may also come from the Search catalog (sources.json)
        return !(g.nexusDomain && g.nexusDomain[0]) && SearchCatalogGameKey(L"nexus", g.id).empty();
    case ModSource::GameBanana:   // 0.0.9 QA fix #4 (Claude): no GameBanana game id -> keyword API search returned other games' mods
        return g.gameBananaId <= 0 && SearchCatalogGameKey(L"gamebanana", g.id).empty();
    case ModSource::CurseForge:
        return g.curseforgeId <= 0;
    case ModSource::Thunderstore:
        return !(g.thunderstoreCommunity && g.thunderstoreCommunity[0]);
    default:
        return false;
    }
}

void PopulateGamesCombo(SearchPageState* st) {
    if (!st || !st->cmbGame) return;
    SendMessageW(st->cmbGame, CB_RESETCONTENT, 0, 0);
    const auto& games = Games();
    if (games.empty()) {
        st->gameIndex = -1;
        st->gameId.clear();
        return;
    }
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        st->gameIndex = 0;
    }
    for (int i = 0; i < (int)games.size(); ++i) {
        const GameDef& g = games[i];
        const wchar_t* name = (Cfg().lang == 0) ? g.nameVi : g.nameEn;
        if (!name || !name[0]) name = g.nameEn ? g.nameEn : (g.nameVi ? g.nameVi : g.id);
        int pos = (int)SendMessageW(st->cmbGame, CB_ADDSTRING, 0, (LPARAM)(name ? name : L""));
        if (pos >= 0) {
            SendMessageW(st->cmbGame, CB_SETITEMDATA, (WPARAM)pos, (LPARAM)i);
        }
    }
    int count = (int)SendMessageW(st->cmbGame, CB_GETCOUNT, 0, 0);
    int selectPos = 0;
    for (int i = 0; i < count; ++i) {
        if ((int)SendMessageW(st->cmbGame, CB_GETITEMDATA, (WPARAM)i, 0) == st->gameIndex) {
            selectPos = i;
            break;
        }
    }
    SendMessageW(st->cmbGame, CB_SETCURSEL, (WPARAM)selectPos, 0);
    st->gameId = games[st->gameIndex].id ? games[st->gameIndex].id : L"";
}

void PopulateSourcesCombo(SearchPageState* st, ModSource preferred) {
    SendMessageW(st->cmbSource, CB_RESETCONTENT, 0, 0);
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        st->hasEnabledSource = false;
        return;
    }
    const GameDef& g = games[st->gameIndex];

    int totalSrc = ModSourceCount();
    for (int s = 0; s < totalSrc; ++s) {
        if (!SourceAppliesTo(s, g)) continue;
        const wchar_t* name = ModSourceName(s);
        if (!name || !name[0]) continue;
        int pos = (int)SendMessageW(st->cmbSource, CB_ADDSTRING, 0, (LPARAM)name);
        if (pos >= 0) {
            SendMessageW(st->cmbSource, CB_SETITEMDATA, (WPARAM)pos, (LPARAM)s);
        }
    }

    int count = (int)SendMessageW(st->cmbSource, CB_GETCOUNT, 0, 0);
    if (count <= 0) {
        st->hasEnabledSource = false;
        st->items.clear();
        st->selectedIdx = -1;
        FreeThumbImage(st);
        PopulateResultsListView(st);
        SetStatus(st, TT("search.all_sources_off",
                         L"Tất cả nguồn mod đang tắt. Hãy bật ít nhất 1 nguồn trong Cài đặt.",
                         L"All mod sources are off. Enable at least one in Settings."), 0);
        return;
    }

    st->hasEnabledSource = true;
    int selectIdx = 0;
    for (int i = 0; i < count; ++i) {
        if ((ModSource)SendMessageW(st->cmbSource, CB_GETITEMDATA, (WPARAM)i, 0) == preferred) {
            selectIdx = i;
            break;
        }
    }
    // 0.0.9 QA fix #4: never preselect a source that can only open a web page for this game (LoL/W3 on GameBanana)
    if (IsWebOnlyForGame((ModSource)SendMessageW(st->cmbSource, CB_GETITEMDATA, (WPARAM)selectIdx, 0), g)) {
        for (int i = 0; i < count; ++i) {
            if (!IsWebOnlyForGame((ModSource)SendMessageW(st->cmbSource, CB_GETITEMDATA, (WPARAM)i, 0), g)) { selectIdx = i; break; }
        }
    }
    SendMessageW(st->cmbSource, CB_SETCURSEL, (WPARAM)selectIdx, 0);
    st->currentSrc = GetSelectedSource(st);
    if (st->statusText == TT("search.all_sources_off",
                             L"Tất cả nguồn mod đang tắt. Hãy bật ít nhất 1 nguồn trong Cài đặt.",
                             L"All mod sources are off. Enable at least one in Settings.")) {
        SetStatus(st, T("app.ready"), 0);
    }
}

void PopulateSortCombo(SearchPageState* st) {
    if (!st || !st->cmbSort) return;
    SendMessageW(st->cmbSort, CB_RESETCONTENT, 0, 0);
    const wchar_t* labels[3] = {
        TT("search.sort_updated", L"Mới cập nhật", L"Latest updated"),
        TT("search.sort_newest", L"Mới nhất", L"Newest"),
        TT("search.sort_best_match", L"Phù hợp nhất", L"Best match")
    };
    for (int i = 0; i < 3; ++i) {
        int pos = (int)SendMessageW(st->cmbSort, CB_ADDSTRING, 0, (LPARAM)labels[i]);
        if (pos >= 0) SendMessageW(st->cmbSort, CB_SETITEMDATA, (WPARAM)pos, (LPARAM)i);
    }
    int sel = (st->sortOrder >= 0 && st->sortOrder < 3) ? st->sortOrder : 0;
    SendMessageW(st->cmbSort, CB_SETCURSEL, (WPARAM)sel, 0);
}

int ResolveGbId(const GameDef& g) {
    return g.gameBananaId > 0 ? g.gameBananaId : _wtoi(SearchCatalogGameKey(L"gamebanana", g.id).c_str());
}

bool ShouldShowCatCombo(const SearchPageState* st) {
    if (!st || !st->cmbCat) return false;
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return false;
    if (!st->hasEnabledSource || SendMessageW(st->cmbSource, CB_GETCOUNT, 0, 0) <= 0) return false;
    return st->currentSrc == ModSource::GameBanana && ResolveGbId(games[st->gameIndex]) > 0;
}

void PopulateCatCombo(SearchPageState* st) {
    if (!st || !st->cmbCat) return;
    SendMessageW(st->cmbCat, CB_RESETCONTENT, 0, 0);
    const wchar_t* allLabel = TT("search.all_chars", L"Tất cả nhân vật", L"All characters");
    int pos0 = (int)SendMessageW(st->cmbCat, CB_ADDSTRING, 0, (LPARAM)allLabel);
    if (pos0 >= 0) SendMessageW(st->cmbCat, CB_SETITEMDATA, (WPARAM)pos0, (LPARAM)0);

    int selPos = 0;
    for (const auto& cat : st->charCategories) {
        if (cat.id <= 0 || cat.name.empty()) continue;
        int pos = (int)SendMessageW(st->cmbCat, CB_ADDSTRING, 0, (LPARAM)cat.name.c_str());
        if (pos >= 0) {
            SendMessageW(st->cmbCat, CB_SETITEMDATA, (WPARAM)pos, (LPARAM)cat.id);
            if (cat.id == st->categoryId) selPos = pos;
        }
    }
    if (selPos == 0) st->categoryId = 0;
    SendMessageW(st->cmbCat, CB_SETCURSEL, (WPARAM)selPos, 0);
}

void RefreshCharCategories(SearchPageState* st) {
    if (!st || !st->cmbCat) return;
    if (!ShouldShowCatCombo(st)) {
        ++st->catGen;
        st->categoryId = 0;
        SendMessageW(st->cmbCat, CB_SETCURSEL, 0, 0);
        return;
    }

    const auto& games = Games();
    GameDef g = games[st->gameIndex];
    int gbId = ResolveGbId(g);
    if (st->catGbId == gbId && !st->charCategories.empty()) {
        return;
    }

    st->catGbId = gbId;
    st->categoryId = 0;
    st->charCategories.clear();
    PopulateCatCombo(st);

    uint64_t gen = ++st->catGen;
    int idx = st->gameIndex;
    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, gbId, gen, g]() {
        std::vector<GbCharCategory> cats;
        std::wstring err;
        bool ok = FetchGameBananaCharCategories(g, cats, err);
        if (!*alive) return;

        auto* res = new CatWorkerResult();
        res->gameIndex = idx;
        res->gbId = gbId;
        res->gen = gen;
        res->ok = ok;
        res->categories = std::move(cats);
        res->err = std::move(err);
        if (!PostMessageW(hwnd, WM_SEARCH_CATS_DONE, 0, (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

int DetailButtonsHeight(int btnH, int btnGap, int inPad) {
    int rows = WebViewAvailable() ? 3 : 2;
    return rows * btnH + (rows - 1) * btnGap + inPad;
}

void UpdateControlsState(SearchPageState* st) {
    const auto& games = Games();
    bool hasGames = !games.empty();
    bool validGame = (st->gameIndex >= 0 && st->gameIndex < (int)games.size());
    bool hasSrc = validGame && st->hasEnabledSource && (SendMessageW(st->cmbSource, CB_GETCOUNT, 0, 0) > 0);
    bool hasSel = hasSrc && (st->selectedIdx >= 0 && st->selectedIdx < (int)st->items.size());
    bool showCat = ShouldShowCatCombo(st);
    COLORREF acc = CurrentGameAccent(st);

    SetRowAccent(st->btnSearch, acc);
    SetRowAccent(st->btnInstall, acc);
    if (st->btnOpenSettings) SetRowAccent(st->btnOpenSettings, acc);

    if (st->cmbGame) EnableWindow(st->cmbGame, !st->busy && hasGames);
    EnableWindow(st->cmbSource, !st->busy && hasSrc);
    EnableWindow(st->editQuery, !st->busy && hasSrc);
    if (st->cmbSort) EnableWindow(st->cmbSort, !st->busy && hasSrc);
    if (st->cmbCat) {
        ShowWindow(st->cmbCat, showCat ? SW_SHOW : SW_HIDE);
        EnableWindow(st->cmbCat, !st->busy && showCat);
    }
    SetRowEnabled(st->btnSearch, !st->busy && hasSrc);
    SetRowEnabled(st->btnOpenWeb, !st->busy && hasSrc);
    SetRowEnabled(st->btnBack, validGame);

    if (st->lblSourceHome) {
        const wchar_t* home = hasSrc ? ModSourceHome(static_cast<int>(st->currentSrc)) : L"";
        bool showHome = hasSrc && home && home[0];
        SetWindowTextW(st->lblSourceHome, showHome ? home : L"");
        ShowWindow(st->lblSourceHome, showHome ? SW_SHOW : SW_HIDE);
        InvalidateRect(st->lblSourceHome, nullptr, TRUE);
    }

    SetRowEnabled(st->btnInstall, !st->busy && hasSel);
    SetRowEnabled(st->suggestionInstall, !st->busy && !st->suggestions.empty());
    const bool webOnly = hasSrc && validGame && IsWebOnlyForGame(st->currentSrc, games[st->gameIndex]);
    const bool canOpenPage = webOnly || (hasSel && !st->items[st->selectedIdx].url.empty());
    const bool wvAvail = WebViewAvailable();
    if (st->btnOpenInApp) {
        ShowWindow(st->btnOpenInApp, wvAvail ? SW_SHOW : SW_HIDE);
        SetRowEnabled(st->btnOpenInApp, wvAvail && canOpenPage);
    }
    SetRowEnabled(st->btnOpenPage, canOpenPage);
    if (webOnly) {
        SetWindowTextW(st->fullDetail, TT("search.no_detail_api",
            L"Nguồn này không có API — mở trang web để xem chi tiết",
            L"This source has no API — open its website for details"));
        ShowWindow(st->fullDetail, SW_SHOW);
    } else if (!hasSel) {
        ShowWindow(st->fullDetail, SW_HIDE);
    }

    SetRowEnabled(st->btnPrev, !st->busy && hasSrc && st->page > 1);
    SetRowEnabled(st->btnNext, !st->busy && hasSrc && !st->items.empty());

    if (st->btnOpenSettings) {
        bool showSettings = (!hasGames || (validGame && !hasSrc));
        ShowWindow(st->btnOpenSettings, showSettings ? SW_SHOW : SW_HIDE);
        SetRowEnabled(st->btnOpenSettings, showSettings);
    }

    SetWindowTextW(st->lblPage, FormatWithInt("search.page", st->page).c_str());
    InvalidateRect(st->hwnd, &st->headerRect, FALSE);
}

void SetBusy(SearchPageState* st, bool busy, const std::wstring& status = L"") {
    st->busy = busy;
    if (!status.empty()) {
        SetStatus(st, status, busy ? 0 : 100);
    } else if (!busy && st->progressBar) {
        SendMessageW(st->progressBar, PBM_SETPOS, 0, 0);
    }
    UpdateControlsState(st);
}

void FetchSelectedDetail(SearchPageState* st);
void LayoutPage(SearchPageState* st);

void UpdateThumbnailForSelection(SearchPageState* st) {
    std::wstring desiredUrl;
    if (st->selectedIdx >= 0 && st->selectedIdx < (int)st->items.size()) {
        desiredUrl = st->items[st->selectedIdx].thumbUrl;
    }

    if (st->image < st->detail.images.size()) desiredUrl = st->detail.images[st->image];
    if (desiredUrl.empty()) {
        FreeThumbImage(st);
        InvalidateRect(st->hwnd, &st->detailRect, FALSE);
        return;
    }

    if (desiredUrl == st->thumbUrl && (st->thumbImg || st->thumbFailed)) {
        InvalidateRect(st->hwnd, &st->detailRect, FALSE);
        return;
    }

    FreeThumbImage(st);
    st->thumbUrl = desiredUrl;

    if (st->failedThumbs.find(desiredUrl) != st->failedThumbs.end()) {
        st->thumbFailed = true;
        InvalidateRect(st->hwnd, &st->detailRect, FALSE);
        return;
    }

    std::wstring localPath = ThumbCachePath(desiredUrl);
    st->thumbLocalPath = localPath;

    if (!localPath.empty() && PathExists(localPath)) {
        st->thumbImg = LoadImageNoLock(localPath);
        if (st->thumbImg) {
            InvalidateRect(st->hwnd, &st->detailRect, FALSE);
            return;
        }
        DeleteFileW(localPath.c_str());
    }

    InvalidateRect(st->hwnd, &st->detailRect, FALSE);

    if (st->thumbsInFlight.find(desiredUrl) != st->thumbsInFlight.end()) {
        return;
    }
    st->thumbsInFlight.insert(desiredUrl);

    auto alive = st->alive;
    HWND hwnd = st->hwnd;
    std::thread([alive, hwnd, desiredUrl, localPath]() {
        auto tryDownloadAndDecode = [](const std::wstring& tryUrl, const std::wstring& cachePath, DWORD& outStatus) -> bool {
            outStatus = 0;
            if (cachePath.empty()) return false;
            if (PathExists(cachePath)) {
                Gdiplus::Image* cachedImg = LoadImageNoLock(cachePath);
                if (cachedImg) {
                    delete cachedImg;
                    return true;
                }
                DeleteFileW(cachePath.c_str());
            }
            std::wstring err;
            if (!DownloadThumbImage(tryUrl, cachePath, outStatus, err)) {
                return false;
            }
            Gdiplus::Image* decoded = LoadImageNoLock(cachePath);
            if (decoded) {
                delete decoded;
                return true;
            }
            DeleteFileW(cachePath.c_str());
            return false;
        };

        DWORD status = 0;
        std::wstring finalPath = localPath;
        bool ok = tryDownloadAndDecode(desiredUrl, localPath, status);
        if (!ok) {
            std::wstring fallbackUrl = LookupThumbFallbackUrl(desiredUrl);
            if (!fallbackUrl.empty() && fallbackUrl != desiredUrl) {
                DWORD fbStatus = 0;
                std::wstring fbPath = ThumbCachePath(fallbackUrl);
                if (tryDownloadAndDecode(fallbackUrl, fbPath, fbStatus)) {
                    ok = true;
                    finalPath = fbPath;
                } else if (fbStatus != 0) {
                    status = fbStatus;
                }
            }
        }
        if (!ok) {
            LOGW(L"Thumb load failed (HTTP %lu): %ls", status, desiredUrl.c_str());
        }

        if (!*alive) return;
        auto* res = new ThumbWorkerResult();
        res->url = desiredUrl;
        res->localPath = finalPath;
        res->status = status;
        res->ok = ok;
        if (!PostMessageW(hwnd, WM_SEARCH_THUMB_DONE, 0, (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void SetupColumns(HWND lv) {
    const char* keys[5] = {
        "search.col_name",
        "search.col_author",
        "search.col_likes",
        "search.col_downloads",
        "search.col_category"
    };
    int widths[5] = { S(210), S(115), S(68), S(82), S(115) };

    HWND hdr = ListView_GetHeader(lv);
    int existing = hdr ? Header_GetItemCount(hdr) : 0;

    for (int i = 0; i < 5; ++i) {
        std::wstring title = T(keys[i]);
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        col.cx = widths[i];
        col.iSubItem = i;
        col.pszText = const_cast<wchar_t*>(title.c_str());
        if (i < existing) {
            col.mask = LVCF_TEXT;
            ListView_SetColumn(lv, i, &col);
        } else {
            ListView_InsertColumn(lv, i, &col);
        }
    }
}

void PopulateResultsListView(SearchPageState* st) {
    st->rebuildingResults = true;
    SendMessageW(st->lvResults, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(st->lvResults);

    for (int i = 0; i < (int)st->items.size(); ++i) {
        const ModSearchItem& m = st->items[i];
        std::wstring dispName = m.nsfw ? (L"[18+] " + m.name) : m.name;
        std::wstring likesStr = std::to_wstring(m.likes);
        std::wstring dlStr = std::to_wstring(m.downloads ? m.downloads : m.views); // GameBanana search has no download count -> show views

        LVITEMW lv{};
        lv.mask = LVIF_TEXT | LVIF_PARAM;
        lv.iItem = i;
        lv.iSubItem = 0;
        lv.pszText = const_cast<wchar_t*>(dispName.c_str());
        lv.lParam = (LPARAM)i;
        int row = ListView_InsertItem(st->lvResults, &lv);
        if (row >= 0) {
            ListView_SetItemText(st->lvResults, row, 1, const_cast<wchar_t*>(m.author.c_str()));
            ListView_SetItemText(st->lvResults, row, 2, const_cast<wchar_t*>(likesStr.c_str()));
            ListView_SetItemText(st->lvResults, row, 3, const_cast<wchar_t*>(dlStr.c_str()));
            ListView_SetItemText(st->lvResults, row, 4, const_cast<wchar_t*>(m.category.c_str()));
        }
    }

    st->selectedIdx = -1;
    if (!st->items.empty()) {
        ListView_SetItemState(st->lvResults, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        st->selectedIdx = 0;
    }

    SendMessageW(st->lvResults, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->lvResults, nullptr, TRUE);

    st->rebuildingResults = false;
    FetchSelectedDetail(st);
    UpdateControlsState(st);
}

void FetchSelectedDetail(SearchPageState* st) {
    const bool selected = st->selectedIdx >= 0 && st->selectedIdx < static_cast<int>(st->items.size());
    const auto item = selected ? st->items[st->selectedIdx] : ModSearchItem{};
    auto key = selected ? std::to_wstring(st->searchGen) + L":" + std::to_wstring(st->selectedIdx) + L":" + item.url : L"";
    if (key == st->detailKey) return;
    st->detailKey = std::move(key);
    const uint64_t generation = ++st->detailGeneration;
    st->detail = {};
    st->detailReady = false;
    st->image = 0;
    ShowWindow(st->previousImage, SW_HIDE);
    ShowWindow(st->nextImage, SW_HIDE);
    ShowWindow(st->fullDetail, selected ? SW_SHOW : SW_HIDE);
    ShowWindow(st->allShots, selected ? SW_SHOW : SW_HIDE);
    LayoutPage(st);
    UpdateThumbnailForSelection(st);
    if (!selected) return;
    auto loading = item.name + L"\r\n" + TT("search.loading_detail", L"Đang tải chi tiết…", L"Loading details…");
    SetWindowTextW(st->fullDetail, loading.c_str());
    std::thread([alive = st->alive, hwnd = st->hwnd, generation, item] {
        auto res = std::make_unique<DetailResult>();
        res->generation = generation;
        res->ok = GetModDetail(item, res->detail, res->error);
        if (*alive && PostMessageW(hwnd, WM_SEARCH_DETAIL_DONE, 0, reinterpret_cast<LPARAM>(res.get()))) res.release();
    }).detach();
}

void RefreshSuggestions(SearchPageState* st) {
    auto& rows = st->suggestions;
    rows.clear();
    SendMessageW(st->suggestionCombo, CB_RESETCONTENT, 0, 0);
    if (Cfg().suggestedMods) {
        for (const auto& item : SuggestedMods()) {
            if (!IEquals(st->gameId, item.gameId) || (item.nsfw && !Cfg().showNsfw)) continue;
            rows.push_back(&item);
            auto title = std::wstring(item.name) + L" · " + item.author;
            SendMessageW(st->suggestionCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(title.c_str()));
        }
    }
    SendMessageW(st->suggestionCombo, CB_SETCURSEL, 0, 0);
    SetRowEnabled(st->suggestionInstall, !st->busy && !rows.empty());
    for (HWND h : {st->suggestionLabel, st->suggestionCombo, st->suggestionInstall})
        ShowWindow(h, rows.empty() ? SW_HIDE : SW_SHOW);
}

int MeasureWidth(HDC hdc, HFONT font, const std::wstring& text, int minW, int padX) {
    HFONT old = (HFONT)SelectObject(hdc, font);
    SIZE sz{};
    GetTextExtentPoint32W(hdc, text.c_str(), (int)text.size(), &sz);
    SelectObject(hdc, old);
    return std::max(minW, (int)sz.cx + padX);
}

void LayoutPage(SearchPageState* st) {
    RECT rc{};
    GetClientRect(st->hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    int pad = S(16);
    int gap = S(8);
    int y = pad;

    // 1. Header
    int titleH = S(30);
    st->headerRect = { pad, y, w - pad, y + titleH };
    y += titleH + S(10);

    // 2. Top bars:
    //    Row 1: Game Combo + Source Combo + Source Home URL + Back
    //    Row 2: Search Edit + Search + Open Web
    HDC hdc = GetDC(st->hwnd);
    HFONT btnFont = Th().fontBold ? Th().fontBold : Th().font;
    HFONT uiFont = Th().font;

    int btnH = RowPreferredHeight(RowKind::Button);
    int editH = std::max(S(26), btnH - S(2));
    int cmbH = S(26);
    int availW = w - 2 * pad;

    int lblGameW = MeasureWidth(hdc, uiFont, TT("search.game", L"Trò chơi:", L"Game:"), S(40), S(6));
    int cmbGameW = S(170);
    int lblSrcW = MeasureWidth(hdc, uiFont, T("search.source"), S(44), S(6));
    int cmbSrcW = S(148);
    int wSearch = MeasureWidth(hdc, btnFont, T("search.btn_search"), S(78), S(24));
    int wOpenWeb = MeasureWidth(hdc, btnFont, T("search.btn_open_web"), S(96), S(24));
    int wBack = MeasureWidth(hdc, btnFont, T("search.btn_back"), S(76), S(24));

    int x = pad;
    if (st->lblGame) MoveWindow(st->lblGame, x, y + (btnH - S(18)) / 2, lblGameW, S(18), TRUE);
    x += lblGameW + S(4);
    if (st->cmbGame) MoveWindow(st->cmbGame, x, y + (btnH - cmbH) / 2, cmbGameW, S(240), TRUE);
    x += cmbGameW + S(10);

    MoveWindow(st->lblSource, x, y + (btnH - S(18)) / 2, lblSrcW, S(18), TRUE);
    x += lblSrcW + S(4);
    MoveWindow(st->cmbSource, x, y + (btnH - cmbH) / 2, cmbSrcW, S(260), TRUE);
    x += cmbSrcW + S(10);

    int backX = std::max(x + S(8), w - pad - wBack);
    MoveWindow(st->btnBack, backX, y, wBack, btnH, TRUE);
    int homeW = backX - S(8) - x;
    if (st->lblSourceHome) {
        if (homeW >= S(70)) {
            MoveWindow(st->lblSourceHome, x, y + (btnH - S(18)) / 2, homeW, S(18), TRUE);
        } else {
            MoveWindow(st->lblSourceHome, 0, 0, 0, 0, FALSE);
        }
    }
    y += btnH + S(8);

    bool showCat = ShouldShowCatCombo(st);
    int cmbSortW = S(132);
    int cmbCatW = showCat ? S(156) : 0;
    int catExtra = showCat ? (cmbCatW + S(8)) : 0;
    int editW = std::max(S(100), availW - (cmbSortW + S(8) + catExtra + wSearch + S(6) + wOpenWeb + S(8)));
    MoveWindow(st->editQuery, pad, y + (btnH - editH) / 2, editW, editH, TRUE);
    int rx = pad + editW + S(8);
    if (st->cmbSort) {
        MoveWindow(st->cmbSort, rx, y + (btnH - cmbH) / 2, cmbSortW, S(200), TRUE);
        rx += cmbSortW + S(8);
    }
    if (st->cmbCat) {
        if (showCat) {
            MoveWindow(st->cmbCat, rx, y + (btnH - cmbH) / 2, cmbCatW, S(280), TRUE);
            rx += cmbCatW + S(8);
        } else {
            MoveWindow(st->cmbCat, 0, 0, 0, 0, FALSE);
        }
    }
    MoveWindow(st->btnSearch, rx, y, wSearch, btnH, TRUE); rx += wSearch + S(6);
    MoveWindow(st->btnOpenWeb, rx, y, wOpenWeb, btnH, TRUE);
    y += btnH + S(10);

    RefreshSuggestions(st);
    if (!st->suggestions.empty()) {
        MoveWindow(st->suggestionLabel, pad, y + S(4), S(110), S(22), TRUE);
        MoveWindow(st->suggestionCombo, pad + S(115), y, std::max(S(100), availW - S(215)), S(200), TRUE);
        MoveWindow(st->suggestionInstall, w - pad - S(90), y, S(90), btnH, TRUE);
        y += btnH + S(8);
    }

    // 3. Bottom bar: Prev | Page | Next | Status | Progress
    int botH = std::max(btnH, S(30));
    int botY = std::max(y + S(120), h - pad - botH);

    int wPrev = MeasureWidth(hdc, btnFont, T("search.prev"), S(70), S(20));
    int wPage = MeasureWidth(hdc, uiFont, FormatWithInt("search.page", st->page), S(64), S(12));
    int wNext = MeasureWidth(hdc, btnFont, T("search.next"), S(70), S(20));
    int progW = std::min(S(190), std::max(S(100), w / 5));
    int progH = S(14);

    int bx = pad;
    MoveWindow(st->btnPrev, bx, botY, wPrev, btnH, TRUE); bx += wPrev + S(6);
    MoveWindow(st->lblPage, bx, botY + (btnH - S(18)) / 2, wPage, S(18), TRUE); bx += wPage + S(6);
    MoveWindow(st->btnNext, bx, botY, wNext, btnH, TRUE); bx += wNext + S(12);

    int statusW = std::max(S(60), (w - pad - progW - gap) - bx);
    MoveWindow(st->lblStatus, bx, botY + (btnH - S(18)) / 2, statusW, S(18), TRUE);
    MoveWindow(st->progressBar, w - pad - progW, botY + (btnH - progH) / 2, progW, progH, TRUE);

    ReleaseDC(st->hwnd, hdc);

    // 4. Main area: ListView + right detail/preview panel (~270 px)
    int midH = std::max(S(120), botY - S(10) - y);
    int detailW = (w >= S(700)) ? S(270) : std::max(S(200), w / 3);
    int lvW = std::max(S(180), w - 2 * pad - detailW - gap);

    MoveWindow(st->lvResults, pad, y, lvW, midH, TRUE);
    st->detailRect = { pad + lvW + gap, y, w - pad, y + midH };

    // Action buttons inside bottom of detail panel
    int inPad = S(12);
    int detailInnerW = std::max<int>(S(80), (int)(st->detailRect.right - st->detailRect.left) - 2 * inPad);
    int btnGap = S(6);
    int btnsAreaH = DetailButtonsHeight(btnH, btnGap, inPad);
    int btnAreaTop = st->detailRect.bottom - btnsAreaH;
    MoveWindow(st->btnInstall, st->detailRect.left + inPad, btnAreaTop, detailInnerW, btnH, TRUE);
    if (WebViewAvailable() && st->btnOpenInApp) {
        MoveWindow(st->btnOpenInApp, st->detailRect.left + inPad, btnAreaTop + btnH + btnGap, detailInnerW, btnH, TRUE);
        MoveWindow(st->btnOpenPage, st->detailRect.left + inPad, btnAreaTop + 2 * (btnH + btnGap), detailInnerW, btnH, TRUE);
    } else {
        MoveWindow(st->btnOpenPage, st->detailRect.left + inPad, btnAreaTop + btnH + btnGap, detailInnerW, btnH, TRUE);
    }

    {
        int ph = st->detailRect.bottom - st->detailRect.top;
        int availH = std::max(S(60), ph - inPad - btnsAreaH);
        int imgBoxH = std::max(S(80), std::min(S(155), (availH * 42) / 100));
        int settingsBtnY = std::min<int>(btnAreaTop - btnH - btnGap, (int)st->detailRect.top + inPad + imgBoxH + S(12));
        const auto panelX = st->detailRect.left + inPad;
        MoveWindow(st->btnOpenSettings, panelX, settingsBtnY, detailInnerW, btnH, TRUE);
        MoveWindow(st->previousImage, panelX, st->detailRect.top + inPad, S(30), S(24), TRUE);
        MoveWindow(st->nextImage, panelX + detailInnerW - S(30), st->detailRect.top + inPad, S(30), S(24), TRUE);
        const int textTop = st->detailRect.top + inPad + imgBoxH + S(4);
        MoveWindow(st->allShots, panelX, btnAreaTop - S(33), detailInnerW, S(32), TRUE);
        const int detailBottom = btnAreaTop - (IsWindowVisible(st->allShots) ? S(37) : S(4));
        MoveWindow(st->fullDetail, panelX, textTop, detailInnerW, std::max(0, detailBottom - textTop), TRUE);
    }

    // Adjust col 0 width gently to fill available ListView space
    int fixedCols = S(115) + S(68) + S(82) + S(115) + S(24);
    int col0 = std::max(S(160), lvW - fixedCols);
    ListView_SetColumnWidth(st->lvResults, 0, col0);
}

void PaintPage(SearchPageState* st, HDC hdc, const RECT& rc) {
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP bmp = memDC ? CreateCompatibleBitmap(hdc, w, h) : nullptr;
    HBITMAP oldBmp = (memDC && bmp) ? (HBITMAP)SelectObject(memDC, bmp) : nullptr;
    HDC drawDC = (memDC && bmp) ? memDC : hdc;

    FillRect(drawDC, &rc, Th().bgBrush);

    {
        Gdiplus::Graphics gfx(drawDC);
        gfx.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        gfx.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);

        // 1. Header: accent dot + game title + search.title
        COLORREF acc = CurrentGameAccent(st);
        int dotSz = S(12);
        int hdrH = st->headerRect.bottom - st->headerRect.top;
        int dotY = st->headerRect.top + (hdrH - dotSz) / 2;

        Gdiplus::Color accColor(255, GetRValue(acc), GetGValue(acc), GetBValue(acc));
        Gdiplus::SolidBrush accBrush(accColor);
        gfx.FillEllipse(&accBrush, (Gdiplus::REAL)st->headerRect.left, (Gdiplus::REAL)dotY,
                        (Gdiplus::REAL)dotSz, (Gdiplus::REAL)dotSz);

        std::wstring hdrText = T("search.title");
        const auto& games = Games();
        if (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) {
            const GameDef& g = games[st->gameIndex];
            const wchar_t* gName = (Cfg().lang == 0) ? g.nameVi : g.nameEn;
            hdrText = std::wstring(gName) + L"  —  " + T("search.title");
        }
        RECT titleRc = st->headerRect;
        titleRc.left += dotSz + S(8);
        SetBkMode(drawDC, TRANSPARENT);
        SetTextColor(drawDC, Th().text);
        HFONT oldF = (HFONT)SelectObject(drawDC, Th().fontTitle);
        DrawTextW(drawDC, hdrText.c_str(), -1, &titleRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        SelectObject(drawDC, oldF);

        // 2. Right Detail / Preview Panel
        int pw = st->detailRect.right - st->detailRect.left;
        int ph = st->detailRect.bottom - st->detailRect.top;
        if (pw > S(40) && ph > S(40)) {
            Gdiplus::Color panelCol(255, GetRValue(Th().panel), GetGValue(Th().panel), GetBValue(Th().panel));
            Gdiplus::Color borderCol(255, GetRValue(Th().border), GetGValue(Th().border), GetBValue(Th().border));
            Gdiplus::Color bgCol(255, GetRValue(Th().bg), GetGValue(Th().bg), GetBValue(Th().bg));
            Gdiplus::SolidBrush panelBrush(panelCol);
            Gdiplus::SolidBrush bgBrushG(bgCol);
            Gdiplus::Pen borderPen(borderCol, 1.0f);

            gfx.FillRectangle(&panelBrush, (INT)st->detailRect.left, (INT)st->detailRect.top, (INT)pw, (INT)ph);
            gfx.DrawRectangle(&borderPen, (INT)st->detailRect.left, (INT)st->detailRect.top, (INT)(pw - 1), (INT)(ph - 1));

            int inPad = S(12);
            int btnH = RowPreferredHeight(RowKind::Button);
            int btnsAreaH = DetailButtonsHeight(btnH, S(6), inPad);
            int availH = std::max(S(60), ph - inPad - btnsAreaH);

            int imgBoxW = std::max(S(40), pw - 2 * inPad);
            int imgBoxH = std::max(S(80), std::min(S(155), (availH * 42) / 100));

            RECT imgRc = {
                st->detailRect.left + inPad,
                st->detailRect.top + inPad,
                st->detailRect.left + inPad + imgBoxW,
                st->detailRect.top + inPad + imgBoxH
            };
            st->thumbRect = imgRc;

            gfx.FillRectangle(&bgBrushG, (INT)imgRc.left, (INT)imgRc.top, (INT)imgBoxW, (INT)imgBoxH);
            gfx.DrawRectangle(&borderPen, (INT)imgRc.left, (INT)imgRc.top, (INT)(imgBoxW - 1), (INT)(imgBoxH - 1));

            SetBkMode(drawDC, TRANSPARENT);

            if (st->selectedIdx >= 0 && st->selectedIdx < (int)st->items.size()) {
                const ModSearchItem& m = st->items[st->selectedIdx];
                if (st->thumbImg) {
                    UINT iw = st->thumbImg->GetWidth();
                    UINT ih = st->thumbImg->GetHeight();
                    if (iw > 0 && ih > 0) {
                        double sx = (double)(imgBoxW - S(4)) / (double)iw;
                        double sy = (double)(imgBoxH - S(4)) / (double)ih;
                        double scale = std::min(sx, sy);
                        int dw = std::max(1, (int)(iw * scale));
                        int dh = std::max(1, (int)(ih * scale));
                        int dx = imgRc.left + (imgBoxW - dw) / 2;
                        int dy = imgRc.top + (imgBoxH - dh) / 2;
                        gfx.DrawImage(st->thumbImg, (INT)dx, (INT)dy, (INT)dw, (INT)dh);
                    }
                } else {
                    SetTextColor(drawDC, Th().subtext);
                    HFONT oldTf = (HFONT)SelectObject(drawDC, Th().fontSmall);
                    const wchar_t* noImgTxt = (m.thumbUrl.empty() || st->thumbFailed ||
                                               st->failedThumbs.find(m.thumbUrl) != st->failedThumbs.end())
                                              ? TT("search.no_image", L"Không có ảnh", L"No image")
                                              : T("search.no_thumb");
                    DrawTextW(drawDC, noImgTxt, -1, &imgRc, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
                    SelectObject(drawDC, oldTf);
                }

                int infoTop = imgRc.bottom + S(10);
                int infoBottom = st->detailRect.bottom - btnsAreaH - S(6);
                int infoL = st->detailRect.left + inPad;
                int infoR = st->detailRect.right - inPad;

                auto drawWrapped = [&](const std::wstring& txt, HFONT f, COLORREF col, int maxH) {
                    if (txt.empty() || infoTop >= infoBottom) return;
                    RECT tr = { infoL, infoTop, infoR, std::min(infoBottom, infoTop + maxH) };
                    SetTextColor(drawDC, col);
                    HFONT oldIf = (HFONT)SelectObject(drawDC, f);
                    int used = DrawTextW(drawDC, txt.c_str(), -1, &tr, DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS | DT_NOPREFIX);
                    SelectObject(drawDC, oldIf);
                    infoTop += used + S(4);
                };

                if (m.nsfw && infoTop < infoBottom) {
                    const wchar_t* badgeTxt = TT("search.nsfw_badge", L"18+", L"18+");
                    HFONT badgeFont = Th().fontBold ? Th().fontBold : Th().font;
                    HFONT oldBf = (HFONT)SelectObject(drawDC, badgeFont);
                    SIZE bsz{};
                    GetTextExtentPoint32W(drawDC, badgeTxt, (int)wcslen(badgeTxt), &bsz);
                    SelectObject(drawDC, oldBf);

                    int pillW = bsz.cx + S(12);
                    int pillH = std::max<int>(S(18), (int)bsz.cy + S(4));
                    int nameMaxR = std::max(infoL + S(40), infoR - pillW - S(6));

                    HFONT nameFont = Th().fontBold ? Th().fontBold : Th().font;
                    HFONT oldNf = (HFONT)SelectObject(drawDC, nameFont);
                    SIZE nsz{};
                    GetTextExtentPoint32W(drawDC, m.name.c_str(), (int)m.name.size(), &nsz);
                    RECT nameRc = { infoL, infoTop, nameMaxR, std::min(infoBottom, infoTop + S(40)) };
                    SetTextColor(drawDC, Th().text);
                    int used = DrawTextW(drawDC, m.name.c_str(), -1, &nameRc, DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS | DT_NOPREFIX);
                    SelectObject(drawDC, oldNf);

                    int pillX = (nsz.cx <= (nameMaxR - infoL)) ? (infoL + (int)nsz.cx + S(6)) : (infoR - pillW);
                    int pillY = infoTop;
                    Gdiplus::Color dngCol(255, GetRValue(Th().danger), GetGValue(Th().danger), GetBValue(Th().danger));
                    Gdiplus::SolidBrush dngBrush(dngCol);
                    Gdiplus::GraphicsPath pillPath;
                    int d = std::min(S(8), std::min(pillW, pillH));
                    if (d < 2) d = 2;
                    pillPath.AddArc(pillX, pillY, d, d, 180, 90);
                    pillPath.AddArc(pillX + pillW - d, pillY, d, d, 270, 90);
                    pillPath.AddArc(pillX + pillW - d, pillY + pillH - d, d, d, 0, 90);
                    pillPath.AddArc(pillX, pillY + pillH - d, d, d, 90, 90);
                    pillPath.CloseFigure();
                    gfx.FillPath(&dngBrush, &pillPath);

                    RECT pillRc = { pillX, pillY, pillX + pillW, pillY + pillH };
                    SetTextColor(drawDC, RGB(255, 255, 255));
                    oldBf = (HFONT)SelectObject(drawDC, badgeFont);
                    DrawTextW(drawDC, badgeTxt, -1, &pillRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                    SelectObject(drawDC, oldBf);

                    infoTop += std::max(used, pillH) + S(4);
                } else {
                    drawWrapped(m.name, Th().fontBold, Th().text, S(40));
                }
                if (!m.author.empty()) {
                    drawWrapped(m.author, Th().fontSmall, Th().subtext, S(20));
                }
                if (!m.category.empty()) {
                    drawWrapped(m.category, Th().fontSmall, Th().subtext, S(20));
                }

                std::wstring stats = std::wstring(T("search.col_likes")) + L": " + std::to_wstring(m.likes) +
                                     L"  |  " + T("search.col_downloads") + L": " + std::to_wstring(m.downloads ? m.downloads : m.views);
                drawWrapped(stats, Th().fontSmall, acc, S(22));

                if (!m.summary.empty() && infoTop < infoBottom) {
                    drawWrapped(m.summary, Th().fontSmall, Th().text, infoBottom - infoTop);
                }
            } else {
                SetTextColor(drawDC, Th().subtext);
                HFONT oldSf = (HFONT)SelectObject(drawDC, Th().font);
                bool hasGames = !Games().empty();
                bool validGame = (st->gameIndex >= 0 && st->gameIndex < (int)Games().size());
                const wchar_t* promptTxt = !hasGames
                    ? TT("search.no_games",
                         L"Chưa có extension game nào được cài.",
                         L"No game extensions installed yet.")
                    : (validGame && !st->hasEnabledSource)
                    ? TT("search.all_sources_off",
                         L"Tất cả nguồn mod đang tắt. Hãy bật ít nhất 1 nguồn trong Cài đặt.",
                         L"All mod sources are off. Enable at least one in Settings.")
                    : T("search.select_prompt");
                DrawTextW(drawDC, promptTxt, -1, &imgRc, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
                SelectObject(drawDC, oldSf);
            }
        }
    }

    if (memDC && bmp) {
        BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
        SelectObject(memDC, oldBmp);
        DeleteObject(bmp);
    }
    if (memDC) DeleteDC(memDC);
}

void StartSearch(SearchPageState* st, int targetPage) {
    if (st->busy) {
        SetStatus(st, T("err.busy"));
        return;
    }
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;

    ModSource src = GetSelectedSource(st);
    st->currentSrc = src;
    std::wstring query = GetWindowTextStr(st->editQuery);
    st->lastQuery = query;
    int idx = st->gameIndex;
    GameDef g = games[idx];

    if (src == ModSource::AyakaMods && !Cfg().showNsfw) {
        SetStatus(st, T("search.source_disabled"));
        return;
    }

    if (IsWebOnlyForGame(src, g)) {
        std::wstring webUrl = ModSearchWebUrl(src, g, query);
        if (WebViewAvailable()) {
            if (!webUrl.empty()) OpenModBrowser(st->hwnd, &games[idx], src, webUrl);
            SetStatus(st, TT("search.opened_in_app",
                             L"Đã mở trình duyệt trong ứng dụng.",
                             L"Opened in-app mod browser."));
            return;
        }
        if (src == ModSource::ModDB) {
            if (!webUrl.empty()) OpenUrl(webUrl);
            SetStatus(st, T("search.moddb_web_only"));
            return;
        }
        if (src == ModSource::AyakaMods) {
            const wchar_t* prompt = TT("search.ayakamods_web_only",
                L"AyakaMods không có API công khai. Mở trang tìm kiếm AyakaMods trong trình duyệt?",
                L"AyakaMods has no public API. Open AyakaMods search in your browser?");
            SetStatus(st, prompt);
            if (Msg(st->hwnd, prompt, MB_YESNO | MB_ICONQUESTION) == IDYES) {
                if (!webUrl.empty()) OpenUrl(webUrl);
            }
            return;
        }
        if (!webUrl.empty()) OpenUrl(webUrl);
        SetStatus(st, TT("search.opened_web",
                         L"Đã mở trang tìm kiếm trong trình duyệt.",
                         L"Opened search page in your browser."));
        return;
    }

    int page = std::max(1, targetPage);
    int sortOrder = st->sortOrder;
    int categoryId = (src == ModSource::GameBanana) ? st->categoryId : 0;
    uint64_t gen = ++st->searchGen;
    SetBusy(st, true, T("search.searching"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, gen, src, g, query, page, sortOrder, categoryId]() {
        std::vector<ModSearchItem> items;
        std::wstring err;
        bool ok = SearchModsWithCategory(src, g, query, page, sortOrder, categoryId, items, err);
        if (!*alive) return;

        auto* res = new SearchWorkerResult();
        res->gameIndex = idx;
        res->gen = gen;
        res->src = src;
        res->page = page;
        res->ok = ok;
        res->items = std::move(items);
        res->err = std::move(err);
        if (!PostMessageW(hwnd, WM_YOMI_SEARCH, 0, (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void StartDownloadAndInstall(SearchPageState* st, const ModSearchItem& item, const ModFileItem& file) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    int idx = st->gameIndex;
    GameDef g = games[idx];

    const bool allShots = SendMessageW(st->allShots, BM_GETCHECK, 0, 0) == BST_CHECKED;
    const bool cachedDetail = st->detailReady && st->selectedIdx >= 0 &&
        st->selectedIdx < static_cast<int>(st->items.size()) &&
        st->items[st->selectedIdx].src == item.src && st->items[st->selectedIdx].id == item.id &&
        st->items[st->selectedIdx].url == item.url;
    ModDetail detail = cachedDetail ? st->detail : ModDetail{};
    SetBusy(st, true, T("search.downloading"));
    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, item, file, allShots, cachedDetail, detail = std::move(detail)]() mutable {
        const bool standalonePak = EndsWithStrI(file.name, L".pak");
        const bool trackGb = item.src == ModSource::GameBanana && !item.id.empty() && !standalonePak;
        std::set<std::wstring> beforeScanPaths;
        std::set<std::wstring> beforeTopDirs;
        ULONGLONG modId = 0;
        ULONGLONG fileId = 0;
        ULONGLONG updatedTs = 0;

        if (!standalonePak) SnapshotModInstallTargets(g, beforeScanPaths, beforeTopDirs);
        if (trackGb) {
            modId = ParseStrictU64(item.id);
            fileId = ExtractGbFileIdFromUrl(file.url);
            if (modId > 0) {
                std::string profileJson;
                std::wstring profileErr;
                std::wstring profileUrl = L"https://gamebanana.com/apiv11/Mod/" + std::to_wstring(modId) + L"/ProfilePage";
                if (HttpGetString(profileUrl, profileJson, profileErr)) {
                    JVal root;
                    if (ParseJson(profileJson, root) && root.type == JVal::Obj) {
                        updatedTs = JsonU64Val(&root, "_tsDateUpdated");
                        if (updatedTs == 0) {
                            updatedTs = JsonU64Val(&root, "_tsDateAdded");
                        }
                        if (fileId == 0) {
                            fileId = FindGbFileIdInProfile(&root, file.url, file.name);
                        }
                    }
                } else {
                    LOGW(L"GameBanana ProfilePage fetch failed for mod %llu: %ls", modId, profileErr.c_str());
                }
            }
        }

        std::wstring err;
        bool ok = DownloadAndInstallMod(g, file, [&](int pct, const std::wstring& msg) {
            std::wstring label = msg.empty() ? (pct < 85 ? T("search.downloading") : T("search.installing")) : msg;
            PostProgressMsg(alive, hwnd, pct, label);
        }, err);
        if (ok) {
            const auto newDirs = standalonePak ? std::vector<std::wstring>{} :
                FindNewModInstallDirs(g, beforeScanPaths, beforeTopDirs);
            if (newDirs.empty()) {
                LOGI(L"Skipping mod page extras for %ls: %ls", item.name.c_str(),
                    standalonePak ? L"standalone PAK" : L"no new directory detected (possible overwrite)");
            } else {
                if (trackGb) WriteGameBananaSourceMetadata(newDirs, modId, fileId, updatedTs);
                std::wstring extraError;
                if (!cachedDetail && !GetModDetail(item, detail, extraError))
                    LOGW(L"Could not fetch mod details: %ls", extraError.c_str());
                if (detail.url.empty()) detail.url = item.url.empty() ? file.url : item.url;
                for (const auto& dir : newDirs) {
                    if (!trackGb) {
                        std::wstring srcErr;
                        const wchar_t* srcKey = ModSourceKey(static_cast<int>(item.src));
                        if (!WriteModSourceInfo(dir, srcKey ? srcKey : L"", detail.url, file.url, file.name, srcErr)) {
                            LOGW(L"Could not write mod source info for %ls: %ls", dir.c_str(), srcErr.c_str());
                        }
                    }
                    if (!SaveModPageExtras(dir, detail, allShots, extraError))
                        LOGW(L"Could not save mod page extras for %ls: %ls", dir.c_str(), extraError.c_str());
                }
            }
        }
        if (!*alive) return;

        auto* res = new InstallWorkerResult();
        res->gameIndex = idx;
        res->ok = ok;
        res->err = std::move(err);
        if (!PostMessageW(hwnd, WM_SEARCH_INSTALL_DONE, (WPARAM)(ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void InstallSearchItem(SearchPageState* st, const ModSearchItem& item) {
    if (st->busy) {
        SetStatus(st, T("err.busy"));
        return;
    }
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    int idx = st->gameIndex;
    uint64_t gen = st->searchGen;
    SetBusy(st, true, T("search.loading_files"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, gen, item]() {
        std::vector<ModFileItem> files;
        std::wstring err;
        bool ok = GetModFiles(item, files, err);
        if (!*alive) return;

        auto* res = new FilesWorkerResult();
        res->gameIndex = idx;
        res->gen = gen;
        res->item = item;
        res->ok = ok;
        res->files = std::move(files);
        res->err = std::move(err);
        if (!PostMessageW(hwnd, WM_SEARCH_FILES_DONE, 0, (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnOpenSearchWeb(SearchPageState* st);

std::wstring ResolveDetailActionUrl(const SearchPageState* st, const GameDef** outGame) {
    if (outGame) *outGame = nullptr;
    const auto& games = Games();
    const GameDef* gPtr = (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) ? &games[st->gameIndex] : nullptr;
    if (outGame) *outGame = gPtr;
    if (st->selectedIdx >= 0 && st->selectedIdx < (int)st->items.size() && !st->items[st->selectedIdx].url.empty()) {
        return st->items[st->selectedIdx].url;
    }
    if (gPtr && IsWebOnlyForGame(st->currentSrc, *gPtr)) {
        return ModSearchWebUrl(st->currentSrc, *gPtr, GetWindowTextStr(st->editQuery));
    }
    return L"";
}

void OnOpenSelectedPage(SearchPageState* st) {
    if (st->currentSrc == ModSource::AyakaMods && !Cfg().showNsfw) return;
    std::wstring url = ResolveDetailActionUrl(st, nullptr);
    if (!url.empty()) {
        OpenUrl(url);
    }
}

void OnOpenSelectedInApp(SearchPageState* st) {
    if (st->currentSrc == ModSource::AyakaMods && !Cfg().showNsfw) return;
    const GameDef* gPtr = nullptr;
    std::wstring url = ResolveDetailActionUrl(st, &gPtr);
    if (url.empty()) return;
    if (WebViewAvailable()) {
        OpenModBrowser(st->hwnd, gPtr, st->currentSrc, url);
    } else {
        OpenUrl(url);
    }
}

void OnOpenSearchWeb(SearchPageState* st) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    ModSource src = GetSelectedSource(st);
    if (src == ModSource::AyakaMods && !Cfg().showNsfw) {
        SetStatus(st, T("search.source_disabled"));
        return;
    }
    std::wstring query = GetWindowTextStr(st->editQuery);
    std::wstring url = ModSearchWebUrl(src, games[st->gameIndex], query);
    if (!url.empty()) {
        if (WebViewAvailable() && IsWebOnlyForGame(src, games[st->gameIndex])) {
            OpenModBrowser(st->hwnd, &games[st->gameIndex], src, url);
        } else {
            OpenUrl(url);
        }
    }
}

LRESULT CALLBACK QueryEditSubclass(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR dwRefData) {
    if (msg == WM_KEYDOWN && wp == VK_RETURN) {
        HWND page = reinterpret_cast<HWND>(dwRefData);
        if (page) {
            PostMessageW(page, WM_COMMAND, MAKEWPARAM(ID_BTN_SEARCH, BN_CLICKED), 0);
        }
        return 0;
    }
    if (msg == WM_CHAR && wp == L'\r') {
        return 0;
    }
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(h, QueryEditSubclass, 10);
    }
    return DefSubclassProc(h, msg, wp, lp);
}

void ApplyThemeAndTexts(SearchPageState* st) {
    if (st->lblGame) SetFont(st->lblGame, Th().fontSmall);
    if (st->cmbGame) SetFont(st->cmbGame, Th().font);
    SetFont(st->lblSource, Th().fontSmall);
    SetFont(st->cmbSource, Th().font);
    if (st->lblSourceHome) SetFont(st->lblSourceHome, Th().fontSmall);
    SetFont(st->suggestionLabel, Th().font);
    SetFont(st->suggestionCombo, Th().font);
    SetFont(st->fullDetail, Th().font);
    SetWindowTextW(st->suggestionLabel, TT("search.suggestion_title", L"Mod gợi ý", L"Suggested mods"));
    SetRowTitle(st->suggestionInstall, TT("search.install_suggestion", L"Cài", L"Install"));
    SetFont(st->allShots, Th().font);
    SetWindowTextW(st->allShots, TT("search.all_shots", L"Tải cả ảnh chụp", L"Download all screenshots"));
    SetFont(st->editQuery, Th().font);
    if (st->cmbSort) SetFont(st->cmbSort, Th().font);
    if (st->cmbCat) {
        SetFont(st->cmbCat, Th().font);
        MakeRoundedInput(st->cmbCat);
    }
    SetFont(st->lblPage, Th().fontSmall);
    SetFont(st->lblStatus, Th().fontSmall);

    if (st->lblGame) SetWindowTextW(st->lblGame, TT("search.game", L"Trò chơi:", L"Game:"));
    SetWindowTextW(st->lblSource, T("search.source"));
    SendMessageW(st->editQuery, EM_SETCUEBANNER, FALSE, (LPARAM)T("search.query_placeholder"));

    SetRowTitle(st->btnSearch, T("search.btn_search"));
    SetRowTitle(st->btnOpenWeb, T("search.btn_open_web"));
    SetRowTitle(st->btnBack, T("search.btn_back"));
    SetRowTitle(st->btnInstall, T("search.btn_install"));
    if (st->btnOpenInApp) SetRowTitle(st->btnOpenInApp, TT("search.btn_open_in_app", L"Mở trong ứng dụng", L"Open in app"));
    SetRowTitle(st->btnOpenPage, WebViewAvailable()
        ? TT("search.btn_open_in_browser", L"Mở trong trình duyệt", L"Open in browser")
        : T("search.btn_open_page"));
    if (st->btnOpenSettings) SetRowTitle(st->btnOpenSettings, T("nav.settings"));
    SetRowTitle(st->btnPrev, T("search.prev"));
    SetRowTitle(st->btnNext, T("search.next"));

    PopulateGamesCombo(st);
    ModSource curSrc = GetSelectedSource(st);
    PopulateSourcesCombo(st, curSrc);
    PopulateSortCombo(st);
    PopulateCatCombo(st);

    ThemeListView(st->lvResults);
    SetupColumns(st->lvResults);
    StyleSearchProgressBar(st->progressBar, CurrentGameAccent(st));
    UpdateControlsState(st);
    LayoutPage(st);
    if (st->cmbGame) InvalidateRect(st->cmbGame, nullptr, TRUE);
    if (st->cmbSort) InvalidateRect(st->cmbSort, nullptr, TRUE);
    if (st->cmbCat) InvalidateRect(st->cmbCat, nullptr, TRUE);
    InvalidateRect(st->cmbSource, nullptr, TRUE);
    InvalidateRect(st->editQuery, nullptr, TRUE);
    InvalidateRect(st->hwnd, nullptr, TRUE);
}

LRESULT CALLBACK SearchPageProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    SearchPageState* st = GetState(hwnd);

    switch (msg) {
    case WM_CREATE: {
        st = new SearchPageState();
        st->hwnd = hwnd;
        g_searchPageHwnd = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));

        st->lblGame = CreateLabel(hwnd, ID_LBL_GAME, TT("search.game", L"Trò chơi:", L"Game:"), Th().fontSmall);
        st->cmbGame = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 170, 240, hwnd, (HMENU)(INT_PTR)ID_CMB_GAME,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->cmbGame, Th().font);
        MakeRoundedInput(st->cmbGame);

        st->lblSource = CreateLabel(hwnd, ID_LBL_SOURCE, T("search.source"), Th().fontSmall);
        st->cmbSource = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 148, 260, hwnd, (HMENU)(INT_PTR)ID_CMB_SOURCE,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->cmbSource, Th().font);
        MakeRoundedInput(st->cmbSource);

        st->lblSourceHome = CreateWindowExW(
            0, L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS | SS_NOTIFY,
            0, 0, 160, 18, hwnd, (HMENU)(INT_PTR)ID_LBL_SOURCE_HOME,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->lblSourceHome, Th().fontSmall);

        st->editQuery = CreateEdit(hwnd, ID_EDIT_QUERY, L"");
        MakeRoundedInput(st->editQuery);
        SendMessageW(st->editQuery, EM_SETCUEBANNER, FALSE, (LPARAM)T("search.query_placeholder"));
        SetWindowSubclass(st->editQuery, QueryEditSubclass, 10, reinterpret_cast<DWORD_PTR>(hwnd));

        st->cmbSort = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 132, 200, hwnd, (HMENU)(INT_PTR)ID_CMB_SORT,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->cmbSort, Th().font);
        MakeRoundedInput(st->cmbSort);
        PopulateSortCombo(st);

        st->cmbCat = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 156, 280, hwnd, (HMENU)(INT_PTR)ID_CMB_CAT,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->cmbCat, Th().font);
        MakeRoundedInput(st->cmbCat);
        PopulateCatCombo(st);

        st->btnSearch = CreateRow(hwnd, ID_BTN_SEARCH, RowKind::Button, T("search.btn_search"), L"", true);
        st->btnOpenWeb = CreateRow(hwnd, ID_BTN_OPEN_WEB, RowKind::Button, T("search.btn_open_web"));
        st->btnBack = CreateRow(hwnd, ID_BTN_BACK, RowKind::Button, T("search.btn_back"));

        st->lvResults = CreateListView(hwnd, ID_LV_RESULTS, false);
        SetupColumns(st->lvResults);

        st->suggestionLabel = CreateLabel(hwnd, 0, TT("search.suggestion_title", L"Mod gợi ý", L"Suggested mods"));
        st->suggestionCombo = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_V7_SUGGEST), GetModuleHandleW(nullptr), nullptr);
        SetFont(st->suggestionCombo, Th().font);
        MakeRoundedInput(st->suggestionCombo);
        st->suggestionInstall = CreateRow(hwnd, ID_V7_INSTALL_SUGGEST, RowKind::Button, TT("search.install_suggestion", L"Cài", L"Install"));
        st->fullDetail = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_V7_DETAIL), GetModuleHandleW(nullptr), nullptr);
        SendMessageW(st->fullDetail, EM_SETLIMITTEXT, 0, 0);
        SetFont(st->fullDetail, Th().font);
        MakeRoundedInput(st->fullDetail);
        st->allShots = CreateWindowExW(0, L"BUTTON", TT("search.all_shots", L"Tải cả ảnh chụp", L"Download all screenshots"),
            WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_V7_SHOTS),
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->allShots, Th().font);
        st->previousImage = CreateRow(hwnd, ID_V7_IMAGE_PREV, RowKind::Button, TT("search.image_previous", L"‹", L"‹"));
        st->nextImage = CreateRow(hwnd, ID_V7_IMAGE_NEXT, RowKind::Button, TT("search.image_next", L"›", L"›"));
        for (HWND h : {st->fullDetail, st->allShots, st->previousImage, st->nextImage}) ShowWindow(h, SW_HIDE);
        st->btnInstall = CreateRow(hwnd, ID_BTN_INSTALL, RowKind::Button, T("search.btn_install"), L"", true);
        st->btnOpenInApp = CreateRow(hwnd, ID_BTN_OPEN_IN_APP, RowKind::Button,
            TT("search.btn_open_in_app", L"Mở trong ứng dụng", L"Open in app"));
        if (!WebViewAvailable()) ShowWindow(st->btnOpenInApp, SW_HIDE);
        st->btnOpenPage = CreateRow(hwnd, ID_BTN_OPEN_PAGE, RowKind::Button, WebViewAvailable()
            ? TT("search.btn_open_in_browser", L"Mở trong trình duyệt", L"Open in browser")
            : T("search.btn_open_page"));
        st->btnOpenSettings = CreateRow(hwnd, ID_BTN_OPEN_SETTINGS, RowKind::Button, T("nav.settings"), L"", true);
        ShowWindow(st->btnOpenSettings, SW_HIDE);

        st->btnPrev = CreateRow(hwnd, ID_BTN_PREV, RowKind::Button, T("search.prev"));
        st->lblPage = CreateLabel(hwnd, ID_LBL_PAGE, FormatWithInt("search.page", 1), Th().fontSmall);
        st->btnNext = CreateRow(hwnd, ID_BTN_NEXT, RowKind::Button, T("search.next"));

        st->lblStatus = CreateLabel(hwnd, ID_LBL_STATUS, T("app.ready"), Th().fontSmall);
        st->progressBar = CreateWindowExW(
            0, RoundProgressClass(), nullptr,
            WS_CHILD | WS_VISIBLE | PBS_SMOOTH,
            0, 0, 150, 14, hwnd, (HMENU)(INT_PTR)ID_PROGRESS,
            GetModuleHandleW(nullptr), nullptr);
        SendMessageW(st->progressBar, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
        StyleSearchProgressBar(st->progressBar, CurrentGameAccent(st));

        PopulateGamesCombo(st);
        PopulateSourcesCombo(st, ModSource::GameBanana);
        RefreshCharCategories(st);
        UpdateControlsState(st);
        LayoutPage(st);
        return 0;
    }

    case WM_SIZE:
        if (st) LayoutPage(st);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (st) {
            RECT rc;
            GetClientRect(hwnd, &rc);
            PaintPage(st, hdc, rc);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DRAWITEM:
        if (HandleDrawItem((LPDRAWITEMSTRUCT)lParam)) return TRUE;
        break;

    case WM_CTLCOLORSTATIC:
        if (st && reinterpret_cast<HWND>(lParam) == st->lblSourceHome) {
            HDC dc = reinterpret_cast<HDC>(wParam);
            SetTextColor(dc, CurrentGameAccent(st));
            SetBkColor(dc, Th().bg);
            SetBkMode(dc, TRANSPARENT);
            return reinterpret_cast<LRESULT>(Th().bgBrush);
        }
        return HandleCtlColor(msg, wParam, lParam);

    case WM_SETCURSOR:
        if (st && st->lblSourceHome && reinterpret_cast<HWND>(wParam) == st->lblSourceHome) {
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
        }
        break;

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wParam, lParam);

    case WM_YOMI_THEME:
        if (st) ApplyThemeAndTexts(st);
        return 0;

    case WM_YOMI_GAMES:
        if (st) {
            const auto& games = Games();
            if (games.empty()) {
                ++st->catGen;
                st->gameIndex = -1;
                st->gameId.clear();
                st->categoryId = 0;
                st->catGbId = 0;
                st->charCategories.clear();
                st->items.clear();
                st->selectedIdx = -1;
                FreeThumbImage(st);
                PopulateGamesCombo(st);
                PopulateSourcesCombo(st, st->currentSrc);
                PopulateCatCombo(st);
                PopulateResultsListView(st);
                SetStatus(st, TT("search.no_games",
                                 L"Chưa có extension game nào được cài.",
                                 L"No game extensions installed yet."), 0);
                StyleSearchProgressBar(st->progressBar, Th().accent);
                UpdateControlsState(st);
                LayoutPage(st);
                InvalidateRect(hwnd, nullptr, TRUE);
                return 0;
            }
            int foundIdx = -1;
            if (!st->gameId.empty()) {
                for (int i = 0; i < (int)games.size(); ++i) {
                    if (games[i].id && st->gameId == games[i].id) {
                        foundIdx = i;
                        break;
                    }
                }
            }
            if (foundIdx >= 0) {
                st->gameIndex = foundIdx;
                PopulateGamesCombo(st);
                ModSource prevSrc = GetSelectedSource(st);
                PopulateSourcesCombo(st, prevSrc);
                RefreshCharCategories(st);
                StyleSearchProgressBar(st->progressBar, CurrentGameAccent(st));
                UpdateControlsState(st);
                LayoutPage(st);
                InvalidateRect(hwnd, nullptr, TRUE);
            } else {
                int clamped = std::max(0, std::min(st->gameIndex, (int)games.size() - 1));
                SearchPage_SetGame(hwnd, clamped);
            }
        }
        return 0;

    case WM_YOMI_PROGRESS: {
        std::unique_ptr<std::wstring> txt(reinterpret_cast<std::wstring*>(lParam));
        if (st) {
            SetStatus(st, txt ? *txt : st->statusText, (int)wParam);
        }
        return 0;
    }

    case WM_YOMI_SEARCH: {
        std::unique_ptr<SearchWorkerResult> res(reinterpret_cast<SearchWorkerResult*>(lParam));
        if (!st || !res) return 0;
        if (res->gameIndex != st->gameIndex || res->gen != st->searchGen) return 0;

        SetBusy(st, false);
        if (!res->ok) {
            std::wstring errText = res->err.empty() ? T("err.network") : res->err;
            LOGE(L"Mod search failed: %ls", errText.c_str());
            SetStatus(st, errText, 0);

            bool keyErr = (errText == T("search.cf_key_needed") || errText == T("search.nexus_key_needed"));
            if (keyErr) {
                std::wstring prompt = errText + L"\n\n" + T("search.open_web_confirm");
                if (Msg(hwnd, prompt, MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    const auto& games = Games();
                    if (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) {
                        OpenUrl(ModSearchWebUrl(res->src, games[st->gameIndex], st->lastQuery));
                    }
                }
            } else {
                Msg(hwnd, errText, MB_OK | MB_ICONWARNING);
            }
            return 0;
        }

        st->page = res->page;
        st->items = std::move(res->items);
        PopulateResultsListView(st);

        if (st->items.empty()) {
            SetStatus(st, T("search.no_results"), 0);
        } else {
            SetStatus(st, FormatWithInt("search.results_count", (int)st->items.size()), 0);
        }
        return 0;
    }

    case WM_SEARCH_FILES_DONE: {
        std::unique_ptr<FilesWorkerResult> res(reinterpret_cast<FilesWorkerResult*>(lParam));
        if (!st || !res) return 0;
        if (res->gameIndex != st->gameIndex || res->gen != st->searchGen) {
            SetBusy(st, false, T("app.ready"));
            return 0;
        }

        if (!res->ok) {
            std::wstring errText = res->err.empty() ? T("err.unknown") : res->err;
            LOGE(L"GetModFiles failed for %ls: %ls", res->item.name.c_str(), errText.c_str());
            SetBusy(st, false, errText);
            if (!res->item.url.empty()) {
                std::wstring prompt = errText + L"\n\n" + T("search.open_web_confirm");
                if (Msg(hwnd, prompt, MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    OpenUrl(res->item.url);
                }
            } else {
                Msg(hwnd, errText, MB_OK | MB_ICONERROR);
            }
            return 0;
        }

        if (res->files.empty()) {
            LOGE(L"GetModFiles returned 0 files for %ls", res->item.name.c_str());
            SetBusy(st, false, T("search.no_results"));
            if (!res->item.url.empty()) {
                std::wstring prompt = std::wstring(T("search.no_results")) + L"\n\n" + T("search.open_web_confirm");
                if (Msg(hwnd, prompt, MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    OpenUrl(res->item.url);
                }
            } else {
                Msg(hwnd, T("search.no_results"), MB_OK | MB_ICONINFORMATION);
            }
            return 0;
        }

        if (res->files.size() == 1) {
            StartDownloadAndInstall(st, res->item, res->files[0]);
            return 0;
        }

        HMENU menu = CreatePopupMenu();
        if (!menu) {
            SetBusy(st, false, T("err.unknown"));
            return 0;
        }
        size_t maxItems = std::min<size_t>(res->files.size(), 30);
        for (size_t i = 0; i < maxItems; ++i) {
            const ModFileItem& f = res->files[i];
            std::wstring label = f.name + L" (" + FormatSize(f.size) + L")";
            AppendMenuW(menu, MF_STRING, (UINT_PTR)(i + 1), label.c_str());
        }
        SetStatus(st, T("search.choose_file"), 0);
        RECT btnRc{};
        GetWindowRect(st->btnInstall, &btnRc);
        UINT cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_TOPALIGN,
                                  btnRc.left, btnRc.bottom, 0, hwnd, nullptr);
        DestroyMenu(menu);

        if (cmd >= 1 && cmd <= maxItems) {
            StartDownloadAndInstall(st, res->item, res->files[cmd - 1]);
        } else {
            SetBusy(st, false, T("app.ready"));
        }
        return 0;
    }

    case WM_SHOWWINDOW:
        if (st && wParam) LayoutPage(st);
        break;
    case WM_SEARCH_DETAIL_DONE: {
        std::unique_ptr<DetailResult> res(reinterpret_cast<DetailResult*>(lParam));
        if (!st || !res || res->generation != st->detailGeneration ||
            st->selectedIdx < 0 || st->selectedIdx >= static_cast<int>(st->items.size())) return 0;
        const auto& item = st->items[st->selectedIdx];
        if (res->ok && res->detail.nsfw && !Cfg().showNsfw) {
            SetWindowTextW(st->fullDetail, TT("search.hidden_detail", L"Chi tiết bị ẩn theo cài đặt NSFW.", L"Details hidden by NSFW settings."));
            return 0;
        }
        st->detail = std::move(res->detail);
        st->detailReady = res->ok;
        const auto& d = st->detail;
        std::wstring body = d.title.empty() ? item.name : d.title;
        body += L"\r\n" + (d.author.empty() ? item.author : d.author);
        if (!d.license.empty()) body += L"\r\n" + std::wstring(TT("search.license", L"Giấy phép: ", L"License: ")) + d.license;
        if (!d.updated.empty()) body += L"\r\n" + std::wstring(TT("search.updated", L"Cập nhật: ", L"Updated: ")) + d.updated;
        body += L"\r\n\r\n" + (d.description.empty() ? item.summary : d.description);
        if (!res->ok) body += L"\r\n\r\n" + std::wstring(TT("search.detail_failed", L"Không tải được chi tiết đầy đủ.", L"Full details unavailable."));
        if (!d.files.empty()) {
            body += L"\r\n\r\n" + std::wstring(TT("search.files", L"Tệp", L"Files"));
            for (const auto& file : d.files) body += L"\r\n" + file.name;
        }
        std::wstring editText;
        for (size_t i = 0; i < body.size(); ++i) {
            if (body[i] == L'\n' && (i == 0 || body[i - 1] != L'\r')) editText += L'\r';
            editText += body[i];
        }
        SetWindowTextW(st->fullDetail, editText.c_str());
        ShowWindow(st->previousImage, d.images.size() > 1 ? SW_SHOW : SW_HIDE);
        ShowWindow(st->nextImage, d.images.size() > 1 ? SW_SHOW : SW_HIDE);
        UpdateThumbnailForSelection(st);
        return 0;
    }
    case WM_SEARCH_INSTALL_DONE: {
        std::unique_ptr<InstallWorkerResult> res(reinterpret_cast<InstallWorkerResult*>(lParam));
        if (!st || !res) return 0;

        if (res->ok) {
            SetBusy(st, false, T("search.install_ok"));
            if (st->progressBar) SendMessageW(st->progressBar, PBM_SETPOS, 100, 0);
            NotifyGamePageRefresh();
            Msg(hwnd, T("search.install_ok"), MB_OK | MB_ICONINFORMATION);
        } else {
            std::wstring errText = res->err.empty() ? T("search.install_fail") : res->err;
            LOGE(L"DownloadAndInstallMod failed: %ls", errText.c_str());
            SetBusy(st, false, errText);
            if (st->progressBar) SendMessageW(st->progressBar, PBM_SETPOS, 0, 0);
            std::wstring msgText = std::wstring(T("search.install_fail"));
            if (!res->err.empty() && res->err != T("search.install_fail")) {
                msgText += L"\n\n" + res->err;
            }
            Msg(hwnd, msgText, MB_OK | MB_ICONERROR);
        }
        return 0;
    }

    case WM_SEARCH_THUMB_DONE: {
        std::unique_ptr<ThumbWorkerResult> res(reinterpret_cast<ThumbWorkerResult*>(lParam));
        if (!st || !res) return 0;
        st->thumbsInFlight.erase(res->url);
        if (res->ok) {
            if (st->selectedIdx >= 0 && st->selectedIdx < (int)st->items.size() &&
                st->items[st->selectedIdx].thumbUrl == res->url) {
                FreeThumbImage(st);
                st->thumbUrl = res->url;
                st->thumbLocalPath = res->localPath;
                st->thumbImg = LoadImageNoLock(res->localPath);
                if (!st->thumbImg) {
                    st->thumbFailed = true;
                    st->failedThumbs.insert(res->url);
                }
                InvalidateRect(hwnd, &st->detailRect, FALSE);
            }
        } else {
            st->failedThumbs.insert(res->url);
            if (st->selectedIdx >= 0 && st->selectedIdx < (int)st->items.size() &&
                st->items[st->selectedIdx].thumbUrl == res->url) {
                FreeThumbImage(st);
                st->thumbUrl = res->url;
                st->thumbFailed = true;
                InvalidateRect(hwnd, &st->detailRect, FALSE);
            }
        }
        return 0;
    }

    case WM_SEARCH_CATS_DONE: {
        std::unique_ptr<CatWorkerResult> res(reinterpret_cast<CatWorkerResult*>(lParam));
        if (!st || !res) return 0;
        if (res->gen != st->catGen || res->gameIndex != st->gameIndex) return 0;
        const auto& games = Games();
        if (st->gameIndex < 0 || st->gameIndex >= (int)games.size() ||
            ResolveGbId(games[st->gameIndex]) != res->gbId) {
            return 0;
        }
        if (res->ok) {
            st->catGbId = res->gbId;
            st->charCategories = std::move(res->categories);
            PopulateCatCombo(st);
        } else if (!res->err.empty()) {
            LOGW(L"FetchGameBananaCharCategories failed (gbId=%d): %ls", res->gbId, res->err.c_str());
        }
        return 0;
    }

    case WM_COMMAND: {
        if (!st) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == ID_CMB_GAME && code == CBN_SELCHANGE) {
            LRESULT sel = SendMessageW(st->cmbGame, CB_GETCURSEL, 0, 0);
            if (sel != CB_ERR) {
                int newIdx = (int)SendMessageW(st->cmbGame, CB_GETITEMDATA, (WPARAM)sel, 0);
                if (newIdx >= 0 && newIdx < (int)Games().size() && newIdx != st->gameIndex) {
                    SearchPage_SetGame(hwnd, newIdx);
                }
            }
            return 0;
        }
        if (id == ID_CMB_SOURCE && code == CBN_SELCHANGE) {
            st->currentSrc = GetSelectedSource(st);
            st->page = 1;
            const auto& games = Games();
            bool webOnly = (st->gameIndex >= 0 && st->gameIndex < (int)games.size())
                ? IsWebOnlyForGame(st->currentSrc, games[st->gameIndex])
                : IsWebOnlySource(st->currentSrc);
            RefreshCharCategories(st);
            if (webOnly) {
                ++st->searchGen;
                st->items.clear();
                PopulateResultsListView(st);
            } else {
                UpdateControlsState(st);
            }
            LayoutPage(st);
            return 0;
        }
        if (id == ID_CMB_SORT && code == CBN_SELCHANGE) {
            LRESULT sel = SendMessageW(st->cmbSort, CB_GETCURSEL, 0, 0);
            if (sel != CB_ERR) {
                int newSort = (int)SendMessageW(st->cmbSort, CB_GETITEMDATA, (WPARAM)sel, 0);
                if (newSort >= 0 && newSort < 3 && newSort != st->sortOrder) {
                    st->sortOrder = newSort;
                    const auto& games = Games();
                    if (!st->busy && st->hasEnabledSource && st->gameIndex >= 0 &&
                        st->gameIndex < (int)games.size() &&
                        !IsWebOnlyForGame(st->currentSrc, games[st->gameIndex])) {
                        StartSearch(st, 1);
                    }
                }
            }
            return 0;
        }
        if (id == ID_CMB_CAT && code == CBN_SELCHANGE) {
            LRESULT sel = SendMessageW(st->cmbCat, CB_GETCURSEL, 0, 0);
            if (sel != CB_ERR) {
                int newCatId = (int)SendMessageW(st->cmbCat, CB_GETITEMDATA, (WPARAM)sel, 0);
                if (newCatId >= 0 && newCatId != st->categoryId) {
                    st->categoryId = newCatId;
                    const auto& games = Games();
                    if (!st->busy && st->hasEnabledSource && st->gameIndex >= 0 &&
                        st->gameIndex < (int)games.size() &&
                        !IsWebOnlyForGame(st->currentSrc, games[st->gameIndex])) {
                        StartSearch(st, 1);
                    }
                }
            }
            return 0;
        }
        if (id == ID_LBL_SOURCE_HOME && code == STN_CLICKED) {
            const wchar_t* home = ModSourceHome(static_cast<int>(GetSelectedSource(st)));
            if (home && home[0]) OpenUrl(home);
            return 0;
        }
        if (code != BN_CLICKED) break;

        switch (id) {
        case ID_BTN_SEARCH:
            StartSearch(st, 1);
            return 0;
        case ID_BTN_OPEN_WEB:
            OnOpenSearchWeb(st);
            return 0;
        case ID_BTN_BACK:
            Navigate(NavTarget::Game, st->gameIndex);
            return 0;
        case ID_V7_IMAGE_PREV: case ID_V7_IMAGE_NEXT:
            if (!st->detail.images.empty()) {
                const auto count = st->detail.images.size();
                st->image = (st->image + (id == ID_V7_IMAGE_NEXT ? 1 : count - 1)) % count;
                UpdateThumbnailForSelection(st);
            }
            return 0;
        case ID_V7_INSTALL_SUGGEST: {
            const auto row = SendMessageW(st->suggestionCombo, CB_GETCURSEL, 0, 0);
            if (row < 0 || static_cast<size_t>(row) >= st->suggestions.size()) return 0;
            const auto& suggestion = *st->suggestions[row];
            if (!Cfg().suggestedMods || (suggestion.nsfw && !Cfg().showNsfw)) return 0;
            ModSearchItem item;
            item.id = std::to_wstring(suggestion.gbModId);
            item.name = suggestion.name;
            item.author = suggestion.author;
            item.url = L"https://gamebanana.com/mods/" + item.id;
            item.nsfw = suggestion.nsfw;
            InstallSearchItem(st, item);
            return 0;
        }
        case ID_BTN_INSTALL:
            if (st->selectedIdx >= 0 && st->selectedIdx < static_cast<int>(st->items.size()))
                InstallSearchItem(st, st->items[st->selectedIdx]);
            return 0;
        case ID_BTN_OPEN_IN_APP:
            OnOpenSelectedInApp(st);
            return 0;
        case ID_BTN_OPEN_PAGE:
            OnOpenSelectedPage(st);
            return 0;
        case ID_BTN_OPEN_SETTINGS:
            Navigate(NavTarget::Settings);
            return 0;
        case ID_BTN_PREV:
            if (st->page > 1) StartSearch(st, st->page - 1);
            return 0;
        case ID_BTN_NEXT:
            if (!st->items.empty()) StartSearch(st, st->page + 1);
            return 0;
        }
        break;
    }

    case WM_NOTIFY: {
        if (!st) break;
        NMHDR* hdr = reinterpret_cast<NMHDR*>(lParam);
        if (!hdr || hdr->idFrom != ID_LV_RESULTS) break;

        if (hdr->code == NM_CUSTOMDRAW) {
            NMLVCUSTOMDRAW* cd = reinterpret_cast<NMLVCUSTOMDRAW*>(lParam);
            if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) {
                return CDRF_NOTIFYITEMDRAW;
            }
            if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                int idx = static_cast<int>(cd->nmcd.lItemlParam);
                if (idx >= 0 && idx < (int)st->items.size() && st->items[idx].nsfw) {
                    cd->clrText = Th().danger;
                    return CDRF_NEWFONT;
                }
                return CDRF_DODEFAULT;
            }
            return CDRF_DODEFAULT;
        }
        if (hdr->code == LVN_ITEMCHANGED) {
            if (st->rebuildingResults) return 0;
            NMLISTVIEW* nm = reinterpret_cast<NMLISTVIEW*>(lParam);
            if (!(nm->uChanged & LVIF_STATE)) return 0;
            UINT diff = nm->uNewState ^ nm->uOldState;
            if (diff & LVIS_SELECTED) {
                if (nm->uNewState & LVIS_SELECTED) {
                    st->selectedIdx = (int)nm->lParam;
                } else if (ListView_GetNextItem(st->lvResults, -1, LVNI_SELECTED) == -1) {
                    st->selectedIdx = -1;
                }
                FetchSelectedDetail(st);
                UpdateControlsState(st);
            }
            return 0;
        }
        if (hdr->code == NM_DBLCLK) {
            OnOpenSelectedPage(st);
            return 0;
        }
        break;
    }

    case WM_DESTROY:
        if (g_searchPageHwnd == hwnd) g_searchPageHwnd = nullptr;
        if (st) {
            *st->alive = false;
            FreeThumbImage(st);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            delete st;
        }
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

void NotifySearchPageRefresh() {
    if (!g_searchPageHwnd || !IsWindow(g_searchPageHwnd)) return;
    SearchPageState* st = GetState(g_searchPageHwnd);
    if (!st) return;

    ModSource prevSrc = GetSelectedSource(st);
    PopulateSourcesCombo(st, prevSrc);

    if (st->hasEnabledSource && (st->currentSrc != prevSrc || !IsSourceEnabled(static_cast<int>(prevSrc)))) {
        ++st->searchGen;
        st->page = 1;
        st->items.clear();
        st->selectedIdx = -1;
        FreeThumbImage(st);
        PopulateResultsListView(st);
        SetStatus(st, T("app.ready"), 0);
    } else if (!Cfg().showNsfw && !st->items.empty()) {
        size_t before = st->items.size();
        st->items.erase(std::remove_if(st->items.begin(), st->items.end(),
                                       [](const ModSearchItem& m) { return m.nsfw; }),
                        st->items.end());
        if (st->items.size() != before) {
            PopulateResultsListView(st);
            if (st->hasEnabledSource) {
                if (st->items.empty()) {
                    SetStatus(st, T("search.no_results"), 0);
                } else {
                    SetStatus(st, FormatWithInt("search.results_count", (int)st->items.size()), 0);
                }
            }
        }
    }

    RefreshCharCategories(st);
    UpdateControlsState(st);
    LayoutPage(st);
    InvalidateRect(g_searchPageHwnd, nullptr, TRUE);
}

void RegisterSearchPageClass(HINSTANCE hi) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = SearchPageProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = kSearchPageClass;
    RegisterClassExW(&wc);
}

HWND CreateSearchPage(HWND parent) {
    return CreateWindowExW(
        0, kSearchPageClass, L"",
        WS_CHILD | WS_CLIPCHILDREN,
        0, 0, 800, 600,
        parent, nullptr, GetModuleHandleW(nullptr), nullptr);
}

void SearchPage_SetGame(HWND page, int gameIndex) {
    if (!page || !IsWindow(page)) return;
    SearchPageState* st = GetState(page);
    if (!st) return;

    const auto& games = Games();
    if (games.empty() || gameIndex < 0 || gameIndex >= (int)games.size()) {
        ++st->catGen;
        st->gameIndex = -1;
        st->gameId.clear();
        st->categoryId = 0;
        st->catGbId = 0;
        st->charCategories.clear();
        st->items.clear();
        st->selectedIdx = -1;
        FreeThumbImage(st);
        PopulateGamesCombo(st);
        PopulateSourcesCombo(st, ModSource::GameBanana);
        PopulateCatCombo(st);
        PopulateResultsListView(st);
        if (games.empty()) {
            SetStatus(st, TT("search.no_games",
                             L"Chưa có extension game nào được cài.",
                             L"No game extensions installed yet."), 0);
        }
        StyleSearchProgressBar(st->progressBar, Th().accent);
        UpdateControlsState(st);
        LayoutPage(st);
        InvalidateRect(page, nullptr, TRUE);
        return;
    }

    bool sameGame = (st->gameId == (games[gameIndex].id ? games[gameIndex].id : L"") && st->gameIndex == gameIndex);
    st->gameIndex = gameIndex;
    st->gameId = games[gameIndex].id ? games[gameIndex].id : L"";
    PopulateGamesCombo(st);

    if (!sameGame) {
        ++st->searchGen;
        st->page = 1;
        st->items.clear();
        st->selectedIdx = -1;
        FreeThumbImage(st);
        PopulateSourcesCombo(st, ModSource::GameBanana);
        RefreshCharCategories(st);
        PopulateResultsListView(st);
        if (st->hasEnabledSource) {
            SetStatus(st, T("app.ready"), 0);
        }
        // 0.0.2 QA: show the newest mods right away (empty query = newest) instead of an empty list.
        if (!st->busy &&
            IsSourceEnabled(static_cast<int>(ModSource::GameBanana)) &&
            SendMessageW(st->cmbSource, CB_GETCOUNT, 0, 0) > 0 &&
            GetSelectedSource(st) == ModSource::GameBanana &&
            !IsWebOnlyForGame(ModSource::GameBanana, games[gameIndex]) &&
            GetWindowTextStr(st->editQuery).empty()) {
            StartSearch(st, 1);
        }
    } else {
        ModSource cur = GetSelectedSource(st);
        PopulateSourcesCombo(st, cur);
        RefreshCharCategories(st);
    }

    StyleSearchProgressBar(st->progressBar, games[gameIndex].accent);
    UpdateControlsState(st);
    LayoutPage(st);
    InvalidateRect(page, nullptr, TRUE);
}

bool LinkLegacyGameBananaSource(const std::wstring& directory, const ModSearchItem& item) {
    if (!IsDir(directory) || item.src != ModSource::GameBanana || item.id.empty() ||
        item.id.find_first_not_of(L"0123456789") != std::wstring::npos) return false;
    const auto metadata = JoinPath(directory, L".yomi_source.json");
    const auto id = _wcstoui64(item.id.c_str(), nullptr, 10);
    if (!id || PathExists(metadata)) return false;
    // The publication date and the archive chosen for a legacy installation are unknown.
    WriteGameBananaSourceMetadata({directory}, id, 0, 0);
    return PathExists(metadata);
}

} // namespace yomi
