// Yomi-Game Mod Launcher - Game management page (owner: Antigravity)
// Target: C++17, Win32 API only (Win7 SP1+ x86/x64, Win10+ ARM64), mingw-w64 GCC 13 / llvm-mingw clang / MSVC v143.
#include "ui.h"
#include <uxtheme.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <objbase.h>
#include <shobjidl.h>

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
static void StyleProgressBar(HWND pb) {
    if (!pb) return;
    SetWindowTheme(pb, L"", L"");
    const auto& gs = Games();
    int idx = (Cfg().lastGame >= 0 && Cfg().lastGame < (int)gs.size()) ? Cfg().lastGame : 0;
    SendMessageW(pb, PBM_SETBKCOLOR, 0, (LPARAM)Th().panel);
    SendMessageW(pb, PBM_SETBARCOLOR, 0, (LPARAM)gs[idx].accent);
}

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
    ID_PROGRESS,
    ID_LBL_STATUS
};

enum PrivateMsg : UINT {
    WM_GAME_SCAN_DONE   = WM_APP + 10,
    WM_GAME_DETECT_DONE = WM_APP + 11,
    WM_GAME_OP_DONE     = WM_APP + 12
};

enum class OpKind {
    InstallImporter,
    Launch,
    Import,
    ToggleAll,
    ApplyPreset,
    DeleteMods
};

struct ScanResult {
    int gameIndex = -1;
    uint64_t gen = 0;
    std::vector<ModInfo> mods;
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
    bool refreshHeader = false;
    std::wstring message;
};

struct GamePageState {
    HWND hwnd = nullptr;
    int gameIndex = -1;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    uint64_t scanGen = 0;
    bool busy = false;
    bool populating = false;
    bool hasPresets = false;

    std::vector<ModInfo> allMods;
    std::vector<int> filteredIdx;
    int selectedAllIdx = -1;
    std::wstring searchQuery;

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
    HWND btnInstallImporter = nullptr;
    HWND btnPickExe = nullptr;
    HWND btnAutoDetect = nullptr;
    HWND btnOpenMods = nullptr;
    HWND btnOpenImporter = nullptr;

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
    HWND progressBar = nullptr;
    HWND lblStatus = nullptr;
};

// Local GUIDs so IFileOpenDialog compiles and links cleanly across MinGW, clang, and MSVC without -luuid.
static const CLSID kClsidFileOpenDialog = {
    0xDC1C5A9C, 0xE88A, 0x4DDE, { 0xA5, 0xA1, 0x60, 0xF8, 0x2A, 0x20, 0xAE, 0xF7 }
};
static const IID kIidIFileOpenDialog = {
    0xD57C7288, 0xD4AD, 0x4768, { 0xBE, 0x02, 0x9D, 0x96, 0x95, 0x32, 0xD9, 0x60 }
};

std::wstring ToLowerW(const std::wstring& s) {
    std::wstring r = s;
    for (wchar_t& ch : r) {
        ch = (wchar_t)std::towlower(ch);
    }
    return r;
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

void UpdateHeaderAndButtons(GamePageState* st) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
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

    SetRowAccent(st->btnLaunchMods, g.accent);
    SetRowEnabled(st->btnLaunchMods, !st->busy && st->impStatus.installed && exeOk);
    SetRowEnabled(st->btnLaunchVanilla, !st->busy && exeOk);
    SetRowEnabled(st->btnInstallImporter, !st->busy);
    SetRowEnabled(st->btnPickExe, !st->busy);
    SetRowEnabled(st->btnAutoDetect, !st->busy);
    SetRowEnabled(st->btnOpenMods, !st->busy);
    SetRowEnabled(st->btnOpenImporter, !st->busy);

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

void StartScanMods(GamePageState* st) {
    const auto& games = Games();
    if (st->gameIndex < 0 || st->gameIndex >= (int)games.size()) return;
    int idx = st->gameIndex;
    GameDef g = games[idx];
    uint64_t gen = ++st->scanGen;

    SetStatus(st, T("game.scanning"));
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

    // Measure text widths for buttons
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
        { st->btnOpenImporter,    T("game.btn_open_importer") }
    };
    layoutButtonRow(actionBtns, pad, w - pad);
    y += S(10);

    // 3. Mod toolbar: Search + Mod buttons
    int btnH = RowPreferredHeight(RowKind::Button);
    int editH = std::max(S(26), btnH - S(2));
    int searchW = std::min(S(230), std::max(S(140), (w - 2 * pad) / 4));
    MoveWindow(st->editSearch, pad, y + (btnH - editH) / 2, searchW, editH, TRUE);

    std::vector<std::pair<HWND, std::wstring>> modBtns = {
        { st->btnImportZip,    T("game.btn_import_zip") },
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

    // 6. Bottom Status/Progress Bar
    int botH = S(22);
    int botY = std::max(y + S(100), h - pad - botH);
    int progW = std::min(S(200), std::max(S(110), w / 4));
    int progH = S(14);
    MoveWindow(st->lblStatus, pad, botY + S(2), std::max(S(80), w - 2 * pad - progW - gap), S(18), TRUE);
    MoveWindow(st->progressBar, w - pad - progW, botY + (botH - progH) / 2, progW, progH, TRUE);

    // 4 & 5. ListView + Right Preview Panel
    int midH = std::max(S(80), botY - S(8) - y);
    int previewW = (w >= S(680)) ? S(260) : std::max(S(180), w / 3);
    int lvW = std::max(S(160), w - 2 * pad - previewW - gap);

    MoveWindow(st->lvMods, pad, y, lvW, midH, TRUE);
    st->previewRect = { pad + lvW + gap, y, w - pad, y + midH };

    // Stretch column 0 gently if ListView has spare width
    int fixedCols = S(105) + S(115) + S(48) + S(78) + S(92) + S(24);
    int col0 = std::max(S(150), lvW - fixedCols);
    ListView_SetColumnWidth(st->lvMods, 0, col0);
}

int CALLBACK BrowseCallbackProc(HWND hwnd, UINT uMsg, LPARAM /*lParam*/, LPARAM lpData) {
    if (uMsg == BFFM_INITIALIZED && lpData) {
        SendMessageW(hwnd, BFFM_SETSELECTIONW, TRUE, lpData);
    }
    return 0;
}

bool PickFolder(HWND owner, const std::wstring& title, std::wstring& out) {
    out.clear();
    HRESULT hrCo = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    bool needUninit = (hrCo == S_OK || hrCo == S_FALSE);

    bool handledByVistaDialog = false;
    bool ok = false;

    IFileOpenDialog* pDlg = nullptr;
    if (SUCCEEDED(CoCreateInstance(kClsidFileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
                                   kIidIFileOpenDialog, reinterpret_cast<void**>(&pDlg))) && pDlg) {
        handledByVistaDialog = true;
        DWORD opts = 0;
        if (SUCCEEDED(pDlg->GetOptions(&opts))) {
            pDlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
        }
        pDlg->SetTitle(title.c_str());
        HRESULT hrShow = pDlg->Show(owner);
        if (SUCCEEDED(hrShow)) {
            IShellItem* psi = nullptr;
            if (SUCCEEDED(pDlg->GetResult(&psi)) && psi) {
                PWSTR pszPath = nullptr;
                if (SUCCEEDED(psi->GetDisplayName(SIGDN_FILESYSPATH, &pszPath)) && pszPath) {
                    out = pszPath;
                    CoTaskMemFree(pszPath);
                    ok = !out.empty();
                }
                psi->Release();
            }
        }
        pDlg->Release();
    }

    if (!handledByVistaDialog) {
        BROWSEINFOW bi{};
        bi.hwndOwner = owner;
        bi.lpszTitle = title.c_str();
        bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_USENEWUI;
        bi.lpfn = BrowseCallbackProc;
        PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
        if (pidl) {
            wchar_t path[MAX_PATH]{};
            if (SHGetPathFromIDListW(pidl, path)) {
                out = path;
                ok = !out.empty();
            }
            CoTaskMemFree(pidl);
        }
    }

    if (needUninit) CoUninitialize();
    return ok;
}

void RunImportPathsAsync(GamePageState* st, std::vector<std::wstring> paths) {
    if (paths.empty()) return;
    if (st->busy || st->gameIndex < 0) {
        SetStatus(st, T("err.busy"));
        return;
    }

    int idx = st->gameIndex;
    GameDef g = Games()[idx];
    SetBusy(st, true, T("game.importing"));

    auto alive = st->alive;
    HWND hwnd = st->hwnd;

    std::thread([alive, hwnd, idx, g, paths = std::move(paths)]() {
        int okCount = 0;
        std::wstring firstErr;
        int total = (int)paths.size();
        for (int i = 0; i < total; ++i) {
            if (!*alive) return;
            const std::wstring& p = paths[i];
            int pct = (i * 100) / std::max(1, total);
            PostProgressMsg(alive, hwnd, pct, FileNameOf(p));

            std::wstring err;
            bool ok = IsDir(p) ? ImportModFolder(g, p, err) : ImportModArchive(g, p, err);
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
        res->rescan = (okCount > 0);
        if (res->ok) {
            res->message = T("game.import_done");
        } else {
            res->message = firstErr.empty() ? T("err.unknown") : firstErr;
        }
        if (!PostMessageW(hwnd, WM_GAME_OP_DONE, (WPARAM)(res->ok ? 1 : 0), (LPARAM)res)) {
            delete res;
        }
    }).detach();
}

void OnLaunch(GamePageState* st, bool withMods) {
    if (st->busy || st->gameIndex < 0) {
        SetStatus(st, T("err.busy"));
        return;
    }
    int idx = st->gameIndex;
    GameDef g = Games()[idx];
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
    if (st->busy || st->gameIndex < 0) {
        SetStatus(st, T("err.busy"));
        return;
    }
    int idx = st->gameIndex;
    GameDef g = Games()[idx];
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

void OnPickExe(GamePageState* st) {
    if (st->busy || st->gameIndex < 0) return;
    std::wstring picked;
    if (PickFile(st->hwnd, L"Executable (*.exe)\0*.exe\0All Files (*.*)\0*.*\0", picked)) {
        const GameDef& g = Games()[st->gameIndex];
        StateOf(g).exePath = picked;
        RefreshSidebar();  // show the game's own icon (Claude integration)
        SaveConfig();
        UpdateHeaderAndButtons(st);
        SetStatus(st, picked);
    }
}

void OnAutoDetect(GamePageState* st) {
    if (st->busy || st->gameIndex < 0) {
        SetStatus(st, T("err.busy"));
        return;
    }
    int idx = st->gameIndex;
    GameDef g = Games()[idx];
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

void OnToggleAll(GamePageState* st, bool enable) {
    if (st->busy || st->gameIndex < 0) {
        SetStatus(st, T("err.busy"));
        return;
    }
    if (st->allMods.empty()) return;

    int idx = st->gameIndex;
    GameDef g = Games()[idx];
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
    if (st->busy || st->gameIndex < 0) return;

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
    GameDef g = Games()[idx];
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

void OnPresetSave(GamePageState* st) {
    if (st->busy || st->gameIndex < 0) return;
    std::wstring name = GetSelectedPreset(st);
    if (!InputBox(st->hwnd, T("game.preset_prompt_title"), T("game.preset_prompt_msg"), name)) {
        return;
    }
    if (name.empty()) return;

    const GameDef& g = Games()[st->gameIndex];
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
    if (st->busy || st->gameIndex < 0) {
        SetStatus(st, T("err.busy"));
        return;
    }
    std::wstring name = GetSelectedPreset(st);
    if (name.empty()) return;

    int idx = st->gameIndex;
    GameDef g = Games()[idx];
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
    if (st->busy || st->gameIndex < 0) return;
    std::wstring name = GetSelectedPreset(st);
    if (name.empty()) return;

    if (Msg(st->hwnd, FormatSafe1("game.preset_delete_confirm", name), MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }

    const GameDef& g = Games()[st->gameIndex];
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
    SetFont(st->editSearch, Th().font);
    SetFont(st->lblPreset, Th().fontSmall);
    SetFont(st->cmbPresets, Th().font);
    SetFont(st->lblStatus, Th().fontSmall);

    SetRowTitle(st->btnLaunchMods,      T("game.btn_launch_mods"));
    SetRowTitle(st->btnLaunchVanilla,   T("game.btn_launch_vanilla"));
    SetRowTitle(st->btnInstallImporter, T("game.btn_install_importer"));
    SetRowTitle(st->btnPickExe,         T("game.btn_pick_exe"));
    SetRowTitle(st->btnAutoDetect,      T("game.btn_autodetect"));
    SetRowTitle(st->btnOpenMods,        T("game.btn_open_mods"));
    SetRowTitle(st->btnOpenImporter,    T("game.btn_open_importer"));

    SetRowTitle(st->btnImportZip,       T("game.btn_import_zip"));
    SetRowTitle(st->btnImportFolder,    T("game.btn_import_folder"));
    SetRowTitle(st->btnRefresh,         T("game.btn_refresh"));
    SetRowTitle(st->btnEnableAll,       T("game.btn_enable_all"));
    SetRowTitle(st->btnDisableAll,      T("game.btn_disable_all"));

    SetWindowTextW(st->lblPreset,       T("game.preset_label"));
    SetRowTitle(st->btnPresetSave,      T("game.preset_save"));
    SetRowTitle(st->btnPresetApply,     T("game.preset_apply"));
    SetRowTitle(st->btnPresetDelete,    T("game.preset_delete"));

    SendMessageW(st->editSearch, EM_SETCUEBANNER, FALSE, (LPARAM)T("game.search_placeholder"));

    ThemeListView(st->lvMods);
    SetupListViewColumns(st->lvMods);
    PopulateModsListView(st);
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
        if (st->gameIndex >= 0 && st->gameIndex < (int)Games().size()) {
            const GameDef& g = Games()[st->gameIndex];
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

        // 5. Right Preview Panel
        int pw = st->previewRect.right - st->previewRect.left;
        int ph = st->previewRect.bottom - st->previewRect.top;
        if (pw > S(40) && ph > S(40)) {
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
            DrawTextW(drawDC, T("game.drop_hint"), -1, &hintRc, DT_CENTER | DT_BOTTOM | DT_WORDBREAK);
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

        st->editSearch      = CreateEdit(hwnd, ID_EDIT_SEARCH, L"");
        st->btnImportZip    = CreateRow(hwnd, ID_BTN_IMPORT_ZIP,    RowKind::Button, T("game.btn_import_zip"));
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
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wParam, lParam);

    case WM_YOMI_THEME:
        if (st) { ApplyThemeAndTexts(st); StyleProgressBar(st->progressBar); }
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

            int enabledCount = 0;
            for (const auto& m : st->allMods) {
                if (m.enabled) ++enabledCount;
            }
            std::wstring summary = FormatSummary(enabledCount, st->allMods.size());
            SetStatus(st, summary, st->busy ? -1 : 0);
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
                    if (res->paths.size() > 1) {
                        std::wstring msg = FormatSafe1("game.detect_found", std::to_wstring(res->paths.size()));
                        msg += L"\n";
                        for (const auto& p : res->paths) {
                            msg += L"\n• " + p;
                        }
                        Msg(hwnd, msg, MB_OK | MB_ICONINFORMATION);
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
                    paths.push_back(std::move(buf));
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
        }
        break;
    }

    case WM_NOTIFY: {
        if (!st) break;
        NMHDR* hdr = reinterpret_cast<NMHDR*>(lParam);
        if (!hdr || hdr->idFrom != ID_LV_MODS) break;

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
        break;
    }

    case WM_DESTROY:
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
    const auto& games = Games();
    if (gameIndex < 0 || gameIndex >= (int)games.size()) return;

    GamePageState* st = GetState(page);
    if (!st) return;

    st->gameIndex = gameIndex;
    Cfg().lastGame = gameIndex;
    SaveConfig();

    st->allMods.clear();
    st->filteredIdx.clear();
    st->selectedAllIdx = -1;
    FreePreviewImage(st);

    st->searchQuery.clear();
    SetWindowTextW(st->editSearch, L"");
    PopulateModsListView(st);

    ReloadPresets(st);
    UpdateHeaderAndButtons(st);
    LayoutPage(st);
    StartScanMods(st);
    InvalidateRect(page, nullptr, TRUE);
}

} // namespace yomi
