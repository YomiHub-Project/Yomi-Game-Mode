// Yomi-Game Mod Launcher - Game management page (owner: Antigravity)
// Target: C++17, Win32 API only (Win7 SP1+ x86/x64, Win10+ ARM64), mingw-w64 GCC 13 / llvm-mingw clang / MSVC v143.
#include "ui.h"
#include <uxtheme.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <cwctype>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include <ole2.h>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

namespace yomi {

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

constexpr wchar_t kGamePageClass[]        = L"YomiGamePage";
constexpr wchar_t kSkinMenuPanelClass[]   = L"YomiSkinMenuPanel";
constexpr wchar_t kModMenuDialogClass[]   = L"YomiModMenuDialog";
constexpr wchar_t kConflictsDialogClass[] = L"YomiConflictsDialog";
constexpr wchar_t kChangeKeyDialogClass[] = L"YomiModChangeKeyDialog";
constexpr wchar_t kSetDefaultDialogClass[]= L"YomiModSetDefaultDialog";
constexpr wchar_t kHashFixDialogClass[]   = L"YomiHashFixDialog";
constexpr wchar_t kCleanupDialogClass[]   = L"YomiCleanupDialog";

constexpr UINT_PTR TIMER_GAME_RUNNING = 1;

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
    ID_BTN_REFRESH,
    ID_BTN_ENABLE_ALL,
    ID_BTN_DISABLE_ALL,
    ID_BTN_MODMENU,
    ID_BTN_HASHFIX,
    ID_BTN_CLEANUP,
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
    ID_LV_ASSET_MODS,
    ID_SKIN_PANEL,

    ID_PROGRESS,
    ID_LBL_STATUS
};

enum ContextMenuId : UINT {
    ID_CTX_MODMENU = 2001,
    ID_CTX_TOGGLE,
    ID_CTX_OPEN_FOLDER,
    ID_CTX_DELETE
};

enum PrivateMsg : UINT {
    WM_GAME_SCAN_DONE       = WM_APP + 10,
    WM_GAME_DETECT_DONE     = WM_APP + 11,
    WM_GAME_OP_DONE         = WM_APP + 12,
    WM_GAME_PAK_SCAN_DONE   = WM_APP + 13,
    WM_GAME_RELOAD_DONE     = WM_APP + 14,
    WM_GAME_INTEGRITY_DONE  = WM_APP + 15,
    WM_GAME_CONFLICTS_DONE  = WM_APP + 16,
    WM_GAME_ASSET_SCAN_DONE = WM_APP + 17,
    WM_GAME_SKIN_SELECT     = WM_APP + 18,
    WM_GAME_SKIN_PREVIEW    = WM_APP + 19
};

enum class OpKind {
    InstallImporter,
    Launch,
    Import,
    ToggleAll,
    ApplyPreset,
    DeleteMods,
    DeletePakMods,
    ToggleAsset,
    ReapplyAsset,
    RestoreAsset,
    DeleteAssetMods,
    SelectSkin
};

struct ScanResult {
    int gameIndex = -1;
    uint64_t gen = 0;
    std::vector<ModInfo> mods;
    std::vector<ModConflict> conflicts;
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
    HWND btnShortcut = nullptr;
    HWND btnChangeIcon = nullptr;
    HWND btnResetIcon = nullptr;
    HWND btnOpenPak = nullptr;

    HWND lblSpWarn = nullptr;
    HWND lblScriptHook = nullptr;
    HWND btnScriptHookUrl = nullptr;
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
    HWND btnRefresh = nullptr;
    HWND btnEnableAll = nullptr;
    HWND btnDisableAll = nullptr;
    HWND btnModMenu = nullptr;
    HWND btnHashFix = nullptr;
    HWND btnCleanup = nullptr;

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
    return gp && (gp->singlePlayerOnly || (gp->defaultLaunchArgs && gp->defaultLaunchArgs[0]) || IEquals(gp->id, L"gta5"));
}

void ShowConflictsDialog(HWND owner, const std::vector<ModConflict>& conflicts, bool isAsset = false);
void ShowModMenuDialog(HWND owner, const GameDef& g, const ModInfo& m);
void ShowHashFixDialog(HWND owner, const GameDef& g, const std::vector<ModInfo>& mods, int initialModIdx);
void ShowCleanupDialog(HWND owner, const GameDef& g);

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
    return L"Archive (*.zip;*.7z;*.rar;*.tar;*.gz;*.tgz;*.xz;*.txz;*.bz2;*.tbz2;*.cab;*.iso;*.zipx;*.001)\0"
           L"*.zip;*.7z;*.rar;*.tar;*.gz;*.tgz;*.xz;*.txz;*.bz2;*.tbz2;*.cab;*.iso;*.zipx;*.001\0"
           L"All Files (*.*)\0*.*\0";
}

std::wstring BuildPakPickFilter() {
    const wchar_t* raw = T("pak.pick_file_filter");
    if (!raw || !raw[0]) {
        std::wstring f = L"Pak / Archive (*.pak;*.zip;*.7z;*.rar;*.tar;*.gz;*.tgz;*.xz;*.txz;*.bz2;*.tbz2;*.cab;*.iso;*.zipx;*.001)";
        f.push_back(L'\0');
        f += L"*.pak;*.zip;*.7z;*.rar;*.tar;*.gz;*.tgz;*.xz;*.txz;*.bz2;*.tbz2;*.cab;*.iso;*.zipx;*.001";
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
    out += L"*.pak;*.zip;*.7z;*.rar;*.tar;*.gz;*.tgz;*.xz;*.txz;*.bz2;*.tbz2;*.cab;*.iso;*.zipx;*.001";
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

void UpdatePreviewForSelection(GamePageState* st) {
    std::wstring desiredPath;
    const GameDef* gp = CurrentGamePtr(st);
    if (IsAssetGame(gp)) {
        if (st->selectedAssetIdx >= 0 && st->selectedAssetIdx < (int)st->assetMods.size()) {
            desiredPath = st->assetMods[st->selectedAssetIdx].preview;
        }
    } else if (st->selectedAllIdx >= 0 && st->selectedAllIdx < (int)st->allMods.size()) {
        desiredPath = st->allMods[st->selectedAllIdx].preview;
    }
    if (desiredPath != st->previewPath) {
        FreePreviewImage(st);
        if (!desiredPath.empty()) {
            st->previewImg = LoadImageNoLock(desiredPath);
            st->previewPath = desiredPath;
        }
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
    int sw = showMimi ? SW_SHOW : SW_HIDE;
    ShowWindow(st->lblMimiHeader, sw);
    ShowWindow(st->cmbHunting, sw);
    ShowWindow(st->btnOpenFA, sw);
    ShowWindow(st->btnMimiDocs, sw);
    ShowWindow(st->lblMimiNote, sw);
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
    if (st->btnModMenu) {
        bool hasSel = (st->selectedAllIdx >= 0 && st->selectedAllIdx < (int)st->allMods.size());
        SetRowEnabled(st->btnModMenu, !st->busy && hasSel);
    }
    if (st->btnAssetDelete) {
        bool hasAssetSel = (st->selectedAssetIdx >= 0 && st->selectedAssetIdx < (int)st->assetMods.size());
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

    bool showShortcut = validGame && !IsWine();
    bool showSpWarn = (validGame && gp->singlePlayerOnly);
    bool showScriptHook = HasScriptHookRow(gp);
    bool showLaunchArgs = HasLaunchArgsRow(gp);

    ShowWindow(st->btnLaunchGame,      isAsset ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnLaunchMods,      isMigoto ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnLaunchVanilla,   isMigoto ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnInstallImporter, isMigoto ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnIntegrity,       isMigoto ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnReloadMods,      isMigoto ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnPickExe,         validGame ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnAutoDetect,      validGame ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnOpenMods,        isMigoto ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnOpenImporter,    isMigoto ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnSearchMods,      validGame ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnShortcut,        showShortcut ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnChangeIcon,      validGame ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnResetIcon,       validGame ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnOpenPak,         hasPak ? SW_SHOW : SW_HIDE);

    ShowWindow(st->lblSpWarn,          showSpWarn ? SW_SHOW : SW_HIDE);
    ShowWindow(st->lblScriptHook,      showScriptHook ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnScriptHookUrl,   showScriptHook ? SW_SHOW : SW_HIDE);
    ShowWindow(st->lblLaunchArgs,      showLaunchArgs ? SW_SHOW : SW_HIDE);
    ShowWindow(st->editLaunchArgs,     showLaunchArgs ? SW_SHOW : SW_HIDE);

    ShowWindow(st->btnTab3dActive,     (hasPak && st->activeTab == 0) ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnTab3dInactive,   (hasPak && st->activeTab != 0) ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnTabPakActive,    (hasPak && st->activeTab == 1) ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnTabPakInactive,  (hasPak && st->activeTab != 1) ? SW_SHOW : SW_HIDE);

    ShowWindow(st->btnTabAssetActive,   (isAsset && st->assetTab == 0) ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnTabAssetInactive, (isAsset && st->assetTab != 0) ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnTabSkinActive,    (isAsset && st->assetTab == 1) ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnTabSkinInactive,  (isAsset && st->assetTab != 1) ? SW_SHOW : SW_HIDE);

    if (gp) {
        SetRowAccent(st->btnTab3dActive, gp->accent);
        SetRowAccent(st->btnTabPakActive, gp->accent);
        SetRowAccent(st->btnTabAssetActive, gp->accent);
        SetRowAccent(st->btnTabSkinActive, gp->accent);
    }

    int sw3d = (isMigoto && st->activeTab == 0) ? SW_SHOW : SW_HIDE;
    ShowWindow(st->editSearch, sw3d);
    ShowWindow(st->btnImportZip, sw3d);
    ShowWindow(st->btnImportFolder, sw3d);
    ShowWindow(st->btnRefresh, sw3d);
    ShowWindow(st->btnEnableAll, sw3d);
    ShowWindow(st->btnDisableAll, sw3d);
    ShowWindow(st->btnModMenu, sw3d);
    ShowWindow(st->btnHashFix, sw3d);
    ShowWindow(st->btnCleanup, sw3d);
    ShowWindow(st->lblPreset, sw3d);
    ShowWindow(st->cmbPresets, sw3d);
    ShowWindow(st->btnPresetSave, sw3d);
    ShowWindow(st->btnPresetApply, sw3d);
    ShowWindow(st->btnPresetDelete, sw3d);
    ShowWindow(st->lvMods, sw3d);

    int swPak = (hasPak && st->activeTab == 1) ? SW_SHOW : SW_HIDE;
    ShowWindow(st->lblPakWarning, swPak);
    ShowWindow(st->btnPakImport, swPak);
    ShowWindow(st->btnPakRefresh, swPak);
    ShowWindow(st->btnPakDelete, swPak);
    ShowWindow(st->btnPakOpenDir, swPak);
    ShowWindow(st->lvPakMods, swPak);

    int swAssetInfo = isAsset ? SW_SHOW : SW_HIDE;
    int swAssetList = (isAsset && st->assetTab == 0) ? SW_SHOW : SW_HIDE;
    int swAssetSkin = (isAsset && st->assetTab == 1) ? SW_SHOW : SW_HIDE;
    ShowWindow(st->lblAssetInfo, swAssetInfo);
    ShowWindow(st->btnAssetImport, swAssetInfo);
    ShowWindow(st->btnAssetReapply, swAssetInfo);
    ShowWindow(st->btnAssetRestore, swAssetInfo);
    ShowWindow(st->btnAssetOpenDir, swAssetInfo);
    ShowWindow(st->btnAssetDelete, swAssetList);
    ShowWindow(st->btnAssetRefresh, swAssetInfo);
    ShowWindow(st->lvAssetMods, swAssetList);
    ShowWindow(st->skinPanel, swAssetSkin);

    bool showConf = isAsset ? !st->assetConflicts.empty()
                            : (isMigoto && st->activeTab == 0 && !st->conflicts.empty());
    ShowWindow(st->btnConflicts, showConf ? SW_SHOW : SW_HIDE);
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
        SetRowEnabled(st->btnHashFix, false);
        SetRowEnabled(st->btnCleanup, false);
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
    SetRowEnabled(st->btnEnableAll, !st->busy && !st->allMods.empty());
    SetRowEnabled(st->btnDisableAll, !st->busy && !st->allMods.empty());
    SetRowEnabled(st->btnHashFix, !st->busy);
    SetRowEnabled(st->btnCleanup, !st->busy);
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
    if (!m.iniError.empty()) return T("game.status_ini_err");
    return m.enabled ? T("game.status_on") : T("game.status_off");
}

void PopulateModsListView(GamePageState* st) {
    st->filteredIdx.clear();
    for (int i = 0; i < (int)st->allMods.size(); ++i) {
        const ModInfo& m = st->allMods[i];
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

void StartScanMods(GamePageState* st) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    int idx = st->gameIndex;
    GameDef g = games[idx];
    uint64_t gen = ++st->scanGen;

    if (st->activeTab == 0) SetStatus(st, T("game.scanning"));
    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, gen, g]() {
        std::vector<ModInfo> mods = ScanMods(g);
        if (!*alive) return;
        std::vector<ModConflict> conflicts = FindModConflicts(g);
        if (!*alive) return;
        auto* res = new ScanResult();
        res->gameIndex = idx;
        res->gen = gen;
        res->mods = std::move(mods);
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
    const char* keys[6] = {
        "game.col_name",
        "game.col_category",
        "game.col_keys",
        "game.col_ini",
        "game.col_size",
        "game.col_status"
    };
    int widths[6] = { S(180), S(105), S(115), S(48), S(78), S(92) };

    HWND hdr = ListView_GetHeader(lv);
    int existing = hdr ? Header_GetItemCount(hdr) : 0;

    for (int i = 0; i < 6; ++i) {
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

    auto layoutButtonRow = [&](const std::vector<std::pair<HWND, std::wstring>>& btns, int startX, int maxRight) {
        int btnH = RowPreferredHeight(RowKind::Button);
        int x = startX;
        int rowBottom = y + btnH;
        for (size_t i = 0; i < btns.size(); ++i) {
            int bw = MeasureButtonWidth(hdc, btnFont, btns[i].second, S(78), S(24));
            if (x > startX && x + bw > maxRight) {
                x = startX;
                y += btnH + S(6);
                rowBottom = y + btnH;
            }
            MoveWindow(btns[i].first, x, y, bw, btnH, TRUE);
            x += bw + S(6);
        }
        y = rowBottom;
    };

    // 2. Action button row
    std::vector<std::pair<HWND, std::wstring>> actionBtns;
    if (isAsset) {
        actionBtns = {
            { st->btnLaunchGame, TT("game.btn_launch_game", L"Chạy game", L"Launch game") },
            { st->btnPickExe,    T("game.btn_pick_exe") },
            { st->btnAutoDetect, T("game.btn_autodetect") },
            { st->btnSearchMods, T("game.btn_search_mods") }
        };
    } else {
        actionBtns = {
            { st->btnLaunchMods,      T("game.btn_launch_mods") },
            { st->btnLaunchVanilla,   T("game.btn_launch_vanilla") },
            { st->btnInstallImporter, T("game.btn_install_importer") },
            { st->btnIntegrity,       T("game.integrity") },
            { st->btnReloadMods,      T("game.reload_mods") },
            { st->btnPickExe,         T("game.btn_pick_exe") },
            { st->btnAutoDetect,      T("game.btn_autodetect") },
            { st->btnOpenMods,        T("game.btn_open_mods") },
            { st->btnOpenImporter,    T("game.btn_open_importer") },
            { st->btnSearchMods,      T("game.btn_search_mods") }
        };
    }
    if (!IsWine()) {
        actionBtns.push_back({ st->btnShortcut, T("game.btn_shortcut") });
    }
    if (gp) {
        actionBtns.push_back({ st->btnChangeIcon, TT("game.btn_change_icon", L"Đổi icon…", L"Change Icon…") });
        actionBtns.push_back({ st->btnResetIcon,  TT("game.btn_reset_icon",  L"Icon mặc định", L"Default Icon") });
    }
    if (hasPak) {
        actionBtns.push_back({ st->btnOpenPak, T("game.btn_open_pak") });
    }
    layoutButtonRow(actionBtns, pad, w - pad);
    y += S(10);

    int btnH = RowPreferredHeight(RowKind::Button);

    // 2a. Single-player warning banner + Script Hook V + Launch Args (GTA V)
    if (gp && gp->singlePlayerOnly) {
        const wchar_t* spTxt = TT(
            "game.singleplayer_warn",
            L"⚠ Chỉ dùng mod ở chế độ chơi đơn (Story Mode). Không vào GTA Online khi đang cài mod để tránh bị khoá tài khoản.",
            L"⚠ Use mods in Single Player (Story Mode) only. Do not enter GTA Online while mods are installed to avoid an account ban.");
        RECT spRc = { pad + S(12), y, w - pad - S(12), y + S(90) };
        HFONT oldF = (HFONT)SelectObject(hdc, btnFont);
        int spTextH = DrawTextW(hdc, spTxt, -1, &spRc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(hdc, oldF);
        int spH = std::max(S(34), spTextH + S(14));
        MoveWindow(st->lblSpWarn, pad, y, std::max(S(120), w - 2 * pad), spH, TRUE);
        y += spH + S(8);
    }

    if (HasScriptHookRow(gp)) {
        int shBtnW = MeasureButtonWidth(hdc, btnFont, TT("gta.scripthook_btn", L"Trang tải chính thức", L"Official Download Page"), S(140), S(24));
        int shLblW = std::max(S(120), (w - 2 * pad) - shBtnW - S(10));
        MoveWindow(st->lblScriptHook, pad, y + (btnH - S(18)) / 2, shLblW, S(18), TRUE);
        MoveWindow(st->btnScriptHookUrl, w - pad - shBtnW, y, shBtnW, btnH, TRUE);
        y += btnH + S(6);
    }

    if (HasLaunchArgsRow(gp)) {
        std::wstring laTxt = std::wstring(T("game.launch_args")) + L":";
        int laLblW = MeasureButtonWidth(hdc, uiFont, laTxt, S(110), S(10));
        int editH = S(26);
        int editX = pad + laLblW + S(8);
        int editW = std::max(S(120), w - pad - editX);
        MoveWindow(st->lblLaunchArgs, pad, y + (editH - S(18)) / 2, laLblW, S(18), TRUE);
        MoveWindow(st->editLaunchArgs, editX, y, editW, editH, TRUE);
        y += editH + S(8);
    }

    // 2b2. MIMITools / Hunting strip (Migoto games only)
    if (gp && !isAsset) {
        std::wstring mimiHdrTxt = TT("mimitools.header", L"Công cụ tạo mod (MIMITools)", L"Mod Creator Tools (MIMITools)");
        int mimiHdrW = MeasureButtonWidth(hdc, btnFont, mimiHdrTxt, S(140), S(8));
        int huntW = S(162);
        int huntH = S(26);
        int faW = MeasureButtonWidth(hdc, btnFont, TT("mimitools.open_fa", L"Mở FrameAnalysis", L"Open FrameAnalysis"), S(120), S(24));
        int docsW = MeasureButtonWidth(hdc, btnFont, TT("mimitools.docs", L"Tài liệu MMT/MIMIBlender", L"MMT/MIMIBlender Docs"), S(140), S(24));

        int mx = pad;
        int rowBottom = y + btnH;
        MoveWindow(st->lblMimiHeader, mx, y + (btnH - S(18)) / 2, mimiHdrW, S(18), TRUE);
        mx += mimiHdrW + S(8);

        if (mx > pad && mx + huntW > w - pad) {
            mx = pad;
            y += btnH + S(6);
            rowBottom = y + btnH;
        }
        MoveWindow(st->cmbHunting, mx, y + (btnH - huntH) / 2, huntW, S(180), TRUE);
        mx += huntW + S(8);

        if (mx > pad && mx + faW > w - pad) {
            mx = pad;
            y += btnH + S(6);
            rowBottom = y + btnH;
        }
        MoveWindow(st->btnOpenFA, mx, y, faW, btnH, TRUE);
        mx += faW + S(6);

        if (mx > pad && mx + docsW > w - pad) {
            mx = pad;
            y += btnH + S(6);
            rowBottom = y + btnH;
        }
        MoveWindow(st->btnMimiDocs, mx, y, docsW, btnH, TRUE);
        y = rowBottom + S(4);

        const wchar_t* mimiNoteTxt = TT(
            "mimitools.note",
            L"Dành cho người tạo mod: F8 trích khung hình để MMT/MIMIBlender xuất model. Tắt khi chơi bình thường.",
            L"For mod creators: F8 dumps frame data for MMT/MIMIBlender model export. Turn off for normal play.");
        RECT mimiNoteRc = { pad, y, w - pad, y + S(40) };
        HFONT oldF = (HFONT)SelectObject(hdc, Th().fontSmall);
        int mimiNoteH = DrawTextW(hdc, mimiNoteTxt, -1, &mimiNoteRc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(hdc, oldF);
        mimiNoteH = std::max(S(16), mimiNoteH + S(2));
        MoveWindow(st->lblMimiNote, pad, y, std::max(S(100), w - 2 * pad), mimiNoteH, TRUE);
        y += mimiNoteH + S(8);
    }

    // 2c. Tab bar (only when g.pakSubdir)
    if (hasPak) {
        int tab0W = MeasureButtonWidth(hdc, btnFont, T("game.tab_3dmigoto"), S(110), S(28));
        int tab1W = MeasureButtonWidth(hdc, btnFont, T("game.tab_pak"), S(110), S(28));
        MoveWindow(st->btnTab3dActive, pad, y, tab0W, btnH, TRUE);
        MoveWindow(st->btnTab3dInactive, pad, y, tab0W, btnH, TRUE);
        MoveWindow(st->btnTabPakActive, pad + tab0W + S(6), y, tab1W, btnH, TRUE);
        MoveWindow(st->btnTabPakInactive, pad + tab0W + S(6), y, tab1W, btnH, TRUE);
        y += btnH + S(10);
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

        int tab0W = MeasureButtonWidth(hdc, btnFont, TT("asset.tab_mods", L"Mod Asset", L"Asset Mods"), S(110), S(28));
        int tab1W = MeasureButtonWidth(hdc, btnFont, TT("asset.tab_skin_menu", L"Skin Menu", L"Skin Menu"), S(110), S(28));
        MoveWindow(st->btnTabAssetActive, pad, y, tab0W, btnH, TRUE);
        MoveWindow(st->btnTabAssetInactive, pad, y, tab0W, btnH, TRUE);
        MoveWindow(st->btnTabSkinActive, pad + tab0W + S(6), y, tab1W, btnH, TRUE);
        MoveWindow(st->btnTabSkinInactive, pad + tab0W + S(6), y, tab1W, btnH, TRUE);
        y += btnH + S(8);

        std::vector<std::pair<HWND, std::wstring>> assetBtns = {
            { st->btnAssetImport,  TT("asset.btn_import",   L"Nhập mod",            L"Import Mod") },
            { st->btnAssetReapply, TT("asset.btn_reapply",  L"Áp dụng lại tất cả",  L"Re-apply All") },
            { st->btnAssetRestore, TT("asset.btn_restore",  L"Khôi phục game gốc",  L"Restore Original") },
            { st->btnAssetOpenDir, TT("asset.btn_open_dir", L"Mở thư mục mod",      L"Open Mods Folder") }
        };
        if (st->assetTab == 0) {
            assetBtns.push_back({ st->btnAssetDelete, TT("asset.btn_delete", L"Xoá mod", L"Delete Mod") });
        }
        assetBtns.push_back({ st->btnAssetRefresh, T("game.btn_refresh") });
        layoutButtonRow(assetBtns, pad, w - pad);
        y += S(10);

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
        // 3. Mod toolbar: Search + Mod buttons
        int editH = std::max(S(26), btnH - S(2));
        int searchW = std::min(S(230), std::max(S(140), (w - 2 * pad) / 4));
        MoveWindow(st->editSearch, pad, y + (btnH - editH) / 2, searchW, editH, TRUE);

        std::vector<std::pair<HWND, std::wstring>> modBtns = {
            { st->btnImportZip,    T("game.btn_import_archive") },
            { st->btnImportFolder, T("game.btn_import_folder") },
            { st->btnRefresh,      T("game.btn_refresh") },
            { st->btnEnableAll,    T("game.btn_enable_all") },
            { st->btnDisableAll,   T("game.btn_disable_all") },
            { st->btnModMenu,      T("settings.modmenu") },
            { st->btnHashFix,      TT("hashfix.btn", L"Sửa skin sau cập nhật game", L"Fix skin after game update") },
            { st->btnCleanup,      TT("cleanup.btn", L"Dọn & kiểm tra mod", L"Clean & check mods") }
        };
        int modStartX = pad + searchW + S(8);
        if (modStartX + S(120) > w - pad) {
            y += btnH + S(6);
            modStartX = pad;
        }
        layoutButtonRow(modBtns, modStartX, w - pad);
        y += S(6);

        // Preset row
        std::wstring presetLbl = T("game.preset_label");
        int lblW = MeasureButtonWidth(hdc, uiFont, presetLbl, S(48), S(8));
        int cmbW = S(170);
        int cmbH = S(26);
        int x = pad;
        MoveWindow(st->lblPreset, x, y + (btnH - S(18)) / 2, lblW, S(18), TRUE);
        x += lblW + S(4);
        MoveWindow(st->cmbPresets, x, y + (btnH - cmbH) / 2, cmbW, S(220), TRUE);
        x += cmbW + S(6);

        std::vector<std::pair<HWND, std::wstring>> presetBtns = {
            { st->btnPresetSave,   T("game.preset_save") },
            { st->btnPresetApply,  T("game.preset_apply") },
            { st->btnPresetDelete, T("game.preset_delete") }
        };
        if (x + S(100) > w - pad) {
            y += btnH + S(6);
            x = pad;
        }
        layoutButtonRow(presetBtns, x, w - pad);
        y += S(10);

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

        int fixedCols = S(105) + S(115) + S(48) + S(78) + S(92) + S(24);
        int col0 = std::max(S(150), lvW - fixedCols);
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

        std::vector<std::pair<HWND, std::wstring>> pakBtns = {
            { st->btnPakImport,  T("pak.btn_import") },
            { st->btnPakRefresh, T("game.btn_refresh") },
            { st->btnPakDelete,  T("pak.btn_delete") },
            { st->btnPakOpenDir, T("pak.btn_open_dir") }
        };
        layoutButtonRow(pakBtns, pad, w - pad);
        y += S(10);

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

void OnLaunch(GamePageState* st, bool withMods) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }
    int idx = st->gameIndex;
    GameDef g = games[idx];
    SetBusy(st, true, T("game.launching"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, withMods]() {
        PostProgressMsg(alive, hwnd, 25, T("game.launching"));
        std::wstring err;
        bool ok = LaunchGame(g, withMods, err);
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::Launch;
        res->gameIndex = idx;
        res->ok = ok;
        if (!ok && withMods) {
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
        int total = (int)mods.size();
        int failCount = 0;
        std::wstring firstErr;
        for (int i = 0; i < total; ++i) {
            if (!*alive) return;
            if (mods[i].enabled != enable) {
                std::wstring err;
                if (!SetModEnabled(g, mods[i], enable, err)) {
                    ++failCount;
                    if (firstErr.empty()) firstErr = err;
                }
            }
            PostProgressMsg(alive, hwnd, ((i + 1) * 100) / std::max(1, total), T("app.working"));
        }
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
            if (DeleteMod(g, targets[i], err)) {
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
    SetRowTitle(st->btnScriptHookUrl, TT("gta.scripthook_btn", L"Trang tải chính thức", L"Official Download Page"));
    SetWindowTextW(st->lblLaunchArgs, (std::wstring(T("game.launch_args")) + L":").c_str());

    SetRowTitle(st->btnLaunchGame,      TT("game.btn_launch_game", L"Chạy game", L"Launch game"));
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
    SetRowTitle(st->btnShortcut,        T("game.btn_shortcut"));
    SetRowTitle(st->btnChangeIcon,      TT("game.btn_change_icon", L"Đổi icon…", L"Change Icon…"));
    SetRowTitle(st->btnResetIcon,       TT("game.btn_reset_icon",  L"Icon mặc định", L"Default Icon"));
    SetRowTitle(st->btnOpenPak,         T("game.btn_open_pak"));

    SetWindowTextW(st->lblMimiHeader,   TT("mimitools.header", L"Công cụ tạo mod (MIMITools)", L"Mod Creator Tools (MIMITools)"));
    SetRowTitle(st->btnOpenFA,          TT("mimitools.open_fa", L"Mở FrameAnalysis", L"Open FrameAnalysis"));
    SetRowTitle(st->btnMimiDocs,        TT("mimitools.docs", L"Tài liệu MMT/MIMIBlender", L"MMT/MIMIBlender Docs"));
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
    SetRowTitle(st->btnRefresh,         T("game.btn_refresh"));
    SetRowTitle(st->btnEnableAll,       T("game.btn_enable_all"));
    SetRowTitle(st->btnDisableAll,      T("game.btn_disable_all"));
    SetRowTitle(st->btnModMenu,         T("settings.modmenu"));
    SetRowTitle(st->btnHashFix,         TT("hashfix.btn", L"Sửa skin sau cập nhật game", L"Fix skin after game update"));
    SetRowTitle(st->btnCleanup,         TT("cleanup.btn", L"Dọn & kiểm tra mod", L"Clean & check mods"));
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

                    if (!m.iniError.empty()) {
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
        st->btnLaunchMods      = CreateRow(hwnd, ID_BTN_LAUNCH_MODS,      RowKind::Button, T("game.btn_launch_mods"), L"", true);
        st->btnLaunchVanilla   = CreateRow(hwnd, ID_BTN_LAUNCH_VANILLA,   RowKind::Button, T("game.btn_launch_vanilla"));
        st->btnLaunchGame      = CreateRow(hwnd, ID_BTN_LAUNCH_GAME,      RowKind::Button, TT("game.btn_launch_game", L"Chạy game", L"Launch game"), L"", true);
        st->btnInstallImporter = CreateRow(hwnd, ID_BTN_INSTALL_IMPORTER, RowKind::Button, T("game.btn_install_importer"));
        st->btnIntegrity       = CreateRow(hwnd, ID_BTN_INTEGRITY,        RowKind::Button, T("game.integrity"));
        st->btnReloadMods      = CreateRow(hwnd, ID_BTN_RELOAD_MODS,      RowKind::Button, T("game.reload_mods"));
        st->btnPickExe         = CreateRow(hwnd, ID_BTN_PICK_EXE,         RowKind::Button, T("game.btn_pick_exe"));
        st->btnAutoDetect      = CreateRow(hwnd, ID_BTN_AUTODETECT,       RowKind::Button, T("game.btn_autodetect"));
        st->btnOpenMods        = CreateRow(hwnd, ID_BTN_OPEN_MODS,        RowKind::Button, T("game.btn_open_mods"));
        st->btnOpenImporter    = CreateRow(hwnd, ID_BTN_OPEN_IMPORTER,    RowKind::Button, T("game.btn_open_importer"));
        st->btnSearchMods      = CreateRow(hwnd, ID_BTN_SEARCH_MODS,      RowKind::Button, T("game.btn_search_mods"));
        st->btnShortcut        = CreateRow(hwnd, ID_BTN_SHORTCUT,         RowKind::Button, T("game.btn_shortcut"));
        st->btnChangeIcon      = CreateRow(hwnd, ID_BTN_CHANGE_ICON,      RowKind::Button, TT("game.btn_change_icon", L"Đổi icon…", L"Change Icon…"));
        st->btnResetIcon       = CreateRow(hwnd, ID_BTN_RESET_ICON,       RowKind::Button, TT("game.btn_reset_icon",  L"Icon mặc định", L"Default Icon"));
        st->btnOpenPak         = CreateRow(hwnd, ID_BTN_OPEN_PAK,         RowKind::Button, T("game.btn_open_pak"));

        st->lblSpWarn          = CreateWindowExW(
            0, L"STATIC",
            TT("game.singleplayer_warn",
               L"⚠ Chỉ dùng mod ở chế độ chơi đơn (Story Mode). Không vào GTA Online khi đang cài mod để tránh bị khoá tài khoản.",
               L"⚠ Use mods in Single Player (Story Mode) only. Do not enter GTA Online while mods are installed to avoid an account ban."),
            WS_CHILD | SS_OWNERDRAW | SS_NOPREFIX,
            0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_LBL_SP_WARN,
            GetModuleHandleW(nullptr), nullptr);
        st->lblScriptHook      = CreateLabel(hwnd, ID_LBL_SCRIPTHOOK, L"", Th().fontSmall);
        st->btnScriptHookUrl   = CreateRow(hwnd, ID_BTN_SCRIPTHOOK_URL, RowKind::Button, TT("gta.scripthook_btn", L"Trang tải chính thức", L"Official Download Page"));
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
        st->btnOpenFA          = CreateRow(hwnd, ID_BTN_OPEN_FA,          RowKind::Button, TT("mimitools.open_fa", L"Mở FrameAnalysis", L"Open FrameAnalysis"));
        st->btnMimiDocs        = CreateRow(hwnd, ID_BTN_MIMI_DOCS,        RowKind::Button, TT("mimitools.docs", L"Tài liệu MMT/MIMIBlender", L"MMT/MIMIBlender Docs"));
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
        st->btnTab3dInactive   = CreateRow(hwnd, ID_BTN_TAB_3DMIGOTO_INACTIVE, RowKind::Button, T("game.tab_3dmigoto"));
        st->btnTabPakActive    = CreateRow(hwnd, ID_BTN_TAB_PAK_ACTIVE,        RowKind::Button, T("game.tab_pak"), L"", true);
        st->btnTabPakInactive  = CreateRow(hwnd, ID_BTN_TAB_PAK_INACTIVE,      RowKind::Button, T("game.tab_pak"));
        st->btnTabAssetActive  = CreateRow(hwnd, ID_BTN_TAB_ASSET_ACTIVE,      RowKind::Button, TT("asset.tab_mods", L"Mod Asset", L"Asset Mods"), L"", true);
        st->btnTabAssetInactive= CreateRow(hwnd, ID_BTN_TAB_ASSET_INACTIVE,    RowKind::Button, TT("asset.tab_mods", L"Mod Asset", L"Asset Mods"));
        st->btnTabSkinActive   = CreateRow(hwnd, ID_BTN_TAB_SKIN_ACTIVE,       RowKind::Button, TT("asset.tab_skin_menu", L"Skin Menu", L"Skin Menu"), L"", true);
        st->btnTabSkinInactive = CreateRow(hwnd, ID_BTN_TAB_SKIN_INACTIVE,     RowKind::Button, TT("asset.tab_skin_menu", L"Skin Menu", L"Skin Menu"));

        st->editSearch      = CreateEdit(hwnd, ID_EDIT_SEARCH, L"");
        MakeRoundedInput(st->editSearch);
        st->btnImportZip    = CreateRow(hwnd, ID_BTN_IMPORT_ZIP,    RowKind::Button, T("game.btn_import_archive"));
        st->btnImportFolder = CreateRow(hwnd, ID_BTN_IMPORT_FOLDER, RowKind::Button, T("game.btn_import_folder"));
        st->btnRefresh      = CreateRow(hwnd, ID_BTN_REFRESH,       RowKind::Button, T("game.btn_refresh"));
        st->btnEnableAll    = CreateRow(hwnd, ID_BTN_ENABLE_ALL,    RowKind::Button, T("game.btn_enable_all"));
        st->btnDisableAll   = CreateRow(hwnd, ID_BTN_DISABLE_ALL,   RowKind::Button, T("game.btn_disable_all"));
        st->btnModMenu      = CreateRow(hwnd, ID_BTN_MODMENU,       RowKind::Button, T("settings.modmenu"));
        st->btnHashFix      = CreateRow(hwnd, ID_BTN_HASHFIX,       RowKind::Button, TT("hashfix.btn", L"Sửa skin sau cập nhật game", L"Fix skin after game update"));
        st->btnCleanup      = CreateRow(hwnd, ID_BTN_CLEANUP,       RowKind::Button, TT("cleanup.btn", L"Dọn & kiểm tra mod", L"Clean & check mods"));

        st->lblPreset       = CreateLabel(hwnd, ID_LBL_PRESET, T("game.preset_label"), Th().fontSmall);
        st->cmbPresets      = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 150, 200, hwnd, (HMENU)(INT_PTR)ID_CMB_PRESETS,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->cmbPresets, Th().font);
        MakeRoundedInput(st->cmbPresets);

        st->btnPresetSave   = CreateRow(hwnd, ID_BTN_PRESET_SAVE,   RowKind::Button, T("game.preset_save"));
        st->btnPresetApply  = CreateRow(hwnd, ID_BTN_PRESET_APPLY,  RowKind::Button, T("game.preset_apply"));
        st->btnPresetDelete = CreateRow(hwnd, ID_BTN_PRESET_DELETE, RowKind::Button, T("game.preset_delete"));

        st->btnConflicts = CreateWindowExW(
            0, L"BUTTON", L"",
            WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_BTN_CONFLICTS,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->btnConflicts, Th().fontBold ? Th().fontBold : Th().font);
        SetPropW(st->btnConflicts, L"YomiConfBtn", new ConflictsBtnData());
        SetWindowSubclass(st->btnConflicts, ConflictsBtnSubclass, 3, 0);

        st->lvMods = CreateListView(hwnd, ID_LV_MODS, true);
        SetupListViewColumns(st->lvMods);

        st->lblPakWarning   = CreateLabel(hwnd, ID_LBL_PAK_WARNING, T("pak.warning"), Th().fontHeader ? Th().fontHeader : Th().fontBold);
        st->btnPakImport    = CreateRow(hwnd, ID_BTN_PAK_IMPORT,   RowKind::Button, T("pak.btn_import"));
        st->btnPakRefresh   = CreateRow(hwnd, ID_BTN_PAK_REFRESH,  RowKind::Button, T("game.btn_refresh"));
        st->btnPakDelete    = CreateRow(hwnd, ID_BTN_PAK_DELETE,   RowKind::Button, T("pak.btn_delete"));
        st->btnPakOpenDir   = CreateRow(hwnd, ID_BTN_PAK_OPEN_DIR, RowKind::Button, T("pak.btn_open_dir"));
        st->lvPakMods       = CreateListView(hwnd, ID_LV_PAK_MODS, true);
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
        st->btnAssetImport  = CreateRow(hwnd, ID_BTN_ASSET_IMPORT,   RowKind::Button, TT("asset.btn_import",   L"Nhập mod",            L"Import Mod"));
        st->btnAssetReapply = CreateRow(hwnd, ID_BTN_ASSET_REAPPLY,  RowKind::Button, TT("asset.btn_reapply",  L"Áp dụng lại tất cả",  L"Re-apply All"));
        st->btnAssetRestore = CreateRow(hwnd, ID_BTN_ASSET_RESTORE,  RowKind::Button, TT("asset.btn_restore",  L"Khôi phục game gốc",  L"Restore Original"));
        st->btnAssetOpenDir = CreateRow(hwnd, ID_BTN_ASSET_OPEN_DIR, RowKind::Button, TT("asset.btn_open_dir", L"Mở thư mục mod",      L"Open Mods Folder"));
        st->btnAssetDelete  = CreateRow(hwnd, ID_BTN_ASSET_DELETE,   RowKind::Button, TT("asset.btn_delete",   L"Xoá mod",             L"Delete Mod"));
        st->btnAssetRefresh = CreateRow(hwnd, ID_BTN_ASSET_REFRESH,  RowKind::Button, T("game.btn_refresh"));
        st->lvAssetMods     = CreateListView(hwnd, ID_LV_ASSET_MODS, true);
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
            0, PROGRESS_CLASSW, nullptr,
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
            } else {
                KillTimer(hwnd, TIMER_GAME_RUNNING);
            }
        }
        return 0;

    case WM_TIMER:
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
                st->allMods.clear();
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
            st->conflicts = std::move(res->conflicts);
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
            if (res->gameIndex == st->gameIndex) {
                if (res->refreshHeader) UpdateHeaderAndButtons(st);
                if (res->rescan) StartScanMods(st);
                if (res->rescanPak) StartScanPakMods(st);
                if (res->rescanAsset) StartScanAssetMods(st);
            }
            if (res->ok) {
                if (res->kind == OpKind::InstallImporter && res->isRepair) {
                    SetStatus(st, T("game.integrity_ok"));
                    Msg(hwnd, T("game.integrity_ok"), MB_OK | MB_ICONINFORMATION);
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
            std::wstring zip;
            if (PickFile(hwnd, ArchivePickFilter(), zip)) {
                RunImportPathsAsync(st, { zip });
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
        case ID_BTN_REFRESH:
            if (!st->busy) {
                UpdateHeaderAndButtons(st);
                ReloadPresets(st);
                UpdateHeaderAndButtons(st);
                StartScanMods(st);
            }
            return 0;
        case ID_BTN_ENABLE_ALL:
            OnToggleAll(st, true);
            return 0;
        case ID_BTN_DISABLE_ALL:
            OnToggleAll(st, false);
            return 0;
        case ID_BTN_MODMENU: {
            const auto& games = Games();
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
            if (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) {
                ShowHashFixDialog(hwnd, games[st->gameIndex], st->allMods, st->selectedAllIdx);
            }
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
                    } else if (ListView_GetNextItem(st->lvMods, -1, LVNI_SELECTED) == -1) {
                        st->selectedAllIdx = -1;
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
                                    bool ok = SetModEnabled(Games()[st->gameIndex], m, wantEnable, err);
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
                    LVITEMW it{};
                    it.mask = LVIF_PARAM;
                    it.iItem = hitRow;
                    if (ListView_GetItem(st->lvMods, &it)) {
                        int allIdx = (int)it.lParam;
                        if (allIdx >= 0 && allIdx < (int)st->allMods.size()) {
                            ListView_SetItemState(st->lvMods, hitRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                            st->selectedAllIdx = allIdx;
                            UpdatePreviewForSelection(st);
                            UpdateModSelectionButtons(st);

                            HMENU menu = CreatePopupMenu();
                            if (menu) {
                                AppendMenuW(menu, MF_STRING, ID_CTX_MODMENU, T("settings.modmenu"));
                                AppendMenuW(menu, MF_STRING | (st->busy ? MF_GRAYED : 0), ID_CTX_TOGGLE, T("ext.btn_toggle"));
                                AppendMenuW(menu, MF_STRING, ID_CTX_OPEN_FOLDER, T("log.open_folder"));
                                AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
                                AppendMenuW(menu, MF_STRING | (st->busy ? MF_GRAYED : 0), ID_CTX_DELETE, T("app.delete"));

                                POINT pt{};
                                GetCursorPos(&pt);
                                UINT cmd = TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, hwnd, nullptr);
                                DestroyMenu(menu);

                                const auto& games = Games();
                                if (cmd == ID_CTX_MODMENU) {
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
                    } else if (ListView_GetNextItem(st->lvAssetMods, -1, LVNI_SELECTED) == -1) {
                        st->selectedAssetIdx = -1;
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
                            ListView_SetItemState(st->lvAssetMods, hitRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                            st->selectedAssetIdx = aIdx;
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
