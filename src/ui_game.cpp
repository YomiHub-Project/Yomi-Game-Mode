// Yomi-Game Mod Launcher - Game management page (owner: Antigravity)
// Target: C++17, Win32 API only (Win7 SP1+ x86/x64, Win10+ ARM64), mingw-w64 GCC 13 / llvm-mingw clang / MSVC v143.
#include "ui.h"
#include "json.h"
#include <uxtheme.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <cwctype>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include <ole2.h>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

namespace yomi {

bool FindLegacyGameBananaSource(const GameDef&, std::wstring, std::vector<ModSearchItem>&, std::wstring&);
bool LinkLegacyGameBananaSource(const std::wstring&, const ModSearchItem&);

// Claude QA fix (2026-11-27): classic (unthemed) progress bar so bar/background colors follow the app theme.
static void StyleProgressBar(HWND pb, COLORREF accent = CLR_INVALID) {
    if (!pb) return;
    SetWindowTheme(pb, L"", L"");
    COLORREF barCol = (accent != CLR_INVALID) ? accent : Th().accent;
    if (accent == CLR_INVALID) {
        const auto& gs = Games();
        if (!gs.empty()) {
            int idx = (Cfg().lastGame >= 0 && Cfg().lastGame < (int)gs.size()) ? Cfg().lastGame : 0;
            barCol = gs[idx].accent;
        }
    }
    SendMessageW(pb, PBM_SETBKCOLOR, 0, (LPARAM)Th().panel);
    SendMessageW(pb, PBM_SETBARCOLOR, 0, (LPARAM)barCol);
}

static HWND g_gamePageHwnd = nullptr;
static HINSTANCE g_hInst = nullptr;
static HWND g_modMenuWnd = nullptr;
static HWND g_conflictsWnd = nullptr;
static HWND g_hashFixWnd = nullptr;
static HWND g_cleanupWnd = nullptr;

void NotifyGamePageRefresh();

namespace {

constexpr int kModsGroupCount = 7;
constexpr int kModsGroupFirstId = 6200;
enum { ID_V7_GI_TOOLS = 6100, ID_V7_CHARACTER, ID_V7_HASH, ID_V7_RESHADE, ID_V7_ARGS, ID_V7_PRESET, ID_V11_SORT };   // 0.1.1 sort

constexpr wchar_t kGamePageClass[]        = L"YomiGamePage";
constexpr wchar_t kSkinMenuPanelClass[]   = L"YomiSkinMenuPanel";
constexpr wchar_t kModMenuDialogClass[]   = L"YomiModMenuDialog";
constexpr wchar_t kConflictsDialogClass[] = L"YomiConflictsDialog";
constexpr wchar_t kChangeKeyDialogClass[] = L"YomiModChangeKeyDialog";
constexpr wchar_t kSetDefaultDialogClass[]= L"YomiModSetDefaultDialog";
constexpr wchar_t kHashFixDialogClass[]   = L"YomiHashFixDialog";
constexpr wchar_t kCleanupDialogClass[]   = L"YomiCleanupDialog";
constexpr wchar_t kModFixDialogClass[]    = L"YomiModFixDialog";
constexpr wchar_t kAddedPedsDialogClass[] = L"YomiAddedPedsDialog";

constexpr UINT_PTR TIMER_GAME_RUNNING = 1;
constexpr UINT_PTR TIMER_PREVIEW_GIF = 7;   // 0.1.1: animated GIF preview

enum ControlId {
    ID_LBL_SUBTITLE = 1001,
    ID_BTN_LAUNCH_MODS,
    ID_BTN_LAUNCH_VANILLA,
    ID_BTN_LAUNCH_GAME,
    ID_BTN_INSTALL_IMPORTER,
    ID_BTN_INTEGRITY,
    ID_BTN_RELOAD_MODS,
    ID_BTN_PICK_EXE,
    ID_BTN_AUTODETECT,
    ID_BTN_OPEN_MODS,
    ID_BTN_OPEN_IMPORTER,
    ID_BTN_SEARCH_MODS,
    ID_BTN_COMPANIONS,
    ID_BTN_SHORTCUT,
    ID_BTN_CHANGE_ICON,
    ID_BTN_RESET_ICON,
    ID_BTN_OPEN_PAK,

    ID_LBL_SP_WARN,
    ID_LBL_SCRIPTHOOK,
    ID_BTN_SCRIPTHOOK_URL,
    ID_LBL_LAUNCH_ARGS,
    ID_EDIT_LAUNCH_ARGS,

    ID_LBL_MIMI_HEADER,
    ID_CMB_HUNTING,
    ID_BTN_OPEN_FA,
    ID_BTN_MIMI_DOCS,
    ID_LBL_MIMI_NOTE,

    ID_BTN_TAB_3DMIGOTO_ACTIVE,
    ID_BTN_TAB_3DMIGOTO_INACTIVE,
    ID_BTN_TAB_PAK_ACTIVE,
    ID_BTN_TAB_PAK_INACTIVE,
    ID_BTN_TAB_ASSET_ACTIVE,
    ID_BTN_TAB_ASSET_INACTIVE,
    ID_BTN_TAB_SKIN_ACTIVE,
    ID_BTN_TAB_SKIN_INACTIVE,

    ID_EDIT_SEARCH,
    ID_BTN_IMPORT_ZIP,
    ID_BTN_IMPORT_FOLDER,
    ID_BTN_LOCAL,
    ID_BTN_PLAYLIST,
    ID_BTN_REFRESH,
    ID_BTN_ENABLE_ALL,
    ID_BTN_DISABLE_ALL, // reserved; Toggle uses ID_BTN_ENABLE_ALL
    ID_BTN_ENABLE_SEL,
    ID_BTN_DISABLE_SEL,
    ID_BTN_DELETE_SEL,
    ID_BTN_MODMENU,
    ID_BTN_HASHFIX,
    ID_BTN_MODFIXTOOLS,
    ID_BTN_CLEANUP,
    ID_BTN_CHECK_UPDATES,
    ID_BTN_UPDATE_ALL,
    ID_LBL_PRESET,
    ID_CMB_PRESETS,
    ID_BTN_PRESET_SAVE,
    ID_BTN_PRESET_APPLY,
    ID_BTN_PRESET_DELETE,
    ID_BTN_CONFLICTS,
    ID_LV_MODS,

    ID_LBL_PAK_WARNING,
    ID_BTN_PAK_IMPORT,
    ID_BTN_PAK_REFRESH,
    ID_BTN_PAK_DELETE,
    ID_BTN_PAK_OPEN_DIR,
    ID_LV_PAK_MODS,

    ID_LBL_ASSET_INFO,
    ID_BTN_ASSET_IMPORT,
    ID_BTN_ASSET_REAPPLY,
    ID_BTN_ASSET_RESTORE,
    ID_BTN_ASSET_OPEN_DIR,
    ID_BTN_ASSET_DELETE,
    ID_BTN_ASSET_REFRESH,
    ID_BTN_GTA5_ADDEDPEDS,
    ID_LV_ASSET_MODS,
    ID_SKIN_PANEL,

    ID_PROGRESS,
    ID_LBL_STATUS
};

enum ContextMenuId : UINT {
    ID_CTX_MODMENU = 2001,
    ID_CTX_TOGGLE,
    ID_CTX_ENABLE_ONLY,
    ID_CTX_EXCLUDE,
    ID_CTX_PACK,
    ID_CTX_UNPACK,
    ID_CTX_TEXTURE,
    ID_CTX_RELINK,
    ID_CTX_ENABLE_SEL,
    ID_CTX_DISABLE_SEL,
    ID_CTX_OPEN_FOLDER,
    ID_CTX_DELETE
};

enum PrivateMsg : UINT {
    WM_GAME_SCAN_DONE        = WM_APP + 10,
    WM_GAME_DETECT_DONE      = WM_APP + 11,
    WM_GAME_OP_DONE          = WM_APP + 12,
    WM_GAME_PAK_SCAN_DONE    = WM_APP + 13,
    WM_GAME_RELOAD_DONE      = WM_APP + 14,
    WM_GAME_INTEGRITY_DONE   = WM_APP + 15,
    WM_GAME_CONFLICTS_DONE   = WM_APP + 16,
    WM_GAME_ASSET_SCAN_DONE  = WM_APP + 17,
    WM_GAME_SKIN_SELECT      = WM_APP + 18,
    WM_GAME_SKIN_PREVIEW     = WM_APP + 19,
    WM_GAME_MOD_UPDATES_DONE = WM_APP + 20
};

enum class OpKind {
    InstallImporter,
    Launch,
    Import,
    ToggleAll,
    ToggleSelected,
    EnableOnly,
    UpdateAllMods,
    ApplyPreset,
    DeleteMods,
    DeletePakMods,
    ToggleAsset,
    ReapplyAsset,
    RestoreAsset,
    DeleteAssetMods,
    SelectSkin,
    GameAction
};

struct ModGbMeta {
    bool valid = false;
    ULONGLONG modId = 0;
    ULONGLONG fileId = 0;
    ULONGLONG localUpdated = 0;
    ULONGLONG remoteUpdated = 0;
    std::wstring remoteName;
    bool hasUpdate = false;
};

struct ScanResult {
    std::vector<std::wstring> characters;
    bool localOnly = false;
    int gameIndex = -1;
    uint64_t gen = 0;
    std::vector<ModInfo> mods;
    std::vector<ModGbMeta> metas;
    std::vector<ModConflict> conflicts;
};

struct ModUpdatesResult {
    int gameIndex = -1;
    uint64_t gen = 0;
    int checkedCount = 0;
    int errCount = 0;
    std::map<ULONGLONG, std::pair<ULONGLONG, std::wstring>> remoteInfo;
};

struct AssetScanResult {
    int gameIndex = -1;
    uint64_t gen = 0;
    std::vector<AssetMod> mods;
    std::vector<ModConflict> conflicts;
    std::vector<SkinSlot> skinSlots;
};

struct ConflictsResult {
    int gameIndex = -1;
    uint64_t gen = 0;
    std::vector<ModConflict> conflicts;
};

struct PakScanResult {
    int gameIndex = -1;
    uint64_t gen = 0;
    std::wstring dir;
    std::vector<PakMod> mods;
};

struct DetectResult {
    int gameIndex = -1;
    std::vector<std::wstring> paths;
};

struct OpResult {
    std::unique_ptr<ReShadeInfo> reshade;
    bool openReShadeMenu = false;
    std::wstring fpsWarning;
    bool refreshReShade = false;
    OpKind kind = OpKind::Import;
    int gameIndex = -1;
    bool ok = false;
    bool rescan = false;
    bool rescanPak = false;
    bool rescanAsset = false;
    bool refreshHeader = false;
    bool isRepair = false;
    bool integrityFailed = false;
    int assetIdx = -1;
    uint64_t assetGen = 0;
    AssetMod assetMod{};
    IntegrityReport integrityRep;
    std::wstring legacyModPath;
    std::vector<ModSearchItem> legacyCandidates;
    std::vector<AltTexturePack> textureChoices;
    std::unique_ptr<ModInfo> textureMod;
    std::wstring message;
};

struct GamePageState {
    HWND hwnd = nullptr;
    int gameIndex = -1;
    std::wstring gameId;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    uint64_t scanGen = 0;
    uint64_t pakScanGen = 0;
    uint64_t assetScanGen = 0;
    bool busy = false;
    bool populating = false;
    bool populatingPak = false;
    bool populatingAsset = false;
    bool updatingHunting = false;
    bool updatingLaunchArgs = false;
    bool hasPresets = false;
    bool gameRunning = false;
    bool scriptHookInstalled = false;
    int activeTab = 0; // 0 = 3Dmigoto, 1 = .pak
    int assetTab = 0;  // 0 = Asset Mods, 1 = Skin Menu

    std::vector<ModInfo> allMods;
    std::vector<ModGbMeta> modMetas;
    std::map<ULONGLONG, std::pair<ULONGLONG, std::wstring>> gbRemoteCache;
    std::set<ULONGLONG> gbCheckedIds;
    std::vector<int> filteredIdx;
    std::vector<ModConflict> conflicts;
    int selectedAllIdx = -1;
    std::wstring searchQuery;

    std::vector<PakMod> pakMods;
    std::wstring pakDir;

    std::vector<AssetMod> assetMods;
    std::vector<ModConflict> assetConflicts;
    std::vector<SkinSlot> skinSlots;
    int selectedAssetIdx = -1;

    ImporterStatus impStatus;
    std::wstring statusText;
    int progressPct = 0;

    Gdiplus::Image* previewImg = nullptr;
    std::wstring previewPath;
    // ---- 0.1.1 (Claude): several previews per mod (click to switch) + animated GIF (GDI+ FrameDimensionTime, Win7 OK)
    std::vector<std::wstring> previewList;
    int previewIndex = 0;
    UINT gifFrames = 0, gifFrame = 0;
    std::vector<UINT> gifDelays;   // ms per frame
    RECT previewImgRect{};
    HWND cmbSort = nullptr;

    RECT headerRect{};
    RECT previewRect{};

    HWND lblSubtitle = nullptr;
    HWND btnLaunchMods = nullptr;
    HWND btnLaunchVanilla = nullptr;
    HWND btnLaunchGame = nullptr;
    HWND btnInstallImporter = nullptr;
    HWND btnIntegrity = nullptr;
    HWND btnReloadMods = nullptr;
    HWND btnPickExe = nullptr;
    HWND btnAutoDetect = nullptr;
    HWND btnOpenMods = nullptr;
    HWND btnOpenImporter = nullptr;
    HWND btnSearchMods = nullptr;
    HWND btnCompanions = nullptr;
    HWND btnShortcut = nullptr;
    HWND btnChangeIcon = nullptr;
    HWND btnResetIcon = nullptr;
    HWND btnOpenPak = nullptr;

    HWND lblSpWarn = nullptr;
    HWND lblScriptHook = nullptr;
    HWND btnScriptHookUrl = nullptr;
    HWND giTools = nullptr, charFilter = nullptr, hashRefresh = nullptr, reshade = nullptr, giArgs = nullptr;
    HWND reshadePreset = nullptr;
    ReShadeInfo reshadeInfo;
    std::vector<std::wstring> characterNames;
    HWND lblLaunchArgs = nullptr;
    HWND editLaunchArgs = nullptr;

    HWND lblMimiHeader = nullptr;
    HWND cmbHunting = nullptr;
    HWND btnOpenFA = nullptr;
    HWND btnMimiDocs = nullptr;
    HWND lblMimiNote = nullptr;

    HWND btnTab3dActive = nullptr;
    HWND btnTab3dInactive = nullptr;
    HWND btnTabPakActive = nullptr;
    HWND btnTabPakInactive = nullptr;
    HWND btnTabAssetActive = nullptr;
    HWND btnTabAssetInactive = nullptr;
    HWND btnTabSkinActive = nullptr;
    HWND btnTabSkinInactive = nullptr;

    HWND editSearch = nullptr;
    HWND btnImportZip = nullptr;
    HWND btnImportFolder = nullptr;
    HWND btnLocal = nullptr;
    HWND btnPlaylist = nullptr;
    HWND btnRefresh = nullptr;
    HWND btnEnableAll = nullptr;
    HWND menuGroups[kModsGroupCount]{};
    int openMenuGroup = 0;
    HWND unavailableHunting = nullptr, unavailableArgs = nullptr;
    HWND unavailableSearch = nullptr, unavailablePreset = nullptr;
    HWND btnEnableSel = nullptr;
    HWND btnDisableSel = nullptr;
    HWND btnDeleteSel = nullptr;
    HWND btnModMenu = nullptr;
    HWND btnHashFix = nullptr;
    HWND btnModFixTools = nullptr;
    HWND btnCleanup = nullptr;
    HWND btnCheckModUpdates = nullptr;
    HWND btnUpdateAllMods = nullptr;

    HWND lblPreset = nullptr;
    HWND cmbPresets = nullptr;
    HWND btnPresetSave = nullptr;
    HWND btnPresetApply = nullptr;
    HWND btnPresetDelete = nullptr;

    HWND btnConflicts = nullptr;
    HWND lvMods = nullptr;

    HWND lblPakWarning = nullptr;
    HWND btnPakImport = nullptr;
    HWND btnPakRefresh = nullptr;
    HWND btnPakDelete = nullptr;
    HWND btnPakOpenDir = nullptr;
    HWND lvPakMods = nullptr;

    HWND lblAssetInfo = nullptr;
    HWND btnAssetImport = nullptr;
    HWND btnAssetReapply = nullptr;
    HWND btnAssetRestore = nullptr;
    HWND btnAssetOpenDir = nullptr;
    HWND btnAssetDelete = nullptr;
    HWND btnAssetRefresh = nullptr;
    HWND btnGtaAddedPeds = nullptr;
    HWND lvAssetMods = nullptr;
    HWND skinPanel = nullptr;

    HWND progressBar = nullptr;
    HWND lblStatus = nullptr;
};

bool HasPakSupport(const GameDef& g) {
    return g.modType != ModType::Asset && g.pakSubdir && g.pakSubdir[0] != L'\0';
}

bool IsAssetGame(const GameDef* gp) {
    return gp && gp->modType == ModType::Asset;
}

const GameDef* CurrentGamePtr(const GamePageState* st) {
    if (!st) return nullptr;
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return nullptr;
    return &games[st->gameIndex];
}

std::wstring ToLowerW(const std::wstring& s) {
    std::wstring r = s;
    for (wchar_t& ch : r) {
        ch = (wchar_t)std::towlower(ch);
    }
    return r;
}

bool EndsWithInsensitive(const std::wstring& s, const std::wstring& suffix) {
    if (s.size() < suffix.size()) return false;
    return IEquals(s.substr(s.size() - suffix.size()), suffix);
}

bool ContainsCaseInsensitive(const std::wstring& hay, const std::wstring& needle) {
    if (needle.empty()) return true;
    std::wstring h = ToLowerW(hay);
    std::wstring n = ToLowerW(needle);
    return h.find(n) != std::wstring::npos;
}

std::wstring JoinKeys(const std::vector<std::wstring>& keys) {
    std::wstring out;
    for (size_t i = 0; i < keys.size(); ++i) {
        if (i > 0) out += L", ";
        out += keys[i];
    }
    return out;
}

std::wstring FormatSafe1Template(std::wstring tmpl, const std::wstring& arg) {
    size_t pos = tmpl.find(L"%s");
    if (pos != std::wstring::npos) {
        tmpl.replace(pos, 2, arg);
        return tmpl;
    }
    pos = tmpl.find(L"%d");
    if (pos != std::wstring::npos) {
        tmpl.replace(pos, 2, arg);
        return tmpl;
    }
    if (tmpl.empty()) return arg;
    if (tmpl.back() == L'?') return tmpl + L"\n\n" + arg;
    if (tmpl.back() == L'.') tmpl.pop_back();
    if (tmpl.empty()) return arg;
    if (tmpl.back() != L':') tmpl += L":";
    return tmpl + L" " + arg;
}

std::wstring FormatSafe1(const char* key, const std::wstring& arg) {
    return FormatSafe1Template(T(key), arg);
}

std::wstring FormatSafe1TT(const char* key, const wchar_t* vi, const wchar_t* en, const std::wstring& arg) {
    return FormatSafe1Template(TT(key, vi, en), arg);
}

std::wstring FormatWithIntTemplate(std::wstring tmpl, int val) {
    std::wstring sVal = std::to_wstring(val);
    size_t pos = tmpl.find(L"%d");
    if (pos != std::wstring::npos) {
        tmpl.replace(pos, 2, sVal);
        return tmpl;
    }
    pos = tmpl.find(L"%s");
    if (pos != std::wstring::npos) {
        tmpl.replace(pos, 2, sVal);
        return tmpl;
    }
    if (tmpl.empty()) return sVal;
    return sVal + L" " + tmpl;
}

std::wstring FormatWithInt(const char* key, int val) {
    return FormatWithIntTemplate(T(key), val);
}

std::wstring FormatWithIntTT(const char* key, const wchar_t* vi, const wchar_t* en, int val) {
    return FormatWithIntTemplate(TT(key, vi, en), val);
}

std::wstring TrimW(const std::wstring& s) {
    size_t b = 0;
    while (b < s.size() && std::iswspace(s[b])) ++b;
    size_t e = s.size();
    while (e > b && std::iswspace(s[e - 1])) --e;
    return s.substr(b, e - b);
}

std::vector<std::wstring> SplitCommaValues(const std::wstring& csv) {
    std::vector<std::wstring> out;
    size_t start = 0;
    while (start <= csv.size()) {
        size_t comma = csv.find(L',', start);
        std::wstring item = (comma == std::wstring::npos)
            ? csv.substr(start)
            : csv.substr(start, comma - start);
        item = TrimW(item);
        if (!item.empty()) {
            out.push_back(std::move(item));
        }
        if (comma == std::wstring::npos) break;
        start = comma + 1;
    }
    return out;
}

std::wstring FormatInt2TT(const char* key, const wchar_t* vi, const wchar_t* en, int a, int b) {
    std::wstring s = TT(key, vi, en);
    size_t p1 = s.find(L"%d");
    if (p1 != std::wstring::npos) {
        std::wstring sa = std::to_wstring(a);
        s.replace(p1, 2, sa);
        size_t p2 = s.find(L"%d", p1 + sa.size());
        if (p2 != std::wstring::npos) {
            s.replace(p2, 2, std::to_wstring(b));
        }
    }
    return s;
}

std::wstring FormatUpdatingModMsg(int idx, int total, const std::wstring& name) {
    std::wstring s = FormatInt2TT("game.mod_updating_fmt",
                                  L"Đang cập nhật mod (%d/%d): %s",
                                  L"Updating mod (%d/%d): %s", idx, total);
    size_t ps = s.find(L"%s");
    if (ps != std::wstring::npos) {
        s.replace(ps, 2, name);
    }
    return s;
}

std::wstring StripDisabledPrefixW(const std::wstring& name) {
    if (!IStartsWith(name, L"DISABLED")) return name;
    std::wstring rest = name.substr(8);
    if (!rest.empty() && (rest[0] == L' ' || rest[0] == L'_')) {
        rest.erase(0, 1);
    }
    return rest;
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
    std::wstring lower = ToLowerW(url);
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

bool ReadModGbSourceFile(const std::wstring& metaPath, ModGbMeta& out) {
    out = {};
    if (metaPath.empty() || !PathExists(metaPath)) return false;
    std::string raw;
    if (!ReadFileBytes(metaPath, raw) || raw.empty()) return false;
    JVal root;
    if (!ParseJson(raw, root) || root.type != JVal::Obj) return false;
    if (!IEquals(root.wstr("source"), L"gamebanana")) return false;
    ULONGLONG id = JsonU64Val(&root, "id");
    if (id == 0) return false;
    out.valid = true;
    out.modId = id;
    out.fileId = JsonU64Val(&root, "fileId");
    out.localUpdated = JsonU64Val(&root, "updated");
    return true;
}

bool ReadModGbSource(const ModInfo& m, ModGbMeta& out) {
    if (ReadModGbSourceFile(JoinPath(m.path, L".yomi_source.json"), out)) {
        return true;
    }
    if (!m.category.empty()) {
        std::wstring parent = ParentOf(m.path);
        if (!parent.empty() && ReadModGbSourceFile(JoinPath(parent, L".yomi_source.json"), out)) {
            return true;
        }
    }
    return false;
}

bool WriteModGbSource(const std::wstring& modDir, ULONGLONG modId, ULONGLONG fileId, ULONGLONG updatedTs) {
    if (modDir.empty() || !IsDir(modDir) || modId == 0) return false;
    std::string json = "{\"source\":\"gamebanana\",\"id\":" + std::to_string(modId) +
                       ",\"fileId\":" + std::to_string(fileId) +
                       ",\"updated\":" + std::to_string(updatedTs) + "}\n";
    return WriteFileBytes(JoinPath(modDir, L".yomi_source.json"), json);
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
    for (const auto& m : ScanMods(g)) {
        if (!m.path.empty()) outScanPaths.insert(ToLowerW(m.path));
    }
    for (const auto& entry : CollectModTopDirs(ModsDir(g))) {
        outTopDirs.insert(ToLowerW(entry.first));
    }
}

std::vector<std::wstring> FindNewModInstallDirs(const GameDef& g,
                                                const std::set<std::wstring>& beforeScanPaths,
                                                const std::set<std::wstring>& beforeTopDirs) {
    std::vector<std::wstring> out;
    for (const auto& m : ScanMods(g)) {
        if (!m.path.empty() && beforeScanPaths.find(ToLowerW(m.path)) == beforeScanPaths.end()) {
            out.push_back(m.path);
        }
    }
    if (!out.empty()) return out;

    auto topDirs = CollectModTopDirs(ModsDir(g));
    for (const auto& entry : topDirs) {
        if (beforeTopDirs.find(ToLowerW(entry.first)) == beforeTopDirs.end()) {
            out.push_back(entry.first);
        }
    }
    if (!out.empty()) return out;

    if (!topDirs.empty()) {
        auto newest = std::max_element(topDirs.begin(), topDirs.end(),
            [](const std::pair<std::wstring, ULONGLONG>& a, const std::pair<std::wstring, ULONGLONG>& b) {
                return a.second < b.second;
            });
        if (newest != topDirs.end()) {
            out.push_back(newest->first);
        }
    }
    return out;
}

void CenterOverOwner(HWND hwnd, HWND owner) {
    RECT rc{}, rcRef{};
    GetWindowRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (owner && IsWindow(owner)) {
        GetWindowRect(owner, &rcRef);
    } else {
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &rcRef, 0);
    }
    int x = rcRef.left + ((rcRef.right - rcRef.left) - w) / 2;
    int y = rcRef.top + ((rcRef.bottom - rcRef.top) - h) / 2;
    RECT wa{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    if (x < wa.left) x = wa.left;
    if (y < wa.top) y = wa.top;
    if (x + w > wa.right) x = std::max<int>((int)wa.left, (int)wa.right - w);
    if (y + h > wa.bottom) y = std::max<int>((int)wa.top, (int)wa.bottom - h);
    SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);
}

struct ConflictsBtnData {
    bool hover = false;
    bool tracking = false;
};

static LRESULT CALLBACK ConflictsBtnSubclass(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    auto* d = reinterpret_cast<ConflictsBtnData*>(GetPropW(h, L"YomiConfBtn"));
    switch (msg) {
    case WM_MOUSEMOVE:
        if (d && !d->tracking) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, h, 0 };
            TrackMouseEvent(&tme);
            d->tracking = true;
            d->hover = true;
            InvalidateRect(h, nullptr, FALSE);
        }
        break;
    case WM_MOUSELEAVE:
        if (d) {
            d->tracking = false;
            d->hover = false;
            InvalidateRect(h, nullptr, FALSE);
        }
        break;
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(nullptr, IDC_HAND));
        return TRUE;
    case WM_ERASEBKGND:
        return 1;
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, ConflictsBtnSubclass, 3);
        delete d;
        RemovePropW(h, L"YomiConfBtn");
        break;
    }
    return DefSubclassProc(h, msg, wp, lp);
}

void DrawConflictsButton(LPDRAWITEMSTRUCT dis) {
    if (!dis) return;
    RECT rc = dis->rcItem;
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    auto* d = reinterpret_cast<ConflictsBtnData*>(GetPropW(dis->hwndItem, L"YomiConfBtn"));
    bool hover = d && d->hover;
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;

    HDC mem = CreateCompatibleDC(dis->hDC);
    HBITMAP bmp = mem ? CreateCompatibleBitmap(dis->hDC, w, h) : nullptr;
    HGDIOBJ oldBmp = (mem && bmp) ? SelectObject(mem, bmp) : nullptr;
    HDC drawDC = (mem && bmp) ? mem : dis->hDC;

    RECT local = { 0, 0, w, h };
    FillRect(drawDC, &local, Th().bgBrush);

    COLORREF bgCol = Th().dark ? RGB(0x42, 0x32, 0x0E) : RGB(0xFF, 0xF3, 0xCD);
    COLORREF bdCol = Th().dark ? RGB(0xE0, 0xA0, 0x18) : RGB(0xE0, 0x9F, 0x00);
    COLORREF txCol = Th().dark ? RGB(0xFF, 0xD5, 0x6B) : RGB(0x66, 0x47, 0x00);
    if (pressed) {
        bgCol = Blend(bgCol, bdCol, 0.25);
    } else if (hover) {
        bgCol = Blend(bgCol, bdCol, 0.14);
    }

    {
        Gdiplus::Graphics gfx(drawDC);
        gfx.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::GraphicsPath path;
        float r = (float)S(7);
        float d2 = r * 2.0f;
        float wf = (float)w - 1.5f;
        float hf = (float)h - 1.5f;
        if (d2 > hf) d2 = hf;
        if (d2 > wf) d2 = wf;
        path.AddArc(0.5f, 0.5f, d2, d2, 180, 90);
        path.AddArc(0.5f + wf - d2, 0.5f, d2, d2, 270, 90);
        path.AddArc(0.5f + wf - d2, 0.5f + hf - d2, d2, d2, 0, 90);
        path.AddArc(0.5f, 0.5f + hf - d2, d2, d2, 90, 90);
        path.CloseFigure();

        Gdiplus::Color gFill(255, GetRValue(bgCol), GetGValue(bgCol), GetBValue(bgCol));
        Gdiplus::Color gPen(255, GetRValue(bdCol), GetGValue(bdCol), GetBValue(bdCol));
        Gdiplus::SolidBrush br(gFill);
        Gdiplus::Pen pen(gPen, 1.2f);
        gfx.FillPath(&br, &path);
        gfx.DrawPath(&pen, &path);
    }

    int len = GetWindowTextLengthW(dis->hwndItem);
    std::wstring text(len > 0 ? (size_t)len + 1 : 0, L'\0');
    if (len > 0) {
        GetWindowTextW(dis->hwndItem, &text[0], len + 1);
        text.resize((size_t)len);
    }

    SetBkMode(drawDC, TRANSPARENT);
    SetTextColor(drawDC, txCol);
    HFONT f = Th().fontBold ? Th().fontBold : Th().font;
    HFONT oldF = (HFONT)SelectObject(drawDC, f);
    RECT tr = { S(12), 0, w - S(12), h };
    DrawTextW(drawDC, text.c_str(), -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(drawDC, oldF);

    if (mem && bmp) {
        BitBlt(dis->hDC, rc.left, rc.top, w, h, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldBmp);
        DeleteObject(bmp);
    }
    if (mem) DeleteDC(mem);
}

void DrawSinglePlayerBanner(LPDRAWITEMSTRUCT dis) {
    if (!dis) return;
    RECT rc = dis->rcItem;
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    HDC mem = CreateCompatibleDC(dis->hDC);
    HBITMAP bmp = mem ? CreateCompatibleBitmap(dis->hDC, w, h) : nullptr;
    HGDIOBJ oldBmp = (mem && bmp) ? SelectObject(mem, bmp) : nullptr;
    HDC drawDC = (mem && bmp) ? mem : dis->hDC;

    RECT local = { 0, 0, w, h };
    FillRect(drawDC, &local, Th().bgBrush);

    COLORREF bgCol = Th().dark ? RGB(0x46, 0x35, 0x0A) : RGB(0xFF, 0xF3, 0xCD);
    COLORREF bdCol = Th().dark ? RGB(0xE8, 0xAA, 0x20) : RGB(0xD9, 0x93, 0x00);
    COLORREF txCol = Th().dark ? RGB(0xFF, 0xDD, 0x7A) : RGB(0x66, 0x43, 0x00);

    {
        Gdiplus::Graphics gfx(drawDC);
        gfx.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::GraphicsPath path;
        float r = (float)S(7);
        float d2 = r * 2.0f;
        float wf = (float)w - 1.5f;
        float hf = (float)h - 1.5f;
        if (d2 > hf) d2 = hf;
        if (d2 > wf) d2 = wf;
        path.AddArc(0.5f, 0.5f, d2, d2, 180, 90);
        path.AddArc(0.5f + wf - d2, 0.5f, d2, d2, 270, 90);
        path.AddArc(0.5f + wf - d2, 0.5f + hf - d2, d2, d2, 0, 90);
        path.AddArc(0.5f, 0.5f + hf - d2, d2, d2, 90, 90);
        path.CloseFigure();

        Gdiplus::SolidBrush br(Gdiplus::Color(255, GetRValue(bgCol), GetGValue(bgCol), GetBValue(bgCol)));
        Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(bdCol), GetGValue(bdCol), GetBValue(bdCol)), 1.3f);
        gfx.FillPath(&br, &path);
        gfx.DrawPath(&pen, &path);
    }

    int len = GetWindowTextLengthW(dis->hwndItem);
    std::wstring text(len > 0 ? (size_t)len + 1 : 0, L'\0');
    if (len > 0) {
        GetWindowTextW(dis->hwndItem, &text[0], len + 1);
        text.resize((size_t)len);
    }

    SetBkMode(drawDC, TRANSPARENT);
    SetTextColor(drawDC, txCol);
    HFONT f = Th().fontBold ? Th().fontBold : Th().font;
    HFONT oldF = (HFONT)SelectObject(drawDC, f);
    RECT tr = { S(12), S(6), w - S(12), h - S(6) };
    DrawTextW(drawDC, text.c_str(), -1, &tr, DT_LEFT | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(drawDC, oldF);

    if (mem && bmp) {
        BitBlt(dis->hDC, rc.left, rc.top, w, h, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldBmp);
        DeleteObject(bmp);
    }
    if (mem) DeleteDC(mem);
}

struct SkinRowCtrl {
    std::wstring slotName;
    std::vector<std::wstring> variants;
    int curComboSel = 0;
    HWND lblSlot = nullptr;
    HWND cmbVar = nullptr;
    RECT rowRect{};
};

struct SkinPanelState {
    HWND hwnd = nullptr;
    HWND ownerPage = nullptr;
    int scroll = 0;
    int contentHeight = 0;
    bool populating = false;
    std::vector<SkinRowCtrl> rows;
};

SkinPanelState* GetSkinPanelState(HWND h) {
    return reinterpret_cast<SkinPanelState*>(GetWindowLongPtrW(h, GWLP_USERDATA));
}

void LayoutSkinMenuPanel(SkinPanelState* sp) {
    if (!sp || !sp->hwnd) return;
    RECT rc{};
    GetClientRect(sp->hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    int pad = S(8);
    int rowH = S(42);
    int rowGap = S(6);
    sp->contentHeight = sp->rows.empty() ? 0 : (pad + (int)sp->rows.size() * (rowH + rowGap) + pad);
    int maxScroll = std::max(0, sp->contentHeight - h);
    sp->scroll = std::max(0, std::min(sp->scroll, maxScroll));

    SCROLLINFO si = { sizeof(si), SIF_RANGE | SIF_PAGE | SIF_POS, 0, std::max(0, sp->contentHeight - 1), (UINT)std::max(0, h), sp->scroll, 0 };
    SetScrollInfo(sp->hwnd, SB_VERT, &si, TRUE);

    int cmbW = std::min(S(260), std::max(S(150), (w - 2 * pad) * 44 / 100));
    int cmbH = S(26);
    int innerPad = S(10);
    int lblW = std::max(S(80), w - 2 * pad - 2 * innerPad - cmbW - S(10));

    HDWP dwp = sp->rows.empty() ? nullptr : BeginDeferWindowPos((int)sp->rows.size() * 2);
    for (int i = 0; i < (int)sp->rows.size(); ++i) {
        int ry = pad + i * (rowH + rowGap) - sp->scroll;
        sp->rows[i].rowRect = { pad, ry, std::max(pad + S(120), w - pad), ry + rowH };
        int lx = pad + innerPad;
        int ly = ry + (rowH - S(18)) / 2;
        int cx = std::max<int>(lx + lblW + S(8), (int)sp->rows[i].rowRect.right - innerPad - cmbW);
        int cy = ry + (rowH - cmbH) / 2;
        if (dwp) {
            dwp = DeferWindowPos(dwp, sp->rows[i].lblSlot, nullptr, lx, ly, lblW, S(18), SWP_NOZORDER | SWP_NOACTIVATE);
            dwp = DeferWindowPos(dwp, sp->rows[i].cmbVar, nullptr, cx, cy, cmbW, S(220), SWP_NOZORDER | SWP_NOACTIVATE);
        } else {
            MoveWindow(sp->rows[i].lblSlot, lx, ly, lblW, S(18), TRUE);
            MoveWindow(sp->rows[i].cmbVar, cx, cy, cmbW, S(220), TRUE);
        }
    }
    if (dwp) EndDeferWindowPos(dwp);
    InvalidateRect(sp->hwnd, nullptr, TRUE);
}

void ClearSkinMenuPanelRows(SkinPanelState* sp) {
    if (!sp) return;
    for (auto& r : sp->rows) {
        if (r.lblSlot && IsWindow(r.lblSlot)) DestroyWindow(r.lblSlot);
        if (r.cmbVar && IsWindow(r.cmbVar)) DestroyWindow(r.cmbVar);
    }
    sp->rows.clear();
}

void PopulateSkinMenuPanel(GamePageState* st) {
    if (!st || !st->skinPanel) return;
    SkinPanelState* sp = GetSkinPanelState(st->skinPanel);
    if (!sp) return;

    ClearSkinMenuPanelRows(sp);
    sp->populating = true;

    HINSTANCE hi = g_hInst ? g_hInst : GetModuleHandleW(nullptr);
    const wchar_t* origTxt = TT("skinmenu.original", L"Gốc / Original", L"Original");

    for (int i = 0; i < (int)st->skinSlots.size(); ++i) {
        const SkinSlot& s = st->skinSlots[i];
        SkinRowCtrl rc;
        rc.slotName = s.slot;
        rc.variants = s.variants;
        rc.lblSlot = CreateWindowExW(
            0, L"STATIC", s.slot.c_str(),
            WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX | SS_PATHELLIPSIS,
            0, 0, 100, 18, sp->hwnd, (HMENU)(INT_PTR)(4000 + i * 2), hi, nullptr);
        SetFont(rc.lblSlot, Th().font);

        rc.cmbVar = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 180, 220, sp->hwnd, (HMENU)(INT_PTR)(4001 + i * 2), hi, nullptr);
        SetFont(rc.cmbVar, Th().font);
        MakeRoundedInput(rc.cmbVar);

        SendMessageW(rc.cmbVar, CB_ADDSTRING, 0, (LPARAM)origTxt);
        for (const auto& vName : s.variants) {
            SendMessageW(rc.cmbVar, CB_ADDSTRING, 0, (LPARAM)vName.c_str());
        }
        int sel = (s.active >= 0 && s.active < (int)s.variants.size()) ? (s.active + 1) : 0;
        SendMessageW(rc.cmbVar, CB_SETCURSEL, (WPARAM)sel, 0);
        rc.curComboSel = sel;
        sp->rows.push_back(std::move(rc));
    }

    sp->populating = false;
    LayoutSkinMenuPanel(sp);
}

void RevertSkinMenuCombo(GamePageState* st, int slotIdx) {
    if (!st || !st->skinPanel) return;
    SkinPanelState* sp = GetSkinPanelState(st->skinPanel);
    if (!sp || slotIdx < 0 || slotIdx >= (int)sp->rows.size()) return;
    sp->populating = true;
    SendMessageW(sp->rows[slotIdx].cmbVar, CB_SETCURSEL, (WPARAM)sp->rows[slotIdx].curComboSel, 0);
    sp->populating = false;
}

int GetSkinMenuRowComboSel(GamePageState* st, int slotIdx) {
    if (!st || !st->skinPanel) return 0;
    SkinPanelState* sp = GetSkinPanelState(st->skinPanel);
    if (!sp || slotIdx < 0 || slotIdx >= (int)sp->rows.size()) return 0;
    LRESULT sel = SendMessageW(sp->rows[slotIdx].cmbVar, CB_GETCURSEL, 0, 0);
    return (sel == CB_ERR) ? 0 : (int)sel;
}

LRESULT CALLBACK SkinPanelProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    SkinPanelState* sp = GetSkinPanelState(hwnd);
    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        sp = new SkinPanelState();
        sp->hwnd = hwnd;
        sp->ownerPage = reinterpret_cast<HWND>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(sp));
        return 0;
    }
    case WM_SIZE:
        if (sp) LayoutSkinMenuPanel(sp);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        int w = rc.right - rc.left;
        int h = rc.bottom - rc.top;
        if (w > 0 && h > 0) {
            HDC mem = CreateCompatibleDC(hdc);
            HBITMAP bmp = mem ? CreateCompatibleBitmap(hdc, w, h) : nullptr;
            HGDIOBJ oldBmp = (mem && bmp) ? SelectObject(mem, bmp) : nullptr;
            HDC drawDC = (mem && bmp) ? mem : hdc;

            FillRect(drawDC, &rc, Th().bgBrush);
            if (sp) {
                if (sp->rows.empty()) {
                    SetBkMode(drawDC, TRANSPARENT);
                    SetTextColor(drawDC, Th().subtext);
                    HFONT oldF = (HFONT)SelectObject(drawDC, Th().font);
                    const wchar_t* emptyTxt = TT(
                        "skinmenu.empty",
                        L"Chưa có mod skin nào. Hãy nhập mod ở tab Mod Asset.",
                        L"No skin mods yet. Import mods in the Asset Mods tab.");
                    RECT tr = { S(16), S(16), std::max(S(40), w - S(16)), std::max(S(40), h - S(16)) };
                    DrawTextW(drawDC, emptyTxt, -1, &tr, DT_CENTER | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
                    SelectObject(drawDC, oldF);
                } else {
                    Gdiplus::Graphics gfx(drawDC);
                    gfx.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                    Gdiplus::SolidBrush panelBr(Gdiplus::Color(255, GetRValue(Th().panel), GetGValue(Th().panel), GetBValue(Th().panel)));
                    Gdiplus::Pen borderPen(Gdiplus::Color(255, GetRValue(Th().border), GetGValue(Th().border), GetBValue(Th().border)), 1.0f);
                    float r = (float)S(7);
                    float d = r * 2.0f;
                    for (const auto& row : sp->rows) {
                        if (row.rowRect.bottom < 0 || row.rowRect.top > h) continue;
                        float rx = (float)row.rowRect.left + 0.5f;
                        float ry = (float)row.rowRect.top + 0.5f;
                        float rw = (float)(row.rowRect.right - row.rowRect.left) - 1.5f;
                        float rh = (float)(row.rowRect.bottom - row.rowRect.top) - 1.5f;
                        if (rw <= 4.0f || rh <= 4.0f) continue;
                        float dd = std::min(d, std::min(rw, rh));
                        Gdiplus::GraphicsPath path;
                        path.AddArc(rx, ry, dd, dd, 180.0f, 90.0f);
                        path.AddArc(rx + rw - dd, ry, dd, dd, 270.0f, 90.0f);
                        path.AddArc(rx + rw - dd, ry + rh - dd, dd, dd, 0.0f, 90.0f);
                        path.AddArc(rx, ry + rh - dd, dd, dd, 90.0f, 90.0f);
                        path.CloseFigure();
                        gfx.FillPath(&panelBr, &path);
                        gfx.DrawPath(&borderPen, &path);
                    }
                }
            }
            if (mem && bmp) {
                BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
                SelectObject(mem, oldBmp);
                DeleteObject(bmp);
            }
            if (mem) DeleteDC(mem);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp, Th().text);
        SetBkColor((HDC)wp, Th().panel);
        return (LRESULT)Th().panelBrush;
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wp, lp);
    case WM_LBUTTONDOWN:
        if (sp) {
            POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
            for (int i = 0; i < (int)sp->rows.size(); ++i) {
                if (PtInRect(&sp->rows[i].rowRect, pt)) {
                    if (sp->ownerPage) SendMessageW(sp->ownerPage, WM_GAME_SKIN_PREVIEW, (WPARAM)i, 0);
                    break;
                }
            }
        }
        return 0;
    case WM_MOUSEWHEEL:
        if (sp) {
            int old = sp->scroll;
            sp->scroll -= GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * S(44);
            if (sp->scroll != old) LayoutSkinMenuPanel(sp);
            return 0;
        }
        break;
    case WM_VSCROLL:
        if (sp) {
            int old = sp->scroll;
            int line = S(44);
            SCROLLINFO si = { sizeof(si), SIF_ALL };
            GetScrollInfo(hwnd, SB_VERT, &si);
            switch (LOWORD(wp)) {
            case SB_LINEUP: sp->scroll -= line; break;
            case SB_LINEDOWN: sp->scroll += line; break;
            case SB_PAGEUP: sp->scroll -= (int)si.nPage; break;
            case SB_PAGEDOWN: sp->scroll += (int)si.nPage; break;
            case SB_THUMBTRACK:
            case SB_THUMBPOSITION: sp->scroll = si.nTrackPos; break;
            case SB_TOP: sp->scroll = 0; break;
            case SB_BOTTOM: sp->scroll = sp->contentHeight; break;
            }
            if (sp->scroll != old) LayoutSkinMenuPanel(sp);
            return 0;
        }
        break;
    case WM_COMMAND:
        if (sp && !sp->populating) {
            int code = HIWORD(wp);
            HWND ctl = (HWND)lp;
            if (code == CBN_SELCHANGE || code == CBN_SETFOCUS) {
                for (int i = 0; i < (int)sp->rows.size(); ++i) {
                    if (sp->rows[i].cmbVar == ctl) {
                        if (code == CBN_SELCHANGE) {
                            LRESULT sel = SendMessageW(ctl, CB_GETCURSEL, 0, 0);
                            if (sel != CB_ERR && sp->ownerPage) {
                                SendMessageW(sp->ownerPage, WM_GAME_SKIN_SELECT, (WPARAM)i, (LPARAM)sel);
                            }
                        } else if (sp->ownerPage) {
                            SendMessageW(sp->ownerPage, WM_GAME_SKIN_PREVIEW, (WPARAM)i, 0);
                        }
                        return 0;
                    }
                }
            }
        }
        break;
    case WM_YOMI_THEME:
        if (sp) {
            const wchar_t* origTxt = TT("skinmenu.original", L"Gốc / Original", L"Original");
            sp->populating = true;
            for (auto& r : sp->rows) {
                SetFont(r.lblSlot, Th().font);
                SetFont(r.cmbVar, Th().font);
                LRESULT cur = SendMessageW(r.cmbVar, CB_GETCURSEL, 0, 0);
                SendMessageW(r.cmbVar, CB_DELETESTRING, 0, 0);
                SendMessageW(r.cmbVar, CB_INSERTSTRING, 0, (LPARAM)origTxt);
                SendMessageW(r.cmbVar, CB_SETCURSEL, cur != CB_ERR ? cur : 0, 0);
                MakeRoundedInput(r.cmbVar);
            }
            sp->populating = false;
            LayoutSkinMenuPanel(sp);
            InvalidateRect(hwnd, nullptr, TRUE);
        }
        return 0;
    case WM_DESTROY:
        if (sp) {
            ClearSkinMenuPanelRows(sp);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            delete sp;
        }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

bool HasScriptHookRow(const GameDef* gp) {
    return gp && gp->id && IEquals(gp->id, L"gta5");
}

bool HasLaunchArgsRow(const GameDef* gp) {
    return gp && (IEquals(gp->id, L"gi") || gp->singlePlayerOnly || (gp->defaultLaunchArgs && gp->defaultLaunchArgs[0]) || IEquals(gp->id, L"gta5"));
}

void ShowConflictsDialog(HWND owner, const std::vector<ModConflict>& conflicts, bool isAsset = false);
void ShowModMenuDialog(HWND owner, const GameDef& g, const ModInfo& m);
void ShowHashFixDialog(HWND owner, const GameDef& g, const std::vector<ModInfo>& mods, int initialModIdx);
void ShowCleanupDialog(HWND owner, const GameDef& g);
void ShowModFixDialog(HWND owner, const GameDef& g, const ModInfo& m);
void ShowAddedPedsDialog(HWND owner, const GameDef& g);

std::wstring FormatSummary(int enabledCount, size_t totalCount) {
    return std::wstring(T("game.mods_summary")) + L": " +
           std::to_wstring(enabledCount) + L"/" + std::to_wstring(totalCount);
}

std::wstring FormatPakSummary(int enabledCount, size_t totalCount) {
    std::wstring tmpl = T("pak.summary");
    size_t p1 = tmpl.find(L"%d");
    if (p1 != std::wstring::npos) {
        std::wstring s1 = std::to_wstring(enabledCount);
        tmpl.replace(p1, 2, s1);
        size_t p2 = tmpl.find(L"%d", p1 + s1.size());
        if (p2 != std::wstring::npos) {
            tmpl.replace(p2, 2, std::to_wstring(totalCount));
        }
        return tmpl;
    }
    return tmpl + L": " + std::to_wstring(enabledCount) + L"/" + std::to_wstring(totalCount);
}

const wchar_t* ArchivePickFilter() {
    return L"Archive (*.zip;*.7z;*.rar;*.tar;*.gz;*.tgz;*.xz;*.txz;*.bz2;*.tbz2;*.cab;*.iso;*.zipx;*.001;*.fantome)\0"
           L"*.zip;*.7z;*.rar;*.tar;*.gz;*.tgz;*.xz;*.txz;*.bz2;*.tbz2;*.cab;*.iso;*.zipx;*.001;*.fantome\0"
           L"All Files (*.*)\0*.*\0";
}

std::wstring BuildPakPickFilter() {
    const wchar_t* raw = T("pak.pick_file_filter");
    if (!raw || !raw[0]) {
        std::wstring f = L"Pak / Archive (*.pak;*.zip;*.7z;*.rar;*.tar;*.gz;*.tgz;*.xz;*.txz;*.bz2;*.tbz2;*.cab;*.iso;*.zipx;*.001;*.fantome)";
        f.push_back(L'\0');
        f += L"*.pak;*.zip;*.7z;*.rar;*.tar;*.gz;*.tgz;*.xz;*.txz;*.bz2;*.tbz2;*.cab;*.iso;*.zipx;*.001;*.fantome";
        f.push_back(L'\0');
        f += L"All Files (*.*)";
        f.push_back(L'\0');
        f += L"*.*";
        f.push_back(L'\0');
        f.push_back(L'\0');
        return f;
    }

    size_t firstLen = wcslen(raw);
    if (raw[firstLen + 1] != L'\0') {
        size_t total = firstLen + 1;
        while (raw[total] != L'\0') {
            total += wcslen(raw + total) + 1;
        }
        std::wstring out(raw, total + 1);
        return out;
    }

    std::wstring s(raw, firstLen);
    if (s.find(L'|') != std::wstring::npos) {
        std::wstring out;
        for (wchar_t ch : s) {
            out.push_back(ch == L'|' ? L'\0' : ch);
        }
        out.push_back(L'\0');
        out.push_back(L'\0');
        return out;
    }

    std::wstring out = s;
    out.push_back(L'\0');
    out += L"*.pak;*.zip;*.7z;*.rar;*.tar;*.gz;*.tgz;*.xz;*.txz;*.bz2;*.tbz2;*.cab;*.iso;*.zipx;*.001;*.fantome";
    out.push_back(L'\0');
    out += L"All Files (*.*)";
    out.push_back(L'\0');
    out += L"*.*";
    out.push_back(L'\0');
    out.push_back(L'\0');
    return out;
}

GamePageState* GetState(HWND hwnd) {
    return reinterpret_cast<GamePageState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
}

void PostProgressMsg(const std::shared_ptr<std::atomic<bool>>& alive, HWND hwnd, int pct, const std::wstring& msg) {
    if (!*alive) return;
    auto* txt = new std::wstring(msg);
    if (!PostMessageW(hwnd, WM_YOMI_PROGRESS, (WPARAM)std::max(0, std::min(100, pct)), (LPARAM)txt)) {
        delete txt;
    }
}

void FreePreviewImage(GamePageState* st) {
    if (st->gifFrames > 1 && st->hwnd) KillTimer(st->hwnd, TIMER_PREVIEW_GIF);   // 0.1.1
    st->gifFrames = st->gifFrame = 0;
    st->gifDelays.clear();
    if (st->previewImg) {
        delete st->previewImg;
        st->previewImg = nullptr;
    }
    st->previewPath.clear();
}

// Loads preview image via IStream in memory so the file on disk is never locked during rename/delete.
Gdiplus::Image* LoadImageNoLock(const std::wstring& path) {
    if (path.empty() || !PathExists(path)) return nullptr;
    std::string bytes;
    if (!ReadFileBytes(path, bytes) || bytes.empty()) return nullptr;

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

// 0.1.1: GIF frames + delays (PropertyTagFrameDelay, 1/100 s); timer only while the GIF is shown
void StartPreviewAnimation(GamePageState* st) {
    st->gifFrames = st->gifFrame = 0;
    st->gifDelays.clear();
    if (!st->previewImg) return;
    UINT dims = st->previewImg->GetFrameDimensionsCount();
    if (dims == 0) return;
    std::vector<GUID> ids(dims);
    st->previewImg->GetFrameDimensionsList(ids.data(), dims);
    UINT frames = st->previewImg->GetFrameCount(&ids[0]);
    if (frames < 2 || frames > 2000) return;
    st->gifFrames = frames;
    st->gifDelays.assign(frames, 100);
    UINT sz = st->previewImg->GetPropertyItemSize(PropertyTagFrameDelay);
    if (sz > sizeof(Gdiplus::PropertyItem)) {
        std::vector<BYTE> buf(sz);
        auto* pi = reinterpret_cast<Gdiplus::PropertyItem*>(buf.data());
        if (st->previewImg->GetPropertyItem(PropertyTagFrameDelay, sz, pi) == Gdiplus::Ok && pi->value) {
            const UINT* d = static_cast<const UINT*>(pi->value);
            UINT n = std::min<UINT>(frames, pi->length / sizeof(UINT));
            for (UINT i = 0; i < n; ++i) st->gifDelays[i] = std::max<UINT>(20, d[i] * 10);
        }
    }
    SetTimer(st->hwnd, TIMER_PREVIEW_GIF, st->gifDelays[0], nullptr);
}

void ShowPreviewAt(GamePageState* st, int index) {
    if (st->previewList.empty()) { FreePreviewImage(st); return; }
    int n = (int)st->previewList.size();
    st->previewIndex = ((index % n) + n) % n;
    const std::wstring& path = st->previewList[st->previewIndex];
    if (path == st->previewPath && st->previewImg) return;
    FreePreviewImage(st);
    st->previewImg = LoadImageNoLock(path);
    st->previewPath = path;
    StartPreviewAnimation(st);
}

void UpdatePreviewForSelection(GamePageState* st) {
    std::vector<std::wstring> list;
    const GameDef* gp = CurrentGamePtr(st);
    if (IsAssetGame(gp)) {
        if (st->selectedAssetIdx >= 0 && st->selectedAssetIdx < (int)st->assetMods.size()) {
            const auto& pv = st->assetMods[st->selectedAssetIdx].preview;
            if (!pv.empty()) list.push_back(pv);
        }
    } else if (st->selectedAllIdx >= 0 && st->selectedAllIdx < (int)st->allMods.size()) {
        const ModInfo& m = st->allMods[st->selectedAllIdx];
        list = m.previews;
        if (list.empty() && !m.preview.empty()) list.push_back(m.preview);
    }
    if (list != st->previewList) {
        st->previewList = std::move(list);
        st->previewIndex = 0;
        if (st->previewList.empty()) FreePreviewImage(st);
        else ShowPreviewAt(st, 0);
    }
    InvalidateRect(st->hwnd, &st->previewRect, FALSE);
}

void SetStatus(GamePageState* st, const std::wstring& msg, int pct = -1) {
    st->statusText = msg;
    if (st->lblStatus) {
        SetWindowTextW(st->lblStatus, msg.c_str());
    }
    if (pct >= 0 && st->progressBar) {
        st->progressPct = std::max(0, std::min(100, pct));
        SendMessageW(st->progressBar, PBM_SETPOS, (WPARAM)st->progressPct, 0);
    }
}

void UpdateMimiToolsControls(GamePageState* st, const GameDef* gp) {
    bool showMimi = (gp && gp->modType != ModType::Asset);
    if (!showMimi) return;

    int mode = GetHuntingMode(*gp);
    st->updatingHunting = true;
    SendMessageW(st->cmbHunting, CB_RESETCONTENT, 0, 0);
    if (mode < 0 || mode > 2) {
        SendMessageW(st->cmbHunting, CB_ADDSTRING, 0, (LPARAM)TT("mimitools.hunting_missing", L"Chưa có d3dx.ini", L"No d3dx.ini"));
        SendMessageW(st->cmbHunting, CB_SETCURSEL, 0, 0);
        EnableWindow(st->cmbHunting, FALSE);
    } else {
        SendMessageW(st->cmbHunting, CB_ADDSTRING, 0, (LPARAM)TT("mimitools.hunting_0", L"Hunting: Tắt (0)", L"Hunting: Off (0)"));
        SendMessageW(st->cmbHunting, CB_ADDSTRING, 0, (LPARAM)TT("mimitools.hunting_1", L"Hunting: Bật (1)", L"Hunting: On (1)"));
        SendMessageW(st->cmbHunting, CB_ADDSTRING, 0, (LPARAM)TT("mimitools.hunting_2", L"Hunting: Bật-ẩn (2)", L"Hunting: On-hidden (2)"));
        SendMessageW(st->cmbHunting, CB_SETCURSEL, (WPARAM)mode, 0);
        EnableWindow(st->cmbHunting, !st->busy);
    }
    st->updatingHunting = false;

    SetRowEnabled(st->btnOpenFA, !st->busy);
    SetRowEnabled(st->btnMimiDocs, !st->busy);
}

void UpdateConflictsBanner(GamePageState* st) {
    if (!st || !st->btnConflicts) return;
    const GameDef* gp = CurrentGamePtr(st);
    bool isAsset = IsAssetGame(gp);
    bool showConf = false;
    if (gp && isAsset) {
        if (!st->assetConflicts.empty()) {
            std::wstring txt = FormatWithIntTT(
                "asset.conflicts_banner",
                L"⚠ %d xung đột tệp giữa các mod asset",
                L"⚠ %d file conflicts between asset mods",
                (int)st->assetConflicts.size());
            SetWindowTextW(st->btnConflicts, txt.c_str());
            InvalidateRect(st->btnConflicts, nullptr, FALSE);
            showConf = true;
        }
    } else if (gp && st->activeTab == 0 && !st->conflicts.empty()) {
        std::wstring txt = FormatWithInt("game.conflicts", (int)st->conflicts.size());
        SetWindowTextW(st->btnConflicts, txt.c_str());
        InvalidateRect(st->btnConflicts, nullptr, FALSE);
        showConf = true;
    }
    ShowWindow(st->btnConflicts, showConf ? SW_SHOW : SW_HIDE);
}

void UpdateModSelectionButtons(GamePageState* st) {
    if (!st) return;
    int selCount = st->lvMods ? ListView_GetSelectedCount(st->lvMods) : 0;
    bool hasAnySel = (selCount >= 1);
    bool oneSel = (selCount == 1 && st->selectedAllIdx >= 0 && st->selectedAllIdx < (int)st->allMods.size());

    if (st->btnEnableSel) SetRowEnabled(st->btnEnableSel, !st->busy && hasAnySel);
    if (st->btnDisableSel) SetRowEnabled(st->btnDisableSel, !st->busy && hasAnySel);
    if (st->btnDeleteSel) SetRowEnabled(st->btnDeleteSel, !st->busy && hasAnySel);
    if (st->btnModMenu) SetRowEnabled(st->btnModMenu, !st->busy && oneSel);
    if (st->btnModFixTools) SetRowEnabled(st->btnModFixTools, !st->busy && (selCount == 0 || oneSel));
    if (st->btnHashFix) SetRowEnabled(st->btnHashFix, !st->busy && (selCount == 0 || oneSel));
    if (st->btnAssetDelete) {
        int assetSel = st->lvAssetMods ? ListView_GetSelectedCount(st->lvAssetMods) : 0;
        bool hasAssetSel = (assetSel >= 1) || (st->selectedAssetIdx >= 0 && st->selectedAssetIdx < (int)st->assetMods.size());
        SetRowEnabled(st->btnAssetDelete, !st->busy && hasAssetSel);
    }
}

void RefreshGameRunningState(GamePageState* st) {
    if (!st) return;
    const auto& games = Games();
    bool validGame = (st->gameIndex >= 0 && st->gameIndex < (int)games.size());
    bool isAsset = (validGame && games[st->gameIndex].modType == ModType::Asset);
    st->gameRunning = validGame ? IsGameRunning(games[st->gameIndex]) : false;
    if (st->btnReloadMods) {
        SetRowEnabled(st->btnReloadMods, !st->busy && validGame && !isAsset && st->gameRunning);
    }
}

void UpdateTabVisibility(GamePageState* st, const GameDef* gp) {
    bool validGame = (gp != nullptr);
    bool isAsset = (validGame && gp->modType == ModType::Asset);
    bool isMigoto = (validGame && !isAsset);
    bool hasPak = (isMigoto && HasPakSupport(*gp));
    if (!hasPak) {
        st->activeTab = 0;
    }

    SetRowEnabled(st->btnCompanions, validGame && !st->busy);
    SetRowEnabled(st->btnTab3dInactive, isMigoto && !st->busy);
    SetRowEnabled(st->btnTabPakInactive, hasPak && !st->busy);
    SetRowEnabled(st->btnTabAssetInactive, isAsset && !st->busy);
    SetRowEnabled(st->btnTabSkinInactive, isAsset && !st->busy);
    SetRowEnabled(st->giTools, validGame && (IEquals(gp->id, L"gi") || (gp->toolLinks && *gp->toolLinks)) && !st->busy);   // 0.0.9 toolLinks
    SetRowEnabled(st->giArgs, validGame && IEquals(gp->id, L"gi") && !st->busy);
    SetRowEnabled(st->hashRefresh, isMigoto && !st->busy);
    SetRowEnabled(st->reshade, validGame && !st->busy);
    int sw3d = (isMigoto && st->activeTab == 0) ? SW_SHOW : SW_HIDE;
    ShowWindow(st->lvMods, sw3d);

    int swPak = (hasPak && st->activeTab == 1) ? SW_SHOW : SW_HIDE;
    ShowWindow(st->lblPakWarning, swPak);
    ShowWindow(st->lvPakMods, swPak);

    int swAssetInfo = isAsset ? SW_SHOW : SW_HIDE;
    int swAssetList = (isAsset && st->assetTab == 0) ? SW_SHOW : SW_HIDE;
    int swAssetSkin = (isAsset && st->assetTab == 1) ? SW_SHOW : SW_HIDE;
    ShowWindow(st->lblAssetInfo, swAssetInfo);
    ShowWindow(st->lvAssetMods, swAssetList);
    ShowWindow(st->skinPanel, swAssetSkin);

    bool showConf = isAsset ? !st->assetConflicts.empty()
                            : (isMigoto && st->activeTab == 0 && !st->conflicts.empty());
    ShowWindow(st->btnConflicts, showConf ? SW_SHOW : SW_HIDE);
}

void UpdateBulkToggle(GamePageState* st) {
    const bool hasEligibleMods = std::any_of(st->allMods.begin(), st->allMods.end(),
        [](const ModInfo& mod) { return !mod.excluded; });
    SetRowToggle(st->btnEnableAll, hasEligibleMods &&
        std::all_of(st->allMods.begin(), st->allMods.end(),
            [](const ModInfo& mod) { return mod.excluded || mod.enabled; }));
    SetRowEnabled(st->btnEnableAll, !st->busy && st->activeTab == 0 && hasEligibleMods);
}

void UpdateHeaderAndButtons(GamePageState* st) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        st->gameRunning = false;
        SetWindowTextW(st->lblSubtitle, T("err.not_found"));
        SetRowEnabled(st->btnLaunchGame, false);
        SetRowEnabled(st->btnLaunchMods, false);
        SetRowEnabled(st->btnLaunchVanilla, false);
        SetRowEnabled(st->btnInstallImporter, false);
        SetRowEnabled(st->btnIntegrity, false);
        SetRowEnabled(st->btnReloadMods, false);
        SetRowEnabled(st->btnPickExe, false);
        SetRowEnabled(st->btnAutoDetect, false);
        SetRowEnabled(st->btnOpenMods, false);
        SetRowEnabled(st->btnOpenImporter, false);
        SetRowEnabled(st->btnSearchMods, false);
        SetRowEnabled(st->btnShortcut, false);
        SetRowEnabled(st->btnChangeIcon, false);
        SetRowEnabled(st->btnResetIcon, false);
        SetRowEnabled(st->btnOpenPak, false);
        SetRowEnabled(st->btnModMenu, false);
        SetRowEnabled(st->btnAssetImport, false);
        SetRowEnabled(st->btnAssetReapply, false);
        SetRowEnabled(st->btnAssetRestore, false);
        SetRowEnabled(st->btnAssetOpenDir, false);
        SetRowEnabled(st->btnAssetDelete, false);
        SetRowEnabled(st->btnAssetRefresh, false);
        SetRowEnabled(st->btnGtaAddedPeds, false);
        SetRowEnabled(st->btnHashFix, false);
        SetRowEnabled(st->btnModFixTools, false);
        SetRowEnabled(st->btnCleanup, false);
        if (st->btnEnableSel) SetRowEnabled(st->btnEnableSel, false);
        if (st->btnDisableSel) SetRowEnabled(st->btnDisableSel, false);
        if (st->btnDeleteSel) SetRowEnabled(st->btnDeleteSel, false);
        if (st->btnCheckModUpdates) SetRowEnabled(st->btnCheckModUpdates, false);
        if (st->btnUpdateAllMods) SetRowEnabled(st->btnUpdateAllMods, false);
        SetRowEnabled(st->btnScriptHookUrl, false);
        st->scriptHookInstalled = false;
        UpdateMimiToolsControls(st, nullptr);
        UpdateTabVisibility(st, nullptr);
        StyleProgressBar(st->progressBar, Th().accent);
        InvalidateRect(st->hwnd, nullptr, FALSE);
        return;
    }

    const GameDef& g = games[st->gameIndex];
    const GameState& gs = StateOf(g);
    bool isAsset = (g.modType == ModType::Asset);
    bool exeOk = !gs.exePath.empty() && PathExists(gs.exePath);

    if (HasScriptHookRow(&g)) {
        st->scriptHookInstalled = GtaScriptHookInstalled(g);
        std::wstring shText = st->scriptHookInstalled
            ? TT("gta.scripthook_ok",
                 L"Script Hook V: Đã có (ScriptHookV.dll + dinput8.dll)",
                 L"Script Hook V: Installed (ScriptHookV.dll + dinput8.dll)")
            : TT("gta.scripthook_missing",
                 L"Script Hook V: Chưa có",
                 L"Script Hook V: Not installed");
        SetWindowTextW(st->lblScriptHook, shText.c_str());
        SetRowEnabled(st->btnScriptHookUrl, !st->busy);
    } else {
        st->scriptHookInstalled = false;
    }

    if (HasLaunchArgsRow(&g)) {
        st->updatingLaunchArgs = true;
        SetWindowTextW(st->editLaunchArgs, EffectiveLaunchArgs(g).c_str());
        st->updatingLaunchArgs = false;
        EnableWindow(st->editLaunchArgs, !st->busy);
    }

    if (isAsset) {
        std::wstring sub = exeOk ? gs.exePath : T("game.exe_not_set");
        if (exeOk && g.assetRoot && *g.assetRoot) {
            std::wstring targetDir = AssetTargetDir(g);
            if (!targetDir.empty()) {
                sub += L"  |  " + targetDir;
            }
        }
        SetWindowTextW(st->lblSubtitle, sub.c_str());

        StyleProgressBar(st->progressBar, g.accent);
        SetRowAccent(st->btnLaunchGame, g.accent);
        SetRowEnabled(st->btnLaunchGame, !st->busy && exeOk);
        SetRowEnabled(st->btnPickExe, !st->busy);
        SetRowEnabled(st->btnAutoDetect, !st->busy);
        SetRowEnabled(st->btnSearchMods, !st->busy);
        SetRowEnabled(st->btnShortcut, !st->busy && exeOk && !IsWine());
        SetRowEnabled(st->btnChangeIcon, !st->busy);
        SetRowEnabled(st->btnResetIcon, !st->busy && !gs.customIcon.empty());

        bool anyAssetEnabled = false;
        for (const auto& am : st->assetMods) {
            if (am.enabled) { anyAssetEnabled = true; break; }
        }
        SetRowEnabled(st->btnAssetImport, !st->busy);
        SetRowEnabled(st->btnAssetRefresh, !st->busy);
        SetRowEnabled(st->btnAssetReapply, !st->busy && anyAssetEnabled);
        SetRowEnabled(st->btnAssetRestore, !st->busy && anyAssetEnabled);
        SetRowEnabled(st->btnAssetOpenDir, !st->busy);
        SetRowEnabled(st->btnGtaAddedPeds, !st->busy && g.id && IEquals(g.id, L"gta5"));
        UpdateModSelectionButtons(st);

        UpdateMimiToolsControls(st, &g);
        UpdateConflictsBanner(st);
        UpdateTabVisibility(st, &g);

        InvalidateRect(st->hwnd, &st->headerRect, FALSE);
        return;
    }

    st->impStatus = GetImporterStatus(g);

    std::wstring sub = g.importer;
    sub += L": ";
    if (st->impStatus.installed) {
        sub += T("game.importer_installed");
        if (!st->impStatus.version.empty()) {
            sub += L" ";
            sub += st->impStatus.version;
        }
    } else {
        sub += T("game.importer_missing");
    }

    if (g.usesXxmiLibs) {
        sub += L"  |  ";
        sub += T("game.xxmi_libs");
        sub += L": ";
        if (st->impStatus.libsInstalled) {
            sub += st->impStatus.libsVersion.empty() ? T("app.installed") : st->impStatus.libsVersion;
        } else {
            sub += T("game.importer_missing");
        }
    }

    sub += L"  |  ";
    sub += exeOk ? gs.exePath : T("game.exe_not_set");
    SetWindowTextW(st->lblSubtitle, sub.c_str());

    StyleProgressBar(st->progressBar, g.accent);
    SetRowAccent(st->btnLaunchMods, g.accent);
    SetRowEnabled(st->btnLaunchMods, !st->busy && st->impStatus.installed && exeOk);
    SetRowEnabled(st->btnLaunchVanilla, !st->busy && exeOk);
    SetRowEnabled(st->btnInstallImporter, !st->busy);
    SetRowEnabled(st->btnIntegrity, !st->busy);
    SetRowEnabled(st->btnReloadMods, !st->busy && st->gameRunning);
    SetRowEnabled(st->btnPickExe, !st->busy);
    SetRowEnabled(st->btnAutoDetect, !st->busy);
    SetRowEnabled(st->btnOpenMods, !st->busy);
    SetRowEnabled(st->btnOpenImporter, !st->busy);
    SetRowEnabled(st->btnSearchMods, !st->busy);
    SetRowEnabled(st->btnShortcut, !st->busy && exeOk && !IsWine());
    SetRowEnabled(st->btnChangeIcon, !st->busy);
    SetRowEnabled(st->btnResetIcon, !st->busy && !gs.customIcon.empty());
    SetRowEnabled(st->btnOpenPak, !st->busy && HasPakSupport(g));

    SetRowEnabled(st->btnImportZip, !st->busy);
    SetRowEnabled(st->btnImportFolder, !st->busy);
    SetRowEnabled(st->btnRefresh, !st->busy);
    SetRowEnabled(st->btnLocal, !st->busy);
    SetRowEnabled(st->btnPlaylist, !st->busy);
    UpdateBulkToggle(st);
    SetRowEnabled(st->btnCleanup, !st->busy);
    int updatableCount = 0;
    for (const auto& meta : st->modMetas) {
        if (meta.valid && meta.hasUpdate) ++updatableCount;
    }
    if (st->btnCheckModUpdates) SetRowEnabled(st->btnCheckModUpdates, !st->busy && !st->allMods.empty());
    if (st->btnUpdateAllMods) SetRowEnabled(st->btnUpdateAllMods, !st->busy && updatableCount > 0);
    UpdateModSelectionButtons(st);

    SetRowEnabled(st->btnPresetSave, !st->busy);
    SetRowEnabled(st->btnPresetApply, !st->busy && st->hasPresets);
    SetRowEnabled(st->btnPresetDelete, !st->busy && st->hasPresets);
    EnableWindow(st->cmbPresets, !st->busy && st->hasPresets);
    EnableWindow(st->editSearch, !st->busy);

    SetRowEnabled(st->btnPakImport, !st->busy && HasPakSupport(g));
    SetRowEnabled(st->btnPakRefresh, !st->busy && HasPakSupport(g));
    SetRowEnabled(st->btnPakDelete, !st->busy && !st->pakMods.empty());
    SetRowEnabled(st->btnPakOpenDir, !st->busy && HasPakSupport(g));

    UpdateMimiToolsControls(st, &g);
    UpdateConflictsBanner(st);
    UpdateTabVisibility(st, &g);

    InvalidateRect(st->hwnd, &st->headerRect, FALSE);
}

void SetBusy(GamePageState* st, bool busy, const std::wstring& status = L"") {
    st->busy = busy;
    if (!status.empty()) {
        SetStatus(st, status, busy ? 0 : 100);
    } else if (!busy && st->progressBar) {
        SendMessageW(st->progressBar, PBM_SETPOS, 0, 0);
    }
    UpdateHeaderAndButtons(st);
}

void ReloadPresets(GamePageState* st) {
    SendMessageW(st->cmbPresets, CB_RESETCONTENT, 0, 0);
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        st->hasPresets = false;
        return;
    }
    const GameDef& g = games[st->gameIndex];

    std::vector<std::wstring> presets = ListPresets(g);
    st->hasPresets = !presets.empty();
    if (presets.empty()) {
        SendMessageW(st->cmbPresets, CB_ADDSTRING, 0, (LPARAM)T("game.preset_none"));
        SendMessageW(st->cmbPresets, CB_SETCURSEL, 0, 0);
        return;
    }

    for (const auto& p : presets) {
        SendMessageW(st->cmbPresets, CB_ADDSTRING, 0, (LPARAM)p.c_str());
    }

    int sel = 0;
    const std::wstring& last = StateOf(g).lastPreset;
    if (!last.empty()) {
        LRESULT found = SendMessageW(st->cmbPresets, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)last.c_str());
        if (found != CB_ERR) sel = (int)found;
    }
    SendMessageW(st->cmbPresets, CB_SETCURSEL, (WPARAM)sel, 0);
}

std::wstring GetSelectedPreset(GamePageState* st) {
    if (!st->hasPresets) return L"";
    LRESULT idx = SendMessageW(st->cmbPresets, CB_GETCURSEL, 0, 0);
    if (idx == CB_ERR) return L"";
    LRESULT len = SendMessageW(st->cmbPresets, CB_GETLBTEXTLEN, (WPARAM)idx, 0);
    if (len == CB_ERR || len <= 0) return L"";
    std::wstring buf((size_t)len + 1, L'\0');
    SendMessageW(st->cmbPresets, CB_GETLBTEXT, (WPARAM)idx, (LPARAM)&buf[0]);
    buf.resize((size_t)len);
    return buf;
}

std::wstring ModStatusText(const ModInfo& m) {
    std::wstring status = m.enabled ? T("game.status_on") : T("game.status_off");
    if (m.packed) status = TT("game.packed", L"Đã nén", L"Packed");
    if (m.excluded) status += std::wstring(L" · ") + TT("game.excluded", L"Loại trừ", L"Excluded");
    if (m.noIni) status += std::wstring(L" · ") + TT("game.no_ini", L"Không có INI", L"No INI");
    else if (!m.iniError.empty()) status += std::wstring(L" · ") + T("game.status_ini_err");
    return status;
}

std::wstring ModUpdateText(const GamePageState* st, int allIdx) {
    if (!st || allIdx < 0 || allIdx >= (int)st->modMetas.size()) return L"";
    const ModGbMeta& meta = st->modMetas[allIdx];
    if (!meta.valid) return L"";
    if (meta.hasUpdate) {
        return std::wstring(L"⬆ ") + TT("game.mod_update_avail", L"Có bản mới", L"Update available");
    }
    if (st->gbCheckedIds.find(meta.modId) != st->gbCheckedIds.end()) {
        return TT("game.mod_up_to_date", L"Mới nhất", L"Up to date");
    }
    return L"";
}

void PopulateModsListView(GamePageState* st) {
    const auto* current = CurrentGamePtr(st);
    const auto stored = current ? StateOf(*current).charFilter : L"";
    int selected = 0;
    SendMessageW(st->charFilter, CB_RESETCONTENT, 0, 0);
    SendMessageW(st->charFilter, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(
        TT("gi.all_chars", L"Mọi nhân vật", L"All characters")));
    for (size_t i = 0; i < st->characterNames.size(); ++i) {
        SendMessageW(st->charFilter, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(st->characterNames[i].c_str()));
        if (IEquals(st->characterNames[i], stored)) selected = static_cast<int>(i + 1);
    }
    SendMessageW(st->charFilter, CB_SETCURSEL, selected, 0);
    const int sortMode = current ? StateOf(*current).sortMode : 0;   // 0.1.1
    SendMessageW(st->cmbSort, CB_RESETCONTENT, 0, 0);
    SendMessageW(st->cmbSort, CB_ADDSTRING, 0, (LPARAM)TT("sort.name", L"Sắp xếp: Tên A–Z", L"Sort: Name A–Z"));
    SendMessageW(st->cmbSort, CB_ADDSTRING, 0, (LPARAM)TT("sort.updated", L"Sắp xếp: Mới cập nhật", L"Sort: Recently updated"));
    SendMessageW(st->cmbSort, CB_ADDSTRING, 0, (LPARAM)TT("sort.match", L"Sắp xếp: Phù hợp nhất", L"Sort: Best match"));
    SendMessageW(st->cmbSort, CB_ADDSTRING, 0, (LPARAM)TT("sort.enabled", L"Sắp xếp: Đang bật trước", L"Sort: Enabled first"));
    SendMessageW(st->cmbSort, CB_SETCURSEL, sortMode, 0);
    st->filteredIdx.clear();
    for (int i = 0; i < (int)st->allMods.size(); ++i) {
        const ModInfo& m = st->allMods[i];
        if (selected && !IEquals(m.character, stored)) continue;
        if (!st->searchQuery.empty()) {
            std::wstring keys = JoinKeys(m.keys);
            if (!ContainsCaseInsensitive(m.displayName, st->searchQuery) &&
                !ContainsCaseInsensitive(m.category, st->searchQuery) &&
                !ContainsCaseInsensitive(keys, st->searchQuery)) {
                continue;
            }
        }
        st->filteredIdx.push_back(i);
    }
    // 0.1.1: sort the visible rows (stable: ties keep the scan order, which is name A-Z)
    {
        auto nameLess = [st](int a, int b) {
            return CompareStringW(LOCALE_USER_DEFAULT, NORM_IGNORECASE, st->allMods[a].displayName.c_str(), -1,
                                  st->allMods[b].displayName.c_str(), -1) == CSTR_LESS_THAN;
        };
        auto score = [st](int i) {   // best match: exact > prefix > word in name > category/keys
            const ModInfo& m = st->allMods[i];
            const std::wstring& q = st->searchQuery;
            if (q.empty()) return 0;
            if (IEquals(m.displayName, q)) return 4;
            if (IStartsWith(m.displayName, q)) return 3;
            if (ContainsCaseInsensitive(m.displayName, q)) return 2;
            return 1;
        };
        auto& v = st->filteredIdx;
        if (sortMode == 1) std::stable_sort(v.begin(), v.end(), [st](int a, int b) { return st->allMods[a].mtime > st->allMods[b].mtime; });
        else if (sortMode == 2) std::stable_sort(v.begin(), v.end(), [&](int a, int b) { int sa = score(a), sb = score(b); return sa != sb ? sa > sb : nameLess(a, b); });
        else if (sortMode == 3) std::stable_sort(v.begin(), v.end(), [&](int a, int b) { const auto& ma = st->allMods[a]; const auto& mb = st->allMods[b]; return ma.enabled != mb.enabled ? ma.enabled : nameLess(a, b); });
        else std::stable_sort(v.begin(), v.end(), nameLess);
    }

    int prevSelected = st->selectedAllIdx;
    int newSelRow = -1;

    st->populating = true;
    SendMessageW(st->lvMods, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(st->lvMods);

    for (int row = 0; row < (int)st->filteredIdx.size(); ++row) {
        int allIdx = st->filteredIdx[row];
        const ModInfo& m = st->allMods[allIdx];

        std::wstring nameCol = m.displayName;
        std::wstring catCol = m.category;
        std::wstring keysCol = JoinKeys(m.keys);
        std::wstring iniCol = std::to_wstring(m.iniCount);
        std::wstring sizeCol = FormatSize(m.size);
        std::wstring statusCol = ModStatusText(m);
        std::wstring updateCol = ModUpdateText(st, allIdx);

        LVITEMW item{};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = row;
        item.iSubItem = 0;
        item.pszText = const_cast<wchar_t*>(nameCol.c_str());
        item.lParam = (LPARAM)allIdx;

        int inserted = ListView_InsertItem(st->lvMods, &item);
        if (inserted >= 0) {
            ListView_SetItemText(st->lvMods, inserted, 1, const_cast<wchar_t*>(catCol.c_str()));
            ListView_SetItemText(st->lvMods, inserted, 2, const_cast<wchar_t*>(keysCol.c_str()));
            ListView_SetItemText(st->lvMods, inserted, 3, const_cast<wchar_t*>(iniCol.c_str()));
            ListView_SetItemText(st->lvMods, inserted, 4, const_cast<wchar_t*>(sizeCol.c_str()));
            ListView_SetItemText(st->lvMods, inserted, 5, const_cast<wchar_t*>(statusCol.c_str()));
            ListView_SetItemText(st->lvMods, inserted, 6, const_cast<wchar_t*>(updateCol.c_str()));
            ListView_SetItemText(st->lvMods, inserted, 7, const_cast<wchar_t*>(m.character.c_str()));
            ListView_SetCheckState(st->lvMods, inserted, m.enabled ? TRUE : FALSE);
            if (allIdx == prevSelected) {
                newSelRow = inserted;
            }
        }
    }

    if (newSelRow >= 0) {
        ListView_SetItemState(st->lvMods, newSelRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        st->selectedAllIdx = prevSelected;
    } else {
        st->selectedAllIdx = -1;
    }

    SendMessageW(st->lvMods, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->lvMods, nullptr, TRUE);
    st->populating = false;

    UpdatePreviewForSelection(st);
    UpdateModSelectionButtons(st);
}

void PopulatePakListView(GamePageState* st) {
    st->populatingPak = true;
    SendMessageW(st->lvPakMods, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(st->lvPakMods);

    for (int i = 0; i < (int)st->pakMods.size(); ++i) {
        const PakMod& m = st->pakMods[i];
        std::wstring sizeCol = FormatSize(m.size);
        std::wstring statusCol = m.enabled ? T("game.status_on") : T("game.status_off");

        LVITEMW item{};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = i;
        item.iSubItem = 0;
        item.pszText = const_cast<wchar_t*>(m.name.c_str());
        item.lParam = (LPARAM)i;

        int inserted = ListView_InsertItem(st->lvPakMods, &item);
        if (inserted >= 0) {
            ListView_SetItemText(st->lvPakMods, inserted, 1, const_cast<wchar_t*>(sizeCol.c_str()));
            ListView_SetItemText(st->lvPakMods, inserted, 2, const_cast<wchar_t*>(statusCol.c_str()));
            ListView_SetCheckState(st->lvPakMods, inserted, m.enabled ? TRUE : FALSE);
        }
    }

    SendMessageW(st->lvPakMods, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->lvPakMods, nullptr, TRUE);
    st->populatingPak = false;
}

std::wstring AssetStatusText(const AssetMod& m) {
    if (m.outdated) {
        return TT("asset.status_outdated", L"Cần áp dụng lại", L"Re-apply needed");
    }
    return m.enabled
        ? TT("asset.status_on", L"Đang bật", L"Enabled")
        : TT("asset.status_off", L"Đã tắt", L"Disabled");
}

std::wstring FormatAssetSummary(const std::vector<AssetMod>& mods) {
    int enabledCount = 0;
    int outdatedCount = 0;
    for (const auto& m : mods) {
        if (m.enabled) ++enabledCount;
        if (m.outdated) ++outdatedCount;
    }
    std::wstring summary = FormatSummary(enabledCount, mods.size());
    if (outdatedCount > 0) {
        summary += L"  (" + std::to_wstring(outdatedCount) + L" " +
                   TT("asset.status_outdated", L"Cần áp dụng lại", L"Re-apply needed") + L")";
    }
    return summary;
}

void PopulateAssetListView(GamePageState* st) {
    int prevSelected = st->selectedAssetIdx;
    int newSelRow = -1;

    st->populatingAsset = true;
    SendMessageW(st->lvAssetMods, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(st->lvAssetMods);

    for (int i = 0; i < (int)st->assetMods.size(); ++i) {
        const AssetMod& m = st->assetMods[i];
        std::wstring sizeCol = FormatSize(m.size);
        std::wstring filesCol = std::to_wstring(m.files.size());
        std::wstring statusCol = AssetStatusText(m);

        LVITEMW item{};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = i;
        item.iSubItem = 0;
        item.pszText = const_cast<wchar_t*>(m.name.c_str());
        item.lParam = (LPARAM)i;

        int inserted = ListView_InsertItem(st->lvAssetMods, &item);
        if (inserted >= 0) {
            ListView_SetItemText(st->lvAssetMods, inserted, 1, const_cast<wchar_t*>(sizeCol.c_str()));
            ListView_SetItemText(st->lvAssetMods, inserted, 2, const_cast<wchar_t*>(filesCol.c_str()));
            ListView_SetItemText(st->lvAssetMods, inserted, 3, const_cast<wchar_t*>(statusCol.c_str()));
            ListView_SetCheckState(st->lvAssetMods, inserted, m.enabled ? TRUE : FALSE);
            if (i == prevSelected) {
                newSelRow = inserted;
            }
        }
    }

    if (newSelRow >= 0) {
        ListView_SetItemState(st->lvAssetMods, newSelRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        st->selectedAssetIdx = prevSelected;
    } else {
        st->selectedAssetIdx = -1;
    }

    SendMessageW(st->lvAssetMods, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->lvAssetMods, nullptr, TRUE);
    st->populatingAsset = false;

    UpdatePreviewForSelection(st);
    UpdateModSelectionButtons(st);
}

void StartScanMods(GamePageState* st, bool localOnly = false) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    int idx = st->gameIndex;
    GameDef g = games[idx];
    uint64_t gen = ++st->scanGen;

    if (st->activeTab == 0) SetStatus(st, T("game.scanning"));
    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, gen, g, localOnly]() {
        std::vector<ModInfo> mods = ScanMods(g);
        if (!*alive) return;
        std::vector<ModGbMeta> metas(mods.size());
        for (size_t i = 0; i < mods.size(); ++i) {
            ReadModGbSource(mods[i], metas[i]);
        }
        std::vector<ModConflict> conflicts;
        if (!localOnly) conflicts = FindModConflicts(g);
        if (!*alive) return;
        auto* res = new ScanResult();
        res->characters = HashDbNames(g, L"char");
        res->localOnly = localOnly;
        res->gameIndex = idx;
        res->gen = gen;
        res->mods = std::move(mods);
        res->metas = std::move(metas);
        res->conflicts = std::move(conflicts);
        if (!PostMessageW(hwnd, WM_GAME_SCAN_DONE, (WPARAM)gen, (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void StartCheckConflicts(GamePageState* st) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    int idx = st->gameIndex;
    GameDef g = games[idx];
    uint64_t gen = st->scanGen;
    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, gen, g]() {
        std::vector<ModConflict> conflicts = FindModConflicts(g);
        if (!*alive) return;
        auto* res = new ConflictsResult();
        res->gameIndex = idx;
        res->gen = gen;
        res->conflicts = std::move(conflicts);
        if (!PostMessageW(hwnd, WM_GAME_CONFLICTS_DONE, (WPARAM)gen, (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void StartScanPakMods(GamePageState* st) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    const GameDef& cur = games[st->gameIndex];
    if (!HasPakSupport(cur)) {
        st->pakMods.clear();
        st->pakDir.clear();
        PopulatePakListView(st);
        return;
    }

    int idx = st->gameIndex;
    GameDef g = cur;
    uint64_t gen = ++st->pakScanGen;

    if (st->activeTab == 1) SetStatus(st, T("pak.scanning"));
    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, gen, g]() {
        std::wstring dir = PakModsDir(g);
        std::vector<PakMod> mods = dir.empty() ? std::vector<PakMod>{} : ScanPakMods(g);
        if (!*alive) return;
        auto* res = new PakScanResult();
        res->gameIndex = idx;
        res->gen = gen;
        res->dir = std::move(dir);
        res->mods = std::move(mods);
        if (!PostMessageW(hwnd, WM_GAME_PAK_SCAN_DONE, (WPARAM)gen, (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void StartScanAssetMods(GamePageState* st) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    const GameDef& cur = games[st->gameIndex];
    if (cur.modType != ModType::Asset) {
        st->assetMods.clear();
        st->assetConflicts.clear();
        st->skinSlots.clear();
        st->selectedAssetIdx = -1;
        PopulateAssetListView(st);
        PopulateSkinMenuPanel(st);
        return;
    }

    int idx = st->gameIndex;
    GameDef g = cur;
    uint64_t gen = ++st->assetScanGen;

    SetStatus(st, T("game.scanning"));
    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, gen, g]() {
        std::vector<AssetMod> mods = ScanAssetMods(g);
        if (!*alive) return;
        std::vector<ModConflict> conflicts = FindAssetConflicts(g);
        if (!*alive) return;
        std::vector<SkinSlot> slots = AssetSkinSlots(g);
        if (!*alive) return;
        auto* res = new AssetScanResult();
        res->gameIndex = idx;
        res->gen = gen;
        res->mods = std::move(mods);
        res->conflicts = std::move(conflicts);
        res->skinSlots = std::move(slots);
        if (!PostMessageW(hwnd, WM_GAME_ASSET_SCAN_DONE, (WPARAM)gen, (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void SetupListViewColumns(HWND lv) {
    const std::wstring titles[8] = {
        T("game.col_name"),
        T("game.col_category"),
        T("game.col_keys"),
        T("game.col_ini"),
        T("game.col_size"),
        T("game.col_status"),
        TT("game.col_update", L"Cập nhật", L"Update"),
        TT("gi.character", L"Nhân vật", L"Character")
    };
    int widths[8] = { S(170), S(100), S(105), S(46), S(74), S(176), S(96), S(128) };

    HWND hdr = ListView_GetHeader(lv);
    int existing = hdr ? Header_GetItemCount(hdr) : 0;

    for (int i = 0; i < 8; ++i) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        col.cx = widths[i];
        col.iSubItem = i;
        col.pszText = const_cast<wchar_t*>(titles[i].c_str());
        if (i < existing) {
            col.mask = LVCF_TEXT;
            ListView_SetColumn(lv, i, &col);
        } else {
            ListView_InsertColumn(lv, i, &col);
        }
    }
    // 0.0.7 QA fix (Claude): show "Nhân vật" right after the mod name (it was the 8th column, hidden off-screen).
    // Display order only; sub-item indexes stay 0..7 everywhere else.
    int order[8] = { 0, 7, 1, 2, 3, 4, 5, 6 };
    ListView_SetColumnOrderArray(lv, 8, order);
}

void SetupPakListViewColumns(HWND lv) {
    const char* keys[3] = {
        "pak.col_name",
        "pak.col_size",
        "pak.col_status"
    };
    int widths[3] = { S(360), S(110), S(120) };

    HWND hdr = ListView_GetHeader(lv);
    int existing = hdr ? Header_GetItemCount(hdr) : 0;

    for (int i = 0; i < 3; ++i) {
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

void SetupAssetListViewColumns(HWND lv) {
    const std::wstring titles[4] = {
        TT("asset.col_name",   L"Tên mod",    L"Mod Name"),
        TT("asset.col_size",   L"Dung lượng", L"Size"),
        TT("asset.col_files",  L"Số tệp",     L"Files"),
        TT("asset.col_status", L"Trạng thái", L"Status")
    };
    int widths[4] = { S(240), S(86), S(68), S(130) };

    HWND hdr = ListView_GetHeader(lv);
    int existing = hdr ? Header_GetItemCount(hdr) : 0;

    for (int i = 0; i < 4; ++i) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        col.cx = widths[i];
        col.iSubItem = i;
        col.pszText = const_cast<wchar_t*>(titles[i].c_str());
        if (i < existing) {
            col.mask = LVCF_TEXT;
            ListView_SetColumn(lv, i, &col);
        } else {
            ListView_InsertColumn(lv, i, &col);
        }
    }
}

int MeasureButtonWidth(HDC hdc, HFONT font, const std::wstring& text, int minW, int padX) {
    HFONT old = (HFONT)SelectObject(hdc, font);
    SIZE sz{};
    GetTextExtentPoint32W(hdc, text.c_str(), (int)text.size(), &sz);
    SelectObject(hdc, old);
    return std::max(minW, (int)sz.cx + padX);
}

void LayoutPage(GamePageState* st) {
    RECT rc{};
    GetClientRect(st->hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    const auto& games = Games();
    const GameDef* gp = (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) ? &games[st->gameIndex] : nullptr;
    bool isAsset = IsAssetGame(gp);
    bool hasPak = (!isAsset && gp && HasPakSupport(*gp));

    int pad = S(16);
    int gap = S(8);
    int y = pad;

    // 1. Header
    int titleH = S(30);
    st->headerRect = { pad, y, w - pad, y + titleH };
    y += titleH + S(2);

    int subH = S(18);
    MoveWindow(st->lblSubtitle, pad, y, std::max(S(100), w - 2 * pad), subH, TRUE);
    y += subH + S(10);

    HDC hdc = GetDC(st->hwnd);
    HFONT btnFont = Th().fontBold ? Th().fontBold : Th().font;
    HFONT uiFont = Th().font;

    const int btnH = RowPreferredHeight(RowKind::Button);
    const bool migoto = gp && !isAsset;
    const bool view3d = migoto && st->activeTab == 0;
    const bool viewPak = hasPak && st->activeTab == 1;
    const bool viewAsset = isAsset && st->assetTab == 0;
    const bool gi = gp && IEquals(gp->id, L"gi");
    const bool gta = gp && IEquals(gp->id, L"gta5");
    const bool gameTools = gi || (gp && gp->toolLinks && *gp->toolLinks);   // 0.0.9: Menu Mods "Công cụ (game tương ứng)"
    const bool args = HasLaunchArgsRow(gp);
    const auto na = TT("menu.na", L"Không áp dụng cho game này", L"Not available for this game");
    const auto selected = TT("menu.selected", L"Đang chọn", L"Selected");
    const int width = std::max(1, w - 2 * pad);

    const wchar_t* groupNames[] = {
        TT("menu.launch", L"Khởi chạy", L"Launch"),
        TT("menu.folders", L"Thư mục & tiện ích", L"Folders & utilities"),
        TT("menu.tools", L"Công cụ", L"Tools"),
        TT("menu.types", L"Loại mod", L"Mod types"),
        TT("menu.list", L"Danh sách mod", L"Mod list"),
        TT("menu.maintenance", L"Sửa & bảo trì", L"Repair & maintenance"),
        TT("menu.presets", L"Preset", L"Presets")
    };

    struct MenuItem {
        HWND control;
        bool applies;
        HWND alternate = nullptr;
        bool input = false;
        const wchar_t* subtitle = L"";
        HWND third = nullptr;
    };
    std::wstring latest, importerSubtitle;
    if (migoto && st->impStatus.installed && ImporterUpdateAvailable(*gp, &latest)) {
        importerSubtitle = std::wstring(TT("menu.installed", L"Đã cài ", L"Installed ")) +
            st->impStatus.version + TT("menu.latest", L" · có bản ", L" · update ") + latest;
    }
    const auto hookStatus = st->scriptHookInstalled
        ? TT("menu.hook_ready", L"Đã cài", L"Installed")
        : TT("menu.hook_missing", L"Chưa cài", L"Not installed");

    if (gi) SetRowTitle(st->giTools, TT("gi.tools", L"Công cụ Genshin", L"Genshin tools"));   // 0.0.9: title follows the game
    else if (gp) SetRowTitle(st->giTools, (std::wstring(TT("game.tools_for", L"Công cụ ", L"Tools: ")) + ((Cfg().lang == 0) ? gp->nameVi : gp->nameEn)).c_str());
    else SetRowTitle(st->giTools, TT("game.tools_generic", L"Công cụ (game tương ứng)", L"Game tools"));
    SetRowTitle(st->unavailableHunting, TT("mimitools.header", L"Công cụ tạo mod (MIMITools)", L"Mod creator tools (MIMITools)"));
    SetRowTitle(st->unavailableArgs, T("game.launch_args"));
    SetRowTitle(st->unavailableSearch, T("game.search_placeholder"));
    SetRowTitle(st->unavailablePreset, T("game.preset_label"));

    // Alternate controls use the same slot when the game or mod type changes.
    const std::initializer_list<MenuItem> groups[kModsGroupCount] = {
        {
            {st->btnLaunchMods, migoto},
            {isAsset ? st->btnLaunchGame : st->btnLaunchVanilla, gp != nullptr,
                isAsset ? st->btnLaunchVanilla : st->btnLaunchGame},
            {st->btnInstallImporter, migoto, nullptr, false, importerSubtitle.c_str()},
            {st->btnIntegrity, migoto}, {st->btnReloadMods, migoto},
            {st->btnPickExe, gp != nullptr}, {st->btnAutoDetect, gp != nullptr}
        }, {
            {isAsset ? st->btnAssetOpenDir : viewPak ? st->btnOpenPak : st->btnOpenMods, gp != nullptr,
                isAsset ? st->btnOpenMods : st->btnAssetOpenDir, false, L"", viewPak ? nullptr : st->btnOpenPak},
            {st->btnOpenImporter, migoto}, {st->btnSearchMods, gp != nullptr},
            {st->btnCompanions, gp != nullptr}, {st->btnShortcut, gp && !IsWine()},
            {st->btnChangeIcon, gp != nullptr}, {st->btnResetIcon, gp != nullptr}
        }, {
            {st->btnScriptHookUrl, HasScriptHookRow(gp), nullptr, false, HasScriptHookRow(gp) ? hookStatus : L""},
            {st->reshade, gp != nullptr}, {st->giTools, gameTools}, {st->giArgs, gi},
            {st->hashRefresh, migoto},
            {migoto ? st->cmbHunting : st->unavailableHunting, migoto,
                migoto ? st->unavailableHunting : st->cmbHunting, migoto},
            {st->btnOpenFA, migoto}, {st->btnMimiDocs, migoto}
        }, {
            {st->btnTab3dInactive, migoto, nullptr, false, view3d ? selected : L""},
            {st->btnTabPakInactive, hasPak, nullptr, false, viewPak ? selected : L""},
            {st->btnTabAssetInactive, isAsset, nullptr, false, viewAsset ? selected : L""},
            {st->btnTabSkinInactive, isAsset, nullptr, false, isAsset && !viewAsset ? selected : L""},
            {args ? st->editLaunchArgs : st->unavailableArgs, args,
                args ? st->unavailableArgs : st->editLaunchArgs, args}
        }, {
            {view3d ? st->editSearch : st->unavailableSearch, view3d,
                view3d ? st->unavailableSearch : st->editSearch, view3d},
            {st->cmbSort, view3d},   // 0.1.1 sort (IMM v4.8.11): name / recently updated / best match / enabled first
            {isAsset ? st->btnAssetImport : viewPak ? st->btnPakImport : st->btnImportZip, gp != nullptr,
                isAsset ? st->btnImportZip : st->btnAssetImport, false, L"", viewPak ? nullptr : st->btnPakImport},
            {st->btnAssetReapply, isAsset}, {st->btnImportFolder, view3d}, {st->btnLocal, view3d},
            {st->btnPlaylist, view3d},
            {isAsset ? st->btnAssetRefresh : viewPak ? st->btnPakRefresh : st->btnRefresh, gp != nullptr,
                isAsset ? st->btnRefresh : st->btnAssetRefresh, false, L"", viewPak ? nullptr : st->btnPakRefresh},
            {st->btnEnableAll, view3d}, {st->btnEnableSel, view3d}, {st->btnDisableSel, view3d},
            {st->btnDeleteSel, view3d}
        }, {
            {st->btnModMenu, view3d}, {st->btnHashFix, view3d}, {st->btnModFixTools, view3d},
            {st->btnCleanup, view3d}, {st->btnCheckModUpdates, view3d}, {st->btnUpdateAllMods, view3d},
            {st->btnAssetRestore, isAsset},
            {viewPak ? st->btnPakDelete : st->btnAssetDelete, viewPak || viewAsset,
                viewPak ? st->btnAssetDelete : st->btnPakDelete, false,
                view3d ? TT("menu.del3d", L"Mod 3Dmigoto: dùng «Xoá đã chọn» trong Danh sách mod", L"3Dmigoto mods: use “Delete selected” in the mod list") : L""},   // 0.0.8 QA fix (Claude)
            {st->btnGtaAddedPeds, gta}
        }, {
            {view3d ? st->cmbPresets : st->unavailablePreset, view3d,
                view3d ? st->unavailablePreset : st->cmbPresets, view3d},
            {st->btnPresetSave, view3d}, {st->btnPresetApply, view3d}, {st->btnPresetDelete, view3d}
        }
    };
    ShowWindow(st->btnPakOpenDir, SW_HIDE);
    ShowWindow(st->btnTab3dActive, SW_HIDE);
    ShowWindow(st->btnTabPakActive, SW_HIDE);
    ShowWindow(st->btnTabAssetActive, SW_HIDE);
    ShowWindow(st->btnTabSkinActive, SW_HIDE);
    ShowWindow(st->lblScriptHook, SW_HIDE);
    ShowWindow(st->lblLaunchArgs, SW_HIDE);
    ShowWindow(st->lblPreset, SW_HIDE);
    ShowWindow(st->lblMimiHeader, SW_HIDE);
    ShowWindow(st->lblMimiNote, SW_HIDE);
    if (viewPak) {
        ShowWindow(st->btnOpenMods, SW_HIDE);
        ShowWindow(st->btnImportZip, SW_HIDE);
        ShowWindow(st->btnRefresh, SW_HIDE);
    }

    const int columns = width >= S(820) ? 4 : 3;
    const int cellW = std::max(1, (width - gap * (columns - 1)) / columns);
    const int itemH = S(48);
    for (int i = 0; i < kModsGroupCount; ++i) {
        auto group = st->menuGroups[i];
        SetRowTitle(group, std::wstring(i == st->openMenuGroup ? L"▾ " : L"▸ ") + groupNames[i]);
        ShowWindow(group, gp ? SW_SHOW : SW_HIDE);
        MoveWindow(group, pad + (i % columns) * (cellW + gap),
                   y + (i / columns) * (btnH + S(4)), cellW, btnH, TRUE);
    }
    if (gp) y += ((kModsGroupCount + columns - 1) / columns) * (btnH + S(4));

    for (int i = 0; i < kModsGroupCount; ++i) {
        const bool expanded = gp && i == st->openMenuGroup;
        int slot = 0;
        for (const auto& item : groups[i]) {
            if (item.alternate) ShowWindow(item.alternate, SW_HIDE);
            if (item.third) ShowWindow(item.third, SW_HIDE);
            ShowWindow(item.control, expanded ? SW_SHOW : SW_HIDE);
            if (!expanded) continue;
            if (!item.input) SetRowSubtitle(item.control, item.applies || (item.subtitle && *item.subtitle) ? item.subtitle : na);   // 0.0.8 QA: custom hint for N/A items
            if (!item.applies) SetRowEnabled(item.control, false);
            const int x = pad + (slot % columns) * (cellW + gap);
            const int top = y + (slot / columns) * (itemH + S(4));
            if (item.input) {
                const bool combo = item.control == st->cmbHunting || item.control == st->cmbPresets;
                HWND label = nullptr;
                if (item.control == st->cmbHunting) label = st->lblMimiHeader;
                if (item.control == st->editLaunchArgs) label = st->lblLaunchArgs;
                if (item.control == st->cmbPresets) label = st->lblPreset;
                if (label) {
                    ShowWindow(label, SW_SHOW);
                    MoveWindow(label, x, top, cellW, S(18), TRUE);
                }
                MoveWindow(item.control, x, top + (label ? S(18) : S(10)), cellW,
                           combo ? S(210) : S(28), TRUE);
            } else {
                MoveWindow(item.control, x, top, cellW, itemH, TRUE);
            }
            ++slot;
        }
        if (expanded) y += ((slot + columns - 1) / columns) * (itemH + S(4));
    }

    const bool showReshadePreset = gp && st->openMenuGroup == 2 && st->reshadeInfo.installed;
    ShowWindow(st->reshadePreset, showReshadePreset ? SW_SHOW : SW_HIDE);
    if (showReshadePreset) {
        MoveWindow(st->reshadePreset, pad, y, width, S(210), TRUE);
        y += S(32);
    }
    const bool showCharacter = view3d && st->openMenuGroup == 4;
    ShowWindow(st->charFilter, showCharacter ? SW_SHOW : SW_HIDE);
    if (showCharacter) {
        MoveWindow(st->charFilter, pad, y, cellW, S(210), TRUE);
        y += S(32);
    }

    // 0.0.9 QA fix (Claude): the band showed the GTA Online text for every singlePlayerOnly game (The Witcher 3) and never showed
    // the extension "contentNote" (League of Legends / Riot terms). GTA V keeps its text; other games use their own note.
    const wchar_t* gameNote = gp ? ((Cfg().lang == 1 && gp->contentNoteEn) ? gp->contentNoteEn : gp->contentNoteVi) : nullptr;
    const bool isGta = gp && IEquals(gp->id, L"gta5");
    const bool showWarning = gp && (gp->singlePlayerOnly || (gameNote && *gameNote));
    if (showWarning) {
        std::wstring warnText;
        if (isGta || !(gameNote && *gameNote)) {
            warnText = isGta ? TT("game.singleplayer_warn",
                L"⚠ Chỉ dùng mod ở chế độ chơi đơn (Story Mode). Không vào GTA Online khi đang cài mod để tránh bị khoá tài khoản.",
                L"⚠ Use mods in Single Player (Story Mode) only. Do not enter GTA Online while mods are installed to avoid an account ban.")
                : TT("game.singleplayer_warn_generic", L"⚠ Chỉ dùng mod khi chơi đơn (ngoại tuyến).", L"⚠ Use mods in single-player (offline) only.");
        } else {
            warnText = std::wstring(L"⚠ ") + gameNote;
        }
        SetWindowTextW(st->lblSpWarn, warnText.c_str());
    }
    ShowWindow(st->lblSpWarn, showWarning ? SW_SHOW : SW_HIDE);
    if (showWarning) {
        MoveWindow(st->lblSpWarn, pad, y, width, S(44), TRUE);
        y += S(50);
    }

    // 6. Bottom Status/Progress Bar (compute botY early so ListView uses remaining height)
    int botH = S(22);
    int botY = std::max(y + S(170), h - pad - botH);
    int progW = std::min(S(200), std::max(S(110), w / 4));
    int progH = S(14);
    MoveWindow(st->lblStatus, pad, botY + S(2), std::max(S(80), w - 2 * pad - progW - gap), S(18), TRUE);
    MoveWindow(st->progressBar, w - pad - progW, botY + (botH - progH) / 2, progW, progH, TRUE);

    if (isAsset) {
        const wchar_t* infoTxt = TT(
            "asset.info",
            L"Mod asset thay tệp của game (có sao lưu). Chỉ mod hình ảnh. Mod có thể vi phạm điều khoản game — dùng tài khoản của bạn với rủi ro tự chịu.",
            L"Asset mods replace game files (with backup). Visual mods only. Mods may violate game terms — use your account at your own risk.");
        RECT infoRc = { pad, y, w - pad, y + S(70) };
        HFONT oldF = (HFONT)SelectObject(hdc, uiFont);
        int infoH = DrawTextW(hdc, infoTxt, -1, &infoRc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(hdc, oldF);
        infoH = std::max(S(18), infoH + S(4));
        MoveWindow(st->lblAssetInfo, pad, y, std::max(S(100), w - 2 * pad), infoH, TRUE);
        y += infoH + S(8);

        ReleaseDC(st->hwnd, hdc);

        int previewW = (w >= S(680)) ? S(260) : std::max(S(180), w / 3);
        int lvW = std::max(S(160), w - 2 * pad - previewW - gap);
        int fullMidH = std::max(S(80), botY - S(8) - y);
        st->previewRect = { pad + lvW + gap, y, w - pad, y + fullMidH };

        if (!st->assetConflicts.empty()) {
            int confH = S(30);
            MoveWindow(st->btnConflicts, pad, y, lvW, confH, TRUE);
            y += confH + S(6);
        }

        int midH = std::max(S(80), botY - S(8) - y);
        if (st->assetTab == 0) {
            MoveWindow(st->lvAssetMods, pad, y, lvW, midH, TRUE);
            int fixedCols = S(86) + S(68) + S(130) + S(24);
            int col0 = std::max(S(150), lvW - fixedCols);
            ListView_SetColumnWidth(st->lvAssetMods, 0, col0);
        } else {
            MoveWindow(st->skinPanel, pad, y, lvW, midH, TRUE);
        }
    } else if (!hasPak || st->activeTab == 0) {
        ReleaseDC(st->hwnd, hdc);

        // 4 & 5. Optional conflicts banner + ListView + Right Preview Panel
        int previewW = (w >= S(680)) ? S(260) : std::max(S(180), w / 3);
        int lvW = std::max(S(160), w - 2 * pad - previewW - gap);
        int fullMidH = std::max(S(80), botY - S(8) - y);
        st->previewRect = { pad + lvW + gap, y, w - pad, y + fullMidH };

        if (!st->conflicts.empty()) {
            int confH = S(30);
            MoveWindow(st->btnConflicts, pad, y, lvW, confH, TRUE);
            y += confH + S(6);
        }

        int midH = std::max(S(80), botY - S(8) - y);
        MoveWindow(st->lvMods, pad, y, lvW, midH, TRUE);

        int fixedCols = S(100) + S(105) + S(46) + S(74) + S(86) + S(96) + S(24);
        int col0 = std::max(S(140), lvW - fixedCols);
        ListView_SetColumnWidth(st->lvMods, 0, col0);
    } else {
        // Tab 1: .pak Mods
        RECT warnRc = { pad, y, w - pad, y + S(60) };
        HFONT warnFont = Th().fontHeader ? Th().fontHeader : Th().fontBold;
        HFONT oldF = (HFONT)SelectObject(hdc, warnFont);
        int warnH = DrawTextW(hdc, T("pak.warning"), -1, &warnRc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(hdc, oldF);
        warnH = std::max(S(18), warnH + S(4));
        MoveWindow(st->lblPakWarning, pad, y, std::max(S(100), w - 2 * pad), warnH, TRUE);
        y += warnH + S(8);

        ReleaseDC(st->hwnd, hdc);

        int lvW = std::max(S(160), w - 2 * pad);
        int midH = std::max(S(80), botY - S(8) - y);
        MoveWindow(st->lvPakMods, pad, y, lvW, midH, TRUE);
        st->previewRect = { 0, 0, 0, 0 };

        int col0 = std::max(S(200), lvW - S(110) - S(120) - S(28));
        ListView_SetColumnWidth(st->lvPakMods, 0, col0);
    }
}

void RunImportPathsAsync(GamePageState* st, std::vector<std::wstring> paths) {
    if (paths.empty()) return;
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }

    int idx = st->gameIndex;
    GameDef g = games[idx];
    bool isAsset = (g.modType == ModType::Asset);
    bool hasPak = HasPakSupport(g);
    int curTab = st->activeTab;
    SetBusy(st, true, (!isAsset && curTab == 1) ? T("pak.importing") : T("game.importing"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, isAsset, hasPak, curTab, paths = std::move(paths)]() {
        int okCount = 0;
        bool anyMods = false;
        bool anyPak = false;
        bool anyAsset = false;
        std::wstring firstErr;
        int total = (int)paths.size();

        for (int i = 0; i < total; ++i) {
            if (!*alive) return;
            const std::wstring& p = paths[i];
            int pct = (i * 100) / std::max(1, total);
            PostProgressMsg(alive, hwnd, pct, FileNameOf(p));

            std::wstring err;
            bool ok = false;
            bool isDir = IsDir(p);
            bool isPakExt = EndsWithInsensitive(p, L".pak");

            if (isAsset) {
                ok = ImportAssetMod(g, p, err);
                if (ok) anyAsset = true;
            } else if (!isDir && (isPakExt || (hasPak && curTab == 1))) {
                ok = ImportPakMod(g, p, err);
                if (ok) anyPak = true;
            } else if (isDir) {
                ok = ImportModFolder(g, p, err);
                if (ok) anyMods = true;
            } else {
                ok = ImportModArchive(g, p, err);
                if (ok) anyMods = true;
            }

            if (ok) {
                ++okCount;
            } else if (firstErr.empty()) {
                firstErr = err;
            }
        }

        if (!*alive) return;
        auto* res = new OpResult();
        res->kind = OpKind::Import;
        res->gameIndex = idx;
        res->ok = (okCount > 0 && firstErr.empty()) || (okCount == total);
        res->rescan = anyMods;
        res->rescanPak = anyPak;
        res->rescanAsset = anyAsset;
        if (res->ok) {
            if (isAsset) {
                res->message = TT("asset.import_ok", L"Nhập mod asset hoàn tất.", L"Asset mod imported.");
            } else {
                res->message = (anyPak && !anyMods) ? T("pak.import_ok") : T("game.import_done");
            }
        } else {
            res->message = firstErr.empty() ? T("err.unknown") : firstErr;
        }
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(res->ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnReloadMods(GamePageState* st);

using GameAction = std::function<bool(const GameDef&, std::wstring&)>;

void RunGameAction(GamePageState* st, GameAction action, bool rescan = true, bool refreshReShade = false) {
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)Games().size()) return;
    const auto game = Games()[st->gameIndex];
    const auto alive = st->alive;
    const HWND hwnd = st->hwnd;
    const int idx = st->gameIndex;
    SetBusy(st, true, T("app.working"));
    std::thread([game, alive, hwnd, idx, action = std::move(action), rescan, refreshReShade]() {
        auto result = std::make_unique<OpResult>();
        result->kind = OpKind::GameAction;
        result->gameIndex = idx;
        result->ok = action(game, result->message);
        result->rescan = rescan;
        result->refreshReShade = refreshReShade;
        if (result->message.empty()) result->message = result->ok ? T("app.ready") :
            TT("game.action_failed", L"Thao tác thất bại.", L"Operation failed.");
        if (*alive && PostMessageW(hwnd, WM_GAME_OP_DONE, result->ok, reinterpret_cast<LPARAM>(result.get()))) {
            result.release();
        }
    }).detach();
}

UINT PickGameAction(HWND owner, HWND anchor, const std::vector<std::wstring>& choices) {
    HMENU menu = CreatePopupMenu();
    if (!menu) return 0;
    for (size_t i = 0; i < choices.size(); ++i)
        AppendMenuW(menu, MF_STRING, i + 1, choices[i].c_str());
    POINT pt{};
    if (anchor) {
        RECT bounds{};
        GetWindowRect(anchor, &bounds);
        pt = {bounds.left, bounds.bottom};
    } else {
        GetCursorPos(&pt);
    }
    UINT choice = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
                                 pt.x, pt.y, 0, owner, nullptr);
    DestroyMenu(menu);
    return choice;
}

void InspectReShade(GamePageState* st, bool openMenu);

void UpdateReShadeControls(GamePageState* st, bool openMenu) {
    const auto& info = st->reshadeInfo;
    const auto state = !info.installed ? TT("reshade.missing", L"Chưa cài", L"Not installed") :
        (info.enabled ? TT("reshade.on", L"Đang bật", L"Enabled") : TT("reshade.off", L"Đang tắt", L"Disabled"));
    SetRowTitle(st->reshade, std::wstring(L"ReShade · ") + state);
    SendMessageW(st->reshadePreset, CB_RESETCONTENT, 0, 0);
    SendMessageW(st->reshadePreset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(TT("reshade.select", L"Chọn preset…", L"Choose preset…")));
    size_t selected = 0;
    for (size_t i = 0; i < info.presets.size(); ++i) {
        SendMessageW(st->reshadePreset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(info.presets[i].c_str()));
        if (IEquals(info.presets[i], info.activePreset)) selected = i + 1;
    }
    SendMessageW(st->reshadePreset, CB_SETCURSEL, selected, 0);
    LayoutPage(st);
    // 0.0.7 QA fix (Claude): the preset row shifts the list/preview panel down;
    // repaint the whole page so no stale preview box is left behind.
    InvalidateRect(st->hwnd, nullptr, TRUE);
    if (!openMenu) return;

    std::vector<std::wstring> actions = {TT("reshade.download", L"Tải ReShade", L"Download ReShade")};
    if (info.installed) {
        actions.push_back(info.enabled ? TT("reshade.disable", L"Tắt ReShade", L"Disable ReShade") :
            TT("reshade.enable", L"Bật ReShade", L"Enable ReShade"));
        actions.push_back(TT("reshade.import", L"Nhập preset…", L"Import preset…"));
    }
    switch (PickGameAction(st->hwnd, st->reshade, actions)) {
    case 1:
        OpenUrl(YOMI_RESHADE_URL);
        break;
    case 2:
        RunGameAction(st, [enable = !info.enabled](const GameDef& g, std::wstring& err) {
            return SetReShadeEnabled(g, enable, err);
        }, false, true);
        break;
    case 3: {
        std::wstring path;
        if (PickFile(st->hwnd, L"INI (*.ini)\0*.ini\0", path)) {
            RunGameAction(st, [path](const GameDef& g, std::wstring& err) { return ImportReShadePreset(g, path, err); }, false, true);
        }
        break;
    }
    }
}

void InspectReShade(GamePageState* st, bool openMenu) {
    const auto* current = CurrentGamePtr(st);
    if (st->busy || !current) return;
    SetBusy(st, true, T("app.working"));
    std::thread([game = *current, alive = st->alive, hwnd = st->hwnd, idx = st->gameIndex, openMenu] {
        auto result = std::make_unique<OpResult>();
        result->gameIndex = idx;
        result->ok = true;
        result->reshade = std::make_unique<ReShadeInfo>(DetectReShade(game));
        result->openReShadeMenu = openMenu;
        if (*alive && PostMessageW(hwnd, WM_GAME_OP_DONE, TRUE, reinterpret_cast<LPARAM>(result.get()))) result.release();
    }).detach();
}

void ChooseGiArgs(GamePageState* st) {
    const auto* game = CurrentGamePtr(st);
    if (!game || !IEquals(game->id, L"gi")) return;
    const auto option = PickGameAction(st->hwnd, st->giArgs, {
        TT("gi.borderless", L"Cửa sổ không viền", L"Borderless window"),
        TT("gi.resolution", L"Độ phân giải", L"Resolution"),
        TT("gi.monitor", L"Màn hình", L"Monitor")});
    if (!option || option > 3) return;
    const wchar_t* presets[] = {L"-window-mode borderless", L"-screen-width 1920 -screen-height 1080", L"-monitor 1"};
    auto args = EffectiveLaunchArgs(*game);
    if (!args.empty()) args += L" ";
    args += presets[option - 1];
    if (InputBox(st->hwnd, TT("gi.args", L"Mẫu khởi chạy", L"Launch presets"),
        TT("gi.review_args", L"Kiểm tra tham số trước khi lưu", L"Review launch arguments before saving"), args)) {
        SetWindowTextW(st->editLaunchArgs, args.c_str());
    }
}

void OnLegacySource(GamePageState* st, const GameDef& game, const ModInfo& mod) {
    HWND hwnd = st->hwnd;
    auto alive = st->alive;
    int index = st->gameIndex;
    SetBusy(st, true, T("app.working"));
    std::thread([hwnd, alive, index, game, mod]() {
        auto result = std::make_unique<OpResult>();
        result->kind = OpKind::GameAction;
        result->gameIndex = index;
        result->legacyModPath = mod.path;
        result->ok = FindLegacyGameBananaSource(game, mod.folderName, result->legacyCandidates, result->message);
        if (result->message.empty()) result->message = result->ok ? T("app.ready") :
            TT("game.relink_failed", L"Không tìm được nguồn GameBanana.", L"Could not search GameBanana.");
        if (*alive && PostMessageW(hwnd, WM_GAME_OP_DONE, result->ok, reinterpret_cast<LPARAM>(result.get())))
            result.release();
    }).detach();
}

void OnModContextAction(GamePageState* st, UINT command, const GameDef& game, const ModInfo& mod) {
    switch (command) {
    case ID_CTX_EXCLUDE:
        SetModExcluded(game, mod.folderName, !mod.excluded);
        SaveConfig();
        StartScanMods(st);
        return;
    case ID_CTX_PACK:
    case ID_CTX_UNPACK:
        RunGameAction(st, [command, mod](const GameDef& g, std::wstring& err) {
            return command == ID_CTX_PACK ? PackMod(g, mod.path, err) : UnpackMod(g, mod.folderName, err);
        });
        return;
    case ID_CTX_TEXTURE: {
        HWND hwnd = st->hwnd;
        const auto alive = st->alive;
        const int index = st->gameIndex;
        SetBusy(st, true, T("app.working"));
        std::thread([hwnd, alive, index, mod]() {
            auto result = std::make_unique<OpResult>();
            result->kind = OpKind::GameAction;
            result->gameIndex = index;
            result->ok = true;
            result->message = T("app.ready");
            result->textureMod = std::make_unique<ModInfo>(mod);
            result->textureChoices = ListAltTextures(mod);
            if (*alive && PostMessageW(hwnd, WM_GAME_OP_DONE, TRUE, reinterpret_cast<LPARAM>(result.get())))
                result.release();
        }).detach();
        return;
    }
    case ID_CTX_RELINK:
        OnLegacySource(st, game, mod);
        return;
    }
}

void OnPlaylist(GamePageState* st) {
    if (st->gameIndex < 0 || st->gameIndex >= (int)Games().size()) return;
    const auto game = Games()[st->gameIndex];
    HWND hwnd = st->hwnd;
    UINT command = PickGameAction(hwnd, st->btnPlaylist, {
        TT("playlist.save", L"Lưu", L"Save"), TT("playlist.load", L"Nạp", L"Load"),
        TT("playlist.export", L"Xuất", L"Export"), TT("playlist.import", L"Nhập", L"Import"),
        T("app.delete")
    });
    std::wstring name, path;
    const wchar_t filter[] = L"Yomi playlist (*.yomiplaylist.json)\0*.yomiplaylist.json\0";
    switch (command) {
    case 0: return;
    case 1:
        if (!InputBox(hwnd, L"Playlist", TT("playlist.name", L"Tên playlist", L"Playlist name"), name)) return;
        for (const auto& existing : ListPlaylists(game)) {
            if (!IEquals(existing, name)) continue;
            if (Msg(hwnd, TT("playlist.overwrite", L"Ghi đè tệp playlist?", L"Overwrite the playlist file?"),
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return;
            break;
        }
        break;
    case 4:
        if (!PickFile(hwnd, filter, path)) return;
        break;
    default: {
        auto names = ListPlaylists(game);
        if (names.empty()) {
            Msg(hwnd, TT("playlist.empty", L"Chưa có playlist.", L"No playlists."));
            return;
        }
        UINT selected = PickGameAction(hwnd, st->btnPlaylist, names);
        if (!selected) return;
        name = names[selected - 1];
        break;
    }
    }
    if (command == 3) {
        wchar_t file[4096] = {};
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFilter = filter;
        ofn.lpstrFile = file;
        ofn.nMaxFile = _countof(file);
        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (!GetSaveFileNameW(&ofn)) return;
        path = file;
        const std::wstring suffix = L".yomiplaylist.json";
        if (path.size() < suffix.size() || !IEquals(path.substr(path.size() - suffix.size()), suffix)) path += suffix;
        if (!IEquals(path, file) && PathExists(path) &&
            Msg(hwnd, TT("playlist.overwrite", L"Ghi đè tệp playlist?", L"Overwrite the playlist file?"),
                MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return;
    }
    if (command == 5 &&
        Msg(hwnd, std::wstring(TT("playlist.delete", L"Xoá playlist?", L"Delete playlist?")) + L"\n" + name,
            MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return;
    RunGameAction(st, [command, name, path](const GameDef& g, std::wstring& message) {
        switch (command) {
        case 1: return SavePlaylist(g, name, message);
        case 2: {
            std::vector<std::wstring> missing;
            bool ok = LoadPlaylist(g, name, missing, message);
            if (!missing.empty()) {
                if (!message.empty()) message += L"\n\n";
                message += TT("playlist.missing", L"Mod còn thiếu:", L"Missing mods:");
                for (const auto& entry : missing) message += L"\n" + entry;
            }
            return ok;
        }
        case 3: return ExportPlaylist(g, name, path, message);
        case 4: {
            std::wstring imported;
            if (!ImportPlaylist(g, path, imported, message)) return false;
            message = std::wstring(TT("playlist.imported", L"Đã nhập playlist: ", L"Imported playlist: ")) + imported;
            return true;
        }
        default: return DeletePlaylist(g, name, message);
        }
    }, command == 2);
}

void OnCompanions(GamePageState* st) {
    if (st->gameIndex < 0 || st->gameIndex >= (int)Games().size()) return;
    const auto g = Games()[st->gameIndex];
    HWND hwnd = st->hwnd;
    auto& state = StateOf(g);
    const auto apps = state.companions;
    std::vector<std::wstring> choices = {
        TT("companions.add", L"Thêm ứng dụng…", L"Add app…"),
        std::wstring(state.closeCompanions ? L"✓ " : L"") +
            TT("companions.close", L"Đóng khi thoát game", L"Close when the game exits")
    };
    for (const auto& app : apps) choices.push_back(app.path);
    if (!IsWine()) {
        choices.push_back(TT("companions.shortcut", L"Tạo lối tắt không UAC", L"Create shortcut without UAC"));
        choices.push_back(TT("companions.remove_shortcut", L"Xoá lối tắt không UAC", L"Remove shortcut without UAC"));
    }
    UINT choice = PickGameAction(hwnd, st->btnCompanions, choices);
    if (!choice) return;
    if (choice == 1) {
        CompanionApp app;
        if (!PickFile(hwnd, L"Executable (*.exe)\0*.exe\0", app.path) ||
            !InputBox(hwnd, TT("companions.add", L"Thêm ứng dụng", L"Add app"),
                      TT("companions.args", L"Tham số (tuỳ chọn)", L"Arguments (optional)"), app.args)) return;
        auto& companions = StateOf(g).companions;
        for (const auto& current : companions) {
            if (IEquals(app.path, current.path)) {
                Msg(hwnd, TT("companions.duplicate", L"Ứng dụng đã có trong danh sách.", L"The app is already listed."));
                return;
            }
        }
        companions.push_back(std::move(app));
    } else if (choice == 2) {
        StateOf(g).closeCompanions = !StateOf(g).closeCompanions;
    } else if (choice <= apps.size() + 2) {
        size_t index = choice - 3;
        UINT action = PickGameAction(hwnd, st->btnCompanions, {
            TT("companions.edit_args", L"Sửa tham số…", L"Edit arguments…"), T("app.delete")
        });
        auto app = apps[index];
        if (!action || (action == 1 &&
            !InputBox(hwnd, app.path, TT("companions.args", L"Tham số (tuỳ chọn)", L"Arguments (optional)"), app.args))) return;
        auto& companions = StateOf(g).companions;
        auto found = std::find_if(companions.begin(), companions.end(),
                                  [&](const CompanionApp& current) { return IEquals(app.path, current.path); });
        if (found == companions.end()) return;
        if (action == 1) found->args = app.args;
        else companions.erase(found);
    } else {
        const bool create = choice == apps.size() + 3;
        RunGameAction(st, [create](const GameDef& game, std::wstring& message) {
            return create ? CreateElevatedShortcut(game, message) : RemoveElevatedShortcut(game, message);
        }, false);
        return;
    }
    SaveConfig();
}

void OnLaunch(GamePageState* st, bool withMods) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }
    int idx = st->gameIndex;
    GameDef g = games[idx];
    bool restart = Cfg().warnGameRunning && IsGameRunning(g);
    if (restart) {
        const TASKDIALOG_BUTTON buttons[] = {
            {IDYES, TT("launch.restart", L"Đóng game rồi chạy lại", L"Close game and restart")},
            {IDNO, TT("launch.reload_only", L"Chỉ nạp lại mod (F10)", L"Only reload mods (F10)")},
            {IDCANCEL, TT("launch.cancel", L"Huỷ", L"Cancel")}
        };
        TASKDIALOGCONFIG dialog{};
        dialog.cbSize = sizeof(dialog);
        dialog.hwndParent = st->hwnd;
        dialog.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION;
        dialog.pszWindowTitle = YOMI_APP_NAME;
        dialog.pszMainInstruction = TT("launch.already_running", L"Game đang chạy", L"The game is already running");
        dialog.cButtons = 3;
        dialog.pButtons = buttons;
        dialog.nDefaultButton = IDCANCEL;
        int choice = IDCANCEL;
        if (FAILED(TaskDialogIndirect(&dialog, &choice, nullptr, nullptr))) return;
        if (choice == IDNO) { OnReloadMods(st); return; }
        if (choice != IDYES) return;
    }
    SetBusy(st, true, T("game.launching"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, withMods, restart]() {
        PostProgressMsg(alive, hwnd, 25, T("game.launching"));
        std::wstring err;
        bool closed = !restart || CloseGame(g, false, err);
        bool ok = closed && LaunchGame(g, withMods, err);
        auto fpsWarning = TakeLastFpsWarning();
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::Launch;
        if (ok) res->fpsWarning = std::move(fpsWarning);
        res->gameIndex = idx;
        res->ok = ok;
        if (closed && !ok && withMods) {
            IntegrityReport rep = CheckImporterIntegrity(g);
            if (!rep.ok) {
                res->integrityFailed = true;
                res->integrityRep = std::move(rep);
            }
        }
        res->message = ok ? T("game.launch_ok") : (err.empty() ? T("err.launch_failed") : err);
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnReloadMods(GamePageState* st) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    int idx = st->gameIndex;
    GameDef g = games[idx];
    auto alive = st->alive;
    HWND hwnd = st->hwnd;
    SetRowEnabled(st->btnReloadMods, false);

    std::thread([alive, hwnd, idx, g]() {
        bool ok = SendReloadKey(g);
        if (!*alive) return;
        PostMessageW(hwnd, WM_GAME_RELOAD_DONE, (WPARAM)(ok ? 1 : 0), (LPARAM)idx);
    }).detach();
}

void OnCheckIntegrity(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }
    int idx = st->gameIndex;
    GameDef g = games[idx];
    SetBusy(st, true, T("app.working"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g]() {
        PostProgressMsg(alive, hwnd, 40, T("game.integrity"));
        IntegrityReport rep = CheckImporterIntegrity(g);
        if (!*alive) return;
        auto* out = new IntegrityReport(std::move(rep));
        if (!PostMessageW(hwnd, WM_GAME_INTEGRITY_DONE, (WPARAM)idx, (LPARAM)out)) {
            delete out;
        }
    }).detach();
}

void OnInstallImporter(GamePageState* st, bool isRepair = false) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }
    int idx = st->gameIndex;
    GameDef g = games[idx];
    SetBusy(st, true, T("game.installing_importer"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, isRepair]() {
        std::wstring err;
        bool ok = InstallOrUpdateImporter(g, [&](int pct, const std::wstring& msg) {
            PostProgressMsg(alive, hwnd, pct, msg);
        }, err);
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::InstallImporter;
        res->gameIndex = idx;
        res->ok = ok;
        res->rescan = true;
        res->refreshHeader = true;
        res->isRepair = isRepair;
        res->message = ok ? T("game.install_ok") : (err.empty() ? T("err.unknown") : err);
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnPickExe(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    bool useAnyExeFilter = games[st->gameIndex].exeAny;
    const wchar_t* filter = useAnyExeFilter
        ? L"Game (*.exe)\0*.exe\0All (*.*)\0*.*\0"
        : L"Executable (*.exe)\0*.exe\0All Files (*.*)\0*.*\0";
    std::wstring picked;
    if (PickFile(st->hwnd, filter, picked)) {
        const auto& latestGames = Games();
        if (st->gameIndex < 0 || st->gameIndex >= (int)latestGames.size()) return;
        const GameDef& g = latestGames[st->gameIndex];
        StateOf(g).exePath = picked;
        RefreshSidebar();  // show the game's own icon (Claude integration)
        SaveConfig();
        UpdateHeaderAndButtons(st);
        SetStatus(st, picked);
        if (g.modType == ModType::Asset) {
            StartScanAssetMods(st);
        } else if (HasPakSupport(g)) {
            StartScanPakMods(st);
        }
    }
}

void OnAutoDetect(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }
    int idx = st->gameIndex;
    GameDef g = games[idx];
    SetBusy(st, true, T("game.detecting"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g]() {
        PostProgressMsg(alive, hwnd, 30, T("game.detecting"));
        std::vector<std::wstring> paths = AutoDetectGameExe(g);
        if (!*alive) return;

        auto* res = new DetectResult();
        res->gameIndex = idx;
        res->paths = std::move(paths);
        if (!PostMessageW(hwnd, WM_GAME_DETECT_DONE, (WPARAM)idx, (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnCreateShortcut(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    const GameDef& g = games[st->gameIndex];
    std::wstring err;
    if (CreateGameShortcut(g, g.modType != ModType::Asset, err)) {
        SetStatus(st, T("shortcut.done"));
        Msg(st->hwnd, T("shortcut.done"), MB_OK | MB_ICONINFORMATION);
    } else {
        LOGE(L"CreateGameShortcut failed for %ls: %ls", g.id ? g.id : L"", err.c_str());
        std::wstring msg = err.empty() ? T("err.unknown") : err;
        SetStatus(st, msg);
        Msg(st->hwnd, msg, MB_OK | MB_ICONERROR);
    }
}

void OnOpenPakFolder(GamePageState* st) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    std::wstring dir = PakModsDir(games[st->gameIndex]);
    if (dir.empty()) {
        SetStatus(st, T("pak.dir_unknown"));
        Msg(st->hwnd, T("pak.dir_unknown"), MB_OK | MB_ICONWARNING);
        return;
    }
    EnsureDir(dir);
    OpenInExplorer(dir);
}

void OnToggleAll(GamePageState* st, bool enable) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }
    if (st->allMods.empty()) return;

    int idx = st->gameIndex;
    GameDef g = games[idx];
    std::vector<ModInfo> mods = st->allMods;
    SetBusy(st, true, T("app.working"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, mods = std::move(mods), enable]() mutable {
        ModBatchScope batch;   // 0.0.8 QA fix (Claude): one F10 for the whole batch
        int total = (int)mods.size();
        int failCount = 0;
        bool anyChanged = false;
        std::wstring firstErr;
        for (int i = 0; i < total; ++i) {
            if (!*alive) return;
            if (!mods[i].excluded && mods[i].enabled != enable) {
                std::wstring err;
                if (!SetModEnabled(g, mods[i], enable, err)) {
                    ++failCount;
                    if (firstErr.empty()) firstErr = err;
                } else anyChanged = true;
            }
            PostProgressMsg(alive, hwnd, ((i + 1) * 100) / std::max(1, total), T("app.working"));
        }
        if (anyChanged && Cfg().modAutoReload && IsGameRunning(g)) SendReloadKey(g);
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::ToggleAll;
        res->gameIndex = idx;
        res->ok = (failCount == 0);
        res->rescan = true;
        res->message = (failCount == 0) ? T("app.ready") : firstErr;
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(res->ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

std::vector<int> GetSelectedModIndices(GamePageState* st) {
    std::vector<int> indices;
    if (!st || !st->lvMods) return indices;
    int pos = -1;
    while ((pos = ListView_GetNextItem(st->lvMods, pos, LVNI_SELECTED)) != -1) {
        LVITEMW it{};
        it.mask = LVIF_PARAM;
        it.iItem = pos;
        if (ListView_GetItem(st->lvMods, &it)) {
            int allIdx = (int)it.lParam;
            if (allIdx >= 0 && allIdx < (int)st->allMods.size()) {
                indices.push_back(allIdx);
            }
        }
    }
    return indices;
}

void OnToggleSelectedMods(GamePageState* st, bool enable) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }
    std::vector<int> indices = GetSelectedModIndices(st);
    if (indices.empty()) return;

    std::vector<ModInfo> targets;
    targets.reserve(indices.size());
    for (int allIdx : indices) {
        targets.push_back(st->allMods[allIdx]);
    }

    int idx = st->gameIndex;
    GameDef g = games[idx];
    SetBusy(st, true, T("app.working"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, targets = std::move(targets), enable]() mutable {
        ModBatchScope batch;   // 0.0.8 QA fix (Claude): one F10 for the whole batch
        bool anyChanged = false;
        int total = (int)targets.size();
        int failCount = 0;
        std::wstring firstErr;
        for (int i = 0; i < total; ++i) {
            if (anyChanged && Cfg().modAutoReload && IsGameRunning(g)) SendReloadKey(g);
        if (!*alive) return;
            if (!targets[i].excluded && targets[i].enabled != enable) {
                std::wstring err;
                if (!SetModEnabled(g, targets[i], enable, err)) {
                    ++failCount;
                    if (firstErr.empty()) firstErr = err;
                } else anyChanged = true;
            }
            PostProgressMsg(alive, hwnd, ((i + 1) * 100) / std::max(1, total), T("app.working"));
        }
        if (anyChanged && Cfg().modAutoReload && IsGameRunning(g)) SendReloadKey(g);
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::ToggleSelected;
        res->gameIndex = idx;
        res->ok = (failCount == 0);
        res->rescan = true;
        res->message = (failCount == 0) ? T("app.ready") : firstErr;
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(res->ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnEnableOnlyThisMod(GamePageState* st, int targetAllIdx) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }
    if (targetAllIdx < 0 || targetAllIdx >= (int)st->allMods.size()) return;

    ModInfo target = st->allMods[targetAllIdx];
    if (target.excluded) return;
    std::wstring targetCatNorm = ToLowerW(StripDisabledPrefixW(target.category));
    std::vector<ModInfo> toDisable;
    for (int i = 0; i < (int)st->allMods.size(); ++i) {
        if (i == targetAllIdx) continue;
        const ModInfo& other = st->allMods[i];
        if (!other.enabled || other.excluded) continue;
        std::wstring otherCatNorm = ToLowerW(StripDisabledPrefixW(other.category));
        if (targetCatNorm.empty()) {
            if (otherCatNorm.empty()) {
                toDisable.push_back(other);
            }
        } else if (otherCatNorm == targetCatNorm) {
            toDisable.push_back(other);
        }
    }

    int idx = st->gameIndex;
    GameDef g = games[idx];
    SetBusy(st, true, T("app.working"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, target, toDisable = std::move(toDisable)]() mutable {
        ModBatchScope batch;   // 0.0.8 QA fix (Claude): the single SendReloadKey below is the only F10
        int total = (int)toDisable.size() + 1;
        int done = 0;
        int failCount = 0;
        bool anyChanged = false;
        std::wstring firstErr;

        for (auto& other : toDisable) {
            if (!*alive) return;
            std::wstring err;
            if (SetModEnabled(g, other, false, err)) {
                anyChanged = true;
            } else {
                ++failCount;
                if (firstErr.empty()) firstErr = err;
            }
            ++done;
            PostProgressMsg(alive, hwnd, (done * 100) / std::max(1, total), T("app.working"));
        }

        if (!*alive) return;
        if (!target.enabled) {
            std::wstring err;
            if (SetModEnabled(g, target, true, err)) {
                anyChanged = true;
            } else {
                ++failCount;
                if (firstErr.empty()) firstErr = err;
            }
        }
        PostProgressMsg(alive, hwnd, 100, T("app.working"));

        if (anyChanged && Cfg().modAutoReload && IsGameRunning(g)) {
            SendReloadKey(g);
        }
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::EnableOnly;
        res->gameIndex = idx;
        res->ok = (failCount == 0);
        res->rescan = true;
        res->message = (failCount == 0)
            ? FormatSafe1TT("game.enable_only_done", L"Đã chỉ bật mod '%s' trong nhóm.", L"Enabled only '%s' in its group.", target.displayName)
            : firstErr;
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(res->ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnCheckModUpdates(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }

    std::set<ULONGLONG> uniqueIds;
    for (size_t i = 0; i < st->allMods.size(); ++i) {
        ModGbMeta meta;
        if (i < st->modMetas.size() && st->modMetas[i].valid) {
            meta = st->modMetas[i];
        } else {
            ReadModGbSource(st->allMods[i], meta);
        }
        if (meta.valid && meta.modId > 0) {
            uniqueIds.insert(meta.modId);
        }
    }

    if (uniqueIds.empty()) {
        const wchar_t* msg = TT("game.mod_update_none_tracked",
                                L"Chưa có mod nào cài từ GameBanana để kiểm tra.",
                                L"No GameBanana-installed mods found to check.");
        SetStatus(st, msg, 0);
        Msg(st->hwnd, msg, MB_OK | MB_ICONINFORMATION);
        return;
    }

    int idx = st->gameIndex;
    uint64_t gen = st->scanGen;
    std::vector<ULONGLONG> ids(uniqueIds.begin(), uniqueIds.end());
    SetBusy(st, true, TT("game.mod_checking_updates", L"Đang kiểm tra cập nhật mod GameBanana…", L"Checking GameBanana mod updates…"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, gen, ids = std::move(ids)]() {
        auto* res = new ModUpdatesResult();
        res->gameIndex = idx;
        res->gen = gen;
        int total = (int)ids.size();
        // 0.1.1 (IMM v4.8.11 PR #184 idea): unique GameBanana ids checked by up to 4 workers instead of one by one
        std::atomic<int> next{0}, done{0};
        std::mutex mu;
        auto worker = [&]() {
            for (;;) {
                int i = next.fetch_add(1);
                if (i >= total || !*alive) return;
                ULONGLONG modId = ids[i];
                std::wstring url = L"https://gamebanana.com/apiv11/Mod/" + std::to_wstring(modId) + L"/ProfilePage";
                std::string body;
                std::wstring err;
                bool ok = HttpGetString(url, body, err);
                JVal root;
                bool parsed = ok && ParseJson(body, root) && root.type == JVal::Obj;
                {
                    std::lock_guard<std::mutex> lk(mu);
                    if (parsed) {
                        ULONGLONG ts = JsonU64Val(&root, "_tsDateUpdated");
                        if (ts == 0) ts = JsonU64Val(&root, "_tsDateAdded");
                        res->remoteInfo[modId] = { ts, root.wstr("_sName") };
                        ++res->checkedCount;
                    } else {
                        if (!ok) LOGW(L"GameBanana update check failed for mod %llu: %ls", modId, err.c_str());
                        ++res->errCount;
                    }
                }
                int d = ++done;
                PostProgressMsg(alive, hwnd, (d * 100) / std::max(1, total),
                                TT("game.mod_checking_updates", L"Đang kiểm tra cập nhật mod GameBanana…", L"Checking GameBanana mod updates…"));
            }
        };
        {
            std::vector<std::thread> pool;
            for (int k = 0; k < std::min(4, total); ++k) pool.emplace_back(worker);
            for (auto& t : pool) t.join();
        }
        if (!*alive) {
            delete res;
            return;
        }
        if (!PostMessageW(hwnd, WM_GAME_MOD_UPDATES_DONE, 0, (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnUpdateAllMods(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }

    struct UpdateJob {
        ULONGLONG modId = 0;
        ULONGLONG remoteUpdated = 0;
        std::wstring remoteName;
        bool wasEnabled = true;
        std::vector<ModInfo> oldMods;
    };
    std::map<ULONGLONG, size_t> jobIdxById;
    std::vector<UpdateJob> jobs;

    for (size_t i = 0; i < st->allMods.size() && i < st->modMetas.size(); ++i) {
        const ModGbMeta& meta = st->modMetas[i];
        if (!meta.valid || !meta.hasUpdate || meta.modId == 0 || st->allMods[i].excluded) continue;
        auto it = jobIdxById.find(meta.modId);
        if (it == jobIdxById.end()) {
            jobIdxById[meta.modId] = jobs.size();
            UpdateJob job;
            job.modId = meta.modId;
            job.remoteUpdated = meta.remoteUpdated;
            job.remoteName = !meta.remoteName.empty() ? meta.remoteName : st->allMods[i].displayName;
            job.wasEnabled = st->allMods[i].enabled;
            job.oldMods.push_back(st->allMods[i]);
            jobs.push_back(std::move(job));
        } else {
            UpdateJob& job = jobs[it->second];
            if (st->allMods[i].enabled) job.wasEnabled = true;
            job.oldMods.push_back(st->allMods[i]);
        }
    }

    if (jobs.empty()) return;

    std::wstring confirmMsg = FormatWithIntTT(
        "game.mod_update_confirm",
        L"Cập nhật %d mod GameBanana lên bản mới nhất? Bản cũ sẽ được đưa vào Thùng rác.",
        L"Update %d GameBanana mod(s) to the latest version? Old folders will be moved to the Recycle Bin.",
        (int)jobs.size());
    if (Msg(st->hwnd, confirmMsg, MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }

    FreePreviewImage(st);
    st->selectedAllIdx = -1;
    InvalidateRect(st->hwnd, &st->previewRect, FALSE);

    int idx = st->gameIndex;
    GameDef g = games[idx];
    SetBusy(st, true, T("app.working"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, jobs = std::move(jobs)]() mutable {
        int total = (int)jobs.size();
        int okCount = 0;
        int failCount = 0;
        std::wstring firstErr;

        for (int i = 0; i < total; ++i) {
            if (!*alive) return;
            UpdateJob& job = jobs[i];
            std::wstring statusLabel = FormatUpdatingModMsg(i + 1, total, job.remoteName);
            int basePct = (i * 100) / std::max(1, total);
            int spanPct = std::max(1, 100 / std::max(1, total));
            PostProgressMsg(alive, hwnd, basePct, statusLabel);

            ModSearchItem searchItem;
            searchItem.src = ModSource::GameBanana;
            searchItem.id = std::to_wstring(job.modId);
            searchItem.name = job.remoteName;

            std::vector<ModFileItem> files;
            std::wstring err;
            if (!GetModFiles(searchItem, files, err) || files.empty()) {
                ++failCount;
                if (firstErr.empty()) firstErr = err.empty() ? T("err.not_found") : err;
                continue;
            }

            ModFileItem chosen = files[0];
            for (const auto& f : files) {
                if (IsArchiveFile(f.name)) {
                    chosen = f;
                    break;
                }
            }

            std::set<std::wstring> beforeScanPaths;
            std::set<std::wstring> beforeTopDirs;
            SnapshotModInstallTargets(g, beforeScanPaths, beforeTopDirs);

            bool dlOk = DownloadAndInstallMod(g, chosen, [&](int pct, const std::wstring&) {
                int mapped = basePct + (pct * spanPct) / 100;
                PostProgressMsg(alive, hwnd, mapped, statusLabel);
            }, err);

            if (!dlOk) {
                ++failCount;
                if (firstErr.empty()) firstErr = err.empty() ? T("search.install_fail") : err;
                continue;
            }

            std::vector<std::wstring> newDirs = FindNewModInstallDirs(g, beforeScanPaths, beforeTopDirs);

            for (const auto& oldM : job.oldMods) {
                std::wstring delErr;
                if (!DeleteMod(g, oldM, delErr)) {
                    LOGW(L"UpdateAllMods: failed moving old mod to Recycle Bin (%ls): %ls",
                         oldM.path.c_str(), delErr.c_str());
                }
            }

            if (job.oldMods.size() == 1 && job.oldMods[0].category.empty() && newDirs.size() == 1) {
                if (EndsWithInsensitive(newDirs[0], L" (2)") && !job.oldMods[0].displayName.empty()) {
                    std::wstring desiredPath = JoinPath(ModsDir(g), job.oldMods[0].displayName);
                    if (!IEquals(newDirs[0], desiredPath) && !PathExists(desiredPath)) {
                        if (MoveFileW(newDirs[0].c_str(), desiredPath.c_str())) {
                            newDirs[0] = desiredPath;
                        }
                    }
                }
            }

            ULONGLONG newFileId = ExtractGbFileIdFromUrl(chosen.url);
            ULONGLONG finalUpdated = job.remoteUpdated;
            if (newFileId == 0 || finalUpdated == 0) {
                std::string profJson;
                std::wstring profErr;
                std::wstring profUrl = L"https://gamebanana.com/apiv11/Mod/" + std::to_wstring(job.modId) + L"/ProfilePage";
                if (HttpGetString(profUrl, profJson, profErr)) {
                    JVal root;
                    if (ParseJson(profJson, root) && root.type == JVal::Obj) {
                        if (finalUpdated == 0) {
                            finalUpdated = JsonU64Val(&root, "_tsDateUpdated");
                            if (finalUpdated == 0) finalUpdated = JsonU64Val(&root, "_tsDateAdded");
                        }
                        if (newFileId == 0) {
                            newFileId = FindGbFileIdInProfile(&root, chosen.url, chosen.name);
                        }
                    }
                }
            }

            for (std::wstring& dir : newDirs) {
                if (dir.empty() || !IsDir(dir)) continue;
                ModInfo nm;
                nm.path = dir;
                nm.folderName = FileNameOf(dir);
                nm.enabled = !IStartsWith(nm.folderName, L"DISABLED");
                nm.displayName = StripDisabledPrefixW(nm.folderName);
                if (nm.enabled != job.wasEnabled) {
                    std::wstring togErr;
                    if (SetModEnabled(g, nm, job.wasEnabled, togErr)) {
                        dir = nm.path;
                    }
                }
                WriteModGbSource(dir, job.modId, newFileId, finalUpdated);
            }
            ++okCount;
        }

        if (okCount > 0 && Cfg().modAutoReload && IsGameRunning(g)) {
            SendReloadKey(g);
        }
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::UpdateAllMods;
        res->gameIndex = idx;
        res->ok = (failCount == 0 && okCount > 0);
        res->rescan = true;
        res->message = FormatInt2TT("game.mod_update_done_fmt",
                                    L"Đã cập nhật %d/%d mod GameBanana.",
                                    L"Updated %d/%d GameBanana mod(s).",
                                    okCount, total);
        if (failCount > 0 && !firstErr.empty()) {
            res->message += L" (" + firstErr + L")";
        }
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(res->ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnDeleteSelectedMods(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;

    std::vector<ModInfo> targets;
    int pos = -1;
    while ((pos = ListView_GetNextItem(st->lvMods, pos, LVNI_SELECTED)) != -1) {
        LVITEMW it{};
        it.mask = LVIF_PARAM;
        it.iItem = pos;
        if (ListView_GetItem(st->lvMods, &it)) {
            int allIdx = (int)it.lParam;
            if (allIdx >= 0 && allIdx < (int)st->allMods.size()) {
                targets.push_back(st->allMods[allIdx]);
            }
        }
    }
    if (targets.empty()) return;

    if (Cfg().confirmDelete) {
        std::wstring label = (targets.size() == 1)
            ? targets[0].displayName
            : std::to_wstring(targets.size()) + L" mods";
        std::wstring prompt = FormatSafe1("game.delete_confirm", label);
        if (Msg(st->hwnd, prompt, MB_YESNO | MB_ICONQUESTION) != IDYES) {
            return;
        }
    }

    // Release preview image before deleting so no file handle is ever open.
    FreePreviewImage(st);
    st->selectedAllIdx = -1;
    InvalidateRect(st->hwnd, &st->previewRect, FALSE);

    int idx = st->gameIndex;
    GameDef g = games[idx];
    SetBusy(st, true, T("app.working"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, targets = std::move(targets)]() {
        std::wstring firstErr;
        int okCount = 0;
        int total = (int)targets.size();
        for (int i = 0; i < total; ++i) {
            if (!*alive) return;
            std::wstring err;
            if ((total > 1 && targets[i].excluded) || DeleteMod(g, targets[i], err)) {
                ++okCount;
            } else if (firstErr.empty()) {
                firstErr = err;
            }
            PostProgressMsg(alive, hwnd, ((i + 1) * 100) / std::max(1, total), T("app.working"));
        }
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::DeleteMods;
        res->gameIndex = idx;
        res->ok = (okCount == total);
        res->rescan = true;
        res->message = res->ok ? T("app.ready") : (firstErr.empty() ? T("err.mod_delete") : firstErr);
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(res->ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnDeleteSelectedPakMods(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;

    std::vector<PakMod> targets;
    int pos = -1;
    while ((pos = ListView_GetNextItem(st->lvPakMods, pos, LVNI_SELECTED)) != -1) {
        LVITEMW it{};
        it.mask = LVIF_PARAM;
        it.iItem = pos;
        if (ListView_GetItem(st->lvPakMods, &it)) {
            int pIdx = (int)it.lParam;
            if (pIdx >= 0 && pIdx < (int)st->pakMods.size()) {
                targets.push_back(st->pakMods[pIdx]);
            }
        }
    }
    if (targets.empty()) return;

    if (Cfg().confirmDelete) {
        std::wstring label = (targets.size() == 1)
            ? targets[0].name
            : std::to_wstring(targets.size()) + L" .pak mods";
        std::wstring prompt = FormatSafe1("pak.delete_confirm", label);
        if (Msg(st->hwnd, prompt, MB_YESNO | MB_ICONQUESTION) != IDYES) {
            return;
        }
    }

    int idx = st->gameIndex;
    GameDef g = games[idx];
    SetBusy(st, true, T("app.working"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, targets = std::move(targets)]() {
        std::wstring firstErr;
        int okCount = 0;
        int total = (int)targets.size();
        for (int i = 0; i < total; ++i) {
            if (!*alive) return;
            std::wstring err;
            if (DeletePakMod(g, targets[i], err)) {
                ++okCount;
            } else if (firstErr.empty()) {
                firstErr = err;
            }
            PostProgressMsg(alive, hwnd, ((i + 1) * 100) / std::max(1, total), T("app.working"));
        }
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::DeletePakMods;
        res->gameIndex = idx;
        res->ok = (okCount == total);
        res->rescanPak = true;
        res->message = res->ok ? T("app.ready") : (firstErr.empty() ? T("err.mod_delete") : firstErr);
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(res->ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void SyncAssetCheckState(GamePageState* st, int assetIdx, bool checked) {
    if (!st || !st->lvAssetMods) return;
    int count = ListView_GetItemCount(st->lvAssetMods);
    for (int row = 0; row < count; ++row) {
        LVITEMW it{};
        it.mask = LVIF_PARAM;
        it.iItem = row;
        if (ListView_GetItem(st->lvAssetMods, &it) && (int)it.lParam == assetIdx) {
            st->populatingAsset = true;
            ListView_SetCheckState(st->lvAssetMods, row, checked ? TRUE : FALSE);
            st->populatingAsset = false;
            break;
        }
    }
}

bool ConfirmIfAssetGameRunning(HWND hwnd, const GameDef& g) {
    if (!IsGameRunning(g)) return true;
    const wchar_t* warn = TT(
        "asset.game_running_warn",
        L"Game đang chạy. Thay đổi tệp mod lúc này có thể thất bại hoặc gây lỗi. Tiếp tục?",
        L"The game is running. Modifying mod files now may fail or cause issues. Continue?");
    return Msg(hwnd, warn, MB_YESNO | MB_ICONWARNING) == IDYES;
}

void StartToggleAssetMod(GamePageState* st, int assetIdx, bool wantEnable) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    if (assetIdx < 0 || assetIdx >= (int)st->assetMods.size()) return;

    int idx = st->gameIndex;
    GameDef g = games[idx];
    if (st->busy) {
        SyncAssetCheckState(st, assetIdx, st->assetMods[assetIdx].enabled);
        SetStatus(st, T("err.busy"));
        return;
    }

    if (!ConfirmIfAssetGameRunning(st->hwnd, g)) {
        if (st->gameIndex == idx && assetIdx < (int)st->assetMods.size()) {
            SyncAssetCheckState(st, assetIdx, st->assetMods[assetIdx].enabled);
        }
        return;
    }

    const auto& latestGames = Games();
    if (st->busy || st->gameIndex != idx || idx >= (int)latestGames.size() || assetIdx >= (int)st->assetMods.size()) {
        return;
    }

    uint64_t gen = st->assetScanGen;
    AssetMod modCopy = st->assetMods[assetIdx];
    SetBusy(st, true, TT("asset.applying", L"Đang áp dụng mod asset…", L"Applying asset mods…"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, gen, assetIdx, g, modCopy, wantEnable]() mutable {
        PostProgressMsg(alive, hwnd, 35, TT("asset.applying", L"Đang áp dụng mod asset…", L"Applying asset mods…"));
        std::wstring err;
        bool ok = SetAssetModEnabled(g, modCopy, wantEnable, err);
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::ToggleAsset;
        res->gameIndex = idx;
        res->ok = ok;
        res->rescanAsset = ok;
        res->assetIdx = assetIdx;
        res->assetGen = gen;
        res->assetMod = std::move(modCopy);
        res->message = ok ? T("app.ready") : (err.empty() ? T("err.mod_toggle") : err);
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnReapplyAssetMods(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }
    int idx = st->gameIndex;
    GameDef g = games[idx];
    if (!ConfirmIfAssetGameRunning(st->hwnd, g)) return;
    if (st->busy || st->gameIndex != idx) return;

    SetBusy(st, true, TT("asset.applying", L"Đang áp dụng mod asset…", L"Applying asset mods…"));
    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g]() {
        PostProgressMsg(alive, hwnd, 40, TT("asset.applying", L"Đang áp dụng mod asset…", L"Applying asset mods…"));
        std::wstring err;
        bool ok = ReapplyAssetMods(g, err);
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::ReapplyAsset;
        res->gameIndex = idx;
        res->ok = ok;
        res->rescanAsset = true;
        res->message = ok
            ? TT("asset.reapply_ok", L"Đã áp dụng lại tất cả mod asset.", L"All asset mods re-applied.")
            : (err.empty() ? T("err.unknown") : err);
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnRestoreAllAssetMods(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }
    const wchar_t* confirmTxt = TT(
        "asset.restore_confirm",
        L"Khôi phục toàn bộ tệp game gốc và tắt tất cả mod asset?",
        L"Restore all original game files and disable all asset mods?");
    if (Msg(st->hwnd, confirmTxt, MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }

    int idx = st->gameIndex;
    const auto& latestGames = Games();
    if (st->busy || idx >= (int)latestGames.size()) return;
    GameDef g = latestGames[idx];
    if (!ConfirmIfAssetGameRunning(st->hwnd, g)) return;
    if (st->busy || st->gameIndex != idx) return;

    SetBusy(st, true, TT("asset.applying", L"Đang áp dụng mod asset…", L"Applying asset mods…"));
    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g]() {
        PostProgressMsg(alive, hwnd, 40, TT("asset.applying", L"Đang áp dụng mod asset…", L"Applying asset mods…"));
        std::wstring err;
        bool ok = RestoreAllAssetMods(g, err);
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::RestoreAsset;
        res->gameIndex = idx;
        res->ok = ok;
        res->rescanAsset = true;
        res->message = ok
            ? TT("asset.restore_ok", L"Đã khôi phục toàn bộ tệp game gốc.", L"All original game files restored.")
            : (err.empty() ? T("err.unknown") : err);
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnDeleteSelectedAssetMods(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;

    std::vector<AssetMod> targets;
    int pos = -1;
    while ((pos = ListView_GetNextItem(st->lvAssetMods, pos, LVNI_SELECTED)) != -1) {
        LVITEMW it{};
        it.mask = LVIF_PARAM;
        it.iItem = pos;
        if (ListView_GetItem(st->lvAssetMods, &it)) {
            int aIdx = (int)it.lParam;
            if (aIdx >= 0 && aIdx < (int)st->assetMods.size()) {
                targets.push_back(st->assetMods[aIdx]);
            }
        }
    }
    if (targets.empty()) return;

    if (Cfg().confirmDelete) {
        std::wstring label = (targets.size() == 1)
            ? targets[0].name
            : std::to_wstring(targets.size()) + L" mods";
        std::wstring prompt = FormatSafe1TT(
            "asset.delete_confirm",
            L"Chuyển mod asset đã chọn vào Thùng rác?",
            L"Move selected asset mod to Recycle Bin?",
            label);
        if (Msg(st->hwnd, prompt, MB_YESNO | MB_ICONQUESTION) != IDYES) {
            return;
        }
    }

    int idx = st->gameIndex;
    const auto& latestGames = Games();
    if (st->busy || idx >= (int)latestGames.size()) return;
    GameDef g = latestGames[idx];

    bool anyEnabled = false;
    for (const auto& t : targets) {
        if (t.enabled) { anyEnabled = true; break; }
    }
    if (anyEnabled && !ConfirmIfAssetGameRunning(st->hwnd, g)) {
        return;
    }
    if (st->busy || st->gameIndex != idx) return;

    // Release preview image before deleting so no file handle is ever open.
    FreePreviewImage(st);
    st->selectedAssetIdx = -1;
    InvalidateRect(st->hwnd, &st->previewRect, FALSE);

    SetBusy(st, true, T("app.working"));
    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, targets = std::move(targets)]() {
        std::wstring firstErr;
        int okCount = 0;
        int total = (int)targets.size();
        for (int i = 0; i < total; ++i) {
            if (!*alive) return;
            std::wstring err;
            if (DeleteAssetMod(g, targets[i], err)) {
                ++okCount;
            } else if (firstErr.empty()) {
                firstErr = err;
            }
            PostProgressMsg(alive, hwnd, ((i + 1) * 100) / std::max(1, total), T("app.working"));
        }
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::DeleteAssetMods;
        res->gameIndex = idx;
        res->ok = (okCount == total);
        res->rescanAsset = true;
        res->message = res->ok ? T("app.ready") : (firstErr.empty() ? T("err.mod_delete") : firstErr);
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(res->ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnPresetSave(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    std::wstring name = GetSelectedPreset(st);
    if (!InputBox(st->hwnd, T("game.preset_prompt_title"), T("game.preset_prompt_msg"), name)) {
        return;
    }
    if (name.empty()) return;

    const GameDef& g = games[st->gameIndex];
    std::wstring err;
    if (!SavePreset(g, name, err)) {
        Msg(st->hwnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
        return;
    }
    StateOf(g).lastPreset = name;
    SaveConfig();
    ReloadPresets(st);
    UpdateHeaderAndButtons(st);
    SetStatus(st, FormatSafe1("game.preset_saved", name));
}

void OnPresetApply(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }
    std::wstring name = GetSelectedPreset(st);
    if (name.empty()) return;

    int idx = st->gameIndex;
    GameDef g = games[idx];
    StateOf(g).lastPreset = name;
    SaveConfig();
    SetBusy(st, true, T("app.working"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, name]() {
        PostProgressMsg(alive, hwnd, 35, T("app.working"));
        std::wstring err;
        bool ok = ApplyPreset(g, name, err);
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::ApplyPreset;
        res->gameIndex = idx;
        res->ok = ok;
        res->rescan = true;
        res->message = ok ? FormatSafe1("game.preset_applied", name) : (err.empty() ? T("err.unknown") : err);
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnPresetDelete(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    std::wstring name = GetSelectedPreset(st);
    if (name.empty()) return;

    if (Msg(st->hwnd, FormatSafe1("game.preset_delete_confirm", name), MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }

    const GameDef& g = games[st->gameIndex];
    std::wstring err;
    if (!DeletePreset(g, name, err)) {
        Msg(st->hwnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
        return;
    }
    if (IEquals(StateOf(g).lastPreset, name)) {
        StateOf(g).lastPreset.clear();
        SaveConfig();
    }
    ReloadPresets(st);
    UpdateHeaderAndButtons(st);
    SetStatus(st, FormatSafe1("game.preset_deleted", name));
}

void ApplyThemeAndTexts(GamePageState* st) {
    SetFont(st->lblSubtitle, Th().fontSmall);
    SetFont(st->lblSpWarn, Th().fontBold ? Th().fontBold : Th().font);
    SetFont(st->lblScriptHook, Th().fontSmall);
    SetFont(st->charFilter, Th().font);
    SetFont(st->cmbSort, Th().font);   // 0.1.1
    SetFont(st->reshadePreset, Th().font);
    SetRowTitle(st->giTools, TT("gi.tools", L"Công cụ Genshin", L"Genshin tools"));
    SetRowTitle(st->giArgs, TT("gi.args", L"Mẫu khởi chạy", L"Launch presets"));
    SetRowTitle(st->hashRefresh, TT("gi.refresh_chars", L"Cập nhật bảng nhân vật", L"Update character database"));
    SetFont(st->lblLaunchArgs, Th().fontSmall);
    SetFont(st->editLaunchArgs, Th().font);
    SetFont(st->lblMimiHeader, Th().fontBold ? Th().fontBold : Th().font);
    SetFont(st->cmbHunting, Th().font);
    SetFont(st->lblMimiNote, Th().fontSmall);
    SetFont(st->editSearch, Th().font);
    SetFont(st->lblPreset, Th().fontSmall);
    SetFont(st->cmbPresets, Th().font);
    SetFont(st->lblPakWarning, Th().fontHeader ? Th().fontHeader : Th().fontBold);
    SetFont(st->lblAssetInfo, Th().font);
    SetFont(st->lblStatus, Th().fontSmall);

    SetWindowTextW(st->lblSpWarn, TT(
        "game.singleplayer_warn",
        L"⚠ Chỉ dùng mod ở chế độ chơi đơn (Story Mode). Không vào GTA Online khi đang cài mod để tránh bị khoá tài khoản.",
        L"⚠ Use mods in Single Player (Story Mode) only. Do not enter GTA Online while mods are installed to avoid an account ban."));
    SetRowTitle(st->btnScriptHookUrl, L"Script Hook V");
    SetWindowTextW(st->lblLaunchArgs, (std::wstring(T("game.launch_args")) + L":").c_str());

    SetRowTitle(st->btnLaunchGame, T("game.btn_launch_vanilla"));
    SetRowTitle(st->btnLaunchMods,      T("game.btn_launch_mods"));
    SetRowTitle(st->btnLaunchVanilla,   T("game.btn_launch_vanilla"));
    SetRowTitle(st->btnInstallImporter, T("game.btn_install_importer"));
    SetRowTitle(st->btnIntegrity,       T("game.integrity"));
    SetRowTitle(st->btnReloadMods,      T("game.reload_mods"));
    SetRowTitle(st->btnPickExe,         T("game.btn_pick_exe"));
    SetRowTitle(st->btnAutoDetect,      T("game.btn_autodetect"));
    SetRowTitle(st->btnOpenMods,        T("game.btn_open_mods"));
    SetRowTitle(st->btnOpenImporter,    T("game.btn_open_importer"));
    SetRowTitle(st->btnSearchMods,      T("game.btn_search_mods"));
    SetRowTitle(st->btnCompanions, TT("game.companions", L"Ứng dụng chạy kèm", L"Companion apps"));
    SetRowTitle(st->btnShortcut,        T("game.btn_shortcut"));
    SetRowTitle(st->btnChangeIcon,      TT("game.btn_change_icon", L"Đổi icon…", L"Change Icon…"));
    SetRowTitle(st->btnResetIcon,       TT("game.btn_reset_icon",  L"Icon mặc định", L"Default Icon"));
    SetRowTitle(st->btnOpenPak,         T("game.btn_open_pak"));

    SetWindowTextW(st->lblMimiHeader,   TT("mimitools.header", L"Công cụ tạo mod (MIMITools)", L"Mod Creator Tools (MIMITools)"));
    SetRowTitle(st->btnOpenFA,          TT("mimitools.open_fa", L"Mở FrameAnalysis", L"Open FrameAnalysis"));
    SetRowTitle(st->btnMimiDocs,        TT("mimitools.docs", L"Tài liệu MMT/MIMITools", L"MMT/MIMITools Docs"));
    SetWindowTextW(st->lblMimiNote,     TT("mimitools.note", L"Dành cho người tạo mod: F8 trích khung hình để MMT/MIMIBlender xuất model. Tắt khi chơi bình thường.", L"For mod creators: F8 dumps frame data for MMT/MIMIBlender model export. Turn off for normal play."));

    SetRowTitle(st->btnTab3dActive,     T("game.tab_3dmigoto"));
    SetRowTitle(st->btnTab3dInactive,   T("game.tab_3dmigoto"));
    SetRowTitle(st->btnTabPakActive,    T("game.tab_pak"));
    SetRowTitle(st->btnTabPakInactive,  T("game.tab_pak"));
    SetRowTitle(st->btnTabAssetActive,  TT("asset.tab_mods", L"Mod Asset", L"Asset Mods"));
    SetRowTitle(st->btnTabAssetInactive,TT("asset.tab_mods", L"Mod Asset", L"Asset Mods"));
    SetRowTitle(st->btnTabSkinActive,   TT("asset.tab_skin_menu", L"Skin Menu", L"Skin Menu"));
    SetRowTitle(st->btnTabSkinInactive, TT("asset.tab_skin_menu", L"Skin Menu", L"Skin Menu"));

    SetRowTitle(st->btnImportZip,       T("game.btn_import_archive"));
    SetRowTitle(st->btnImportFolder,    T("game.btn_import_folder"));
    SetRowTitle(st->btnLocal, TT("game.local_refresh", L"Làm mới cục bộ", L"Refresh locally"));
    SetRowTitle(st->btnPlaylist, TT("game.playlist", L"Playlist", L"Playlist"));
    SetRowTitle(st->btnRefresh,         T("game.btn_refresh"));
    SetRowTitle(st->btnEnableAll,       TT("menu.toggle_all", L"Bật/Tắt tất cả", L"Enable/disable all"));
    SetRowTitle(st->btnEnableSel,       TT("game.btn_enable_selected",   L"Bật đã chọn",            L"Enable Selected"));
    SetRowTitle(st->btnDisableSel,      TT("game.btn_disable_selected",  L"Tắt đã chọn",            L"Disable Selected"));
    SetRowTitle(st->btnDeleteSel,       TT("game.btn_delete_selected",   L"Xoá đã chọn",            L"Delete Selected"));
    SetRowTitle(st->btnModMenu,         T("settings.modmenu"));
    SetRowTitle(st->btnHashFix,         TT("hashfix.btn",                L"Sửa skin sau cập nhật game", L"Fix skin after game update"));
    SetRowTitle(st->btnModFixTools,     TT("modfix.btn",                 L"Công cụ sửa mod",        L"Mod Repair Tools"));
    SetRowTitle(st->btnCleanup,         TT("cleanup.btn",                L"Dọn & kiểm tra mod",     L"Clean & check mods"));
    SetRowTitle(st->btnCheckModUpdates, TT("game.btn_check_mod_updates", L"Kiểm tra cập nhật mod",  L"Check Mod Updates"));
    SetRowTitle(st->btnUpdateAllMods,   TT("game.btn_update_all_mods",   L"Cập nhật tất cả",        L"Update All"));
    SetFont(st->btnConflicts, Th().fontBold ? Th().fontBold : Th().font);

    SetWindowTextW(st->lblPreset,       T("game.preset_label"));
    SetRowTitle(st->btnPresetSave,      T("game.preset_save"));
    SetRowTitle(st->btnPresetApply,     T("game.preset_apply"));
    SetRowTitle(st->btnPresetDelete,    T("game.preset_delete"));

    SetWindowTextW(st->lblPakWarning,   T("pak.warning"));
    SetRowTitle(st->btnPakImport,       T("pak.btn_import"));
    SetRowTitle(st->btnPakRefresh,      T("game.btn_refresh"));
    SetRowTitle(st->btnPakDelete,       T("pak.btn_delete"));
    SetRowTitle(st->btnPakOpenDir,      T("pak.btn_open_dir"));

    SetWindowTextW(st->lblAssetInfo,    TT("asset.info", L"Mod asset thay tệp của game (có sao lưu). Chỉ mod hình ảnh. Mod có thể vi phạm điều khoản game — dùng tài khoản của bạn với rủi ro tự chịu.", L"Asset mods replace game files (with backup). Visual mods only. Mods may violate game terms — use your account at your own risk."));
    SetRowTitle(st->btnAssetImport,     TT("asset.btn_import",   L"Nhập mod",            L"Import Mod"));
    SetRowTitle(st->btnAssetReapply,    TT("asset.btn_reapply",  L"Áp dụng lại tất cả",  L"Re-apply All"));
    SetRowTitle(st->btnAssetRestore,    TT("asset.btn_restore",  L"Khôi phục game gốc",  L"Restore Original"));
    SetRowTitle(st->btnAssetOpenDir,    TT("asset.btn_open_dir", L"Mở thư mục mod",      L"Open Mods Folder"));
    SetRowTitle(st->btnAssetDelete,     TT("asset.btn_delete",   L"Xoá mod",             L"Delete Mod"));
    SetRowTitle(st->btnAssetRefresh,    T("game.btn_refresh"));
    SetRowTitle(st->btnGtaAddedPeds,    TT("gta.addedpeds_btn",  L"Danh sách skin cho Simple Trainer", L"Simple Trainer Skin List"));

    SendMessageW(st->editSearch, EM_SETCUEBANNER, FALSE, (LPARAM)T("game.search_placeholder"));

    ThemeListView(st->lvMods);
    SetupListViewColumns(st->lvMods);
    PopulateModsListView(st);

    ThemeListView(st->lvPakMods);
    SetupPakListViewColumns(st->lvPakMods);
    PopulatePakListView(st);

    ThemeListView(st->lvAssetMods);
    SetupAssetListViewColumns(st->lvAssetMods);
    PopulateAssetListView(st);
    if (st->skinPanel) SendMessageW(st->skinPanel, WM_YOMI_THEME, 0, 0);

    UpdateHeaderAndButtons(st);
    LayoutPage(st);
    InvalidateRect(st->hwnd, nullptr, TRUE);
}

void PaintPage(GamePageState* st, HDC hdc, const RECT& rc) {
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

        // 1. Header game icon / letter badge + game title
        const auto& games = Games();
        if (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) {
            const GameDef& g = games[st->gameIndex];
            int iconSz = S(28);
            int hdrH = st->headerRect.bottom - st->headerRect.top;
            int iconX = st->headerRect.left;
            int iconY = st->headerRect.top + (hdrH - iconSz) / 2;

            HICON hIcon = GameIcon(g, iconSz);
            if (hIcon) {
                DrawIconEx(drawDC, iconX, iconY, hIcon, iconSz, iconSz, 0, nullptr, DI_NORMAL);
            } else {
                Gdiplus::GraphicsPath badgePath;
                float r = (float)S(6);
                float d = r * 2.0f;
                float bw = (float)iconSz;
                float bh = (float)iconSz;
                if (d > bw) d = bw;
                if (d > bh) d = bh;
                badgePath.AddArc((float)iconX, (float)iconY, d, d, 180.0f, 90.0f);
                badgePath.AddArc((float)iconX + bw - d, (float)iconY, d, d, 270.0f, 90.0f);
                badgePath.AddArc((float)iconX + bw - d, (float)iconY + bh - d, d, d, 0.0f, 90.0f);
                badgePath.AddArc((float)iconX, (float)iconY + bh - d, d, d, 90.0f, 90.0f);
                badgePath.CloseFigure();

                Gdiplus::Color accColor(255, GetRValue(g.accent), GetGValue(g.accent), GetBValue(g.accent));
                Gdiplus::SolidBrush accBrush(accColor);
                gfx.FillPath(&accBrush, &badgePath);

                std::wstring initials = GameInitials(g);
                int fontPt10 = (initials.size() >= 3) ? 80 : 100;
                HFONT badgeFont = CreateFontW(
                    -MulDiv(fontPt10, Th().dpi, 720), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                    DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
                RECT badgeRc = { iconX, iconY, iconX + iconSz, iconY + iconSz };
                SetBkMode(drawDC, TRANSPARENT);
                SetTextColor(drawDC, RGB(255, 255, 255));
                HFONT oldBF = badgeFont ? (HFONT)SelectObject(drawDC, badgeFont) : nullptr;
                DrawTextW(drawDC, initials.c_str(), -1, &badgeRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                if (badgeFont) {
                    SelectObject(drawDC, oldBF);
                    DeleteObject(badgeFont);
                }
            }

            RECT titleRc = st->headerRect;
            titleRc.left += iconSz + S(10);
            const wchar_t* title = (Cfg().lang == 0) ? g.nameVi : g.nameEn;
            SetBkMode(drawDC, TRANSPARENT);
            SetTextColor(drawDC, Th().text);
            HFONT oldF = (HFONT)SelectObject(drawDC, Th().fontTitle);
            DrawTextW(drawDC, title, -1, &titleRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            SelectObject(drawDC, oldF);
        }

        // 5. Right Preview Panel (3Dmigoto tab or Asset mode)
        const GameDef* gpPaint = (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) ? &games[st->gameIndex] : nullptr;
        bool isAssetPaint = IsAssetGame(gpPaint);
        int pw = st->previewRect.right - st->previewRect.left;
        int ph = st->previewRect.bottom - st->previewRect.top;
        if ((isAssetPaint || st->activeTab == 0) && pw > S(40) && ph > S(40)) {
            Gdiplus::Color panelCol(255, GetRValue(Th().panel), GetGValue(Th().panel), GetBValue(Th().panel));
            Gdiplus::Color borderCol(255, GetRValue(Th().border), GetGValue(Th().border), GetBValue(Th().border));
            Gdiplus::Color bgCol(255, GetRValue(Th().bg), GetGValue(Th().bg), GetBValue(Th().bg));
            Gdiplus::SolidBrush panelBrush(panelCol);
            Gdiplus::SolidBrush bgBrushG(bgCol);
            Gdiplus::Pen borderPen(borderCol, 1.0f);

            gfx.FillRectangle(&panelBrush, (INT)st->previewRect.left, (INT)st->previewRect.top, (INT)pw, (INT)ph);
            gfx.DrawRectangle(&borderPen, (INT)st->previewRect.left, (INT)st->previewRect.top, (INT)(pw - 1), (INT)(ph - 1));

            int inPad = S(12);
            int hintH = S(34);
            int availH = ph - 2 * inPad - hintH - S(6);
            int imgBoxW = std::max(S(40), pw - 2 * inPad);
            int imgBoxH = std::max(S(80), std::min(imgBoxW, (availH * 55) / 100));

            RECT imgRc = {
                st->previewRect.left + inPad,
                st->previewRect.top + inPad,
                st->previewRect.left + inPad + imgBoxW,
                st->previewRect.top + inPad + imgBoxH
            };

            gfx.FillRectangle(&bgBrushG, (INT)imgRc.left, (INT)imgRc.top, (INT)imgBoxW, (INT)imgBoxH);
            gfx.DrawRectangle(&borderPen, (INT)imgRc.left, (INT)imgRc.top, (INT)(imgBoxW - 1), (INT)(imgBoxH - 1));

            SetBkMode(drawDC, TRANSPARENT);

            bool hasSelItem = isAssetPaint
                ? (st->selectedAssetIdx >= 0 && st->selectedAssetIdx < (int)st->assetMods.size())
                : (st->selectedAllIdx >= 0 && st->selectedAllIdx < (int)st->allMods.size());

            if (hasSelItem) {
                if (st->previewImg) {
                    UINT iw = st->previewImg->GetWidth();
                    UINT ih = st->previewImg->GetHeight();
                    if (iw > 0 && ih > 0) {
                        double sx = (double)(imgBoxW - S(4)) / (double)iw;
                        double sy = (double)(imgBoxH - S(4)) / (double)ih;
                        double scale = std::min(sx, sy);
                        int dw = std::max(1, (int)(iw * scale));
                        int dh = std::max(1, (int)(ih * scale));
                        int dx = imgRc.left + (imgBoxW - dw) / 2;
                        int dy = imgRc.top + (imgBoxH - dh) / 2;
                        gfx.DrawImage(st->previewImg, (INT)dx, (INT)dy, (INT)dw, (INT)dh);
                    }
                    st->previewImgRect = imgRc;   // 0.1.1: click here = next preview
                    if (st->previewList.size() > 1) {
                        std::wstring badge = L"\u2039 " + std::to_wstring(st->previewIndex + 1) + L" / " +
                                             std::to_wstring(st->previewList.size()) + L" \u203A";
                        HFONT oldBf = (HFONT)SelectObject(drawDC, Th().fontSmall);
                        SIZE bs{};
                        GetTextExtentPoint32W(drawDC, badge.c_str(), (int)badge.size(), &bs);
                        RECT br = { imgRc.right - bs.cx - S(14), imgRc.bottom - bs.cy - S(10), imgRc.right - S(4), imgRc.bottom - S(4) };
                        Gdiplus::SolidBrush badgeBrush(Gdiplus::Color(170, 0, 0, 0));
                        Gdiplus::GraphicsPath bp;
                        const int r = S(6);
                        bp.AddArc((INT)br.left, (INT)br.top, r * 2, r * 2, 180, 90);
                        bp.AddArc((INT)br.right - r * 2, (INT)br.top, r * 2, r * 2, 270, 90);
                        bp.AddArc((INT)br.right - r * 2, (INT)br.bottom - r * 2, r * 2, r * 2, 0, 90);
                        bp.AddArc((INT)br.left, (INT)br.bottom - r * 2, r * 2, r * 2, 90, 90);
                        bp.CloseFigure();
                        gfx.FillPath(&badgeBrush, &bp);
                        SetTextColor(drawDC, RGB(255, 255, 255));
                        DrawTextW(drawDC, badge.c_str(), -1, &br, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                        SelectObject(drawDC, oldBf);
                    }
                } else {
                    SetTextColor(drawDC, Th().subtext);
                    HFONT oldF = (HFONT)SelectObject(drawDC, Th().fontSmall);
                    DrawTextW(drawDC, T("game.preview_none"), -1, &imgRc, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
                    SelectObject(drawDC, oldF);
                }

                // Info below image
                int infoTop = imgRc.bottom + S(10);
                int infoBottom = st->previewRect.bottom - inPad - hintH;
                int infoL = st->previewRect.left + inPad;
                int infoR = st->previewRect.right - inPad;

                auto drawWrapped = [&](const std::wstring& txt, HFONT f, COLORREF col, int maxH) -> int {
                    if (txt.empty() || infoTop >= infoBottom) return 0;
                    RECT tr = { infoL, infoTop, infoR, std::min(infoBottom, infoTop + maxH) };
                    SetTextColor(drawDC, col);
                    HFONT oldF = (HFONT)SelectObject(drawDC, f);
                    int used = DrawTextW(drawDC, txt.c_str(), -1, &tr, DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS);
                    SelectObject(drawDC, oldF);
                    infoTop += used + S(4);
                    return used;
                };

                if (isAssetPaint) {
                    const AssetMod& am = st->assetMods[st->selectedAssetIdx];
                    drawWrapped(am.name, Th().fontBold, Th().text, S(38));
                    std::wstring meta = FormatSize(am.size) + L"  |  " + std::to_wstring(am.files.size()) + L" " +
                                        TT("asset.col_files", L"Số tệp", L"Files");
                    drawWrapped(meta, Th().fontSmall, Th().subtext, S(22));
                    std::wstring stTxt = AssetStatusText(am);
                    COLORREF stCol = am.outdated ? Th().danger : (am.enabled ? Th().success : Th().subtext);
                    drawWrapped(stTxt, Th().fontSmall, stCol, std::max(S(20), infoBottom - infoTop));
                } else {
                    const ModInfo& m = st->allMods[st->selectedAllIdx];
                    drawWrapped(m.displayName, Th().fontBold, Th().text, S(38));
                    if (!m.category.empty()) {
                        drawWrapped(m.category, Th().fontSmall, Th().subtext, S(20));
                    }

                    std::wstring keysStr;
                    if (m.keys.empty()) {
                        keysStr = T("game.preview_no_keys");
                    } else {
                        keysStr = T("game.preview_keys");
                        if (!keysStr.empty() && keysStr.back() != L':') keysStr += L":";
                        keysStr += L" " + JoinKeys(m.keys);
                    }
                    drawWrapped(keysStr, Th().fontSmall, Th().text, S(48));

                    std::wstring meta = FormatSize(m.size) + L"  |  " + std::to_wstring(m.iniCount) + L" INI";
                    drawWrapped(meta, Th().fontSmall, Th().subtext, S(20));

                    if (st->selectedAllIdx >= 0 && st->selectedAllIdx < (int)st->modMetas.size() &&
                        st->modMetas[st->selectedAllIdx].valid && st->modMetas[st->selectedAllIdx].hasUpdate) {
                        std::wstring updTxt = std::wstring(L"⬆ ") + TT("game.mod_update_avail", L"Có bản mới", L"Update available");
                        drawWrapped(updTxt, Th().fontSmall, Th().accent, S(20));
                    }

                    if (!m.noIni && !m.iniError.empty()) {
                        drawWrapped(m.iniError, Th().fontSmall, Th().danger, std::max(S(20), infoBottom - infoTop));
                    }
                }
            } else {
                SetTextColor(drawDC, Th().subtext);
                HFONT oldF = (HFONT)SelectObject(drawDC, Th().font);
                DrawTextW(drawDC, T("game.preview_select"), -1, &imgRc, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
                SelectObject(drawDC, oldF);
            }

            // Drag & drop hint at bottom of preview panel
            RECT hintRc = {
                st->previewRect.left + inPad,
                st->previewRect.bottom - inPad - hintH,
                st->previewRect.right - inPad,
                st->previewRect.bottom - inPad
            };
            SetTextColor(drawDC, Th().subtext);
            HFONT oldF = (HFONT)SelectObject(drawDC, Th().fontSmall);
            DrawTextW(drawDC, T("game.drop_hint_002"), -1, &hintRc, DT_CENTER | DT_BOTTOM | DT_WORDBREAK);
            SelectObject(drawDC, oldF);
        }
    }

    if (memDC && bmp) {
        BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
        SelectObject(memDC, oldBmp);
        DeleteObject(bmp);
    }
    if (memDC) DeleteDC(memDC);
}

LRESULT CALLBACK GamePageProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    GamePageState* st = GetState(hwnd);

    switch (msg) {
    case WM_CREATE: {
        g_gamePageHwnd = hwnd;
        st = new GamePageState();
        st->hwnd = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));

        st->lblSubtitle        = CreateLabel(hwnd, ID_LBL_SUBTITLE, L"", Th().fontSmall);
        st->btnLaunchMods      = CreateRow(hwnd, ID_BTN_LAUNCH_MODS,      RowKind::Action, T("game.btn_launch_mods"), L"", true);
        for (int i = 0; i < kModsGroupCount; ++i) {
            st->menuGroups[i] = CreateRow(hwnd, kModsGroupFirstId + i, RowKind::Button, L"");
        }
        st->unavailableHunting = CreateRow(hwnd, 0, RowKind::Action, L"");   // 0.0.8 QA fix (Claude): framed + disabled like other N/A items (was Header = bare text)
        st->unavailableArgs = CreateRow(hwnd, 0, RowKind::Action, L"");   // 0.0.8 QA fix (Claude): framed + disabled like other N/A items (was Header = bare text)
        st->unavailableSearch = CreateRow(hwnd, 0, RowKind::Action, L"");   // 0.0.8 QA fix (Claude): framed + disabled like other N/A items (was Header = bare text)
        st->unavailablePreset = CreateRow(hwnd, 0, RowKind::Action, L"");   // 0.0.8 QA fix (Claude): framed + disabled like other N/A items (was Header = bare text)
        st->btnLaunchVanilla   = CreateRow(hwnd, ID_BTN_LAUNCH_VANILLA,   RowKind::Action, T("game.btn_launch_vanilla"));
        st->btnLaunchGame      = CreateRow(hwnd, ID_BTN_LAUNCH_GAME, RowKind::Action, T("game.btn_launch_vanilla"));
        st->btnInstallImporter = CreateRow(hwnd, ID_BTN_INSTALL_IMPORTER, RowKind::Action, T("game.btn_install_importer"));
        st->btnIntegrity       = CreateRow(hwnd, ID_BTN_INTEGRITY,        RowKind::Action, T("game.integrity"));
        st->btnReloadMods      = CreateRow(hwnd, ID_BTN_RELOAD_MODS,      RowKind::Action, T("game.reload_mods"));
        st->btnPickExe         = CreateRow(hwnd, ID_BTN_PICK_EXE,         RowKind::Action, T("game.btn_pick_exe"));
        st->btnAutoDetect      = CreateRow(hwnd, ID_BTN_AUTODETECT,       RowKind::Action, T("game.btn_autodetect"));
        st->btnOpenMods        = CreateRow(hwnd, ID_BTN_OPEN_MODS,        RowKind::Action, T("game.btn_open_mods"));
        st->btnOpenImporter    = CreateRow(hwnd, ID_BTN_OPEN_IMPORTER,    RowKind::Action, T("game.btn_open_importer"));
        st->btnSearchMods      = CreateRow(hwnd, ID_BTN_SEARCH_MODS,      RowKind::Action, T("game.btn_search_mods"));
        st->btnCompanions = CreateRow(hwnd, ID_BTN_COMPANIONS, RowKind::Action, TT("game.companions", L"Ứng dụng chạy kèm", L"Companion apps"));
        st->btnShortcut        = CreateRow(hwnd, ID_BTN_SHORTCUT,         RowKind::Action, T("game.btn_shortcut"));
        st->btnChangeIcon      = CreateRow(hwnd, ID_BTN_CHANGE_ICON,      RowKind::Action, TT("game.btn_change_icon", L"Đổi icon…", L"Change Icon…"));
        st->btnResetIcon       = CreateRow(hwnd, ID_BTN_RESET_ICON,       RowKind::Action, TT("game.btn_reset_icon",  L"Icon mặc định", L"Default Icon"));
        st->btnOpenPak         = CreateRow(hwnd, ID_BTN_OPEN_PAK,         RowKind::Action, T("game.btn_open_pak"));

        st->lblSpWarn          = CreateWindowExW(
            0, L"STATIC",
            TT("game.singleplayer_warn",
               L"⚠ Chỉ dùng mod ở chế độ chơi đơn (Story Mode). Không vào GTA Online khi đang cài mod để tránh bị khoá tài khoản.",
               L"⚠ Use mods in Single Player (Story Mode) only. Do not enter GTA Online while mods are installed to avoid an account ban."),
            WS_CHILD | SS_OWNERDRAW | SS_NOPREFIX,
            0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_LBL_SP_WARN,
            GetModuleHandleW(nullptr), nullptr);
        st->lblScriptHook      = CreateLabel(hwnd, ID_LBL_SCRIPTHOOK, L"", Th().fontSmall);
        st->btnScriptHookUrl   = CreateRow(hwnd, ID_BTN_SCRIPTHOOK_URL, RowKind::Action, TT("gta.scripthook_btn8", L"Script Hook V — trang tải chính thức", L"Script Hook V — official download page"));
        st->giTools = CreateRow(hwnd, ID_V7_GI_TOOLS, RowKind::Action, TT("gi.tools", L"Công cụ Genshin", L"Genshin tools"));
        st->giArgs = CreateRow(hwnd, ID_V7_ARGS, RowKind::Action, TT("gi.args", L"Mẫu khởi chạy", L"Launch presets"));
        st->hashRefresh = CreateRow(hwnd, ID_V7_HASH, RowKind::Action,
            TT("gi.refresh_chars", L"Cập nhật bảng nhân vật", L"Update character database"));
        st->reshade = CreateRow(hwnd, ID_V7_RESHADE, RowKind::Action, L"ReShade");
        st->charFilter = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_V7_CHARACTER), GetModuleHandleW(nullptr), nullptr);
        st->reshadePreset = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_V7_PRESET), GetModuleHandleW(nullptr), nullptr);
        st->cmbSort = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(ID_V11_SORT), GetModuleHandleW(nullptr), nullptr);   // 0.1.1
        for (HWND combo : {st->charFilter, st->reshadePreset, st->cmbSort}) {
            SetFont(combo, Th().font);
            MakeRoundedInput(combo);
        }
        st->lblLaunchArgs      = CreateLabel(hwnd, ID_LBL_LAUNCH_ARGS, std::wstring(T("game.launch_args")) + L":", Th().fontSmall);
        st->editLaunchArgs     = CreateEdit(hwnd, ID_EDIT_LAUNCH_ARGS, L"");
        MakeRoundedInput(st->editLaunchArgs);

        st->lblMimiHeader      = CreateLabel(hwnd, ID_LBL_MIMI_HEADER, TT("mimitools.header", L"Công cụ tạo mod (MIMITools)", L"Mod Creator Tools (MIMITools)"), Th().fontBold ? Th().fontBold : Th().font);
        st->cmbHunting         = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 160, 180, hwnd, (HMENU)(INT_PTR)ID_CMB_HUNTING,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->cmbHunting, Th().font);
        MakeRoundedInput(st->cmbHunting);
        st->btnOpenFA          = CreateRow(hwnd, ID_BTN_OPEN_FA,          RowKind::Action, TT("mimitools.open_fa", L"Mở FrameAnalysis", L"Open FrameAnalysis"));
        st->btnMimiDocs        = CreateRow(hwnd, ID_BTN_MIMI_DOCS,        RowKind::Action, TT("mimitools.docs", L"Tài liệu MMT/MIMITools", L"MMT/MIMITools Docs"));
        st->lblMimiNote        = CreateWindowExW(
            0, L"STATIC",
            TT("mimitools.note",
               L"Dành cho người tạo mod: F8 trích khung hình để MMT/MIMIBlender xuất model. Tắt khi chơi bình thường.",
               L"For mod creators: F8 dumps frame data for MMT/MIMIBlender model export. Turn off for normal play."),
            WS_CHILD | SS_LEFT | SS_NOPREFIX,
            0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_LBL_MIMI_NOTE,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->lblMimiNote, Th().fontSmall);

        st->btnTab3dActive     = CreateRow(hwnd, ID_BTN_TAB_3DMIGOTO_ACTIVE,   RowKind::Button, T("game.tab_3dmigoto"), L"", true);
        st->btnTab3dInactive   = CreateRow(hwnd, ID_BTN_TAB_3DMIGOTO_INACTIVE, RowKind::Action, T("game.tab_3dmigoto"));
        st->btnTabPakActive    = CreateRow(hwnd, ID_BTN_TAB_PAK_ACTIVE,        RowKind::Button, T("game.tab_pak"), L"", true);
        st->btnTabPakInactive  = CreateRow(hwnd, ID_BTN_TAB_PAK_INACTIVE,      RowKind::Action, T("game.tab_pak"));
        st->btnTabAssetActive  = CreateRow(hwnd, ID_BTN_TAB_ASSET_ACTIVE,      RowKind::Button, TT("asset.tab_mods", L"Mod Asset", L"Asset Mods"), L"", true);
        st->btnTabAssetInactive= CreateRow(hwnd, ID_BTN_TAB_ASSET_INACTIVE,    RowKind::Action, TT("asset.tab_mods", L"Mod Asset", L"Asset Mods"));
        st->btnTabSkinActive   = CreateRow(hwnd, ID_BTN_TAB_SKIN_ACTIVE,       RowKind::Button, TT("asset.tab_skin_menu", L"Skin Menu", L"Skin Menu"), L"", true);
        st->btnTabSkinInactive = CreateRow(hwnd, ID_BTN_TAB_SKIN_INACTIVE,     RowKind::Action, TT("asset.tab_skin_menu", L"Skin Menu", L"Skin Menu"));

        st->editSearch      = CreateEdit(hwnd, ID_EDIT_SEARCH, L"");
        MakeRoundedInput(st->editSearch);
        st->btnImportZip    = CreateRow(hwnd, ID_BTN_IMPORT_ZIP,    RowKind::Action, T("game.btn_import_archive"));
        st->btnImportFolder = CreateRow(hwnd, ID_BTN_IMPORT_FOLDER, RowKind::Action, T("game.btn_import_folder"));
        st->btnLocal = CreateRow(hwnd, ID_BTN_LOCAL, RowKind::Action, TT("game.local_refresh", L"Làm mới cục bộ", L"Refresh locally"));
        st->btnPlaylist = CreateRow(hwnd, ID_BTN_PLAYLIST, RowKind::Action, TT("game.playlist", L"Playlist", L"Playlist"));
        st->btnRefresh      = CreateRow(hwnd, ID_BTN_REFRESH,       RowKind::Action, T("game.btn_refresh"));
        st->btnEnableAll       = CreateRow(hwnd, ID_BTN_ENABLE_ALL,    RowKind::Toggle, TT("menu.toggle_all", L"Bật/Tắt tất cả", L"Enable/disable all"));
        st->btnEnableSel       = CreateRow(hwnd, ID_BTN_ENABLE_SEL,    RowKind::Action, TT("game.btn_enable_selected",   L"Bật đã chọn",            L"Enable Selected"));
        st->btnDisableSel      = CreateRow(hwnd, ID_BTN_DISABLE_SEL,   RowKind::Action, TT("game.btn_disable_selected",  L"Tắt đã chọn",            L"Disable Selected"));
        st->btnDeleteSel       = CreateRow(hwnd, ID_BTN_DELETE_SEL,    RowKind::Action, TT("game.btn_delete_selected",   L"Xoá đã chọn",            L"Delete Selected"));
        st->btnModMenu         = CreateRow(hwnd, ID_BTN_MODMENU,       RowKind::Action, T("settings.modmenu"));
        st->btnHashFix         = CreateRow(hwnd, ID_BTN_HASHFIX,       RowKind::Action, TT("hashfix.btn",                L"Sửa skin sau cập nhật game", L"Fix skin after game update"));
        st->btnModFixTools     = CreateRow(hwnd, ID_BTN_MODFIXTOOLS,   RowKind::Action, TT("modfix.btn",                 L"Công cụ sửa mod",        L"Mod Repair Tools"));
        st->btnCleanup         = CreateRow(hwnd, ID_BTN_CLEANUP,       RowKind::Action, TT("cleanup.btn",                L"Dọn & kiểm tra mod",     L"Clean & check mods"));
        st->btnCheckModUpdates = CreateRow(hwnd, ID_BTN_CHECK_UPDATES, RowKind::Action, TT("game.btn_check_mod_updates", L"Kiểm tra cập nhật mod",  L"Check Mod Updates"));
        st->btnUpdateAllMods   = CreateRow(hwnd, ID_BTN_UPDATE_ALL,    RowKind::Action, TT("game.btn_update_all_mods",   L"Cập nhật tất cả",        L"Update All"));

        st->lblPreset       = CreateLabel(hwnd, ID_LBL_PRESET, T("game.preset_label"), Th().fontSmall);
        st->cmbPresets      = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 150, 200, hwnd, (HMENU)(INT_PTR)ID_CMB_PRESETS,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->cmbPresets, Th().font);
        MakeRoundedInput(st->cmbPresets);

        st->btnPresetSave   = CreateRow(hwnd, ID_BTN_PRESET_SAVE,   RowKind::Action, T("game.preset_save"));
        st->btnPresetApply  = CreateRow(hwnd, ID_BTN_PRESET_APPLY,  RowKind::Action, T("game.preset_apply"));
        st->btnPresetDelete = CreateRow(hwnd, ID_BTN_PRESET_DELETE, RowKind::Action, T("game.preset_delete"));

        st->btnConflicts = CreateWindowExW(
            0, L"BUTTON", L"",
            WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_BTN_CONFLICTS,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->btnConflicts, Th().fontBold ? Th().fontBold : Th().font);
        SetPropW(st->btnConflicts, L"YomiConfBtn", new ConflictsBtnData());
        SetWindowSubclass(st->btnConflicts, ConflictsBtnSubclass, 3, 0);

        auto enableMultiSelect = [](HWND lv) {
            if (!lv) return;
            LONG_PTR style = GetWindowLongPtrW(lv, GWL_STYLE);
            SetWindowLongPtrW(lv, GWL_STYLE, style & ~static_cast<LONG_PTR>(LVS_SINGLESEL));
        };

        st->lvMods = CreateListView(hwnd, ID_LV_MODS, true);
        enableMultiSelect(st->lvMods);
        SetupListViewColumns(st->lvMods);

        st->lblPakWarning   = CreateLabel(hwnd, ID_LBL_PAK_WARNING, T("pak.warning"), Th().fontHeader ? Th().fontHeader : Th().fontBold);
        st->btnPakImport    = CreateRow(hwnd, ID_BTN_PAK_IMPORT,   RowKind::Action, T("pak.btn_import"));
        st->btnPakRefresh   = CreateRow(hwnd, ID_BTN_PAK_REFRESH,  RowKind::Action, T("game.btn_refresh"));
        st->btnPakDelete    = CreateRow(hwnd, ID_BTN_PAK_DELETE,   RowKind::Action, T("pak.btn_delete"));
        st->btnPakOpenDir   = CreateRow(hwnd, ID_BTN_PAK_OPEN_DIR, RowKind::Button, T("pak.btn_open_dir"));
        st->lvPakMods       = CreateListView(hwnd, ID_LV_PAK_MODS, true);
        enableMultiSelect(st->lvPakMods);
        SetupPakListViewColumns(st->lvPakMods);

        st->lblAssetInfo    = CreateWindowExW(
            0, L"STATIC",
            TT("asset.info",
               L"Mod asset thay tệp của game (có sao lưu). Chỉ mod hình ảnh. Mod có thể vi phạm điều khoản game — dùng tài khoản của bạn với rủi ro tự chịu.",
               L"Asset mods replace game files (with backup). Visual mods only. Mods may violate game terms — use your account at your own risk."),
            WS_CHILD | SS_LEFT | SS_NOPREFIX,
            0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_LBL_ASSET_INFO,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->lblAssetInfo, Th().font);
        st->btnAssetImport  = CreateRow(hwnd, ID_BTN_ASSET_IMPORT,   RowKind::Action, TT("asset.btn_import",   L"Nhập mod",            L"Import Mod"));
        st->btnAssetReapply = CreateRow(hwnd, ID_BTN_ASSET_REAPPLY,  RowKind::Action, TT("asset.btn_reapply",  L"Áp dụng lại tất cả",  L"Re-apply All"));
        st->btnAssetRestore = CreateRow(hwnd, ID_BTN_ASSET_RESTORE,  RowKind::Action, TT("asset.btn_restore",  L"Khôi phục game gốc",  L"Restore Original"));
        st->btnAssetOpenDir = CreateRow(hwnd, ID_BTN_ASSET_OPEN_DIR, RowKind::Action, TT("asset.btn_open_dir", L"Mở thư mục mod",      L"Open Mods Folder"));
        st->btnAssetDelete  = CreateRow(hwnd, ID_BTN_ASSET_DELETE,   RowKind::Action, TT("asset.btn_delete",   L"Xoá mod",             L"Delete Mod"));
        st->btnAssetRefresh = CreateRow(hwnd, ID_BTN_ASSET_REFRESH,  RowKind::Action, T("game.btn_refresh"));
        st->btnGtaAddedPeds = CreateRow(hwnd, ID_BTN_GTA5_ADDEDPEDS, RowKind::Action, TT("gta.addedpeds_btn",  L"Danh sách skin cho Simple Trainer", L"Simple Trainer Skin List"));
        st->lvAssetMods     = CreateListView(hwnd, ID_LV_ASSET_MODS, true);
        enableMultiSelect(st->lvAssetMods);
        SetupAssetListViewColumns(st->lvAssetMods);
        st->skinPanel       = CreateWindowExW(
            0, kSkinMenuPanelClass, L"",
            WS_CHILD | WS_CLIPCHILDREN | WS_VSCROLL,
            0, 0, 100, 100, hwnd, (HMENU)(INT_PTR)ID_SKIN_PANEL,
            g_hInst ? g_hInst : GetModuleHandleW(nullptr), hwnd);

        if (IsWine()) {
            LOGI(L"Wine detected: hiding Desktop shortcut button");
        }

        st->progressBar = CreateWindowExW(
            0, RoundProgressClass(), nullptr,
            WS_CHILD | WS_VISIBLE | PBS_SMOOTH,
            0, 0, 150, 16, hwnd, (HMENU)(INT_PTR)ID_PROGRESS,
            GetModuleHandleW(nullptr), nullptr);
        SendMessageW(st->progressBar, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
        StyleProgressBar(st->progressBar);  // Claude QA fix: themed colors (was white in dark mode)

        st->lblStatus = CreateLabel(hwnd, ID_LBL_STATUS, T("app.ready"), Th().fontSmall);
        SendMessageW(st->editSearch, EM_SETCUEBANNER, FALSE, (LPARAM)T("game.search_placeholder"));

        DragAcceptFiles(hwnd, TRUE);
        UpdateHeaderAndButtons(st);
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

    case WM_SHOWWINDOW:
        if (st) {
            if (wParam) {
                RefreshGameRunningState(st);
                SetTimer(hwnd, TIMER_GAME_RUNNING, 2000, nullptr);
                if (st->gifFrames > 1) SetTimer(hwnd, TIMER_PREVIEW_GIF, 100, nullptr);   // 0.1.1
            } else {
                KillTimer(hwnd, TIMER_GAME_RUNNING);
            }
        }
        return 0;

    case WM_LBUTTONDOWN:   // 0.1.1: click the preview image = next preview of the selected mod
        if (st && st->previewList.size() > 1) {
            POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
            if (PtInRect(&st->previewImgRect, pt)) {
                ShowPreviewAt(st, st->previewIndex + 1);
                InvalidateRect(hwnd, &st->previewRect, FALSE);
                return 0;
            }
        }
        break;

    case WM_TIMER:
        if (wParam == TIMER_PREVIEW_GIF && st) {   // 0.1.1 animated GIF preview
            KillTimer(hwnd, TIMER_PREVIEW_GIF);
            if (st->previewImg && st->gifFrames > 1 && IsWindowVisible(hwnd)) {
                st->gifFrame = (st->gifFrame + 1) % st->gifFrames;
                static const GUID kFrameDimTime = {0x6aedbd6d, 0x3fb5, 0x418a, {0x83, 0xa6, 0x7f, 0x45, 0x22, 0x9d, 0xc8, 0x72}};   // FrameDimensionTime
                st->previewImg->SelectActiveFrame(&kFrameDimTime, st->gifFrame);
                InvalidateRect(hwnd, &st->previewImgRect, FALSE);
                SetTimer(hwnd, TIMER_PREVIEW_GIF, st->gifDelays.empty() ? 100 : st->gifDelays[st->gifFrame], nullptr);
            }
            return 0;
        }
        if (wParam == TIMER_GAME_RUNNING && st) {
            if (!IsWindowVisible(hwnd)) {
                KillTimer(hwnd, TIMER_GAME_RUNNING);
            } else {
                bool prev = st->gameRunning;
                const auto& games = Games();
                bool validGame = (st->gameIndex >= 0 && st->gameIndex < (int)games.size());
                bool running = validGame ? IsGameRunning(games[st->gameIndex]) : false;
                if (running != prev) {
                    st->gameRunning = running;
                    bool isAsset = (validGame && games[st->gameIndex].modType == ModType::Asset);
                    SetRowEnabled(st->btnReloadMods, !st->busy && validGame && !isAsset && st->gameRunning);
                }
            }
            return 0;
        }
        break;

    case WM_DRAWITEM: {
        auto* dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lParam);
        if (dis && dis->CtlID == ID_BTN_CONFLICTS) {
            DrawConflictsButton(dis);
            return TRUE;
        }
        if (dis && dis->CtlID == ID_LBL_SP_WARN) {
            DrawSinglePlayerBanner(dis);
            return TRUE;
        }
        if (HandleDrawItem(dis)) return TRUE;
        break;
    }

    case WM_CTLCOLORSTATIC:
        if (st && (HWND)lParam == st->lblMimiNote) {
            SetTextColor((HDC)wParam, Th().subtext);
            SetBkColor((HDC)wParam, Th().bg);
            SetBkMode((HDC)wParam, TRANSPARENT);
            return (LRESULT)Th().bgBrush;
        }
        if (st && (HWND)lParam == st->lblScriptHook) {
            SetTextColor((HDC)wParam, st->scriptHookInstalled ? Th().success : Th().subtext);
            SetBkColor((HDC)wParam, Th().bg);
            SetBkMode((HDC)wParam, TRANSPARENT);
            return (LRESULT)Th().bgBrush;
        }
        if (st && (HWND)lParam == st->lblPakWarning) {
            SetTextColor((HDC)wParam, Th().danger);
            SetBkColor((HDC)wParam, Th().bg);
            SetBkMode((HDC)wParam, TRANSPARENT);
            return (LRESULT)Th().bgBrush;
        }
        if (st && (HWND)lParam == st->lblAssetInfo) {
            SetTextColor((HDC)wParam, Th().dark ? RGB(0xF0, 0xC6, 0x64) : RGB(0x8A, 0x53, 0x00));
            SetBkColor((HDC)wParam, Th().bg);
            SetBkMode((HDC)wParam, TRANSPARENT);
            return (LRESULT)Th().bgBrush;
        }
        return HandleCtlColor(msg, wParam, lParam);

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wParam, lParam);

    case WM_YOMI_THEME:
        if (st) {
            ApplyThemeAndTexts(st);
            StyleProgressBar(st->progressBar, (st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) ? Games()[st->gameIndex].accent : Th().accent);
        }
        return 0;

    case WM_YOMI_GAMES:
        if (st) {
            const auto& games = Games();
            if (games.empty()) {
                st->gameIndex = -1;
                st->gameId.clear();
                st->allMods.clear(); st->characterNames.clear();
                st->filteredIdx.clear();
                st->conflicts.clear();
                st->pakMods.clear();
                st->pakDir.clear();
                st->assetMods.clear();
                st->assetConflicts.clear();
                st->skinSlots.clear();
                st->selectedAllIdx = -1;
                st->selectedAssetIdx = -1;
                FreePreviewImage(st);
                PopulateModsListView(st);
                PopulatePakListView(st);
                PopulateAssetListView(st);
                PopulateSkinMenuPanel(st);
                ReloadPresets(st);
                UpdateHeaderAndButtons(st);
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
                if (games[foundIdx].modType == ModType::Asset) {
                    UpdateHeaderAndButtons(st);
                    LayoutPage(st);
                    StartScanAssetMods(st);
                } else {
                    ReloadPresets(st);
                    UpdateHeaderAndButtons(st);
                    LayoutPage(st);
                    StartScanMods(st);
                    if (HasPakSupport(games[foundIdx])) StartScanPakMods(st);
                }
                InvalidateRect(hwnd, nullptr, TRUE);
            } else {
                int clamped = std::max(0, std::min(st->gameIndex, (int)games.size() - 1));
                GamePage_SetGame(hwnd, clamped);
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

    case WM_YOMI_DONE: {
        std::unique_ptr<std::wstring> txt(reinterpret_cast<std::wstring*>(lParam));
        if (st) {
            SetBusy(st, false, txt ? *txt : T("app.ready"));
            if (wParam == 0 && txt && !txt->empty()) {
                Msg(hwnd, *txt, MB_OK | MB_ICONERROR);
            }
        }
        return 0;
    }

    case WM_GAME_SCAN_DONE: {
        std::unique_ptr<ScanResult> res(reinterpret_cast<ScanResult*>(lParam));
        if (st && res && res->gameIndex == st->gameIndex && res->gen == st->scanGen) {
            bool prevConfEmpty = st->conflicts.empty();
            st->allMods = std::move(res->mods);
            st->characterNames = std::move(res->characters);
            // 0.1.0 (IMM v4.8.9 idea): character filter sorted A-Z by displayed name (locale-aware, case-insensitive)
            std::sort(st->characterNames.begin(), st->characterNames.end(), [](const std::wstring& a, const std::wstring& b) {
                return CompareStringW(LOCALE_USER_DEFAULT, NORM_IGNORECASE, a.c_str(), -1, b.c_str(), -1) == CSTR_LESS_THAN;
            });
            st->modMetas = std::move(res->metas);
            if (st->modMetas.size() != st->allMods.size()) {
                st->modMetas.resize(st->allMods.size());
            }
            for (auto& meta : st->modMetas) {
                if (!meta.valid) continue;
                auto it = st->gbRemoteCache.find(meta.modId);
                if (it != st->gbRemoteCache.end()) {
                    meta.remoteUpdated = it->second.first;
                    meta.remoteName = it->second.second;
                    meta.hasUpdate = (meta.remoteUpdated > meta.localUpdated);
                }
            }
            if (!res->localOnly) st->conflicts = std::move(res->conflicts);
            else st->conflicts.clear();
            PopulateModsListView(st);
            UpdateHeaderAndButtons(st);
            if (prevConfEmpty != st->conflicts.empty()) {
                LayoutPage(st);
            }

            if (st->activeTab == 0) {
                int enabledCount = 0;
                for (const auto& m : st->allMods) {
                    if (m.enabled) ++enabledCount;
                }
                std::wstring summary = FormatSummary(enabledCount, st->allMods.size());
                SetStatus(st, summary, st->busy ? -1 : 0);
            }
        }
        return 0;
    }

    case WM_GAME_MOD_UPDATES_DONE: {
        std::unique_ptr<ModUpdatesResult> res(reinterpret_cast<ModUpdatesResult*>(lParam));
        if (st && res && res->gameIndex == st->gameIndex) {
            SetBusy(st, false);
            for (const auto& kv : res->remoteInfo) {
                st->gbRemoteCache[kv.first] = kv.second;
                st->gbCheckedIds.insert(kv.first);
            }
            int updateCount = 0;
            for (size_t i = 0; i < st->allMods.size(); ++i) {
                if (i >= st->modMetas.size()) break;
                ModGbMeta& meta = st->modMetas[i];
                if (!meta.valid) continue;
                auto it = st->gbRemoteCache.find(meta.modId);
                if (it != st->gbRemoteCache.end()) {
                    meta.remoteUpdated = it->second.first;
                    meta.remoteName = it->second.second;
                    meta.hasUpdate = (meta.remoteUpdated > meta.localUpdated);
                    if (meta.hasUpdate) ++updateCount;
                }
            }
            PopulateModsListView(st);
            UpdateHeaderAndButtons(st);

            if (res->checkedCount == 0 && res->errCount > 0) {
                SetStatus(st, T("err.network"), 0);
                Msg(hwnd, T("err.network"), MB_OK | MB_ICONWARNING);
            } else if (updateCount > 0) {
                std::wstring msg = FormatWithIntTT("game.mod_updates_found",
                                                   L"Tìm thấy %d mod có bản cập nhật mới.",
                                                   L"Found %d mod(s) with available updates.",
                                                   updateCount);
                SetStatus(st, msg, 0);
                Msg(hwnd, msg, MB_OK | MB_ICONINFORMATION);
            } else {
                const wchar_t* msg = TT("game.mod_updates_none",
                                        L"Tất cả mod GameBanana đều đã là bản mới nhất.",
                                        L"All GameBanana mods are up to date.");
                SetStatus(st, msg, 0);
                Msg(hwnd, msg, MB_OK | MB_ICONINFORMATION);
            }
        }
        return 0;
    }

    case WM_GAME_ASSET_SCAN_DONE: {
        std::unique_ptr<AssetScanResult> res(reinterpret_cast<AssetScanResult*>(lParam));
        if (st && res && res->gameIndex == st->gameIndex && res->gen == st->assetScanGen) {
            bool prevConfEmpty = st->assetConflicts.empty();
            st->assetMods = std::move(res->mods);
            st->assetConflicts = std::move(res->conflicts);
            st->skinSlots = std::move(res->skinSlots);
            PopulateAssetListView(st);
            PopulateSkinMenuPanel(st);
            if (st->assetTab == 1 && st->selectedAssetIdx < 0) {
                for (const auto& sl : st->skinSlots) {
                    if (sl.active >= 0 && sl.active < (int)sl.variants.size()) {
                        for (int mi = 0; mi < (int)st->assetMods.size(); ++mi) {
                            if (IEquals(st->assetMods[mi].name, sl.variants[sl.active])) {
                                st->selectedAssetIdx = mi;
                                break;
                            }
                        }
                        if (st->selectedAssetIdx >= 0) break;
                    }
                }
                UpdatePreviewForSelection(st);
            }
            UpdateHeaderAndButtons(st);
            if (prevConfEmpty != st->assetConflicts.empty()) {
                LayoutPage(st);
            }
            SetStatus(st, FormatAssetSummary(st->assetMods), st->busy ? -1 : 0);
        }
        return 0;
    }

    case WM_GAME_SKIN_PREVIEW: {
        int slotIdx = (int)wParam;
        if (st && slotIdx >= 0 && slotIdx < (int)st->skinSlots.size()) {
            int comboSel = GetSkinMenuRowComboSel(st, slotIdx);
            int varIdx = comboSel - 1;
            int foundAsset = -1;
            if (varIdx >= 0 && varIdx < (int)st->skinSlots[slotIdx].variants.size()) {
                const std::wstring& modName = st->skinSlots[slotIdx].variants[varIdx];
                for (int i = 0; i < (int)st->assetMods.size(); ++i) {
                    if (IEquals(st->assetMods[i].name, modName)) {
                        foundAsset = i;
                        break;
                    }
                }
            }
            st->selectedAssetIdx = foundAsset;
            UpdatePreviewForSelection(st);
        }
        return 0;
    }

    case WM_GAME_SKIN_SELECT: {
        int slotIdx = (int)wParam;
        int newSel = (int)lParam;
        const auto& games = Games();
        if (!st || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return 0;
        if (slotIdx < 0 || slotIdx >= (int)st->skinSlots.size()) return 0;

        if (st->busy) {
            RevertSkinMenuCombo(st, slotIdx);
            SetStatus(st, T("err.busy"));
            return 0;
        }
        GameDef g = games[st->gameIndex];
        if (!ConfirmIfAssetGameRunning(hwnd, g)) {
            RevertSkinMenuCombo(st, slotIdx);
            return 0;
        }
        const auto& latestGames = Games();
        if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)latestGames.size()) {
            RevertSkinMenuCombo(st, slotIdx);
            return 0;
        }

        const SkinSlot& sl = st->skinSlots[slotIdx];
        int varIdx = newSel - 1;
        int foundAsset = -1;
        if (varIdx >= 0 && varIdx < (int)sl.variants.size()) {
            const std::wstring& modName = sl.variants[varIdx];
            for (int i = 0; i < (int)st->assetMods.size(); ++i) {
                if (IEquals(st->assetMods[i].name, modName)) {
                    foundAsset = i;
                    break;
                }
            }
        }
        st->selectedAssetIdx = foundAsset;
        UpdatePreviewForSelection(st);

        std::wstring slotName = sl.slot;
        int idx = st->gameIndex;
        SetBusy(st, true, TT("asset.applying", L"Đang áp dụng mod asset…", L"Applying asset mods…"));
        auto alive = st->alive;

        std::thread([alive, hwnd, idx, g, slotName, varIdx]() {
            PostProgressMsg(alive, hwnd, 35, TT("asset.applying", L"Đang áp dụng mod asset…", L"Applying asset mods…"));
            std::wstring err;
            bool ok = SelectAssetSkin(g, slotName, varIdx, err);
            if (!*alive) return;

            auto* res = new OpResult();
            res->kind = OpKind::SelectSkin;
            res->gameIndex = idx;
            res->ok = ok;
            res->rescanAsset = true;
            res->message = ok ? T("app.ready") : (err.empty() ? T("err.mod_toggle") : err);
            if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(ok ? 1 : 0), (LPARAM)res)) {
                delete res;
            }
        }).detach();
        return 0;
    }

    case WM_GAME_CONFLICTS_DONE: {
        std::unique_ptr<ConflictsResult> res(reinterpret_cast<ConflictsResult*>(lParam));
        if (st && res && res->gameIndex == st->gameIndex && res->gen == st->scanGen) {
            bool prevConfEmpty = st->conflicts.empty();
            st->conflicts = std::move(res->conflicts);
            UpdateConflictsBanner(st);
            if (prevConfEmpty != st->conflicts.empty()) {
                LayoutPage(st);
            }
        }
        return 0;
    }

    case WM_GAME_RELOAD_DONE: {
        bool ok = (wParam != 0);
        if (st) {
            if ((int)lParam == st->gameIndex) {
                RefreshGameRunningState(st);
            }
            if (!ok) {
                SetStatus(st, T("game.reload_not_running"));
                Msg(hwnd, T("game.reload_not_running"), MB_OK | MB_ICONINFORMATION);
            } else {
                SetStatus(st, T("game.reload_mods"));
            }
        }
        return 0;
    }

    case WM_GAME_INTEGRITY_DONE: {
        std::unique_ptr<IntegrityReport> rep(reinterpret_cast<IntegrityReport*>(lParam));
        if (st && rep) {
            if (rep->ok) {
                SetBusy(st, false, T("game.integrity_ok"));
                Msg(hwnd, T("game.integrity_ok"), MB_OK | MB_ICONINFORMATION);
            } else {
                SetBusy(st, false, T("game.integrity_missing"));
                std::wstring list;
                for (size_t i = 0; i < rep->missing.size(); ++i) {
                    if (i > 0) list += L"\n";
                    list += L"• " + rep->missing[i];
                }
                std::wstring prompt = std::wstring(T("game.integrity_missing")) + L"\n" + list + L"\n\n" + T("game.integrity_fix") + L"?";
                if (Msg(hwnd, prompt, MB_YESNO | MB_ICONWARNING) == IDYES && (int)wParam == st->gameIndex) {
                    OnInstallImporter(st, true);
                }
            }
        }
        return 0;
    }

    case WM_GAME_PAK_SCAN_DONE: {
        std::unique_ptr<PakScanResult> res(reinterpret_cast<PakScanResult*>(lParam));
        if (st && res && res->gameIndex == st->gameIndex && res->gen == st->pakScanGen) {
            st->pakDir = std::move(res->dir);
            st->pakMods = std::move(res->mods);
            PopulatePakListView(st);
            UpdateHeaderAndButtons(st);

            if (st->activeTab == 1) {
                if (st->pakDir.empty()) {
                    SetStatus(st, T("pak.dir_unknown"), st->busy ? -1 : 0);
                } else {
                    int enabledCount = 0;
                    for (const auto& m : st->pakMods) {
                        if (m.enabled) ++enabledCount;
                    }
                    SetStatus(st, FormatPakSummary(enabledCount, st->pakMods.size()), st->busy ? -1 : 0);
                }
            }
        }
        return 0;
    }

    case WM_GAME_DETECT_DONE: {
        std::unique_ptr<DetectResult> res(reinterpret_cast<DetectResult*>(lParam));
        if (st && res) {
            SetBusy(st, false);
            if (res->gameIndex == st->gameIndex && st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) {
                if (res->paths.empty()) {
                    SetStatus(st, T("game.detect_none"));
                    Msg(hwnd, T("game.detect_none"), MB_OK | MB_ICONINFORMATION);
                } else {
                    const GameDef& g = Games()[st->gameIndex];
                    StateOf(g).exePath = res->paths[0];
                    RefreshSidebar();  // show the game's own icon (Claude integration)
                    SaveConfig();
                    UpdateHeaderAndButtons(st);
                    SetStatus(st, res->paths[0]);
                    if (g.modType == ModType::Asset) {
                        StartScanAssetMods(st);
                    } else if (HasPakSupport(g)) {
                        StartScanPakMods(st);
                    }
                    if (res->paths.size() > 1) {
                        std::wstring detectMsg = FormatSafe1("game.detect_found", std::to_wstring(res->paths.size()));
                        detectMsg += L"\n";
                        for (const auto& p : res->paths) {
                            detectMsg += L"\n• " + p;
                        }
                        Msg(hwnd, detectMsg, MB_OK | MB_ICONINFORMATION);
                    }
                }
            }
        }
        return 0;
    }

    case WM_GAME_OP_DONE: {
        std::unique_ptr<OpResult> res(reinterpret_cast<OpResult*>(lParam));
        if (st && res) {
            SetBusy(st, false, res->message);
            if (res->reshade) {
                if (st->gameIndex == res->gameIndex) {
                    st->reshadeInfo = std::move(*res->reshade);
                    UpdateReShadeControls(st, res->openReShadeMenu);
                }
                return 0;
            }
            if (res->textureMod) {
                if (res->gameIndex != st->gameIndex) return 0;
                if (res->textureChoices.empty()) {
                    Msg(hwnd, TT("game.no_textures", L"Không có bộ texture thay thế.", L"No alternative texture packs."));
                    return 0;
                }
                std::vector<std::wstring> choices = {TT("game.original_texture", L"Texture gốc", L"Original texture")};
                for (const auto& pack : res->textureChoices)
                    choices.push_back(pack.active ? L"✓ " + pack.name : pack.name);
                UINT selected = PickGameAction(hwnd, nullptr, choices);
                if (!selected) return 0;
                const std::wstring name = selected == 1 ? L"" : res->textureChoices[selected - 2].name;
                RunGameAction(st, [mod = *res->textureMod, name](const GameDef& g, std::wstring& err) {
                    bool ok = ApplyAltTexture(mod, name, err);
                    if (ok && Cfg().modAutoReload && IsGameRunning(g)) SendReloadKey(g);
                    return ok;
                });
                return 0;
            }
            if (res->ok && !res->legacyModPath.empty()) {
                if (res->gameIndex != st->gameIndex) return 0;
                if (res->legacyCandidates.empty()) {
                    Msg(hwnd, TT("game.relink_empty", L"Không tìm thấy kết quả phù hợp.", L"No matching results."));
                    return 0;
                }
                std::vector<std::wstring> choices;
                for (const auto& item : res->legacyCandidates)
                    choices.push_back(item.name + L" — " + item.author + L" (#" + item.id + L")");
                UINT selected = PickGameAction(hwnd, nullptr, choices);
                if (!selected) return 0;
                const auto& item = res->legacyCandidates[selected - 1];
                if (Msg(hwnd, std::wstring(TT("game.relink_confirm", L"Gắn nguồn GameBanana này cho mod?", L"Link this GameBanana source to the mod?")) +
                        L"\n" + item.name + L"\nhttps://gamebanana.com/mods/" + item.id,
                        MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) {
                    if (LinkLegacyGameBananaSource(res->legacyModPath, item)) StartScanMods(st);
                    else Msg(hwnd, TT("game.relink_write", L"Không thể ghi thông tin nguồn.", L"Could not save source metadata."), MB_OK | MB_ICONERROR);
                }
                return 0;
            }
            if (res->gameIndex == st->gameIndex) {
                if (res->refreshHeader) UpdateHeaderAndButtons(st);
                if (res->rescan) StartScanMods(st);
                if (res->refreshReShade) InspectReShade(st, false);
                if (res->rescanPak) StartScanPakMods(st);
                if (res->rescanAsset) StartScanAssetMods(st);
            }
            if (res->ok) {
                if (res->kind == OpKind::Launch && !res->fpsWarning.empty()) {
                    Msg(hwnd, res->fpsWarning, MB_OK | MB_ICONWARNING);
                } else if (res->kind == OpKind::InstallImporter && res->isRepair) {
                    SetStatus(st, T("game.integrity_ok"));
                    Msg(hwnd, T("game.integrity_ok"), MB_OK | MB_ICONINFORMATION);
                } else if ((res->kind == OpKind::UpdateAllMods ||
                            (res->kind == OpKind::GameAction && res->message != T("app.ready"))) &&
                           !res->message.empty()) {
                    Msg(hwnd, res->message, MB_OK | MB_ICONINFORMATION);
                }
            } else {
                if (res->kind == OpKind::ToggleAsset &&
                    res->gameIndex == st->gameIndex &&
                    res->assetGen == st->assetScanGen &&
                    res->assetIdx >= 0 && res->assetIdx < (int)st->assetMods.size()) {
                    SyncAssetCheckState(st, res->assetIdx, st->assetMods[res->assetIdx].enabled);
                }
                if (res->kind == OpKind::Launch && res->integrityFailed) {
                    std::wstring list;
                    for (size_t i = 0; i < res->integrityRep.missing.size(); ++i) {
                        if (i > 0) list += L"\n";
                        list += L"• " + res->integrityRep.missing[i];
                    }
                    std::wstring prompt = std::wstring(T("game.integrity_missing")) + L"\n" + list + L"\n\n" + T("game.integrity_fix") + L"?";
                    if (Msg(hwnd, prompt, MB_YESNO | MB_ICONWARNING) == IDYES && res->gameIndex == st->gameIndex) {
                        OnInstallImporter(st, true);
                    }
                } else if (!res->message.empty()) {
                    Msg(hwnd, res->message, MB_OK | MB_ICONERROR);
                }
            }
        }
        return 0;
    }

    case WM_DROPFILES: {
        HDROP hDrop = (HDROP)wParam;
        UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
        bool isAssetDrop = IsAssetGame(CurrentGamePtr(st));
        std::vector<std::wstring> paths;
        paths.reserve(count);
        for (UINT i = 0; i < count; ++i) {
            UINT len = DragQueryFileW(hDrop, i, nullptr, 0);
            if (len > 0) {
                std::wstring buf(len + 1, L'\0');
                if (DragQueryFileW(hDrop, i, &buf[0], len + 1) > 0) {
                    buf.resize(len);
                    bool accept = isAssetDrop
                        ? (IsDir(buf) || IsArchiveFile(buf))
                        : (IsDir(buf) || IsArchiveFile(buf) || EndsWithInsensitive(buf, L".pak"));
                    if (accept) {
                        paths.push_back(std::move(buf));
                    }
                }
            }
        }
        DragFinish(hDrop);
        if (st && !paths.empty()) {
            RunImportPathsAsync(st, std::move(paths));
        }
        return 0;
    }

    case WM_COMMAND: {
        if (!st) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id >= kModsGroupFirstId && id < kModsGroupFirstId + kModsGroupCount && code == BN_CLICKED) {
            const int group = id - kModsGroupFirstId;
            st->openMenuGroup = st->openMenuGroup == group ? -1 : group;
            LayoutPage(st);
            // 0.0.8 QA fix (Claude): the conflict banner moves up/down with the group height; repaint children too, otherwise the
            // old banner stays painted over the mod list (ghost, A.I Brain lesson 0.0.7).
            RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
            return 0;
        }

        if (id == ID_V7_PRESET && code == CBN_SELCHANGE) {
            const auto row = SendMessageW(st->reshadePreset, CB_GETCURSEL, 0, 0);
            if (row > 0 && static_cast<size_t>(row) <= st->reshadeInfo.presets.size()) {
                RunGameAction(st, [path = st->reshadeInfo.presets[row - 1]](const GameDef& g, std::wstring& err) {
                    return SetReShadePreset(g, path, err);
                }, false, true);
            }
            return 0;
        }
        if (id == ID_V11_SORT && code == CBN_SELCHANGE) {   // 0.1.1
            if (const auto* game = CurrentGamePtr(st)) {
                StateOf(*game).sortMode = std::max(0, (int)SendMessageW(st->cmbSort, CB_GETCURSEL, 0, 0));
                SaveConfig();
                PopulateModsListView(st);
            }
            return 0;
        }
        if (id == ID_V7_CHARACTER && code == CBN_SELCHANGE) {
            if (const auto* game = CurrentGamePtr(st)) {
                const auto row = SendMessageW(st->charFilter, CB_GETCURSEL, 0, 0);
                StateOf(*game).charFilter = row > 0 && static_cast<size_t>(row) <= st->characterNames.size()
                    ? st->characterNames[row - 1] : L"";
                SaveConfig();
                PopulateModsListView(st);
            }
            return 0;
        }
        if (id == ID_EDIT_SEARCH && code == EN_CHANGE) {
            int len = GetWindowTextLengthW(st->editSearch);
            std::wstring q(len > 0 ? (size_t)len + 1 : 0, L'\0');
            if (len > 0) {
                GetWindowTextW(st->editSearch, &q[0], len + 1);
                q.resize((size_t)len);
            }
            st->searchQuery = std::move(q);
            PopulateModsListView(st);
            return 0;
        }

        if (id == ID_EDIT_LAUNCH_ARGS) {
            if (code == EN_CHANGE || code == EN_KILLFOCUS) {
                if (st->updatingLaunchArgs) return 0;
                const auto& games = Games();
                if (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) {
                    const GameDef& g = games[st->gameIndex];
                    int len = GetWindowTextLengthW(st->editLaunchArgs);
                    std::wstring val(len > 0 ? (size_t)len + 1 : 0, L'\0');
                    if (len > 0) {
                        GetWindowTextW(st->editLaunchArgs, &val[0], len + 1);
                        val.resize((size_t)len);
                    }
                    std::wstring trimmed = TrimW(val);
                    if (StateOf(g).launchArgs != trimmed) {
                        StateOf(g).launchArgs = trimmed;
                        SaveConfig();
                        if (code == EN_KILLFOCUS) {
                            SetStatus(st, TT("game.launch_args_saved", L"Đã lưu tham số khởi chạy.", L"Launch arguments saved."));
                        }
                    }
                    if (code == EN_KILLFOCUS && trimmed.empty() && g.defaultLaunchArgs && g.defaultLaunchArgs[0]) {
                        st->updatingLaunchArgs = true;
                        SetWindowTextW(st->editLaunchArgs, EffectiveLaunchArgs(g).c_str());
                        st->updatingLaunchArgs = false;
                    }
                }
                return 0;
            }
        }

        if (id == ID_CMB_HUNTING && code == CBN_SELCHANGE) {
            if (st->updatingHunting) return 0;
            const auto& games = Games();
            if (!st->busy && st->gameIndex >= 0 && st->gameIndex < (int)games.size()) {
                const GameDef& g = games[st->gameIndex];
                if (g.modType != ModType::Asset && GetHuntingMode(g) >= 0) {
                    LRESULT sel = SendMessageW(st->cmbHunting, CB_GETCURSEL, 0, 0);
                    if (sel >= 0 && sel <= 2) {
                        std::wstring err;
                        if (SetHuntingMode(g, (int)sel, err)) {
                            UpdateMimiToolsControls(st, &g);
                            SetStatus(st, TT("mimitools.hunting_saved", L"Đã cập nhật chế độ Hunting.", L"Hunting mode updated."));
                        } else {
                            UpdateMimiToolsControls(st, &g);
                            Msg(hwnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
                        }
                    }
                }
            }
            return 0;
        }

        if (code != BN_CLICKED) break;

        switch (id) {
        case ID_BTN_LAUNCH_MODS:
            OnLaunch(st, true);
            return 0;
        case ID_BTN_LAUNCH_VANILLA:
        case ID_BTN_LAUNCH_GAME:
            OnLaunch(st, false);
            return 0;
        case ID_BTN_INSTALL_IMPORTER:
            OnInstallImporter(st);
            return 0;
        case ID_BTN_INTEGRITY:
            OnCheckIntegrity(st);
            return 0;
        case ID_BTN_RELOAD_MODS:
            OnReloadMods(st);
            return 0;
        case ID_BTN_PICK_EXE:
            OnPickExe(st);
            return 0;
        case ID_BTN_AUTODETECT:
            OnAutoDetect(st);
            return 0;
        case ID_BTN_OPEN_MODS:
            if (st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) {
                std::wstring dir = ModsDir(Games()[st->gameIndex]);
                EnsureDir(dir);
                OpenInExplorer(dir);
            }
            return 0;
        case ID_BTN_OPEN_IMPORTER:
            if (st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) {
                std::wstring dir = ImporterDir(Games()[st->gameIndex]);
                EnsureDir(dir);
                OpenInExplorer(dir);
            }
            return 0;
        case ID_BTN_SEARCH_MODS:
            if (st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) {
                Navigate(NavTarget::Search, st->gameIndex);
            }
            return 0;
        case ID_BTN_SHORTCUT:
            OnCreateShortcut(st);
            return 0;
        case ID_BTN_CHANGE_ICON: {
            if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)Games().size()) return 0;
            std::wstring path;
            if (PickFile(hwnd, L"Images (*.ico;*.png;*.jpg;*.jpeg;*.bmp)\0*.ico;*.png;*.jpg;*.jpeg;*.bmp\0All (*.*)\0*.*\0", path)) {
                const auto& latest = Games();
                if (st->gameIndex < 0 || st->gameIndex >= (int)latest.size()) return 0;
                const GameDef& g = latest[st->gameIndex];
                std::wstring err;
                if (SetCustomGameIcon(g, path, err)) {
                    UpdateHeaderAndButtons(st);
                    InvalidateRect(hwnd, &st->headerRect, FALSE);
                    RefreshSidebar();
                    SetStatus(st, TT("icon.changed", L"Đã cập nhật icon game.", L"Game icon updated."));
                } else {
                    Msg(hwnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
                }
            }
            return 0;
        }
        case ID_BTN_RESET_ICON: {
            if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)Games().size()) return 0;
            const GameDef& g = Games()[st->gameIndex];
            std::wstring err;
            if (SetCustomGameIcon(g, L"", err)) {
                UpdateHeaderAndButtons(st);
                InvalidateRect(hwnd, &st->headerRect, FALSE);
                RefreshSidebar();
                SetStatus(st, TT("icon.reset", L"Đã khôi phục icon mặc định.", L"Default icon restored."));
            } else {
                Msg(hwnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
            }
            return 0;
        }
        case ID_BTN_OPEN_FA:
            if (!st->busy && st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) {
                OpenInExplorer(FrameAnalysisDir(Games()[st->gameIndex]));
            }
            return 0;
        case ID_BTN_MIMI_DOCS:
            OpenUrl(L"https://starbobis.github.io/MIMITools/");
            return 0;
        case ID_BTN_OPEN_PAK:
        case ID_BTN_PAK_OPEN_DIR:
            OnOpenPakFolder(st);
            return 0;
        case ID_BTN_SCRIPTHOOK_URL:
            OpenUrl(L"http://www.dev-c.com/gtav/scripthookv/");
            return 0;

        case ID_BTN_TAB_3DMIGOTO_ACTIVE:
        case ID_BTN_TAB_3DMIGOTO_INACTIVE:
            if (st->activeTab != 0) {
                st->activeTab = 0;
                UpdateHeaderAndButtons(st);
                LayoutPage(st);
                int enabledCount = 0;
                for (const auto& m : st->allMods) if (m.enabled) ++enabledCount;
                SetStatus(st, FormatSummary(enabledCount, st->allMods.size()));
                InvalidateRect(hwnd, nullptr, TRUE);
            }
            return 0;

        case ID_BTN_TAB_PAK_ACTIVE:
        case ID_BTN_TAB_PAK_INACTIVE:
            if (st->gameIndex >= 0 && st->gameIndex < (int)Games().size() && HasPakSupport(Games()[st->gameIndex])) {
                if (st->activeTab != 1) {
                    st->activeTab = 1;
                    UpdateHeaderAndButtons(st);
                    LayoutPage(st);
                    StartScanPakMods(st);
                    InvalidateRect(hwnd, nullptr, TRUE);
                }
            }
            return 0;

        case ID_BTN_TAB_ASSET_ACTIVE:
        case ID_BTN_TAB_ASSET_INACTIVE:
            if (st->assetTab != 0) {
                st->assetTab = 0;
                UpdateHeaderAndButtons(st);
                LayoutPage(st);
                InvalidateRect(hwnd, nullptr, TRUE);
            }
            return 0;

        case ID_BTN_TAB_SKIN_ACTIVE:
        case ID_BTN_TAB_SKIN_INACTIVE:
            if (st->assetTab != 1) {
                st->assetTab = 1;
                if (st->selectedAssetIdx < 0) {
                    for (const auto& sl : st->skinSlots) {
                        if (sl.active >= 0 && sl.active < (int)sl.variants.size()) {
                            for (int mi = 0; mi < (int)st->assetMods.size(); ++mi) {
                                if (IEquals(st->assetMods[mi].name, sl.variants[sl.active])) {
                                    st->selectedAssetIdx = mi;
                                    break;
                                }
                            }
                            if (st->selectedAssetIdx >= 0) break;
                        }
                    }
                    UpdatePreviewForSelection(st);
                }
                UpdateHeaderAndButtons(st);
                LayoutPage(st);
                InvalidateRect(hwnd, nullptr, TRUE);
            }
            return 0;

        case ID_BTN_IMPORT_ZIP: {
            std::vector<std::wstring> zips;   // 0.0.8 QA fix (Claude): several archives at once (was single file)
            if (PickFiles(hwnd, ArchivePickFilter(), zips)) {
                RunImportPathsAsync(st, zips);
            }
            return 0;
        }
        case ID_BTN_IMPORT_FOLDER: {
            std::wstring folder;
            if (PickFolder(hwnd, T("game.pick_folder_title"), folder)) {
                RunImportPathsAsync(st, { folder });
            }
            return 0;
        }
        case ID_V7_GI_TOOLS:
            if (const auto* game = CurrentGamePtr(st); game && IEquals(game->id, L"gi")) ShowGenshinTools(MainWindow());
            else if (game && game->toolLinks && *game->toolLinks) {   // 0.0.9: extension "toolLinks" (The Witcher 3, League of Legends...)
                std::vector<std::pair<std::wstring, std::wstring>> links;
                std::wstring all = game->toolLinks;
                size_t a = 0;
                while (a < all.size()) {
                    size_t b = all.find(L'\n', a);
                    if (b == std::wstring::npos) b = all.size();
                    std::wstring item = all.substr(a, b - a);
                    size_t t = item.find(L'\t');
                    if (t != std::wstring::npos) links.emplace_back(item.substr(0, t), item.substr(t + 1));
                    a = b + 1;
                }
                HMENU menu = CreatePopupMenu();
                if (menu) {
                    for (size_t i = 0; i < links.size(); ++i) AppendMenuW(menu, MF_STRING, (UINT_PTR)(i + 1), links[i].first.c_str());
                    RECT r{};
                    GetWindowRect(st->giTools, &r);
                    UINT cmd = TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, r.left, r.bottom, 0, hwnd, nullptr);
                    DestroyMenu(menu);
                    if (cmd >= 1 && cmd <= links.size()) {
                        LOGI(L"Game tools (%ls): open %ls", game->id, links[cmd - 1].second.c_str());
                        OpenUrl(links[cmd - 1].second);
                    }
                }
            }
            return 0;
        case ID_V7_HASH:
            RunGameAction(st, [](const GameDef& game, std::wstring& err) { return RefreshHashDb(game, true, err); });
            return 0;
        case ID_V7_RESHADE:
            InspectReShade(st, true);
            return 0;
        case ID_V7_ARGS:
            if (!st->busy) ChooseGiArgs(st);
            return 0;
        case ID_BTN_LOCAL:
            if (!st->busy) StartScanMods(st, true);
            return 0;
        case ID_BTN_PLAYLIST:
            if (!st->busy) OnPlaylist(st);
            return 0;
        case ID_BTN_COMPANIONS:
            if (!st->busy) OnCompanions(st);
            return 0;
        case ID_BTN_REFRESH:
            if (!st->busy) {
                ClearGameIconCache();
                RefreshSidebar();
                ReloadPresets(st);
                UpdateHeaderAndButtons(st);
                StartScanMods(st);
            }
            return 0;
        case ID_BTN_ENABLE_ALL:
            OnToggleAll(st, GetRowToggle(st->btnEnableAll));
            return 0;
        case ID_BTN_ENABLE_SEL:
            OnToggleSelectedMods(st, true);
            return 0;
        case ID_BTN_DISABLE_SEL:
            OnToggleSelectedMods(st, false);
            return 0;
        case ID_BTN_DELETE_SEL:
            OnDeleteSelectedMods(st);
            return 0;
        case ID_BTN_CHECK_UPDATES:
            OnCheckModUpdates(st);
            return 0;
        case ID_BTN_UPDATE_ALL:
            OnUpdateAllMods(st);
            return 0;
        case ID_BTN_MODMENU: {
            const auto& games = Games();
            int selCount = ListView_GetSelectedCount(st->lvMods);
            if (selCount != 1) {
                Msg(hwnd,
                    TT("game.select_one_mod", L"Vui lòng chọn đúng 1 mod trong danh sách.", L"Please select exactly 1 mod from the list."),
                    MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            if (st->gameIndex >= 0 && st->gameIndex < (int)games.size() &&
                st->selectedAllIdx >= 0 && st->selectedAllIdx < (int)st->allMods.size()) {
                ShowModMenuDialog(hwnd, games[st->gameIndex], st->allMods[st->selectedAllIdx]);
            } else {
                SetStatus(st, T("game.preview_select"));
            }
            return 0;
        }
        case ID_BTN_HASHFIX: {
            const auto& games = Games();
            int selCount = ListView_GetSelectedCount(st->lvMods);
            if (selCount > 1) {
                Msg(hwnd,
                    TT("game.select_one_mod", L"Vui lòng chọn đúng 1 mod trong danh sách.", L"Please select exactly 1 mod from the list."),
                    MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            if (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) {
                ShowHashFixDialog(hwnd, games[st->gameIndex], st->allMods, st->selectedAllIdx);
            }
            return 0;
        }
        case ID_BTN_MODFIXTOOLS: {
            const auto& games = Games();
            if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return 0;
            int selCount = ListView_GetSelectedCount(st->lvMods);
            int selRow = ListView_GetNextItem(st->lvMods, -1, LVNI_SELECTED);
            if (selCount != 1 || selRow < 0) {
                Msg(hwnd,
                    TT("modfix.select_one_mod",
                       L"Vui lòng chọn đúng 1 mod trong danh sách trước khi mở Công cụ sửa mod.",
                       L"Please select exactly 1 mod from the list before opening Mod Repair Tools."),
                    MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            LVITEMW it{};
            it.mask = LVIF_PARAM;
            it.iItem = selRow;
            if (!ListView_GetItem(st->lvMods, &it)) {
                Msg(hwnd,
                    TT("modfix.select_one_mod",
                       L"Vui lòng chọn đúng 1 mod trong danh sách trước khi mở Công cụ sửa mod.",
                       L"Please select exactly 1 mod from the list before opening Mod Repair Tools."),
                    MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            int allIdx = (int)it.lParam;
            if (allIdx < 0 || allIdx >= (int)st->allMods.size()) return 0;
            const ModInfo& m = st->allMods[allIdx];
            const GameDef& g = games[st->gameIndex];
            std::wstring modsRoot = ModsDir(g);
            if (m.path.empty() || (!modsRoot.empty() && IEquals(m.path, modsRoot)) || !IsDir(m.path)) {
                Msg(hwnd,
                    TT("modfix.select_one_mod",
                       L"Vui lòng chọn đúng 1 mod trong danh sách trước khi mở Công cụ sửa mod.",
                       L"Please select exactly 1 mod from the list before opening Mod Repair Tools."),
                    MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            ShowModFixDialog(hwnd, g, m);
            return 0;
        }
        case ID_BTN_CLEANUP: {
            const auto& games = Games();
            if (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) {
                ShowCleanupDialog(hwnd, games[st->gameIndex]);
            }
            return 0;
        }
        case ID_BTN_CONFLICTS:
            if (IsAssetGame(CurrentGamePtr(st))) {
                if (!st->assetConflicts.empty()) {
                    ShowConflictsDialog(hwnd, st->assetConflicts, true);
                }
            } else if (!st->conflicts.empty()) {
                ShowConflictsDialog(hwnd, st->conflicts, false);
            }
            return 0;
        case ID_BTN_PRESET_SAVE:
            OnPresetSave(st);
            return 0;
        case ID_BTN_PRESET_APPLY:
            OnPresetApply(st);
            return 0;
        case ID_BTN_PRESET_DELETE:
            OnPresetDelete(st);
            return 0;

        case ID_BTN_PAK_IMPORT: {
            std::wstring filter = BuildPakPickFilter();
            std::wstring picked;
            if (PickFile(hwnd, filter.c_str(), picked)) {
                RunImportPathsAsync(st, { picked });
            }
            return 0;
        }
        case ID_BTN_PAK_REFRESH:
            if (!st->busy) {
                StartScanPakMods(st);
            }
            return 0;
        case ID_BTN_PAK_DELETE:
            OnDeleteSelectedPakMods(st);
            return 0;

        case ID_BTN_ASSET_IMPORT: {
            if (st->busy) {
                SetStatus(st, T("err.busy"));
                return 0;
            }
            HMENU menu = CreatePopupMenu();
            if (menu) {
                AppendMenuW(menu, MF_STRING, 1, T("game.btn_import_archive"));
                AppendMenuW(menu, MF_STRING, 2, T("game.btn_import_folder"));
                RECT r{};
                GetWindowRect(st->btnAssetImport, &r);
                UINT cmd = TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY,
                                          r.left, r.bottom, 0, hwnd, nullptr);
                DestroyMenu(menu);
                if (cmd == 1) {
                    std::wstring arc;
                    if (PickFile(hwnd, ArchivePickFilter(), arc)) {
                        RunImportPathsAsync(st, { arc });
                    }
                } else if (cmd == 2) {
                    std::wstring folder;
                    if (PickFolder(hwnd, T("game.pick_folder_title"), folder)) {
                        RunImportPathsAsync(st, { folder });
                    }
                }
            }
            return 0;
        }
        case ID_BTN_ASSET_REAPPLY:
            OnReapplyAssetMods(st);
            return 0;
        case ID_BTN_ASSET_RESTORE:
            OnRestoreAllAssetMods(st);
            return 0;
        case ID_BTN_ASSET_OPEN_DIR:
            if (st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) {
                std::wstring dir = AssetModsDir(Games()[st->gameIndex]);
                EnsureDir(dir);
                OpenInExplorer(dir);
            }
            return 0;
        case ID_BTN_ASSET_DELETE:
            OnDeleteSelectedAssetMods(st);
            return 0;
        case ID_BTN_ASSET_REFRESH:
            if (!st->busy) {
                UpdateHeaderAndButtons(st);
                StartScanAssetMods(st);
            }
            return 0;
        case ID_BTN_GTA5_ADDEDPEDS:
            if (st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) {
                ShowAddedPedsDialog(hwnd, Games()[st->gameIndex]);
            }
            return 0;
        }
        break;
    }

    case WM_NOTIFY: {
        if (!st) break;
        NMHDR* hdr = reinterpret_cast<NMHDR*>(lParam);
        if (!hdr) break;

        if (hdr->idFrom == ID_LV_MODS) {
            if (hdr->code == LVN_ITEMCHANGED) {
                if (st->populating) return 0;
                NMLISTVIEW* nm = reinterpret_cast<NMLISTVIEW*>(lParam);
                if (!(nm->uChanged & LVIF_STATE)) return 0;

                UINT diff = nm->uNewState ^ nm->uOldState;
                if (diff & LVIS_SELECTED) {
                    if (nm->uNewState & LVIS_SELECTED) {
                        st->selectedAllIdx = (int)nm->lParam;
                    } else {
                        int firstSel = ListView_GetNextItem(st->lvMods, -1, LVNI_SELECTED);
                        if (firstSel == -1) {
                            st->selectedAllIdx = -1;
                        } else {
                            LVITEMW selIt{};
                            selIt.mask = LVIF_PARAM;
                            selIt.iItem = firstSel;
                            st->selectedAllIdx = ListView_GetItem(st->lvMods, &selIt) ? (int)selIt.lParam : -1;
                        }
                    }
                    UpdatePreviewForSelection(st);
                    UpdateModSelectionButtons(st);
                }

                if (diff & LVIS_STATEIMAGEMASK) {
                    UINT oldImg = nm->uOldState & LVIS_STATEIMAGEMASK;
                    UINT newImg = nm->uNewState & LVIS_STATEIMAGEMASK;
                    if (oldImg != 0 && newImg != 0) {
                        int allIdx = (int)nm->lParam;
                        if (allIdx >= 0 && allIdx < (int)st->allMods.size() &&
                            st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) {
                            bool wantEnable = (newImg == INDEXTOSTATEIMAGEMASK(2));
                            ModInfo& m = st->allMods[allIdx];
                            if (m.enabled != wantEnable) {
                                if (st->busy) {
                                    st->populating = true;
                                    ListView_SetCheckState(st->lvMods, nm->iItem, m.enabled ? TRUE : FALSE);
                                    st->populating = false;
                                    SetStatus(st, T("err.busy"));
                                } else {
                                    std::wstring err;
                                    bool wasPacked = m.packed;   // 0.0.6 QA fix (Claude): an unpacked mod needs a rescan (INI count, path)
                                    bool ok = SetModEnabled(Games()[st->gameIndex], m, wantEnable, err);
                                    if (ok && wasPacked) { PostMessageW(hwnd, WM_COMMAND, MAKEWPARAM(ID_BTN_LOCAL, BN_CLICKED), 0); }
                                    if (ok) {
                                        std::wstring statusCol = ModStatusText(m);
                                        ListView_SetItemText(st->lvMods, nm->iItem, 5, const_cast<wchar_t*>(statusCol.c_str()));
                                        if (allIdx == st->selectedAllIdx) {
                                            st->previewPath = m.preview;
                                        }
                                        int enabledCount = 0;
                                        for (const auto& mod : st->allMods) {
                                            if (mod.enabled) ++enabledCount;
                                        }
                                        SetStatus(st, FormatSummary(enabledCount, st->allMods.size()));
                                        UpdateBulkToggle(st);
                                        StartCheckConflicts(st);
                                    } else {
                                        st->populating = true;
                                        ListView_SetCheckState(st->lvMods, nm->iItem, m.enabled ? TRUE : FALSE);
                                        st->populating = false;
                                        Msg(hwnd, err.empty() ? T("err.mod_toggle") : err, MB_OK | MB_ICONERROR);
                                    }
                                }
                            }
                        }
                    }
                }
                return 0;
            }

            if (hdr->code == NM_RCLICK) {
                NMITEMACTIVATE* pia = reinterpret_cast<NMITEMACTIVATE*>(lParam);
                int hitRow = pia->iItem;
                if (hitRow < 0) {
                    hitRow = ListView_GetNextItem(st->lvMods, -1, LVNI_SELECTED);
                }
                if (hitRow >= 0) {
                    UINT curState = ListView_GetItemState(st->lvMods, hitRow, LVIS_SELECTED);
                    if ((curState & LVIS_SELECTED) == 0) {
                        ListView_SetItemState(st->lvMods, -1, 0, LVIS_SELECTED);
                        ListView_SetItemState(st->lvMods, hitRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                    } else {
                        ListView_SetItemState(st->lvMods, hitRow, LVIS_FOCUSED, LVIS_FOCUSED);
                    }
                    LVITEMW it{};
                    it.mask = LVIF_PARAM;
                    it.iItem = hitRow;
                    if (ListView_GetItem(st->lvMods, &it)) {
                        int allIdx = (int)it.lParam;
                        if (allIdx >= 0 && allIdx < (int)st->allMods.size()) {
                            int selCount = ListView_GetSelectedCount(st->lvMods);
                            if (selCount <= 1) {
                                st->selectedAllIdx = allIdx;
                            }
                            UpdatePreviewForSelection(st);
                            UpdateModSelectionButtons(st);

                            HMENU menu = CreatePopupMenu();
                            if (menu) {
                                if (selCount <= 1) {
                                    const auto& mod = st->allMods[allIdx];
                                    const UINT available = MF_STRING | (st->busy ? MF_GRAYED : 0);
                                    AppendMenuW(menu, available | (mod.excluded ? MF_CHECKED : 0), ID_CTX_EXCLUDE,
                                                TT("game.ctx_exclude", L"Loại trừ khỏi thao tác hàng loạt", L"Exclude from batch actions"));
                                    if (mod.packed) {
                                        AppendMenuW(menu, available, ID_CTX_UNPACK, TT("game.ctx_unpack", L"Giải nén", L"Unpack"));
                                    } else {
                                        if (!mod.enabled && !mod.excluded && mod.category.empty())
                                            AppendMenuW(menu, available, ID_CTX_PACK, TT("game.ctx_pack", L"Nén lại (tiết kiệm dung lượng)", L"Pack to save space"));
                                        AppendMenuW(menu, available, ID_CTX_TEXTURE, TT("game.ctx_texture", L"Texture thay thế…", L"Alternative textures…"));
                                        if (!(allIdx < (int)st->modMetas.size() && st->modMetas[allIdx].valid) &&
                                            !PathExists(JoinPath(mod.path, L".yomi_source.json")) &&
                                            IsSourceEnabled(static_cast<int>(ModSource::GameBanana)))
                                            AppendMenuW(menu, available, ID_CTX_RELINK, TT("game.ctx_relink", L"Nhận diện lại nguồn…", L"Identify source…"));
                                    }
                                    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
                                    AppendMenuW(menu, MF_STRING | (mod.packed ? MF_GRAYED : 0), ID_CTX_MODMENU, T("settings.modmenu"));
                                    AppendMenuW(menu, MF_STRING | (st->busy ? MF_GRAYED : 0), ID_CTX_TOGGLE, T("ext.btn_toggle"));
                                    AppendMenuW(menu, MF_STRING | (st->busy ? MF_GRAYED : 0), ID_CTX_ENABLE_ONLY,
                                                TT("game.ctx_enable_only", L"Chỉ bật mod này", L"Enable Only This Mod"));
                                    AppendMenuW(menu, MF_STRING, ID_CTX_OPEN_FOLDER, T("log.open_folder"));
                                    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
                                    AppendMenuW(menu, MF_STRING | (st->busy ? MF_GRAYED : 0), ID_CTX_DELETE, T("app.delete"));
                                } else {
                                    AppendMenuW(menu, MF_STRING | (st->busy ? MF_GRAYED : 0), ID_CTX_ENABLE_SEL,
                                                TT("game.btn_enable_selected", L"Bật đã chọn", L"Enable Selected"));
                                    AppendMenuW(menu, MF_STRING | (st->busy ? MF_GRAYED : 0), ID_CTX_DISABLE_SEL,
                                                TT("game.btn_disable_selected", L"Tắt đã chọn", L"Disable Selected"));
                                    AppendMenuW(menu, MF_STRING, ID_CTX_OPEN_FOLDER, T("log.open_folder"));
                                    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
                                    AppendMenuW(menu, MF_STRING | (st->busy ? MF_GRAYED : 0), ID_CTX_DELETE,
                                                TT("game.btn_delete_selected", L"Xoá đã chọn", L"Delete Selected"));
                                }

                                POINT pt{};
                                GetCursorPos(&pt);
                                UINT cmd = TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, hwnd, nullptr);
                                DestroyMenu(menu);

                                const auto& games = Games();
                                if (cmd >= ID_CTX_EXCLUDE && cmd <= ID_CTX_RELINK && !st->busy &&
                                    st->gameIndex >= 0 && st->gameIndex < (int)games.size() &&
                                    allIdx >= 0 && allIdx < (int)st->allMods.size()) {
                                    OnModContextAction(st, cmd, games[st->gameIndex], st->allMods[allIdx]);
                                } else if (cmd == ID_CTX_MODMENU) {
                                    if (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) {
                                        ShowModMenuDialog(hwnd, games[st->gameIndex], st->allMods[allIdx]);
                                    }
                                } else if (cmd == ID_CTX_TOGGLE && !st->busy) {
                                    if (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) {
                                        ModInfo& m = st->allMods[allIdx];
                                        std::wstring err;
                                        if (SetModEnabled(games[st->gameIndex], m, !m.enabled, err)) {
                                            st->populating = true;
                                            ListView_SetCheckState(st->lvMods, hitRow, m.enabled ? TRUE : FALSE);
                                            st->populating = false;
                                            std::wstring statusCol = ModStatusText(m);
                                            ListView_SetItemText(st->lvMods, hitRow, 5, const_cast<wchar_t*>(statusCol.c_str()));
                                            if (allIdx == st->selectedAllIdx) {
                                                st->previewPath = m.preview;
                                            }
                                            int enabledCount = 0;
                                            for (const auto& mod : st->allMods) {
                                                if (mod.enabled) ++enabledCount;
                                            }
                                            SetStatus(st, FormatSummary(enabledCount, st->allMods.size()));
                                            StartCheckConflicts(st);
                                        } else {
                                            Msg(hwnd, err.empty() ? T("err.mod_toggle") : err, MB_OK | MB_ICONERROR);
                                        }
                                    }
                                } else if (cmd == ID_CTX_ENABLE_ONLY && !st->busy) {
                                    OnEnableOnlyThisMod(st, allIdx);
                                } else if (cmd == ID_CTX_ENABLE_SEL && !st->busy) {
                                    OnToggleSelectedMods(st, true);
                                } else if (cmd == ID_CTX_DISABLE_SEL && !st->busy) {
                                    OnToggleSelectedMods(st, false);
                                } else if (cmd == ID_CTX_OPEN_FOLDER) {
                                    OpenInExplorer(st->allMods[allIdx].path);
                                } else if (cmd == ID_CTX_DELETE && !st->busy) {
                                    OnDeleteSelectedMods(st);
                                }
                            }
                        }
                    }
                }
                return 0;
            }

            if (hdr->code == NM_DBLCLK) {
                NMITEMACTIVATE* pia = reinterpret_cast<NMITEMACTIVATE*>(lParam);
                if (pia->iItem >= 0) {
                    LVITEMW it{};
                    it.mask = LVIF_PARAM;
                    it.iItem = pia->iItem;
                    if (ListView_GetItem(st->lvMods, &it)) {
                        int allIdx = (int)it.lParam;
                        if (allIdx >= 0 && allIdx < (int)st->allMods.size()) {
                            OpenInExplorer(st->allMods[allIdx].path);
                        }
                    }
                }
                return 0;
            }

            if (hdr->code == LVN_KEYDOWN) {
                NMLVKEYDOWN* pkd = reinterpret_cast<NMLVKEYDOWN*>(lParam);
                if (pkd->wVKey == VK_DELETE) {
                    OnDeleteSelectedMods(st);
                }
                return 0;
            }
        } else if (hdr->idFrom == ID_LV_PAK_MODS) {
            if (hdr->code == LVN_ITEMCHANGED) {
                if (st->populatingPak) return 0;
                NMLISTVIEW* nm = reinterpret_cast<NMLISTVIEW*>(lParam);
                if (!(nm->uChanged & LVIF_STATE)) return 0;

                UINT diff = nm->uNewState ^ nm->uOldState;
                if (diff & LVIS_STATEIMAGEMASK) {
                    UINT oldImg = nm->uOldState & LVIS_STATEIMAGEMASK;
                    UINT newImg = nm->uNewState & LVIS_STATEIMAGEMASK;
                    if (oldImg != 0 && newImg != 0) {
                        int pIdx = (int)nm->lParam;
                        if (pIdx >= 0 && pIdx < (int)st->pakMods.size() &&
                            st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) {
                            bool wantEnable = (newImg == INDEXTOSTATEIMAGEMASK(2));
                            PakMod& m = st->pakMods[pIdx];
                            if (m.enabled != wantEnable) {
                                if (st->busy) {
                                    st->populatingPak = true;
                                    ListView_SetCheckState(st->lvPakMods, nm->iItem, m.enabled ? TRUE : FALSE);
                                    st->populatingPak = false;
                                    SetStatus(st, T("err.busy"));
                                } else {
                                    std::wstring err;
                                    bool ok = SetPakModEnabled(Games()[st->gameIndex], m, wantEnable, err);
                                    if (ok) {
                                        std::wstring statusCol = m.enabled ? T("game.status_on") : T("game.status_off");
                                        ListView_SetItemText(st->lvPakMods, nm->iItem, 2, const_cast<wchar_t*>(statusCol.c_str()));
                                        int enabledCount = 0;
                                        for (const auto& mod : st->pakMods) {
                                            if (mod.enabled) ++enabledCount;
                                        }
                                        SetStatus(st, FormatPakSummary(enabledCount, st->pakMods.size()));
                                    } else {
                                        st->populatingPak = true;
                                        ListView_SetCheckState(st->lvPakMods, nm->iItem, m.enabled ? TRUE : FALSE);
                                        st->populatingPak = false;
                                        Msg(hwnd, err.empty() ? T("err.mod_toggle") : err, MB_OK | MB_ICONERROR);
                                    }
                                }
                            }
                        }
                    }
                }
                return 0;
            }

            if (hdr->code == NM_DBLCLK) {
                NMITEMACTIVATE* pia = reinterpret_cast<NMITEMACTIVATE*>(lParam);
                if (pia->iItem >= 0) {
                    LVITEMW it{};
                    it.mask = LVIF_PARAM;
                    it.iItem = pia->iItem;
                    if (ListView_GetItem(st->lvPakMods, &it)) {
                        int pIdx = (int)it.lParam;
                        if (pIdx >= 0 && pIdx < (int)st->pakMods.size()) {
                            const PakMod& m = st->pakMods[pIdx];
                            if (!m.files.empty() && PathExists(m.files[0])) {
                                OpenInExplorer(m.files[0]);
                            } else if (!st->pakDir.empty()) {
                                EnsureDir(st->pakDir);
                                OpenInExplorer(st->pakDir);
                            }
                        }
                    }
                }
                return 0;
            }

            if (hdr->code == LVN_KEYDOWN) {
                NMLVKEYDOWN* pkd = reinterpret_cast<NMLVKEYDOWN*>(lParam);
                if (pkd->wVKey == VK_DELETE) {
                    OnDeleteSelectedPakMods(st);
                }
                return 0;
            }
        } else if (hdr->idFrom == ID_LV_ASSET_MODS) {
            if (hdr->code == LVN_ITEMCHANGED) {
                if (st->populatingAsset) return 0;
                NMLISTVIEW* nm = reinterpret_cast<NMLISTVIEW*>(lParam);
                if (!(nm->uChanged & LVIF_STATE)) return 0;

                UINT diff = nm->uNewState ^ nm->uOldState;
                if (diff & LVIS_SELECTED) {
                    if (nm->uNewState & LVIS_SELECTED) {
                        st->selectedAssetIdx = (int)nm->lParam;
                    } else {
                        int firstSel = ListView_GetNextItem(st->lvAssetMods, -1, LVNI_SELECTED);
                        if (firstSel == -1) {
                            st->selectedAssetIdx = -1;
                        } else {
                            LVITEMW selIt{};
                            selIt.mask = LVIF_PARAM;
                            selIt.iItem = firstSel;
                            st->selectedAssetIdx = ListView_GetItem(st->lvAssetMods, &selIt) ? (int)selIt.lParam : -1;
                        }
                    }
                    UpdatePreviewForSelection(st);
                    UpdateModSelectionButtons(st);
                }

                if (diff & LVIS_STATEIMAGEMASK) {
                    UINT oldImg = nm->uOldState & LVIS_STATEIMAGEMASK;
                    UINT newImg = nm->uNewState & LVIS_STATEIMAGEMASK;
                    if (oldImg != 0 && newImg != 0) {
                        int aIdx = (int)nm->lParam;
                        if (aIdx >= 0 && aIdx < (int)st->assetMods.size() &&
                            st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) {
                            bool wantEnable = (newImg == INDEXTOSTATEIMAGEMASK(2));
                            if (st->assetMods[aIdx].enabled != wantEnable) {
                                StartToggleAssetMod(st, aIdx, wantEnable);
                            }
                        }
                    }
                }
                return 0;
            }

            if (hdr->code == NM_RCLICK) {
                NMITEMACTIVATE* pia = reinterpret_cast<NMITEMACTIVATE*>(lParam);
                int hitRow = pia->iItem;
                if (hitRow < 0) {
                    hitRow = ListView_GetNextItem(st->lvAssetMods, -1, LVNI_SELECTED);
                }
                if (hitRow >= 0) {
                    LVITEMW it{};
                    it.mask = LVIF_PARAM;
                    it.iItem = hitRow;
                    if (ListView_GetItem(st->lvAssetMods, &it)) {
                        int aIdx = (int)it.lParam;
                        if (aIdx >= 0 && aIdx < (int)st->assetMods.size()) {
                            UINT curState = ListView_GetItemState(st->lvAssetMods, hitRow, LVIS_SELECTED);
                            if ((curState & LVIS_SELECTED) == 0) {
                                ListView_SetItemState(st->lvAssetMods, -1, 0, LVIS_SELECTED);
                                ListView_SetItemState(st->lvAssetMods, hitRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                            } else {
                                ListView_SetItemState(st->lvAssetMods, hitRow, LVIS_FOCUSED, LVIS_FOCUSED);
                            }
                            if (ListView_GetSelectedCount(st->lvAssetMods) <= 1) {
                                st->selectedAssetIdx = aIdx;
                            }
                            UpdatePreviewForSelection(st);
                            UpdateModSelectionButtons(st);

                            HMENU menu = CreatePopupMenu();
                            if (menu) {
                                AppendMenuW(menu, MF_STRING | (st->busy ? MF_GRAYED : 0), ID_CTX_TOGGLE, T("ext.btn_toggle"));
                                AppendMenuW(menu, MF_STRING, ID_CTX_OPEN_FOLDER, T("log.open_folder"));
                                AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
                                AppendMenuW(menu, MF_STRING | (st->busy ? MF_GRAYED : 0), ID_CTX_DELETE, T("app.delete"));

                                POINT pt{};
                                GetCursorPos(&pt);
                                UINT cmd = TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, hwnd, nullptr);
                                DestroyMenu(menu);

                                if (cmd == ID_CTX_TOGGLE && !st->busy) {
                                    StartToggleAssetMod(st, aIdx, !st->assetMods[aIdx].enabled);
                                } else if (cmd == ID_CTX_OPEN_FOLDER) {
                                    OpenInExplorer(st->assetMods[aIdx].path);
                                } else if (cmd == ID_CTX_DELETE && !st->busy) {
                                    OnDeleteSelectedAssetMods(st);
                                }
                            }
                        }
                    }
                }
                return 0;
            }

            if (hdr->code == NM_DBLCLK) {
                NMITEMACTIVATE* pia = reinterpret_cast<NMITEMACTIVATE*>(lParam);
                if (pia->iItem >= 0) {
                    LVITEMW it{};
                    it.mask = LVIF_PARAM;
                    it.iItem = pia->iItem;
                    if (ListView_GetItem(st->lvAssetMods, &it)) {
                        int aIdx = (int)it.lParam;
                        if (aIdx >= 0 && aIdx < (int)st->assetMods.size()) {
                            OpenInExplorer(st->assetMods[aIdx].path);
                        }
                    }
                }
                return 0;
            }

            if (hdr->code == LVN_KEYDOWN) {
                NMLVKEYDOWN* pkd = reinterpret_cast<NMLVKEYDOWN*>(lParam);
                if (pkd->wVKey == VK_DELETE) {
                    OnDeleteSelectedAssetMods(st);
                }
                return 0;
            }
        }
        break;
    }

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_GAME_RUNNING);
        if (g_gamePageHwnd == hwnd) {
            g_gamePageHwnd = nullptr;
        }
        if (st) {
            *st->alive = false;
            FreePreviewImage(st);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            delete st;
        }
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ============================================================================
// Conflicts Dialog (YomiConflictsDialog)
// ============================================================================

struct ConflictsState {
    std::vector<ModConflict> conflicts;
    bool isAsset = false;
    HWND edit = nullptr;
    HWND btnClose = nullptr;
};

struct ConflictsInit {
    std::vector<ModConflict> conflicts;
    bool isAsset = false;
};

std::wstring FormatConflictsTitle(const ConflictsState* st) {
    int count = st ? (int)st->conflicts.size() : 0;
    if (st && st->isAsset) {
        return FormatWithIntTT(
            "asset.conflicts_banner",
            L"⚠ %d xung đột tệp giữa các mod asset",
            L"⚠ %d file conflicts between asset mods",
            count);
    }
    return FormatWithInt("game.conflicts", count);
}

std::wstring FormatConflictsText(const std::vector<ModConflict>& conflicts, bool isAsset) {
    std::wstring text;
    for (size_t i = 0; i < conflicts.size(); ++i) {
        const auto& c = conflicts[i];
        if (i > 0) text += L"\r\n";
        text += isAsset
            ? FormatSafe1TT("asset.conflict_detail", L"Các mod sau cùng cung cấp tệp %s:", L"These mods provide the same file %s:", c.hash)
            : FormatSafe1("game.conflict_detail", c.hash);
        text += L"\r\n";
        for (const auto& modName : c.mods) {
            text += L"  • " + modName + L"\r\n";
        }
    }
    return text;
}

void LayoutConflictsDialog(HWND hwnd, ConflictsState* st) {
    if (!st) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int cw = (int)(rc.right - rc.left);
    int ch = (int)(rc.bottom - rc.top);
    int pad = S(14);
    int btnH = RowPreferredHeight(RowKind::Button);
    int btnW = S(104);

    int editH = std::max(S(100), ch - pad * 3 - btnH);
    MoveWindow(st->edit, pad, pad, std::max(S(120), cw - pad * 2), editH, TRUE);
    MoveWindow(st->btnClose, std::max(pad, cw - pad - btnW), pad * 2 + editH, btnW, btnH, TRUE);
}

void RefreshConflictsDialog(HWND hwnd, ConflictsState* st) {
    if (!st) return;
    std::wstring title = FormatConflictsTitle(st);
    SetWindowTextW(hwnd, title.c_str());
    SetFont(st->edit, Th().font);
    SetWindowTheme(st->edit, Th().dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
    SetWindowTextW(st->edit, FormatConflictsText(st->conflicts, st->isAsset).c_str());
    SetRowTitle(st->btnClose, T("app.close"));
    LayoutConflictsDialog(hwnd, st);
    InvalidateRect(hwnd, nullptr, TRUE);
}

LRESULT CALLBACK ConflictsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<ConflictsState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        auto* init = reinterpret_cast<ConflictsInit*>(cs->lpCreateParams);
        st = new ConflictsState();
        if (init) {
            st->conflicts = init->conflicts;
            st->isAsset = init->isAsset;
        }
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));

        st->edit = CreateEdit(hwnd, 1001, FormatConflictsText(st->conflicts, st->isAsset), true, true);
        MakeRoundedInput(st->edit);
        st->btnClose = CreateRow(hwnd, 1002, RowKind::Button, T("app.close"), L"", true);
        RefreshConflictsDialog(hwnd, st);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = S(420);
        mmi->ptMinTrackSize.y = S(280);
        return 0;
    }
    case WM_SIZE:
        LayoutConflictsDialog(hwnd, st);
        return 0;
    case WM_YOMI_THEME:
        RefreshConflictsDialog(hwnd, st);
        return 0;
    case WM_ERASEBKGND: {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(reinterpret_cast<HDC>(wParam), &rc, Th().bgBrush);
        return 1;
    }
    case WM_DRAWITEM:
        if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lParam))) return TRUE;
        break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wParam, lParam);
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == 1002 || id == IDCANCEL) {
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (HWND mw = MainWindow()) SetForegroundWindow(mw);
        if (st) {
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            delete st;
        }
        g_conflictsWnd = nullptr;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void ShowConflictsDialog(HWND owner, const std::vector<ModConflict>& conflicts, bool isAsset) {
    if (g_conflictsWnd && IsWindow(g_conflictsWnd)) {
        auto* st = reinterpret_cast<ConflictsState*>(GetWindowLongPtrW(g_conflictsWnd, GWLP_USERDATA));
        if (st) {
            st->conflicts = conflicts;
            st->isAsset = isAsset;
            RefreshConflictsDialog(g_conflictsWnd, st);
        }
        if (IsIconic(g_conflictsWnd)) ShowWindow(g_conflictsWnd, SW_RESTORE);
        ShowWindow(g_conflictsWnd, SW_SHOW);
        SetForegroundWindow(g_conflictsWnd);
        return;
    }

    ConflictsInit init{ conflicts, isAsset };
    HINSTANCE hi = g_hInst ? g_hInst : GetModuleHandleW(nullptr);
    std::wstring title = isAsset
        ? FormatWithIntTT("asset.conflicts_banner", L"⚠ %d xung đột tệp giữa các mod asset", L"⚠ %d file conflicts between asset mods", (int)conflicts.size())
        : FormatWithInt("game.conflicts", (int)conflicts.size());
    g_conflictsWnd = CreateWindowExW(
        0, kConflictsDialogClass, title.c_str(),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, S(560), S(420),
        owner, nullptr, hi, &init);
    if (g_conflictsWnd) {
        CenterOverOwner(g_conflictsWnd, owner);
        ShowWindow(g_conflictsWnd, SW_SHOW);
        UpdateWindow(g_conflictsWnd);
    }
}

// ============================================================================
// Change Key & Set Default Modal Sub-Dialogs
// ============================================================================

std::wstring Format3DmigotoKey(UINT vk) {
    switch (vk) {
    case VK_CONTROL:
    case VK_LCONTROL:
    case VK_RCONTROL:
    case VK_MENU:
    case VK_LMENU:
    case VK_RMENU:
    case VK_SHIFT:
    case VK_LSHIFT:
    case VK_RSHIFT:
    case VK_LWIN:
    case VK_RWIN:
        return L"";
    }

    std::wstring out;
    if (GetKeyState(VK_CONTROL) & 0x8000) out += L"ctrl ";
    if (GetKeyState(VK_MENU) & 0x8000)    out += L"alt ";
    if (GetKeyState(VK_SHIFT) & 0x8000)   out += L"shift ";

    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) {
        out += L"VK_";
        out.push_back((wchar_t)vk);
        return out;
    }
    if (vk >= VK_F1 && vk <= VK_F24) {
        return out + L"VK_F" + std::to_wstring(vk - VK_F1 + 1);
    }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) {
        return out + L"VK_NUMPAD" + std::to_wstring(vk - VK_NUMPAD0);
    }

    const wchar_t* named = nullptr;
    switch (vk) {
    case VK_UP:        named = L"VK_UP"; break;
    case VK_DOWN:      named = L"VK_DOWN"; break;
    case VK_LEFT:      named = L"VK_LEFT"; break;
    case VK_RIGHT:     named = L"VK_RIGHT"; break;
    case VK_SPACE:     named = L"VK_SPACE"; break;
    case VK_RETURN:    named = L"VK_RETURN"; break;
    case VK_TAB:       named = L"VK_TAB"; break;
    case VK_ESCAPE:    named = L"VK_ESCAPE"; break;
    case VK_BACK:      named = L"VK_BACK"; break;
    case VK_INSERT:    named = L"VK_INSERT"; break;
    case VK_DELETE:    named = L"VK_DELETE"; break;
    case VK_HOME:      named = L"VK_HOME"; break;
    case VK_END:       named = L"VK_END"; break;
    case VK_PRIOR:     named = L"VK_PRIOR"; break;
    case VK_NEXT:      named = L"VK_NEXT"; break;
    case VK_MULTIPLY:  named = L"VK_MULTIPLY"; break;
    case VK_ADD:       named = L"VK_ADD"; break;
    case VK_SEPARATOR: named = L"VK_SEPARATOR"; break;
    case VK_SUBTRACT:  named = L"VK_SUBTRACT"; break;
    case VK_DECIMAL:   named = L"VK_DECIMAL"; break;
    case VK_DIVIDE:    named = L"VK_DIVIDE"; break;
    case VK_CAPITAL:   named = L"VK_CAPITAL"; break;
    case VK_NUMLOCK:   named = L"VK_NUMLOCK"; break;
    case VK_SCROLL:    named = L"VK_SCROLL"; break;
    case VK_PAUSE:     named = L"VK_PAUSE"; break;
    case VK_SNAPSHOT:  named = L"VK_SNAPSHOT"; break;
    case VK_OEM_1:     named = L"VK_OEM_1"; break;
    case VK_OEM_PLUS:  named = L"VK_OEM_PLUS"; break;
    case VK_OEM_COMMA: named = L"VK_OEM_COMMA"; break;
    case VK_OEM_MINUS: named = L"VK_OEM_MINUS"; break;
    case VK_OEM_PERIOD:named = L"VK_OEM_PERIOD"; break;
    case VK_OEM_2:     named = L"VK_OEM_2"; break;
    case VK_OEM_3:     named = L"VK_OEM_3"; break;
    case VK_OEM_4:     named = L"VK_OEM_4"; break;
    case VK_OEM_5:     named = L"VK_OEM_5"; break;
    case VK_OEM_6:     named = L"VK_OEM_6"; break;
    case VK_OEM_7:     named = L"VK_OEM_7"; break;
    case VK_OEM_8:     named = L"VK_OEM_8"; break;
    case VK_OEM_102:   named = L"VK_OEM_102"; break;
    }
    if (named) return out + named;

    wchar_t hexBuf[16]{};
    swprintf(hexBuf, 16, L"VK_0x%02X", vk);
    return out + hexBuf;
}

enum ChangeKeyCtrlId {
    ID_CK_LBL = 3001,
    ID_CK_EDIT,
    ID_CK_PRESS
};

struct ChangeKeyCtx {
    std::wstring* outKey = nullptr;
    bool ok = false;
    bool done = false;
    bool listening = false;
    HWND edit = nullptr;
    HWND btnPress = nullptr;
};

LRESULT CALLBACK ChangeKeyProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    auto* ctx = reinterpret_cast<ChangeKeyCtx*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE:
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
        return 0;
    case WM_COMMAND:
        if (!ctx) break;
        if (LOWORD(wp) == ID_CK_PRESS && HIWORD(wp) == BN_CLICKED) {
            ctx->listening = !ctx->listening;
            if (ctx->listening) {
                SetRowTitle(ctx->btnPress, std::wstring(L"[ ") + T("modmenu.press_key") + L" ]");
                SetRowAccent(ctx->btnPress, Th().danger);
                SetFocus(h);
            } else {
                SetRowTitle(ctx->btnPress, T("modmenu.press_key"));
                SetRowAccent(ctx->btnPress, CLR_INVALID);
                SetFocus(ctx->edit);
            }
            return 0;
        }
        if (LOWORD(wp) == IDOK) {
            int n = GetWindowTextLengthW(ctx->edit);
            std::wstring v(n > 0 ? (size_t)n + 1 : 0, L'\0');
            if (n > 0) {
                GetWindowTextW(ctx->edit, &v[0], n + 1);
                v.resize((size_t)n);
            }
            *ctx->outKey = TrimW(v);
            ctx->ok = true;
            ctx->done = true;
            return 0;
        }
        if (LOWORD(wp) == IDCANCEL) {
            ctx->done = true;
            return 0;
        }
        break;
    case WM_CLOSE:
        if (ctx) ctx->done = true;
        return 0;
    case WM_DRAWITEM:
        if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lp))) return TRUE;
        break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wp, lp);
    case WM_ERASEBKGND: {
        RECT rc{};
        GetClientRect(h, &rc);
        FillRect(reinterpret_cast<HDC>(wp), &rc, Th().bgBrush);
        return 1;
    }
    }
    return DefWindowProcW(h, msg, wp, lp);
}

bool ShowChangeKeyDialog(HWND owner, const std::wstring& curKey, std::wstring& outKey) {
    ChangeKeyCtx ctx;
    outKey = curKey;
    ctx.outKey = &outKey;

    HINSTANCE hi = g_hInst ? g_hInst : GetModuleHandleW(nullptr);
    int W = S(440), H = S(220);
    HWND h = CreateWindowExW(
        WS_EX_DLGMODALFRAME, kChangeKeyDialogClass, T("modmenu.change_key"),
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        0, 0, W, H, owner, nullptr, hi, &ctx);
    if (!h) return false;
    CenterOverOwner(h, owner);

    RECT cr{};
    GetClientRect(h, &cr);
    int cw = cr.right;
    int pad = S(16);

    HWND lbl = CreateLabel(h, ID_CK_LBL, std::wstring(T("modmenu.col_key")) + L":");
    MoveWindow(lbl, pad, S(14), cw - pad * 2, S(20), FALSE);

    ctx.edit = CreateEdit(h, ID_CK_EDIT, curKey);
    MakeRoundedInput(ctx.edit);
    MoveWindow(ctx.edit, pad, S(40), cw - pad * 2, S(28), FALSE);

    int btnH = RowPreferredHeight(RowKind::Button);
    ctx.btnPress = CreateRow(h, ID_CK_PRESS, RowKind::Button, T("modmenu.press_key"));
    MoveWindow(ctx.btnPress, pad, S(78), cw - pad * 2, btnH, FALSE);

    HWND ok = CreateRow(h, IDOK, RowKind::Button, T("app.ok"), L"", true);
    HWND cancel = CreateRow(h, IDCANCEL, RowKind::Button, T("app.cancel"));
    int btnW = S(100);
    MoveWindow(ok, cw - pad - btnW * 2 - S(8), cr.bottom - pad - btnH, btnW, btnH, FALSE);
    MoveWindow(cancel, cw - pad - btnW, cr.bottom - pad - btnH, btnW, btnH, FALSE);

    if (owner) EnableWindow(owner, FALSE);
    ShowWindow(h, SW_SHOW);
    SetFocus(ctx.edit);
    SendMessageW(ctx.edit, EM_SETSEL, 0, -1);

    MSG m{};
    while (!ctx.done && GetMessageW(&m, nullptr, 0, 0)) {
        if (ctx.listening && (m.message == WM_KEYDOWN || m.message == WM_SYSKEYDOWN)) {
            std::wstring keyStr = Format3DmigotoKey((UINT)m.wParam);
            if (!keyStr.empty()) {
                SetWindowTextW(ctx.edit, keyStr.c_str());
                ctx.listening = false;
                SetRowTitle(ctx.btnPress, T("modmenu.press_key"));
                SetRowAccent(ctx.btnPress, CLR_INVALID);
                SetFocus(ctx.edit);
                SendMessageW(ctx.edit, EM_SETSEL, 0, -1);
            }
            continue;
        }
        if (ctx.listening && (m.message == WM_CHAR || m.message == WM_SYSCHAR ||
                              m.message == WM_DEADCHAR || m.message == WM_SYSDEADCHAR)) {
            continue;
        }
        if (ctx.listening && m.message == WM_SYSCOMMAND && (m.wParam & 0xFFF0) == SC_KEYMENU) {
            continue;
        }
        if (!ctx.listening && m.message == WM_KEYDOWN && m.wParam == VK_RETURN && (m.hwnd == h || IsChild(h, m.hwnd))) {
            SendMessageW(h, WM_COMMAND, IDOK, 0);
            continue;
        }
        if (!ctx.listening && m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE && (m.hwnd == h || IsChild(h, m.hwnd))) {
            SendMessageW(h, WM_COMMAND, IDCANCEL, 0);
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
    return ctx.ok;
}

enum SetDefaultCtrlId {
    ID_SD_LBL = 3101,
    ID_SD_CMB
};

struct SetDefaultCtx {
    std::wstring* outDefault = nullptr;
    bool ok = false;
    bool done = false;
    HWND cmb = nullptr;
};

LRESULT CALLBACK SetDefaultProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    auto* ctx = reinterpret_cast<SetDefaultCtx*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE:
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
        return 0;
    case WM_COMMAND:
        if (!ctx) break;
        if (LOWORD(wp) == IDOK) {
            LRESULT sel = SendMessageW(ctx->cmb, CB_GETCURSEL, 0, 0);
            if (sel != CB_ERR) {
                LRESULT len = SendMessageW(ctx->cmb, CB_GETLBTEXTLEN, (WPARAM)sel, 0);
                if (len != CB_ERR && len > 0) {
                    std::wstring buf((size_t)len + 1, L'\0');
                    SendMessageW(ctx->cmb, CB_GETLBTEXT, (WPARAM)sel, (LPARAM)&buf[0]);
                    buf.resize((size_t)len);
                    *ctx->outDefault = std::move(buf);
                    ctx->ok = true;
                }
            }
            ctx->done = true;
            return 0;
        }
        if (LOWORD(wp) == IDCANCEL) {
            ctx->done = true;
            return 0;
        }
        break;
    case WM_CLOSE:
        if (ctx) ctx->done = true;
        return 0;
    case WM_DRAWITEM:
        if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lp))) return TRUE;
        break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wp, lp);
    case WM_ERASEBKGND: {
        RECT rc{};
        GetClientRect(h, &rc);
        FillRect(reinterpret_cast<HDC>(wp), &rc, Th().bgBrush);
        return 1;
    }
    }
    return DefWindowProcW(h, msg, wp, lp);
}

bool ShowSetDefaultDialog(HWND owner, const std::wstring& varName, const std::wstring& valuesCsv,
                          const std::wstring& curDefault, std::wstring& outDefault) {
    std::vector<std::wstring> rawVals = SplitCommaValues(valuesCsv);
    std::vector<std::wstring> vals;
    vals.reserve(rawVals.size() + 1);
    for (const auto& v : rawVals) {
        bool dup = false;
        for (const auto& ex : vals) {
            if (IEquals(ex, v)) { dup = true; break; }
        }
        if (!dup) vals.push_back(v);
    }
    std::wstring trimmedDef = TrimW(curDefault);
    if (!trimmedDef.empty()) {
        bool foundDef = false;
        for (const auto& ex : vals) {
            if (IEquals(ex, trimmedDef)) { foundDef = true; break; }
        }
        if (!foundDef) {
            vals.insert(vals.begin(), trimmedDef);
        }
    }
    if (vals.empty()) return false;

    SetDefaultCtx ctx;
    outDefault = trimmedDef;
    ctx.outDefault = &outDefault;

    HINSTANCE hi = g_hInst ? g_hInst : GetModuleHandleW(nullptr);
    int W = S(380), H = S(180);
    HWND h = CreateWindowExW(
        WS_EX_DLGMODALFRAME, kSetDefaultDialogClass, T("modmenu.set_default"),
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        0, 0, W, H, owner, nullptr, hi, &ctx);
    if (!h) return false;
    CenterOverOwner(h, owner);

    RECT cr{};
    GetClientRect(h, &cr);
    int cw = cr.right;
    int pad = S(16);

    std::wstring lblText = std::wstring(T("modmenu.col_default"));
    if (!varName.empty()) lblText += L" (" + varName + L")";
    lblText += L":";
    HWND lbl = CreateLabel(h, ID_SD_LBL, lblText);
    MoveWindow(lbl, pad, S(14), cw - pad * 2, S(20), FALSE);

    ctx.cmb = CreateWindowExW(
        0, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
        pad, S(42), cw - pad * 2, S(200), h, (HMENU)(INT_PTR)ID_SD_CMB, hi, nullptr);
    SetFont(ctx.cmb, Th().font);
    MakeRoundedInput(ctx.cmb);

    int selIdx = 0;
    for (int i = 0; i < (int)vals.size(); ++i) {
        SendMessageW(ctx.cmb, CB_ADDSTRING, 0, (LPARAM)vals[i].c_str());
        if (!trimmedDef.empty() && IEquals(vals[i], trimmedDef)) {
            selIdx = i;
        }
    }
    SendMessageW(ctx.cmb, CB_SETCURSEL, (WPARAM)selIdx, 0);

    int btnH = RowPreferredHeight(RowKind::Button);
    int btnW = S(100);
    HWND ok = CreateRow(h, IDOK, RowKind::Button, T("app.ok"), L"", true);
    HWND cancel = CreateRow(h, IDCANCEL, RowKind::Button, T("app.cancel"));
    MoveWindow(ok, cw - pad - btnW * 2 - S(8), cr.bottom - pad - btnH, btnW, btnH, FALSE);
    MoveWindow(cancel, cw - pad - btnW, cr.bottom - pad - btnH, btnW, btnH, FALSE);

    if (owner) EnableWindow(owner, FALSE);
    ShowWindow(h, SW_SHOW);
    SetFocus(ctx.cmb);

    MSG m{};
    while (!ctx.done && GetMessageW(&m, nullptr, 0, 0)) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_RETURN && (m.hwnd == h || IsChild(h, m.hwnd))) {
            SendMessageW(h, WM_COMMAND, IDOK, 0);
            continue;
        }
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE && (m.hwnd == h || IsChild(h, m.hwnd))) {
            SendMessageW(h, WM_COMMAND, IDCANCEL, 0);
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
    return ctx.ok;
}

// ============================================================================
// Mod Menu Dialog (YomiModMenuDialog)
// ============================================================================

enum ModMenuCtrlId {
    ID_MM_LBL_MOD = 3201,
    ID_MM_LV,
    ID_MM_BTN_KEY,
    ID_MM_BTN_DEFAULT,
    ID_MM_BTN_RESTORE,
    ID_MM_BTN_HASHFIX,
    ID_MM_BTN_CLEANUP,
    ID_MM_BTN_CLOSE,
    ID_MM_LBL_STATUS
};

struct ModMenuInit {
    GameDef game;
    ModInfo mod;
};

struct ModMenuState {
    GameDef game{};
    ModInfo mod{};
    std::vector<ModKeyBind> binds;
    int feedbackKind = 0; // 0 = none, 1 = saved, 2 = restored
    HWND lblMod = nullptr;
    HWND lv = nullptr;
    HWND btnKey = nullptr;
    HWND btnDefault = nullptr;
    HWND btnRestore = nullptr;
    HWND btnHashFix = nullptr;
    HWND btnCleanup = nullptr;
    HWND btnClose = nullptr;
    HWND lblStatus = nullptr;
};

int SelectedModMenuIndex(ModMenuState* st) {
    if (!st || !st->lv) return -1;
    int row = ListView_GetNextItem(st->lv, -1, LVNI_SELECTED);
    if (row < 0) return -1;
    LVITEMW it{};
    it.mask = LVIF_PARAM;
    it.iItem = row;
    if (!ListView_GetItem(st->lv, &it)) return -1;
    int idx = (int)it.lParam;
    if (idx < 0 || idx >= (int)st->binds.size()) return -1;
    return idx;
}

void UpdateModMenuButtons(ModMenuState* st) {
    if (!st) return;
    int idx = SelectedModMenuIndex(st);
    bool hasSel = (!st->binds.empty() && idx >= 0 && idx < (int)st->binds.size());
    SetRowEnabled(st->btnKey, hasSel);
    bool canDef = hasSel && !st->binds[idx].varName.empty() && !SplitCommaValues(st->binds[idx].values).empty();
    SetRowEnabled(st->btnDefault, canDef);
    SetRowEnabled(st->btnRestore, true);
}

void SetupModMenuColumns(HWND lv) {
    const char* keys[5] = {
        "modmenu.col_section",
        "modmenu.col_key",
        "modmenu.col_type",
        "modmenu.col_values",
        "modmenu.col_default"
    };
    int widths[5] = { S(150), S(130), S(90), S(200), S(110) };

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

void PopulateModMenuList(ModMenuState* st) {
    if (!st || !st->lv) return;
    std::wstring prevIni, prevSec;
    int prevIdx = SelectedModMenuIndex(st);
    if (prevIdx >= 0) {
        prevIni = st->binds[prevIdx].iniPath;
        prevSec = st->binds[prevIdx].section;
    }

    st->binds = ReadModKeyBinds(st->mod);

    SendMessageW(st->lv, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(st->lv);

    int restoreRow = -1;
    for (int i = 0; i < (int)st->binds.size(); ++i) {
        const auto& b = st->binds[i];
        LVITEMW it{};
        it.mask = LVIF_TEXT | LVIF_PARAM;
        it.iItem = i;
        it.pszText = const_cast<wchar_t*>(b.section.c_str());
        it.lParam = (LPARAM)i;
        int row = ListView_InsertItem(st->lv, &it);
        if (row >= 0) {
            ListView_SetItemText(st->lv, row, 1, const_cast<wchar_t*>(b.key.c_str()));
            ListView_SetItemText(st->lv, row, 2, const_cast<wchar_t*>(b.type.c_str()));
            ListView_SetItemText(st->lv, row, 3, const_cast<wchar_t*>(b.values.c_str()));
            ListView_SetItemText(st->lv, row, 4, const_cast<wchar_t*>(b.defaultValue.c_str()));
            if (!prevSec.empty() && IEquals(b.iniPath, prevIni) && IEquals(b.section, prevSec)) {
                restoreRow = row;
            }
        }
    }

    if (restoreRow < 0 && !st->binds.empty()) restoreRow = 0;
    if (restoreRow >= 0) {
        ListView_SetItemState(st->lv, restoreRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }

    SendMessageW(st->lv, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->lv, nullptr, TRUE);

    if (st->binds.empty()) {
        st->feedbackKind = 0;
        SetWindowTextW(st->lblStatus, T("modmenu.none"));
    } else if (st->feedbackKind == 0) {
        SetWindowTextW(st->lblStatus, T("app.ready"));
    }
    UpdateModMenuButtons(st);
}

void LayoutModMenuDialog(HWND hwnd, ModMenuState* st) {
    if (!st) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int cw = (int)(rc.right - rc.left);
    int ch = (int)(rc.bottom - rc.top);
    int pad = S(14);
    int gap = S(8);
    int lblH = S(22);
    int btnH = RowPreferredHeight(RowKind::Button);
    int statusH = S(20);

    MoveWindow(st->lblMod, pad, pad, std::max(S(160), cw - pad * 2), lblH, TRUE);

    HDC hdc = GetDC(hwnd);
    HFONT btnFont = Th().fontBold ? Th().fontBold : Th().font;
    std::pair<HWND, int> btns[] = {
        { st->btnKey,     MeasureButtonWidth(hdc, btnFont, T("modmenu.change_key"),  S(105), S(24)) },
        { st->btnDefault, MeasureButtonWidth(hdc, btnFont, T("modmenu.set_default"), S(105), S(24)) },
        { st->btnRestore, MeasureButtonWidth(hdc, btnFont, T("modmenu.restore"),     S(125), S(24)) },
        { st->btnHashFix, MeasureButtonWidth(hdc, btnFont, TT("hashfix.btn", L"Sửa skin sau cập nhật game", L"Fix skin after game update"), S(150), S(24)) },
        { st->btnCleanup, MeasureButtonWidth(hdc, btnFont, TT("cleanup.btn", L"Dọn & kiểm tra mod", L"Clean & check mods"), S(130), S(24)) },
        { st->btnClose,   MeasureButtonWidth(hdc, btnFont, T("app.close"),           S(84),  S(24)) }
    };
    ReleaseDC(hwnd, hdc);

    int maxRight = std::max(pad + S(200), cw - pad);
    int btnRows = 1;
    {
        int rx = pad;
        for (const auto& b : btns) {
            if (rx > pad && rx + b.second > maxRight) {
                ++btnRows;
                rx = pad;
            }
            rx += b.second + gap;
        }
    }
    int btnBlockH = btnRows * btnH + (btnRows - 1) * S(6);

    int lvTop = pad + lblH + S(8);
    int lvW = std::max(S(200), cw - pad * 2);
    int lvH = std::max(S(110), ch - lvTop - pad * 2 - btnBlockH - statusH - S(8));
    MoveWindow(st->lv, pad, lvTop, lvW, lvH, TRUE);

    int c0 = S(150), c1 = S(130), c2 = S(85), c4 = S(110);
    int c3 = std::max(S(140), lvW - c0 - c1 - c2 - c4 - S(24));
    ListView_SetColumnWidth(st->lv, 0, c0);
    ListView_SetColumnWidth(st->lv, 1, c1);
    ListView_SetColumnWidth(st->lv, 2, c2);
    ListView_SetColumnWidth(st->lv, 3, c3);
    ListView_SetColumnWidth(st->lv, 4, c4);

    int by = lvTop + lvH + S(10);
    int x = pad;
    for (int i = 0; i < 6; ++i) {
        int bw = btns[i].second;
        if (x > pad && x + bw > maxRight) {
            x = pad;
            by += btnH + S(6);
        }
        if (i == 5 && x == pad && bw < maxRight - pad) {
            MoveWindow(btns[i].first, maxRight - bw, by, bw, btnH, TRUE);
        } else {
            MoveWindow(btns[i].first, x, by, bw, btnH, TRUE);
        }
        x += bw + gap;
    }

    int sy = by + btnH + S(8);
    MoveWindow(st->lblStatus, pad, sy, std::max(S(160), cw - pad * 2), statusH, TRUE);
}

void RefreshModMenuTheme(HWND hwnd, ModMenuState* st) {
    if (!st) return;
    SetWindowTextW(hwnd, T("modmenu.title"));
    SetFont(st->lblMod, Th().fontBold);
    std::wstring modLabel = st->mod.displayName;
    if (!st->mod.category.empty()) {
        modLabel += L"  (" + st->mod.category + L")";
    }
    SetWindowTextW(st->lblMod, modLabel.c_str());

    SetRowTitle(st->btnKey,     T("modmenu.change_key"));
    SetRowTitle(st->btnDefault, T("modmenu.set_default"));
    SetRowTitle(st->btnRestore, T("modmenu.restore"));
    SetRowTitle(st->btnHashFix, TT("hashfix.btn", L"Sửa skin sau cập nhật game", L"Fix skin after game update"));
    SetRowTitle(st->btnCleanup, TT("cleanup.btn", L"Dọn & kiểm tra mod", L"Clean & check mods"));
    SetRowTitle(st->btnClose,   T("app.close"));
    SetFont(st->lblStatus, Th().fontSmall);

    if (st->binds.empty()) {
        SetWindowTextW(st->lblStatus, T("modmenu.none"));
    } else if (st->feedbackKind == 2) {
        SetWindowTextW(st->lblStatus, T("modmenu.restored"));
    } else if (st->feedbackKind == 1) {
        SetWindowTextW(st->lblStatus, T("modmenu.saved"));
    } else {
        SetWindowTextW(st->lblStatus, T("app.ready"));
    }

    ThemeListView(st->lv);
    SetupModMenuColumns(st->lv);
    LayoutModMenuDialog(hwnd, st);
    InvalidateRect(hwnd, nullptr, TRUE);
}

void OnModMenuSaved(ModMenuState* st, bool restored = false) {
    st->feedbackKind = restored ? 2 : 1;
    PopulateModMenuList(st);
    SetWindowTextW(st->lblStatus, T(restored ? "modmenu.restored" : "modmenu.saved"));
    InvalidateRect(st->lblStatus, nullptr, TRUE);
    NotifyGamePageRefresh();
    if (Cfg().modAutoReload && IsGameRunning(st->game)) {
        GameDef gCopy = st->game;
        std::thread([gCopy]() {
            SendReloadKey(gCopy);
        }).detach();
    }
}

void OnModMenuChangeKey(HWND hwnd, ModMenuState* st) {
    int idx = SelectedModMenuIndex(st);
    if (idx < 0 || idx >= (int)st->binds.size()) return;
    ModKeyBind b = st->binds[idx];
    std::wstring newKey;
    if (!ShowChangeKeyDialog(hwnd, b.key, newKey)) return;

    std::wstring err;
    if (WriteModKeyBind(b, newKey, L"", err)) {
        OnModMenuSaved(st);
    } else {
        Msg(hwnd, err.empty() ? T("modmenu.bad_key") : err, MB_OK | MB_ICONERROR);
    }
}

void OnModMenuSetDefault(HWND hwnd, ModMenuState* st) {
    int idx = SelectedModMenuIndex(st);
    if (idx < 0 || idx >= (int)st->binds.size()) return;
    ModKeyBind b = st->binds[idx];
    std::wstring newDefault;
    if (!ShowSetDefaultDialog(hwnd, b.varName, b.values, b.defaultValue, newDefault)) return;

    std::wstring err;
    if (WriteModKeyBind(b, L"", newDefault, err)) {
        OnModMenuSaved(st);
    } else {
        Msg(hwnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
    }
}

void OnModMenuRestore(HWND hwnd, ModMenuState* st) {
    std::wstring err;
    if (RestoreModIniBackup(st->mod, err)) {
        OnModMenuSaved(st, true);
    } else {
        Msg(hwnd, err.empty() ? T("err.not_found") : err, MB_OK | MB_ICONWARNING);
    }
}

LRESULT CALLBACK ModMenuWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<ModMenuState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        auto* init = reinterpret_cast<ModMenuInit*>(cs->lpCreateParams);
        st = new ModMenuState();
        if (init) {
            st->game = init->game;
            st->mod = init->mod;
        }
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));

        st->lblMod     = CreateLabel(hwnd, ID_MM_LBL_MOD, L"", Th().fontBold);
        st->lv         = CreateListView(hwnd, ID_MM_LV, false);
        st->btnKey     = CreateRow(hwnd, ID_MM_BTN_KEY,     RowKind::Button, T("modmenu.change_key"), L"", true);
        st->btnDefault = CreateRow(hwnd, ID_MM_BTN_DEFAULT, RowKind::Button, T("modmenu.set_default"));
        st->btnRestore = CreateRow(hwnd, ID_MM_BTN_RESTORE, RowKind::Button, T("modmenu.restore"));
        st->btnHashFix = CreateRow(hwnd, ID_MM_BTN_HASHFIX, RowKind::Button, TT("hashfix.btn", L"Sửa skin sau cập nhật game", L"Fix skin after game update"));
        st->btnCleanup = CreateRow(hwnd, ID_MM_BTN_CLEANUP, RowKind::Button, TT("cleanup.btn", L"Dọn & kiểm tra mod", L"Clean & check mods"));
        st->btnClose   = CreateRow(hwnd, ID_MM_BTN_CLOSE,   RowKind::Button, T("app.close"));
        st->lblStatus  = CreateLabel(hwnd, ID_MM_LBL_STATUS, T("app.ready"), Th().fontSmall);

        SetupModMenuColumns(st->lv);
        RefreshModMenuTheme(hwnd, st);
        PopulateModMenuList(st);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = S(640);
        mmi->ptMinTrackSize.y = S(360);
        return 0;
    }
    case WM_SIZE:
        LayoutModMenuDialog(hwnd, st);
        return 0;
    case WM_YOMI_THEME:
        RefreshModMenuTheme(hwnd, st);
        return 0;
    case WM_ERASEBKGND: {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(reinterpret_cast<HDC>(wParam), &rc, Th().bgBrush);
        return 1;
    }
    case WM_DRAWITEM:
        if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lParam))) return TRUE;
        break;
    case WM_CTLCOLORSTATIC:
        if (st && (HWND)lParam == st->lblStatus) {
            COLORREF col = st->binds.empty() ? Th().danger : (st->feedbackKind != 0 ? Th().success : Th().subtext);
            SetTextColor((HDC)wParam, col);
            SetBkColor((HDC)wParam, Th().bg);
            SetBkMode((HDC)wParam, TRANSPARENT);
            return (LRESULT)Th().bgBrush;
        }
        return HandleCtlColor(msg, wParam, lParam);
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wParam, lParam);
    case WM_NOTIFY: {
        if (!st) break;
        auto* hdr = reinterpret_cast<LPNMHDR>(lParam);
        if (hdr && hdr->idFrom == ID_MM_LV) {
            if (hdr->code == LVN_ITEMCHANGED) {
                UpdateModMenuButtons(st);
                return 0;
            }
            if (hdr->code == NM_DBLCLK) {
                OnModMenuChangeKey(hwnd, st);
                return 0;
            }
        }
        break;
    }
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_COMMAND: {
        if (!st) break;
        int id = LOWORD(wParam);
        if (id != IDCANCEL && HIWORD(wParam) != BN_CLICKED && HIWORD(wParam) != 0) break;
        switch (id) {
        case ID_MM_BTN_KEY:
            OnModMenuChangeKey(hwnd, st);
            return 0;
        case ID_MM_BTN_DEFAULT:
            OnModMenuSetDefault(hwnd, st);
            return 0;
        case ID_MM_BTN_RESTORE:
            OnModMenuRestore(hwnd, st);
            return 0;
        case ID_MM_BTN_HASHFIX: {
            std::vector<ModInfo> singleList = { st->mod };
            ShowHashFixDialog(hwnd, st->game, singleList, 0);
            return 0;
        }
        case ID_MM_BTN_CLEANUP:
            ShowCleanupDialog(hwnd, st->game);
            return 0;
        case ID_MM_BTN_CLOSE:
        case IDCANCEL:
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (HWND mw = MainWindow()) SetForegroundWindow(mw);
        if (st) {
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            delete st;
        }
        g_modMenuWnd = nullptr;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void ShowModMenuDialog(HWND owner, const GameDef& g, const ModInfo& m) {
    if (g_modMenuWnd && IsWindow(g_modMenuWnd)) {
        auto* st = reinterpret_cast<ModMenuState*>(GetWindowLongPtrW(g_modMenuWnd, GWLP_USERDATA));
        if (st) {
            st->game = g;
            st->mod = m;
            st->feedbackKind = 0;
            RefreshModMenuTheme(g_modMenuWnd, st);
            PopulateModMenuList(st);
        }
        if (IsIconic(g_modMenuWnd)) ShowWindow(g_modMenuWnd, SW_RESTORE);
        ShowWindow(g_modMenuWnd, SW_SHOW);
        SetForegroundWindow(g_modMenuWnd);
        return;
    }

    ModMenuInit init{ g, m };
    HINSTANCE hi = g_hInst ? g_hInst : GetModuleHandleW(nullptr);
    g_modMenuWnd = CreateWindowExW(
        0, kModMenuDialogClass, T("modmenu.title"),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, S(760), S(480),
        owner, nullptr, hi, &init);
    if (g_modMenuWnd) {
        CenterOverOwner(g_modMenuWnd, owner);
        ShowWindow(g_modMenuWnd, SW_SHOW);
        UpdateWindow(g_modMenuWnd);
    }
}

// ============================================================================
// Hash Fix Dialog (YomiHashFixDialog) — "Sửa skin sau cập nhật game"
// ============================================================================

enum HashFixCtrlId {
    ID_HF_LBL_MOD = 3301,
    ID_HF_CMB_MOD,
    ID_HF_BTN_MANIFEST,
    ID_HF_BTN_FILE,
    ID_HF_LBL_SOURCE,
    ID_HF_EDIT_PREVIEW,
    ID_HF_BTN_APPLY,
    ID_HF_BTN_CLOSE,
    ID_HF_LBL_STATUS
};

struct HashFixInit {
    GameDef game;
    std::vector<ModInfo> mods;
    int initialModIdx = -1;
};

struct HashFixState {
    GameDef game{};
    std::vector<ModInfo> mods;
    std::vector<HashFix> fixes;
    std::wstring fixSourceName;
    int selectedModIdx = -1;
    int matchCount = 0;
    bool appliedOnce = false;
    int lastAppliedCount = 0;

    HWND lblMod = nullptr;
    HWND cmbMod = nullptr;
    HWND btnManifest = nullptr;
    HWND btnLoadFile = nullptr;
    HWND lblSource = nullptr;
    HWND editPreview = nullptr;
    HWND btnApply = nullptr;
    HWND btnClose = nullptr;
    HWND lblStatus = nullptr;
};

void CollectModIniForPreview(const std::wstring& rootDir, const std::wstring& relPrefix, int depth,
                             std::vector<std::pair<std::wstring, std::wstring>>& out) {
    if (depth > 5) return;
    std::wstring curDir = relPrefix.empty() ? rootDir : JoinPath(rootDir, relPrefix);
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(curDir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if (fd.cFileName[0] == L'.') continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) continue;
        std::wstring name = fd.cFileName;
        std::wstring rel = relPrefix.empty() ? name : (relPrefix + L"\\" + name);
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            CollectModIniForPreview(rootDir, rel, depth + 1, out);
        } else if (EndsWithInsensitive(name, L".ini") && !IStartsWith(name, L"DISABLED") && !IEquals(name, L"desktop.ini")) {
            out.emplace_back(JoinPath(curDir, name), rel);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

void ComputeHashFixPreview(const ModInfo& m, const std::vector<HashFix>& fixes, int& outCount, std::wstring& outText) {
    outCount = 0;
    outText.clear();
    if (m.path.empty() || !IsDir(m.path) || fixes.empty()) return;

    std::map<std::wstring, HashFix> fixMap;
    for (const auto& f : fixes) {
        std::wstring oldH = TrimW(f.oldHash);
        std::wstring newH = TrimW(f.newHash);
        if (oldH.empty() || newH.empty() || IEquals(oldH, newH)) continue;
        fixMap[ToLowerW(oldH)] = HashFix{ oldH, newH, TrimW(f.note) };
    }
    if (fixMap.empty()) return;

    std::vector<std::pair<std::wstring, std::wstring>> iniFiles;
    CollectModIniForPreview(m.path, L"", 0, iniFiles);

    std::vector<std::wstring> linesOut;
    for (const auto& ini : iniFiles) {
        std::wstring text;
        if (!ReadTextFile(ini.first, text)) continue;
        size_t pos = 0;
        int lineNo = 0;
        while (pos < text.size()) {
            size_t nl = text.find(L'\n', pos);
            std::wstring line = (nl == std::wstring::npos) ? text.substr(pos) : text.substr(pos, nl - pos);
            pos = (nl == std::wstring::npos) ? text.size() : (nl + 1);
            ++lineNo;
            size_t semi = line.find(L';');
            std::wstring active = TrimW((semi == std::wstring::npos) ? line : line.substr(0, semi));
            if (active.empty()) continue;
            size_t eq = active.find(L'=');
            if (eq == std::wstring::npos) continue;
            std::wstring lhs = TrimW(active.substr(0, eq));
            if (!IEquals(lhs, L"hash")) continue;
            std::wstring rhs = TrimW(active.substr(eq + 1));
            auto it = fixMap.find(ToLowerW(rhs));
            if (it == fixMap.end() || IEquals(rhs, it->second.newHash)) continue;
            ++outCount;
            if (linesOut.size() < 200) {
                std::wstring entry = ini.second + L":" + std::to_wstring(lineNo) + L"  " + rhs + L" -> " + it->second.newHash;
                if (!it->second.note.empty()) {
                    entry += L"  (" + it->second.note + L")";
                }
                linesOut.push_back(std::move(entry));
            }
        }
    }

    if (outCount == 0) {
        outText = TT("hashfix.no_matches",
                     L"Không có dòng hash = <old> nào trong mod khớp với bảng sửa hiện tại.",
                     L"No hash = <old> lines in this mod match the loaded fix table.");
    } else {
        outText = FormatWithIntTT(
            "hashfix.preview_count",
            L"Số dòng hash sẽ đổi: %d",
            L"Hash lines to update: %d",
            outCount) + L"\r\n\r\n";
        for (const auto& ln : linesOut) {
            outText += ln + L"\r\n";
        }
        if (outCount > (int)linesOut.size()) {
            outText += L"... (+" + std::to_wstring(outCount - (int)linesOut.size()) + L")\r\n";
        }
    }
}

void RefreshHashFixPreview(HashFixState* st) {
    if (!st) return;
    std::wstring srcTxt;
    if (st->fixes.empty()) {
        srcTxt = TT("hashfix.no_table",
                    L"Chưa có bảng sửa hash (Extension chưa có hashFixes hoặc chưa nạp tệp .txt/.csv).",
                    L"No hash fix table loaded (extension has no hashFixes or no .txt/.csv loaded).");
    } else {
        srcTxt = st->fixSourceName + L" — " +
                 FormatWithIntTT("hashfix.rule_count", L"%d quy tắc", L"%d rule(s)", (int)st->fixes.size());
    }
    SetWindowTextW(st->lblSource, srcTxt.c_str());

    st->matchCount = 0;
    std::wstring previewTxt;
    if (st->mods.empty() || st->selectedModIdx < 0 || st->selectedModIdx >= (int)st->mods.size()) {
        previewTxt = TT("hashfix.no_mod", L"Chưa có mod nào để sửa.", L"No mods available to fix.");
    } else if (st->fixes.empty()) {
        previewTxt = srcTxt;
    } else {
        ComputeHashFixPreview(st->mods[st->selectedModIdx], st->fixes, st->matchCount, previewTxt);
    }

    SetWindowTextW(st->editPreview, previewTxt.c_str());
    SetRowEnabled(st->btnApply, st->matchCount > 0 && st->selectedModIdx >= 0 && st->selectedModIdx < (int)st->mods.size());
    if (!st->appliedOnce) {
        std::wstring statusTxt = FormatWithIntTT(
            "hashfix.preview_count",
            L"Số dòng hash sẽ đổi: %d",
            L"Hash lines to update: %d",
            st->matchCount);
        SetWindowTextW(st->lblStatus, statusTxt.c_str());
    }
}

void LayoutHashFixDialog(HWND hwnd, HashFixState* st) {
    if (!st) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int cw = (int)(rc.right - rc.left);
    int ch = (int)(rc.bottom - rc.top);
    int pad = S(14);
    int gap = S(8);
    int btnH = RowPreferredHeight(RowKind::Button);
    int cmbH = S(26);
    int statusH = S(20);

    HDC hdc = GetDC(hwnd);
    HFONT btnFont = Th().fontBold ? Th().fontBold : Th().font;
    HFONT uiFont = Th().font;
    int lblModW = MeasureButtonWidth(hdc, uiFont, std::wstring(T("game.col_name")) + L":", S(70), S(8));
    int wMan = MeasureButtonWidth(hdc, btnFont, TT("hashfix.use_manifest", L"Dùng bảng của Extension", L"Use Extension Table"), S(150), S(24));
    int wFile = MeasureButtonWidth(hdc, btnFont, TT("hashfix.load_file", L"Nạp tệp .txt / .csv…", L"Load .txt / .csv…"), S(140), S(24));
    int wApply = MeasureButtonWidth(hdc, btnFont, T("app.apply"), S(96), S(24));
    int wClose = MeasureButtonWidth(hdc, btnFont, T("app.close"), S(86), S(24));
    ReleaseDC(hwnd, hdc);

    int y = pad;
    MoveWindow(st->lblMod, pad, y + (cmbH - S(18)) / 2, lblModW, S(18), TRUE);
    int cmbX = pad + lblModW + gap;
    MoveWindow(st->cmbMod, cmbX, y, std::max(S(140), cw - pad - cmbX), S(220), TRUE);
    y += cmbH + S(10);

    MoveWindow(st->btnManifest, pad, y, wMan, btnH, TRUE);
    int fx = pad + wMan + gap;
    if (fx + wFile > cw - pad) {
        y += btnH + S(6);
        fx = pad;
    }
    MoveWindow(st->btnLoadFile, fx, y, wFile, btnH, TRUE);
    y += btnH + S(8);

    MoveWindow(st->lblSource, pad, y, std::max(S(140), cw - pad * 2), S(20), TRUE);
    y += S(20) + S(8);

    int botArea = btnH + statusH + S(18) + pad;
    int editH = std::max(S(120), ch - y - botArea);
    MoveWindow(st->editPreview, pad, y, std::max(S(180), cw - pad * 2), editH, TRUE);
    y += editH + S(10);

    MoveWindow(st->btnApply, pad, y, wApply, btnH, TRUE);
    MoveWindow(st->btnClose, std::max(pad + wApply + gap, cw - pad - wClose), y, wClose, btnH, TRUE);
    y += btnH + S(8);

    MoveWindow(st->lblStatus, pad, y, std::max(S(160), cw - pad * 2), statusH, TRUE);
}

void RefreshHashFixTheme(HWND hwnd, HashFixState* st) {
    if (!st) return;
    SetWindowTextW(hwnd, TT("hashfix.title", L"Sửa skin sau cập nhật game (Hash Fix)", L"Fix Skin After Game Update (Hash Fix)"));
    SetFont(st->lblMod, Th().font);
    SetFont(st->cmbMod, Th().font);
    SetFont(st->lblSource, Th().fontSmall);
    SetFont(st->editPreview, Th().font);
    SetFont(st->lblStatus, Th().fontSmall);
    SetWindowTheme(st->editPreview, Th().dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);

    SetWindowTextW(st->lblMod, (std::wstring(T("game.col_name")) + L":").c_str());
    SetRowTitle(st->btnManifest, TT("hashfix.use_manifest", L"Dùng bảng của Extension", L"Use Extension Table"));
    SetRowTitle(st->btnLoadFile, TT("hashfix.load_file", L"Nạp tệp .txt / .csv…", L"Load .txt / .csv…"));
    SetRowTitle(st->btnApply, T("app.apply"));
    SetRowTitle(st->btnClose, T("app.close"));
    RefreshHashFixPreview(st);
    LayoutHashFixDialog(hwnd, st);
    InvalidateRect(hwnd, nullptr, TRUE);
}

LRESULT CALLBACK HashFixWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<HashFixState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        auto* init = reinterpret_cast<HashFixInit*>(cs->lpCreateParams);
        st = new HashFixState();
        if (init) {
            st->game = init->game;
            st->mods = init->mods;
            st->selectedModIdx = init->initialModIdx;
        }
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));

        st->lblMod = CreateLabel(hwnd, ID_HF_LBL_MOD, std::wstring(T("game.col_name")) + L":");
        st->cmbMod = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 200, 220, hwnd, (HMENU)(INT_PTR)ID_HF_CMB_MOD,
            g_hInst ? g_hInst : GetModuleHandleW(nullptr), nullptr);
        SetFont(st->cmbMod, Th().font);
        MakeRoundedInput(st->cmbMod);

        for (const auto& m : st->mods) {
            std::wstring label = m.displayName;
            if (!m.category.empty()) label += L" (" + m.category + L")";
            SendMessageW(st->cmbMod, CB_ADDSTRING, 0, (LPARAM)label.c_str());
        }
        if (!st->mods.empty()) {
            if (st->selectedModIdx < 0 || st->selectedModIdx >= (int)st->mods.size()) st->selectedModIdx = 0;
            SendMessageW(st->cmbMod, CB_SETCURSEL, (WPARAM)st->selectedModIdx, 0);
        } else {
            st->selectedModIdx = -1;
            EnableWindow(st->cmbMod, FALSE);
        }

        st->btnManifest = CreateRow(hwnd, ID_HF_BTN_MANIFEST, RowKind::Button, TT("hashfix.use_manifest", L"Dùng bảng của Extension", L"Use Extension Table"));
        st->btnLoadFile = CreateRow(hwnd, ID_HF_BTN_FILE, RowKind::Button, TT("hashfix.load_file", L"Nạp tệp .txt / .csv…", L"Load .txt / .csv…"));
        st->lblSource = CreateLabel(hwnd, ID_HF_LBL_SOURCE, L"", Th().fontSmall);
        st->editPreview = CreateEdit(hwnd, ID_HF_EDIT_PREVIEW, L"", true, true);
        MakeRoundedInput(st->editPreview);
        st->btnApply = CreateRow(hwnd, ID_HF_BTN_APPLY, RowKind::Button, T("app.apply"), L"", true);
        st->btnClose = CreateRow(hwnd, ID_HF_BTN_CLOSE, RowKind::Button, T("app.close"));
        st->lblStatus = CreateLabel(hwnd, ID_HF_LBL_STATUS, L"", Th().fontSmall);

        st->fixes = ManifestHashFixes(st->game);
        st->fixSourceName = TT("hashfix.src_manifest", L"Extension manifest", L"Extension manifest");

        RefreshHashFixTheme(hwnd, st);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = S(520);
        mmi->ptMinTrackSize.y = S(360);
        return 0;
    }
    case WM_SIZE:
        LayoutHashFixDialog(hwnd, st);
        return 0;
    case WM_YOMI_THEME:
        RefreshHashFixTheme(hwnd, st);
        return 0;
    case WM_ERASEBKGND: {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(reinterpret_cast<HDC>(wParam), &rc, Th().bgBrush);
        return 1;
    }
    case WM_DRAWITEM:
        if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lParam))) return TRUE;
        break;
    case WM_CTLCOLORSTATIC:
        if (st && (HWND)lParam == st->lblStatus) {
            COLORREF col = st->appliedOnce ? Th().success : Th().subtext;
            SetTextColor((HDC)wParam, col);
            SetBkColor((HDC)wParam, Th().bg);
            SetBkMode((HDC)wParam, TRANSPARENT);
            return (LRESULT)Th().bgBrush;
        }
        return HandleCtlColor(msg, wParam, lParam);
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wParam, lParam);
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_COMMAND: {
        if (!st) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if (id == ID_HF_CMB_MOD && code == CBN_SELCHANGE) {
            LRESULT sel = SendMessageW(st->cmbMod, CB_GETCURSEL, 0, 0);
            st->selectedModIdx = (sel == CB_ERR) ? -1 : (int)sel;
            st->appliedOnce = false;
            RefreshHashFixPreview(st);
            return 0;
        }
        if (id != IDCANCEL && code != BN_CLICKED && code != 0) break;
        switch (id) {
        case ID_HF_BTN_MANIFEST:
            st->fixes = ManifestHashFixes(st->game);
            st->fixSourceName = TT("hashfix.src_manifest", L"Extension manifest", L"Extension manifest");
            st->appliedOnce = false;
            RefreshHashFixPreview(st);
            return 0;
        case ID_HF_BTN_FILE: {
            std::wstring path;
            if (PickFile(hwnd, L"Hash Fix (*.txt;*.csv)\0*.txt;*.csv\0All Files (*.*)\0*.*\0", path)) {
                std::vector<HashFix> loaded;
                std::wstring err;
                if (LoadHashFixFile(path, loaded, err)) {
                    st->fixes = std::move(loaded);
                    st->fixSourceName = FileNameOf(path);
                    st->appliedOnce = false;
                    RefreshHashFixPreview(st);
                } else {
                    Msg(hwnd, err.empty() ? T("err.not_found") : err, MB_OK | MB_ICONWARNING);
                }
            }
            return 0;
        }
        case ID_HF_BTN_APPLY: {
            if (st->selectedModIdx < 0 || st->selectedModIdx >= (int)st->mods.size()) return 0;
            int replaced = 0;
            std::wstring err;
            if (ApplyHashFixes(st->game, st->mods[st->selectedModIdx], st->fixes, replaced, err)) {
                st->appliedOnce = true;
                st->lastAppliedCount = replaced;
                std::wstring msgTxt = FormatWithIntTT(
                    "hashfix.applied",
                    L"Đã sửa %d dòng hash (đã sao lưu .yomi.bak).",
                    L"Updated %d hash line(s) (backed up .yomi.bak).",
                    replaced);
                RefreshHashFixPreview(st);
                SetWindowTextW(st->lblStatus, msgTxt.c_str());
                InvalidateRect(st->lblStatus, nullptr, TRUE);
                NotifyGamePageRefresh();
                if (Cfg().modAutoReload && IsGameRunning(st->game)) {
                    GameDef gCopy = st->game;
                    std::thread([gCopy]() { SendReloadKey(gCopy); }).detach();
                }
            } else {
                Msg(hwnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
            }
            return 0;
        }
        case ID_HF_BTN_CLOSE:
        case IDCANCEL:
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (HWND mw = MainWindow()) SetForegroundWindow(mw);
        if (st) {
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            delete st;
        }
        g_hashFixWnd = nullptr;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void ShowHashFixDialog(HWND owner, const GameDef& g, const std::vector<ModInfo>& mods, int initialModIdx) {
    if (g_hashFixWnd && IsWindow(g_hashFixWnd)) {
        DestroyWindow(g_hashFixWnd);
        g_hashFixWnd = nullptr;
    }
    HashFixInit init{ g, mods, initialModIdx };
    HINSTANCE hi = g_hInst ? g_hInst : GetModuleHandleW(nullptr);
    g_hashFixWnd = CreateWindowExW(
        0, kHashFixDialogClass,
        TT("hashfix.title", L"Sửa skin sau cập nhật game (Hash Fix)", L"Fix Skin After Game Update (Hash Fix)"),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, S(640), S(460),
        owner, nullptr, hi, &init);
    if (g_hashFixWnd) {
        CenterOverOwner(g_hashFixWnd, owner);
        ShowWindow(g_hashFixWnd, SW_SHOW);
        UpdateWindow(g_hashFixWnd);
    }
}

// ============================================================================
// Mod Cleanup Dialog (YomiCleanupDialog) — "Dọn & kiểm tra mod"
// ============================================================================

enum CleanupCtrlId {
    ID_CL_LBL_INFO = 3401,
    ID_CL_EDIT_REPORT,
    ID_CL_BTN_CLEAN,
    ID_CL_BTN_RECHECK,
    ID_CL_BTN_CLOSE,
    ID_CL_LBL_STATUS
};

constexpr UINT WM_CLEANUP_DONE = WM_APP + 20;

struct CleanupResultMsg {
    bool fix = false;
    std::vector<std::wstring> lines;
    std::wstring err;
};

struct CleanupState {
    GameDef game{};
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    bool busy = false;
    bool lastWasFix = false;
    std::vector<std::wstring> lastLines;

    HWND lblInfo = nullptr;
    HWND editReport = nullptr;
    HWND btnClean = nullptr;
    HWND btnRecheck = nullptr;
    HWND btnClose = nullptr;
    HWND lblStatus = nullptr;
};

void StartCleanupCheck(HWND hwnd, CleanupState* st, bool fix) {
    if (!st || st->busy) return;
    st->busy = true;
    SetRowEnabled(st->btnClean, false);
    SetRowEnabled(st->btnRecheck, false);
    SetWindowTextW(st->lblStatus, T("app.working"));

    GameDef g = st->game;
    auto alive = st->alive;
    std::thread([alive, hwnd, g, fix]() {
        std::wstring err;
        std::vector<std::wstring> lines = CleanupMods(g, fix, err);
        if (!*alive) return;
        auto* msg = new CleanupResultMsg{ fix, std::move(lines), std::move(err) };
        if (!PostMessageW(hwnd, WM_CLEANUP_DONE, 0, reinterpret_cast<LPARAM>(msg))) {
            delete msg;
        }
    }).detach();
}

void LayoutCleanupDialog(HWND hwnd, CleanupState* st) {
    if (!st) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int cw = (int)(rc.right - rc.left);
    int ch = (int)(rc.bottom - rc.top);
    int pad = S(14);
    int gap = S(8);
    int btnH = RowPreferredHeight(RowKind::Button);
    int statusH = S(20);

    HDC hdc = GetDC(hwnd);
    HFONT btnFont = Th().fontBold ? Th().fontBold : Th().font;
    const wchar_t* infoTxt = TT("cleanup.info",
        L"Kiểm tra tệp rác (Thumbs.db, desktop.ini, .DS_Store, __MACOSX, *.tmp), thư mục rỗng, trùng [TextureOverride*] và .yomi.bak cũ.",
        L"Checks junk files (Thumbs.db, desktop.ini, .DS_Store, __MACOSX, *.tmp), empty folders, duplicate [TextureOverride*], and old .yomi.bak.");
    RECT infoRc = { pad, pad, std::max(pad + S(120), cw - pad), pad + S(70) };
    HFONT oldF = (HFONT)SelectObject(hdc, Th().fontSmall);
    int infoH = DrawTextW(hdc, infoTxt, -1, &infoRc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(hdc, oldF);
    infoH = std::max(S(18), infoH + S(4));

    int wClean = MeasureButtonWidth(hdc, btnFont, TT("cleanup.clean_btn", L"Dọn", L"Clean"), S(100), S(28));
    int wRecheck = MeasureButtonWidth(hdc, btnFont, TT("cleanup.recheck_btn", L"Kiểm tra lại", L"Recheck"), S(115), S(24));
    int wClose = MeasureButtonWidth(hdc, btnFont, T("app.close"), S(86), S(24));
    ReleaseDC(hwnd, hdc);

    int y = pad;
    MoveWindow(st->lblInfo, pad, y, std::max(S(160), cw - pad * 2), infoH, TRUE);
    y += infoH + S(8);

    int botArea = btnH + statusH + S(18) + pad;
    int editH = std::max(S(120), ch - y - botArea);
    MoveWindow(st->editReport, pad, y, std::max(S(180), cw - pad * 2), editH, TRUE);
    y += editH + S(10);

    MoveWindow(st->btnClean, pad, y, wClean, btnH, TRUE);
    MoveWindow(st->btnRecheck, pad + wClean + gap, y, wRecheck, btnH, TRUE);
    MoveWindow(st->btnClose, std::max(pad + wClean + wRecheck + gap * 2, cw - pad - wClose), y, wClose, btnH, TRUE);
    y += btnH + S(8);

    MoveWindow(st->lblStatus, pad, y, std::max(S(160), cw - pad * 2), statusH, TRUE);
}

void RefreshCleanupTheme(HWND hwnd, CleanupState* st) {
    if (!st) return;
    SetWindowTextW(hwnd, TT("cleanup.title", L"Dọn & kiểm tra mod", L"Clean & Check Mods"));
    SetFont(st->lblInfo, Th().fontSmall);
    SetFont(st->editReport, Th().font);
    SetFont(st->lblStatus, Th().fontSmall);
    SetWindowTheme(st->editReport, Th().dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);

    SetWindowTextW(st->lblInfo, TT("cleanup.info",
        L"Kiểm tra tệp rác (Thumbs.db, desktop.ini, .DS_Store, __MACOSX, *.tmp), thư mục rỗng, trùng [TextureOverride*] và .yomi.bak cũ.",
        L"Checks junk files (Thumbs.db, desktop.ini, .DS_Store, __MACOSX, *.tmp), empty folders, duplicate [TextureOverride*], and old .yomi.bak."));
    SetRowTitle(st->btnClean, TT("cleanup.clean_btn", L"Dọn", L"Clean"));
    SetRowTitle(st->btnRecheck, TT("cleanup.recheck_btn", L"Kiểm tra lại", L"Recheck"));
    SetRowTitle(st->btnClose, T("app.close"));
    LayoutCleanupDialog(hwnd, st);
    InvalidateRect(hwnd, nullptr, TRUE);
}

LRESULT CALLBACK CleanupWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<CleanupState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        auto* gInit = reinterpret_cast<GameDef*>(cs->lpCreateParams);
        st = new CleanupState();
        if (gInit) st->game = *gInit;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));

        st->lblInfo = CreateLabel(hwnd, ID_CL_LBL_INFO, L"", Th().fontSmall);
        st->editReport = CreateEdit(hwnd, ID_CL_EDIT_REPORT, L"", true, true);
        MakeRoundedInput(st->editReport);
        st->btnClean = CreateRow(hwnd, ID_CL_BTN_CLEAN, RowKind::Button, TT("cleanup.clean_btn", L"Dọn", L"Clean"), L"", true);
        st->btnRecheck = CreateRow(hwnd, ID_CL_BTN_RECHECK, RowKind::Button, TT("cleanup.recheck_btn", L"Kiểm tra lại", L"Recheck"));
        st->btnClose = CreateRow(hwnd, ID_CL_BTN_CLOSE, RowKind::Button, T("app.close"));
        st->lblStatus = CreateLabel(hwnd, ID_CL_LBL_STATUS, T("app.working"), Th().fontSmall);

        RefreshCleanupTheme(hwnd, st);
        StartCleanupCheck(hwnd, st, false);
        return 0;
    }
    case WM_CLEANUP_DONE: {
        std::unique_ptr<CleanupResultMsg> res(reinterpret_cast<CleanupResultMsg*>(lParam));
        if (st && res) {
            st->busy = false;
            st->lastWasFix = res->fix;
            st->lastLines = res->lines;
            SetRowEnabled(st->btnClean, true);
            SetRowEnabled(st->btnRecheck, true);

            std::wstring text;
            if (res->lines.empty()) {
                text = TT("cleanup.none",
                          L"Không phát hiện tệp rác, thư mục rỗng hay vấn đề nào.",
                          L"No junk files, empty folders, or issues found.");
            } else {
                for (size_t i = 0; i < res->lines.size(); ++i) {
                    if (i > 0) text += L"\r\n";
                    text += res->lines[i];
                }
            }
            SetWindowTextW(st->editReport, text.c_str());

            if (!res->err.empty()) {
                SetWindowTextW(st->lblStatus, res->err.c_str());
                Msg(hwnd, res->err, MB_OK | MB_ICONWARNING);
            } else if (res->fix) {
                SetWindowTextW(st->lblStatus, TT("cleanup.done", L"Đã hoàn tất dọn dẹp mod.", L"Mod cleanup complete."));
                NotifyGamePageRefresh();
            } else {
                std::wstring statusTxt = FormatWithIntTT(
                    "cleanup.found_count",
                    L"Phát hiện %d mục.",
                    L"Found %d item(s).",
                    (int)res->lines.size());
                SetWindowTextW(st->lblStatus, statusTxt.c_str());
            }
            InvalidateRect(st->lblStatus, nullptr, TRUE);
        }
        return 0;
    }
    case WM_GETMINMAXINFO: {
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = S(520);
        mmi->ptMinTrackSize.y = S(360);
        return 0;
    }
    case WM_SIZE:
        LayoutCleanupDialog(hwnd, st);
        return 0;
    case WM_YOMI_THEME:
        RefreshCleanupTheme(hwnd, st);
        return 0;
    case WM_ERASEBKGND: {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(reinterpret_cast<HDC>(wParam), &rc, Th().bgBrush);
        return 1;
    }
    case WM_DRAWITEM:
        if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lParam))) return TRUE;
        break;
    case WM_CTLCOLORSTATIC:
        if (st && (HWND)lParam == st->lblStatus) {
            COLORREF col = st->lastWasFix ? Th().success : Th().subtext;
            SetTextColor((HDC)wParam, col);
            SetBkColor((HDC)wParam, Th().bg);
            SetBkMode((HDC)wParam, TRANSPARENT);
            return (LRESULT)Th().bgBrush;
        }
        return HandleCtlColor(msg, wParam, lParam);
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wParam, lParam);
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_COMMAND: {
        if (!st) break;
        int id = LOWORD(wParam);
        if (id != IDCANCEL && HIWORD(wParam) != BN_CLICKED && HIWORD(wParam) != 0) break;
        switch (id) {
        case ID_CL_BTN_CLEAN:
            StartCleanupCheck(hwnd, st, true);
            return 0;
        case ID_CL_BTN_RECHECK:
            StartCleanupCheck(hwnd, st, false);
            return 0;
        case ID_CL_BTN_CLOSE:
        case IDCANCEL:
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (HWND mw = MainWindow()) SetForegroundWindow(mw);
        if (st) {
            *st->alive = false;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            delete st;
        }
        g_cleanupWnd = nullptr;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void ShowCleanupDialog(HWND owner, const GameDef& g) {
    if (g_cleanupWnd && IsWindow(g_cleanupWnd)) {
        DestroyWindow(g_cleanupWnd);
        g_cleanupWnd = nullptr;
    }
    GameDef gCopy = g;
    HINSTANCE hi = g_hInst ? g_hInst : GetModuleHandleW(nullptr);
    g_cleanupWnd = CreateWindowExW(
        0, kCleanupDialogClass,
        TT("cleanup.title", L"Dọn & kiểm tra mod", L"Clean & Check Mods"),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, S(640), S(450),
        owner, nullptr, hi, &gCopy);
    if (g_cleanupWnd) {
        CenterOverOwner(g_cleanupWnd, owner);
        ShowWindow(g_cleanupWnd, SW_SHOW);
        UpdateWindow(g_cleanupWnd);
    }
}

// ============================================================================
// Mod Repair Tools Dialog (YomiModFixDialog) — "Công cụ sửa mod"
// ============================================================================

enum ModFixCtrlId {
    ID_MF_LBL_MOD = 3501,
    ID_MF_LBL_CREDITS,
    ID_MF_LBL_MODE,
    ID_MF_CMB_MODE,
    ID_MF_BTN_ORFIX_LIB,
    ID_MF_BTN_ROLLBACK,
    ID_MF_LBL_MODE_DESC,
    ID_MF_LBL_SECTIONS,
    ID_MF_BTN_SEC_ALL,
    ID_MF_BTN_SEC_NONE,
    ID_MF_LV_SECTIONS,
    ID_MF_LBL_MASTER,
    ID_MF_CMB_MASTER,
    ID_MF_BTN_MASTER_BROWSE,
    ID_MF_LBL_CYCLE_KEY,
    ID_MF_EDIT_CYCLE_KEY,
    ID_MF_LBL_SUBINIS,
    ID_MF_BTN_SUB_BROWSE,
    ID_MF_LV_SUBINIS,
    ID_MF_LBL_PREVIEW,
    ID_MF_LV_PREVIEW,
    ID_MF_LBL_NOTES,
    ID_MF_EDIT_NOTES,
    ID_MF_BTN_PREVIEW,
    ID_MF_BTN_APPLY,
    ID_MF_BTN_CLOSE,
    ID_MF_LBL_STATUS,
    ID_MF_BTN_EXTTOOLS   // 0.0.9: external tools run inside the mod folder (Yomi-Game-Mod-Fix tools.json)
};

constexpr UINT WM_MF_SECTIONS_DONE = WM_APP + 21;
constexpr UINT WM_MF_RUN_DONE      = WM_APP + 22;
constexpr UINT WM_MF_ORFIX_DONE    = WM_APP + 23;
constexpr UINT WM_MF_ROLLBACK_DONE = WM_APP + 24;
constexpr UINT WM_MF_EXT_DONE      = WM_APP + 25;   // 0.0.9
struct ModFixExtMsg { bool ok; std::wstring name; std::wstring info; };

enum class ModFixMode : int {
    ORFix = 0,
    ORFixComplex = 1,
    FaceFix = 2,
    Slot57 = 3,
    Slot57Undo = 4,
    MergeSkins = 5,
    KeepTransparency,
    Gi41,
    Gi72,
    NsfwToggle
};

bool IsMergeMode(ModFixMode mode) {
    return mode == ModFixMode::MergeSkins || mode == ModFixMode::KeepTransparency;
}

bool UsesMasterIni(ModFixMode mode) {
    return IsMergeMode(mode) || mode == ModFixMode::NsfwToggle;
}

struct ModFixIniEntry {
    std::wstring fullPath;
    std::wstring relPath;
    ULONGLONG size = 0;
};

struct ModFixRunResultMsg {
    bool preview = true;
    bool ok = false;
    bool isMerge = false;
    ModFixReport rep;
    std::wstring err;
};

struct ModFixOrfixLibMsg {
    bool ok = false;
    std::wstring version;
    std::wstring err;
};

struct ModFixRollbackMsg {
    bool ok = false;
    std::wstring err;
};

struct ModFixState {
    GameDef game{};
    ModInfo mod{};
    std::wstring modDir;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    bool busy = false;
    bool done = false;
    bool sectionsLoaded = false;
    bool statusIsSuccess = false;
    bool statusIsError = false;
    int mode = (int)ModFixMode::ORFix;

    std::vector<FixSection> sections;
    std::vector<ModFixIniEntry> iniFiles;
    ModFixReport lastReport{};
    bool lastWasPreview = true;
    bool hasReport = false;

    HWND lblMod = nullptr;
    HWND lblCredits = nullptr;
    HWND lblMode = nullptr;
    HWND cmbMode = nullptr;
    HWND btnOrfixLib = nullptr;
    HWND btnRollback = nullptr;
    HWND btnExtTools = nullptr;   // 0.0.9
    HWND lblModeDesc = nullptr;

    HWND lblSections = nullptr;
    HWND btnSecAll = nullptr;
    HWND btnSecNone = nullptr;
    HWND lvSections = nullptr;

    HWND lblMaster = nullptr;
    HWND cmbMaster = nullptr;
    HWND btnMasterBrowse = nullptr;
    HWND lblCycleKey = nullptr;
    HWND editCycleKey = nullptr;
    HWND lblSubInis = nullptr;
    HWND btnSubBrowse = nullptr;
    HWND lvSubInis = nullptr;

    HWND lblPreview = nullptr;
    HWND lvPreview = nullptr;
    HWND lblNotes = nullptr;
    HWND editNotes = nullptr;

    HWND btnPreview = nullptr;
    HWND btnApply = nullptr;
    HWND btnClose = nullptr;
    HWND lblStatus = nullptr;
};

void DrawModFixCreditsBanner(LPDRAWITEMSTRUCT dis) {
    if (!dis) return;
    RECT rc = dis->rcItem;
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    HDC mem = CreateCompatibleDC(dis->hDC);
    HBITMAP bmp = mem ? CreateCompatibleBitmap(dis->hDC, w, h) : nullptr;
    HGDIOBJ oldBmp = (mem && bmp) ? SelectObject(mem, bmp) : nullptr;
    HDC drawDC = (mem && bmp) ? mem : dis->hDC;

    RECT local = { 0, 0, w, h };
    FillRect(drawDC, &local, Th().bgBrush);

    COLORREF bgCol = Blend(Th().panel, Th().accent, Th().dark ? 0.14 : 0.08);
    COLORREF bdCol = Blend(Th().border, Th().accent, 0.35);
    COLORREF txCol = Th().subtext;

    {
        Gdiplus::Graphics gfx(drawDC);
        gfx.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::GraphicsPath path;
        float r = (float)S(7);
        float d2 = r * 2.0f;
        float wf = (float)w - 1.5f;
        float hf = (float)h - 1.5f;
        if (d2 > hf) d2 = hf;
        if (d2 > wf) d2 = wf;
        path.AddArc(0.5f, 0.5f, d2, d2, 180, 90);
        path.AddArc(0.5f + wf - d2, 0.5f, d2, d2, 270, 90);
        path.AddArc(0.5f + wf - d2, 0.5f + hf - d2, d2, d2, 0, 90);
        path.AddArc(0.5f, 0.5f + hf - d2, d2, d2, 90, 90);
        path.CloseFigure();

        Gdiplus::SolidBrush br(Gdiplus::Color(255, GetRValue(bgCol), GetGValue(bgCol), GetBValue(bgCol)));
        Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(bdCol), GetGValue(bdCol), GetBValue(bdCol)), 1.0f);
        gfx.FillPath(&br, &path);
        gfx.DrawPath(&pen, &path);
    }

    int len = GetWindowTextLengthW(dis->hwndItem);
    std::wstring text(len > 0 ? (size_t)len + 1 : 0, L'\0');
    if (len > 0) {
        GetWindowTextW(dis->hwndItem, &text[0], len + 1);
        text.resize((size_t)len);
    }

    SetBkMode(drawDC, TRANSPARENT);
    SetTextColor(drawDC, txCol);
    HFONT f = Th().fontSmall ? Th().fontSmall : Th().font;
    HFONT oldF = (HFONT)SelectObject(drawDC, f);
    RECT tr = { S(10), S(5), w - S(10), h - S(5) };
    DrawTextW(drawDC, text.c_str(), -1, &tr, DT_LEFT | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(drawDC, oldF);

    if (mem && bmp) {
        BitBlt(dis->hDC, rc.left, rc.top, w, h, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldBmp);
        DeleteObject(bmp);
    }
    if (mem) DeleteDC(mem);
}

void CollectModIniEntries(const std::wstring& rootDir, const std::wstring& relPrefix, int depth,
                          std::vector<ModFixIniEntry>& out) {
    if (depth > 5) return;
    std::wstring curDir = relPrefix.empty() ? rootDir : JoinPath(rootDir, relPrefix);
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(curDir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if (fd.cFileName[0] == L'.') continue;
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) continue;
        std::wstring name = fd.cFileName;
        if (IEquals(name, L"_yomi_fix_backup")) continue;
        std::wstring rel = relPrefix.empty() ? name : (relPrefix + L"\\" + name);
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            CollectModIniEntries(rootDir, rel, depth + 1, out);
        } else if (EndsWithInsensitive(name, L".ini") && !IStartsWith(name, L"DISABLED") && !IEquals(name, L"desktop.ini")) {
            ULONGLONG sz = ((ULONGLONG)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
            out.push_back({ JoinPath(curDir, name), rel, sz });
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

std::wstring FormatModFixSummaryText(bool preview, const ModFixReport& rep) {
    std::wstring tmpl = preview
        ? TT("modfix.summary_preview",
             L"Xem trước: quét %d tệp, dự kiến sửa %d tệp (%d thay đổi).",
             L"Preview: scanned %d file(s), %d file(s) would change (%d change(s)).")
        : TT("modfix.summary_applied",
             L"Đã áp dụng: quét %d tệp, đã sửa %d tệp (%d thay đổi).",
             L"Applied: scanned %d file(s), modified %d file(s) (%d change(s)).");
    int vals[3] = { rep.filesScanned, rep.filesChanged, (int)rep.changes.size() };
    size_t searchPos = 0;
    for (int i = 0; i < 3; ++i) {
        size_t p = tmpl.find(L"%d", searchPos);
        if (p == std::wstring::npos) break;
        std::wstring s = std::to_wstring(vals[i]);
        tmpl.replace(p, 2, s);
        searchPos = p + s.size();
    }
    return tmpl;
}

std::wstring FormatModFixNotesText(const ModFixReport& rep) {
    std::wstring out;
    if (!rep.backupDir.empty()) {
        out += L"Backup: " + rep.backupDir;
    }
    for (const auto& n : rep.notes) {
        if (!out.empty()) out += L"\r\n";
        out += n;
    }
    if (out.empty()) {
        out = TT("modfix.no_notes", L"Không có ghi chú.", L"No notes.");
    }
    return out;
}

const wchar_t* ModFixModeDescText(int mode) {
    switch ((ModFixMode)mode) {
    case ModFixMode::Gi72:
        return TT("modfix.desc_gi72", L"Cập nhật hash Genshin 7.2 (GB 16433).", L"Update Genshin hashes for 7.2 (GB 16433).");
    case ModFixMode::Gi41:
        return TT("modfix.desc_gi41", L"Cập nhật hash cho mod Genshin 4.1 (GameBanana 14912).",
                  L"Updates hashes for Genshin 4.1 mods (GameBanana 14912).");
    case ModFixMode::ORFix:
        return TT("modfix.desc_orfix",
                  L"Thêm hoặc khôi phục lệnh chạy ORFix / NNFix trong các section [TextureOverride*] chuẩn (giữ nguyên viền t70 / TexFx).",
                  L"Adds or restores ORFix / NNFix run calls in standard character [TextureOverride*] sections (keeps t70 outline / TexFx masks).");
    case ModFixMode::FaceFix:
        return TT("modfix.desc_facefix",
                  L"Sửa lỗi khuôn mặt / trang điểm biến mất hoặc vòng tròn (dùng 'this =' cho face Diffuse). Cần xác nhận trước khi chạy.",
                  L"Fixes vanishing face makeup or rings (uses 'this =' for face Diffuse). Requires confirmation before running.");
    case ModFixMode::Slot57:
        return TT("modfix.desc_slot57",
                  L"Cập nhật slot texture Genshin 5.7 (ps-t0/t1/t2 → ps-t6/t0/t1) kèm dấu nhận dạng chống sửa lặp lại.",
                  L"Updates Genshin 5.7 texture slots (ps-t0/t1/t2 -> ps-t6/t0/t1) with an idempotent marker.");
    case ModFixMode::Slot57Undo:
        return TT("modfix.desc_slot57_undo",
                  L"Hoàn tác thay đổi sửa mod 5.7 đối với các tệp .ini có dấu nhận dạng Yomi/57fix.",
                  L"Reverts 5.7 slot fix changes on .ini files carrying the Yomi/57fix marker.");
    default:
        return L"";
    }
}

void SetupModFixListColumns(HWND lv, const char* const* keys, const wchar_t* const* viDef, const wchar_t* const* enDef,
                            const int* widths, int count) {
    if (!lv) return;
    HWND hdr = ListView_GetHeader(lv);
    int existing = hdr ? Header_GetItemCount(hdr) : 0;
    for (int i = 0; i < count; ++i) {
        std::wstring title = (viDef && enDef) ? TT(keys[i], viDef[i], enDef[i]) : T(keys[i]);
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

void SetupModFixColumns(ModFixState* st) {
    if (!st) return;
    {
        const char* keys[4] = { "modfix.col_file", "modfix.col_section", "modfix.col_bindings", "modfix.col_hasfix" };
        const wchar_t* vi[4] = { L"Tệp", L"Section", L"Bindings", L"Đã có Fix" };
        const wchar_t* en[4] = { L"File", L"Section", L"Bindings", L"Has Fix" };
        int widths[4] = { S(180), S(260), S(90), S(90) };
        SetupModFixListColumns(st->lvSections, keys, vi, en, widths, 4);
    }
    {
        const char* keys[2] = { "modfix.col_file", "game.col_size" };
        const wchar_t* vi[2] = { L"Tệp", T("game.col_size") };
        const wchar_t* en[2] = { L"File", T("game.col_size") };
        int widths[2] = { S(480), S(100) };
        SetupModFixListColumns(st->lvSubInis, keys, vi, en, widths, 2);
    }
    {
        const char* keys[5] = { "modfix.col_file", "modfix.col_line", "modfix.col_rule", "modfix.col_before", "modfix.col_after" };
        const wchar_t* vi[5] = { L"Tệp", L"Dòng", L"Quy tắc", L"Trước", L"Sau" };
        const wchar_t* en[5] = { L"File", L"Line", L"Rule", L"Before", L"After" };
        int widths[5] = { S(140), S(56), S(110), S(210), S(210) };
        SetupModFixListColumns(st->lvPreview, keys, vi, en, widths, 5);
    }
}

void PopulateModFixSectionsList(ModFixState* st) {
    if (!st || !st->lvSections) return;
    SendMessageW(st->lvSections, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(st->lvSections);
    for (int i = 0; i < (int)st->sections.size(); ++i) {
        const FixSection& s = st->sections[i];
        std::wstring bindStr = std::to_wstring(s.bindings);
        std::wstring hasFixStr = s.hasFix ? T("app.yes") : T("app.no");
        LVITEMW it{};
        it.mask = LVIF_TEXT | LVIF_PARAM;
        it.iItem = i;
        it.pszText = const_cast<wchar_t*>(s.file.c_str());
        it.lParam = (LPARAM)i;
        int row = ListView_InsertItem(st->lvSections, &it);
        if (row >= 0) {
            ListView_SetItemText(st->lvSections, row, 1, const_cast<wchar_t*>(s.section.c_str()));
            ListView_SetItemText(st->lvSections, row, 2, const_cast<wchar_t*>(bindStr.c_str()));
            ListView_SetItemText(st->lvSections, row, 3, const_cast<wchar_t*>(hasFixStr.c_str()));
            ListView_SetCheckState(st->lvSections, row, s.hasFix ? FALSE : TRUE);
        }
    }
    SendMessageW(st->lvSections, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->lvSections, nullptr, TRUE);
}

std::wstring SelectedMasterIniPath(ModFixState* st) {
    if (!st || !st->cmbMaster) return L"";
    LRESULT sel = SendMessageW(st->cmbMaster, CB_GETCURSEL, 0, 0);
    if (sel == CB_ERR || sel < 0 || sel >= (LRESULT)st->iniFiles.size()) return L"";
    return st->iniFiles[(size_t)sel].fullPath;
}

void PopulateSubInisList(ModFixState* st) {
    if (!st || !st->lvSubInis) return;
    std::vector<std::wstring> prevChecked;
    int existingCount = ListView_GetItemCount(st->lvSubInis);
    for (int r = 0; r < existingCount; ++r) {
        if (!ListView_GetCheckState(st->lvSubInis, r)) continue;
        LVITEMW it{};
        it.mask = LVIF_PARAM;
        it.iItem = r;
        if (ListView_GetItem(st->lvSubInis, &it)) {
            int idx = (int)it.lParam;
            if (idx >= 0 && idx < (int)st->iniFiles.size()) {
                prevChecked.push_back(st->iniFiles[(size_t)idx].fullPath);
            }
        }
    }

    std::wstring masterPath = SelectedMasterIniPath(st);

    SendMessageW(st->lvSubInis, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(st->lvSubInis);
    for (int i = 0; i < (int)st->iniFiles.size(); ++i) {
        const auto& e = st->iniFiles[(size_t)i];
        if (!masterPath.empty() && IEquals(e.fullPath, masterPath)) continue;
        std::wstring sizeStr = FormatSize(e.size);
        LVITEMW it{};
        it.mask = LVIF_TEXT | LVIF_PARAM;
        it.iItem = ListView_GetItemCount(st->lvSubInis);
        it.pszText = const_cast<wchar_t*>(e.relPath.c_str());
        it.lParam = (LPARAM)i;
        int row = ListView_InsertItem(st->lvSubInis, &it);
        if (row >= 0) {
            ListView_SetItemText(st->lvSubInis, row, 1, const_cast<wchar_t*>(sizeStr.c_str()));
            bool wasChecked = false;
            for (const auto& p : prevChecked) {
                if (IEquals(p, e.fullPath)) { wasChecked = true; break; }
            }
            if (wasChecked) ListView_SetCheckState(st->lvSubInis, row, TRUE);
        }
    }
    SendMessageW(st->lvSubInis, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->lvSubInis, nullptr, TRUE);
}

void ReloadMergeIniControls(ModFixState* st, const std::wstring& keepMasterPath = L"") {
    if (!st) return;
    std::wstring prevMaster = keepMasterPath.empty() ? SelectedMasterIniPath(st) : keepMasterPath;
    st->iniFiles.clear();
    if (!st->modDir.empty() && IsDir(st->modDir)) {
        CollectModIniEntries(st->modDir, L"", 0, st->iniFiles);
    }

    SendMessageW(st->cmbMaster, CB_RESETCONTENT, 0, 0);
    int selIdx = 0;
    for (int i = 0; i < (int)st->iniFiles.size(); ++i) {
        SendMessageW(st->cmbMaster, CB_ADDSTRING, 0, (LPARAM)st->iniFiles[(size_t)i].relPath.c_str());
        if (!prevMaster.empty() && IEquals(st->iniFiles[(size_t)i].fullPath, prevMaster)) {
            selIdx = i;
        }
    }
    if (!st->iniFiles.empty()) {
        SendMessageW(st->cmbMaster, CB_SETCURSEL, (WPARAM)selIdx, 0);
    }
    PopulateSubInisList(st);
}

void PopulateModFixPreviewList(ModFixState* st, const ModFixReport& rep) {
    if (!st || !st->lvPreview) return;
    SendMessageW(st->lvPreview, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(st->lvPreview);
    for (int i = 0; i < (int)rep.changes.size(); ++i) {
        const ModFixChange& c = rep.changes[(size_t)i];
        std::wstring lineStr = (c.line > 0) ? std::to_wstring(c.line) : L"-";
        LVITEMW it{};
        it.mask = LVIF_TEXT | LVIF_PARAM;
        it.iItem = i;
        it.pszText = const_cast<wchar_t*>(c.file.c_str());
        it.lParam = (LPARAM)i;
        int row = ListView_InsertItem(st->lvPreview, &it);
        if (row >= 0) {
            ListView_SetItemText(st->lvPreview, row, 1, const_cast<wchar_t*>(lineStr.c_str()));
            ListView_SetItemText(st->lvPreview, row, 2, const_cast<wchar_t*>(c.ruleId.c_str()));
            ListView_SetItemText(st->lvPreview, row, 3, const_cast<wchar_t*>(c.before.c_str()));
            ListView_SetItemText(st->lvPreview, row, 4, const_cast<wchar_t*>(c.after.c_str()));
        }
    }
    SendMessageW(st->lvPreview, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->lvPreview, nullptr, TRUE);

    SetWindowTextW(st->editNotes, FormatModFixNotesText(rep).c_str());
}

void UpdateModFixButtons(ModFixState* st) {
    if (!st) return;
    bool en = !st->busy;
    EnableWindow(st->cmbMode, en);
    SetRowEnabled(st->btnOrfixLib, en);
    SetRowEnabled(st->btnRollback, en && !st->modDir.empty() && HasModFixBackup(st->modDir));
    SetRowEnabled(st->btnExtTools, en && !st->modDir.empty() && !ExternalToolsFor(st->game).empty());   // 0.0.9
    SetRowEnabled(st->btnSecAll, en);
    SetRowEnabled(st->btnSecNone, en);
    EnableWindow(st->cmbMaster, en && !st->iniFiles.empty());
    SetRowEnabled(st->btnMasterBrowse, en);
    EnableWindow(st->editCycleKey, en);
    SetRowEnabled(st->btnSubBrowse, en);
    SetRowEnabled(st->btnPreview, en);
    SetRowEnabled(st->btnApply, en);
    SetRowEnabled(st->btnClose, true);
}

void UpdateModFixModeVisibility(ModFixState* st) {
    if (!st) return;
    bool isComplex = (st->mode == (int)ModFixMode::ORFixComplex);
    bool isMerge = IsMergeMode(static_cast<ModFixMode>(st->mode));
    bool usesMaster = UsesMasterIni(static_cast<ModFixMode>(st->mode));
    bool isDesc = !isComplex && !usesMaster;

    ShowWindow(st->lblModeDesc, isDesc ? SW_SHOW : SW_HIDE);
    if (isDesc) {
        SetWindowTextW(st->lblModeDesc, ModFixModeDescText(st->mode));
    }

    int swC = isComplex ? SW_SHOW : SW_HIDE;
    ShowWindow(st->lblSections, swC);
    ShowWindow(st->btnSecAll, swC);
    ShowWindow(st->btnSecNone, swC);
    ShowWindow(st->lvSections, swC);

    int swM = isMerge ? SW_SHOW : SW_HIDE;
    ShowWindow(st->lblMaster, usesMaster ? SW_SHOW : SW_HIDE);
    ShowWindow(st->cmbMaster, usesMaster ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnMasterBrowse, usesMaster ? SW_SHOW : SW_HIDE);
    ShowWindow(st->lblCycleKey, swM);
    ShowWindow(st->editCycleKey, swM);
    ShowWindow(st->lblSubInis, swM);
    ShowWindow(st->btnSubBrowse, swM);
    ShowWindow(st->lvSubInis, swM);
}

void LayoutModFixDialog(HWND hwnd, ModFixState* st) {
    if (!st) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int cw = (int)(rc.right - rc.left);
    int ch = (int)(rc.bottom - rc.top);
    int pad = S(14);
    int gap = S(8);
    int btnH = RowPreferredHeight(RowKind::Button);
    int ctlH = S(26);
    int statusH = S(20);
    int contentW = std::max(S(240), cw - pad * 2);

    HDC hdc = GetDC(hwnd);
    HFONT btnFont = Th().fontBold ? Th().fontBold : Th().font;
    HFONT uiFont = Th().font;
    HFONT smallFont = Th().fontSmall ? Th().fontSmall : Th().font;

    const wchar_t* creditsTxt = TT(
        "modfix.credits",
        L"Tác giả gốc (dùng với sự cho phép 29/11/2026): Flying Edelweiss / wonidie66, LeoTools, Sanddino, ZaRe4p3r, beast_w11 / CODER-T101, SilentNightSound, golanah921, Freyzer, KawaiiBiscuit, reynal.ivan, usio0.",
        L"Original authors (used with permission, 29/11/2026): Flying Edelweiss / wonidie66, LeoTools, Sanddino, ZaRe4p3r, beast_w11 / CODER-T101, SilentNightSound, golanah921, Freyzer, KawaiiBiscuit, reynal.ivan, usio0.");
    RECT credRc = { pad + S(10), 0, pad + contentW - S(10), S(100) };
    HFONT oldF = (HFONT)SelectObject(hdc, smallFont);
    int credTextH = DrawTextW(hdc, creditsTxt, -1, &credRc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(hdc, oldF);
    int creditsH = std::max(S(30), credTextH + S(12));

    std::wstring modeLblTxt = TT("modfix.mode_label", L"Chế độ:", L"Mode:");
    int modeLblW = MeasureButtonWidth(hdc, uiFont, modeLblTxt, S(60), S(8));
    int orfixBtnW = MeasureButtonWidth(hdc, btnFont, TT("modfix.btn_orfix_lib", L"Cài / Cập nhật ORFix.ini", L"Install / Update ORFix.ini"), S(160), S(24));
    int rbBtnW = MeasureButtonWidth(hdc, btnFont, TT("modfix.btn_rollback", L"Khôi phục bản trước", L"Rollback previous backup"), S(150), S(24));
    int extBtnW = MeasureButtonWidth(hdc, btnFont, TT("modfix.btn_ext", L"Công cụ gốc (chạy trong thư mục mod)…", L"Original tools (run in mod folder)…"), S(170), S(24));   // 0.0.9

    int descH = S(24);
    if (st->mode != (int)ModFixMode::ORFixComplex && !UsesMasterIni(static_cast<ModFixMode>(st->mode))) {
        RECT dRc = { pad, 0, pad + contentW, S(90) };
        oldF = (HFONT)SelectObject(hdc, smallFont);
        int dh = DrawTextW(hdc, ModFixModeDescText(st->mode), -1, &dRc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(hdc, oldF);
        descH = std::max(S(20), dh + S(4));
    }

    int secAllW = MeasureButtonWidth(hdc, btnFont, TT("modfix.sec_select_all", L"Chọn tất cả", L"Select all"), S(90), S(22));
    int secNoneW = MeasureButtonWidth(hdc, btnFont, TT("modfix.sec_clear_all", L"Bỏ chọn", L"Clear all"), S(80), S(22));
    int masterLblW = MeasureButtonWidth(hdc, uiFont, TT("modfix.master_label", L"Master .ini:", L"Master .ini:"), S(86), S(8));
    int browseW = MeasureButtonWidth(hdc, btnFont, T("app.browse"), S(84), S(22));
    int keyLblW = MeasureButtonWidth(hdc, uiFont, TT("modfix.cycle_key_label", L"Phím đổi:", L"Cycle key:"), S(74), S(8));
    int subBrowseW = MeasureButtonWidth(hdc, btnFont, TT("modfix.add_sub_ini", L"Thêm .ini…", L"Add .ini…"), S(96), S(22));

    int previewBtnW = MeasureButtonWidth(hdc, btnFont, TT("modfix.btn_preview", L"Xem trước", L"Preview"), S(104), S(24));
    int applyBtnW = MeasureButtonWidth(hdc, btnFont, T("app.apply"), S(104), S(24));
    int closeBtnW = MeasureButtonWidth(hdc, btnFont, T("app.close"), S(88), S(24));
    ReleaseDC(hwnd, hdc);

    int y = pad;
    MoveWindow(st->lblMod, pad, y, contentW, S(20), TRUE);
    y += S(20) + S(6);

    MoveWindow(st->lblCredits, pad, y, contentW, creditsH, TRUE);
    y += creditsH + S(10);

    int cmbModeW = std::min(S(280), std::max(S(180), contentW - modeLblW - orfixBtnW - rbBtnW - gap * 3));
    if (modeLblW + cmbModeW + orfixBtnW + rbBtnW + extBtnW + gap * 4 <= contentW) {
        int x = pad;
        MoveWindow(st->lblMode, x, y + (btnH - S(18)) / 2, modeLblW, S(18), TRUE);
        x += modeLblW + S(6);
        MoveWindow(st->cmbMode, x, y + (btnH - ctlH) / 2, cmbModeW, S(220), TRUE);
        x += cmbModeW + gap;
        MoveWindow(st->btnOrfixLib, x, y, orfixBtnW, btnH, TRUE);
        x += orfixBtnW + gap;
        MoveWindow(st->btnRollback, x, y, rbBtnW, btnH, TRUE);
        x += rbBtnW + gap;
        MoveWindow(st->btnExtTools, x, y, extBtnW, btnH, TRUE);
        y += btnH + S(10);
    } else {
        int row1CmbW = std::max(S(160), contentW - modeLblW - S(6));
        MoveWindow(st->lblMode, pad, y + (ctlH - S(18)) / 2, modeLblW, S(18), TRUE);
        MoveWindow(st->cmbMode, pad + modeLblW + S(6), y, row1CmbW, S(220), TRUE);
        y += ctlH + S(6);
        MoveWindow(st->btnOrfixLib, pad, y, orfixBtnW, btnH, TRUE);
        MoveWindow(st->btnRollback, pad + orfixBtnW + gap, y, rbBtnW, btnH, TRUE);
        if (pad + orfixBtnW + rbBtnW + extBtnW + gap * 2 <= pad + contentW) {
            MoveWindow(st->btnExtTools, pad + orfixBtnW + rbBtnW + gap * 2, y, extBtnW, btnH, TRUE);
        } else {
            y += btnH + S(6);
            MoveWindow(st->btnExtTools, pad, y, extBtnW, btnH, TRUE);
        }
        y += btnH + S(10);
    }

    int notesH = S(46);
    int botBlock = S(18) + S(4) + notesH + S(10) + btnH + S(8) + statusH + pad;
    int availMid = std::max(S(140), ch - y - botBlock);

    if (st->mode == (int)ModFixMode::ORFixComplex) {
        int secBtnH = std::max(S(26), btnH - S(4));
        int lblSecW = std::max(S(120), contentW - secAllW - secNoneW - gap * 2);
        MoveWindow(st->lblSections, pad, y + (secBtnH - S(18)) / 2, lblSecW, S(18), TRUE);
        MoveWindow(st->btnSecAll, pad + contentW - secAllW - secNoneW - S(6), y, secAllW, secBtnH, TRUE);
        MoveWindow(st->btnSecNone, pad + contentW - secNoneW, y, secNoneW, secBtnH, TRUE);
        y += secBtnH + S(6);

        int secLvH = std::min(S(180), std::max(S(95), (availMid - secBtnH - S(28)) * 42 / 100));
        MoveWindow(st->lvSections, pad, y, contentW, secLvH, TRUE);
        int c0 = std::max(S(120), contentW * 28 / 100);
        int c2 = S(78), c3 = S(82);
        int c1 = std::max(S(140), contentW - c0 - c2 - c3 - S(24));
        ListView_SetColumnWidth(st->lvSections, 0, c0);
        ListView_SetColumnWidth(st->lvSections, 1, c1);
        ListView_SetColumnWidth(st->lvSections, 2, c2);
        ListView_SetColumnWidth(st->lvSections, 3, c3);
        y += secLvH + S(10);
    } else if (UsesMasterIni(static_cast<ModFixMode>(st->mode))) {
        int cmbMasterW = std::max(S(150), contentW - masterLblW - browseW - gap * 2);
        MoveWindow(st->lblMaster, pad, y + (ctlH - S(18)) / 2, masterLblW, S(18), TRUE);
        MoveWindow(st->cmbMaster, pad + masterLblW + S(6), y, cmbMasterW, S(220), TRUE);
        MoveWindow(st->btnMasterBrowse, pad + contentW - browseW, y + (ctlH - btnH) / 2, browseW, btnH, TRUE);
        y += std::max(ctlH, btnH) + S(6);

        if (IsMergeMode(static_cast<ModFixMode>(st->mode))) {
            int keyEditW = std::min(S(240), std::max(S(120), contentW - keyLblW - S(6)));
            MoveWindow(st->lblCycleKey, pad, y + (ctlH - S(18)) / 2, keyLblW, S(18), TRUE);
            MoveWindow(st->editCycleKey, pad + keyLblW + S(6), y, keyEditW, ctlH, TRUE);
            y += ctlH + S(8);

            int subBtnH = std::max(S(26), btnH - S(4));
            int lblSubW = std::max(S(120), contentW - subBrowseW - gap);
            MoveWindow(st->lblSubInis, pad, y + (subBtnH - S(18)) / 2, lblSubW, S(18), TRUE);
            MoveWindow(st->btnSubBrowse, pad + contentW - subBrowseW, y, subBrowseW, subBtnH, TRUE);
            y += subBtnH + S(6);

            int subLvH = std::min(S(155), std::max(S(85), (availMid - std::max(ctlH, btnH) - ctlH - subBtnH - S(40)) * 42 / 100));
            MoveWindow(st->lvSubInis, pad, y, contentW, subLvH, TRUE);
            int sc1 = S(96);
            int sc0 = std::max(S(180), contentW - sc1 - S(24));
            ListView_SetColumnWidth(st->lvSubInis, 0, sc0);
            ListView_SetColumnWidth(st->lvSubInis, 1, sc1);
            y += subLvH + S(10);
        }
    } else {
        MoveWindow(st->lblModeDesc, pad, y, contentW, descH, TRUE);
        y += descH + S(8);
    }

    MoveWindow(st->lblPreview, pad, y, contentW, S(18), TRUE);
    y += S(18) + S(4);

    int prevLvH = std::max(S(95), ch - y - botBlock);
    MoveWindow(st->lvPreview, pad, y, contentW, prevLvH, TRUE);
    int pc0 = std::max(S(110), contentW * 19 / 100);
    int pc1 = S(52);
    int pc2 = S(105);
    int rem = std::max(S(160), contentW - pc0 - pc1 - pc2 - S(24));
    int pc3 = rem / 2;
    int pc4 = rem - pc3;
    ListView_SetColumnWidth(st->lvPreview, 0, pc0);
    ListView_SetColumnWidth(st->lvPreview, 1, pc1);
    ListView_SetColumnWidth(st->lvPreview, 2, pc2);
    ListView_SetColumnWidth(st->lvPreview, 3, pc3);
    ListView_SetColumnWidth(st->lvPreview, 4, pc4);
    y += prevLvH + S(8);

    MoveWindow(st->lblNotes, pad, y, contentW, S(18), TRUE);
    y += S(18) + S(4);
    MoveWindow(st->editNotes, pad, y, contentW, notesH, TRUE);
    y += notesH + S(10);

    MoveWindow(st->btnPreview, pad, y, previewBtnW, btnH, TRUE);
    MoveWindow(st->btnApply, pad + previewBtnW + gap, y, applyBtnW, btnH, TRUE);
    MoveWindow(st->btnClose, std::max(pad + previewBtnW + applyBtnW + gap * 2, pad + contentW - closeBtnW), y, closeBtnW, btnH, TRUE);
    y += btnH + S(8);

    MoveWindow(st->lblStatus, pad, y, contentW, statusH, TRUE);
}

void RefreshModFixTheme(HWND hwnd, ModFixState* st) {
    if (!st) return;
    SetWindowTextW(hwnd, TT("modfix.title", L"Công cụ sửa mod (3Dmigoto)", L"Mod Repair Tools (3Dmigoto)"));

    SetFont(st->lblMod, Th().fontBold ? Th().fontBold : Th().font);
    SetFont(st->lblCredits, Th().fontSmall ? Th().fontSmall : Th().font);
    SetFont(st->lblMode, Th().font);
    SetFont(st->cmbMode, Th().font);
    SetFont(st->lblModeDesc, Th().fontSmall ? Th().fontSmall : Th().font);
    SetFont(st->lblSections, Th().font);
    SetFont(st->lblMaster, Th().font);
    SetFont(st->cmbMaster, Th().font);
    SetFont(st->lblCycleKey, Th().font);
    SetFont(st->editCycleKey, Th().font);
    SetFont(st->lblSubInis, Th().font);
    SetFont(st->lblPreview, Th().fontBold ? Th().fontBold : Th().font);
    SetFont(st->lblNotes, Th().fontSmall ? Th().fontSmall : Th().font);
    SetFont(st->editNotes, Th().fontSmall ? Th().fontSmall : Th().font);
    SetFont(st->lblStatus, Th().fontSmall ? Th().fontSmall : Th().font);

    SendMessageW(st->cmbMode, WM_YOMI_THEME, 0, 0);
    SendMessageW(st->cmbMaster, WM_YOMI_THEME, 0, 0);
    SendMessageW(st->editCycleKey, WM_YOMI_THEME, 0, 0);
    SendMessageW(st->editNotes, WM_YOMI_THEME, 0, 0);

    SetWindowTextW(st->lblCredits, TT(
        "modfix.credits",
        L"Tác giả gốc (dùng với sự cho phép 29/11/2026): Flying Edelweiss / wonidie66, LeoTools, Sanddino, ZaRe4p3r, beast_w11 / CODER-T101, SilentNightSound, golanah921, Freyzer, KawaiiBiscuit, reynal.ivan, usio0.",
        L"Original authors (used with permission, 29/11/2026): Flying Edelweiss / wonidie66, LeoTools, Sanddino, ZaRe4p3r, beast_w11 / CODER-T101, SilentNightSound, golanah921, Freyzer, KawaiiBiscuit, reynal.ivan, usio0."));
    SetWindowTextW(st->lblMode, TT("modfix.mode_label", L"Chế độ:", L"Mode:"));
    SetWindowTextW(st->lblSections, TT("modfix.sections_label", L"Chọn các section áp dụng ORFix:", L"Select sections to apply ORFix:"));
    SetWindowTextW(st->lblMaster, TT("modfix.master_label", L"Master .ini:", L"Master .ini:"));
    SetWindowTextW(st->lblCycleKey, TT("modfix.cycle_key_label", L"Phím đổi:", L"Cycle key:"));
    SetWindowTextW(st->lblSubInis, TT("modfix.subinis_label", L"Chọn các tệp .ini con để gộp:", L"Select sub .ini files to merge:"));
    SetWindowTextW(st->lblPreview, TT("modfix.preview_label", L"Bảng xem trước / kết quả:", L"Preview / Results:"));
    SetWindowTextW(st->lblNotes, TT("modfix.notes_label", L"Ghi chú:", L"Notes:"));

    int curMode = st->mode;
    SendMessageW(st->cmbMode, CB_RESETCONTENT, 0, 0);
    SendMessageW(st->cmbMode, CB_ADDSTRING, 0, (LPARAM)TT("modfix.mode_orfix", L"ORFix / NNFix", L"ORFix / NNFix"));
    SendMessageW(st->cmbMode, CB_ADDSTRING, 0, (LPARAM)TT("modfix.mode_orfix_complex", L"ORFix cho mod nhiều toggle", L"ORFix for complex toggle mods"));
    SendMessageW(st->cmbMode, CB_ADDSTRING, 0, (LPARAM)TT("modfix.mode_facefix", L"Face Fix", L"Face Fix"));
    SendMessageW(st->cmbMode, CB_ADDSTRING, 0, (LPARAM)TT("modfix.mode_slot57", L"Sửa mod 5.7", L"Fix 5.7 mod"));
    SendMessageW(st->cmbMode, CB_ADDSTRING, 0, (LPARAM)TT("modfix.mode_slot57_undo", L"Hoàn tác 5.7", L"Undo 5.7 fix"));
    SendMessageW(st->cmbMode, CB_ADDSTRING, 0, (LPARAM)TT("modfix.mode_merge_skins", L"Gộp skin (Add_Skin)", L"Merge skins (Add_Skin)"));
    SendMessageW(st->cmbMode, CB_ADDSTRING, 0, (LPARAM)TT("modfix.keep_transparency", L"Gộp giữ trong suốt", L"Merge preserving transparency"));
    auto addMode = [&](ModFixMode mode, const wchar_t* title) {
        LRESULT row = SendMessageW(st->cmbMode, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(title));
        if (row >= 0) SendMessageW(st->cmbMode, CB_SETITEMDATA, row, static_cast<LPARAM>(mode));
    };
    for (int row = 0; row <= (int)ModFixMode::KeepTransparency; ++row)
        SendMessageW(st->cmbMode, CB_SETITEMDATA, row, row);
    if (IEquals(st->game.id, L"gi"))
        addMode(ModFixMode::Gi41, TT("modfix.gi41", L"Sửa mod 4.1 (GB 14912)", L"Fix 4.1 mods (GB 14912)"));
    if (IEquals(st->game.id, L"gi"))
        addMode(ModFixMode::Gi72, TT("modfix.gi72", L"Sửa mod 7.2 (GB 16433)", L"Fix 7.2 mods (GB 16433)"));
    if (Cfg().showNsfw)
        addMode(ModFixMode::NsfwToggle, TT("modfix.nsfw_toggle", L"NSFW ON/OFF cho skin gộp (GB 16145)", L"NSFW ON/OFF for merged skins (GB 16145)"));
    LRESULT rows = SendMessageW(st->cmbMode, CB_GETCOUNT, 0, 0);
    LRESULT selected = 0;
    for (LRESULT row = 0; row < rows; ++row)
        if (SendMessageW(st->cmbMode, CB_GETITEMDATA, row, 0) == curMode) selected = row;
    st->mode = (int)SendMessageW(st->cmbMode, CB_GETITEMDATA, selected, 0);
    SendMessageW(st->cmbMode, CB_SETCURSEL, selected, 0);

    SetRowTitle(st->btnOrfixLib, TT("modfix.btn_orfix_lib", L"Cài / Cập nhật ORFix.ini", L"Install / Update ORFix.ini"));
    SetRowTitle(st->btnRollback, TT("modfix.btn_rollback", L"Khôi phục bản trước", L"Rollback previous backup"));
    SetRowTitle(st->btnExtTools, TT("modfix.btn_ext", L"Công cụ gốc (chạy trong thư mục mod)…", L"Original tools (run in mod folder)…"));
    SetRowTitle(st->btnSecAll, TT("modfix.sec_select_all", L"Chọn tất cả", L"Select all"));
    SetRowTitle(st->btnSecNone, TT("modfix.sec_clear_all", L"Bỏ chọn", L"Clear all"));
    SetRowTitle(st->btnMasterBrowse, T("app.browse"));
    SetRowTitle(st->btnSubBrowse, TT("modfix.add_sub_ini", L"Thêm .ini…", L"Add .ini…"));
    SetRowTitle(st->btnPreview, TT("modfix.btn_preview", L"Xem trước", L"Preview"));
    SetRowTitle(st->btnApply, T("app.apply"));
    SetRowTitle(st->btnClose, T("app.close"));
    SetRowAccent(st->btnApply, st->game.accent);

    ThemeListView(st->lvSections);
    ThemeListView(st->lvSubInis);
    ThemeListView(st->lvPreview);
    SetupModFixColumns(st);
    UpdateModFixModeVisibility(st);
    UpdateModFixButtons(st);
    LayoutModFixDialog(hwnd, st);
    InvalidateRect(hwnd, nullptr, TRUE);
}

void StartLoadFixSectionsAsync(HWND hwnd, ModFixState* st) {
    if (!st || st->busy) return;
    st->busy = true;
    st->statusIsSuccess = false;
    st->statusIsError = false;
    UpdateModFixButtons(st);
    SetWindowTextW(st->lblStatus, TT("modfix.loading_sections", L"Đang quét danh sách section…", L"Scanning sections…"));

    std::wstring modDir = st->modDir;
    auto alive = st->alive;
    std::thread([alive, hwnd, modDir]() {
        auto* secs = new std::vector<FixSection>(ListFixSections(modDir));
        if (!*alive) {
            delete secs;
            return;
        }
        if (!PostMessageW(hwnd, WM_MF_SECTIONS_DONE, 0, reinterpret_cast<LPARAM>(secs))) {
            delete secs;
        }
    }).detach();
}

void StartEnsureORFixLibAsync(HWND hwnd, ModFixState* st) {
    if (!st || st->busy) return;
    st->busy = true;
    st->statusIsSuccess = false;
    st->statusIsError = false;
    UpdateModFixButtons(st);
    SetWindowTextW(st->lblStatus, T("app.working"));

    GameDef g = st->game;
    auto alive = st->alive;
    std::thread([alive, hwnd, g]() {
        std::wstring ver, err;
        bool ok = EnsureORFixLibrary(g, ver, err);
        if (!*alive) return;
        auto* msg = new ModFixOrfixLibMsg{ ok, std::move(ver), std::move(err) };
        if (!PostMessageW(hwnd, WM_MF_ORFIX_DONE, 0, reinterpret_cast<LPARAM>(msg))) {
            delete msg;
        }
    }).detach();
}

void StartRollbackModFixAsync(HWND hwnd, ModFixState* st) {
    if (!st || st->busy) return;
    if (!HasModFixBackup(st->modDir)) {
        UpdateModFixButtons(st);
        return;
    }
    int ans = MessageBoxW(
        hwnd,
        TT("modfix.rollback_confirm",
           L"Khôi phục lại toàn bộ tệp .ini từ bản sao lưu gần nhất của mod này?",
           L"Restore .ini files from the latest backup of this mod?"),
        TT("modfix.title", L"Công cụ sửa mod (3Dmigoto)", L"Mod Repair Tools (3Dmigoto)"),
        MB_YESNO | MB_ICONQUESTION);
    if (ans != IDYES) return;

    st->busy = true;
    st->statusIsSuccess = false;
    st->statusIsError = false;
    UpdateModFixButtons(st);
    SetWindowTextW(st->lblStatus, T("app.working"));

    std::wstring modDir = st->modDir;
    auto alive = st->alive;
    std::thread([alive, hwnd, modDir]() {
        std::wstring err;
        bool ok = RollbackModFix(modDir, err);
        if (!*alive) return;
        auto* msg = new ModFixRollbackMsg{ ok, std::move(err) };
        if (!PostMessageW(hwnd, WM_MF_ROLLBACK_DONE, 0, reinterpret_cast<LPARAM>(msg))) {
            delete msg;
        }
    }).detach();
}

// 0.0.9: original GameBanana tools that only work when started inside the mod folder (Yomi-Game-Mod-Fix tools.json)
void StartExternalToolAsync(HWND hwnd, ModFixState* st) {
    if (!st || st->busy) return;
    if (st->modDir.empty() || !IsDir(st->modDir) || IEquals(st->modDir, ModsDir(st->game))) {
        Msg(hwnd, TT("modfix.select_one_mod", L"Vui lòng chọn đúng 1 mod trong danh sách trước khi mở Công cụ sửa mod.",
                     L"Please select exactly 1 mod from the list before opening Mod Repair Tools."), MB_OK | MB_ICONWARNING);
        return;
    }
    auto tools = ExternalToolsFor(st->game);
    if (tools.empty()) {
        Msg(hwnd, TT("ext.none", L"Chưa có công cụ gốc nào cho game này trong danh mục Yomi-Game-Mod-Fix.",
                     L"No original tools for this game in the Yomi-Game-Mod-Fix catalog yet."), MB_OK | MB_ICONINFORMATION);
        return;
    }
    const bool vi = Cfg().lang == 0;
    HMENU menu = CreatePopupMenu();
    if (!menu) return;
    for (size_t i = 0; i < tools.size(); ++i) {
        std::wstring item = (vi ? tools[i].nameVi : tools[i].nameEn) + (tools[i].author.empty() ? L"" : L"  —  " + tools[i].author);
        AppendMenuW(menu, MF_STRING, (UINT_PTR)(i + 1), item.c_str());
    }
    RECT r{};
    GetWindowRect(st->btnExtTools, &r);
    UINT cmd = TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_NONOTIFY, r.left, r.bottom, 0, hwnd, nullptr);
    DestroyMenu(menu);
    if (cmd < 1 || cmd > tools.size()) return;
    ExternalToolInfo t = tools[cmd - 1];
    std::wstring name = vi ? t.nameVi : t.nameEn, note = vi ? t.noteVi : t.noteEn;
    std::wstring q = name + (t.author.empty() ? L"" : L" (" + t.author + L")") + L"\n\n" +
        TT("ext.confirm1", L"Đây là công cụ gốc của tác giả bên thứ ba, chạy trực tiếp trong thư mục mod:\n",
                           L"This is the original third-party tool. It runs directly inside the mod folder:\n") + st->modDir + L"\n\n" +
        TT("ext.confirm2", L"Launcher sẽ tải tệp từ Release của Yomi-Game-Mod-Fix, kiểm tra SHA-256 và sao lưu toàn bộ thư mục mod trước khi chạy.",
                           L"The launcher downloads it from the Yomi-Game-Mod-Fix release, checks SHA-256 and backs up the whole mod folder first.") +
        (note.empty() ? L"" : L"\n\n" + note) + L"\n\n" + TT("ext.confirm3", L"Tiếp tục?", L"Continue?");
    if (MessageBoxW(hwnd, q.c_str(), TT("modfix.title", L"Công cụ sửa mod (3Dmigoto)", L"Mod Repair Tools (3Dmigoto)"), MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    st->busy = true;
    st->statusIsSuccess = st->statusIsError = false;
    UpdateModFixButtons(st);
    SetWindowTextW(st->lblStatus, T("app.working"));
    std::wstring modDir = st->modDir;
    auto alive = st->alive;
    std::thread([alive, hwnd, modDir, t, name]() {
        std::wstring info;
        bool ok = RunExternalTool(t, modDir, nullptr, info);
        if (!*alive) return;
        auto* msg = new ModFixExtMsg{ ok, name, info };
        if (!PostMessageW(hwnd, WM_MF_EXT_DONE, 0, reinterpret_cast<LPARAM>(msg))) delete msg;
    }).detach();
}

void StartRunModFixAsync(HWND hwnd, ModFixState* st, bool preview) {
    if (!st || st->busy) return;
    if (st->modDir.empty() || !IsDir(st->modDir) || IEquals(st->modDir, ModsDir(st->game))) {
        Msg(hwnd,
            TT("modfix.select_one_mod",
               L"Vui lòng chọn đúng 1 mod trong danh sách trước khi mở Công cụ sửa mod.",
               L"Please select exactly 1 mod from the list before opening Mod Repair Tools."),
            MB_OK | MB_ICONWARNING);
        return;
    }

    ModFixMode mode = (ModFixMode)st->mode;

    if (mode == ModFixMode::FaceFix) {
        const wchar_t* confirmTxt = preview
            ? TT("modfix.facefix_confirm_preview",
                 L"Face Fix dành riêng cho mod khuôn mặt nhân vật bị lỗi mất trang điểm hoặc vòng tròn. Bạn có muốn xem trước thay đổi Face Fix cho mod này không?",
                 L"Face Fix is intended for character face mods with vanishing makeup or ring artifacts. Preview Face Fix changes for this mod?")
            : TT("modfix.facefix_confirm_apply",
                 L"Face Fix sẽ sửa dòng face Diffuse sang 'this =' trong các tệp .ini của mod (có sao lưu để khôi phục). Bạn có chắc muốn áp dụng Face Fix không?",
                 L"Face Fix will rewrite face Diffuse lines to 'this =' in the mod's .ini files (with backup for rollback). Apply Face Fix now?");
        int ans = MessageBoxW(
            hwnd,
            confirmTxt,
            TT("modfix.title", L"Công cụ sửa mod (3Dmigoto)", L"Mod Repair Tools (3Dmigoto)"),
            MB_YESNO | MB_ICONQUESTION);
        if (ans != IDYES) return;
    }

    std::vector<FixSection> chosenSections;
    if (mode == ModFixMode::ORFixComplex) {
        int count = ListView_GetItemCount(st->lvSections);
        for (int r = 0; r < count; ++r) {
            if (!ListView_GetCheckState(st->lvSections, r)) continue;
            LVITEMW it{};
            it.mask = LVIF_PARAM;
            it.iItem = r;
            if (ListView_GetItem(st->lvSections, &it)) {
                int idx = (int)it.lParam;
                if (idx >= 0 && idx < (int)st->sections.size()) {
                    chosenSections.push_back(st->sections[(size_t)idx]);
                }
            }
        }
        if (chosenSections.empty()) {
            Msg(hwnd,
                TT("modfix.no_section_selected",
                   L"Vui lòng tick chọn ít nhất 1 section để xử lý.",
                   L"Please check at least 1 section to process."),
                MB_OK | MB_ICONINFORMATION);
            return;
        }
    }

    std::wstring masterIni, cycleKey;
    std::vector<std::wstring> subInis;
    if (UsesMasterIni(mode)) {
        masterIni = SelectedMasterIniPath(st);
        if (masterIni.empty() || !PathExists(masterIni)) {
            Msg(hwnd,
                TT("modfix.need_master_ini",
                   L"Vui lòng chọn tệp master .ini hợp lệ.",
                   L"Please select a valid master .ini file."),
                MB_OK | MB_ICONINFORMATION);
            return;
        }
    }
    if (mode == ModFixMode::NsfwToggle) {
        if (!Cfg().showNsfw) return;
        const bool previewed = st->hasReport && st->lastWasPreview && !st->statusIsError;
        if (!preview && (!previewed || Msg(hwnd,
            TT("modfix.apply_nsfw", L"Áp dụng thay đổi NSFW ON/OFF đã xem trước?", L"Apply the previewed NSFW ON/OFF changes?"),
            MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)) {
            if (!previewed) Msg(hwnd, TT("modfix.preview_first", L"Hãy xem trước thay đổi.", L"Preview the changes first."));
            return;
        }
    }
    if (IsMergeMode(mode)) {
        int keyLen = GetWindowTextLengthW(st->editCycleKey);
        if (keyLen > 0) {
            cycleKey.resize((size_t)keyLen + 1, L'\0');
            GetWindowTextW(st->editCycleKey, &cycleKey[0], keyLen + 1);
            cycleKey.resize((size_t)keyLen);
        }
        cycleKey = TrimW(cycleKey);
        if (cycleKey.empty()) {
            Msg(hwnd,
                TT("modfix.need_cycle_key",
                   L"Vui lòng nhập phím đổi (ví dụ: VK_RIGHT hoặc ctrl 1).",
                   L"Please enter a cycle key (e.g. VK_RIGHT or ctrl 1)."),
                MB_OK | MB_ICONINFORMATION);
            return;
        }
        int subCount = ListView_GetItemCount(st->lvSubInis);
        for (int r = 0; r < subCount; ++r) {
            if (!ListView_GetCheckState(st->lvSubInis, r)) continue;
            LVITEMW it{};
            it.mask = LVIF_PARAM;
            it.iItem = r;
            if (ListView_GetItem(st->lvSubInis, &it)) {
                int idx = (int)it.lParam;
                if (idx >= 0 && idx < (int)st->iniFiles.size()) {
                    const std::wstring& p = st->iniFiles[(size_t)idx].fullPath;
                    if (!IEquals(p, masterIni)) {
                        subInis.push_back(p);
                    }
                }
            }
        }
        if (subInis.empty()) {
            Msg(hwnd,
                TT("modfix.need_sub_inis",
                   L"Vui lòng chọn ít nhất 1 tệp .ini con (khác master .ini) để gộp.",
                   L"Please select at least 1 sub .ini file (different from master .ini) to merge."),
                MB_OK | MB_ICONINFORMATION);
            return;
        }
    }

    st->busy = true;
    st->statusIsSuccess = false;
    st->statusIsError = false;
    UpdateModFixButtons(st);
    SetWindowTextW(st->lblStatus, T("app.working"));

    GameDef g = st->game;
    std::wstring modDir = st->modDir;
    auto alive = st->alive;
    std::thread([alive, hwnd, g, modDir, mode, preview,
                 chosenSections = std::move(chosenSections),
                 masterIni = std::move(masterIni),
                 subInis = std::move(subInis),
                 cycleKey = std::move(cycleKey)]() {
        ModFixReport rep;
        std::wstring err;
        bool ok = false;
        bool isMerge = IsMergeMode(mode);
        if (isMerge) {
            ok = MergeSkinsIntoMaster2(masterIni, subInis, cycleKey, mode == ModFixMode::KeepTransparency, preview, rep, err);
        } else if (mode == ModFixMode::NsfwToggle) {
            ok = ApplyNsfwToggle(g, masterIni, L"n", false, preview, rep, err);
        } else {
            ModFixKind kind = ModFixKind::ORFix;
            switch (mode) {
            case ModFixMode::ORFix:        kind = ModFixKind::ORFix; break;
            case ModFixMode::ORFixComplex: kind = ModFixKind::ORFixComplex; break;
            case ModFixMode::FaceFix:      kind = ModFixKind::FaceFix; break;
            case ModFixMode::Slot57:       kind = ModFixKind::Slot57; break;
            case ModFixMode::Slot57Undo:   kind = ModFixKind::Slot57Undo; break;
            case ModFixMode::Gi41:         kind = ModFixKind::Gi41; break;
            case ModFixMode::Gi72:         kind = ModFixKind::Gi72; break;
            default: break;
            }
            const std::vector<FixSection>* pSecs = (mode == ModFixMode::ORFixComplex) ? &chosenSections : nullptr;
            ok = RunModFix(g, modDir, kind, preview, rep, err, pSecs);
        }
        if (!*alive) return;
        auto* msg = new ModFixRunResultMsg{ preview, ok, isMerge, std::move(rep), std::move(err) };
        if (!PostMessageW(hwnd, WM_MF_RUN_DONE, 0, reinterpret_cast<LPARAM>(msg))) {
            delete msg;
        }
    }).detach();
}

LRESULT CALLBACK ModFixWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<ModFixState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        st = reinterpret_cast<ModFixState*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
        if (!st) return 0;

        HINSTANCE hi = g_hInst ? g_hInst : GetModuleHandleW(nullptr);
        std::wstring modTitle = L"Mod: " + st->mod.displayName + L"  (" + st->modDir + L")";
        st->lblMod = CreateLabel(hwnd, ID_MF_LBL_MOD, modTitle, Th().fontBold ? Th().fontBold : Th().font);

        st->lblCredits = CreateWindowExW(
            0, L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_OWNERDRAW | SS_NOPREFIX,
            0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_MF_LBL_CREDITS, hi, nullptr);

        st->lblMode = CreateLabel(hwnd, ID_MF_LBL_MODE, L"");
        st->cmbMode = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 220, 220, hwnd, (HMENU)(INT_PTR)ID_MF_CMB_MODE, hi, nullptr);
        SetFont(st->cmbMode, Th().font);
        MakeRoundedInput(st->cmbMode);

        st->btnOrfixLib = CreateRow(hwnd, ID_MF_BTN_ORFIX_LIB, RowKind::Button, L"");
        st->btnRollback = CreateRow(hwnd, ID_MF_BTN_ROLLBACK, RowKind::Button, L"");
        st->btnExtTools = CreateRow(hwnd, ID_MF_BTN_EXTTOOLS, RowKind::Button, L"");   // 0.0.9

        st->lblModeDesc = CreateWindowExW(
            0, L"STATIC", L"",
            WS_CHILD | SS_LEFT | SS_NOPREFIX,
            0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_MF_LBL_MODE_DESC, hi, nullptr);

        st->lblSections = CreateLabel(hwnd, ID_MF_LBL_SECTIONS, L"");
        st->btnSecAll = CreateRow(hwnd, ID_MF_BTN_SEC_ALL, RowKind::Button, L"");
        st->btnSecNone = CreateRow(hwnd, ID_MF_BTN_SEC_NONE, RowKind::Button, L"");
        st->lvSections = CreateListView(hwnd, ID_MF_LV_SECTIONS, true);

        st->lblMaster = CreateLabel(hwnd, ID_MF_LBL_MASTER, L"");
        st->cmbMaster = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 220, 220, hwnd, (HMENU)(INT_PTR)ID_MF_CMB_MASTER, hi, nullptr);
        SetFont(st->cmbMaster, Th().font);
        MakeRoundedInput(st->cmbMaster);
        st->btnMasterBrowse = CreateRow(hwnd, ID_MF_BTN_MASTER_BROWSE, RowKind::Button, T("app.browse"));

        st->lblCycleKey = CreateLabel(hwnd, ID_MF_LBL_CYCLE_KEY, L"");
        st->editCycleKey = CreateEdit(hwnd, ID_MF_EDIT_CYCLE_KEY, L"VK_RIGHT");
        MakeRoundedInput(st->editCycleKey);

        st->lblSubInis = CreateLabel(hwnd, ID_MF_LBL_SUBINIS, L"");
        st->btnSubBrowse = CreateRow(hwnd, ID_MF_BTN_SUB_BROWSE, RowKind::Button, L"");
        st->lvSubInis = CreateListView(hwnd, ID_MF_LV_SUBINIS, true);

        st->lblPreview = CreateLabel(hwnd, ID_MF_LBL_PREVIEW, L"");
        st->lvPreview = CreateListView(hwnd, ID_MF_LV_PREVIEW, false);
        st->lblNotes = CreateLabel(hwnd, ID_MF_LBL_NOTES, L"");
        st->editNotes = CreateEdit(hwnd, ID_MF_EDIT_NOTES, L"", true, true);
        MakeRoundedInput(st->editNotes);

        st->btnPreview = CreateRow(hwnd, ID_MF_BTN_PREVIEW, RowKind::Button, L"");
        st->btnApply = CreateRow(hwnd, ID_MF_BTN_APPLY, RowKind::Button, T("app.apply"), L"", true);
        st->btnClose = CreateRow(hwnd, ID_MF_BTN_CLOSE, RowKind::Button, T("app.close"));
        st->lblStatus = CreateLabel(hwnd, ID_MF_LBL_STATUS, T("app.ready"), Th().fontSmall);

        ReloadMergeIniControls(st);
        RefreshModFixTheme(hwnd, st);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        RECT wa{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = std::min<LONG>(S(640), std::max<LONG>(S(480), wa.right - wa.left - S(20)));
        mmi->ptMinTrackSize.y = std::min<LONG>(S(500), std::max<LONG>(S(400), wa.bottom - wa.top - S(20)));
        return 0;
    }
    case WM_SIZE:
        LayoutModFixDialog(hwnd, st);
        return 0;
    case WM_YOMI_THEME:
        RefreshModFixTheme(hwnd, st);
        return 0;
    case WM_ERASEBKGND: {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(reinterpret_cast<HDC>(wParam), &rc, Th().bgBrush);
        return 1;
    }
    case WM_DRAWITEM: {
        auto* dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lParam);
        if (dis && dis->CtlID == ID_MF_LBL_CREDITS) {
            DrawModFixCreditsBanner(dis);
            return TRUE;
        }
        if (HandleDrawItem(dis)) return TRUE;
        break;
    }
    case WM_CTLCOLORSTATIC:
        if (st && (HWND)lParam == st->lblStatus) {
            COLORREF col = st->statusIsError ? Th().danger : (st->statusIsSuccess ? Th().success : Th().subtext);
            SetTextColor((HDC)wParam, col);
            SetBkColor((HDC)wParam, Th().bg);
            SetBkMode((HDC)wParam, TRANSPARENT);
            return (LRESULT)Th().bgBrush;
        }
        if (st && ((HWND)lParam == st->lblModeDesc || (HWND)lParam == st->lblNotes)) {
            SetTextColor((HDC)wParam, Th().subtext);
            SetBkColor((HDC)wParam, Th().bg);
            SetBkMode((HDC)wParam, TRANSPARENT);
            return (LRESULT)Th().bgBrush;
        }
        return HandleCtlColor(msg, wParam, lParam);
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wParam, lParam);
    case WM_MF_SECTIONS_DONE: {
        std::unique_ptr<std::vector<FixSection>> secs(reinterpret_cast<std::vector<FixSection>*>(lParam));
        if (st && secs) {
            st->busy = false;
            st->sectionsLoaded = true;
            st->sections = std::move(*secs);
            PopulateModFixSectionsList(st);
            if (st->sections.empty()) {
                st->statusIsSuccess = false;
                st->statusIsError = false;
                SetWindowTextW(st->lblStatus, TT("modfix.no_sections",
                    L"Không tìm thấy section [TextureOverride*] / [CommandList*] có ps-t phù hợp.",
                    L"No matching [TextureOverride*] / [CommandList*] sections with ps-t bindings found."));
            } else {
                SetWindowTextW(st->lblStatus, T("app.ready"));
            }
            UpdateModFixButtons(st);
            InvalidateRect(st->lblStatus, nullptr, TRUE);
        }
        return 0;
    }
    case WM_MF_RUN_DONE: {
        std::unique_ptr<ModFixRunResultMsg> res(reinterpret_cast<ModFixRunResultMsg*>(lParam));
        if (st && res) {
            st->busy = false;
            st->lastReport = res->rep;
            st->lastWasPreview = res->preview;
            st->hasReport = true;
            PopulateModFixPreviewList(st, st->lastReport);

            if (!res->ok) {
                st->statusIsSuccess = false;
                st->statusIsError = true;
                std::wstring errText = res->err.empty() ? T("err.unknown") : res->err;
                SetWindowTextW(st->lblStatus, errText.c_str());
                UpdateModFixButtons(st);
                InvalidateRect(st->lblStatus, nullptr, TRUE);
                Msg(hwnd, errText, MB_OK | MB_ICONERROR);
                return 0;
            }

            st->statusIsSuccess = !res->preview;
            st->statusIsError = false;
            std::wstring summary = FormatModFixSummaryText(res->preview, st->lastReport);
            if (st->lastReport.changes.empty() && st->lastReport.notes.empty()) {
                summary += L" " + std::wstring(TT("modfix.no_changes", L"Không có thay đổi nào cần áp dụng.", L"No changes needed."));
            }
            SetWindowTextW(st->lblStatus, summary.c_str());
            InvalidateRect(st->lblStatus, nullptr, TRUE);

            if (!res->preview) {
                if (res->isMerge) {
                    ReloadMergeIniControls(st);
                }
                if (st->mode == (int)ModFixMode::ORFixComplex) {
                    st->sectionsLoaded = false;
                    StartLoadFixSectionsAsync(hwnd, st);
                }
                NotifyGamePageRefresh();
                if (Cfg().modAutoReload && IsGameRunning(st->game)) {
                    GameDef gCopy = st->game;
                    std::thread([gCopy]() { SendReloadKey(gCopy); }).detach();
                }
            }
            UpdateModFixButtons(st);
        }
        return 0;
    }
    case WM_MF_ORFIX_DONE: {
        std::unique_ptr<ModFixOrfixLibMsg> res(reinterpret_cast<ModFixOrfixLibMsg*>(lParam));
        if (st && res) {
            st->busy = false;
            UpdateModFixButtons(st);
            if (res->ok) {
                st->statusIsSuccess = true;
                st->statusIsError = false;
                std::wstring verText = res->version.empty() ? L"ORFix.ini" : res->version;
                std::wstring msgTxt = FormatSafe1TT(
                    "modfix.orfix_lib_ok",
                    L"Đã cài / cập nhật ORFix.ini thành công (phiên bản: %s).",
                    L"ORFix.ini installed / updated successfully (version: %s).",
                    verText);
                SetWindowTextW(st->lblStatus, msgTxt.c_str());
                InvalidateRect(st->lblStatus, nullptr, TRUE);
                Msg(hwnd, msgTxt, MB_OK | MB_ICONINFORMATION);
            } else {
                st->statusIsSuccess = false;
                st->statusIsError = true;
                std::wstring errText = res->err.empty() ? T("err.unknown") : res->err;
                SetWindowTextW(st->lblStatus, errText.c_str());
                InvalidateRect(st->lblStatus, nullptr, TRUE);
                Msg(hwnd, errText, MB_OK | MB_ICONWARNING);
            }
        }
        return 0;
    }
    case WM_MF_EXT_DONE: {   // 0.0.9
        std::unique_ptr<ModFixExtMsg> res(reinterpret_cast<ModFixExtMsg*>(lParam));
        if (st && res) {
            st->busy = false;
            st->statusIsSuccess = res->ok;
            st->statusIsError = !res->ok;
            std::wstring txt = res->ok
                ? std::wstring(TT("ext.started", L"Đã chạy ", L"Started ")) + res->name +
                  TT("ext.started2", L" trong thư mục mod. Sao lưu: ", L" in the mod folder. Backup: ") + res->info
                : res->name + L": " + res->info;
            SetWindowTextW(st->lblStatus, txt.c_str());
            InvalidateRect(st->lblStatus, nullptr, TRUE);
            UpdateModFixButtons(st);
            if (res->ok) NotifyGamePageRefresh();
        }
        return 0;
    }
    case WM_MF_ROLLBACK_DONE: {
        std::unique_ptr<ModFixRollbackMsg> res(reinterpret_cast<ModFixRollbackMsg*>(lParam));
        if (st && res) {
            st->busy = false;
            if (res->ok) {
                st->statusIsSuccess = true;
                st->statusIsError = false;
                st->hasReport = false;
                ListView_DeleteAllItems(st->lvPreview);
                SetWindowTextW(st->editNotes, L"");
                const wchar_t* okTxt = TT("modfix.rollback_ok",
                                          L"Đã khôi phục bản sao lưu gần nhất thành công.",
                                          L"Successfully rolled back to the latest backup.");
                SetWindowTextW(st->lblStatus, okTxt);
                InvalidateRect(st->lblStatus, nullptr, TRUE);
                ReloadMergeIniControls(st);
                if (st->mode == (int)ModFixMode::ORFixComplex) {
                    st->sectionsLoaded = false;
                    StartLoadFixSectionsAsync(hwnd, st);
                }
                NotifyGamePageRefresh();
                if (Cfg().modAutoReload && IsGameRunning(st->game)) {
                    GameDef gCopy = st->game;
                    std::thread([gCopy]() { SendReloadKey(gCopy); }).detach();
                }
            } else {
                st->statusIsSuccess = false;
                st->statusIsError = true;
                std::wstring errText = res->err.empty() ? T("err.unknown") : res->err;
                SetWindowTextW(st->lblStatus, errText.c_str());
                InvalidateRect(st->lblStatus, nullptr, TRUE);
                Msg(hwnd, errText, MB_OK | MB_ICONERROR);
            }
            UpdateModFixButtons(st);
        }
        return 0;
    }
    case WM_COMMAND: {
        if (!st) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if (id == ID_MF_CMB_MODE && code == CBN_SELCHANGE) {
            LRESULT sel = SendMessageW(st->cmbMode, CB_GETCURSEL, 0, 0);
            int newMode = (sel == CB_ERR) ? 0 : (int)SendMessageW(st->cmbMode, CB_GETITEMDATA, sel, 0);
            if (newMode != st->mode) {
                st->mode = newMode;
                st->hasReport = false;
                st->statusIsSuccess = false;
                st->statusIsError = false;
                ListView_DeleteAllItems(st->lvPreview);
                SetWindowTextW(st->editNotes, L"");
                SetWindowTextW(st->lblStatus, T("app.ready"));
                UpdateModFixModeVisibility(st);
                LayoutModFixDialog(hwnd, st);
                InvalidateRect(hwnd, nullptr, TRUE);
                if (st->mode == (int)ModFixMode::ORFixComplex && !st->sectionsLoaded) {
                    StartLoadFixSectionsAsync(hwnd, st);
                } else if (UsesMasterIni(static_cast<ModFixMode>(st->mode))) {
                    ReloadMergeIniControls(st);
                }
                UpdateModFixButtons(st);
            }
            return 0;
        }
        if (id == ID_MF_CMB_MASTER && code == CBN_SELCHANGE) {
            st->hasReport = false;
            PopulateSubInisList(st);
            return 0;
        }
        if (id != IDCANCEL && code != BN_CLICKED && code != 0) break;
        switch (id) {
        case ID_MF_BTN_ORFIX_LIB:
            StartEnsureORFixLibAsync(hwnd, st);
            return 0;
        case ID_MF_BTN_ROLLBACK:
            StartRollbackModFixAsync(hwnd, st);
            return 0;
        case ID_MF_BTN_EXTTOOLS:   // 0.0.9
            StartExternalToolAsync(hwnd, st);
            return 0;
        case ID_MF_BTN_SEC_ALL:
        case ID_MF_BTN_SEC_NONE: {
            BOOL chk = (id == ID_MF_BTN_SEC_ALL) ? TRUE : FALSE;
            int cnt = ListView_GetItemCount(st->lvSections);
            for (int r = 0; r < cnt; ++r) {
                ListView_SetCheckState(st->lvSections, r, chk);
            }
            return 0;
        }
        case ID_MF_BTN_MASTER_BROWSE: {
            std::wstring picked;
            if (PickFile(hwnd, L"INI Files (*.ini)\0*.ini\0All Files (*.*)\0*.*\0", picked)) {
                int found = -1;
                for (int i = 0; i < (int)st->iniFiles.size(); ++i) {
                    if (IEquals(st->iniFiles[(size_t)i].fullPath, picked)) { found = i; break; }
                }
                if (found < 0) {
                    std::wstring rel = FileNameOf(picked);
                    if (IStartsWith(picked, st->modDir + L"\\")) {
                        rel = picked.substr(st->modDir.size() + 1);
                    }
                    WIN32_FILE_ATTRIBUTE_DATA fad{};
                    ULONGLONG sz = 0;
                    if (GetFileAttributesExW(picked.c_str(), GetFileExInfoStandard, &fad)) {
                        sz = ((ULONGLONG)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
                    }
                    st->iniFiles.push_back({ picked, rel, sz });
                    SendMessageW(st->cmbMaster, CB_ADDSTRING, 0, (LPARAM)rel.c_str());
                    found = (int)st->iniFiles.size() - 1;
                }
                st->hasReport = false;
                SendMessageW(st->cmbMaster, CB_SETCURSEL, (WPARAM)found, 0);
                PopulateSubInisList(st);
                UpdateModFixButtons(st);
            }
            return 0;
        }
        case ID_MF_BTN_SUB_BROWSE: {
            std::wstring picked;
            if (PickFile(hwnd, L"INI Files (*.ini)\0*.ini\0All Files (*.*)\0*.*\0", picked)) {
                int found = -1;
                for (int i = 0; i < (int)st->iniFiles.size(); ++i) {
                    if (IEquals(st->iniFiles[(size_t)i].fullPath, picked)) { found = i; break; }
                }
                if (found < 0) {
                    std::wstring rel = FileNameOf(picked);
                    if (IStartsWith(picked, st->modDir + L"\\")) {
                        rel = picked.substr(st->modDir.size() + 1);
                    }
                    WIN32_FILE_ATTRIBUTE_DATA fad{};
                    ULONGLONG sz = 0;
                    if (GetFileAttributesExW(picked.c_str(), GetFileExInfoStandard, &fad)) {
                        sz = ((ULONGLONG)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
                    }
                    st->iniFiles.push_back({ picked, rel, sz });
                    SendMessageW(st->cmbMaster, CB_ADDSTRING, 0, (LPARAM)rel.c_str());
                    found = (int)st->iniFiles.size() - 1;
                }
                std::wstring masterPath = SelectedMasterIniPath(st);
                if (!IEquals(picked, masterPath)) {
                    PopulateSubInisList(st);
                    int cnt = ListView_GetItemCount(st->lvSubInis);
                    for (int r = 0; r < cnt; ++r) {
                        LVITEMW it{};
                        it.mask = LVIF_PARAM;
                        it.iItem = r;
                        if (ListView_GetItem(st->lvSubInis, &it) && (int)it.lParam == found) {
                            ListView_SetCheckState(st->lvSubInis, r, TRUE);
                            break;
                        }
                    }
                }
                UpdateModFixButtons(st);
            }
            return 0;
        }
        case ID_MF_BTN_PREVIEW:
            StartRunModFixAsync(hwnd, st, true);
            return 0;
        case ID_MF_BTN_APPLY:
            StartRunModFixAsync(hwnd, st, false);
            return 0;
        case ID_MF_BTN_CLOSE:
        case IDCANCEL:
            *st->alive = false;
            st->done = true;
            return 0;
        }
        break;
    }
    case WM_CLOSE:
        if (st) {
            *st->alive = false;
            st->done = true;
        }
        return 0;
    case WM_DESTROY:
        if (st) {
            *st->alive = false;
            st->done = true;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void ShowModFixDialog(HWND owner, const GameDef& g, const ModInfo& m) {
    std::wstring modsRoot = ModsDir(g);
    if (m.path.empty() || (!modsRoot.empty() && IEquals(m.path, modsRoot)) || !IsDir(m.path)) {
        Msg(owner,
            TT("modfix.select_one_mod",
               L"Vui lòng chọn đúng 1 mod trong danh sách trước khi mở Công cụ sửa mod.",
               L"Please select exactly 1 mod from the list before opening Mod Repair Tools."),
            MB_OK | MB_ICONINFORMATION);
        return;
    }

    HWND topOwner = owner ? GetAncestor(owner, GA_ROOT) : MainWindow();
    if (!topOwner || !IsWindow(topOwner)) topOwner = MainWindow();

    ModFixState st;
    st.game = g;
    st.mod = m;
    st.modDir = m.path;

    RECT wa{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int maxW = std::max(S(640), (int)(wa.right - wa.left) - S(40));
    int maxH = std::max(S(500), (int)(wa.bottom - wa.top) - S(40));
    int dlgW = std::min(S(860), maxW);
    int dlgH = std::min(S(700), maxH);

    HINSTANCE hi = g_hInst ? g_hInst : GetModuleHandleW(nullptr);
    HWND h = CreateWindowExW(
        WS_EX_DLGMODALFRAME, kModFixDialogClass,
        TT("modfix.title", L"Công cụ sửa mod (3Dmigoto)", L"Mod Repair Tools (3Dmigoto)"),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, dlgW, dlgH,
        topOwner, nullptr, hi, &st);
    if (!h) return;

    CenterOverOwner(h, topOwner);
    if (topOwner) EnableWindow(topOwner, FALSE);
    ShowWindow(h, SW_SHOW);
    UpdateWindow(h);

    MSG msg{};
    while (!st.done && GetMessageW(&msg, nullptr, 0, 0)) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE && (msg.hwnd == h || IsChild(h, msg.hwnd))) {
            SendMessageW(h, WM_COMMAND, IDCANCEL, 0);
            continue;
        }
        if (!IsDialogMessageW(h, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    *st.alive = false;
    if (topOwner) {
        EnableWindow(topOwner, TRUE);
        SetForegroundWindow(topOwner);
    }
    if (IsWindow(h)) DestroyWindow(h);
}

// ============================================================================
// GTA V Simple Trainer [AddedPeds] Dialog (YomiAddedPedsDialog)
// ============================================================================

enum AddedPedsCtrlId {
    ID_AP_LBL_CREDITS = 3601,
    ID_AP_LBL_CSV,
    ID_AP_EDIT_CSV,
    ID_AP_BTN_BROWSE_CSV,
    ID_AP_BTN_GENERATE,
    ID_AP_LBL_COUNT,
    ID_AP_LBL_PREVIEW,
    ID_AP_EDIT_PREVIEW,
    ID_AP_LBL_INI,
    ID_AP_EDIT_INI,
    ID_AP_BTN_BROWSE_INI,
    ID_AP_BTN_IMPORT,
    ID_AP_BTN_CLOSE,
    ID_AP_LBL_STATUS
};

struct AddedPedsState {
    GameDef game{};
    bool done = false;
    bool statusIsSuccess = false;
    bool statusIsError = false;
    int entryCount = 0;
    std::wstring iniText;

    HWND lblCredits = nullptr;
    HWND lblCsv = nullptr;
    HWND editCsv = nullptr;
    HWND btnBrowseCsv = nullptr;
    HWND btnGenerate = nullptr;
    HWND lblCount = nullptr;
    HWND lblPreview = nullptr;
    HWND editPreview = nullptr;
    HWND lblIni = nullptr;
    HWND editIni = nullptr;
    HWND btnBrowseIni = nullptr;
    HWND btnImport = nullptr;
    HWND btnClose = nullptr;
    HWND lblStatus = nullptr;
};

std::wstring ReadEditTextW(HWND h) {
    if (!h || !IsWindow(h)) return L"";
    int n = GetWindowTextLengthW(h);
    if (n <= 0) return L"";
    std::wstring s((size_t)n + 1, L'\0');
    GetWindowTextW(h, &s[0], n + 1);
    s.resize((size_t)n);
    return TrimW(s);
}

std::wstring ToCrLfW(const std::wstring& s) {
    std::wstring out;
    out.reserve(s.size() + 32);
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'\n' && (i == 0 || s[i - 1] != L'\r')) {
            out.push_back(L'\r');
        }
        out.push_back(s[i]);
    }
    return out;
}

void UpdateAddedPedsCountLabel(AddedPedsState* st) {
    if (!st || !st->lblCount) return;
    std::wstring txt = FormatWithIntTT(
        "gta.addedpeds_count",
        L"Số dòng skin/ped: %d",
        L"Skin/ped entries: %d",
        st->entryCount);
    SetWindowTextW(st->lblCount, txt.c_str());
}

void LayoutAddedPedsDialog(HWND hwnd, AddedPedsState* st) {
    if (!st) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int cw = (int)(rc.right - rc.left);
    int ch = (int)(rc.bottom - rc.top);
    int pad = S(14);
    int gap = S(8);
    int btnH = RowPreferredHeight(RowKind::Button);
    int ctlH = S(26);
    int statusH = S(20);
    int contentW = std::max(S(240), cw - pad * 2);

    HDC hdc = GetDC(hwnd);
    HFONT btnFont = Th().fontBold ? Th().fontBold : Th().font;
    HFONT smallFont = Th().fontSmall ? Th().fontSmall : Th().font;

    const wchar_t* credTxt = TT(
        "gta.addedpeds_credits",
        L"Ghi công: DeathOverload — AddedPeds Generator and Importer for Simple Trainer v1.1 (gta5-mods.com). Chỉ quản lý danh sách skin/ped [AddedPeds].",
        L"Credit: DeathOverload — AddedPeds Generator and Importer for Simple Trainer v1.1 (gta5-mods.com). Manages [AddedPeds] skin/ped list only.");
    RECT credRc = { pad + S(10), 0, pad + contentW - S(10), S(100) };
    HFONT oldF = (HFONT)SelectObject(hdc, smallFont);
    int credTextH = DrawTextW(hdc, credTxt, -1, &credRc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(hdc, oldF);
    int creditsH = std::max(S(30), credTextH + S(12));

    int browseW = MeasureButtonWidth(hdc, btnFont, T("app.browse"), S(84), S(22));
    int genW = MeasureButtonWidth(hdc, btnFont, TT("gta.addedpeds_generate", L"Tạo xem trước", L"Generate preview"), S(120), S(24));
    int impW = MeasureButtonWidth(hdc, btnFont, TT("gta.addedpeds_import", L"Nhập vào trainerv.ini", L"Import to trainerv.ini"), S(160), S(24));
    int closeW = MeasureButtonWidth(hdc, btnFont, T("app.close"), S(88), S(24));
    ReleaseDC(hwnd, hdc);

    int y = pad;
    MoveWindow(st->lblCredits, pad, y, contentW, creditsH, TRUE);
    y += creditsH + S(10);

    MoveWindow(st->lblCsv, pad, y, contentW, S(18), TRUE);
    y += S(18) + S(4);
    int csvEditW = std::max(S(140), contentW - browseW - genW - gap * 2);
    MoveWindow(st->editCsv, pad, y + (btnH - ctlH) / 2, csvEditW, ctlH, TRUE);
    MoveWindow(st->btnBrowseCsv, pad + csvEditW + gap, y, browseW, btnH, TRUE);
    MoveWindow(st->btnGenerate, pad + csvEditW + browseW + gap * 2, y, genW, btnH, TRUE);
    y += btnH + S(8);

    int lblPrevW = std::max(S(140), contentW / 2);
    MoveWindow(st->lblPreview, pad, y, lblPrevW, S(18), TRUE);
    MoveWindow(st->lblCount, pad + lblPrevW, y, contentW - lblPrevW, S(18), TRUE);
    y += S(18) + S(4);

    int botBlock = S(18) + S(4) + btnH + S(12) + btnH + S(8) + statusH + pad;
    int prevH = std::max(S(110), ch - y - botBlock);
    MoveWindow(st->editPreview, pad, y, contentW, prevH, TRUE);
    y += prevH + S(10);

    MoveWindow(st->lblIni, pad, y, contentW, S(18), TRUE);
    y += S(18) + S(4);
    int iniEditW = std::max(S(160), contentW - browseW - gap);
    MoveWindow(st->editIni, pad, y + (btnH - ctlH) / 2, iniEditW, ctlH, TRUE);
    MoveWindow(st->btnBrowseIni, pad + contentW - browseW, y, browseW, btnH, TRUE);
    y += btnH + S(12);

    MoveWindow(st->btnImport, pad, y, impW, btnH, TRUE);
    MoveWindow(st->btnClose, std::max(pad + impW + gap, pad + contentW - closeW), y, closeW, btnH, TRUE);
    y += btnH + S(8);

    MoveWindow(st->lblStatus, pad, y, contentW, statusH, TRUE);
}

void RefreshAddedPedsTheme(HWND hwnd, AddedPedsState* st) {
    if (!st) return;
    SetWindowTextW(hwnd, TT("gta.addedpeds_title", L"Danh sách skin cho Simple Trainer (AddedPeds)", L"Simple Trainer Skin List (AddedPeds)"));
    SetFont(st->lblCredits, Th().fontSmall ? Th().fontSmall : Th().font);
    SetFont(st->lblCsv, Th().font);
    SetFont(st->editCsv, Th().font);
    SetFont(st->lblCount, Th().fontBold ? Th().fontBold : Th().font);
    SetFont(st->lblPreview, Th().font);
    SetFont(st->editPreview, Th().fontSmall ? Th().fontSmall : Th().font);
    SetFont(st->lblIni, Th().font);
    SetFont(st->editIni, Th().font);
    SetFont(st->lblStatus, Th().fontSmall ? Th().fontSmall : Th().font);

    SendMessageW(st->editCsv, WM_YOMI_THEME, 0, 0);
    SendMessageW(st->editPreview, WM_YOMI_THEME, 0, 0);
    SendMessageW(st->editIni, WM_YOMI_THEME, 0, 0);

    SetWindowTextW(st->lblCredits, TT(
        "gta.addedpeds_credits",
        L"Ghi công: DeathOverload — AddedPeds Generator and Importer for Simple Trainer v1.1 (gta5-mods.com). Chỉ quản lý danh sách skin/ped [AddedPeds].",
        L"Credit: DeathOverload — AddedPeds Generator and Importer for Simple Trainer v1.1 (gta5-mods.com). Manages [AddedPeds] skin/ped list only."));
    SetWindowTextW(st->lblCsv, TT("gta.addedpeds_csv_label", L"Tệp AddedPeds.csv:", L"AddedPeds.csv file:"));
    SetRowTitle(st->btnBrowseCsv, T("app.browse"));
    SetRowTitle(st->btnGenerate, TT("gta.addedpeds_generate", L"Tạo xem trước", L"Generate preview"));
    SetWindowTextW(st->lblPreview, TT("gta.addedpeds_preview", L"Xem trước nội dung [AddedPeds]:", L"[AddedPeds] preview:"));
    UpdateAddedPedsCountLabel(st);
    SetWindowTextW(st->lblIni, TT("gta.addedpeds_ini_label", L"Tệp trainerv.ini:", L"trainerv.ini file:"));
    SetRowTitle(st->btnBrowseIni, T("app.browse"));
    SetRowTitle(st->btnImport, TT("gta.addedpeds_import", L"Nhập vào trainerv.ini", L"Import to trainerv.ini"));
    SetRowTitle(st->btnClose, T("app.close"));
    SetRowAccent(st->btnImport, st->game.accent);

    LayoutAddedPedsDialog(hwnd, st);
    InvalidateRect(hwnd, nullptr, TRUE);
}

bool RunGenerateAddedPeds(HWND hwnd, AddedPedsState* st) {
    std::wstring csvPath = ReadEditTextW(st->editCsv);
    if (csvPath.empty() || !PathExists(csvPath)) {
        st->statusIsSuccess = false;
        st->statusIsError = true;
        const wchar_t* errTxt = TT("gta.addedpeds_need_csv",
                                   L"Vui lòng chọn tệp AddedPeds.csv hợp lệ trước.",
                                   L"Please select a valid AddedPeds.csv file first.");
        SetWindowTextW(st->lblStatus, errTxt);
        InvalidateRect(st->lblStatus, nullptr, TRUE);
        Msg(hwnd, errTxt, MB_OK | MB_ICONWARNING);
        return false;
    }

    std::wstring iniText, err;
    int count = 0;
    if (!GenerateAddedPeds(csvPath, iniText, count, err)) {
        st->entryCount = 0;
        st->iniText.clear();
        UpdateAddedPedsCountLabel(st);
        SetWindowTextW(st->editPreview, L"");
        st->statusIsSuccess = false;
        st->statusIsError = true;
        std::wstring msgTxt = err.empty() ? T("err.unknown") : err;
        SetWindowTextW(st->lblStatus, msgTxt.c_str());
        InvalidateRect(st->lblStatus, nullptr, TRUE);
        Msg(hwnd, msgTxt, MB_OK | MB_ICONWARNING);
        return false;
    }

    st->iniText = std::move(iniText);
    st->entryCount = count;
    st->statusIsSuccess = false;
    st->statusIsError = false;
    UpdateAddedPedsCountLabel(st);
    SetWindowTextW(st->editPreview, ToCrLfW(st->iniText).c_str());
    SetWindowTextW(st->lblStatus, T("app.ready"));
    InvalidateRect(st->lblStatus, nullptr, TRUE);
    return true;
}

LRESULT CALLBACK AddedPedsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<AddedPedsState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        st = reinterpret_cast<AddedPedsState*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
        if (!st) return 0;

        HINSTANCE hi = g_hInst ? g_hInst : GetModuleHandleW(nullptr);
        st->lblCredits = CreateWindowExW(
            0, L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_OWNERDRAW | SS_NOPREFIX,
            0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_AP_LBL_CREDITS, hi, nullptr);

        st->lblCsv = CreateLabel(hwnd, ID_AP_LBL_CSV, L"");
        st->editCsv = CreateEdit(hwnd, ID_AP_EDIT_CSV, L"");
        MakeRoundedInput(st->editCsv);
        st->btnBrowseCsv = CreateRow(hwnd, ID_AP_BTN_BROWSE_CSV, RowKind::Button, T("app.browse"));
        st->btnGenerate = CreateRow(hwnd, ID_AP_BTN_GENERATE, RowKind::Button, L"");

        st->lblPreview = CreateLabel(hwnd, ID_AP_LBL_PREVIEW, L"");
        st->lblCount = CreateWindowExW(
            0, L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_NOPREFIX,
            0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_AP_LBL_COUNT, hi, nullptr);
        st->editPreview = CreateEdit(hwnd, ID_AP_EDIT_PREVIEW, L"", true, true);
        MakeRoundedInput(st->editPreview);

        std::wstring rootDir = GameRootDir(st->game);
        std::wstring defaultIni = rootDir.empty() ? L"" : JoinPath(rootDir, L"trainerv.ini");
        st->lblIni = CreateLabel(hwnd, ID_AP_LBL_INI, L"");
        st->editIni = CreateEdit(hwnd, ID_AP_EDIT_INI, defaultIni);
        MakeRoundedInput(st->editIni);
        st->btnBrowseIni = CreateRow(hwnd, ID_AP_BTN_BROWSE_INI, RowKind::Button, T("app.browse"));

        st->btnImport = CreateRow(hwnd, ID_AP_BTN_IMPORT, RowKind::Button, L"", L"", true);
        st->btnClose = CreateRow(hwnd, ID_AP_BTN_CLOSE, RowKind::Button, T("app.close"));
        st->lblStatus = CreateLabel(hwnd, ID_AP_LBL_STATUS, T("app.ready"), Th().fontSmall);

        RefreshAddedPedsTheme(hwnd, st);
        return 0;
    }
    case WM_GETMINMAXINFO: {
        RECT wa{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = std::min<LONG>(S(560), std::max<LONG>(S(440), wa.right - wa.left - S(20)));
        mmi->ptMinTrackSize.y = std::min<LONG>(S(440), std::max<LONG>(S(360), wa.bottom - wa.top - S(20)));
        return 0;
    }
    case WM_SIZE:
        LayoutAddedPedsDialog(hwnd, st);
        return 0;
    case WM_YOMI_THEME:
        RefreshAddedPedsTheme(hwnd, st);
        return 0;
    case WM_ERASEBKGND: {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(reinterpret_cast<HDC>(wParam), &rc, Th().bgBrush);
        return 1;
    }
    case WM_DRAWITEM: {
        auto* dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lParam);
        if (dis && dis->CtlID == ID_AP_LBL_CREDITS) {
            DrawModFixCreditsBanner(dis);
            return TRUE;
        }
        if (HandleDrawItem(dis)) return TRUE;
        break;
    }
    case WM_CTLCOLORSTATIC:
        if (st && (HWND)lParam == st->lblStatus) {
            COLORREF col = st->statusIsError ? Th().danger : (st->statusIsSuccess ? Th().success : Th().subtext);
            SetTextColor((HDC)wParam, col);
            SetBkColor((HDC)wParam, Th().bg);
            SetBkMode((HDC)wParam, TRANSPARENT);
            return (LRESULT)Th().bgBrush;
        }
        return HandleCtlColor(msg, wParam, lParam);
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wParam, lParam);
    case WM_COMMAND: {
        if (!st) break;
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if (id != IDCANCEL && code != BN_CLICKED && code != 0) break;
        switch (id) {
        case ID_AP_BTN_BROWSE_CSV: {
            std::wstring picked;
            if (PickFile(hwnd, L"CSV / Text (*.csv;*.txt)\0*.csv;*.txt\0All Files (*.*)\0*.*\0", picked)) {
                SetWindowTextW(st->editCsv, picked.c_str());
                RunGenerateAddedPeds(hwnd, st);
            }
            return 0;
        }
        case ID_AP_BTN_GENERATE:
            RunGenerateAddedPeds(hwnd, st);
            return 0;
        case ID_AP_BTN_BROWSE_INI: {
            std::wstring picked;
            if (PickFile(hwnd, L"INI Files (*.ini)\0*.ini\0All Files (*.*)\0*.*\0", picked)) {
                SetWindowTextW(st->editIni, picked.c_str());
            }
            return 0;
        }
        case ID_AP_BTN_IMPORT: {
            if (st->iniText.empty()) {
                if (!RunGenerateAddedPeds(hwnd, st)) return 0;
            }
            std::wstring trainerIni = ReadEditTextW(st->editIni);
            if (trainerIni.empty()) {
                const wchar_t* errTxt = TT("gta.addedpeds_need_ini",
                                           L"Vui lòng chọn hoặc nhập đường dẫn tệp trainerv.ini.",
                                           L"Please select or enter the trainerv.ini file path.");
                st->statusIsSuccess = false;
                st->statusIsError = true;
                SetWindowTextW(st->lblStatus, errTxt);
                InvalidateRect(st->lblStatus, nullptr, TRUE);
                Msg(hwnd, errTxt, MB_OK | MB_ICONWARNING);
                return 0;
            }
            std::wstring err;
            if (!ImportAddedPeds(trainerIni, st->iniText, true, err)) {
                st->statusIsSuccess = false;
                st->statusIsError = true;
                std::wstring msgTxt = err.empty() ? T("err.unknown") : err;
                SetWindowTextW(st->lblStatus, msgTxt.c_str());
                InvalidateRect(st->lblStatus, nullptr, TRUE);
                Msg(hwnd, msgTxt, MB_OK | MB_ICONWARNING);
                return 0;
            }
            std::wstring confirmTxt = FormatWithIntTT(
                "gta.addedpeds_confirm",
                L"Kiểm tra hợp lệ thành công (%d mục). Ghi mục [AddedPeds] vào trainerv.ini? (Sẽ sao lưu trainerv.ini.yomi.bak trước khi ghi.)",
                L"Validation passed (%d entries). Write [AddedPeds] section to trainerv.ini? (trainerv.ini.yomi.bak will be saved first.)",
                st->entryCount);
            int ans = MessageBoxW(
                hwnd,
                confirmTxt.c_str(),
                TT("gta.addedpeds_title", L"Danh sách skin cho Simple Trainer (AddedPeds)", L"Simple Trainer Skin List (AddedPeds)"),
                MB_YESNO | MB_ICONQUESTION);
            if (ans != IDYES) return 0;

            if (!ImportAddedPeds(trainerIni, st->iniText, false, err)) {
                st->statusIsSuccess = false;
                st->statusIsError = true;
                std::wstring msgTxt = err.empty() ? T("err.unknown") : err;
                SetWindowTextW(st->lblStatus, msgTxt.c_str());
                InvalidateRect(st->lblStatus, nullptr, TRUE);
                Msg(hwnd, msgTxt, MB_OK | MB_ICONERROR);
                return 0;
            }
            st->statusIsSuccess = true;
            st->statusIsError = false;
            const wchar_t* okTxt = TT("gta.addedpeds_ok",
                                      L"Đã cập nhật [AddedPeds] vào trainerv.ini thành công (đã sao lưu .yomi.bak).",
                                      L"Successfully updated [AddedPeds] in trainerv.ini (.yomi.bak backup created).");
            SetWindowTextW(st->lblStatus, okTxt);
            InvalidateRect(st->lblStatus, nullptr, TRUE);
            Msg(hwnd, okTxt, MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        case ID_AP_BTN_CLOSE:
        case IDCANCEL:
            st->done = true;
            return 0;
        }
        break;
    }
    case WM_CLOSE:
        if (st) st->done = true;
        return 0;
    case WM_DESTROY:
        if (st) {
            st->done = true;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void ShowAddedPedsDialog(HWND owner, const GameDef& g) {
    HWND topOwner = owner ? GetAncestor(owner, GA_ROOT) : MainWindow();
    if (!topOwner || !IsWindow(topOwner)) topOwner = MainWindow();

    AddedPedsState st;
    st.game = g;

    RECT wa{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int maxW = std::max(S(560), (int)(wa.right - wa.left) - S(40));
    int maxH = std::max(S(440), (int)(wa.bottom - wa.top) - S(40));
    int dlgW = std::min(S(720), maxW);
    int dlgH = std::min(S(560), maxH);

    HINSTANCE hi = g_hInst ? g_hInst : GetModuleHandleW(nullptr);
    HWND h = CreateWindowExW(
        WS_EX_DLGMODALFRAME, kAddedPedsDialogClass,
        TT("gta.addedpeds_title", L"Danh sách skin cho Simple Trainer (AddedPeds)", L"Simple Trainer Skin List (AddedPeds)"),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, dlgW, dlgH,
        topOwner, nullptr, hi, &st);
    if (!h) return;

    CenterOverOwner(h, topOwner);
    if (topOwner) EnableWindow(topOwner, FALSE);
    ShowWindow(h, SW_SHOW);
    UpdateWindow(h);

    MSG msg{};
    while (!st.done && GetMessageW(&msg, nullptr, 0, 0)) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE && (msg.hwnd == h || IsChild(h, msg.hwnd))) {
            SendMessageW(h, WM_COMMAND, IDCANCEL, 0);
            continue;
        }
        if (!IsDialogMessageW(h, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (topOwner) {
        EnableWindow(topOwner, TRUE);
        SetForegroundWindow(topOwner);
    }
    if (IsWindow(h)) DestroyWindow(h);
}

void RegisterClassIfNeeded(const WNDCLASSEXW& wc) {
    WNDCLASSEXW existing{};
    existing.cbSize = sizeof(existing);
    if (!GetClassInfoExW(wc.hInstance, wc.lpszClassName, &existing)) {
        RegisterClassExW(&wc);
    }
}

} // namespace

void NotifyGamePageRefresh() {
    if (!g_gamePageHwnd || !IsWindow(g_gamePageHwnd)) return;
    GamePageState* st = GetState(g_gamePageHwnd);
    if (!st || st->gameIndex < 0 || st->gameIndex >= (int)Games().size()) return;
    const GameDef& g = Games()[st->gameIndex];
    if (g.modType == ModType::Asset) {
        StartScanAssetMods(st);
    } else {
        StartScanMods(st);
        if (HasPakSupport(g)) {
            StartScanPakMods(st);
        }
    }
}

void RegisterGamePageClass(HINSTANCE hi) {
    g_hInst = hi ? hi : GetModuleHandleW(nullptr);
    HICON appIcon = LoadIconW(g_hInst, MAKEINTRESOURCEW(1));
    if (!appIcon) appIcon = LoadIconW(nullptr, IDI_APPLICATION);
    HCURSOR arrow = LoadCursorW(nullptr, IDC_ARROW);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = GamePageProc;
    wc.hInstance = g_hInst;
    wc.hCursor = arrow;
    wc.hbrBackground = nullptr;
    wc.lpszClassName = kGamePageClass;
    RegisterClassIfNeeded(wc);

    wc.lpfnWndProc = SkinPanelProc;
    wc.lpszClassName = kSkinMenuPanelClass;
    RegisterClassIfNeeded(wc);

    wc.hIcon = appIcon;
    wc.hIconSm = appIcon;
    wc.lpfnWndProc = ModMenuWndProc;
    wc.lpszClassName = kModMenuDialogClass;
    RegisterClassIfNeeded(wc);

    wc.lpfnWndProc = ConflictsWndProc;
    wc.lpszClassName = kConflictsDialogClass;
    RegisterClassIfNeeded(wc);

    wc.lpfnWndProc = ChangeKeyProc;
    wc.lpszClassName = kChangeKeyDialogClass;
    RegisterClassIfNeeded(wc);

    wc.lpfnWndProc = SetDefaultProc;
    wc.lpszClassName = kSetDefaultDialogClass;
    RegisterClassIfNeeded(wc);

    wc.lpfnWndProc = HashFixWndProc;
    wc.lpszClassName = kHashFixDialogClass;
    RegisterClassIfNeeded(wc);

    wc.lpfnWndProc = CleanupWndProc;
    wc.lpszClassName = kCleanupDialogClass;
    RegisterClassIfNeeded(wc);

    wc.lpfnWndProc = ModFixWndProc;
    wc.lpszClassName = kModFixDialogClass;
    RegisterClassIfNeeded(wc);

    wc.lpfnWndProc = AddedPedsWndProc;
    wc.lpszClassName = kAddedPedsDialogClass;
    RegisterClassIfNeeded(wc);
}

HWND CreateGamePage(HWND parent) {
    return CreateWindowExW(
        0, kGamePageClass, L"",
        WS_CHILD | WS_CLIPCHILDREN,
        0, 0, 800, 600,
        parent, nullptr, GetModuleHandleW(nullptr), nullptr);
}

void GamePage_SetGame(HWND page, int gameIndex) {
    if (!page || !IsWindow(page)) return;
    GamePageState* st = GetState(page);
    if (!st) return;

    const auto& games = Games();
    if (games.empty() || gameIndex < 0 || gameIndex >= (int)games.size()) {
        st->gameIndex = -1;
        st->gameId.clear();
        st->activeTab = 0;
        st->assetTab = 0;
        st->gameRunning = false;
        ++st->scanGen;
        ++st->pakScanGen;
        ++st->assetScanGen;
        st->allMods.clear();
        st->modMetas.clear();
        st->gbRemoteCache.clear();
        st->gbCheckedIds.clear();
        st->filteredIdx.clear();
        st->conflicts.clear();
        st->pakMods.clear();
        st->pakDir.clear();
        st->assetMods.clear();
        st->assetConflicts.clear();
        st->skinSlots.clear();
        st->selectedAllIdx = -1;
        st->selectedAssetIdx = -1;
        FreePreviewImage(st);
        PopulateModsListView(st);
        PopulatePakListView(st);
        PopulateAssetListView(st);
        PopulateSkinMenuPanel(st);
        ReloadPresets(st);
        UpdateHeaderAndButtons(st);
        LayoutPage(st);
        InvalidateRect(page, nullptr, TRUE);
        return;
    }

    const GameDef& g = games[gameIndex];
    st->gameIndex = gameIndex;
    st->characterNames.clear();
    st->reshadeInfo = {};
    SetRowTitle(st->reshade, L"ReShade");
    st->gameId = g.id ? g.id : L"";
    Cfg().lastGame = gameIndex;
    SaveConfig();

    if (!HasPakSupport(g)) {
        st->activeTab = 0;
    }
    if (g.modType != ModType::Asset) {
        st->assetTab = 0;
    }

    ++st->scanGen;
    ++st->pakScanGen;
    ++st->assetScanGen;
    st->allMods.clear();
    st->modMetas.clear();
    st->gbRemoteCache.clear();
    st->gbCheckedIds.clear();
    st->filteredIdx.clear();
    st->conflicts.clear();
    st->pakMods.clear();
    st->pakDir.clear();
    st->assetMods.clear();
    st->assetConflicts.clear();
    st->skinSlots.clear();
    st->selectedAllIdx = -1;
    st->selectedAssetIdx = -1;
    FreePreviewImage(st);

    st->searchQuery.clear();
    SetWindowTextW(st->editSearch, L"");
    PopulateModsListView(st);
    PopulatePakListView(st);
    PopulateAssetListView(st);
    PopulateSkinMenuPanel(st);

    RefreshGameRunningState(st);
    if (g.modType == ModType::Asset) {
        st->hasPresets = false;
        UpdateHeaderAndButtons(st);
        LayoutPage(st);
        StartScanAssetMods(st);
    } else {
        ReloadPresets(st);
        UpdateHeaderAndButtons(st);
        LayoutPage(st);
        StartScanMods(st);
        if (HasPakSupport(g)) {
            StartScanPakMods(st);
        }
    }
    InvalidateRect(page, nullptr, TRUE);
}

} // namespace yomi
