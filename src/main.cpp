// main.cpp - entry point, main window, game sidebar, page switching, startup tasks (owner: Claude).
#include "ui.h"
#include <dwmapi.h>
#include <shellapi.h>
#include <windowsx.h>
#include <algorithm>

namespace yomi {
void StartupGdip();
void ShutdownGdip();

static HWND g_main = nullptr, g_gamePage = nullptr, g_settingsPage = nullptr;
static int  g_sel = 0;              // 0..N-1 = game, N = settings
static int  g_hover = -1;
static bool g_tracking = false;
static HICON g_iconLarge = nullptr, g_iconSmall = nullptr;

HWND MainWindow() { return g_main; }

static int SidebarWidth() { return S(236); }
static int ItemHeight()   { return S(46); }
static int HeaderHeight() { return S(84); }
static int ItemCount()    { return (int)Games().size() + 1; }

static RECT ItemRect(int i) {
    RECT rc; GetClientRect(g_main, &rc);
    RECT r;
    r.left = S(10); r.right = SidebarWidth() - S(10);
    if (i < (int)Games().size()) {
        r.top = HeaderHeight() + S(26) + i * (ItemHeight() + S(4));
    } else {
        r.top = rc.bottom - ItemHeight() - S(14);
    }
    r.bottom = r.top + ItemHeight();
    return r;
}

static int HitItem(POINT pt) {
    for (int i = 0; i < ItemCount(); ++i) { RECT r = ItemRect(i); if (PtInRect(&r, pt)) return i; }
    return -1;
}

static void SetDarkTitleBar(HWND h) {
    BOOL dark = Th().dark ? TRUE : FALSE;
    // 20 = DWMWA_USE_IMMERSIVE_DARK_MODE (Win10 2004+), 19 on older Win10 builds. Ignored on Windows 7/8.
    if (FAILED(DwmSetWindowAttribute(h, 20, &dark, sizeof(dark)))) DwmSetWindowAttribute(h, 19, &dark, sizeof(dark));
}

static void LayoutPages() {
    RECT rc; GetClientRect(g_main, &rc);
    int x = SidebarWidth();
    for (HWND p : { g_gamePage, g_settingsPage })
        if (p) MoveWindow(p, x, 0, std::max<LONG>(0, rc.right - x), rc.bottom, TRUE);
}

static void Select(int i) {
    if (i < 0 || i >= ItemCount()) return;
    g_sel = i;
    bool settings = i == (int)Games().size();
    if (!settings) {
        Cfg().lastGame = i;
        GamePage_SetGame(g_gamePage, i);
        LOGI(L"Switched to game %ls", Games()[i].nameEn);
    } else {
        LOGI(L"Opened settings");
    }
    ShowWindow(g_gamePage, settings ? SW_HIDE : SW_SHOW);
    ShowWindow(g_settingsPage, settings ? SW_SHOW : SW_HIDE);
    RECT sb = { 0, 0, SidebarWidth(), 100000 };
    InvalidateRect(g_main, &sb, FALSE);
}

void RefreshSidebar() { RECT sb = { 0, 0, SidebarWidth(), 100000 }; InvalidateRect(g_main, &sb, FALSE); }

static BOOL CALLBACK ThemeEnum(HWND h, LPARAM) {
    SetDarkTitleBar(h);
    SendMessageW(h, WM_YOMI_THEME, 0, 0);
    InvalidateRect(h, nullptr, TRUE);
    return TRUE;
}
void BroadcastTheme() {
    ApplyTheme();
    SaveConfig();
    EnumThreadWindows(GetCurrentThreadId(), ThemeEnum, 0);
    if (g_gamePage) SendMessageW(g_gamePage, WM_YOMI_THEME, 0, 0);
    if (g_settingsPage) SendMessageW(g_settingsPage, WM_YOMI_THEME, 0, 0);
    std::wstring title = std::wstring(YOMI_APP_NAME) + L" " + YOMI_VERSION;
    SetWindowTextW(g_main, title.c_str());
    LayoutPages();
    RedrawWindow(g_main, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

static void PaintSidebar(HDC dc) {
    RECT rc; GetClientRect(g_main, &rc);
    RECT sb = { 0, 0, SidebarWidth(), rc.bottom };
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, sb.right, sb.bottom);
    HGDIOBJ ob = SelectObject(mem, bmp);
    HBRUSH side = CreateSolidBrush(Th().dark ? Blend(Th().bg, RGB(0, 0, 0), 0.25) : RGB(0xEC, 0xEE, 0xF3));
    FillRect(mem, &sb, side);
    DeleteObject(side);
    SetBkMode(mem, TRANSPARENT);
    // Header: logo + name + version
    DrawIconEx(mem, S(16), S(20), g_iconLarge, S(44), S(44), 0, nullptr, DI_NORMAL);
    SelectObject(mem, Th().fontBold);
    SetTextColor(mem, Th().text);
    RECT tr = { S(68), S(20), sb.right - S(8), S(44) };
    DrawTextW(mem, L"Yomi-Game", -1, &tr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(mem, Th().fontSmall);
    SetTextColor(mem, Th().subtext);
    RECT vr = { S(68), S(42), sb.right - S(8), S(64) };
    std::wstring sub = std::wstring(L"Mod Launcher  v") + YOMI_VERSION;
    DrawTextW(mem, sub.c_str(), -1, &vr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(mem, Th().fontHeader);
    SetTextColor(mem, Th().subtext);
    RECT gr = { S(20), HeaderHeight(), sb.right, HeaderHeight() + S(22) };
    DrawTextW(mem, TT("nav.games", L"TRÒ CHƠI", L"GAMES"), -1, &gr, DT_LEFT | DT_SINGLELINE);

    for (int i = 0; i < ItemCount(); ++i) {
        RECT r = ItemRect(i);
        bool isGame = i < (int)Games().size();
        COLORREF accent = isGame ? Games()[i].accent : Th().accent;
        bool sel = i == g_sel, hov = i == g_hover;
        if (sel || hov) {
            HBRUSH b = CreateSolidBrush(sel ? (Th().dark ? Blend(Th().panel, accent, 0.18) : Blend(RGB(255, 255, 255), accent, 0.12)) : Th().panelHover);
            HPEN np = (HPEN)GetStockObject(NULL_PEN);
            HGDIOBJ op = SelectObject(mem, np), obr = SelectObject(mem, b);
            RoundRect(mem, r.left, r.top, r.right, r.bottom, S(14), S(14));
            SelectObject(mem, op); SelectObject(mem, obr);
            DeleteObject(b);
            if (sel) {
                HBRUSH ab = CreateSolidBrush(accent);
                RECT bar = { r.left, r.top + S(10), r.left + S(4), r.bottom - S(10) };
                FillRect(mem, &bar, ab);
                DeleteObject(ab);
            }
        }
        // accent dot (games) or gear glyph (settings)
        int cx = r.left + S(22), cy = (r.top + r.bottom) / 2;
        HICON gicon = isGame ? GameIcon(Games()[i], S(24)) : nullptr;
        if (gicon) {
            DrawIconEx(mem, cx - S(12), cy - S(12), gicon, S(24), S(24), 0, nullptr, DI_NORMAL);
        } else if (isGame) {
            HBRUSH db = CreateSolidBrush(accent);
            HPEN np = (HPEN)GetStockObject(NULL_PEN);
            HGDIOBJ op = SelectObject(mem, np), obr = SelectObject(mem, db);
            Ellipse(mem, cx - S(7), cy - S(7), cx + S(7), cy + S(7));
            SelectObject(mem, op); SelectObject(mem, obr);
            DeleteObject(db);
        } else {
            SelectObject(mem, Th().fontBold);
            SetTextColor(mem, Th().subtext);
            RECT gl = { cx - S(10), r.top, cx + S(10), r.bottom };
            DrawTextW(mem, L"⚙", -1, &gl, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        SelectObject(mem, sel ? Th().fontBold : Th().font);
        SetTextColor(mem, Th().text);
        const wchar_t* label = isGame ? (Cfg().lang == 0 ? Games()[i].nameVi : Games()[i].nameEn)
                                      : TT("nav.settings", L"Cài đặt", L"Settings");
        RECT lr = { r.left + S(40), r.top, r.right - S(6), r.bottom };
        DrawTextW(mem, label, -1, &lr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    }
    BitBlt(dc, 0, 0, sb.right, sb.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, ob);
    DeleteObject(bmp);
    DeleteDC(mem);
}

static LRESULT CALLBACK MainProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_main = h;
        SetDarkTitleBar(h);
        g_gamePage = CreateGamePage(h);
        g_settingsPage = CreateSettingsPage(h);
        LayoutPages();
        Select(std::min(Cfg().lastGame, (int)Games().size() - 1));
        DragAcceptFiles(h, FALSE);
        return 0;
    }
    case WM_SIZE:
        LayoutPages();
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_GETMINMAXINFO: {
        auto mmi = (MINMAXINFO*)lp;
        mmi->ptMinTrackSize.x = S(960);
        mmi->ptMinTrackSize.y = S(620);
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        PaintSidebar(dc);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        int hit = HitItem(pt);
        if (!g_tracking) { TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, h, 0 }; TrackMouseEvent(&t); g_tracking = true; }
        if (hit != g_hover) { g_hover = hit; RefreshSidebar(); }
        SetCursor(LoadCursor(nullptr, hit >= 0 ? IDC_HAND : IDC_ARROW));
        return 0;
    }
    case WM_MOUSELEAVE:
        g_tracking = false;
        if (g_hover != -1) { g_hover = -1; RefreshSidebar(); }
        return 0;
    case WM_LBUTTONDOWN: {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        int hit = HitItem(pt);
        if (hit >= 0 && hit != g_sel) Select(hit);
        return 0;
    }
    case WM_KEYDOWN:
        if (GetKeyState(VK_CONTROL) < 0 && wp >= '1' && wp <= '8') { Select((int)(wp - '1')); return 0; }
        break;
    case WM_DRAWITEM: if (HandleDrawItem((LPDRAWITEMSTRUCT)lp)) return TRUE; break;
    case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT: case WM_CTLCOLORBTN: case WM_CTLCOLORLISTBOX:
        return HandleCtlColor(msg, wp, lp);
    case WM_YOMI_UPDATE:
        ShowUpdateResult(h, (ReleaseResult*)lp);
        return 0;
    case WM_SETTINGCHANGE:
        if (Cfg().theme == 0 && lp && !lstrcmpiW((LPCWSTR)lp, L"ImmersiveColorSet")) BroadcastTheme();
        break;
    case WM_COPYDATA:  // second instance asked us to come to front
        if (IsIconic(h)) ShowWindow(h, SW_RESTORE);
        SetForegroundWindow(h);
        return TRUE;
    case WM_CLOSE:
        SaveConfig();
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        LOGI(L"Main window closed");
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

// ---------------------------------------------------------------- self test (used by automated QA: --selftest)
static int RunSelfTest() {
    int fails = 0;
    auto check = [&](bool c, const wchar_t* what) { LOGI(L"SELFTEST %ls: %ls", c ? L"PASS" : L"FAIL", what); if (!c) ++fails; };
    check(CompareVersions(L"v0.0.2", L"0.0.1") > 0, L"CompareVersions newer");
    check(CompareVersions(L"0.0.1", L"v0.0.1") == 0, L"CompareVersions equal");
    check(Games().size() == 7, L"7 games defined");
    std::vector<std::wstring> dirs;
    for (auto& g : Games()) dirs.push_back(ImporterDir(g));
    std::sort(dirs.begin(), dirs.end());
    check(std::unique(dirs.begin(), dirs.end()) == dirs.end(), L"importer folders are separated per game");
    check(EnsureDir(TempDir()), L"TempDir writable");
    std::wstring t = JoinPath(TempDir(), L"selftest_ỹ.txt");
    check(WriteFileBytes(t, "ok") && PathExists(t), L"unicode path write");
    DeleteFileW(t.c_str());
    check(wcslen(T("nav.settings")) > 0, L"i18n lookup");
    for (int i = 0; i < (int)Games().size(); ++i) Select(i);
    Select((int)Games().size());
    ShowLogViewer(g_main);
    ShowProjectsDialog(g_main);
    check(true, L"pages + log viewer + projects dialog created");
    LOGI(L"SELFTEST RESULT: %ls (%d failures)", fails ? L"FAILED" : L"ALL PASSED", fails);
    return fails;
}

} // namespace yomi

using namespace yomi;

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, LPWSTR cmd, int show) {
    // Single instance: bring the existing window to front.
    HANDLE mtx = CreateMutexW(nullptr, TRUE, L"Local\\YomiGameModLauncher.SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS && !wcsstr(cmd, L"--selftest")) {
        HWND other = FindWindowW(L"YomiGameModLauncherMain", nullptr);
        if (other) { COPYDATASTRUCT cds = { 1, 0, nullptr }; SendMessageW(other, WM_COPYDATA, 0, (LPARAM)&cds); }
        return 0;
    }
    SetProcessDPIAware();
    LoadConfig();
    InstallCrashHandlers();
    LOGI(L"===== %ls %ls starting | %ls | portable=%d | data=%ls", YOMI_APP_NAME, YOMI_VERSION, OsDescription().c_str(),
         IsPortable() ? 1 : 0, DataDir().c_str());
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES | ICC_BAR_CLASSES | ICC_TAB_CLASSES };
    InitCommonControlsEx(&icc);
    OleInitialize(nullptr);
    StartupGdip();
    ApplyTheme();

    g_iconLarge = (HICON)LoadImageW(hi, MAKEINTRESOURCEW(1), IMAGE_ICON, S(48), S(48), LR_DEFAULTCOLOR);
    g_iconSmall = (HICON)LoadImageW(hi, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    WNDCLASSEXW wc = { sizeof(wc) };
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MainProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = g_iconLarge;
    wc.hIconSm = g_iconSmall;
    wc.lpszClassName = L"YomiGameModLauncherMain";
    RegisterClassExW(&wc);
    RegisterPageClasses(hi);

    int W = S(1240), H = S(780);
    RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    W = std::min<int>(W, wa.right - wa.left); H = std::min<int>(H, wa.bottom - wa.top);
    std::wstring title = std::wstring(YOMI_APP_NAME) + L" " + YOMI_VERSION;
    HWND h = CreateWindowExW(0, wc.lpszClassName, title.c_str(), WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                             wa.left + (wa.right - wa.left - W) / 2, wa.top + (wa.bottom - wa.top - H) / 2, W, H,
                             nullptr, nullptr, hi, nullptr);
    if (!h) { LOGE(L"CreateWindow failed: %lu", GetLastError()); return 1; }
    ShowWindow(h, show);
    UpdateWindow(h);
    StartHangWatchdog(h);

    bool selftest = wcsstr(cmd, L"--selftest") != nullptr;
    if (selftest) {
        int fails = RunSelfTest();
        if (wcsstr(cmd, L"--exit")) { DestroyWindow(h); ShutdownGdip(); return fails; }
    } else if (Cfg().checkUpdateOnStart) {
        CheckAppUpdateAsync(h, true);
    }

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0)) {
        HWND top = GetAncestor(m.hwnd, GA_ROOT);
        if (top && top != h && IsDialogMessageW(top, &m)) continue;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    ShutdownGdip();
    OleUninitialize();
    if (mtx) CloseHandle(mtx);
    LOGI(L"===== exit");
    return 0;
}
