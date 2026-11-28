// Yomi-Game Mod Launcher - Settings page (Aniyomi/Mangayomi/Nekoyomi style), Extensions Dialog, Log Viewer, Projects Dialog.
// Owner: Antigravity (ui_settings.cpp)
#include "ui.h"
#include <uxtheme.h>
#include <commctrl.h>
#include <ole2.h>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <memory>
#include <thread>
#include <vector>

namespace yomi {

extern void RegisterGamePageClass(HINSTANCE hi);
extern void RegisterSearchPageClass(HINSTANCE hi);
extern bool SyncPresetHotkeys();
extern void NotifySearchPageRefresh();

namespace {

HINSTANCE g_hInst = nullptr;
HWND      g_logWnd = nullptr;
HWND      g_projWnd = nullptr;
HWND      g_extWnd = nullptr;

constexpr wchar_t kSettingsClass[]     = L"YomiSettingsPage";
constexpr wchar_t kFpsCardClass[]      = L"YomiFpsCard";
constexpr wchar_t kExtAddCardClass[]   = L"YomiExtAddCard";
constexpr wchar_t kExtIndexCardClass[] = L"YomiExtIndexCard";
constexpr wchar_t kSrcCardClass[]      = L"YomiSrcCard";
constexpr wchar_t kLogViewerClass[]    = L"YomiLogViewer";
constexpr wchar_t kProjectsClass[]     = L"YomiProjectsDialog";
constexpr wchar_t kExtensionsClass[]   = L"YomiExtensionsDialog";

enum SettingsControlId {
    ID_HDR_GENERAL = 1001,
    ID_SET_LANG,
    ID_SET_THEME,
    ID_SET_CONFIRM_DELETE,
    ID_SET_DATA_DIR,
    ID_SET_MODE,

    ID_HDR_EXT,
    ID_EXT_MANAGE,
    ID_EXT_ADD_EDIT,
    ID_EXT_ADD_BTN,
    ID_EXT_AUTO_UPDATE,
    ID_EXT_INSTALL_ALL,
    ID_EXT_CHECK,
    ID_EXT_GUIDE,
    ID_HDR_SOURCES,
    ID_SET_SHOW_NSFW,

    ID_HDR_STORAGE,
    ID_STORAGE_DIR,
    ID_STORAGE_CHANGE,
    ID_STORAGE_RESET,

    ID_HDR_SEARCH,
    ID_SEARCH_NEXUS_KEY,
    ID_SEARCH_CF_KEY,
    ID_SEARCH_KEY_GUIDE,

    ID_HDR_MODMENU,
    ID_MOD_AUTORELOAD,
    ID_MOD_PRESET_HOTKEYS,

    ID_HDR_FPS,
    ID_FPS_SOURCE,

    ID_HDR_ABOUT,
    ID_ABOUT_VERSION,
    ID_ABOUT_ARCHIVE_TOOLS,
    ID_ABOUT_CHECK_START,
    ID_ABOUT_AUTO_UPDATE,
    ID_ABOUT_CHECK_NOW,
    ID_ABOUT_PROJECTS,
    ID_ABOUT_REPORT_BUG,
    ID_ABOUT_ENABLE_LOG,
    ID_ABOUT_VIEW_LOG,
    ID_ABOUT_SHARE_LOG,
    ID_ABOUT_WEBSITE,
    ID_ABOUT_REPO,
    ID_ABOUT_LICENSE,

    ID_SHARE_COPY = 1101,
    ID_SHARE_EXPORT,
    ID_SHARE_FOLDER,

    ID_KEYGUIDE_NEXUS = 1110,
    ID_KEYGUIDE_CF,

    ID_FPS_CARD_COMBO = 1201,
    ID_FPS_CARD_APPLY = 1202,
    ID_FPS_CARD_EDIT  = 1203,
    ID_FPS_TOGGLE_BASE = 1300,
    ID_EXT_INDEX_DEL_BASE = 1400,
    ID_SRC_TOGGLE_BASE = 1500,
    ID_SRC_HOME_BASE   = 1550
};

enum SettingsPrivateMsg : UINT {
    WM_SETTINGS_EXT_CHECK_DONE    = WM_APP + 20,
    WM_SETTINGS_STORAGE_PROGRESS  = WM_APP + 21,
    WM_SETTINGS_STORAGE_DONE      = WM_APP + 22,
    WM_SETTINGS_EXT_ADD_DONE      = WM_APP + 23,
    WM_SETTINGS_EXT_INSTALL_ALL_PROGRESS = WM_APP + 24,
    WM_SETTINGS_EXT_INSTALL_ALL_DONE     = WM_APP + 25,
    WM_FPS_INSTALL_PROG           = WM_APP + 35,
    WM_FPS_INSTALL_DONE           = WM_APP + 36
};

enum LogViewerControlId {
    ID_LOG_EDIT = 2001,
    ID_LOG_REFRESH,
    ID_LOG_COPY,
    ID_LOG_CLEAR,
    ID_LOG_EXPORT,
    ID_LOG_FOLDER,
    ID_LOG_CLOSE
};

enum ProjectsControlId {
    ID_LV_PROJ = 3001,
    ID_PROJ_OPEN,
    ID_PROJ_CLOSE
};

enum ExtensionsControlId {
    ID_LV_EXT = 4001,
    ID_EXT_BTN_INSTALL,
    ID_EXT_BTN_TOGGLE,
    ID_EXT_BTN_UNINSTALL,
    ID_EXT_BTN_ADD,
    ID_EXT_BTN_CHECK,
    ID_EXT_BTN_CLOSE,
    ID_EXT_STATUS,
    ID_EXT_PROGRESS
};

enum ExtensionsPrivateMsg : UINT {
    WM_EXT_CHECK_DONE   = WM_APP + 30,
    WM_EXT_INSTALL_DONE = WM_APP + 31
};

static HINSTANCE AppInstance() {
    return g_hInst ? g_hInst : GetModuleHandleW(nullptr);
}

static void CenterWindowOverOwner(HWND hwnd, HWND owner) {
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
    if (x + w > wa.right) x = (std::max)((int)wa.left, (int)wa.right - w);
    if (y + h > wa.bottom) y = (std::max)((int)wa.top, (int)wa.bottom - h);

    SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);
}

static std::wstring UrlEncodeUtf8(const std::wstring& ws) {
    std::string utf8 = WToUtf8(ws);
    static const wchar_t kHex[] = L"0123456789ABCDEF";
    std::wstring out;
    out.reserve(utf8.size() * 3);
    for (unsigned char c : utf8) {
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

static std::wstring NormalizeCrLf(const std::wstring& text) {
    std::wstring out;
    out.reserve(text.size() + text.size() / 16);
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == L'\n' && (i == 0 || text[i - 1] != L'\r')) {
            out.push_back(L'\r');
        }
        out.push_back(text[i]);
    }
    return out;
}

static int MeasureButtonWidth(HWND hwnd, const wchar_t* text, int minWidth) {
    if (!text) return minWidth;
    HDC hdc = GetDC(hwnd);
    SIZE sz{};
    if (hdc) {
        HFONT f = Th().fontBold ? Th().fontBold : Th().font;
        HGDIOBJ old = f ? SelectObject(hdc, f) : nullptr;
        GetTextExtentPoint32W(hdc, text, static_cast<int>(wcslen(text)), &sz);
        if (old) SelectObject(hdc, old);
        ReleaseDC(hwnd, hdc);
    }
    return (std::max)(minWidth, static_cast<int>(sz.cx) + S(28));
}

static std::wstring TrimWS(const std::wstring& s) {
    size_t b = 0;
    while (b < s.size() && iswspace(s[b])) ++b;
    size_t e = s.size();
    while (e > b && iswspace(s[e - 1])) --e;
    return s.substr(b, e - b);
}

static std::wstring NormalizePathNoSlash(std::wstring p) {
    p = TrimWS(p);
    while (p.size() > 3 && (p.back() == L'\\' || p.back() == L'/')) {
        p.pop_back();
    }
    return p;
}

static std::wstring MaskApiKey(const std::wstring& key) {
    if (key.empty()) return T("search.key_unset");
    if (key.size() <= 4) return L"••••";
    return std::wstring(L"••••") + key.substr(key.size() - 4);
}

static std::wstring BuildBugReportUrl() {
    std::wstring title = std::wstring(L"[Bug] ") + YOMI_APP_NAME + L" v" + YOMI_VERSION;
    std::wstring body;
    body += L"**Version:** ";
    body += YOMI_VERSION;
    body += L"\n**OS / Architecture:** ";
    body += OsDescription();
    body += L"\n\n**Description:**\n";
    body += (Cfg().lang == 0)
        ? L"(Mô tả ngắn gọn lỗi bạn gặp phải và các bước tái hiện)\n\n"
        : L"(Please briefly describe the issue and steps to reproduce)\n\n";
    body += L"**Logs:**\n";
    body += (Cfg().lang == 0)
        ? L"(Vui lòng đính kèm file nhật ký từ Cài đặt -> Giới thiệu ứng dụng -> Chia sẻ nhật ký ứng dụng)"
        : L"(Please attach the log file via Settings -> About -> Share app logs)";

    return std::wstring(YOMI_ISSUES_URL)
        + L"?title=" + UrlEncodeUtf8(title)
        + L"&body=" + UrlEncodeUtf8(body);
}

static bool LooksLikeGitHubRepo(const std::wstring& raw) {
    std::wstring s = TrimWS(raw);
    if (s.empty()) return false;
    if (s.find(L"://") == std::wstring::npos && !IStartsWith(s, L"github.com/")) {
        return s.find(L'/') != std::wstring::npos;
    }
    if (s.size() >= 5 && IEquals(s.substr(s.size() - 5), L".json")) return false;
    const wchar_t* ghPrefixes[] = {
        L"https://github.com/", L"http://github.com/",
        L"https://www.github.com/", L"http://www.github.com/", L"github.com/"
    };
    for (auto* p : ghPrefixes) {
        if (IStartsWith(s, p)) {
            std::wstring rest = s.substr(wcslen(p));
            size_t sl = rest.find(L'/');
            if (sl != std::wstring::npos && sl > 0 && sl + 1 < rest.size()) {
                return true;
            }
        }
    }
    return false;
}

static bool AddRepoOrIndex(const std::wstring& input, bool& outAddedIndex, std::wstring& err) {
    if (LooksLikeGitHubRepo(input)) {
        outAddedIndex = false;
        return AddExtensionRepo(input, err);
    }
    outAddedIndex = true;
    return AddExtensionIndex(input, err);
}

// ============================================================================
// Settings Page (YomiSettingsPage)
// ============================================================================

struct SettingsState {
    VStack stack;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    bool busy = false;
    bool isResettingStorage = false;

    HWND hdrGeneral     = nullptr;
    HWND rLang          = nullptr;
    HWND rTheme         = nullptr;
    HWND rConfirmDelete = nullptr;
    HWND rDataDir       = nullptr;
    HWND rMode          = nullptr;

    HWND hdrExt         = nullptr;
    HWND rExtManage     = nullptr;
    HWND cExtAdd        = nullptr;
    std::vector<HWND> extIndexCards;
    HWND rExtAutoUpdate = nullptr;
    HWND rExtInstallAll = nullptr;
    HWND rExtCheck      = nullptr;
    HWND rExtGuide      = nullptr;

    HWND hdrSources     = nullptr;
    std::vector<HWND> srcCards;
    HWND rShowNsfw      = nullptr;

    HWND hdrStorage     = nullptr;
    HWND rStorageDir    = nullptr;
    HWND rStorageChange = nullptr;
    HWND rStorageReset  = nullptr;

    HWND hdrSearch      = nullptr;
    HWND rNexusKey      = nullptr;
    HWND rCfKey         = nullptr;
    HWND rKeyGuide      = nullptr;

    HWND hdrModMenu     = nullptr;
    HWND rModAutoReload = nullptr;
    HWND rPresetHotkeys = nullptr;

    HWND hdrFps         = nullptr;
    HWND lblFpsSource   = nullptr;
    struct FpsGameRow {
        std::wstring gameId;
        HWND card    = nullptr;
        HWND rToggle = nullptr;
    };
    std::vector<FpsGameRow> fpsRows;

    HWND hdrAbout       = nullptr;
    HWND rVersion       = nullptr;
    HWND rArchiveTools  = nullptr;
    HWND rCheckStart    = nullptr;
    HWND rAutoUpdate    = nullptr;
    HWND rCheckNow      = nullptr;
    HWND rProjects      = nullptr;
    HWND rReportBug     = nullptr;
    HWND rEnableLog     = nullptr;
    HWND rViewLog       = nullptr;
    HWND rShareLog      = nullptr;
    HWND rWebsite       = nullptr;
    HWND rRepo          = nullptr;
    HWND rLicense       = nullptr;
};

static std::wstring FormatCurrentFps(int fps) {
    std::wstring tmpl = T("fpsreg.current_fmt");
    size_t pos = tmpl.find(L"%d");
    if (pos != std::wstring::npos) {
        tmpl.replace(pos, 2, std::to_wstring(fps));
    } else {
        tmpl += L" " + std::to_wstring(fps);
    }
    return tmpl;
}

static std::wstring FormatFpsApplyOk(int fps, const std::wstring& gameName) {
    std::wstring tmpl = T("fpsreg.apply_ok");
    size_t pD = tmpl.find(L"%d");
    if (pD != std::wstring::npos) tmpl.replace(pD, 2, std::to_wstring(fps));
    size_t pS = tmpl.find(L"%s");
    if (pS != std::wstring::npos) tmpl.replace(pS, 2, gameName);
    return tmpl;
}

struct FpsCardState {
    std::wstring gameId;
    bool isGiPackage = false;
    HWND combo      = nullptr;
    HWND editTarget = nullptr;
    HWND btnApply   = nullptr;
    bool updatingEdit = false;
    bool installing   = false;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    std::vector<int> options;
    std::wstring titleText;
    std::wstring statusText;
    COLORREF accent = RGB(0x7C, 0x5C, 0xFF);
};

static int SelectedCardFps(FpsCardState* cs) {
    if (!cs || !cs->combo || cs->options.empty()) return 60;
    int sel = static_cast<int>(SendMessageW(cs->combo, CB_GETCURSEL, 0, 0));
    if (sel >= 0 && sel < static_cast<int>(cs->options.size())) return cs->options[sel];
    return cs->options[0];
}

static int ReadCardFpsTarget(FpsCardState* cs) {
    if (!cs) return 120;
    if (cs->isGiPackage) {
        int val = 120;
        if (cs->editTarget) {
            wchar_t buf[32]{};
            GetWindowTextW(cs->editTarget, buf, 31);
            val = _wtoi(buf);
        }
        return (std::max)(30, (std::min)(360, val > 0 ? val : 120));
    }
    return SelectedCardFps(cs);
}

static void RefreshFpsCardData(HWND card, FpsCardState* cs) {
    if (!cs) return;
    const GameDef* g = FindGame(cs->gameId);
    if (!g) return;

    cs->titleText = (Cfg().lang == 0 && g->nameVi && *g->nameVi) ? g->nameVi
                  : (g->nameEn && *g->nameEn ? g->nameEn : cs->gameId);
    cs->accent = g->accent;

    if (cs->isGiPackage) {
        if (!cs->installing) {
            FpsUnlockerStatus st = GetFpsUnlockerStatus();
            std::wstring pkgStatus = st.installed
                ? (std::wstring(T("fps.installed")) + (st.version.empty() ? L"" : L" " + st.version))
                : std::wstring(T("fps.missing"));
            cs->statusText = pkgStatus + L" · " + T("fps.target_short");
        }
        int clamped = (std::max)(30, (std::min)(360, StateOf(*g).fpsTarget > 0 ? StateOf(*g).fpsTarget : 120));
        if (cs->editTarget) {
            cs->updatingEdit = true;
            SetWindowTextW(cs->editTarget, std::to_wstring(clamped).c_str());
            cs->updatingEdit = false;
            SetFont(cs->editTarget, Th().font);
            SetWindowTheme(cs->editTarget, Th().dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
            EnableWindow(cs->editTarget, !cs->installing);
        }
        if (cs->btnApply) {
            SetRowTitle(cs->btnApply, T("fps.install_update_btn"));
            SetRowAccent(cs->btnApply, cs->accent);
            SetRowEnabled(cs->btnApply, !cs->installing);
        }
        if (card) InvalidateRect(card, nullptr, FALSE);
        return;
    }

    int curFps = 0;
    std::wstring readErr;
    bool hasCur = ReadGameFpsSetting(*g, curFps, readErr);
    cs->statusText = hasCur ? FormatCurrentFps(curFps) : T("fpsreg.current_unknown");

    cs->options = GameFpsOptions(*g);
    int desired = StateOf(*g).fpsTarget;
    bool matchesDesired = false;
    for (int opt : cs->options) if (opt == desired) { matchesDesired = true; break; }
    if (!matchesDesired && hasCur) desired = curFps;

    if (cs->combo) {
        SendMessageW(cs->combo, CB_RESETCONTENT, 0, 0);
        int selIdx = 0;
        for (int i = 0; i < static_cast<int>(cs->options.size()); ++i) {
            std::wstring label = std::to_wstring(cs->options[i]) + L" FPS";
            SendMessageW(cs->combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
            if (cs->options[i] == desired) selIdx = i;
        }
        if (!cs->options.empty()) {
            SendMessageW(cs->combo, CB_SETCURSEL, static_cast<WPARAM>(selIdx), 0);
        }
        SetFont(cs->combo, Th().font);
        SetWindowTheme(cs->combo, Th().dark ? L"DarkMode_CFD" : L"Explorer", nullptr);
        SendMessageW(cs->combo, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), S(24));
    }
    if (cs->btnApply) {
        SetRowTitle(cs->btnApply, T("app.apply"));
        SetRowAccent(cs->btnApply, cs->accent);
    }
    if (card) InvalidateRect(card, nullptr, FALSE);
}

static void LayoutFpsCard(HWND card, FpsCardState* cs) {
    if (!cs) return;
    RECT rc{}; GetClientRect(card, &rc);
    int w = static_cast<int>(rc.right - rc.left);
    int h = static_cast<int>(rc.bottom - rc.top);
    int padR = S(16);
    int gap = S(8);
    int btnH = S(32);

    if (cs->isGiPackage) {
        int btnW = MeasureButtonWidth(card, T("fps.install_update_btn"), S(170));
        int editW = S(68);
        int editH = S(28);
        int btnX = (std::max)(S(16), w - padR - btnW);
        int editX = (std::max)(S(16), btnX - gap - editW);
        if (cs->btnApply) MoveWindow(cs->btnApply, btnX, (h - btnH) / 2, btnW, btnH, TRUE);
        if (cs->editTarget) MoveWindow(cs->editTarget, editX, (h - editH) / 2, editW, editH, TRUE);
        return;
    }

    int btnW = MeasureButtonWidth(card, T("app.apply"), S(84));
    int cmbW = S(96);
    int cmbH = S(28);

    int btnX = (std::max)(S(16), w - padR - btnW);
    int cmbX = (std::max)(S(16), btnX - gap - cmbW);
    if (cs->btnApply) MoveWindow(cs->btnApply, btnX, (h - btnH) / 2, btnW, btnH, TRUE);
    if (cs->combo) {
        SendMessageW(cs->combo, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), S(24));
        MoveWindow(cs->combo, cmbX, (h - cmbH) / 2, cmbW, S(180), TRUE);
    }
}

static LRESULT CALLBACK FpsCardWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* cs = reinterpret_cast<FpsCardState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            auto* csInit = reinterpret_cast<FpsCardState*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
            cs = csInit;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs));
            if (cs->isGiPackage) {
                cs->editTarget = CreateWindowExW(
                    0, L"EDIT", L"120",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER | ES_CENTER,
                    0, 0, S(68), S(28), hwnd,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_FPS_CARD_EDIT)),
                    AppInstance(), nullptr);
                SetFont(cs->editTarget, Th().font);
                MakeRoundedInput(cs->editTarget);
            } else {
                cs->combo = CreateWindowExW(
                    0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                    0, 0, S(96), S(180), hwnd,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_FPS_CARD_COMBO)),
                    AppInstance(), nullptr);
                MakeRoundedInput(cs->combo);
            }
            cs->btnApply = CreateRow(hwnd, ID_FPS_CARD_APPLY, RowKind::Button, L"", L"", true);
            RefreshFpsCardData(hwnd, cs);
            LayoutFpsCard(hwnd, cs);
            return 0;
        }
        case WM_SIZE:
            LayoutFpsCard(hwnd, cs);
            return 0;
        case WM_YOMI_THEME:
            RefreshFpsCardData(hwnd, cs);
            LayoutFpsCard(hwnd, cs);
            return 0;
        case WM_MOUSEWHEEL:
            return SendMessageW(GetParent(hwnd), msg, wParam, lParam);
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC dc = BeginPaint(hwnd, &ps);
            RECT rc{}; GetClientRect(hwnd, &rc);
            int w = rc.right - rc.left, h = rc.bottom - rc.top;
            HDC mem = CreateCompatibleDC(dc);
            HBITMAP bmp = CreateCompatibleBitmap(dc, (std::max)(1, w), (std::max)(1, h));
            HGDIOBJ ob = SelectObject(mem, bmp);
            FillRect(mem, &rc, Th().bgBrush);

            HPEN pen = CreatePen(PS_SOLID, 1, Th().border);
            HGDIOBJ op = SelectObject(mem, pen);
            HGDIOBJ obr = SelectObject(mem, Th().panelBrush);
            RoundRect(mem, 0, 0, w, h, S(14), S(14));
            SelectObject(mem, op);
            SelectObject(mem, obr);
            DeleteObject(pen);

            if (cs) {
                int rightLim = w - S(220);
                HWND rightCtl = cs->editTarget ? cs->editTarget : cs->combo;
                if (rightCtl) {
                    RECT cr{}; GetWindowRect(rightCtl, &cr);
                    POINT tl{ cr.left, cr.top };
                    ScreenToClient(hwnd, &tl);
                    rightLim = tl.x - S(12);
                }
                SetBkMode(mem, TRANSPARENT);
                int left = S(16);
                if (rightLim > left + S(20)) {
                    SelectObject(mem, Th().font);
                    SetTextColor(mem, Th().text);
                    RECT tr = { left, S(9), rightLim, h / 2 + S(2) };
                    DrawTextW(mem, cs->titleText.c_str(), -1, &tr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

                    SelectObject(mem, Th().fontSmall);
                    SetTextColor(mem, Th().subtext);
                    RECT sr = { left, h / 2 + S(2), rightLim, h - S(4) };
                    DrawTextW(mem, cs->statusText.c_str(), -1, &sr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                }
            }
            BitBlt(dc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
            SelectObject(mem, ob);
            DeleteObject(bmp);
            DeleteDC(mem);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DRAWITEM:
            if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lParam))) return TRUE;
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLORBTN:
            return HandleCtlColor(msg, wParam, lParam);
        case WM_FPS_INSTALL_PROG: {
            auto* msgPtr = reinterpret_cast<std::wstring*>(lParam);
            std::wstring text = msgPtr ? *msgPtr : L"";
            delete msgPtr;
            if (!cs) return 0;
            int pct = (std::max)(0, (std::min)(100, static_cast<int>(wParam)));
            cs->statusText = (text.empty() ? std::wstring(T("fps.installing")) : text) + L" (" + std::to_wstring(pct) + L"%)";
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_FPS_INSTALL_DONE: {
            auto* errPtr = reinterpret_cast<std::wstring*>(lParam);
            std::wstring err = errPtr ? *errPtr : L"";
            delete errPtr;
            if (!cs) return 0;
            cs->installing = false;
            RefreshFpsCardData(hwnd, cs);
            HWND mainWnd = MainWindow() ? MainWindow() : hwnd;
            if (wParam) {
                Msg(mainWnd, T("fps.install_ok"));
            } else {
                LOGW(L"InstallFpsUnlocker failed: %ls", err.c_str());
                Msg(mainWnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
            }
            return 0;
        }
        case WM_COMMAND: {
            if (!cs) break;
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);
            if (cs->isGiPackage && id == ID_FPS_CARD_EDIT) {
                if (cs->updatingEdit) return 0;
                const GameDef* g = FindGame(cs->gameId);
                if (!g) return 0;
                if (code == EN_CHANGE) {
                    wchar_t buf[32]{};
                    GetWindowTextW(cs->editTarget, buf, 31);
                    int val = _wtoi(buf);
                    if (val >= 30 && val <= 360) {
                        StateOf(*g).fpsTarget = val;
                        SaveConfig();
                    }
                    return 0;
                }
                if (code == EN_KILLFOCUS) {
                    int clamped = ReadCardFpsTarget(cs);
                    cs->updatingEdit = true;
                    SetWindowTextW(cs->editTarget, std::to_wstring(clamped).c_str());
                    cs->updatingEdit = false;
                    StateOf(*g).fpsTarget = clamped;
                    SaveConfig();
                    return 0;
                }
                return 0;
            }
            if (!cs->isGiPackage && id == ID_FPS_CARD_COMBO && code == CBN_SELCHANGE) {
                if (const GameDef* g = FindGame(cs->gameId)) {
                    StateOf(*g).fpsTarget = SelectedCardFps(cs);
                    SaveConfig();
                }
                return 0;
            }
            if (id == ID_FPS_CARD_APPLY && (code == BN_CLICKED || code == 0)) {
                const GameDef* g = FindGame(cs->gameId);
                if (!g) return 0;
                if (cs->isGiPackage) {
                    if (cs->installing) return 0;
                    cs->installing = true;
                    cs->statusText = T("fps.installing");
                    if (cs->btnApply) SetRowEnabled(cs->btnApply, false);
                    if (cs->editTarget) EnableWindow(cs->editTarget, FALSE);
                    InvalidateRect(hwnd, nullptr, FALSE);
                    auto alive = cs->alive;
                    std::thread([hwnd, alive]() {
                        std::wstring err;
                        bool ok = InstallFpsUnlocker([hwnd, alive](int pct, const std::wstring& msg) {
                            if (!*alive) return;
                            auto* txt = new std::wstring(msg);
                            if (!PostMessageW(hwnd, WM_FPS_INSTALL_PROG, static_cast<WPARAM>(pct), reinterpret_cast<LPARAM>(txt))) {
                                delete txt;
                            }
                        }, err);
                        if (*alive) {
                            auto* ep = new std::wstring(err);
                            if (!PostMessageW(hwnd, WM_FPS_INSTALL_DONE, ok ? 1 : 0, reinterpret_cast<LPARAM>(ep))) {
                                delete ep;
                            }
                        }
                    }).detach();
                    return 0;
                }
                int fps = SelectedCardFps(cs);
                StateOf(*g).fpsTarget = fps;
                SaveConfig();
                std::wstring err;
                HWND mainWnd = MainWindow() ? MainWindow() : hwnd;
                if (ApplyGameFpsSetting(*g, fps, err)) {
                    RefreshFpsCardData(hwnd, cs);
                    Msg(mainWnd, FormatFpsApplyOk(fps, cs->titleText));
                } else {
                    LOGW(L"ApplyGameFpsSetting(%ls, %d) failed: %ls", g->id, fps, err.c_str());
                    Msg(mainWnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
                }
                return 0;
            }
            break;
        }
        case WM_DESTROY:
            if (cs) {
                *cs->alive = false;
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                delete cs;
            }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ----------------------------------------------------------------------------
// 0.0.5 Settings Cards: ExtAddCard, ExtIndexCard, SrcCard
// ----------------------------------------------------------------------------

static void PaintRoundedCardBg(HWND hwnd, HDC dc) {
    RECT rc{}; GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, (std::max)(1, w), (std::max)(1, h));
    HGDIOBJ ob = SelectObject(mem, bmp);
    FillRect(mem, &rc, Th().bgBrush);

    HPEN pen = CreatePen(PS_SOLID, 1, Th().border);
    HGDIOBJ op = SelectObject(mem, pen);
    HGDIOBJ obr = SelectObject(mem, Th().panelBrush);
    RoundRect(mem, 0, 0, w, h, S(14), S(14));
    SelectObject(mem, op);
    SelectObject(mem, obr);
    DeleteObject(pen);

    BitBlt(dc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
    SelectObject(mem, ob);
    DeleteObject(bmp);
    DeleteDC(mem);
}

struct ExtAddCardState {
    HWND edit   = nullptr;
    HWND btnAdd = nullptr;
};

static LRESULT CALLBACK ExtAddEditEnterSubclass(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_KEYDOWN && wp == VK_RETURN) {
        HWND card = GetParent(h);
        if (card) SendMessageW(GetParent(card), WM_COMMAND, MAKEWPARAM(ID_EXT_ADD_BTN, BN_CLICKED), reinterpret_cast<LPARAM>(card));
        return 0;
    }
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(h, ExtAddEditEnterSubclass, 55);
    }
    return DefSubclassProc(h, msg, wp, lp);
}

static void LayoutExtAddCard(HWND hwnd, ExtAddCardState* cs) {
    if (!cs) return;
    RECT rc{}; GetClientRect(hwnd, &rc);
    int w = static_cast<int>(rc.right - rc.left);
    int h = static_cast<int>(rc.bottom - rc.top);
    int padX = S(16);
    int gap = S(8);
    int btnW = MeasureButtonWidth(hwnd, T("ext.btn_add_short"), S(88));
    int btnH = S(30);
    int editH = S(28);
    int rowY = (std::max)(S(46), h - S(38));
    int btnX = (std::max)(padX, w - padX - btnW);
    int editW = (std::max)(S(120), btnX - padX - gap);
    if (cs->edit) MoveWindow(cs->edit, padX, rowY, editW, editH, TRUE);
    if (cs->btnAdd) MoveWindow(cs->btnAdd, btnX, rowY - (btnH - editH) / 2, btnW, btnH, TRUE);
}

static void RefreshExtAddCard(HWND hwnd, ExtAddCardState* cs) {
    if (!cs) return;
    if (cs->edit) {
        SetFont(cs->edit, Th().font);
        SetWindowTheme(cs->edit, Th().dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        SendMessageW(cs->edit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(T("ext.add_repo_hint")));
        InvalidateRect(cs->edit, nullptr, TRUE);
    }
    if (cs->btnAdd) {
        SetRowTitle(cs->btnAdd, T("ext.btn_add_short"));
        SetRowAccent(cs->btnAdd, Th().accent);
    }
    InvalidateRect(hwnd, nullptr, FALSE);
}

static LRESULT CALLBACK ExtAddCardWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* cs = reinterpret_cast<ExtAddCardState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            cs = new ExtAddCardState();
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs));
            cs->edit = CreateEdit(hwnd, ID_EXT_ADD_EDIT, L"", false, false);
            MakeRoundedInput(cs->edit);
            SetWindowSubclass(cs->edit, ExtAddEditEnterSubclass, 55, 0);
            cs->btnAdd = CreateRow(hwnd, ID_EXT_ADD_BTN, RowKind::Button, L"", L"", true);
            RefreshExtAddCard(hwnd, cs);
            LayoutExtAddCard(hwnd, cs);
            return 0;
        }
        case WM_SIZE:
            LayoutExtAddCard(hwnd, cs);
            return 0;
        case WM_YOMI_THEME:
            RefreshExtAddCard(hwnd, cs);
            LayoutExtAddCard(hwnd, cs);
            return 0;
        case WM_MOUSEWHEEL:
            return SendMessageW(GetParent(hwnd), msg, wParam, lParam);
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC dc = BeginPaint(hwnd, &ps);
            RECT rc{}; GetClientRect(hwnd, &rc);
            int w = rc.right - rc.left, h = rc.bottom - rc.top;
            HDC mem = CreateCompatibleDC(dc);
            HBITMAP bmp = CreateCompatibleBitmap(dc, (std::max)(1, w), (std::max)(1, h));
            HGDIOBJ ob = SelectObject(mem, bmp);
            FillRect(mem, &rc, Th().bgBrush);

            HPEN pen = CreatePen(PS_SOLID, 1, Th().border);
            HGDIOBJ op = SelectObject(mem, pen);
            HGDIOBJ obr = SelectObject(mem, Th().panelBrush);
            RoundRect(mem, 0, 0, w, h, S(14), S(14));
            SelectObject(mem, op);
            SelectObject(mem, obr);
            DeleteObject(pen);

            SetBkMode(mem, TRANSPARENT);
            int left = S(16), right = w - S(16);
            if (right > left + S(20)) {
                SelectObject(mem, Th().font);
                SetTextColor(mem, Th().text);
                RECT tr = { left, S(9), right, S(28) };
                DrawTextW(mem, T("ext.add_repo"), -1, &tr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

                SelectObject(mem, Th().fontSmall);
                SetTextColor(mem, Th().subtext);
                RECT sr = { left, S(28), right, S(45) };
                DrawTextW(mem, T("ext.add_repo_sub"), -1, &sr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            }
            BitBlt(dc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
            SelectObject(mem, ob);
            DeleteObject(bmp);
            DeleteDC(mem);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DRAWITEM:
            if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lParam))) return TRUE;
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLORBTN:
            return HandleCtlColor(msg, wParam, lParam);
        case WM_COMMAND:
            if (LOWORD(wParam) == ID_EXT_ADD_BTN && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 0)) {
                return SendMessageW(GetParent(hwnd), WM_COMMAND, wParam, reinterpret_cast<LPARAM>(hwnd));
            }
            break;
        case WM_DESTROY:
            if (cs) {
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                delete cs;
            }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

struct ExtIndexCardState {
    int index = 0;
    std::wstring url;
    bool isDefault = false;
    HWND btnDel = nullptr;
};

static void LayoutExtIndexCard(HWND hwnd, ExtIndexCardState* cs) {
    if (!cs) return;
    RECT rc{}; GetClientRect(hwnd, &rc);
    int w = static_cast<int>(rc.right - rc.left);
    int h = static_cast<int>(rc.bottom - rc.top);
    int padR = S(16);
    int btnW = MeasureButtonWidth(hwnd, T("app.delete"), S(78));
    int btnH = S(30);
    int btnX = (std::max)(S(16), w - padR - btnW);
    if (cs->btnDel) MoveWindow(cs->btnDel, btnX, (h - btnH) / 2, btnW, btnH, TRUE);
}

static LRESULT CALLBACK ExtIndexCardWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* cs = reinterpret_cast<ExtIndexCardState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            cs = reinterpret_cast<ExtIndexCardState*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs));
            cs->btnDel = CreateRow(hwnd, ID_EXT_INDEX_DEL_BASE + cs->index, RowKind::Button, T("app.delete"));
            SetRowEnabled(cs->btnDel, !cs->isDefault);
            LayoutExtIndexCard(hwnd, cs);
            return 0;
        }
        case WM_SIZE:
            LayoutExtIndexCard(hwnd, cs);
            return 0;
        case WM_YOMI_THEME:
            if (cs && cs->btnDel) SetRowTitle(cs->btnDel, T("app.delete"));
            LayoutExtIndexCard(hwnd, cs);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_MOUSEWHEEL:
            return SendMessageW(GetParent(hwnd), msg, wParam, lParam);
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC dc = BeginPaint(hwnd, &ps);
            RECT rc{}; GetClientRect(hwnd, &rc);
            int w = rc.right - rc.left, h = rc.bottom - rc.top;
            HDC mem = CreateCompatibleDC(dc);
            HBITMAP bmp = CreateCompatibleBitmap(dc, (std::max)(1, w), (std::max)(1, h));
            HGDIOBJ ob = SelectObject(mem, bmp);
            FillRect(mem, &rc, Th().bgBrush);

            HPEN pen = CreatePen(PS_SOLID, 1, Th().border);
            HGDIOBJ op = SelectObject(mem, pen);
            HGDIOBJ obr = SelectObject(mem, Th().panelBrush);
            RoundRect(mem, 0, 0, w, h, S(14), S(14));
            SelectObject(mem, op);
            SelectObject(mem, obr);
            DeleteObject(pen);

            if (cs) {
                int rightLim = w - S(110);
                if (cs->btnDel) {
                    RECT br{}; GetWindowRect(cs->btnDel, &br);
                    POINT tl{ br.left, br.top };
                    ScreenToClient(hwnd, &tl);
                    rightLim = tl.x - S(12);
                }
                SetBkMode(mem, TRANSPARENT);
                int left = S(16);
                if (rightLim > left + S(20)) {
                    SelectObject(mem, Th().font);
                    SetTextColor(mem, Th().text);
                    RECT tr = { left, S(9), rightLim, h / 2 + S(2) };
                    DrawTextW(mem, cs->url.c_str(), -1, &tr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

                    SelectObject(mem, Th().fontSmall);
                    SetTextColor(mem, Th().subtext);
                    RECT sr = { left, h / 2 + S(2), rightLim, h - S(4) };
                    DrawTextW(mem, cs->isDefault ? T("ext.index_default_sub") : T("ext.index_custom"), -1, &sr,
                              DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                }
            }
            BitBlt(dc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
            SelectObject(mem, ob);
            DeleteObject(bmp);
            DeleteDC(mem);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DRAWITEM:
            if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lParam))) return TRUE;
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
            return HandleCtlColor(msg, wParam, lParam);
        case WM_COMMAND:
            if (cs && !cs->isDefault && (HIWORD(wParam) == BN_CLICKED || HIWORD(wParam) == 0)) {
                return SendMessageW(GetParent(hwnd), WM_COMMAND, wParam, reinterpret_cast<LPARAM>(hwnd));
            }
            break;
        case WM_DESTROY:
            if (cs) {
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                delete cs;
            }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

struct SrcCardState {
    int srcIndex = 0;
    HWND rToggle = nullptr;
    HWND btnHome = nullptr;
};

static void RefreshSrcCard(SrcCardState* cs) {
    if (!cs) return;
    int i = cs->srcIndex;
    bool isAyaka = (i == static_cast<int>(ModSource::AyakaMods));
    bool nsfwOn = Cfg().showNsfw;
    if (cs->rToggle) {
        SetRowTitle(cs->rToggle, ModSourceName(i));
        std::wstring sub = ModSourceHome(i);
        if (isAyaka) sub += std::wstring(L" — ") + T("settings.src_ayakamods_sub");
        SetRowSubtitle(cs->rToggle, sub);
        SetRowToggle(cs->rToggle, isAyaka ? (nsfwOn && IsSourceEnabled(i)) : IsSourceEnabled(i));
        SetRowEnabled(cs->rToggle, !isAyaka || nsfwOn);
    }
    if (cs->btnHome) {
        SetRowTitle(cs->btnHome, T("settings.src_home"));
    }
}

static void LayoutSrcCard(HWND hwnd, SrcCardState* cs) {
    if (!cs) return;
    RECT rc{}; GetClientRect(hwnd, &rc);
    int w = static_cast<int>(rc.right - rc.left);
    int h = static_cast<int>(rc.bottom - rc.top);
    int gap = S(6);
    int btnW = MeasureButtonWidth(hwnd, T("settings.src_home"), S(86));
    int btnH = S(32);
    int toggleW = (std::max)(S(120), w - btnW - gap);
    if (cs->rToggle) MoveWindow(cs->rToggle, 0, 0, toggleW, h, TRUE);
    if (cs->btnHome) MoveWindow(cs->btnHome, toggleW + gap, (h - btnH) / 2, btnW, btnH, TRUE);
}

static LRESULT CALLBACK SrcCardWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* cs = reinterpret_cast<SrcCardState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            cs = reinterpret_cast<SrcCardState*>(reinterpret_cast<CREATESTRUCTW*>(lParam)->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs));
            cs->rToggle = CreateRow(hwnd, ID_SRC_TOGGLE_BASE + cs->srcIndex, RowKind::Toggle, L"");
            cs->btnHome = CreateRow(hwnd, ID_SRC_HOME_BASE + cs->srcIndex, RowKind::Button, L"");
            RefreshSrcCard(cs);
            LayoutSrcCard(hwnd, cs);
            return 0;
        }
        case WM_SIZE:
            LayoutSrcCard(hwnd, cs);
            return 0;
        case WM_YOMI_THEME:
            RefreshSrcCard(cs);
            LayoutSrcCard(hwnd, cs);
            return 0;
        case WM_MOUSEWHEEL:
            return SendMessageW(GetParent(hwnd), msg, wParam, lParam);
        case WM_ERASEBKGND: {
            RECT rc{}; GetClientRect(hwnd, &rc);
            FillRect(reinterpret_cast<HDC>(wParam), &rc, Th().bgBrush);
            return 1;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            FillRect(hdc, &ps.rcPaint, Th().bgBrush);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DRAWITEM:
            if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lParam))) return TRUE;
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
            return HandleCtlColor(msg, wParam, lParam);
        case WM_COMMAND: {
            if (!cs) break;
            int id = LOWORD(wParam);
            if (HIWORD(wParam) != BN_CLICKED && HIWORD(wParam) != 0) break;
            if (id == ID_SRC_HOME_BASE + cs->srcIndex) {
                const wchar_t* home = ModSourceHome(cs->srcIndex);
                if (home && *home) OpenUrl(home);
                return 0;
            }
            if (id == ID_SRC_TOGGLE_BASE + cs->srcIndex) {
                return SendMessageW(GetParent(hwnd), WM_COMMAND, wParam, reinterpret_cast<LPARAM>(hwnd));
            }
            break;
        }
        case WM_DESTROY:
            if (cs) {
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                delete cs;
            }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void RebuildExtIndexSection(HWND hwnd, SettingsState* st) {
    if (!st) return;
    for (HWND h : st->extIndexCards) {
        if (h) DestroyWindow(h);
    }
    st->extIndexCards.clear();

    const auto& indexes = Cfg().extIndexes;
    for (int i = 0; i < static_cast<int>(indexes.size()); ++i) {
        auto* cs = new ExtIndexCardState();
        cs->index = i;
        cs->url = indexes[i];
        cs->isDefault = IEquals(indexes[i], YOMI_EXT_INDEX_URL);
        HWND card = CreateWindowExW(
            0, kExtIndexCardClass, L"",
            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
            0, 0, 100, RowPreferredHeight(RowKind::Value),
            hwnd, nullptr, AppInstance(), cs);
        st->extIndexCards.push_back(card);
    }
}

static void RebuildSrcSection(HWND hwnd, SettingsState* st) {
    if (!st) return;
    for (HWND h : st->srcCards) {
        if (h) DestroyWindow(h);
    }
    st->srcCards.clear();

    int n = ModSourceCount();
    for (int i = 0; i < n; ++i) {
        auto* cs = new SrcCardState();
        cs->srcIndex = i;
        HWND card = CreateWindowExW(
            0, kSrcCardClass, L"",
            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
            0, 0, 100, RowPreferredHeight(RowKind::Toggle),
            hwnd, nullptr, AppInstance(), cs);
        st->srcCards.push_back(card);
    }
}

static void RebuildFpsSection(HWND hwnd, SettingsState* st) {
    if (!st) return;
    for (auto& r : st->fpsRows) {
        if (r.card) DestroyWindow(r.card);
        if (r.rToggle) DestroyWindow(r.rToggle);
    }
    st->fpsRows.clear();

    int idx = 0;
    for (const auto& g : Games()) {
        if (!g.fpsUnlock && !SupportsGameFpsSetting(g)) continue;
        SettingsState::FpsGameRow row;
        row.gameId = g.id;
        auto* cs = new FpsCardState();
        cs->gameId = g.id;
        cs->isGiPackage = g.fpsUnlock;
        row.card = CreateWindowExW(
            0, kFpsCardClass, L"",
            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
            0, 0, 100, RowPreferredHeight(RowKind::Value),
            hwnd, nullptr, AppInstance(), cs);
        row.rToggle = CreateRow(hwnd, ID_FPS_TOGGLE_BASE + idx, RowKind::Toggle, L"");
        SetRowAccent(row.rToggle, g.accent);
        st->fpsRows.push_back(std::move(row));
        ++idx;
    }

    bool hasAny = !st->fpsRows.empty();
    ShowWindow(st->hdrFps, hasAny ? SW_SHOW : SW_HIDE);
    ShowWindow(st->lblFpsSource, hasAny ? SW_SHOW : SW_HIDE);
}

static const wchar_t* ThemeValueText() {
    switch (Cfg().theme) {
        case 1:  return T("settings.theme_light");
        case 2:  return T("settings.theme_dark");
        default: return T("settings.theme_system");
    }
}

static void SetSettingsBusy(SettingsState* st, bool busy) {
    if (!st) return;
    st->busy = busy;
    bool en = !busy;
    if (st->cExtAdd) {
        auto* cs = reinterpret_cast<ExtAddCardState*>(GetWindowLongPtrW(st->cExtAdd, GWLP_USERDATA));
        if (cs) {
            if (cs->edit) EnableWindow(cs->edit, en);
            if (cs->btnAdd) SetRowEnabled(cs->btnAdd, en);
        }
    }
    for (HWND card : st->extIndexCards) {
        auto* cs = reinterpret_cast<ExtIndexCardState*>(GetWindowLongPtrW(card, GWLP_USERDATA));
        if (cs && cs->btnDel) SetRowEnabled(cs->btnDel, en && !cs->isDefault);
    }
    SetRowEnabled(st->rExtInstallAll, en);
    SetRowEnabled(st->rExtCheck, en);
    SetRowEnabled(st->rStorageChange, en);
    SetRowEnabled(st->rStorageReset, en);
}

static void RefreshSettingsRows(SettingsState* st) {
    if (!st) return;

    SetRowTitle(st->hdrGeneral, T("settings.general"));

    SetRowTitle(st->rLang, T("settings.language"));
    SetRowSubtitle(st->rLang, T("settings.language_sub"));
    SetRowValue(st->rLang, Cfg().lang == 0 ? T("settings.lang_vi") : T("settings.lang_en"));

    SetRowTitle(st->rTheme, T("settings.theme"));
    SetRowSubtitle(st->rTheme, T("settings.theme_sub"));
    SetRowValue(st->rTheme, ThemeValueText());

    SetRowTitle(st->rConfirmDelete, T("settings.confirm_delete"));
    SetRowSubtitle(st->rConfirmDelete, T("settings.confirm_delete_sub"));
    SetRowToggle(st->rConfirmDelete, Cfg().confirmDelete);

    SetRowTitle(st->rDataDir, T("settings.data_dir"));
    SetRowSubtitle(st->rDataDir, DataDir());

    SetRowTitle(st->rMode, T("settings.mode"));
    SetRowSubtitle(st->rMode, T("settings.mode_sub"));
    SetRowValue(st->rMode, IsPortable() ? T("app.portable") : T("app.installed"));

    SetRowTitle(st->hdrExt, T("ext.header"));

    SetRowTitle(st->rExtManage, T("ext.manage"));
    SetRowSubtitle(st->rExtManage, T("ext.manage_sub"));

    if (st->cExtAdd) SendMessageW(st->cExtAdd, WM_YOMI_THEME, 0, 0);
    for (HWND card : st->extIndexCards) {
        if (card) SendMessageW(card, WM_YOMI_THEME, 0, 0);
    }

    SetRowTitle(st->rExtAutoUpdate, T("ext.auto_update"));
    SetRowSubtitle(st->rExtAutoUpdate, T("ext.auto_update_sub"));
    SetRowToggle(st->rExtAutoUpdate, Cfg().extAutoUpdate);

    SetRowTitle(st->rExtInstallAll, T("ext.install_all"));
    SetRowSubtitle(st->rExtInstallAll, T("ext.install_all_sub"));

    SetRowTitle(st->rExtCheck, T("ext.check_updates"));
    SetRowSubtitle(st->rExtCheck, T("ext.check_updates_sub"));

    SetRowTitle(st->rExtGuide, T("ext.guide"));
    SetRowSubtitle(st->rExtGuide, T("ext.guide_sub"));

    SetRowTitle(st->hdrSources, T("settings.sources"));
    for (HWND card : st->srcCards) {
        if (card) SendMessageW(card, WM_YOMI_THEME, 0, 0);
    }

    SetRowTitle(st->rShowNsfw, T("settings.show_nsfw"));
    SetRowSubtitle(st->rShowNsfw, T("settings.show_nsfw_sub"));
    SetRowToggle(st->rShowNsfw, Cfg().showNsfw);

    SetRowTitle(st->hdrStorage, T("storage.header"));

    SetRowTitle(st->rStorageDir, T("storage.dir"));
    SetRowSubtitle(st->rStorageDir, StorageDir());

    SetRowTitle(st->rStorageChange, T("storage.change"));
    SetRowSubtitle(st->rStorageChange, T("storage.change_sub"));

    SetRowTitle(st->rStorageReset, T("storage.reset"));
    SetRowSubtitle(st->rStorageReset, T("storage.reset_sub"));

    SetRowTitle(st->hdrSearch, T("search.settings_header"));

    SetRowTitle(st->rNexusKey, T("search.nexus_key"));
    SetRowSubtitle(st->rNexusKey, T("search.nexus_key_sub"));
    SetRowValue(st->rNexusKey, MaskApiKey(Cfg().nexusApiKey));

    SetRowTitle(st->rCfKey, T("search.cf_key"));
    SetRowSubtitle(st->rCfKey, T("search.cf_key_sub"));
    SetRowValue(st->rCfKey, MaskApiKey(Cfg().curseforgeApiKey));

    SetRowTitle(st->rKeyGuide, T("search.key_guide"));
    SetRowSubtitle(st->rKeyGuide, T("search.key_guide_sub"));

    SetRowTitle(st->hdrModMenu, T("settings.modmenu"));

    SetRowTitle(st->rModAutoReload, T("settings.mod_autoreload"));
    SetRowToggle(st->rModAutoReload, Cfg().modAutoReload);

    SetRowTitle(st->rPresetHotkeys, T("settings.preset_hotkeys"));
    SetRowToggle(st->rPresetHotkeys, Cfg().presetHotkeys);

    SetRowTitle(st->hdrFps, T("fps.section_header"));
    if (st->lblFpsSource) {
        SetFont(st->lblFpsSource, Th().fontSmall);
        SetWindowTextW(st->lblFpsSource, T("fps.section_source"));
    }
    for (auto& r : st->fpsRows) {
        if (r.card) SendMessageW(r.card, WM_YOMI_THEME, 0, 0);
        if (r.rToggle) {
            const GameDef* g = FindGame(r.gameId);
            std::wstring gName = g ? ((Cfg().lang == 0 && g->nameVi && *g->nameVi) ? g->nameVi : g->nameEn) : r.gameId;
            if (g && g->fpsUnlock) {
                SetRowTitle(r.rToggle, std::wstring(T("fps.toggle_launch")) + L" (" + gName + L")");
                SetRowSubtitle(r.rToggle, T("fps.note"));
            } else {
                SetRowTitle(r.rToggle, std::wstring(T("fpsreg.auto_apply")) + L" (" + gName + L")");
                SetRowSubtitle(r.rToggle, T("fpsreg.auto_apply_sub"));
            }
            if (g) {
                SetRowAccent(r.rToggle, g->accent);
                SetRowToggle(r.rToggle, StateOf(*g).fpsUnlock);
            }
        }
    }

    SetRowTitle(st->hdrAbout, T("about.header"));

    SetRowTitle(st->rVersion, T("about.version"));
    SetRowSubtitle(st->rVersion, OsDescription());
    SetRowValue(st->rVersion, YOMI_VERSION);

    SetRowTitle(st->rArchiveTools, T("about.archive_tools"));
    SetRowSubtitle(st->rArchiveTools, ArchiveToolsStatus());

    SetRowTitle(st->rCheckStart, T("about.check_start"));
    SetRowSubtitle(st->rCheckStart, T("about.check_start_sub"));
    SetRowToggle(st->rCheckStart, Cfg().checkUpdateOnStart);

    SetRowTitle(st->rAutoUpdate, T("settings.auto_update"));
    SetRowSubtitle(st->rAutoUpdate, IsWine() ? T("about.os_wine") : T("settings.auto_update_sub"));
    SetRowToggle(st->rAutoUpdate, Cfg().autoUpdate);

    SetRowTitle(st->rCheckNow, T("about.check_now"));
    SetRowSubtitle(st->rCheckNow, std::wstring(T("about.check_now_sub")) + L" — " + YOMI_RELEASES_URL);

    SetRowTitle(st->rProjects, T("about.projects"));
    SetRowSubtitle(st->rProjects, T("about.projects_sub"));

    SetRowTitle(st->rReportBug, T("about.report_bug"));
    SetRowSubtitle(st->rReportBug, T("about.report_bug_sub"));

    SetRowTitle(st->rEnableLog, T("about.enable_log"));
    SetRowSubtitle(st->rEnableLog, T("about.enable_log_sub"));
    SetRowToggle(st->rEnableLog, Cfg().loggingEnabled);

    SetRowTitle(st->rViewLog, T("about.view_log"));
    SetRowSubtitle(st->rViewLog, T("about.view_log_sub"));

    SetRowTitle(st->rShareLog, T("about.share_log"));
    SetRowSubtitle(st->rShareLog, T("about.share_log_sub"));

    SetRowTitle(st->rWebsite, T("about.website"));
    SetRowSubtitle(st->rWebsite, YOMI_WEBSITE_URL);

    SetRowTitle(st->rRepo, T("about.repo"));
    SetRowSubtitle(st->rRepo, YOMI_REPO_URL);

    SetRowTitle(st->rLicense, T("about.license"));
    SetRowSubtitle(st->rLicense, L"GNU General Public License v3.0");
    SetRowValue(st->rLicense, L"GPL-3.0");
}

static void LayoutSettingsPage(HWND hwnd, SettingsState* st) {
    if (!st) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);

    int savedScroll = st->stack.scroll;
    st->stack.Clear();

    int hHeader = RowPreferredHeight(RowKind::Header);
    int hAction = RowPreferredHeight(RowKind::Action);
    int hToggle = RowPreferredHeight(RowKind::Toggle);
    int hValue  = RowPreferredHeight(RowKind::Value);
    int gap     = S(4);

    st->stack.Add(st->hdrGeneral,     hHeader, gap);
    st->stack.Add(st->rLang,          hValue,  gap);
    st->stack.Add(st->rTheme,         hValue,  gap);
    st->stack.Add(st->rConfirmDelete, hToggle, gap);
    st->stack.Add(st->rDataDir,       hAction, gap);
    st->stack.Add(st->rMode,          hValue,  S(16));

    st->stack.Add(st->hdrExt,         hHeader, gap);
    st->stack.Add(st->rExtManage,     hAction, gap);
    st->stack.Add(st->cExtAdd,        S(86),   gap);
    for (HWND card : st->extIndexCards) {
        st->stack.Add(card,           hValue,  gap);
    }
    st->stack.Add(st->rExtAutoUpdate, hToggle, gap);
    st->stack.Add(st->rExtInstallAll, hAction, gap);
    st->stack.Add(st->rExtCheck,      hAction, gap);
    st->stack.Add(st->rExtGuide,      hAction, S(12));

    st->stack.Add(st->hdrSources,     hHeader, gap);
    for (HWND card : st->srcCards) {
        st->stack.Add(card,           hToggle, gap);
    }
    st->stack.Add(st->rShowNsfw,      hToggle, S(16));

    st->stack.Add(st->hdrStorage,     hHeader, gap);
    st->stack.Add(st->rStorageDir,    hAction, gap);
    st->stack.Add(st->rStorageChange, hAction, gap);
    st->stack.Add(st->rStorageReset,  hAction, S(16));

    st->stack.Add(st->hdrSearch,      hHeader, gap);
    st->stack.Add(st->rNexusKey,      hValue,  gap);
    st->stack.Add(st->rCfKey,         hValue,  gap);
    st->stack.Add(st->rKeyGuide,      hAction, S(16));

    st->stack.Add(st->hdrModMenu,     hHeader, gap);
    st->stack.Add(st->rModAutoReload, hToggle, gap);
    st->stack.Add(st->rPresetHotkeys, hToggle, S(16));

    if (!st->fpsRows.empty()) {
        st->stack.Add(st->hdrFps,       hHeader, S(2));
        st->stack.Add(st->lblFpsSource, S(20),   S(6));
        for (size_t i = 0; i < st->fpsRows.size(); ++i) {
            bool last = (i + 1 == st->fpsRows.size());
            st->stack.Add(st->fpsRows[i].card,    hValue,  gap);
            st->stack.Add(st->fpsRows[i].rToggle, hToggle, last ? S(16) : S(8));
        }
    }

    st->stack.Add(st->hdrAbout,       hHeader, gap);
    st->stack.Add(st->rVersion,       hValue,  gap);
    st->stack.Add(st->rArchiveTools,  hAction, gap);
    st->stack.Add(st->rCheckStart,    hToggle, gap);
    st->stack.Add(st->rAutoUpdate,    hToggle, gap);
    st->stack.Add(st->rCheckNow,      hAction, gap);
    st->stack.Add(st->rProjects,      hAction, gap);
    st->stack.Add(st->rReportBug,     hAction, gap);
    st->stack.Add(st->rEnableLog,     hToggle, gap);
    st->stack.Add(st->rViewLog,       hAction, gap);
    st->stack.Add(st->rShareLog,      hAction, gap);
    st->stack.Add(st->rWebsite,       hAction, gap);
    st->stack.Add(st->rRepo,          hAction, gap);
    st->stack.Add(st->rLicense,       hValue,  S(16));

    st->stack.scroll = savedScroll;

    int clientW = static_cast<int>(rc.right - rc.left);
    int clientH = static_cast<int>(rc.bottom - rc.top);
    int padX = S(20);
    int padY = S(12);
    int availW = (std::max)(S(200), clientW - padX * 2);
    int contentW = (std::min)(availW, S(860));
    int x = (clientW - contentW) / 2;
    if (x < padX) x = padX;

    st->stack.Layout(hwnd, x, padY, contentW, clientH);
}

static void HandleKeyGuideMenu(HWND hwnd, SettingsState* st) {
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    AppendMenuW(hMenu, MF_STRING, ID_KEYGUIDE_NEXUS, L"Nexus Mods API (nexusmods.com/users/myaccount?tab=api)");
    AppendMenuW(hMenu, MF_STRING, ID_KEYGUIDE_CF,    L"CurseForge API (console.curseforge.com)");

    POINT pt{};
    GetCursorPos(&pt);
    RECT rcRow{};
    if (st->rKeyGuide && GetWindowRect(st->rKeyGuide, &rcRow)) {
        if (!PtInRect(&rcRow, pt)) {
            pt.x = rcRow.left + S(16);
            pt.y = rcRow.bottom;
        }
    }

    SetForegroundWindow(hwnd);
    UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(hMenu);

    if (cmd == ID_KEYGUIDE_NEXUS) {
        OpenUrl(L"https://www.nexusmods.com/users/myaccount?tab=api");
    } else if (cmd == ID_KEYGUIDE_CF) {
        OpenUrl(L"https://console.curseforge.com/");
    }
}

static void StartStorageMoveWorker(HWND hwnd, SettingsState* st, const std::wstring& targetDir, bool isReset) {
    SetSettingsBusy(st, true);
    st->isResettingStorage = isReset;
    SetRowSubtitle(isReset ? st->rStorageReset : st->rStorageChange, T("storage.moving"));

    auto alive = st->alive;
    std::thread([hwnd, alive, targetDir]() {
        std::wstring err;
        bool ok = MoveStorage(targetDir, [hwnd, alive](int pct, const std::wstring& msg) {
            if (*alive) {
                auto* txt = new std::wstring(msg);
                PostMessageW(hwnd, WM_SETTINGS_STORAGE_PROGRESS, static_cast<WPARAM>(pct), reinterpret_cast<LPARAM>(txt));
            }
        }, err);
        if (*alive) {
            auto* res = new std::wstring(err);
            PostMessageW(hwnd, WM_SETTINGS_STORAGE_DONE, ok ? 1 : 0, reinterpret_cast<LPARAM>(res));
        }
    }).detach();
}

static void HandleShareLogsMenu(HWND hwnd, SettingsState* st) {
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    AppendMenuW(hMenu, MF_STRING, ID_SHARE_COPY,   T("log.share_copy"));
    AppendMenuW(hMenu, MF_STRING, ID_SHARE_EXPORT, T("log.share_export"));
    AppendMenuW(hMenu, MF_STRING, ID_SHARE_FOLDER, T("log.share_folder"));

    POINT pt{};
    GetCursorPos(&pt);
    RECT rcRow{};
    if (st->rShareLog && GetWindowRect(st->rShareLog, &rcRow)) {
        if (!PtInRect(&rcRow, pt)) {
            pt.x = rcRow.left + S(16);
            pt.y = rcRow.bottom;
        }
    }

    SetForegroundWindow(hwnd);
    UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(hMenu);

    HWND owner = MainWindow() ? MainWindow() : hwnd;
    switch (cmd) {
        case ID_SHARE_COPY: {
            std::wstring logs = ReadRecentLogs();
            if (logs.empty()) {
                Msg(owner, T("log.empty"));
            } else if (CopyTextToClipboard(owner, logs)) {
                Msg(owner, T("app.copied"));
            }
            break;
        }
        case ID_SHARE_EXPORT:
            if (ExportLogs(owner)) {
                Msg(owner, T("log.exported"));
            }
            break;
        case ID_SHARE_FOLDER:
            EnsureDir(LogsDir());
            OpenInExplorer(LogsDir());
            break;
        default:
            break;
    }
}

static LRESULT CALLBACK SettingsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<SettingsState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
        case WM_CREATE: {
            st = new SettingsState();
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));

            st->hdrGeneral     = CreateRow(hwnd, ID_HDR_GENERAL,        RowKind::Header, L"");
            st->rLang          = CreateRow(hwnd, ID_SET_LANG,           RowKind::Value,  L"");
            st->rTheme         = CreateRow(hwnd, ID_SET_THEME,          RowKind::Value,  L"");
            st->rConfirmDelete = CreateRow(hwnd, ID_SET_CONFIRM_DELETE, RowKind::Toggle, L"");
            st->rDataDir       = CreateRow(hwnd, ID_SET_DATA_DIR,       RowKind::Action, L"");
            st->rMode          = CreateRow(hwnd, ID_SET_MODE,           RowKind::Value,  L"");

            st->hdrExt         = CreateRow(hwnd, ID_HDR_EXT,            RowKind::Header, L"");
            st->rExtManage     = CreateRow(hwnd, ID_EXT_MANAGE,         RowKind::Action, L"");
            st->cExtAdd        = CreateWindowExW(
                0, kExtAddCardClass, L"",
                WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
                0, 0, 100, S(86), hwnd, nullptr, AppInstance(), nullptr);
            RebuildExtIndexSection(hwnd, st);
            st->rExtAutoUpdate = CreateRow(hwnd, ID_EXT_AUTO_UPDATE,    RowKind::Toggle, L"");
            st->rExtInstallAll = CreateRow(hwnd, ID_EXT_INSTALL_ALL,    RowKind::Action, L"");
            st->rExtCheck      = CreateRow(hwnd, ID_EXT_CHECK,          RowKind::Action, L"");
            st->rExtGuide      = CreateRow(hwnd, ID_EXT_GUIDE,          RowKind::Action, L"");
            st->hdrSources     = CreateRow(hwnd, ID_HDR_SOURCES,        RowKind::Header, L"");
            RebuildSrcSection(hwnd, st);
            st->rShowNsfw      = CreateRow(hwnd, ID_SET_SHOW_NSFW,      RowKind::Toggle, L"");

            st->hdrStorage     = CreateRow(hwnd, ID_HDR_STORAGE,        RowKind::Header, L"");
            st->rStorageDir    = CreateRow(hwnd, ID_STORAGE_DIR,        RowKind::Action, L"");
            st->rStorageChange = CreateRow(hwnd, ID_STORAGE_CHANGE,     RowKind::Action, L"");
            st->rStorageReset  = CreateRow(hwnd, ID_STORAGE_RESET,      RowKind::Action, L"");

            st->hdrSearch      = CreateRow(hwnd, ID_HDR_SEARCH,         RowKind::Header, L"");
            st->rNexusKey      = CreateRow(hwnd, ID_SEARCH_NEXUS_KEY,   RowKind::Value,  L"");
            st->rCfKey         = CreateRow(hwnd, ID_SEARCH_CF_KEY,      RowKind::Value,  L"");
            st->rKeyGuide      = CreateRow(hwnd, ID_SEARCH_KEY_GUIDE,   RowKind::Action, L"");

            st->hdrModMenu     = CreateRow(hwnd, ID_HDR_MODMENU,        RowKind::Header, L"");
            st->rModAutoReload = CreateRow(hwnd, ID_MOD_AUTORELOAD,     RowKind::Toggle, L"");
            st->rPresetHotkeys = CreateRow(hwnd, ID_MOD_PRESET_HOTKEYS, RowKind::Toggle, L"");

            st->hdrFps         = CreateRow(hwnd, ID_HDR_FPS,            RowKind::Header, L"");
            st->lblFpsSource   = CreateLabel(hwnd, ID_FPS_SOURCE, L"", Th().fontSmall);
            RebuildFpsSection(hwnd, st);

            st->hdrAbout       = CreateRow(hwnd, ID_HDR_ABOUT,          RowKind::Header, L"");
            st->rVersion       = CreateRow(hwnd, ID_ABOUT_VERSION,      RowKind::Value,  L"");
            st->rArchiveTools  = CreateRow(hwnd, ID_ABOUT_ARCHIVE_TOOLS,RowKind::Action, L"");
            st->rCheckStart    = CreateRow(hwnd, ID_ABOUT_CHECK_START,  RowKind::Toggle, L"");
            st->rAutoUpdate    = CreateRow(hwnd, ID_ABOUT_AUTO_UPDATE,  RowKind::Toggle, L"");
            st->rCheckNow      = CreateRow(hwnd, ID_ABOUT_CHECK_NOW,    RowKind::Action, L"");
            st->rProjects      = CreateRow(hwnd, ID_ABOUT_PROJECTS,     RowKind::Action, L"");
            st->rReportBug     = CreateRow(hwnd, ID_ABOUT_REPORT_BUG,   RowKind::Action, L"");
            st->rEnableLog     = CreateRow(hwnd, ID_ABOUT_ENABLE_LOG,   RowKind::Toggle, L"");
            st->rViewLog       = CreateRow(hwnd, ID_ABOUT_VIEW_LOG,     RowKind::Action, L"");
            st->rShareLog      = CreateRow(hwnd, ID_ABOUT_SHARE_LOG,    RowKind::Action, L"");
            st->rWebsite       = CreateRow(hwnd, ID_ABOUT_WEBSITE,      RowKind::Action, L"");
            st->rRepo          = CreateRow(hwnd, ID_ABOUT_REPO,         RowKind::Action, L"");
            st->rLicense       = CreateRow(hwnd, ID_ABOUT_LICENSE,      RowKind::Value,  L"");

            RefreshSettingsRows(st);
            LayoutSettingsPage(hwnd, st);
            return 0;
        }
        case WM_SIZE:
            LayoutSettingsPage(hwnd, st);
            return 0;
        case WM_YOMI_THEME:
            RefreshSettingsRows(st);
            LayoutSettingsPage(hwnd, st);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        case WM_YOMI_GAMES:
            RebuildExtIndexSection(hwnd, st);
            RebuildFpsSection(hwnd, st);
            RefreshSettingsRows(st);
            LayoutSettingsPage(hwnd, st);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        case WM_SETTINGS_EXT_ADD_DONE: {
            auto* errPtr = reinterpret_cast<std::wstring*>(lParam);
            std::wstring err = errPtr ? *errPtr : L"";
            delete errPtr;
            if (!st) return 0;
            SetSettingsBusy(st, false);
            HWND mainWnd = MainWindow() ? MainWindow() : hwnd;
            bool ok = (wParam != 0);
            bool addedIndex = (wParam == 2);
            if (ok) {
                if (st->cExtAdd) {
                    auto* cs = reinterpret_cast<ExtAddCardState*>(GetWindowLongPtrW(st->cExtAdd, GWLP_USERDATA));
                    if (cs && cs->edit) SetWindowTextW(cs->edit, L"");
                }
                SaveConfig();
                ReloadGames();
                RebuildExtIndexSection(hwnd, st);
                RefreshSettingsRows(st);
                LayoutSettingsPage(hwnd, st);
                if (g_extWnd && IsWindow(g_extWnd)) {
                    PostMessageW(g_extWnd, WM_YOMI_GAMES, 0, 0);
                }
                Msg(mainWnd, T(addedIndex ? "ext.index_added" : "ext.added"));
            } else {
                LOGE(L"AddRepoOrIndex failed: %ls", err.c_str());
                Msg(mainWnd, err.empty() ? T("err.invalid_name") : err, MB_OK | MB_ICONERROR);
            }
            return 0;
        }
        case WM_SETTINGS_EXT_INSTALL_ALL_PROGRESS: {
            auto* msgPtr = reinterpret_cast<std::wstring*>(lParam);
            std::wstring status = msgPtr ? *msgPtr : L"";
            delete msgPtr;
            if (!st) return 0;
            int pct = static_cast<int>(wParam);
            std::wstring sub = status.empty()
                ? (std::wstring(T("ext.installing")) + L" (" + std::to_wstring(pct) + L"%)")
                : (status + L" (" + std::to_wstring(pct) + L"%)");
            SetRowSubtitle(st->rExtInstallAll, sub);
            return 0;
        }
        case WM_SETTINGS_EXT_INSTALL_ALL_DONE: {
            auto* errPtr = reinterpret_cast<std::wstring*>(lParam);
            std::wstring err = errPtr ? *errPtr : L"";
            delete errPtr;
            if (!st) return 0;
            SetSettingsBusy(st, false);
            HWND mainWnd = MainWindow() ? MainWindow() : hwnd;
            if (wParam) {
                ReloadGames();
                RefreshSettingsRows(st);
                if (g_extWnd && IsWindow(g_extWnd)) {
                    PostMessageW(g_extWnd, WM_YOMI_GAMES, 0, 0);
                }
                Msg(mainWnd, T("ext.install_all_ok"));
            } else {
                LOGE(L"InstallAllFromCatalog failed: %ls", err.c_str());
                RefreshSettingsRows(st);
                Msg(mainWnd, err.empty() ? T("err.network") : err, MB_OK | MB_ICONERROR);
            }
            return 0;
        }
        case WM_SETTINGS_EXT_CHECK_DONE: {
            auto* errPtr = reinterpret_cast<std::wstring*>(lParam);
            std::wstring err = errPtr ? *errPtr : L"";
            delete errPtr;
            if (!st) return 0;
            SetSettingsBusy(st, false);
            RefreshSettingsRows(st);
            HWND mainWnd = MainWindow() ? MainWindow() : hwnd;
            if (wParam) {
                bool hasUpdate = false;
                for (const auto& ext : ListExtensions()) {
                    if (ext.updateAvailable) {
                        hasUpdate = true;
                        break;
                    }
                }
                if (g_extWnd && IsWindow(g_extWnd)) {
                    PostMessageW(g_extWnd, WM_YOMI_GAMES, 0, 0);
                }
                Msg(mainWnd, T("ext.check_done"));
                if (hasUpdate) {
                    ShowExtensionsDialog(mainWnd);
                }
            } else {
                LOGE(L"RefreshExtensionCatalog failed: %ls", err.c_str());
                Msg(mainWnd, err.empty() ? T("err.network") : err, MB_OK | MB_ICONERROR);
            }
            return 0;
        }
        case WM_SETTINGS_STORAGE_PROGRESS: {
            auto* msgPtr = reinterpret_cast<std::wstring*>(lParam);
            std::wstring status = msgPtr ? *msgPtr : L"";
            delete msgPtr;
            if (!st) return 0;
            int pct = static_cast<int>(wParam);
            std::wstring sub = status.empty()
                ? (std::wstring(T("storage.moving")) + L" (" + std::to_wstring(pct) + L"%)")
                : (status + L" (" + std::to_wstring(pct) + L"%)");
            SetRowSubtitle(st->isResettingStorage ? st->rStorageReset : st->rStorageChange, sub);
            return 0;
        }
        case WM_SETTINGS_STORAGE_DONE: {
            auto* errPtr = reinterpret_cast<std::wstring*>(lParam);
            std::wstring err = errPtr ? *errPtr : L"";
            delete errPtr;
            if (!st) return 0;
            bool wasReset = st->isResettingStorage;
            st->isResettingStorage = false;
            SetSettingsBusy(st, false);
            HWND mainWnd = MainWindow() ? MainWindow() : hwnd;
            if (wParam) {
                if (wasReset) {
                    Cfg().storageDir.clear();
                }
                SaveConfig();
                RefreshSettingsRows(st);
                Msg(mainWnd, T("storage.move_ok"));
            } else {
                LOGE(L"MoveStorage failed: %ls", err.c_str());
                RefreshSettingsRows(st);
                Msg(mainWnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
            }
            return 0;
        }
        case WM_VSCROLL:
        case WM_MOUSEWHEEL:
            if (st && st->stack.HandleScroll(hwnd, msg, wParam, lParam)) return 0;
            break;
        case WM_LBUTTONDOWN:
            SetFocus(hwnd);
            return 0;
        case WM_ERASEBKGND: {
            RECT rc{};
            GetClientRect(hwnd, &rc);
            FillRect(reinterpret_cast<HDC>(wParam), &rc, Th().bgBrush);
            return 1;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            FillRect(hdc, &ps.rcPaint, Th().bgBrush);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DRAWITEM:
            if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lParam))) return TRUE;
            break;
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLORBTN:
            return HandleCtlColor(msg, wParam, lParam);
        case WM_COMMAND: {
            if (!st) break;
            int id = LOWORD(wParam);
            if (HIWORD(wParam) != BN_CLICKED && HIWORD(wParam) != 0) break;
            HWND mainWnd = MainWindow() ? MainWindow() : hwnd;
            switch (id) {
                case ID_SET_LANG:
                    Cfg().lang = (Cfg().lang == 0) ? 1 : 0;
                    SaveConfig();
                    BroadcastTheme();
                    return 0;
                case ID_SET_THEME:
                    Cfg().theme = (Cfg().theme + 1) % 3;
                    SaveConfig();
                    BroadcastTheme();
                    return 0;
                case ID_SET_CONFIRM_DELETE:
                    Cfg().confirmDelete = GetRowToggle(st->rConfirmDelete);
                    SaveConfig();
                    return 0;
                case ID_SET_DATA_DIR:
                    EnsureDir(DataDir());
                    OpenInExplorer(DataDir());
                    return 0;
                case ID_EXT_MANAGE:
                    ShowExtensionsDialog(mainWnd);
                    return 0;
                case ID_EXT_ADD_BTN: {
                    if (st->busy) {
                        Msg(mainWnd, T("err.busy"), MB_OK | MB_ICONWARNING);
                        return 0;
                    }
                    std::wstring repo;
                    if (st->cExtAdd) {
                        auto* cs = reinterpret_cast<ExtAddCardState*>(GetWindowLongPtrW(st->cExtAdd, GWLP_USERDATA));
                        if (cs && cs->edit) {
                            int n = GetWindowTextLengthW(cs->edit);
                            repo.resize(n, L'\0');
                            if (n > 0) GetWindowTextW(cs->edit, &repo[0], n + 1);
                            repo = TrimWS(repo);
                            if (repo.empty()) {
                                SetFocus(cs->edit);
                                return 0;
                            }
                        }
                    }
                    if (!repo.empty()) {
                        SetSettingsBusy(st, true);
                        auto alive = st->alive;
                        std::thread([hwnd, alive, repo]() {
                            std::wstring err;
                            bool addedIndex = false;
                            bool ok = AddRepoOrIndex(repo, addedIndex, err);
                            if (*alive) {
                                auto* res = new std::wstring(err);
                                WPARAM wp = ok ? (addedIndex ? 2 : 1) : 0;
                                PostMessageW(hwnd, WM_SETTINGS_EXT_ADD_DONE, wp, reinterpret_cast<LPARAM>(res));
                            }
                        }).detach();
                    }
                    return 0;
                }
                case ID_EXT_AUTO_UPDATE:
                    Cfg().extAutoUpdate = GetRowToggle(st->rExtAutoUpdate);
                    SaveConfig();
                    return 0;
                case ID_EXT_INSTALL_ALL: {
                    if (st->busy) {
                        Msg(mainWnd, T("err.busy"), MB_OK | MB_ICONWARNING);
                        return 0;
                    }
                    SetSettingsBusy(st, true);
                    SetRowSubtitle(st->rExtInstallAll, T("ext.installing"));
                    auto alive = st->alive;
                    std::thread([hwnd, alive]() {
                        std::wstring err;
                        bool ok = InstallAllFromCatalog([hwnd, alive](int pct, const std::wstring& msg) {
                            if (*alive) {
                                auto* txt = new std::wstring(msg);
                                PostMessageW(hwnd, WM_SETTINGS_EXT_INSTALL_ALL_PROGRESS, static_cast<WPARAM>(pct), reinterpret_cast<LPARAM>(txt));
                            }
                        }, err);
                        if (*alive) {
                            auto* res = new std::wstring(err);
                            PostMessageW(hwnd, WM_SETTINGS_EXT_INSTALL_ALL_DONE, ok ? 1 : 0, reinterpret_cast<LPARAM>(res));
                        }
                    }).detach();
                    return 0;
                }
                case ID_EXT_CHECK: {
                    if (st->busy) {
                        Msg(mainWnd, T("err.busy"), MB_OK | MB_ICONWARNING);
                        return 0;
                    }
                    SetSettingsBusy(st, true);
                    SetRowSubtitle(st->rExtCheck, T("ext.checking"));
                    auto alive = st->alive;
                    std::thread([hwnd, alive]() {
                        std::wstring err;
                        bool ok = RefreshExtensionCatalog(err);
                        if (*alive) {
                            auto* res = new std::wstring(err);
                            PostMessageW(hwnd, WM_SETTINGS_EXT_CHECK_DONE, ok ? 1 : 0, reinterpret_cast<LPARAM>(res));
                        }
                    }).detach();
                    return 0;
                }
                case ID_EXT_GUIDE:
                    OpenUrl(ExtensionGuideUrl());
                    return 0;
                case ID_SET_SHOW_NSFW: {
                    bool want = GetRowToggle(st->rShowNsfw);
                    if (want && !Cfg().showNsfw) {
                        if (Msg(mainWnd, T("settings.nsfw_confirm"), MB_YESNO | MB_ICONWARNING) != IDYES) {
                            SetRowToggle(st->rShowNsfw, false);
                            Cfg().showNsfw = false;
                            return 0;
                        }
                    }
                    Cfg().showNsfw = want;
                    SaveConfig();
                    int ayIdx = static_cast<int>(ModSource::AyakaMods);
                    if (ayIdx >= 0 && ayIdx < static_cast<int>(st->srcCards.size()) && st->srcCards[ayIdx]) {
                        SendMessageW(st->srcCards[ayIdx], WM_YOMI_THEME, 0, 0);
                    }
                    NotifySearchPageRefresh();
                    return 0;
                }
                case ID_STORAGE_DIR:
                    EnsureDir(StorageDir());
                    OpenInExplorer(StorageDir());
                    return 0;
                case ID_STORAGE_CHANGE: {
                    if (st->busy) {
                        Msg(mainWnd, T("err.busy"), MB_OK | MB_ICONWARNING);
                        return 0;
                    }
                    std::wstring picked = StorageDir(); // 0.0.2 QA: open the picker at the current storage folder
                    if (!PickFolder(mainWnd, T("storage.pick_title"), picked)) {
                        return 0;
                    }
                    picked = NormalizePathNoSlash(picked);
                    if (picked.empty()) return 0;
                    if (IEquals(picked, NormalizePathNoSlash(StorageDir()))) {
                        Msg(mainWnd, T("storage.same_dir"));
                        return 0;
                    }
                    if (Msg(mainWnd, T("storage.move_confirm"), MB_YESNO | MB_ICONQUESTION) == IDYES) {
                        StartStorageMoveWorker(hwnd, st, picked, false);
                    }
                    return 0;
                }
                case ID_STORAGE_RESET: {
                    if (st->busy) {
                        Msg(mainWnd, T("err.busy"), MB_OK | MB_ICONWARNING);
                        return 0;
                    }
                    std::wstring defDir = NormalizePathNoSlash(DataDir());
                    if (Cfg().storageDir.empty() || IEquals(NormalizePathNoSlash(StorageDir()), defDir)) {
                        Msg(mainWnd, T("storage.same_dir"));
                        return 0;
                    }
                    if (Msg(mainWnd, T("storage.reset_confirm"), MB_YESNO | MB_ICONQUESTION) == IDYES) {
                        StartStorageMoveWorker(hwnd, st, defDir, true);
                    }
                    return 0;
                }
                case ID_SEARCH_NEXUS_KEY: {
                    std::wstring val = Cfg().nexusApiKey;
                    if (InputBox(mainWnd, T("search.nexus_key"), T("search.key_prompt"), val)) {
                        Cfg().nexusApiKey = TrimWS(val);
                        SaveConfig();
                        RefreshSettingsRows(st);
                    }
                    return 0;
                }
                case ID_SEARCH_CF_KEY: {
                    std::wstring val = Cfg().curseforgeApiKey;
                    if (InputBox(mainWnd, T("search.cf_key"), T("search.key_prompt"), val)) {
                        Cfg().curseforgeApiKey = TrimWS(val);
                        SaveConfig();
                        RefreshSettingsRows(st);
                    }
                    return 0;
                }
                case ID_SEARCH_KEY_GUIDE:
                    HandleKeyGuideMenu(hwnd, st);
                    return 0;
                case ID_MOD_AUTORELOAD:
                    Cfg().modAutoReload = GetRowToggle(st->rModAutoReload);
                    SaveConfig();
                    return 0;
                case ID_MOD_PRESET_HOTKEYS: {
                    bool on = GetRowToggle(st->rPresetHotkeys);
                    Cfg().presetHotkeys = on;
                    SaveConfig();
                    bool ok = SyncPresetHotkeys();
                    if (on && !ok) {
                        Msg(mainWnd, T("settings.hotkey_failed"), MB_OK | MB_ICONWARNING);
                    }
                    return 0;
                }
                case ID_ABOUT_ARCHIVE_TOOLS:
                    RefreshSettingsRows(st);
                    Msg(mainWnd, ArchiveToolsStatus());
                    return 0;
                case ID_ABOUT_CHECK_START:
                    Cfg().checkUpdateOnStart = GetRowToggle(st->rCheckStart);
                    SaveConfig();
                    return 0;
                case ID_ABOUT_AUTO_UPDATE:
                    Cfg().autoUpdate = GetRowToggle(st->rAutoUpdate);
                    SaveConfig();
                    return 0;
                case ID_ABOUT_CHECK_NOW:
                    CheckAppUpdateAsync(mainWnd, false);
                    return 0;
                case ID_ABOUT_PROJECTS:
                    ShowProjectsDialog(mainWnd);
                    return 0;
                case ID_ABOUT_REPORT_BUG:
                    OpenUrl(BuildBugReportUrl());
                    return 0;
                case ID_ABOUT_ENABLE_LOG:
                    Cfg().loggingEnabled = GetRowToggle(st->rEnableLog);
                    SaveConfig();
                    return 0;
                case ID_ABOUT_VIEW_LOG:
                    ShowLogViewer(mainWnd);
                    return 0;
                case ID_ABOUT_SHARE_LOG:
                    HandleShareLogsMenu(hwnd, st);
                    return 0;
                case ID_ABOUT_WEBSITE:
                    OpenUrl(YOMI_WEBSITE_URL);
                    return 0;
                case ID_ABOUT_REPO:
                    OpenUrl(YOMI_REPO_URL);
                    return 0;
                default:
                    if (id >= ID_EXT_INDEX_DEL_BASE && id < ID_EXT_INDEX_DEL_BASE + static_cast<int>(st->extIndexCards.size())) {
                        if (st->busy) {
                            Msg(mainWnd, T("err.busy"), MB_OK | MB_ICONWARNING);
                            return 0;
                        }
                        int idx = id - ID_EXT_INDEX_DEL_BASE;
                        HWND card = st->extIndexCards[idx];
                        auto* cs = card ? reinterpret_cast<ExtIndexCardState*>(GetWindowLongPtrW(card, GWLP_USERDATA)) : nullptr;
                        if (cs && !cs->isDefault) {
                            std::wstring err;
                            if (RemoveExtensionIndex(cs->url, err)) {
                                SaveConfig();
                                ReloadGames();
                                RebuildExtIndexSection(hwnd, st);
                                RefreshSettingsRows(st);
                                LayoutSettingsPage(hwnd, st);
                                if (g_extWnd && IsWindow(g_extWnd)) {
                                    PostMessageW(g_extWnd, WM_YOMI_GAMES, 0, 0);
                                }
                            } else {
                                LOGE(L"RemoveExtensionIndex failed: %ls", err.c_str());
                                Msg(mainWnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
                            }
                        }
                        return 0;
                    }
                    if (id >= ID_SRC_TOGGLE_BASE && id < ID_SRC_TOGGLE_BASE + static_cast<int>(st->srcCards.size())) {
                        int srcIdx = id - ID_SRC_TOGGLE_BASE;
                        HWND card = st->srcCards[srcIdx];
                        auto* cs = card ? reinterpret_cast<SrcCardState*>(GetWindowLongPtrW(card, GWLP_USERDATA)) : nullptr;
                        if (cs && cs->rToggle) {
                            if (srcIdx == static_cast<int>(ModSource::AyakaMods) && !Cfg().showNsfw) {
                                SetRowToggle(cs->rToggle, false);
                                return 0;
                            }
                            SetSourceEnabled(srcIdx, GetRowToggle(cs->rToggle));
                            SaveConfig();
                            NotifySearchPageRefresh();
                        }
                        return 0;
                    }
                    if (id >= ID_FPS_TOGGLE_BASE && id < ID_FPS_TOGGLE_BASE + static_cast<int>(st->fpsRows.size())) {
                        auto& row = st->fpsRows[id - ID_FPS_TOGGLE_BASE];
                        if (const GameDef* g = FindGame(row.gameId)) {
                            StateOf(*g).fpsUnlock = GetRowToggle(row.rToggle);
                            if (row.card) {
                                auto* cs = reinterpret_cast<FpsCardState*>(GetWindowLongPtrW(row.card, GWLP_USERDATA));
                                if (cs) StateOf(*g).fpsTarget = ReadCardFpsTarget(cs);
                            }
                            SaveConfig();
                        }
                        return 0;
                    }
                    break;
            }
            break;
        }
        case WM_DESTROY:
            if (st) {
                *st->alive = false;
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                delete st;
            }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ============================================================================
// Log Viewer (YomiLogViewer)
// ============================================================================

struct LogViewerState {
    HWND  edit       = nullptr;
    HWND  btnRefresh = nullptr;
    HWND  btnCopy    = nullptr;
    HWND  btnClear   = nullptr;
    HWND  btnExport  = nullptr;
    HWND  btnFolder  = nullptr;
    HWND  btnClose   = nullptr;
    HFONT monoFont   = nullptr;
};

static void RebuildLogFont(LogViewerState* st) {
    if (!st) return;
    if (st->monoFont) {
        DeleteObject(st->monoFont);
        st->monoFont = nullptr;
    }
    st->monoFont = CreateFontW(
        -S(13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
    if (st->edit && st->monoFont) {
        SetFont(st->edit, st->monoFont);
    }
}

static void RefreshLogContents(LogViewerState* st) {
    if (!st || !st->edit) return;
    std::wstring logs = ReadRecentLogs();
    if (logs.empty()) {
        SetWindowTextW(st->edit, T("log.empty"));
    } else {
        std::wstring crlf = NormalizeCrLf(logs);
        SetWindowTextW(st->edit, crlf.c_str());
        int len = GetWindowTextLengthW(st->edit);
        SendMessageW(st->edit, EM_SETSEL, len, len);
        SendMessageW(st->edit, EM_SCROLLCARET, 0, 0);
        SendMessageW(st->edit, WM_VSCROLL, SB_BOTTOM, 0);
    }
}

static void RefreshLogLabels(HWND hwnd, LogViewerState* st) {
    if (!st) return;
    SetWindowTextW(hwnd, T("log.title"));
    SetRowTitle(st->btnRefresh, T("log.refresh"));
    SetRowTitle(st->btnCopy,    T("log.copy"));
    SetRowTitle(st->btnClear,   T("log.clear"));
    SetRowTitle(st->btnExport,  T("log.export"));
    SetRowTitle(st->btnFolder,  T("log.open_folder"));
    SetRowTitle(st->btnClose,   T("app.close"));
}

static void LayoutLogViewer(HWND hwnd, LogViewerState* st) {
    if (!st) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int cw = static_cast<int>(rc.right - rc.left);
    int ch = static_cast<int>(rc.bottom - rc.top);

    int pad = S(12);
    int btnH = S(34);
    int gap = S(8);

    int wRefresh = MeasureButtonWidth(hwnd, T("log.refresh"), S(88));
    int wCopy    = MeasureButtonWidth(hwnd, T("log.copy"),    S(88));
    int wClear   = MeasureButtonWidth(hwnd, T("log.clear"),   S(96));
    int wExport  = MeasureButtonWidth(hwnd, T("log.export"),  S(96));
    int wFolder  = MeasureButtonWidth(hwnd, T("log.open_folder"), S(106));
    int wClose   = MeasureButtonWidth(hwnd, T("app.close"),   S(84));

    int editH = (std::max)(S(80), ch - pad * 3 - btnH);
    MoveWindow(st->edit, pad, pad, (std::max)(S(120), cw - pad * 2), editH, TRUE);

    int by = pad * 2 + editH;
    int x = pad;
    MoveWindow(st->btnRefresh, x, by, wRefresh, btnH, TRUE); x += wRefresh + gap;
    MoveWindow(st->btnCopy,    x, by, wCopy,    btnH, TRUE); x += wCopy + gap;
    MoveWindow(st->btnClear,   x, by, wClear,   btnH, TRUE); x += wClear + gap;
    MoveWindow(st->btnExport,  x, by, wExport,  btnH, TRUE); x += wExport + gap;
    MoveWindow(st->btnFolder,  x, by, wFolder,  btnH, TRUE);

    int closeX = (std::max)(x + wFolder + gap, cw - pad - wClose);
    MoveWindow(st->btnClose, closeX, by, wClose, btnH, TRUE);
}

static LRESULT CALLBACK LogViewerWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<LogViewerState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
        case WM_CREATE: {
            st = new LogViewerState();
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));

            st->edit       = CreateEdit(hwnd, ID_LOG_EDIT, L"", true, true);
            MakeRoundedInput(st->edit);
            SendMessageW(st->edit, EM_SETLIMITTEXT, 0, 0);

            st->btnRefresh = CreateRow(hwnd, ID_LOG_REFRESH, RowKind::Button, L"");
            st->btnCopy    = CreateRow(hwnd, ID_LOG_COPY,    RowKind::Button, L"");
            st->btnClear   = CreateRow(hwnd, ID_LOG_CLEAR,   RowKind::Button, L"");
            st->btnExport  = CreateRow(hwnd, ID_LOG_EXPORT,  RowKind::Button, L"");
            st->btnFolder  = CreateRow(hwnd, ID_LOG_FOLDER,  RowKind::Button, L"");
            st->btnClose   = CreateRow(hwnd, ID_LOG_CLOSE,   RowKind::Button, L"", L"", true);

            RebuildLogFont(st);
            RefreshLogLabels(hwnd, st);
            LayoutLogViewer(hwnd, st);
            RefreshLogContents(st);
            return 0;
        }
        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = S(700);
            mmi->ptMinTrackSize.y = S(360);
            return 0;
        }
        case WM_SIZE:
            LayoutLogViewer(hwnd, st);
            return 0;
        case WM_YOMI_THEME:
            RebuildLogFont(st);
            RefreshLogLabels(hwnd, st);
            LayoutLogViewer(hwnd, st);
            InvalidateRect(hwnd, nullptr, TRUE);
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
            if (!st) break;
            int id = LOWORD(wParam);
            if (id != IDCANCEL && HIWORD(wParam) != BN_CLICKED && HIWORD(wParam) != 0) break;
            switch (id) {
                case ID_LOG_REFRESH:
                    RefreshLogContents(st);
                    return 0;
                case ID_LOG_COPY: {
                    std::wstring logs = ReadRecentLogs();
                    if (logs.empty()) {
                        Msg(hwnd, T("log.empty"));
                    } else if (CopyTextToClipboard(hwnd, logs)) {
                        Msg(hwnd, T("app.copied"));
                    }
                    return 0;
                }
                case ID_LOG_CLEAR:
                    if (Msg(hwnd, T("log.clear_confirm"), MB_YESNO | MB_ICONWARNING) == IDYES) {
                        ClearLogs();
                        RefreshLogContents(st);
                        Msg(hwnd, T("log.cleared"));
                    }
                    return 0;
                case ID_LOG_EXPORT:
                    if (ExportLogs(hwnd)) {
                        Msg(hwnd, T("log.exported"));
                    }
                    return 0;
                case ID_LOG_FOLDER:
                    EnsureDir(LogsDir());
                    OpenInExplorer(LogsDir());
                    return 0;
                case ID_LOG_CLOSE:
                case IDCANCEL:
                    DestroyWindow(hwnd);
                    return 0;
                default:
                    break;
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            if (HWND mw = MainWindow()) SetForegroundWindow(mw);  // Claude QA fix: re-activate main window
            if (st) {
                if (st->monoFont) {
                    DeleteObject(st->monoFont);
                    st->monoFont = nullptr;
                }
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                delete st;
            }
            g_logWnd = nullptr;
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ============================================================================
// Projects Dialog (YomiProjectsDialog)
// ============================================================================

enum class ProjStatus { Integrated, Reference, NotIntegrated };

struct ProjectEntry {
    const wchar_t* groupVi;
    const wchar_t* groupEn;
    const wchar_t* slug;
    const wchar_t* url;
    ProjStatus status;
    const wchar_t* noteVi;
    const wchar_t* noteEn;
    bool nsfwOnly;
};

static const ProjectEntry kProjects[] = {
    // Genshin Impact (7)
    { L"Genshin Impact", L"Genshin Impact", L"SilentNightSound/GI-Model-Importer", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Genshin Impact", L"Genshin Impact", L"SpectrumQT/GIMI-TEST", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Genshin Impact", L"Genshin Impact", L"SpectrumQT/GI-FPS-Unlocker-Package", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Genshin Impact", L"Genshin Impact", L"traveling-lumine/genshin_mod_manager", nullptr, ProjStatus::Integrated, L"bật/tắt, preview", L"toggle, preview", false },
    { L"Genshin Impact", L"Genshin Impact", L"leotorrez/GI-Model-Importer-Assets", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Genshin Impact", L"Genshin Impact", L"leotorrez/GI-Model-Importer", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Genshin Impact", L"Genshin Impact", L"SilentNightSound/GIMI-Package", nullptr, ProjStatus::Integrated, L"", L"", false },
    // Honkai Impact 3rd (3)
    { L"Honkai Impact 3rd", L"Honkai Impact 3rd", L"SilentNightSound/HI-Model-Importer", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Honkai Impact 3rd", L"Honkai Impact 3rd", L"BuIlDaLiBlE/BetterHI3Launcher", nullptr, ProjStatus::Reference, L"dò cài đặt", L"install detection", false },
    { L"Honkai Impact 3rd", L"Honkai Impact 3rd", L"leotorrez/HIMI-Package", nullptr, ProjStatus::Integrated, L"", L"", false },
    // Honkai: Star Rail (4)
    { L"Honkai: Star Rail", L"Honkai: Star Rail", L"SilentNightSound/SR-Model-Importer", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Honkai: Star Rail", L"Honkai: Star Rail", L"ReZeroE/StarRail", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Honkai: Star Rail", L"Honkai: Star Rail", L"Sycamore0/SRStudio", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Honkai: Star Rail", L"Honkai: Star Rail", L"SpectrumQT/SRMI-Package", nullptr, ProjStatus::Integrated, L"", L"", false },
    // Wuthering Waves (3)
    { L"Wuthering Waves", L"Wuthering Waves", L"SpectrumQT/WWMI-Package", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Wuthering Waves", L"Wuthering Waves", L"JiuYue-sky/dsh-ww-auto-model-extractor", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Wuthering Waves", L"Wuthering Waves", L"FateRiddle/wuwa-mod", nullptr, ProjStatus::Integrated, L".pak", L".pak", false },
    // Zenless Zone Zero (4)
    { L"Zenless Zone Zero", L"Zenless Zone Zero", L"leotorrez/ZZ-Model-Importer", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Zenless Zone Zero", L"Zenless Zone Zero", L"htoopuae-blip/zenless-zone-zero-mod-menu", nullptr, ProjStatus::NotIntegrated, L"repo đã bị xoá, 404", L"repo deleted, 404", false },
    { L"Zenless Zone Zero", L"Zenless Zone Zero", L"Tian-W001/PeakyModManager_v3", nullptr, ProjStatus::Integrated, L"preset", L"preset", false },
    { L"Zenless Zone Zero", L"Zenless Zone Zero", L"leotorrez/ZZ-Model-Importer-Assets", nullptr, ProjStatus::Reference, L"", L"", false },
    // Arknights: Endfield (5)
    { L"Arknights: Endfield", L"Arknights: Endfield", L"uyujkk/EndfieldBridge", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Arknights: Endfield", L"Arknights: Endfield", L"SpectrumQT/EFMI-Tools", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Arknights: Endfield", L"Arknights: Endfield", L"wakka810/3dmigoto-arknights-endfield", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Arknights: Endfield", L"Arknights: Endfield", L"jing-hy/EndfieldModController", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Arknights: Endfield", L"Arknights: Endfield", L"SpectrumQT/EFMI-Package", nullptr, ProjStatus::Integrated, L"", L"", false },
    // Tower of Fantasy (3)
    { L"Tower of Fantasy", L"Tower of Fantasy", L"tadeoabbruzzese/TowerOfFantasy-Project", nullptr, ProjStatus::Integrated, L".pak", L".pak", false },
    { L"Tower of Fantasy", L"Tower of Fantasy", L"Julienraptor01/OLD-ToF-Input-Patcher", nullptr, ProjStatus::NotIntegrated, L"sửa input/gameplay", L"modifies input/gameplay", false },
    { L"Tower of Fantasy", L"Tower of Fantasy", L"smmeneze/tower-of-fantasy-adult-enhancements", nullptr, ProjStatus::Reference, L"chỉ hiện khi NSFW", L"shown only when NSFW", true },
    // Quản lý mod (13)
    { L"Quản lý mod", L"Mod Managers", L"uyujkk/Integrated_Mod_Manager", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Quản lý mod", L"Mod Managers", L"SpectrumQT/XXMI-Launcher", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Quản lý mod", L"Mod Managers", L"Nexus-Mods/NexusMods.App", nullptr, ProjStatus::Integrated, L"nguồn Nexus, profile/preset", L"Nexus source, profile/preset", false },
    { L"Quản lý mod", L"Mod Managers", L"Nexus-Mods/fomod-installer", nullptr, ProjStatus::Integrated, L"0.0.5", L"0.0.5", false },
    { L"Quản lý mod", L"Mod Managers", L"Nexus-Mods/nexus-build-image", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Quản lý mod", L"Mod Managers", L"Nexus-Mods/nexus-release-image", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Quản lý mod", L"Mod Managers", L"Nexus-Mods/node-7z", nullptr, ProjStatus::Reference, L"gọi 7z.exe", L"calls 7z.exe", false },
    { L"Quản lý mod", L"Mod Managers", L"Nexus-Mods/node-nexus-api", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Quản lý mod", L"Mod Managers", L"Nexus-Mods/Nexus-Mod-Manager", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Quản lý mod", L"Mod Managers", L"SpectrumQT/XXMI-Installer", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Quản lý mod", L"Mod Managers", L"SilvVF/HoyoModManagerGo", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Quản lý mod", L"Mod Managers", L"jpbhatt21/integrated-mod-manager", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Quản lý mod", L"Mod Managers", L"bo3b/3Dmigoto", nullptr, ProjStatus::Integrated, L"", L"", false },
    // Nguồn mod (14)
    { L"Nguồn mod", L"Mod Sources", L"curseforge", L"https://www.curseforge.com/", ProjStatus::Integrated, L"", L"", false },
    { L"Nguồn mod", L"Mod Sources", L"superstormer/cf-search", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Nguồn mod", L"Mod Sources", L"FaustVX gist", L"https://gist.github.com/FaustVX", ProjStatus::Reference, L"", L"", false },
    { L"Nguồn mod", L"Mod Sources", L"dartraiden/curseforge-launcher", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Nguồn mod", L"Mod Sources", L"banana-org/Modboy", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Nguồn mod", L"Mod Sources", L"banana-org/testapp", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Nguồn mod", L"Mod Sources", L"banana-org/GB.Net", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Nguồn mod", L"Mod Sources", L"banana-org/gbapi_basic_wrapper", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Nguồn mod", L"Mod Sources", L"banana-org/phaser_tanks", nullptr, ProjStatus::NotIntegrated, L"game demo", L"demo game", false },
    { L"Nguồn mod", L"Mod Sources", L"lutris discussion 3872", L"https://github.com/lutris/lutris/discussions/3872", ProjStatus::Reference, L"", L"", false },
    { L"Nguồn mod", L"Mod Sources", L"ClementJ18/moddb", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Nguồn mod", L"Mod Sources", L"moddbms/specification", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Nguồn mod", L"Mod Sources", L"moddbms/ModDBMS.Server", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Nguồn mod", L"Mod Sources", L"EpicMorg/modDB_downloader", nullptr, ProjStatus::Integrated, L"", L"", false },
    // Blue Archive (6)
    { L"Blue Archive", L"Blue Archive", L"dungdinhmanh/Blue-Archive-Linux", nullptr, ProjStatus::Integrated, L"Linux/Wine", L"Linux/Wine", false },
    { L"Blue Archive", L"Blue Archive", L"SchaleDB/SchaleDB", nullptr, ProjStatus::Reference, L"tên nhân vật cho Skin Menu", L"character names for Skin Menu", false },
    { L"Blue Archive", L"Blue Archive", L"dungdinhmanh/BlueArchiveAPI", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Blue Archive", L"Blue Archive", L"lihaohong6/BlueArchiveModels", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Blue Archive", L"Blue Archive", L"Agent-0808/BA-Modding-Toolkit", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Blue Archive", L"Blue Archive", L"dungdinhmanh/blue-archive-data", nullptr, ProjStatus::Reference, L"", L"", false },
    // Twintail (2)
    { L"Twintail", L"Twintail", L"TwintailTeam/TwintailLauncher", nullptr, ProjStatus::Integrated, L"game-manifests, Linux", L"game-manifests, Linux", false },
    { L"Twintail", L"Twintail", L"TwintailTeam/KeqingUnlock", nullptr, ProjStatus::Integrated, L"FPS HSR/HI3", L"FPS HSR/HI3", false },
    // MIMITools (2)
    { L"MIMITools", L"MIMITools", L"StarBobis/MIMITools", nullptr, ProjStatus::Integrated, L"Hunting/FrameAnalysis", L"Hunting/FrameAnalysis", false },
    { L"MIMITools", L"MIMITools", L"StarBobis/MIMIBlender", nullptr, ProjStatus::Reference, L"", L"", false },
    // Punishing: Gray Raven (4)
    { L"Punishing: Gray Raven", L"Punishing: Gray Raven", L"Kengxxiao/Punishing_GrayRaven_Tab", nullptr, ProjStatus::NotIntegrated, L"công cụ bảng dữ liệu/datamine", L"data table/datamine tool", false },
    { L"Punishing: Gray Raven", L"Punishing: Gray Raven", L"Roflane/PGRTool", nullptr, ProjStatus::NotIntegrated, L"can thiệp tiến trình", L"process manipulation", false },
    { L"Punishing: Gray Raven", L"Punishing: Gray Raven", L"UserIsntAvailable/PgrTools", nullptr, ProjStatus::Reference, L"định dạng tệp", L"file format", false },
    { L"Punishing: Gray Raven", L"Punishing: Gray Raven", L"CrackerCat/Riru-…-Il2CppDumper", L"https://github.com/CrackerCat/Riru-Il2CppDumper", ProjStatus::NotIntegrated, L"dump bộ nhớ Android", L"Android memory dumper", false },
    // Aether Gazer (3)
    { L"Aether Gazer", L"Aether Gazer", L"qstdnx/AetherGazer-ahk", nullptr, ProjStatus::NotIntegrated, L"macro tự động", L"automation macro", false },
    { L"Aether Gazer", L"Aether Gazer", L"alt3ri/AetherGazer_Data", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Aether Gazer", L"Aether Gazer", L"Sid-1996/AetherGazer-SemiAuto-AHK", nullptr, ProjStatus::NotIntegrated, L"macro tự động", L"automation macro", false },
    // The Seven Deadly Sins (4)
    { L"The Seven Deadly Sins", L"The Seven Deadly Sins", L"freevps2021/…-Datamining", L"https://github.com/freevps2021/7DSGC-Datamining", ProjStatus::Reference, L"", L"", false },
    { L"The Seven Deadly Sins", L"The Seven Deadly Sins", L"JeSuisJo/7DSGC_Semi-LegitBot", nullptr, ProjStatus::NotIntegrated, L"bot", L"bot", false },
    { L"The Seven Deadly Sins", L"The Seven Deadly Sins", L"teslabyte/GrandCrossTranslationApp", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"The Seven Deadly Sins", L"The Seven Deadly Sins", L"drianopinheiro/The-Seven-Deadly-Sins", nullptr, ProjStatus::Reference, L"", L"", false },
    // Grand Theft Auto V (7)
    { L"Grand Theft Auto V", L"Grand Theft Auto V", L"LukeRoss00/gta5-real-mod", nullptr, ProjStatus::Reference, L"mod hình ảnh, người dùng nhập", L"visual mod, user-imported", false },
    { L"Grand Theft Auto V", L"Grand Theft Auto V", L"Fontaine512/…-legacy-pc-mod-menu", L"https://github.com/Fontaine512/gta-v-legacy-pc-mod-menu", ProjStatus::NotIntegrated, L"mod menu gian lận; chỉ giữ ý tưởng đổi skin → Skin Menu", L"cheat mod menu; kept skin-switch idea only -> Skin Menu", false },
    { L"Grand Theft Auto V", L"Grand Theft Auto V", L"NarutoUA/gta5_fsr", nullptr, ProjStatus::Reference, L"ASI hình ảnh", L"visual ASI", false },
    { L"Grand Theft Auto V", L"Grand Theft Auto V", L"Pocakking/BigBaseV2", nullptr, ProjStatus::NotIntegrated, L"base menu online", L"online menu base", false },
    { L"Grand Theft Auto V", L"Grand Theft Auto V", L"FranklinClintonDev/gta-v-source-code-guide", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Grand Theft Auto V", L"Grand Theft Auto V", L"Simon4188/…-patcher-installe", L"https://github.com/Simon4188/gta-vice-city-patcher-installer", ProjStatus::Reference, L"", L"", false },
    { L"Grand Theft Auto V", L"Grand Theft Auto V", L"Guad/NativeUI", nullptr, ProjStatus::Reference, L"", L"", false },
    // Rar/Zip Unpack (9)
    { L"Rar/Zip Unpack", L"Rar/Zip Unpack", L"peazip/PeaZip", nullptr, ProjStatus::Integrated, L"dò 7z.exe của PeaZip", L"detects PeaZip 7z.exe", false },
    { L"Rar/Zip Unpack", L"Rar/Zip Unpack", L"mholt/archiver", nullptr, ProjStatus::Reference, L"nhận dạng định dạng", L"format detection", false },
    { L"Rar/Zip Unpack", L"Rar/Zip Unpack", L"libarchive/libarchive", nullptr, ProjStatus::Integrated, L"tar.exe", L"tar.exe", false },
    { L"Rar/Zip Unpack", L"Rar/Zip Unpack", L"xevrion/hatchzip", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Rar/Zip Unpack", L"Rar/Zip Unpack", L"bitcookies/winrar-keygen", nullptr, ProjStatus::NotIntegrated, L"bẻ khoá bản quyền", L"license keygen", false },
    { L"Rar/Zip Unpack", L"Rar/Zip Unpack", L"sarensw/MacPacker", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Rar/Zip Unpack", L"Rar/Zip Unpack", L"mxmlnkn/ratarmount", nullptr, ProjStatus::Reference, L"", L"", false },
    { L"Rar/Zip Unpack", L"Rar/Zip Unpack", L"WirelessAlien/ZipXtract", nullptr, ProjStatus::Reference, L"giải nén lồng/chia phần", L"nested/split extraction", false },
    { L"Rar/Zip Unpack", L"Rar/Zip Unpack", L"aonez/Keka", nullptr, ProjStatus::Reference, L"", L"", false },
    // Ứng dụng nền (5)
    { L"Ứng dụng nền", L"Base Apps & Libraries", L"aniyomiorg/aniyomi", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Ứng dụng nền", L"Base Apps & Libraries", L"kodjodevf/mangayomi", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Ứng dụng nền", L"Base Apps & Libraries", L"Seguaz/Nekoyomi", nullptr, ProjStatus::Integrated, L"mô hình extension/repo/cài đặt", L"extension/repo/settings model", false },
    { L"Ứng dụng nền", L"Base Apps & Libraries", L"richgel999/miniz", nullptr, ProjStatus::Integrated, L"", L"", false },
    { L"Ứng dụng nền", L"Base Apps & Libraries", L"ip7z/7zip", nullptr, ProjStatus::Integrated, L"7zz.exe đi kèm (giải nén mọi định dạng) + LZMA SDK", L"Bundled 7zz.exe (all archive formats) + LZMA SDK", false }
};

struct ProjectsState {
    HWND lv       = nullptr;
    HWND btnOpen  = nullptr;
    HWND btnClose = nullptr;
};

static std::wstring ProjectUrl(size_t index) {
    if (kProjects[index].url && *kProjects[index].url) {
        return kProjects[index].url;
    }
    if (wcsncmp(kProjects[index].slug, L"https://", 8) == 0) {
        return kProjects[index].slug;
    }
    return std::wstring(L"https://github.com/") + kProjects[index].slug;
}

static std::wstring ProjectStatusText(const ProjectEntry& e) {
    const wchar_t* note = (Cfg().lang == 0) ? e.noteVi : e.noteEn;
    std::wstring base;
    switch (e.status) {
        case ProjStatus::Integrated:    base = T("projects.status_integrated"); break;
        case ProjStatus::Reference:     base = T("projects.status_reference"); break;
        case ProjStatus::NotIntegrated: base = T("projects.status_not_integrated"); break;
    }
    if (note && *note) {
        base += std::wstring(L" — ") + note;
    }
    return base;
}

static void OpenSelectedProject(ProjectsState* st) {
    if (!st || !st->lv) return;
    int sel = ListView_GetNextItem(st->lv, -1, LVNI_SELECTED);
    if (sel < 0) return;
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = sel;
    if (ListView_GetItem(st->lv, &item)) {
        size_t idx = static_cast<size_t>(item.lParam);
        if (idx < sizeof(kProjects) / sizeof(kProjects[0])) {
            OpenUrl(ProjectUrl(idx));
        }
    }
}

static void InitProjectsColumns(ProjectsState* st) {
    if (!st || !st->lv) return;
    LVCOLUMNW col{};
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

    col.cx = S(160);
    col.pszText = const_cast<LPWSTR>(T("projects.col_group"));
    col.iSubItem = 0;
    ListView_InsertColumn(st->lv, 0, &col);

    col.cx = S(240);
    col.pszText = const_cast<LPWSTR>(T("projects.col_name"));
    col.iSubItem = 1;
    ListView_InsertColumn(st->lv, 1, &col);

    col.cx = S(260);
    col.pszText = const_cast<LPWSTR>(T("projects.col_url"));
    col.iSubItem = 2;
    ListView_InsertColumn(st->lv, 2, &col);

    col.cx = S(240);
    col.pszText = const_cast<LPWSTR>(T("projects.col_status"));
    col.iSubItem = 3;
    ListView_InsertColumn(st->lv, 3, &col);
}

static void PopulateProjectsList(ProjectsState* st) {
    if (!st || !st->lv) return;
    ListView_DeleteAllItems(st->lv);

    const size_t count = sizeof(kProjects) / sizeof(kProjects[0]);
    int rowIdx = 0;
    for (size_t i = 0; i < count; ++i) {
        if (kProjects[i].nsfwOnly && !Cfg().showNsfw) continue;
        const wchar_t* grp = (Cfg().lang == 0) ? kProjects[i].groupVi : kProjects[i].groupEn;
        std::wstring url = ProjectUrl(i);
        std::wstring status = ProjectStatusText(kProjects[i]);

        LVITEMW lvi{};
        lvi.mask = LVIF_TEXT | LVIF_PARAM;
        lvi.iItem = rowIdx;
        lvi.pszText = const_cast<LPWSTR>(grp);
        lvi.lParam = static_cast<LPARAM>(i);
        int row = ListView_InsertItem(st->lv, &lvi);
        if (row >= 0) {
            ListView_SetItemText(st->lv, row, 1, const_cast<LPWSTR>(kProjects[i].slug));
            ListView_SetItemText(st->lv, row, 2, const_cast<LPWSTR>(url.c_str()));
            ListView_SetItemText(st->lv, row, 3, const_cast<LPWSTR>(status.c_str()));
            ++rowIdx;
        }
    }
}

static void RefreshProjectsTheme(HWND hwnd, ProjectsState* st) {
    if (!st) return;
    SetWindowTextW(hwnd, T("projects.title"));
    SetRowTitle(st->btnOpen,  T("projects.open_btn"));
    SetRowTitle(st->btnClose, T("app.close"));

    if (st->lv) {
        ThemeListView(st->lv);
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT;
        col.pszText = const_cast<LPWSTR>(T("projects.col_group"));
        ListView_SetColumn(st->lv, 0, &col);
        col.pszText = const_cast<LPWSTR>(T("projects.col_name"));
        ListView_SetColumn(st->lv, 1, &col);
        col.pszText = const_cast<LPWSTR>(T("projects.col_url"));
        ListView_SetColumn(st->lv, 2, &col);
        col.pszText = const_cast<LPWSTR>(T("projects.col_status"));
        ListView_SetColumn(st->lv, 3, &col);
        PopulateProjectsList(st);
    }
}

static void LayoutProjectsDialog(HWND hwnd, ProjectsState* st) {
    if (!st) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int cw = static_cast<int>(rc.right - rc.left);
    int ch = static_cast<int>(rc.bottom - rc.top);

    int pad = S(12);
    int btnH = S(34);
    int gap = S(8);

    int lvW = (std::max)(S(200), cw - pad * 2);
    int lvH = (std::max)(S(120), ch - pad * 3 - btnH);
    MoveWindow(st->lv, pad, pad, lvW, lvH, TRUE);

    int col0 = S(155);
    int col1 = S(235);
    int col2 = S(260);
    int col3 = (std::max)(S(210), lvW - col0 - col1 - col2 - S(24));
    ListView_SetColumnWidth(st->lv, 0, col0);
    ListView_SetColumnWidth(st->lv, 1, col1);
    ListView_SetColumnWidth(st->lv, 2, col2);
    ListView_SetColumnWidth(st->lv, 3, col3);

    int wOpen  = MeasureButtonWidth(hwnd, T("projects.open_btn"), S(110));
    int wClose = MeasureButtonWidth(hwnd, T("app.close"), S(88));
    int by = pad * 2 + lvH;

    int closeX = cw - pad - wClose;
    int openX  = closeX - gap - wOpen;
    if (openX < pad) openX = pad;
    MoveWindow(st->btnOpen,  openX,  by, wOpen,  btnH, TRUE);
    MoveWindow(st->btnClose, closeX, by, wClose, btnH, TRUE);
}

static LRESULT CALLBACK ProjectsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<ProjectsState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
        case WM_CREATE: {
            st = new ProjectsState();
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));

            st->lv       = CreateListView(hwnd, ID_LV_PROJ, false);
            st->btnOpen  = CreateRow(hwnd, ID_PROJ_OPEN,  RowKind::Button, L"", L"", true);
            st->btnClose = CreateRow(hwnd, ID_PROJ_CLOSE, RowKind::Button, L"");

            InitProjectsColumns(st);
            RefreshProjectsTheme(hwnd, st);
            LayoutProjectsDialog(hwnd, st);
            return 0;
        }
        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = S(560);
            mmi->ptMinTrackSize.y = S(360);
            return 0;
        }
        case WM_SIZE:
            LayoutProjectsDialog(hwnd, st);
            return 0;
        case WM_YOMI_THEME:
            RefreshProjectsTheme(hwnd, st);
            LayoutProjectsDialog(hwnd, st);
            InvalidateRect(hwnd, nullptr, TRUE);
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
        case WM_NOTIFY: {
            if (!st) break;
            auto* nm = reinterpret_cast<LPNMHDR>(lParam);
            if (nm && nm->idFrom == ID_LV_PROJ) {
                if (nm->code == NM_DBLCLK || nm->code == NM_RETURN) {
                    OpenSelectedProject(st);
                    return 0;
                }
                if (nm->code == LVN_KEYDOWN) {
                    auto* kd = reinterpret_cast<LPNMLVKEYDOWN>(lParam);
                    if (kd && kd->wVKey == VK_RETURN) {
                        OpenSelectedProject(st);
                        return 0;
                    }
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
                case ID_PROJ_OPEN:
                    OpenSelectedProject(st);
                    return 0;
                case ID_PROJ_CLOSE:
                case IDCANCEL:
                    DestroyWindow(hwnd);
                    return 0;
                default:
                    break;
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            if (HWND mw = MainWindow()) SetForegroundWindow(mw);  // Claude QA fix: re-activate main window
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            delete st;
            g_projWnd = nullptr;
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ============================================================================
// Extensions Dialog (YomiExtensionsDialog)
// ============================================================================

enum ExtensionsExtraId {
    ID_EXT_DLG_EDIT = 4020,
    ID_EXT_BTN_INSTALL_ALL = 4021,
    ID_EXT_LBL_DETAIL = 4022
};

enum ExtensionsExtraMsg : UINT {
    WM_EXT_ADD_DONE = WM_APP + 32
};

struct ExtensionsState {
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    std::vector<ExtensionInfo> items;
    bool busy = false;
    int progressPct = 0;
    std::wstring statusText;
    HIMAGELIST imgList = nullptr;

    HWND editRepo      = nullptr;
    HWND btnAdd        = nullptr;
    HWND lv            = nullptr;
    HWND lblDetail     = nullptr;
    HWND btnInstall    = nullptr;
    HWND btnInstallAll = nullptr;
    HWND btnToggle     = nullptr;
    HWND btnUninstall  = nullptr;
    HWND btnCheck      = nullptr;
    HWND btnClose      = nullptr;
    HWND lblStatus     = nullptr;
    HWND progress      = nullptr;
};

static LRESULT CALLBACK ExtDlgEditEnterSubclass(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_KEYDOWN && wp == VK_RETURN) {
        HWND dlg = GetParent(h);
        if (dlg) SendMessageW(dlg, WM_COMMAND, MAKEWPARAM(ID_EXT_BTN_ADD, BN_CLICKED), 0);
        return 0;
    }
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(h, ExtDlgEditEnterSubclass, 56);
    }
    return DefSubclassProc(h, msg, wp, lp);
}

static int LoadPngToImageList(HIMAGELIST iml, const std::wstring& path, int sz) {
    if (!iml || path.empty() || !PathExists(path)) return I_IMAGENONE;
    Gdiplus::Bitmap src(path.c_str());
    if (src.GetLastStatus() != Gdiplus::Ok || src.GetWidth() == 0 || src.GetHeight() == 0) return I_IMAGENONE;
    Gdiplus::Bitmap dst(sz, sz, PixelFormat32bppARGB);
    {
        Gdiplus::Graphics gr(&dst);
        gr.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        gr.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
        gr.Clear(Gdiplus::Color(0, 0, 0, 0));
        double k = (std::min)(static_cast<double>(sz) / src.GetWidth(), static_cast<double>(sz) / src.GetHeight());
        int w = (std::max)(1, static_cast<int>(src.GetWidth() * k));
        int h = (std::max)(1, static_cast<int>(src.GetHeight() * k));
        gr.DrawImage(&src, (sz - w) / 2, (sz - h) / 2, w, h);
    }
    HICON hIcon = nullptr;
    if (dst.GetHICON(&hIcon) != Gdiplus::Ok || !hIcon) return I_IMAGENONE;
    int idx = ImageList_AddIcon(iml, hIcon);
    DestroyIcon(hIcon);
    return (idx >= 0) ? idx : I_IMAGENONE;
}

static void StyleExtProgressBar(HWND pb) {
    if (!pb) return;
    SetWindowTheme(pb, L"", L"");
    SendMessageW(pb, PBM_SETBKCOLOR, 0, static_cast<LPARAM>(Th().panel));
    SendMessageW(pb, PBM_SETBARCOLOR, 0, static_cast<LPARAM>(Th().accent));
}

static int SelectedExtIndex(ExtensionsState* st) {
    if (!st || !st->lv) return -1;
    int row = ListView_GetNextItem(st->lv, -1, LVNI_SELECTED);
    if (row < 0) return -1;
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    if (!ListView_GetItem(st->lv, &item)) return -1;
    int idx = static_cast<int>(item.lParam);
    if (idx < 0 || idx >= static_cast<int>(st->items.size())) return -1;
    return idx;
}

static void UpdateExtDetail(ExtensionsState* st) {
    if (!st || !st->lblDetail) return;
    int idx = SelectedExtIndex(st);
    if (idx < 0) {
        SetWindowTextW(st->lblDetail, L"");
        return;
    }
    const auto& e = st->items[idx];
    std::wstring name = (Cfg().lang == 0 && !e.nameVi.empty())
        ? e.nameVi
        : (!e.nameEn.empty() ? e.nameEn : e.id);
    std::wstring text = name + L" — " + ExtensionStatusText(e);
    if (!e.description.empty()) {
        text += L"\r\n" + e.description;
    }
    if (!e.nsfwNote.empty()) {
        text += L"\r\n⚠ " + e.nsfwNote;
    }
    SetWindowTextW(st->lblDetail, text.c_str());
}

static void UpdateExtensionsButtons(ExtensionsState* st) {
    if (!st) return;
    int idx = SelectedExtIndex(st);
    bool hasSel = (idx >= 0);
    bool installed = hasSel && st->items[idx].installed;
    bool en = !st->busy;

    if (st->editRepo) EnableWindow(st->editRepo, en);
    SetRowEnabled(st->btnInstall,    en && hasSel);
    SetRowEnabled(st->btnInstallAll, en);
    SetRowEnabled(st->btnToggle,     en && installed);
    SetRowEnabled(st->btnUninstall,  en && installed);
    SetRowEnabled(st->btnAdd,        en);
    SetRowEnabled(st->btnCheck,      en);
    UpdateExtDetail(st);
}

static void InitExtensionsColumns(ExtensionsState* st) {
    if (!st || !st->lv) return;
    LVCOLUMNW col{};
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

    col.cx = S(175);
    col.pszText = const_cast<LPWSTR>(T("ext.col_name"));
    col.iSubItem = 0;
    ListView_InsertColumn(st->lv, 0, &col);

    col.cx = S(78);
    col.pszText = const_cast<LPWSTR>(T("ext.col_ver"));
    col.iSubItem = 1;
    ListView_InsertColumn(st->lv, 1, &col);

    col.cx = S(78);
    col.pszText = const_cast<LPWSTR>(T("ext.col_latest"));
    col.iSubItem = 2;
    ListView_InsertColumn(st->lv, 2, &col);

    col.cx = S(145);
    col.pszText = const_cast<LPWSTR>(T("ext.col_status"));
    col.iSubItem = 3;
    ListView_InsertColumn(st->lv, 3, &col);

    col.cx = S(195);
    col.pszText = const_cast<LPWSTR>(T("ext.col_repo"));
    col.iSubItem = 4;
    ListView_InsertColumn(st->lv, 4, &col);

    col.cx = S(220);
    col.pszText = const_cast<LPWSTR>(T("ext.col_desc"));
    col.iSubItem = 5;
    ListView_InsertColumn(st->lv, 5, &col);
}

static void PopulateExtensionsList(ExtensionsState* st) {
    if (!st || !st->lv) return;

    std::wstring prevId;
    int prevIdx = SelectedExtIndex(st);
    if (prevIdx >= 0) prevId = st->items[prevIdx].id;

    st->items = ListExtensions();
    ListView_DeleteAllItems(st->lv);

    int icoSz = S(20);
    HIMAGELIST oldIml = st->imgList;
    st->imgList = ImageList_Create(icoSz, icoSz, ILC_COLOR32 | ILC_MASK,
                                   (std::max)(8, static_cast<int>(st->items.size())), 8);
    ListView_SetImageList(st->lv, st->imgList, LVSIL_SMALL);
    if (oldIml) ImageList_Destroy(oldIml);

    int restoreRow = -1;
    for (int i = 0; i < static_cast<int>(st->items.size()); ++i) {
        const auto& e = st->items[i];
        std::wstring name = (Cfg().lang == 0 && !e.nameVi.empty())
            ? e.nameVi
            : (!e.nameEn.empty() ? e.nameEn : e.id);
        std::wstring curVer = (e.installed && !e.version.empty()) ? e.version : L"-";
        std::wstring latVer = e.latestVersion.empty() ? L"-" : e.latestVersion;
        std::wstring repo = e.repo;
        if (e.builtin) {
            repo = repo.empty()
                ? std::wstring(T("ext.official"))
                : (repo + L" [" + T("ext.official") + L"]");
        }
        std::wstring status = ExtensionStatusText(e);
        std::wstring desc = e.description;
        if (!e.nsfwNote.empty()) {
            if (!desc.empty()) desc += L" — ";
            desc += L"[!] " + e.nsfwNote;
        }
        int imgIdx = LoadPngToImageList(st->imgList, e.iconPath, icoSz);

        LVITEMW lvi{};
        lvi.mask = LVIF_TEXT | LVIF_PARAM | LVIF_IMAGE;
        lvi.iItem = i;
        lvi.pszText = const_cast<LPWSTR>(name.c_str());
        lvi.lParam = static_cast<LPARAM>(i);
        lvi.iImage = imgIdx;
        int row = ListView_InsertItem(st->lv, &lvi);
        if (row >= 0) {
            ListView_SetItemText(st->lv, row, 1, const_cast<LPWSTR>(curVer.c_str()));
            ListView_SetItemText(st->lv, row, 2, const_cast<LPWSTR>(latVer.c_str()));
            ListView_SetItemText(st->lv, row, 3, const_cast<LPWSTR>(status.c_str()));
            ListView_SetItemText(st->lv, row, 4, const_cast<LPWSTR>(repo.c_str()));
            ListView_SetItemText(st->lv, row, 5, const_cast<LPWSTR>(desc.c_str()));
            if (!prevId.empty() && IEquals(e.id, prevId)) {
                restoreRow = row;
            }
        }
    }

    if (restoreRow < 0 && !st->items.empty()) restoreRow = 0;
    if (restoreRow >= 0) {
        ListView_SetItemState(st->lv, restoreRow, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    UpdateExtensionsButtons(st);
}

static void RefreshExtensionsTheme(HWND hwnd, ExtensionsState* st) {
    if (!st) return;
    SetWindowTextW(hwnd, T("ext.title"));
    SetRowTitle(st->btnInstall,    T("ext.btn_install"));
    SetRowTitle(st->btnInstallAll, T("ext.install_all"));
    SetRowTitle(st->btnToggle,     T("ext.btn_toggle"));
    SetRowTitle(st->btnUninstall,  T("ext.btn_uninstall"));
    SetRowTitle(st->btnAdd,        T("ext.btn_add_short"));
    SetRowTitle(st->btnCheck,      T("ext.btn_check"));
    SetRowTitle(st->btnClose,      T("app.close"));

    if (st->editRepo) {
        SetFont(st->editRepo, Th().font);
        SetWindowTheme(st->editRepo, Th().dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        SendMessageW(st->editRepo, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(T("ext.add_repo_hint")));
        InvalidateRect(st->editRepo, nullptr, TRUE);
    }
    if (st->lblDetail) {
        SetFont(st->lblDetail, Th().fontSmall);
    }
    if (st->lblStatus) {
        SetFont(st->lblStatus, Th().fontSmall);
        SetWindowTextW(st->lblStatus, st->statusText.empty() ? T("app.ready") : st->statusText.c_str());
    }
    StyleExtProgressBar(st->progress);

    if (st->lv) {
        ThemeListView(st->lv);
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT;
        col.pszText = const_cast<LPWSTR>(T("ext.col_name"));
        ListView_SetColumn(st->lv, 0, &col);
        col.pszText = const_cast<LPWSTR>(T("ext.col_ver"));
        ListView_SetColumn(st->lv, 1, &col);
        col.pszText = const_cast<LPWSTR>(T("ext.col_latest"));
        ListView_SetColumn(st->lv, 2, &col);
        col.pszText = const_cast<LPWSTR>(T("ext.col_status"));
        ListView_SetColumn(st->lv, 3, &col);
        col.pszText = const_cast<LPWSTR>(T("ext.col_repo"));
        ListView_SetColumn(st->lv, 4, &col);
        col.pszText = const_cast<LPWSTR>(T("ext.col_desc"));
        ListView_SetColumn(st->lv, 5, &col);
    }
}

static void LayoutExtensionsDialog(HWND hwnd, ExtensionsState* st) {
    if (!st) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int cw = static_cast<int>(rc.right - rc.left);
    int ch = static_cast<int>(rc.bottom - rc.top);

    int pad  = S(12);
    int gap  = S(8);
    int topH = S(30);
    int detH = S(52);
    int btnH = S(34);
    int botH = S(22);

    int wAdd = MeasureButtonWidth(hwnd, T("ext.btn_add_short"), S(88));
    int editW = (std::max)(S(160), cw - pad * 2 - wAdd - gap);
    if (st->editRepo) MoveWindow(st->editRepo, pad, pad + S(1), editW, S(28), TRUE);
    if (st->btnAdd)   MoveWindow(st->btnAdd, pad + editW + gap, pad, wAdd, topH, TRUE);

    int lvY = pad * 2 + topH;
    int lvW = (std::max)(S(240), cw - pad * 2);
    int lvH = (std::max)(S(120), ch - lvY - pad * 4 - detH - btnH - botH);
    MoveWindow(st->lv, pad, lvY, lvW, lvH, TRUE);

    int col0 = S(170);
    int col1 = S(74);
    int col2 = S(74);
    int col3 = S(145);
    int col4 = S(185);
    int col5 = (std::max)(S(180), lvW - col0 - col1 - col2 - col3 - col4 - S(24));
    ListView_SetColumnWidth(st->lv, 0, col0);
    ListView_SetColumnWidth(st->lv, 1, col1);
    ListView_SetColumnWidth(st->lv, 2, col2);
    ListView_SetColumnWidth(st->lv, 3, col3);
    ListView_SetColumnWidth(st->lv, 4, col4);
    ListView_SetColumnWidth(st->lv, 5, col5);

    int detY = lvY + lvH + pad / 2;
    if (st->lblDetail) MoveWindow(st->lblDetail, pad, detY, lvW, detH, TRUE);

    int wInstall    = MeasureButtonWidth(hwnd, T("ext.btn_install"),   S(106));
    int wInstallAll = MeasureButtonWidth(hwnd, T("ext.install_all"),   S(145));
    int wToggle     = MeasureButtonWidth(hwnd, T("ext.btn_toggle"),    S(82));
    int wUninstall  = MeasureButtonWidth(hwnd, T("ext.btn_uninstall"), S(86));
    int wCheck      = MeasureButtonWidth(hwnd, T("ext.btn_check"),     S(115));
    int wClose      = MeasureButtonWidth(hwnd, T("app.close"),         S(76));

    int by = detY + detH + pad;
    int x = pad;
    MoveWindow(st->btnInstall,    x, by, wInstall,    btnH, TRUE); x += wInstall + gap;
    MoveWindow(st->btnInstallAll, x, by, wInstallAll, btnH, TRUE); x += wInstallAll + gap;
    MoveWindow(st->btnToggle,     x, by, wToggle,     btnH, TRUE); x += wToggle + gap;
    MoveWindow(st->btnUninstall,  x, by, wUninstall,  btnH, TRUE); x += wUninstall + gap;
    MoveWindow(st->btnCheck,      x, by, wCheck,      btnH, TRUE);

    int closeX = (std::max)(x + wCheck + gap, cw - pad - wClose);
    MoveWindow(st->btnClose, closeX, by, wClose, btnH, TRUE);

    int sy = by + btnH + pad;
    int progW = S(200);
    int progH = S(16);
    int lblW = (std::max)(S(120), cw - pad * 2 - progW - gap);
    MoveWindow(st->lblStatus, pad, sy + S(2), lblW, botH, TRUE);
    MoveWindow(st->progress, cw - pad - progW, sy + S(3), progW, progH, TRUE);
}

static void StartExtInstallWorker(HWND hwnd, ExtensionsState* st, const std::wstring& repoOrId) {
    if (!st || st->busy || repoOrId.empty()) return;
    st->busy = true;
    st->statusText = T("ext.installing");
    st->progressPct = 0;
    SetWindowTextW(st->lblStatus, st->statusText.c_str());
    SendMessageW(st->progress, PBM_SETPOS, 0, 0);
    UpdateExtensionsButtons(st);

    auto alive = st->alive;
    std::thread([hwnd, alive, repoOrId]() {
        std::wstring err;
        bool ok = InstallExtension(repoOrId, [hwnd, alive](int pct, const std::wstring& msg) {
            if (*alive) {
                auto* txt = new std::wstring(msg);
                PostMessageW(hwnd, WM_YOMI_PROGRESS, static_cast<WPARAM>(pct), reinterpret_cast<LPARAM>(txt));
            }
        }, err);
        if (*alive) {
            auto* res = new std::wstring(err);
            PostMessageW(hwnd, WM_EXT_INSTALL_DONE, ok ? 1 : 0, reinterpret_cast<LPARAM>(res));
        }
    }).detach();
}

static void StartExtInstallAllWorker(HWND hwnd, ExtensionsState* st) {
    if (!st || st->busy) return;
    st->busy = true;
    st->statusText = T("ext.installing");
    st->progressPct = 5;
    SetWindowTextW(st->lblStatus, st->statusText.c_str());
    SendMessageW(st->progress, PBM_SETPOS, 5, 0);
    UpdateExtensionsButtons(st);

    auto alive = st->alive;
    std::thread([hwnd, alive]() {
        std::wstring err;
        bool ok = InstallAllFromCatalog([hwnd, alive](int pct, const std::wstring& msg) {
            if (*alive) {
                auto* txt = new std::wstring(msg);
                PostMessageW(hwnd, WM_YOMI_PROGRESS, static_cast<WPARAM>(pct), reinterpret_cast<LPARAM>(txt));
            }
        }, err);
        if (*alive) {
            auto* res = new std::wstring(err);
            PostMessageW(hwnd, WM_EXT_INSTALL_DONE, ok ? 2 : 0, reinterpret_cast<LPARAM>(res));
        }
    }).detach();
}

static void StartExtAddWorker(HWND hwnd, ExtensionsState* st, const std::wstring& input) {
    if (!st || st->busy || input.empty()) return;
    st->busy = true;
    st->statusText = T("app.working");
    st->progressPct = 20;
    SetWindowTextW(st->lblStatus, st->statusText.c_str());
    SendMessageW(st->progress, PBM_SETPOS, 20, 0);
    UpdateExtensionsButtons(st);

    auto alive = st->alive;
    std::thread([hwnd, alive, input]() {
        std::wstring err;
        bool addedIndex = false;
        bool ok = AddRepoOrIndex(input, addedIndex, err);
        if (*alive) {
            auto* res = new std::wstring(err);
            WPARAM wp = ok ? (addedIndex ? 2 : 1) : 0;
            PostMessageW(hwnd, WM_EXT_ADD_DONE, wp, reinterpret_cast<LPARAM>(res));
        }
    }).detach();
}

static bool g_extCatalogRefreshed = false;

static bool NeedsCatalogAutoLoad(const std::vector<ExtensionInfo>& items) {
    if (wcsstr(GetCommandLineW(), L"--selftest") != nullptr) return false;
    if (!g_extCatalogRefreshed) return true;
    for (const auto& e : items) {
        if (!e.catalog.empty() || !e.latestVersion.empty()) return false;
    }
    return true;
}

static void StartExtCheckWorker(HWND hwnd, ExtensionsState* st, bool isAutoLoad = false) {
    if (!st || st->busy) return;
    st->busy = true;
    st->statusText = T(isAutoLoad ? "ext.loading_catalog" : "ext.checking");
    st->progressPct = 20;
    SetWindowTextW(st->lblStatus, st->statusText.c_str());
    SendMessageW(st->progress, PBM_SETPOS, 20, 0);
    UpdateExtensionsButtons(st);

    auto alive = st->alive;
    std::thread([hwnd, alive]() {
        std::wstring err;
        bool ok = RefreshExtensionCatalog(err);
        if (*alive) {
            auto* res = new std::wstring(err);
            PostMessageW(hwnd, WM_EXT_CHECK_DONE, ok ? 1 : 0, reinterpret_cast<LPARAM>(res));
        }
    }).detach();
}

static LRESULT CALLBACK ExtensionsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<ExtensionsState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
        case WM_CREATE: {
            st = new ExtensionsState();
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));

            st->editRepo      = CreateEdit(hwnd, ID_EXT_DLG_EDIT, L"", false, false);
            MakeRoundedInput(st->editRepo);
            SetWindowSubclass(st->editRepo, ExtDlgEditEnterSubclass, 56, 0);
            st->btnAdd        = CreateRow(hwnd, ID_EXT_BTN_ADD,         RowKind::Button, L"");
            st->lv            = CreateListView(hwnd, ID_LV_EXT, false);
            st->lblDetail     = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                                                0, 0, 100, 48, hwnd,
                                                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EXT_LBL_DETAIL)),
                                                AppInstance(), nullptr);
            st->btnInstall    = CreateRow(hwnd, ID_EXT_BTN_INSTALL,     RowKind::Button, L"", L"", true);
            st->btnInstallAll = CreateRow(hwnd, ID_EXT_BTN_INSTALL_ALL, RowKind::Button, L"");
            st->btnToggle     = CreateRow(hwnd, ID_EXT_BTN_TOGGLE,      RowKind::Button, L"");
            st->btnUninstall  = CreateRow(hwnd, ID_EXT_BTN_UNINSTALL,   RowKind::Button, L"");
            st->btnCheck      = CreateRow(hwnd, ID_EXT_BTN_CHECK,       RowKind::Button, L"");
            st->btnClose      = CreateRow(hwnd, ID_EXT_BTN_CLOSE,       RowKind::Button, L"");
            st->lblStatus     = CreateLabel(hwnd, ID_EXT_STATUS, T("app.ready"), Th().fontSmall);
            st->progress      = CreateWindowExW(
                0, PROGRESS_CLASSW, L"", WS_CHILD | WS_VISIBLE,
                0, 0, 100, 16, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EXT_PROGRESS)),
                AppInstance(), nullptr);
            SendMessageW(st->progress, PBM_SETRANGE32, 0, 100);
            SendMessageW(st->progress, PBM_SETPOS, 0, 0);

            InitExtensionsColumns(st);
            RefreshExtensionsTheme(hwnd, st);
            PopulateExtensionsList(st);
            LayoutExtensionsDialog(hwnd, st);
            if (NeedsCatalogAutoLoad(st->items)) {
                StartExtCheckWorker(hwnd, st, true);
            }
            return 0;
        }
        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = S(860);
            mmi->ptMinTrackSize.y = S(480);
            return 0;
        }
        case WM_SIZE:
            LayoutExtensionsDialog(hwnd, st);
            return 0;
        case WM_YOMI_THEME:
            RefreshExtensionsTheme(hwnd, st);
            PopulateExtensionsList(st);
            LayoutExtensionsDialog(hwnd, st);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        case WM_YOMI_GAMES:
            PopulateExtensionsList(st);
            return 0;
        case WM_YOMI_PROGRESS: {
            auto* msgPtr = reinterpret_cast<std::wstring*>(lParam);
            std::wstring text = msgPtr ? *msgPtr : L"";
            delete msgPtr;
            if (!st) return 0;
            st->progressPct = (std::max)(0, (std::min)(100, static_cast<int>(wParam)));
            SendMessageW(st->progress, PBM_SETPOS, static_cast<WPARAM>(st->progressPct), 0);
            if (!text.empty()) {
                st->statusText = text;
                SetWindowTextW(st->lblStatus, st->statusText.c_str());
            }
            return 0;
        }
        case WM_EXT_INSTALL_DONE: {
            auto* errPtr = reinterpret_cast<std::wstring*>(lParam);
            std::wstring err = errPtr ? *errPtr : L"";
            delete errPtr;
            if (!st) return 0;
            st->busy = false;
            if (wParam) {
                ReloadGames();
                PopulateExtensionsList(st);
                st->statusText = T(wParam == 2 ? "ext.install_all_ok" : "ext.install_ok");
                st->progressPct = 100;
                SetWindowTextW(st->lblStatus, st->statusText.c_str());
                SendMessageW(st->progress, PBM_SETPOS, 100, 0);
            } else {
                LOGE(L"InstallExtension failed: %ls", err.c_str());
                st->statusText = err.empty() ? T("err.unknown") : err;
                SetWindowTextW(st->lblStatus, st->statusText.c_str());
                SendMessageW(st->progress, PBM_SETPOS, 0, 0);
                UpdateExtensionsButtons(st);
                Msg(hwnd, st->statusText, MB_OK | MB_ICONERROR);
            }
            return 0;
        }
        case WM_EXT_ADD_DONE: {
            auto* errPtr = reinterpret_cast<std::wstring*>(lParam);
            std::wstring err = errPtr ? *errPtr : L"";
            delete errPtr;
            if (!st) return 0;
            st->busy = false;
            if (wParam) {
                if (st->editRepo) SetWindowTextW(st->editRepo, L"");
                SaveConfig();
                ReloadGames();
                PopulateExtensionsList(st);
                st->statusText = T(wParam == 2 ? "ext.index_added" : "ext.added");
                st->progressPct = 100;
                SetWindowTextW(st->lblStatus, st->statusText.c_str());
                SendMessageW(st->progress, PBM_SETPOS, 100, 0);
            } else {
                LOGE(L"AddRepoOrIndex failed: %ls", err.c_str());
                st->statusText = err.empty() ? T("err.invalid_name") : err;
                SetWindowTextW(st->lblStatus, st->statusText.c_str());
                SendMessageW(st->progress, PBM_SETPOS, 0, 0);
                UpdateExtensionsButtons(st);
                Msg(hwnd, st->statusText, MB_OK | MB_ICONERROR);
            }
            return 0;
        }
        case WM_EXT_CHECK_DONE: {
            auto* errPtr = reinterpret_cast<std::wstring*>(lParam);
            std::wstring err = errPtr ? *errPtr : L"";
            delete errPtr;
            if (!st) return 0;
            st->busy = false;
            if (wParam) {
                g_extCatalogRefreshed = true;
            }
            PopulateExtensionsList(st);
            if (wParam) {
                st->statusText = T("ext.check_done");
                SetWindowTextW(st->lblStatus, st->statusText.c_str());
                SendMessageW(st->progress, PBM_SETPOS, 100, 0);
            } else {
                LOGE(L"RefreshExtensionCatalog failed: %ls", err.c_str());
                st->statusText = err.empty() ? T("err.network") : err;
                SetWindowTextW(st->lblStatus, st->statusText.c_str());
                SendMessageW(st->progress, PBM_SETPOS, 0, 0);
                Msg(hwnd, st->statusText, MB_OK | MB_ICONERROR);
            }
            return 0;
        }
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
        case WM_NOTIFY: {
            if (!st) break;
            auto* nm = reinterpret_cast<LPNMHDR>(lParam);
            if (nm && nm->idFrom == ID_LV_EXT) {
                if (nm->code == LVN_ITEMCHANGED) {
                    UpdateExtensionsButtons(st);
                    return 0;
                }
                if (nm->code == NM_DBLCLK && !st->busy) {
                    int idx = SelectedExtIndex(st);
                    if (idx >= 0) {
                        const auto& e = st->items[idx];
                        if (!e.installed || e.updateAvailable) {
                            StartExtInstallWorker(hwnd, st, e.repo.empty() ? e.id : e.repo);
                        } else {
                            SendMessageW(hwnd, WM_COMMAND, ID_EXT_BTN_TOGGLE, 0);
                        }
                    }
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
                case ID_EXT_BTN_INSTALL: {
                    int idx = SelectedExtIndex(st);
                    if (idx >= 0 && !st->busy) {
                        const auto& e = st->items[idx];
                        StartExtInstallWorker(hwnd, st, e.repo.empty() ? e.id : e.repo);
                    }
                    return 0;
                }
                case ID_EXT_BTN_INSTALL_ALL:
                    StartExtInstallAllWorker(hwnd, st);
                    return 0;
                case ID_EXT_BTN_TOGGLE: {
                    int idx = SelectedExtIndex(st);
                    if (idx >= 0 && !st->busy && st->items[idx].installed) {
                        std::wstring err;
                        if (SetExtensionEnabled(st->items[idx].id, !st->items[idx].enabled, err)) {
                            ReloadGames();
                            PopulateExtensionsList(st);
                        } else {
                            LOGE(L"SetExtensionEnabled failed: %ls", err.c_str());
                            Msg(hwnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
                        }
                    }
                    return 0;
                }
                case ID_EXT_BTN_UNINSTALL: {
                    int idx = SelectedExtIndex(st);
                    if (idx >= 0 && !st->busy && st->items[idx].installed) {
                        if (Msg(hwnd, T("ext.uninstall_confirm"), MB_YESNO | MB_ICONWARNING) == IDYES) {
                            std::wstring err;
                            if (UninstallExtension(st->items[idx].id, err)) {
                                ReloadGames();
                                PopulateExtensionsList(st);
                            } else {
                                LOGE(L"UninstallExtension failed: %ls", err.c_str());
                                Msg(hwnd, err.empty() ? T("err.unknown") : err, MB_OK | MB_ICONERROR);
                            }
                        }
                    }
                    return 0;
                }
                case ID_EXT_BTN_ADD: {
                    if (st->busy) return 0;
                    std::wstring repo;
                    if (st->editRepo) {
                        int n = GetWindowTextLengthW(st->editRepo);
                        repo.resize(n, L'\0');
                        if (n > 0) GetWindowTextW(st->editRepo, &repo[0], n + 1);
                        repo = TrimWS(repo);
                    }
                    if (repo.empty()) {
                        if (!InputBox(hwnd, T("ext.add_repo"), T("ext.add_repo_prompt"), repo)) return 0;
                        repo = TrimWS(repo);
                    }
                    if (!repo.empty()) {
                        StartExtAddWorker(hwnd, st, repo);
                    }
                    return 0;
                }
                case ID_EXT_BTN_CHECK:
                    StartExtCheckWorker(hwnd, st);
                    return 0;
                case ID_EXT_BTN_CLOSE:
                case IDCANCEL:
                    DestroyWindow(hwnd);
                    return 0;
                default:
                    break;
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
                if (st->imgList) {
                    ImageList_Destroy(st->imgList);
                    st->imgList = nullptr;
                }
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                delete st;
            }
            g_extWnd = nullptr;
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

// ============================================================================
// Public API (ui.h)
// ============================================================================

void RegisterPageClasses(HINSTANCE hi) {
    g_hInst = hi ? hi : GetModuleHandleW(nullptr);
    RegisterGamePageClass(g_hInst);
    RegisterSearchPageClass(g_hInst);

    HICON appIcon = LoadIconW(g_hInst, MAKEINTRESOURCEW(1));
    if (!appIcon) appIcon = LoadIconW(nullptr, IDI_APPLICATION);
    HCURSOR arrow = LoadCursorW(nullptr, IDC_ARROW);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.hInstance = g_hInst;
    wc.hCursor = arrow;
    wc.hbrBackground = nullptr;

    wc.lpfnWndProc = SettingsWndProc;
    wc.lpszClassName = kSettingsClass;
    RegisterClassExW(&wc);

    wc.lpfnWndProc = FpsCardWndProc;
    wc.lpszClassName = kFpsCardClass;
    RegisterClassExW(&wc);

    wc.lpfnWndProc = ExtAddCardWndProc;
    wc.lpszClassName = kExtAddCardClass;
    RegisterClassExW(&wc);

    wc.lpfnWndProc = ExtIndexCardWndProc;
    wc.lpszClassName = kExtIndexCardClass;
    RegisterClassExW(&wc);

    wc.lpfnWndProc = SrcCardWndProc;
    wc.lpszClassName = kSrcCardClass;
    RegisterClassExW(&wc);

    wc.hIcon = appIcon;
    wc.hIconSm = appIcon;
    wc.lpfnWndProc = LogViewerWndProc;
    wc.lpszClassName = kLogViewerClass;
    RegisterClassExW(&wc);

    wc.lpfnWndProc = ProjectsWndProc;
    wc.lpszClassName = kProjectsClass;
    RegisterClassExW(&wc);

    wc.lpfnWndProc = ExtensionsWndProc;
    wc.lpszClassName = kExtensionsClass;
    RegisterClassExW(&wc);
}

HWND CreateSettingsPage(HWND parent) {
    return CreateWindowExW(
        0, kSettingsClass, L"",
        WS_CHILD | WS_CLIPCHILDREN | WS_VSCROLL,
        0, 0, 100, 100,
        parent, nullptr, AppInstance(), nullptr);
}

void ShowLogViewer(HWND owner) {
    if (g_logWnd && IsWindow(g_logWnd)) {
        if (IsIconic(g_logWnd)) ShowWindow(g_logWnd, SW_RESTORE);
        ShowWindow(g_logWnd, SW_SHOW);
        SetForegroundWindow(g_logWnd);
        auto* st = reinterpret_cast<LogViewerState*>(GetWindowLongPtrW(g_logWnd, GWLP_USERDATA));
        RefreshLogContents(st);
        return;
    }

    g_logWnd = CreateWindowExW(
        0, kLogViewerClass, T("log.title"),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, S(860), S(560),
        owner, nullptr, AppInstance(), nullptr);
    if (g_logWnd) {
        CenterWindowOverOwner(g_logWnd, owner);
        ShowWindow(g_logWnd, SW_SHOW);
        UpdateWindow(g_logWnd);
        auto* st = reinterpret_cast<LogViewerState*>(GetWindowLongPtrW(g_logWnd, GWLP_USERDATA));
        if (st && st->edit) {
            int len = GetWindowTextLengthW(st->edit);
            SendMessageW(st->edit, EM_SETSEL, len, len);
            SendMessageW(st->edit, EM_SCROLLCARET, 0, 0);
            SendMessageW(st->edit, WM_VSCROLL, SB_BOTTOM, 0);
        }
    }
}

void ShowProjectsDialog(HWND owner) {
    if (g_projWnd && IsWindow(g_projWnd)) {
        if (IsIconic(g_projWnd)) ShowWindow(g_projWnd, SW_RESTORE);
        ShowWindow(g_projWnd, SW_SHOW);
        SetForegroundWindow(g_projWnd);
        return;
    }

    g_projWnd = CreateWindowExW(
        0, kProjectsClass, T("projects.title"),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, S(960), S(600),
        owner, nullptr, AppInstance(), nullptr);
    if (g_projWnd) {
        CenterWindowOverOwner(g_projWnd, owner);
        ShowWindow(g_projWnd, SW_SHOW);
        UpdateWindow(g_projWnd);
    }
}

void ShowExtensionsDialog(HWND owner) {
    if (g_extWnd && IsWindow(g_extWnd)) {
        if (IsIconic(g_extWnd)) ShowWindow(g_extWnd, SW_RESTORE);
        ShowWindow(g_extWnd, SW_SHOW);
        SetForegroundWindow(g_extWnd);
        auto* st = reinterpret_cast<ExtensionsState*>(GetWindowLongPtrW(g_extWnd, GWLP_USERDATA));
        if (st && !st->busy && NeedsCatalogAutoLoad(st->items)) {
            StartExtCheckWorker(g_extWnd, st, true);
        }
        return;
    }

    g_extWnd = CreateWindowExW(
        0, kExtensionsClass, T("ext.title"),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, S(940), S(580),
        owner, nullptr, AppInstance(), nullptr);
    if (g_extWnd) {
        CenterWindowOverOwner(g_extWnd, owner);
        ShowWindow(g_extWnd, SW_SHOW);
        UpdateWindow(g_extWnd);
    }
}

} // namespace yomi
