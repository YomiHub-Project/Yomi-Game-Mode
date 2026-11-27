// Yomi-Game Mod Launcher - Settings page (Aniyomi/Mangayomi/Nekoyomi style), Log Viewer, Projects Dialog.
// Owner: Antigravity (ui_settings.cpp)
#include "ui.h"
#include <algorithm>
#include <cstring>
#include <cwchar>

namespace yomi {

extern void RegisterGamePageClass(HINSTANCE hi);

namespace {

HINSTANCE g_hInst = nullptr;
HWND      g_logWnd = nullptr;
HWND      g_projWnd = nullptr;

constexpr wchar_t kSettingsClass[] = L"YomiSettingsPage";
constexpr wchar_t kLogViewerClass[] = L"YomiLogViewer";
constexpr wchar_t kProjectsClass[]  = L"YomiProjectsDialog";

enum SettingsControlId {
    ID_HDR_GENERAL = 1001,
    ID_SET_LANG,
    ID_SET_THEME,
    ID_SET_CONFIRM_DELETE,
    ID_SET_DATA_DIR,
    ID_SET_MODE,

    ID_HDR_ABOUT,
    ID_ABOUT_VERSION,
    ID_ABOUT_CHECK_START,
    ID_ABOUT_CHECK_NOW,
    ID_ABOUT_PROJECTS,
    ID_ABOUT_REPORT_BUG,
    ID_ABOUT_ENABLE_LOG,
    ID_ABOUT_VIEW_LOG,
    ID_ABOUT_SHARE_LOG,
    ID_ABOUT_REPO,
    ID_ABOUT_LICENSE,

    ID_SHARE_COPY = 1101,
    ID_SHARE_EXPORT,
    ID_SHARE_FOLDER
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

// ============================================================================
// Settings Page (YomiSettingsPage)
// ============================================================================

struct SettingsState {
    VStack stack;
    HWND hdrGeneral     = nullptr;
    HWND rLang          = nullptr;
    HWND rTheme         = nullptr;
    HWND rConfirmDelete = nullptr;
    HWND rDataDir       = nullptr;
    HWND rMode          = nullptr;

    HWND hdrAbout       = nullptr;
    HWND rVersion       = nullptr;
    HWND rCheckStart    = nullptr;
    HWND rCheckNow      = nullptr;
    HWND rProjects      = nullptr;
    HWND rReportBug     = nullptr;
    HWND rEnableLog     = nullptr;
    HWND rViewLog       = nullptr;
    HWND rShareLog      = nullptr;
    HWND rRepo          = nullptr;
    HWND rLicense       = nullptr;
};

static const wchar_t* ThemeValueText() {
    switch (Cfg().theme) {
        case 1:  return T("settings.theme_light");
        case 2:  return T("settings.theme_dark");
        default: return T("settings.theme_system");
    }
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

    SetRowTitle(st->hdrAbout, T("about.header"));

    SetRowTitle(st->rVersion, T("about.version"));
    SetRowSubtitle(st->rVersion, OsDescription());
    SetRowValue(st->rVersion, YOMI_VERSION);

    SetRowTitle(st->rCheckStart, T("about.check_start"));
    SetRowSubtitle(st->rCheckStart, T("about.check_start_sub"));
    SetRowToggle(st->rCheckStart, Cfg().checkUpdateOnStart);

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

    st->stack.Add(st->hdrAbout,       hHeader, gap);
    st->stack.Add(st->rVersion,       hValue,  gap);
    st->stack.Add(st->rCheckStart,    hToggle, gap);
    st->stack.Add(st->rCheckNow,      hAction, gap);
    st->stack.Add(st->rProjects,      hAction, gap);
    st->stack.Add(st->rReportBug,     hAction, gap);
    st->stack.Add(st->rEnableLog,     hToggle, gap);
    st->stack.Add(st->rViewLog,       hAction, gap);
    st->stack.Add(st->rShareLog,      hAction, gap);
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

            st->hdrAbout       = CreateRow(hwnd, ID_HDR_ABOUT,          RowKind::Header, L"");
            st->rVersion       = CreateRow(hwnd, ID_ABOUT_VERSION,      RowKind::Value,  L"");
            st->rCheckStart    = CreateRow(hwnd, ID_ABOUT_CHECK_START,  RowKind::Toggle, L"");
            st->rCheckNow      = CreateRow(hwnd, ID_ABOUT_CHECK_NOW,    RowKind::Action, L"");
            st->rProjects      = CreateRow(hwnd, ID_ABOUT_PROJECTS,     RowKind::Action, L"");
            st->rReportBug     = CreateRow(hwnd, ID_ABOUT_REPORT_BUG,   RowKind::Action, L"");
            st->rEnableLog     = CreateRow(hwnd, ID_ABOUT_ENABLE_LOG,   RowKind::Toggle, L"");
            st->rViewLog       = CreateRow(hwnd, ID_ABOUT_VIEW_LOG,     RowKind::Action, L"");
            st->rShareLog      = CreateRow(hwnd, ID_ABOUT_SHARE_LOG,    RowKind::Action, L"");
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
                case ID_ABOUT_CHECK_START:
                    Cfg().checkUpdateOnStart = GetRowToggle(st->rCheckStart);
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
                case ID_ABOUT_REPO:
                    OpenUrl(YOMI_REPO_URL);
                    return 0;
                default:
                    break;
            }
            break;
        }
        case WM_DESTROY:
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            delete st;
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
            SendMessageW(st->edit, EM_SETLIMITTEXT, 0, 0);

            st->btnRefresh = CreateRow(hwnd, ID_LOG_REFRESH, RowKind::Button, L"");
            st->btnCopy    = CreateRow(hwnd, ID_LOG_COPY,    RowKind::Button, L"");
            st->btnClear   = CreateRow(hwnd, ID_LOG_CLEAR,   RowKind::Button, L"");
            st->btnExport  = CreateRow(hwnd, ID_LOG_EXPORT,  RowKind::Button, L"");
            st->btnFolder  = CreateRow(hwnd, ID_LOG_FOLDER,  RowKind::Button, L"");
            st->btnClose   = CreateRow(hwnd, ID_LOG_CLOSE,   RowKind::Button, L"", L"", true);

            RebuildLogFont(st);
            RefreshLogLabels(hwnd, st);
            RefreshLogContents(st);
            LayoutLogViewer(hwnd, st);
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

struct ProjectEntry {
    const wchar_t* group;
    const wchar_t* slug;
};

static const ProjectEntry kProjects[] = {
    // Genshin Impact (7)
    { L"Genshin Impact", L"SilentNightSound/GI-Model-Importer" },
    { L"Genshin Impact", L"SpectrumQT/GIMI-TEST" },
    { L"Genshin Impact", L"SpectrumQT/GI-FPS-Unlocker-Package" },
    { L"Genshin Impact", L"traveling-lumine/genshin_mod_manager" },
    { L"Genshin Impact", L"leotorrez/GI-Model-Importer-Assets" },
    { L"Genshin Impact", L"leotorrez/GI-Model-Importer" },
    { L"Genshin Impact", L"SilentNightSound/GIMI-Package" },
    // Honkai Impact 3rd (3)
    { L"Honkai Impact 3rd", L"SilentNightSound/HI-Model-Importer" },
    { L"Honkai Impact 3rd", L"BuIlDaLiBlE/BetterHI3Launcher" },
    { L"Honkai Impact 3rd", L"leotorrez/HIMI-Package" },
    // Honkai: Star Rail (4)
    { L"Honkai: Star Rail", L"SilentNightSound/SR-Model-Importer" },
    { L"Honkai: Star Rail", L"ReZeroE/StarRail" },
    { L"Honkai: Star Rail", L"Sycamore0/SRStudio" },
    { L"Honkai: Star Rail", L"SpectrumQT/SRMI-Package" },
    // Wuthering Waves (3)
    { L"Wuthering Waves", L"SpectrumQT/WWMI-Package" },
    { L"Wuthering Waves", L"JiuYue-sky/dsh-ww-auto-model-extractor" },
    { L"Wuthering Waves", L"FateRiddle/wuwa-mod" },
    // Zenless Zone Zero (4)
    { L"Zenless Zone Zero", L"leotorrez/ZZ-Model-Importer" },
    { L"Zenless Zone Zero", L"Tian-W001/PeakyModManager_v3" },
    { L"Zenless Zone Zero", L"leotorrez/ZZ-Model-Importer-Assets" },
    // Arknights: Endfield (5)
    { L"Arknights: Endfield", L"uyujkk/EndfieldBridge" },
    { L"Arknights: Endfield", L"SpectrumQT/EFMI-Tools" },
    { L"Arknights: Endfield", L"wakka810/3dmigoto-arknights-endfield" },
    { L"Arknights: Endfield", L"jing-hy/EndfieldModController" },
    { L"Arknights: Endfield", L"SpectrumQT/EFMI-Package" },
    // Tower of Fantasy (3)
    { L"Tower of Fantasy", L"tadeoabbruzzese/TowerOfFantasy-Project" },
    { L"Tower of Fantasy", L"Julienraptor01/OLD-ToF-Input-Patcher" },
    // Launcher & Mod Managers (8)
    { L"Launcher & Mod Managers", L"uyujkk/Integrated_Mod_Manager" },
    { L"Launcher & Mod Managers", L"jpbhatt21/integrated-mod-manager" },
    { L"Launcher & Mod Managers", L"SpectrumQT/XXMI-Launcher" },
    { L"Launcher & Mod Managers", L"SpectrumQT/XXMI-Installer" },
    { L"Launcher & Mod Managers", L"SpectrumQT/XXMI-Libs-Package" },
    { L"Launcher & Mod Managers", L"Nexus-Mods/NexusMods.App" },
    { L"Launcher & Mod Managers", L"SilvVF/HoyoModManagerGo" },
    { L"Launcher & Mod Managers", L"bo3b/3Dmigoto" },
    // Settings UX & Libraries (4)
    { L"Settings UX & Libraries", L"aniyomiorg/aniyomi" },
    { L"Settings UX & Libraries", L"kodjodevf/mangayomi" },
    { L"Settings UX & Libraries", L"Seguaz/Nekoyomi" },
    { L"Settings UX & Libraries", L"richgel999/miniz" }
};

struct ProjectsState {
    HWND lv       = nullptr;
    HWND btnOpen  = nullptr;
    HWND btnClose = nullptr;
};

static std::wstring ProjectUrl(size_t index) {
    return std::wstring(L"https://github.com/") + kProjects[index].slug;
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

static void PopulateProjectsList(ProjectsState* st) {
    if (!st || !st->lv) return;

    LVCOLUMNW col{};
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    col.cx = S(180);
    col.pszText = const_cast<LPWSTR>(T("projects.col_group"));
    col.iSubItem = 0;
    ListView_InsertColumn(st->lv, 0, &col);

    col.cx = S(280);
    col.pszText = const_cast<LPWSTR>(T("projects.col_name"));
    col.iSubItem = 1;
    ListView_InsertColumn(st->lv, 1, &col);

    col.cx = S(340);
    col.pszText = const_cast<LPWSTR>(T("projects.col_url"));
    col.iSubItem = 2;
    ListView_InsertColumn(st->lv, 2, &col);

    const size_t count = sizeof(kProjects) / sizeof(kProjects[0]);
    for (size_t i = 0; i < count; ++i) {
        std::wstring url = ProjectUrl(i);
        LVITEMW lvi{};
        lvi.mask = LVIF_TEXT | LVIF_PARAM;
        lvi.iItem = static_cast<int>(i);
        lvi.pszText = const_cast<LPWSTR>(kProjects[i].group);
        lvi.lParam = static_cast<LPARAM>(i);
        int row = ListView_InsertItem(st->lv, &lvi);
        if (row >= 0) {
            ListView_SetItemText(st->lv, row, 1, const_cast<LPWSTR>(kProjects[i].slug));
            ListView_SetItemText(st->lv, row, 2, const_cast<LPWSTR>(url.c_str()));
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

    int col0 = S(180);
    int col1 = S(280);
    int col2 = (std::max)(S(220), lvW - col0 - col1 - S(24));
    ListView_SetColumnWidth(st->lv, 0, col0);
    ListView_SetColumnWidth(st->lv, 1, col1);
    ListView_SetColumnWidth(st->lv, 2, col2);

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

            PopulateProjectsList(st);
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

} // namespace

// ============================================================================
// Public API (ui.h)
// ============================================================================

void RegisterPageClasses(HINSTANCE hi) {
    g_hInst = hi ? hi : GetModuleHandleW(nullptr);
    RegisterGamePageClass(g_hInst);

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

    wc.hIcon = appIcon;
    wc.hIconSm = appIcon;
    wc.lpfnWndProc = LogViewerWndProc;
    wc.lpszClassName = kLogViewerClass;
    RegisterClassExW(&wc);

    wc.lpfnWndProc = ProjectsWndProc;
    wc.lpszClassName = kProjectsClass;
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
        CW_USEDEFAULT, CW_USEDEFAULT, S(860), S(560),
        owner, nullptr, AppInstance(), nullptr);
    if (g_projWnd) {
        CenterWindowOverOwner(g_projWnd, owner);
        ShowWindow(g_projWnd, SW_SHOW);
        UpdateWindow(g_projWnd);
    }
}

} // namespace yomi
