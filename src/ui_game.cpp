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

namespace {

constexpr wchar_t kGamePageClass[] = L"YomiGamePage";

enum ControlId {
    ID_LBL_SUBTITLE = 1001,
    ID_BTN_LAUNCH_MODS,
    ID_BTN_LAUNCH_VANILLA,
    ID_BTN_INSTALL_IMPORTER,
    ID_BTN_PICK_EXE,
    ID_BTN_AUTODETECT,
    ID_BTN_OPEN_MODS,
    ID_BTN_OPEN_IMPORTER,
    ID_BTN_SEARCH_MODS,
    ID_BTN_SHORTCUT,
    ID_BTN_OPEN_PAK,

    ID_TGL_FPS,
    ID_LBL_FPS_TARGET,
    ID_EDIT_FPS_TARGET,
    ID_LBL_FPS_STATUS,
    ID_BTN_FPS_INSTALL,
    ID_LBL_FPS_NOTE,

    ID_BTN_TAB_3DMIGOTO_ACTIVE,
    ID_BTN_TAB_3DMIGOTO_INACTIVE,
    ID_BTN_TAB_PAK_ACTIVE,
    ID_BTN_TAB_PAK_INACTIVE,

    ID_EDIT_SEARCH,
    ID_BTN_IMPORT_ZIP,
    ID_BTN_IMPORT_FOLDER,
    ID_BTN_REFRESH,
    ID_BTN_ENABLE_ALL,
    ID_BTN_DISABLE_ALL,
    ID_LBL_PRESET,
    ID_CMB_PRESETS,
    ID_BTN_PRESET_SAVE,
    ID_BTN_PRESET_APPLY,
    ID_BTN_PRESET_DELETE,
    ID_LV_MODS,

    ID_LBL_PAK_WARNING,
    ID_BTN_PAK_IMPORT,
    ID_BTN_PAK_REFRESH,
    ID_BTN_PAK_DELETE,
    ID_BTN_PAK_OPEN_DIR,
    ID_LV_PAK_MODS,

    ID_PROGRESS,
    ID_LBL_STATUS
};

enum PrivateMsg : UINT {
    WM_GAME_SCAN_DONE     = WM_APP + 10,
    WM_GAME_DETECT_DONE   = WM_APP + 11,
    WM_GAME_OP_DONE       = WM_APP + 12,
    WM_GAME_PAK_SCAN_DONE = WM_APP + 13
};

enum class OpKind {
    InstallImporter,
    InstallFps,
    Launch,
    Import,
    ToggleAll,
    ApplyPreset,
    DeleteMods,
    DeletePakMods
};

struct ScanResult {
    int gameIndex = -1;
    uint64_t gen = 0;
    std::vector<ModInfo> mods;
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
    bool refreshHeader = false;
    std::wstring message;
};

struct GamePageState {
    HWND hwnd = nullptr;
    int gameIndex = -1;
    std::wstring gameId;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    uint64_t scanGen = 0;
    uint64_t pakScanGen = 0;
    bool busy = false;
    bool populating = false;
    bool populatingPak = false;
    bool updatingFps = false;
    bool hasPresets = false;
    int activeTab = 0; // 0 = 3Dmigoto, 1 = .pak

    std::vector<ModInfo> allMods;
    std::vector<int> filteredIdx;
    int selectedAllIdx = -1;
    std::wstring searchQuery;

    std::vector<PakMod> pakMods;
    std::wstring pakDir;

    ImporterStatus impStatus;
    FpsUnlockerStatus fpsStatus;
    std::wstring statusText;
    int progressPct = 0;

    Gdiplus::Image* previewImg = nullptr;
    std::wstring previewPath;

    RECT headerRect{};
    RECT previewRect{};

    HWND lblSubtitle = nullptr;
    HWND btnLaunchMods = nullptr;
    HWND btnLaunchVanilla = nullptr;
    HWND btnInstallImporter = nullptr;
    HWND btnPickExe = nullptr;
    HWND btnAutoDetect = nullptr;
    HWND btnOpenMods = nullptr;
    HWND btnOpenImporter = nullptr;
    HWND btnSearchMods = nullptr;
    HWND btnShortcut = nullptr;
    HWND btnOpenPak = nullptr;

    HWND tglFps = nullptr;
    HWND lblFpsTarget = nullptr;
    HWND editFpsTarget = nullptr;
    HWND lblFpsStatus = nullptr;
    HWND btnFpsInstall = nullptr;
    HWND lblFpsNote = nullptr;

    HWND btnTab3dActive = nullptr;
    HWND btnTab3dInactive = nullptr;
    HWND btnTabPakActive = nullptr;
    HWND btnTabPakInactive = nullptr;

    HWND editSearch = nullptr;
    HWND btnImportZip = nullptr;
    HWND btnImportFolder = nullptr;
    HWND btnRefresh = nullptr;
    HWND btnEnableAll = nullptr;
    HWND btnDisableAll = nullptr;

    HWND lblPreset = nullptr;
    HWND cmbPresets = nullptr;
    HWND btnPresetSave = nullptr;
    HWND btnPresetApply = nullptr;
    HWND btnPresetDelete = nullptr;

    HWND lvMods = nullptr;

    HWND lblPakWarning = nullptr;
    HWND btnPakImport = nullptr;
    HWND btnPakRefresh = nullptr;
    HWND btnPakDelete = nullptr;
    HWND btnPakOpenDir = nullptr;
    HWND lvPakMods = nullptr;

    HWND progressBar = nullptr;
    HWND lblStatus = nullptr;
};

bool HasPakSupport(const GameDef& g) {
    return g.pakSubdir && g.pakSubdir[0] != L'\0';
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

std::wstring FormatSafe1(const char* key, const std::wstring& arg) {
    std::wstring tmpl = T(key);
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

std::wstring BuildPakPickFilter() {
    const wchar_t* raw = T("pak.pick_file_filter");
    if (!raw || !raw[0]) {
        std::wstring f = L"Pak / Archive (*.pak;*.zip;*.7z;*.rar)";
        f.push_back(L'\0');
        f += L"*.pak;*.zip;*.7z;*.rar";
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
    out += L"*.pak;*.zip;*.7z;*.rar";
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
    if (st->selectedAllIdx >= 0 && st->selectedAllIdx < (int)st->allMods.size()) {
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

void UpdateFpsControls(GamePageState* st, const GameDef* gp) {
    bool showFps = (gp && gp->fpsUnlock);
    int sw = showFps ? SW_SHOW : SW_HIDE;
    ShowWindow(st->tglFps, sw);
    ShowWindow(st->lblFpsTarget, sw);
    ShowWindow(st->editFpsTarget, sw);
    ShowWindow(st->lblFpsStatus, sw);
    ShowWindow(st->btnFpsInstall, sw);
    ShowWindow(st->lblFpsNote, sw);
    if (!showFps) return;

    const GameDef& g = *gp;
    const GameState& gs = StateOf(g);
    st->fpsStatus = GetFpsUnlockerStatus();

    SetRowAccent(st->tglFps, g.accent);
    SetRowToggle(st->tglFps, gs.fpsUnlock);
    SetRowEnabled(st->tglFps, !st->busy);

    int clamped = std::max(30, std::min(360, gs.fpsTarget > 0 ? gs.fpsTarget : 120));
    st->updatingFps = true;
    SetWindowTextW(st->editFpsTarget, std::to_wstring(clamped).c_str());
    st->updatingFps = false;
    EnableWindow(st->editFpsTarget, !st->busy);

    std::wstring fpsTxt;
    if (st->fpsStatus.installed) {
        fpsTxt = T("fps.installed");
        if (!st->fpsStatus.version.empty()) {
            fpsTxt += L" " + st->fpsStatus.version;
        }
    } else {
        fpsTxt = T("fps.missing");
    }
    SetWindowTextW(st->lblFpsStatus, fpsTxt.c_str());
    SetRowEnabled(st->btnFpsInstall, !st->busy);
}

void UpdateTabVisibility(GamePageState* st, const GameDef* gp) {
    bool validGame = (gp != nullptr);
    bool hasPak = (gp && HasPakSupport(*gp));
    if (!hasPak) {
        st->activeTab = 0;
    }

    ShowWindow(st->btnOpenPak, hasPak ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnTab3dActive, (hasPak && st->activeTab == 0) ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnTab3dInactive, (hasPak && st->activeTab != 0) ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnTabPakActive, (hasPak && st->activeTab == 1) ? SW_SHOW : SW_HIDE);
    ShowWindow(st->btnTabPakInactive, (hasPak && st->activeTab != 1) ? SW_SHOW : SW_HIDE);

    if (gp) {
        SetRowAccent(st->btnTab3dActive, gp->accent);
        SetRowAccent(st->btnTabPakActive, gp->accent);
    }

    int sw3d = (validGame && st->activeTab == 0) ? SW_SHOW : SW_HIDE;
    ShowWindow(st->editSearch, sw3d);
    ShowWindow(st->btnImportZip, sw3d);
    ShowWindow(st->btnImportFolder, sw3d);
    ShowWindow(st->btnRefresh, sw3d);
    ShowWindow(st->btnEnableAll, sw3d);
    ShowWindow(st->btnDisableAll, sw3d);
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
}

void UpdateHeaderAndButtons(GamePageState* st) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetWindowTextW(st->lblSubtitle, T("err.not_found"));
        SetRowEnabled(st->btnLaunchMods, false);
        SetRowEnabled(st->btnLaunchVanilla, false);
        SetRowEnabled(st->btnInstallImporter, false);
        SetRowEnabled(st->btnPickExe, false);
        SetRowEnabled(st->btnAutoDetect, false);
        SetRowEnabled(st->btnOpenMods, false);
        SetRowEnabled(st->btnOpenImporter, false);
        SetRowEnabled(st->btnSearchMods, false);
        SetRowEnabled(st->btnShortcut, false);
        SetRowEnabled(st->btnOpenPak, false);
        UpdateFpsControls(st, nullptr);
        UpdateTabVisibility(st, nullptr);
        StyleProgressBar(st->progressBar, Th().accent);
        InvalidateRect(st->hwnd, nullptr, FALSE);
        return;
    }

    const GameDef& g = games[st->gameIndex];
    const GameState& gs = StateOf(g);

    st->impStatus = GetImporterStatus(g);
    bool exeOk = !gs.exePath.empty() && PathExists(gs.exePath);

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
    SetRowEnabled(st->btnPickExe, !st->busy);
    SetRowEnabled(st->btnAutoDetect, !st->busy);
    SetRowEnabled(st->btnOpenMods, !st->busy);
    SetRowEnabled(st->btnOpenImporter, !st->busy);
    SetRowEnabled(st->btnSearchMods, !st->busy);
    SetRowEnabled(st->btnShortcut, !st->busy && exeOk);
    SetRowEnabled(st->btnOpenPak, !st->busy && HasPakSupport(g));

    SetRowEnabled(st->btnImportZip, !st->busy);
    SetRowEnabled(st->btnImportFolder, !st->busy);
    SetRowEnabled(st->btnRefresh, !st->busy);
    SetRowEnabled(st->btnEnableAll, !st->busy && !st->allMods.empty());
    SetRowEnabled(st->btnDisableAll, !st->busy && !st->allMods.empty());

    SetRowEnabled(st->btnPresetSave, !st->busy);
    SetRowEnabled(st->btnPresetApply, !st->busy && st->hasPresets);
    SetRowEnabled(st->btnPresetDelete, !st->busy && st->hasPresets);
    EnableWindow(st->cmbPresets, !st->busy && st->hasPresets);
    EnableWindow(st->editSearch, !st->busy);

    SetRowEnabled(st->btnPakImport, !st->busy && HasPakSupport(g));
    SetRowEnabled(st->btnPakRefresh, !st->busy && HasPakSupport(g));
    SetRowEnabled(st->btnPakDelete, !st->busy && !st->pakMods.empty());
    SetRowEnabled(st->btnPakOpenDir, !st->busy && HasPakSupport(g));

    UpdateFpsControls(st, &g);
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
        auto* res = new ScanResult();
        res->gameIndex = idx;
        res->gen = gen;
        res->mods = std::move(mods);
        if (!PostMessageW(hwnd, WM_GAME_SCAN_DONE, (WPARAM)gen, (LPARAM)res)) {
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
    bool hasPak = (gp && HasPakSupport(*gp));
    bool hasFps = (gp && gp->fpsUnlock);

    int pad = S(16);
    int gap = S(8);
    int y = pad;

    // 1. Header
    int titleH = S(28);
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
    std::vector<std::pair<HWND, std::wstring>> actionBtns = {
        { st->btnLaunchMods,      T("game.btn_launch_mods") },
        { st->btnLaunchVanilla,   T("game.btn_launch_vanilla") },
        { st->btnInstallImporter, T("game.btn_install_importer") },
        { st->btnPickExe,         T("game.btn_pick_exe") },
        { st->btnAutoDetect,      T("game.btn_autodetect") },
        { st->btnOpenMods,        T("game.btn_open_mods") },
        { st->btnOpenImporter,    T("game.btn_open_importer") },
        { st->btnSearchMods,      T("game.btn_search_mods") },
        { st->btnShortcut,        T("game.btn_shortcut") }
    };
    if (hasPak) {
        actionBtns.push_back({ st->btnOpenPak, T("game.btn_open_pak") });
    }
    layoutButtonRow(actionBtns, pad, w - pad);
    y += S(10);

    int btnH = RowPreferredHeight(RowKind::Button);

    // 2b. FPS Unlocker strip (only when g.fpsUnlock)
    if (hasFps) {
        int tglH = S(36);
        int tglW = MeasureButtonWidth(hdc, uiFont, T("fps.toggle"), S(160), S(78));
        int lblTargetW = MeasureButtonWidth(hdc, uiFont, T("fps.target"), S(60), S(8));
        int editW = S(60);
        int editH = S(26);
        int btnFpsW = MeasureButtonWidth(hdc, btnFont, T("fps.install_btn"), S(110), S(24));

        int fx = pad;
        MoveWindow(st->tglFps, fx, y, tglW, tglH, TRUE);
        fx += tglW + S(10);
        MoveWindow(st->lblFpsTarget, fx, y + (tglH - S(18)) / 2, lblTargetW, S(18), TRUE);
        fx += lblTargetW + S(4);
        MoveWindow(st->editFpsTarget, fx, y + (tglH - editH) / 2, editW, editH, TRUE);
        fx += editW + S(12);

        int rem = (w - pad) - fx - btnFpsW - S(8);
        if (rem < S(90)) {
            y += tglH + S(6);
            fx = pad;
            int stW = std::max(S(100), (w - 2 * pad) - btnFpsW - S(8));
            MoveWindow(st->lblFpsStatus, fx, y + (btnH - S(18)) / 2, stW, S(18), TRUE);
            MoveWindow(st->btnFpsInstall, w - pad - btnFpsW, y, btnFpsW, btnH, TRUE);
            y += btnH + S(4);
        } else {
            MoveWindow(st->lblFpsStatus, fx, y + (tglH - S(18)) / 2, rem, S(18), TRUE);
            MoveWindow(st->btnFpsInstall, w - pad - btnFpsW, y + (tglH - btnH) / 2, btnFpsW, btnH, TRUE);
            y += tglH + S(4);
        }

        // Note line
        RECT noteRc = { pad, y, w - pad, y + S(40) };
        HFONT oldF = (HFONT)SelectObject(hdc, Th().fontSmall);
        int noteH = DrawTextW(hdc, T("fps.note"), -1, &noteRc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(hdc, oldF);
        noteH = std::max(S(16), noteH + S(2));
        MoveWindow(st->lblFpsNote, pad, y, std::max(S(100), w - 2 * pad), noteH, TRUE);
        y += noteH + S(8);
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
    int botY = std::max(y + S(140), h - pad - botH);
    int progW = std::min(S(200), std::max(S(110), w / 4));
    int progH = S(14);
    MoveWindow(st->lblStatus, pad, botY + S(2), std::max(S(80), w - 2 * pad - progW - gap), S(18), TRUE);
    MoveWindow(st->progressBar, w - pad - progW, botY + (botH - progH) / 2, progW, progH, TRUE);

    if (!hasPak || st->activeTab == 0) {
        // 3. Mod toolbar: Search + Mod buttons
        int editH = std::max(S(26), btnH - S(2));
        int searchW = std::min(S(230), std::max(S(140), (w - 2 * pad) / 4));
        MoveWindow(st->editSearch, pad, y + (btnH - editH) / 2, searchW, editH, TRUE);

        std::vector<std::pair<HWND, std::wstring>> modBtns = {
            { st->btnImportZip,    T("game.btn_import_archive") },
            { st->btnImportFolder, T("game.btn_import_folder") },
            { st->btnRefresh,      T("game.btn_refresh") },
            { st->btnEnableAll,    T("game.btn_enable_all") },
            { st->btnDisableAll,   T("game.btn_disable_all") }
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

        // 4 & 5. ListView + Right Preview Panel
        int midH = std::max(S(80), botY - S(8) - y);
        int previewW = (w >= S(680)) ? S(260) : std::max(S(180), w / 3);
        int lvW = std::max(S(160), w - 2 * pad - previewW - gap);

        MoveWindow(st->lvMods, pad, y, lvW, midH, TRUE);
        st->previewRect = { pad + lvW + gap, y, w - pad, y + midH };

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
    bool hasPak = HasPakSupport(g);
    int curTab = st->activeTab;
    SetBusy(st, true, curTab == 1 ? T("pak.importing") : T("game.importing"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, hasPak, curTab, paths = std::move(paths)]() {
        int okCount = 0;
        bool anyMods = false;
        bool anyPak = false;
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

            if (!isDir && (isPakExt || (hasPak && curTab == 1))) {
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
        if (res->ok) {
            res->message = (anyPak && !anyMods) ? T("pak.import_ok") : T("game.import_done");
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
        res->message = ok ? T("game.launch_ok") : (err.empty() ? T("err.launch_failed") : err);
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnInstallImporter(GamePageState* st) {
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

    std::thread([alive, hwnd, idx, g]() {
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
        res->message = ok ? T("game.install_ok") : (err.empty() ? T("err.unknown") : err);
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnInstallFpsUnlocker(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) {
        SetStatus(st, T("err.busy"));
        return;
    }
    int idx = st->gameIndex;
    SetBusy(st, true, T("fps.installing"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx]() {
        std::wstring err;
        bool ok = InstallFpsUnlocker([&](int pct, const std::wstring& msg) {
            PostProgressMsg(alive, hwnd, pct, msg.empty() ? T("fps.installing") : msg);
        }, err);
        if (!*alive) return;

        auto* res = new OpResult();
        res->kind = OpKind::InstallFps;
        res->gameIndex = idx;
        res->ok = ok;
        res->refreshHeader = true;
        res->message = ok ? T("fps.install_ok") : (err.empty() ? T("err.unknown") : err);
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnPickExe(GamePageState* st) {
    const auto& games = Games();
    if (st->busy || st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    std::wstring picked;
    if (PickFile(st->hwnd, L"Executable (*.exe)\0*.exe\0All Files (*.*)\0*.*\0", picked)) {
        const GameDef& g = games[st->gameIndex];
        StateOf(g).exePath = picked;
        RefreshSidebar();  // show the game's own icon (Claude integration)
        SaveConfig();
        UpdateHeaderAndButtons(st);
        SetStatus(st, picked);
        if (HasPakSupport(g)) {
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
    if (CreateGameShortcut(g, true, err)) {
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

void HandleFpsTargetInput(GamePageState* st, bool commitClamp) {
    if (st->updatingFps) return;
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    const GameDef& g = games[st->gameIndex];
    if (!g.fpsUnlock) return;

    wchar_t buf[32]{};
    GetWindowTextW(st->editFpsTarget, buf, 31);
    int val = _wtoi(buf);

    if (val >= 30 && val <= 360) {
        StateOf(g).fpsTarget = val;
        SaveConfig();
    } else if (commitClamp) {
        int clamped = std::max(30, std::min(360, val > 0 ? val : 120));
        st->updatingFps = true;
        SetWindowTextW(st->editFpsTarget, std::to_wstring(clamped).c_str());
        st->updatingFps = false;
        StateOf(g).fpsTarget = clamped;
        SaveConfig();
        if (val != clamped) {
            SetStatus(st, T("fps.invalid_range"));
        }
    } else if (buf[0] != L'\0') {
        SetStatus(st, T("fps.invalid_range"));
    }
}

void ApplyThemeAndTexts(GamePageState* st) {
    SetFont(st->lblSubtitle, Th().fontSmall);
    SetFont(st->lblFpsTarget, Th().fontSmall);
    SetFont(st->editFpsTarget, Th().font);
    SetFont(st->lblFpsStatus, Th().fontSmall);
    SetFont(st->lblFpsNote, Th().fontSmall);
    SetFont(st->editSearch, Th().font);
    SetFont(st->lblPreset, Th().fontSmall);
    SetFont(st->cmbPresets, Th().font);
    SetFont(st->lblPakWarning, Th().fontHeader ? Th().fontHeader : Th().fontBold);
    SetFont(st->lblStatus, Th().fontSmall);

    SetRowTitle(st->btnLaunchMods,      T("game.btn_launch_mods"));
    SetRowTitle(st->btnLaunchVanilla,   T("game.btn_launch_vanilla"));
    SetRowTitle(st->btnInstallImporter, T("game.btn_install_importer"));
    SetRowTitle(st->btnPickExe,         T("game.btn_pick_exe"));
    SetRowTitle(st->btnAutoDetect,      T("game.btn_autodetect"));
    SetRowTitle(st->btnOpenMods,        T("game.btn_open_mods"));
    SetRowTitle(st->btnOpenImporter,    T("game.btn_open_importer"));
    SetRowTitle(st->btnSearchMods,      T("game.btn_search_mods"));
    SetRowTitle(st->btnShortcut,        T("game.btn_shortcut"));
    SetRowTitle(st->btnOpenPak,         T("game.btn_open_pak"));

    SetRowTitle(st->tglFps,             T("fps.toggle"));
    SetWindowTextW(st->lblFpsTarget,    T("fps.target"));
    SetRowTitle(st->btnFpsInstall,      T("fps.install_btn"));
    SetWindowTextW(st->lblFpsNote,      T("fps.note"));

    SetRowTitle(st->btnTab3dActive,     T("game.tab_3dmigoto"));
    SetRowTitle(st->btnTab3dInactive,   T("game.tab_3dmigoto"));
    SetRowTitle(st->btnTabPakActive,    T("game.tab_pak"));
    SetRowTitle(st->btnTabPakInactive,  T("game.tab_pak"));

    SetRowTitle(st->btnImportZip,       T("game.btn_import_archive"));
    SetRowTitle(st->btnImportFolder,    T("game.btn_import_folder"));
    SetRowTitle(st->btnRefresh,         T("game.btn_refresh"));
    SetRowTitle(st->btnEnableAll,       T("game.btn_enable_all"));
    SetRowTitle(st->btnDisableAll,      T("game.btn_disable_all"));

    SetWindowTextW(st->lblPreset,       T("game.preset_label"));
    SetRowTitle(st->btnPresetSave,      T("game.preset_save"));
    SetRowTitle(st->btnPresetApply,     T("game.preset_apply"));
    SetRowTitle(st->btnPresetDelete,    T("game.preset_delete"));

    SetWindowTextW(st->lblPakWarning,   T("pak.warning"));
    SetRowTitle(st->btnPakImport,       T("pak.btn_import"));
    SetRowTitle(st->btnPakRefresh,      T("game.btn_refresh"));
    SetRowTitle(st->btnPakDelete,       T("pak.btn_delete"));
    SetRowTitle(st->btnPakOpenDir,      T("pak.btn_open_dir"));

    SendMessageW(st->editSearch, EM_SETCUEBANNER, FALSE, (LPARAM)T("game.search_placeholder"));

    ThemeListView(st->lvMods);
    SetupListViewColumns(st->lvMods);
    PopulateModsListView(st);

    ThemeListView(st->lvPakMods);
    SetupPakListViewColumns(st->lvPakMods);
    PopulatePakListView(st);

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

        // 1. Header accent dot + game title
        const auto& games = Games();
        if (st->gameIndex >= 0 && st->gameIndex < (int)games.size()) {
            const GameDef& g = games[st->gameIndex];
            int dotSz = S(12);
            int hdrH = st->headerRect.bottom - st->headerRect.top;
            int dotY = st->headerRect.top + (hdrH - dotSz) / 2;

            Gdiplus::Color accColor(255, GetRValue(g.accent), GetGValue(g.accent), GetBValue(g.accent));
            Gdiplus::SolidBrush accBrush(accColor);
            gfx.FillEllipse(&accBrush, (Gdiplus::REAL)st->headerRect.left, (Gdiplus::REAL)dotY,
                            (Gdiplus::REAL)dotSz, (Gdiplus::REAL)dotSz);

            RECT titleRc = st->headerRect;
            titleRc.left += dotSz + S(8);
            const wchar_t* title = (Cfg().lang == 0) ? g.nameVi : g.nameEn;
            SetBkMode(drawDC, TRANSPARENT);
            SetTextColor(drawDC, Th().text);
            HFONT oldF = (HFONT)SelectObject(drawDC, Th().fontTitle);
            DrawTextW(drawDC, title, -1, &titleRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            SelectObject(drawDC, oldF);
        }

        // 5. Right Preview Panel (only on 3Dmigoto tab)
        int pw = st->previewRect.right - st->previewRect.left;
        int ph = st->previewRect.bottom - st->previewRect.top;
        if (st->activeTab == 0 && pw > S(40) && ph > S(40)) {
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

            if (st->selectedAllIdx >= 0 && st->selectedAllIdx < (int)st->allMods.size()) {
                const ModInfo& m = st->allMods[st->selectedAllIdx];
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
        st->btnInstallImporter = CreateRow(hwnd, ID_BTN_INSTALL_IMPORTER, RowKind::Button, T("game.btn_install_importer"));
        st->btnPickExe         = CreateRow(hwnd, ID_BTN_PICK_EXE,         RowKind::Button, T("game.btn_pick_exe"));
        st->btnAutoDetect      = CreateRow(hwnd, ID_BTN_AUTODETECT,       RowKind::Button, T("game.btn_autodetect"));
        st->btnOpenMods        = CreateRow(hwnd, ID_BTN_OPEN_MODS,        RowKind::Button, T("game.btn_open_mods"));
        st->btnOpenImporter    = CreateRow(hwnd, ID_BTN_OPEN_IMPORTER,    RowKind::Button, T("game.btn_open_importer"));
        st->btnSearchMods      = CreateRow(hwnd, ID_BTN_SEARCH_MODS,      RowKind::Button, T("game.btn_search_mods"));
        st->btnShortcut        = CreateRow(hwnd, ID_BTN_SHORTCUT,         RowKind::Button, T("game.btn_shortcut"));
        st->btnOpenPak         = CreateRow(hwnd, ID_BTN_OPEN_PAK,         RowKind::Button, T("game.btn_open_pak"));

        st->tglFps             = CreateRow(hwnd, ID_TGL_FPS,              RowKind::Toggle, T("fps.toggle"));
        st->lblFpsTarget       = CreateLabel(hwnd, ID_LBL_FPS_TARGET, T("fps.target"), Th().fontSmall);
        st->editFpsTarget      = CreateWindowExW(
            WS_EX_CLIENTEDGE, L"EDIT", L"120",
            WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL | ES_NUMBER,
            0, 0, 60, 26, hwnd, (HMENU)(INT_PTR)ID_EDIT_FPS_TARGET,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->editFpsTarget, Th().font);
        SetWindowTheme(st->editFpsTarget, Th().dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        st->lblFpsStatus       = CreateLabel(hwnd, ID_LBL_FPS_STATUS, T("fps.missing"), Th().fontSmall);
        st->btnFpsInstall      = CreateRow(hwnd, ID_BTN_FPS_INSTALL,      RowKind::Button, T("fps.install_btn"));
        st->lblFpsNote         = CreateLabel(hwnd, ID_LBL_FPS_NOTE, T("fps.note"), Th().fontSmall);

        st->btnTab3dActive     = CreateRow(hwnd, ID_BTN_TAB_3DMIGOTO_ACTIVE,   RowKind::Button, T("game.tab_3dmigoto"), L"", true);
        st->btnTab3dInactive   = CreateRow(hwnd, ID_BTN_TAB_3DMIGOTO_INACTIVE, RowKind::Button, T("game.tab_3dmigoto"));
        st->btnTabPakActive    = CreateRow(hwnd, ID_BTN_TAB_PAK_ACTIVE,        RowKind::Button, T("game.tab_pak"), L"", true);
        st->btnTabPakInactive  = CreateRow(hwnd, ID_BTN_TAB_PAK_INACTIVE,      RowKind::Button, T("game.tab_pak"));

        st->editSearch      = CreateEdit(hwnd, ID_EDIT_SEARCH, L"");
        st->btnImportZip    = CreateRow(hwnd, ID_BTN_IMPORT_ZIP,    RowKind::Button, T("game.btn_import_archive"));
        st->btnImportFolder = CreateRow(hwnd, ID_BTN_IMPORT_FOLDER, RowKind::Button, T("game.btn_import_folder"));
        st->btnRefresh      = CreateRow(hwnd, ID_BTN_REFRESH,       RowKind::Button, T("game.btn_refresh"));
        st->btnEnableAll    = CreateRow(hwnd, ID_BTN_ENABLE_ALL,    RowKind::Button, T("game.btn_enable_all"));
        st->btnDisableAll   = CreateRow(hwnd, ID_BTN_DISABLE_ALL,   RowKind::Button, T("game.btn_disable_all"));

        st->lblPreset       = CreateLabel(hwnd, ID_LBL_PRESET, T("game.preset_label"), Th().fontSmall);
        st->cmbPresets      = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            0, 0, 150, 200, hwnd, (HMENU)(INT_PTR)ID_CMB_PRESETS,
            GetModuleHandleW(nullptr), nullptr);
        SetFont(st->cmbPresets, Th().font);

        st->btnPresetSave   = CreateRow(hwnd, ID_BTN_PRESET_SAVE,   RowKind::Button, T("game.preset_save"));
        st->btnPresetApply  = CreateRow(hwnd, ID_BTN_PRESET_APPLY,  RowKind::Button, T("game.preset_apply"));
        st->btnPresetDelete = CreateRow(hwnd, ID_BTN_PRESET_DELETE, RowKind::Button, T("game.preset_delete"));

        st->lvMods = CreateListView(hwnd, ID_LV_MODS, true);
        SetupListViewColumns(st->lvMods);

        st->lblPakWarning   = CreateLabel(hwnd, ID_LBL_PAK_WARNING, T("pak.warning"), Th().fontHeader ? Th().fontHeader : Th().fontBold);
        st->btnPakImport    = CreateRow(hwnd, ID_BTN_PAK_IMPORT,   RowKind::Button, T("pak.btn_import"));
        st->btnPakRefresh   = CreateRow(hwnd, ID_BTN_PAK_REFRESH,  RowKind::Button, T("game.btn_refresh"));
        st->btnPakDelete    = CreateRow(hwnd, ID_BTN_PAK_DELETE,   RowKind::Button, T("pak.btn_delete"));
        st->btnPakOpenDir   = CreateRow(hwnd, ID_BTN_PAK_OPEN_DIR, RowKind::Button, T("pak.btn_open_dir"));
        st->lvPakMods       = CreateListView(hwnd, ID_LV_PAK_MODS, true);
        SetupPakListViewColumns(st->lvPakMods);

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

    case WM_DRAWITEM:
        if (HandleDrawItem((LPDRAWITEMSTRUCT)lParam)) return TRUE;
        break;

    case WM_CTLCOLORSTATIC:
        if (st && (HWND)lParam == st->lblFpsNote) {
            SetTextColor((HDC)wParam, Th().subtext);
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
        return HandleCtlColor(msg, wParam, lParam);

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wParam, lParam);

    case WM_YOMI_THEME:
        if (st) {
            ApplyThemeAndTexts(st);
            SetWindowTheme(st->editFpsTarget, Th().dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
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
                st->pakMods.clear();
                st->pakDir.clear();
                st->selectedAllIdx = -1;
                FreePreviewImage(st);
                PopulateModsListView(st);
                PopulatePakListView(st);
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
                ReloadPresets(st);
                UpdateHeaderAndButtons(st);
                LayoutPage(st);
                StartScanMods(st);
                if (HasPakSupport(games[foundIdx])) StartScanPakMods(st);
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
            st->allMods = std::move(res->mods);
            PopulateModsListView(st);
            UpdateHeaderAndButtons(st);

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
                    if (HasPakSupport(g)) {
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
            }
            if (!res->ok && !res->message.empty()) {
                Msg(hwnd, res->message, MB_OK | MB_ICONERROR);
            }
        }
        return 0;
    }

    case WM_DROPFILES: {
        HDROP hDrop = (HDROP)wParam;
        UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
        std::vector<std::wstring> paths;
        paths.reserve(count);
        for (UINT i = 0; i < count; ++i) {
            UINT len = DragQueryFileW(hDrop, i, nullptr, 0);
            if (len > 0) {
                std::wstring buf(len + 1, L'\0');
                if (DragQueryFileW(hDrop, i, &buf[0], len + 1) > 0) {
                    buf.resize(len);
                    if (IsDir(buf) || IsArchiveFile(buf) || EndsWithInsensitive(buf, L".pak")) {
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

        if (id == ID_EDIT_FPS_TARGET) {
            if (code == EN_CHANGE) {
                HandleFpsTargetInput(st, false);
                return 0;
            }
            if (code == EN_KILLFOCUS) {
                HandleFpsTargetInput(st, true);
                return 0;
            }
        }

        if (code != BN_CLICKED) break;

        switch (id) {
        case ID_BTN_LAUNCH_MODS:
            OnLaunch(st, true);
            return 0;
        case ID_BTN_LAUNCH_VANILLA:
            OnLaunch(st, false);
            return 0;
        case ID_BTN_INSTALL_IMPORTER:
            OnInstallImporter(st);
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
        case ID_BTN_OPEN_PAK:
        case ID_BTN_PAK_OPEN_DIR:
            OnOpenPakFolder(st);
            return 0;

        case ID_TGL_FPS:
            if (st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) {
                const GameDef& g = Games()[st->gameIndex];
                StateOf(g).fpsUnlock = GetRowToggle(st->tglFps);
                SaveConfig();
            }
            return 0;
        case ID_BTN_FPS_INSTALL:
            OnInstallFpsUnlocker(st);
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

        case ID_BTN_IMPORT_ZIP: {
            std::wstring zip;
            if (PickFile(hwnd, L"Archive (*.zip;*.7z;*.rar)\0*.zip;*.7z;*.rar\0All Files (*.*)\0*.*\0", zip)) {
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
        }
        break;
    }

    case WM_DESTROY:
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

} // namespace

void NotifyGamePageRefresh() {
    if (!g_gamePageHwnd || !IsWindow(g_gamePageHwnd)) return;
    GamePageState* st = GetState(g_gamePageHwnd);
    if (!st || st->gameIndex < 0 || st->gameIndex >= (int)Games().size()) return;
    StartScanMods(st);
    if (HasPakSupport(Games()[st->gameIndex])) {
        StartScanPakMods(st);
    }
}

void RegisterGamePageClass(HINSTANCE hi) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = GamePageProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = kGamePageClass;
    RegisterClassExW(&wc);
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
        st->allMods.clear();
        st->filteredIdx.clear();
        st->pakMods.clear();
        st->pakDir.clear();
        st->selectedAllIdx = -1;
        FreePreviewImage(st);
        PopulateModsListView(st);
        PopulatePakListView(st);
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

    st->allMods.clear();
    st->filteredIdx.clear();
    st->pakMods.clear();
    st->pakDir.clear();
    st->selectedAllIdx = -1;
    FreePreviewImage(st);

    st->searchQuery.clear();
    SetWindowTextW(st->editSearch, L"");
    PopulateModsListView(st);
    PopulatePakListView(st);

    ReloadPresets(st);
    UpdateHeaderAndButtons(st);
    LayoutPage(st);
    StartScanMods(st);
    if (HasPakSupport(g)) {
        StartScanPakMods(st);
    }
    InvalidateRect(page, nullptr, TRUE);
}

} // namespace yomi
