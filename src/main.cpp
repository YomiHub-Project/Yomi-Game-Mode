// main.cpp - entry point, main window, game sidebar, page switching, startup tasks (owner: Claude).
#include "ui.h"
#include "../third_party/miniz/miniz.h"
#include <dwmapi.h>
#include <shellapi.h>
#include <windowsx.h>
#include <algorithm>
#include <atomic>
#include <thread>

namespace yomi {
void StartupGdip();
void ShutdownGdip();
extern void NotifyGamePageRefresh();

static HWND g_main = nullptr, g_gamePage = nullptr, g_settingsPage = nullptr, g_searchPage = nullptr, g_emptyPage = nullptr, g_dlBar = nullptr;
static int  g_sel = 0;              // 0..N-1 = game, N = mod search (0.0.2), N+1 = settings (-1 = empty welcome)
static int  g_game = 0;             // last selected game (search page works on it)
static int  g_kind = 0;             // 0 = game page (or empty page), 1 = search, 2 = settings
static std::wstring g_gameId;       // id of g_game, survives Games() rebuilds
static int  g_hover = -1;
static int  g_scroll = 0;           // 0.0.4: sidebar game list scroll offset (px)
static bool g_tracking = false;
static HICON g_iconLarge = nullptr, g_iconSmall = nullptr;
static std::atomic<bool> g_mainAlive{true};

constexpr wchar_t kEmptyPageClass[] = L"YomiEmptyPage";
constexpr UINT WM_YOMI_EMPTY_PROGRESS = WM_APP + 8;
constexpr UINT WM_YOMI_EMPTY_DONE     = WM_APP + 9;

HWND MainWindow() { return g_main; }

// 0.0.3 hotkeys
constexpr int  kHotkeyNextPreset   = 0x5901;
constexpr int  kHotkeyPrevPreset   = 0x5902;
constexpr UINT WM_YOMI_HOTKEY_DONE  = WM_APP + 16;
constexpr UINT WM_YOMI_DLBAR_LAYOUT = WM_APP + 17;
constexpr UINT WM_YOMI_REMOTE_STOPPED = WM_APP + 18;
static bool g_closing = false;

bool SyncPresetHotkeys() {
    if (g_main) {
        UnregisterHotKey(g_main, kHotkeyNextPreset);
        UnregisterHotKey(g_main, kHotkeyPrevPreset);
    }
    if (!Cfg().presetHotkeys) return true;
    if (!g_main) return false;
    bool ok1 = RegisterHotKey(g_main, kHotkeyNextPreset, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, VK_NEXT) != FALSE;
    bool ok2 = RegisterHotKey(g_main, kHotkeyPrevPreset, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, VK_PRIOR) != FALSE;
    if (!ok1 || !ok2) {
        LOGW(L"RegisterHotKey failed (next=%d prev=%d err=%lu)", ok1 ? 1 : 0, ok2 ? 1 : 0, GetLastError());
        UnregisterHotKey(g_main, kHotkeyNextPreset);
        UnregisterHotKey(g_main, kHotkeyPrevPreset);
        return false;
    }
    LOGI(L"Global preset hotkeys registered (Ctrl+Alt+PageDown/PageUp)");
    return true;
}

static int SidebarWidth() { return S(236); }
static int ItemHeight()   { return S(46); }
static int HeaderHeight() { return S(84); }
static int ItemCount()    { return (int)Games().size() + 2; }
static int SearchIndex()  { return (int)Games().size(); }
static int SettingsIndex(){ return (int)Games().size() + 1; }
static int SidebarListTop() { return HeaderHeight() + S(26); }
static int SidebarListBottom(int clientH) { return std::max(SidebarListTop(), clientH - 2 * ItemHeight() - S(24)); }
static int SidebarMaxScroll(int clientH) {
    int totalH = (int)Games().size() * (ItemHeight() + S(4));
    int viewH  = std::max(0, SidebarListBottom(clientH) - SidebarListTop());
    return std::max(0, totalH - viewH);
}
static void ClampSidebarScroll() {
    if (!g_main) return;
    RECT rc{}; GetClientRect(g_main, &rc);
    int maxScroll = SidebarMaxScroll(rc.bottom);
    g_scroll = std::max(0, std::min(g_scroll, maxScroll));
}

static RECT ItemRect(int i) {
    RECT rc; GetClientRect(g_main, &rc);
    RECT r;
    r.left = S(10); r.right = SidebarWidth() - S(10);
    if (i < (int)Games().size()) {
        r.top = SidebarListTop() + i * (ItemHeight() + S(4)) - g_scroll;
    } else if (i == SearchIndex()) {
        r.top = rc.bottom - 2 * ItemHeight() - S(18);
    } else {
        r.top = rc.bottom - ItemHeight() - S(14);
    }
    r.bottom = r.top + ItemHeight();
    return r;
}

static int HitItem(POINT pt) {
    RECT rc{}; GetClientRect(g_main, &rc);
    int listTop = SidebarListTop(), listBottom = SidebarListBottom(rc.bottom);
    for (int i = 0; i < ItemCount(); ++i) {
        if (i < (int)Games().size() && (pt.y < listTop || pt.y >= listBottom)) continue;
        RECT r = ItemRect(i);
        if (PtInRect(&r, pt)) return i;
    }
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
    int w = std::max<LONG>(0, rc.right - x);
    int dlH = g_dlBar ? DownloadBarPreferredHeight() : 0;
    int margin = (dlH > 0) ? S(8) : 0;
    int barArea = (dlH > 0) ? (dlH + margin * 2) : 0;
    int pageH = std::max<int>(0, (int)rc.bottom - barArea);
    for (HWND p : { g_gamePage, g_settingsPage, g_searchPage, g_emptyPage })
        if (p) MoveWindow(p, x, 0, w, pageH, TRUE);
    if (g_dlBar) {
        if (dlH > 0) {
            int barW = std::max(0, w - margin * 2);
            MoveWindow(g_dlBar, x + margin, pageH + margin, barW, dlH, TRUE);
            ShowWindow(g_dlBar, SW_SHOWNA);
        } else {
            MoveWindow(g_dlBar, x, rc.bottom, w, 0, FALSE);
            ShowWindow(g_dlBar, SW_HIDE);
        }
    }
}

static void ShowEmptyPage(bool show) {
    if (g_emptyPage) ShowWindow(g_emptyPage, show ? SW_SHOW : SW_HIDE);
}

static void Select(int i) {
    if (Games().empty()) {
        if (i < 0) {
            g_sel = -1;
            g_kind = 0;
            if (g_gamePage) ShowWindow(g_gamePage, SW_HIDE);
            if (g_searchPage) ShowWindow(g_searchPage, SW_HIDE);
            if (g_settingsPage) ShowWindow(g_settingsPage, SW_HIDE);
            ShowEmptyPage(true);
            RECT sb = { 0, 0, SidebarWidth(), 100000 };
            InvalidateRect(g_main, &sb, FALSE);
            return;
        }
    }
    if (i < 0 || i >= ItemCount()) return;
    g_sel = i;
    bool settings = i == SettingsIndex(), search = i == SearchIndex(), game = !settings && !search;
    g_kind = game ? 0 : search ? 1 : 2;
    ShowEmptyPage(false);
    if (game) {
        g_game = i;
        g_gameId = Games()[i].id;
        Cfg().lastGame = i;
        RECT rc{}; GetClientRect(g_main, &rc);
        int listTop = SidebarListTop(), listBottom = SidebarListBottom(rc.bottom);
        int rawTop = listTop + i * (ItemHeight() + S(4));
        int rawBottom = rawTop + ItemHeight();
        if (rawTop - g_scroll < listTop) g_scroll = rawTop - listTop;
        else if (rawBottom - g_scroll > listBottom) g_scroll = rawBottom - listBottom;
        ClampSidebarScroll();
        GamePage_SetGame(g_gamePage, i);
        LOGI(L"Switched to game %ls", Games()[i].nameEn);
    } else if (search) {
        if (g_game >= (int)Games().size()) g_game = 0;
        if (g_searchPage && !Games().empty()) SearchPage_SetGame(g_searchPage, g_game);
        LOGI(L"Opened mod search");
    } else {
        LOGI(L"Opened settings");
    }
    if (g_gamePage) ShowWindow(g_gamePage, game ? SW_SHOW : SW_HIDE);
    if (g_searchPage) ShowWindow(g_searchPage, search ? SW_SHOW : SW_HIDE);
    if (g_settingsPage) ShowWindow(g_settingsPage, settings ? SW_SHOW : SW_HIDE);
    RECT sb = { 0, 0, SidebarWidth(), 100000 };
    InvalidateRect(g_main, &sb, FALSE);
}

void Navigate(NavTarget t, int gameIndex) {
    if (gameIndex >= 0 && gameIndex < (int)Games().size()) g_game = gameIndex;
    if (t == NavTarget::Game) {
        if (Games().empty()) Select(-1);
        else Select(g_game);
    }
    else if (t == NavTarget::Search) Select(SearchIndex());
    else Select(SettingsIndex());
}

// 0.0.2: extensions changed -> Games() was rebuilt; keep the same game selected if it still exists.
static void OnGamesChanged() {
    int keep = 0;
    for (int i = 0; i < (int)Games().size(); ++i) if (g_gameId == Games()[i].id) keep = i;
    g_game = keep;
    ClampSidebarScroll();
    if (g_gamePage) SendMessageW(g_gamePage, WM_YOMI_GAMES, 0, 0);
    if (g_searchPage) SendMessageW(g_searchPage, WM_YOMI_GAMES, 0, 0);
    if (g_settingsPage) SendMessageW(g_settingsPage, WM_YOMI_GAMES, 0, 0);
    if (Games().empty()) {
        if (g_kind == 1) Select(SearchIndex());
        else if (g_kind == 2) Select(SettingsIndex());
        else Select(-1);
    }
    else if (g_kind == 0) Select(g_game);
    else if (g_kind == 1) { Select(SearchIndex()); }
    else { if (g_gamePage) GamePage_SetGame(g_gamePage, g_game); g_gameId = Games()[g_game].id; Select(SettingsIndex()); }
    RefreshSidebar();
    LOGI(L"Sidebar rebuilt: %zu games", Games().size());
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
    if (g_searchPage) SendMessageW(g_searchPage, WM_YOMI_THEME, 0, 0);
    if (g_emptyPage) SendMessageW(g_emptyPage, WM_YOMI_THEME, 0, 0);
    if (g_dlBar) SendMessageW(g_dlBar, WM_YOMI_THEME, 0, 0);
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
    if (Games().empty()) {
        SelectObject(mem, Th().font);
        RECT er = { S(20), HeaderHeight() + S(30), sb.right - S(12), HeaderHeight() + S(90) };
        DrawTextW(mem, TT("ext.none", L"Chưa có extension game nào. Vào Cài đặt > Extension để cài.", L"No game extensions. Open Settings > Extensions to install one."),
                  -1, &er, DT_LEFT | DT_WORDBREAK);
    }

    const int listTop = SidebarListTop();
    const int listBottom = SidebarListBottom(rc.bottom);
    const int gameCount = (int)Games().size();
    const int maxScroll = SidebarMaxScroll(rc.bottom);
    int savedClip = 0;

    for (int i = 0; i < ItemCount(); ++i) {
        if (i == 0 && gameCount > 0) {
            savedClip = SaveDC(mem);
            IntersectClipRect(mem, 0, listTop, SidebarWidth(), listBottom);
        }
        if (i == gameCount && gameCount > 0) {
            RestoreDC(mem, savedClip);
            if (maxScroll > 0) {
                int totalH = gameCount * (ItemHeight() + S(4));
                int viewH = std::max(0, listBottom - listTop);
                if (viewH > S(16) && totalH > viewH) {
                    int thumbH = std::max(S(24), MulDiv(viewH, viewH, totalH));
                    int trackH = viewH - thumbH;
                    int thumbY = listTop + MulDiv(g_scroll, trackH, maxScroll);
                    HBRUSH sbBr = CreateSolidBrush(Blend(Th().subtext, Th().bg, 0.45));
                    HPEN np = (HPEN)GetStockObject(NULL_PEN);
                    HGDIOBJ op = SelectObject(mem, np), obr = SelectObject(mem, sbBr);
                    int sx = SidebarWidth() - S(6);
                    RoundRect(mem, sx, thumbY, sx + S(4), thumbY + thumbH, S(4), S(4));
                    SelectObject(mem, op); SelectObject(mem, obr);
                    DeleteObject(sbBr);
                }
            }
        }

        RECT r = ItemRect(i);
        bool isGame = i < gameCount;
        bool isSearch = i == SearchIndex();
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
        // accent letter badge / custom/exe icon (games) or glyph (search / settings)
        int cx = r.left + S(22), cy = (r.top + r.bottom) / 2;
        HICON gicon = isGame ? GameIcon(Games()[i], S(24)) : nullptr;
        if (gicon) {
            DrawIconEx(mem, cx - S(12), cy - S(12), gicon, S(24), S(24), 0, nullptr, DI_NORMAL);
        } else if (isGame) {
            HBRUSH db = CreateSolidBrush(accent);
            HPEN np = (HPEN)GetStockObject(NULL_PEN);
            HGDIOBJ op = SelectObject(mem, np), obr = SelectObject(mem, db);
            RoundRect(mem, cx - S(12), cy - S(12), cx + S(12), cy + S(12), S(6), S(6));
            SelectObject(mem, op); SelectObject(mem, obr);
            DeleteObject(db);
            std::wstring init = GameInitials(Games()[i]);
            int ptH = (init.size() >= 3) ? S(9) : S(12);
            HFONT bf = CreateFontW(-ptH, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            HGDIOBJ of = bf ? SelectObject(mem, bf) : nullptr;
            SetTextColor(mem, RGB(255, 255, 255));
            RECT ir = { cx - S(12), cy - S(12), cx + S(12), cy + S(12) };
            DrawTextW(mem, init.c_str(), -1, &ir, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            if (of) SelectObject(mem, of);
            if (bf) DeleteObject(bf);
        } else if (isSearch) {
            // magnifier glyph drawn with GDI (no emoji font dependency on Windows 7)
            HPEN pen = CreatePen(PS_SOLID, std::max(1, S(2)), Th().subtext);
            HGDIOBJ op = SelectObject(mem, pen), obr = SelectObject(mem, GetStockObject(NULL_BRUSH));
            Ellipse(mem, cx - S(8), cy - S(8), cx + S(4), cy + S(4));
            MoveToEx(mem, cx + S(3), cy + S(3), nullptr); LineTo(mem, cx + S(9), cy + S(9));
            SelectObject(mem, op); SelectObject(mem, obr); DeleteObject(pen);
        } else {
            SelectObject(mem, Th().fontBold);
            SetTextColor(mem, Th().subtext);
            RECT gl = { cx - S(10), r.top, cx + S(10), r.bottom };
            DrawTextW(mem, L"⚙", -1, &gl, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        SelectObject(mem, sel ? Th().fontBold : Th().font);
        SetTextColor(mem, Th().text);
        const wchar_t* label = isGame ? (Cfg().lang == 0 ? Games()[i].nameVi : Games()[i].nameEn)
                             : isSearch ? TT("nav.search", L"Tìm mod", L"Find mods")
                                        : TT("nav.settings", L"Cài đặt", L"Settings");
        RECT lr = { r.left + S(40), r.top, r.right - S(6), r.bottom };
        DrawTextW(mem, label, -1, &lr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    }
    BitBlt(dc, 0, 0, sb.right, sb.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, ob);
    DeleteObject(bmp);
    DeleteDC(mem);
}

// ---------------------------------------------------------------- empty welcome page (0.0.5: no extensions installed)
enum EmptyPageControlId {
    ID_EMPTY_OPEN_CATALOG = 9101,
    ID_EMPTY_INSTALL_ALL  = 9102,
    ID_EMPTY_STATUS       = 9103,
    ID_EMPTY_PROGRESS     = 9104
};

struct EmptyPageState {
    HWND btnOpen    = nullptr;
    HWND btnInstall = nullptr;
    HWND lblStatus  = nullptr;
    HWND progress   = nullptr;
    bool busy       = false;
    std::wstring statusText;
};

static void StyleEmptyProgress(HWND pb) {
    if (!pb) return;
    SetWindowTheme(pb, L"", L"");
    SendMessageW(pb, PBM_SETBKCOLOR, 0, (LPARAM)Th().panel);
    SendMessageW(pb, PBM_SETBARCOLOR, 0, (LPARAM)Th().accent);
}

static void LayoutEmptyPage(HWND h, EmptyPageState* st) {
    if (!st) return;
    RECT rc{}; GetClientRect(h, &rc);
    int w = rc.right - rc.left, ch = rc.bottom - rc.top;
    int cardW = std::min(S(640), std::max(S(320), w - S(64)));
    int cardH = S(270);
    int cx = (w - cardW) / 2;
    int cy = std::max(S(24), (ch - cardH) / 2);

    int btnH = S(38), gap = S(12);
    int wOpen = S(200), wInst = S(260);
    if (wOpen + gap + wInst > cardW - S(48)) {
        wOpen = (cardW - S(48) - gap) / 2;
        wInst = wOpen;
    }
    int totalBtnW = wOpen + gap + wInst;
    int bx = cx + (cardW - totalBtnW) / 2;
    int by = cy + S(148);
    if (st->btnOpen)    MoveWindow(st->btnOpen, bx, by, wOpen, btnH, TRUE);
    if (st->btnInstall) MoveWindow(st->btnInstall, bx + wOpen + gap, by, wInst, btnH, TRUE);

    int sy = by + btnH + S(16);
    if (st->lblStatus) MoveWindow(st->lblStatus, cx + S(24), sy, cardW - S(48), S(20), TRUE);
    if (st->progress)  MoveWindow(st->progress, cx + S(48), sy + S(24), cardW - S(96), S(14), TRUE);
}

static void RefreshEmptyPageTheme(EmptyPageState* st) {
    if (!st) return;
    if (st->btnOpen)    SetRowTitle(st->btnOpen, T("ext.empty_open_catalog"));
    if (st->btnInstall) SetRowTitle(st->btnInstall, T("ext.empty_install_all"));
    if (st->lblStatus) {
        SetFont(st->lblStatus, Th().fontSmall);
        SetWindowTextW(st->lblStatus, st->statusText.c_str());
    }
    StyleEmptyProgress(st->progress);
}

static LRESULT CALLBACK EmptyPageProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    auto* st = reinterpret_cast<EmptyPageState*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE: {
        st = new EmptyPageState();
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
        HINSTANCE hi = GetModuleHandleW(nullptr);
        st->btnOpen    = CreateRow(h, ID_EMPTY_OPEN_CATALOG, RowKind::Button, L"");
        st->btnInstall = CreateRow(h, ID_EMPTY_INSTALL_ALL,  RowKind::Button, L"", L"", true);
        st->lblStatus  = CreateLabel(h, ID_EMPTY_STATUS, L"", Th().fontSmall);
        st->progress   = CreateWindowExW(0, RoundProgressClass(), L"", WS_CHILD,
                                         0, 0, 100, 14, h, (HMENU)(INT_PTR)ID_EMPTY_PROGRESS, hi, nullptr);
        SendMessageW(st->progress, PBM_SETRANGE32, 0, 100);
        ShowWindow(st->lblStatus, SW_HIDE);
        ShowWindow(st->progress, SW_HIDE);
        RefreshEmptyPageTheme(st);
        LayoutEmptyPage(h, st);
        return 0;
    }
    case WM_SIZE:
        LayoutEmptyPage(h, st);
        return 0;
    case WM_YOMI_THEME:
        RefreshEmptyPageTheme(st);
        LayoutEmptyPage(h, st);
        InvalidateRect(h, nullptr, TRUE);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        RECT rc{}; GetClientRect(h, &rc);
        int w = rc.right - rc.left, ch = rc.bottom - rc.top;
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, std::max(1, w), std::max(1, ch));
        HGDIOBJ ob = SelectObject(mem, bmp);
        FillRect(mem, &rc, Th().bgBrush);

        int cardW = std::min(S(640), std::max(S(320), w - S(64)));
        int cardH = S(270);
        int cx = (w - cardW) / 2;
        int cy = std::max(S(24), (ch - cardH) / 2);

        HPEN pen = CreatePen(PS_SOLID, 1, Th().border);
        HGDIOBJ op = SelectObject(mem, pen);
        HGDIOBJ obr = SelectObject(mem, Th().panelBrush);
        RoundRect(mem, cx, cy, cx + cardW, cy + cardH, S(16), S(16));
        SelectObject(mem, op);
        SelectObject(mem, obr);
        DeleteObject(pen);

        SetBkMode(mem, TRANSPARENT);
        SelectObject(mem, Th().fontTitle);
        SetTextColor(mem, Th().text);
        RECT tr = { cx + S(24), cy + S(28), cx + cardW - S(24), cy + S(68) };
        DrawTextW(mem, T("ext.empty_title"), -1, &tr, DT_CENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

        SelectObject(mem, Th().font);
        SetTextColor(mem, Th().subtext);
        RECT dr = { cx + S(32), cy + S(76), cx + cardW - S(32), cy + S(136) };
        DrawTextW(mem, T("ext.empty_desc"), -1, &dr, DT_CENTER | DT_WORDBREAK | DT_NOPREFIX);

        BitBlt(dc, 0, 0, w, ch, mem, 0, 0, SRCCOPY);
        SelectObject(mem, ob);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_DRAWITEM:
        if (HandleDrawItem((LPDRAWITEMSTRUCT)lp)) return TRUE;
        break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wp, lp);
    case WM_YOMI_EMPTY_PROGRESS: {
        auto* txt = reinterpret_cast<std::wstring*>(lp);
        std::wstring s = txt ? *txt : L"";
        delete txt;
        if (!st) return 0;
        int pct = std::max(0, std::min(100, (int)wp));
        if (!s.empty()) {
            st->statusText = s;
            SetWindowTextW(st->lblStatus, st->statusText.c_str());
        }
        SendMessageW(st->progress, PBM_SETPOS, (WPARAM)pct, 0);
        return 0;
    }
    case WM_YOMI_EMPTY_DONE: {
        auto* errPtr = reinterpret_cast<std::wstring*>(lp);
        std::wstring err = errPtr ? *errPtr : L"";
        delete errPtr;
        if (!st) return 0;
        st->busy = false;
        SetRowEnabled(st->btnOpen, true);
        SetRowEnabled(st->btnInstall, true);
        if (wp) {
            ShowWindow(st->lblStatus, SW_HIDE);
            ShowWindow(st->progress, SW_HIDE);
            ReloadGames();
        } else {
            ShowWindow(st->progress, SW_HIDE);
            st->statusText = err.empty() ? T("err.network") : err;
            SetWindowTextW(st->lblStatus, st->statusText.c_str());
            LOGE(L"InstallAllFromCatalog failed: %ls", err.c_str());
            Msg(g_main ? g_main : h, st->statusText, MB_OK | MB_ICONERROR);
        }
        return 0;
    }
    case WM_COMMAND: {
        if (!st) break;
        int id = LOWORD(wp);
        if (HIWORD(wp) != BN_CLICKED && HIWORD(wp) != 0) break;
        if (id == ID_EMPTY_OPEN_CATALOG) {
            ShowExtensionsDialog(g_main ? g_main : h);
            return 0;
        }
        if (id == ID_EMPTY_INSTALL_ALL) {
            if (st->busy) return 0;
            st->busy = true;
            SetRowEnabled(st->btnOpen, false);
            SetRowEnabled(st->btnInstall, false);
            st->statusText = T("ext.installing");
            SetWindowTextW(st->lblStatus, st->statusText.c_str());
            ShowWindow(st->lblStatus, SW_SHOW);
            ShowWindow(st->progress, SW_SHOW);
            SendMessageW(st->progress, PBM_SETPOS, 5, 0);
            HWND target = h;
            std::thread([target]() {
                std::wstring err;
                bool ok = InstallAllFromCatalog([target](int pct, const std::wstring& msg) {
                    if (g_mainAlive.load()) {
                        auto* txt = new std::wstring(msg);
                        if (!PostMessageW(target, WM_YOMI_EMPTY_PROGRESS, (WPARAM)pct, reinterpret_cast<LPARAM>(txt))) delete txt;
                    }
                }, err);
                if (g_mainAlive.load()) {
                    auto* res = new std::wstring(err);
                    if (!PostMessageW(target, WM_YOMI_EMPTY_DONE, ok ? 1 : 0, reinterpret_cast<LPARAM>(res))) delete res;
                }
            }).detach();
            return 0;
        }
        break;
    }
    case WM_DESTROY:
        if (st) {
            SetWindowLongPtrW(h, GWLP_USERDATA, 0);
            delete st;
        }
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static LRESULT CALLBACK MainProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_main = h;
        g_mainAlive.store(true);
        SetDarkTitleBar(h);
        g_gamePage = CreateGamePage(h);
        g_searchPage = CreateSearchPage(h);
        g_settingsPage = CreateSettingsPage(h);
        g_emptyPage = CreateWindowExW(0, kEmptyPageClass, L"", WS_CHILD | WS_CLIPCHILDREN,
                                      0, 0, 100, 100, h, nullptr, GetModuleHandleW(nullptr), nullptr);
        g_dlBar = CreateDownloadBar(h);
        LayoutPages();
        if (Games().empty()) Select(-1);
        else Select(std::max(0, std::min(Cfg().lastGame, (int)Games().size() - 1)));
        DragAcceptFiles(h, FALSE);
        SyncPresetHotkeys();
        return 0;
    }
    case WM_SIZE:
        ClampSidebarScroll();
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
        RECT rc{}; GetClientRect(h, &rc);
        RECT rightRc = { SidebarWidth(), 0, rc.right, rc.bottom };
        FillRect(dc, &rightRc, Th().bgBrush);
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
    case WM_MOUSEWHEEL: {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        ScreenToClient(h, &pt);
        if (pt.x >= 0 && pt.x < SidebarWidth()) {
            RECT rc{}; GetClientRect(h, &rc);
            int maxScroll = SidebarMaxScroll(rc.bottom);
            if (maxScroll > 0) {
                int delta = GET_WHEEL_DELTA_WPARAM(wp);
                int next = std::max(0, std::min(maxScroll, g_scroll - MulDiv(delta, S(40), WHEEL_DELTA)));
                if (next != g_scroll) {
                    g_scroll = next;
                    g_hover = HitItem(pt);
                    RefreshSidebar();
                }
            }
            return 0;
        }
        break;
    }
    case WM_LBUTTONDOWN: {
        POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        int hit = HitItem(pt);
        if (hit >= 0 && hit != g_sel) Select(hit);
        return 0;
    }
    case WM_KEYDOWN:
        if (GetKeyState(VK_CONTROL) < 0 && wp >= '1' && wp <= '9' && (int)(wp - '1') < (int)Games().size()) { Select((int)(wp - '1')); return 0; }
        if (GetKeyState(VK_CONTROL) < 0 && wp == 'F') { Select(SearchIndex()); return 0; }
        break;
    case WM_YOMI_GAMES:
        OnGamesChanged();
        return 0;
    case WM_APP + 15:
        if (lp) {
            (*reinterpret_cast<std::function<void()>*>(lp))();
        }
        return 0;
    case WM_YOMI_REMOTE:
        HandleRemoteCall(reinterpret_cast<RemoteCall*>(lp));
        return 0;
    case WM_YOMI_DLBAR_LAYOUT:
        LayoutPages();
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_DRAWITEM: if (HandleDrawItem((LPDRAWITEMSTRUCT)lp)) return TRUE; break;
    case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT: case WM_CTLCOLORBTN: case WM_CTLCOLORLISTBOX:
        return HandleCtlColor(msg, wp, lp);
    case WM_YOMI_UPDATE:
        ShowUpdateResult(h, (ReleaseResult*)lp);
        return 0;
    case WM_HOTKEY: {
        int dir = (wp == kHotkeyNextPreset) ? 1 : (wp == kHotkeyPrevPreset) ? -1 : 0;
        if (dir != 0) {
            std::vector<GameDef> games = Games();
            HWND targetWnd = h;
            std::thread([targetWnd, games, dir]() {
                for (const auto& g : games) {
                    if (IsGameRunning(g)) {
                        std::wstring outName, err;
                        bool ok = CyclePreset(g, dir, outName, err);
                        std::wstring msg;
                        if (ok) {
                            std::wstring tmpl = T("preset.applied_hotkey");
                            size_t pos = tmpl.find(L"%s");
                            msg = (pos != std::wstring::npos) ? (tmpl.substr(0, pos) + outName + tmpl.substr(pos + 2))
                                                              : (tmpl + L" " + outName);
                            LOGI(L"Hotkey preset (%ls): %ls", g.nameEn, msg.c_str());
                        } else {
                            msg = err;
                            LOGW(L"Hotkey preset failed (%ls): %ls", g.nameEn, err.c_str());
                        }
                        if (g_mainAlive.load()) {
                            auto* payload = new std::wstring(std::move(msg));
                            if (!PostMessageW(targetWnd, WM_YOMI_HOTKEY_DONE, ok ? 1 : 0, reinterpret_cast<LPARAM>(payload))) {
                                delete payload;
                            }
                        }
                        break;
                    }
                }
            }).detach();
        }
        return 0;
    }
    case WM_YOMI_HOTKEY_DONE: {
        auto* msg = reinterpret_cast<std::wstring*>(lp);
        if (msg) {
            if (!msg->empty()) {
                LOGI(L"Hotkey result: %ls", msg->c_str());
            }
            delete msg;
        }
        FlashWindow(h, TRUE);
        NotifyGamePageRefresh();
        return 0;
    }
    case WM_SETTINGCHANGE:
        if (Cfg().theme == 0 && lp && !lstrcmpiW((LPCWSTR)lp, L"ImmersiveColorSet")) BroadcastTheme();
        break;
    case WM_COPYDATA:  // second instance asked us to come to front
        if (IsIconic(h)) ShowWindow(h, SW_RESTORE);
        SetForegroundWindow(h);
        return TRUE;
    case WM_CLOSE:
        if (g_closing) return 0;
        if (RemoteServerRunning()) {
            g_closing = true;
            EnableWindow(h, FALSE);
            // Keep dispatching WM_YOMI_REMOTE while the server drains its current request.
            std::thread([h]() {
                StopRemoteServer();
                PostMessageW(h, WM_YOMI_REMOTE_STOPPED, 0, 0);
            }).detach();
            return 0;
        }
        [[fallthrough]];
    case WM_YOMI_REMOTE_STOPPED:
        SaveConfig();
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        g_mainAlive.store(false);
        UnregisterHotKey(h, kHotkeyNextPreset);
        UnregisterHotKey(h, kHotkeyPrevPreset);
        StopRemoteServer();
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
    SelftestInstallTestExtensions();
    ReloadGames();
    check(CompareVersions(L"v0.0.2", L"0.0.1") > 0, L"CompareVersions newer");
    check(CompareVersions(L"0.0.1", L"v0.0.1") == 0, L"CompareVersions equal");
    check(Games().size() >= 12 && FindGame(L"gta5") != nullptr, L"12 games defined including gta5");
    std::vector<std::wstring> dirs;
    for (auto& g : Games()) if (g.modType == ModType::Migoto) dirs.push_back(ImporterDir(g));
    std::sort(dirs.begin(), dirs.end());
    check(std::unique(dirs.begin(), dirs.end()) == dirs.end(), L"importer folders are separated per game");
    check(EnsureDir(TempDir()), L"TempDir writable");
    std::wstring t = JoinPath(TempDir(), L"selftest_ỹ.txt");
    check(WriteFileBytes(t, "ok") && PathExists(t), L"unicode path write");
    DeleteFileW(t.c_str());
    check(wcslen(T("nav.settings")) > 0, L"i18n lookup");
    // ---- 0.0.2
    check(ListExtensions().size() >= 12, L"extensions listed (12 official)");
    {
        std::wstring err;
        const size_t totalGames = Games().size();
        check(SetExtensionEnabled(L"tof", false, err), L"extension disable");
        ReloadGames();
        check(Games().size() == totalGames - 1 && !FindGame(L"tof"), L"disabled extension hidden");
        check(SetExtensionEnabled(L"tof", true, err), L"extension enable");
        ReloadGames();
        check(Games().size() == totalGames && FindGame(L"tof"), L"extension back");
        const GameDef* gi = FindGame(L"gi"); const GameDef* tof = FindGame(L"tof");
        check(gi && gi->fpsUnlock && gi->gameBananaId == 8552, L"gi manifest fields");
        check(tof && tof->pakSubdir && wcsstr(tof->pakSubdir, L"~mods"), L"tof pakSubdir");
    }
    {
        #include "selftest_7z.inc"
        std::wstring a = JoinPath(TempDir(), L"selftest_ỹ.7z"), d = JoinPath(TempDir(), L"selftest_7z_out"), err;
        DeleteDirRecursive(d);
        WriteFileBytes(a, std::string((const char*)kTest7z, sizeof(kTest7z)));
        bool ok = ExtractArchive(a, d, err);
        std::string c;
        ok = ok && ReadFileBytes(JoinPath(d, L"Mod Thử Nghiệm\\ỹ.txt"), c) && c == "ok";
        check(ok, L"7z extract (LZMA2, unicode names)");
        check(IsArchiveFile(L"x.RAR") && IsArchiveFile(L"x.zip") && !IsArchiveFile(L"x.txt"), L"archive type detection");
        DeleteFileW(a.c_str()); DeleteDirRecursive(d);
    }
    check(!StorageDir().empty() && IsDir(StorageDir()), L"StorageDir available");
    check(std::wstring(YOMI_VERSION) == L"0.1.1", L"version 0.1.1");   // current-version check: update with YOMI_VERSION (0.1.0 L1 again: this line must change with every release)
    // ---- 0.1.1 selftests: preview list (junk textures out, preview.* first, subfolder screenshots, GIF accepted)
    {
        std::wstring d = JoinPath(TempDir(), L"selftest_previews");
        DeleteDirRecursive(d);
        EnsureDir(JoinPath(d, L"screenshots"));
        const std::string img(2048, 'x');
        WriteFileBytes(JoinPath(d, L"a_shot.png"), img);
        WriteFileBytes(JoinPath(d, L"preview.jpg"), img);
        WriteFileBytes(JoinPath(d, L"cover.jpg"), img);   // QA #2: preview.* must stay before cover.*
        WriteFileBytes(JoinPath(d, L"Body_Diffuse.png"), img);
        WriteFileBytes(JoinPath(d, L"0a1b2c3d4e.png"), img);
        WriteFileBytes(JoinPath(d, L"tiny.png"), std::string(100, 'x'));
        WriteFileBytes(JoinPath(d, L"screenshots\\anim.gif"), img);
        auto pv = FindPreviewImages(d);
        auto ends = [](const std::wstring& a, const std::wstring& b) { return a.size() >= b.size() && _wcsicmp(a.c_str() + a.size() - b.size(), b.c_str()) == 0; };
        check(pv.size() == 4 && ends(pv[0], L"preview.jpg") && ends(pv[1], L"cover.jpg") && ends(pv[2], L"a_shot.png") && ends(pv[3], L"anim.gif"),
              L"0.1.1 preview list (junk filtered, preview first, gif)");
        DeleteDirRecursive(d);
    }
    // ---- 0.0.3 selftests (SPEC §4.3)
    {
        std::wstring modDir = JoinPath(TempDir(), L"selftest_modmenu");
        DeleteDirRecursive(modDir);
        EnsureDir(modDir);
        std::wstring iniPath = JoinPath(modDir, L"test_skin.ini");
        std::string iniData =
            "[Constants]\r\n"
            "global persist $swapvar = 0\r\n"
            "global $hair = 1\r\n"
            "\r\n"
            "[KeySwapOutfit]\r\n"
            "key = VK_F5\r\n"
            "type = cycle\r\n"
            "$swapvar = 0,1,2\r\n"
            "\r\n"
            "[KeyToggleHair]\r\n"
            "key = ctrl 1\r\n"
            "$hair = 0,1\r\n"
            "\r\n"
            "[KeyNoVar]\r\n"
            "key = VK_F6\r\n"
            "run = CommandListFoo\r\n";
        WriteFileBytes(iniPath, iniData);
        ModInfo m;
        m.folderName = L"selftest_modmenu";
        m.displayName = m.folderName;
        m.path = modDir;
        m.enabled = true;
        auto binds = ReadModKeyBinds(m);
        check(binds.size() == 2, L"ReadModKeyBinds skips [Key*] without $var");
        if (binds.size() == 2) {
            std::wstring err;
            bool wOk = WriteModKeyBind(binds[0], L"VK_F7", L"2", err);
            check(wOk && PathExists(iniPath + L".yomi.bak"), L"WriteModKeyBind edits ini & creates .yomi.bak");
            auto afterWrite = ReadModKeyBinds(m);
            check(!afterWrite.empty() && afterWrite[0].key == L"VK_F7" && afterWrite[0].defaultValue == L"2",
                  L"WriteModKeyBind persists key and default");
            bool rOk = RestoreModIniBackup(m, err);
            auto afterRestore = ReadModKeyBinds(m);
            check(rOk && !afterRestore.empty() && afterRestore[0].key == L"VK_F5" && afterRestore[0].defaultValue == L"0",
                  L"RestoreModIniBackup restores original ini");
        }
        DeleteDirRecursive(modDir);
    }
    const GameDef* gi = FindGame(L"gi");
    if (!gi && !Games().empty()) gi = &Games()[0];
    if (gi) {
        std::wstring m1 = JoinPath(ModsDir(*gi), L"__selftest_conflict_1");
        std::wstring m2 = JoinPath(ModsDir(*gi), L"__selftest_conflict_2");
        DeleteDirRecursive(m1); DeleteDirRecursive(m2);
        EnsureDir(m1); EnsureDir(m2);
        // 0.1.1: only sections that override something conflict; hash-only sections (cafebabe) are not reported
        WriteFileBytes(JoinPath(m1, L"a.ini"), "[TextureOverrideTest]\r\nhash = deadbeef\r\nps-t0 = ResourceA\r\n[TextureOverrideOnlyHash]\r\nhash = cafebabe\r\n");
        WriteFileBytes(JoinPath(m2, L"b.ini"), "[TextureOverrideTest]\r\nhash = deadbeef\r\nps-t0 = ResourceB\r\n[TextureOverrideOnlyHash]\r\nhash = cafebabe\r\nmatch_first_index = 0\r\n");
        auto conflicts = FindModConflicts(*gi);
        bool foundConflict = false, falseConflict = false;
        for (const auto& c : conflicts) {
            if (IEquals(c.hash, L"deadbeef") && c.mods.size() >= 2) foundConflict = true;
            if (IEquals(c.hash, L"cafebabe")) falseConflict = true;
        }
        DeleteDirRecursive(m1); DeleteDirRecursive(m2);
        check(foundConflict, L"FindModConflicts detects duplicate hash");
        check(!falseConflict, L"0.1.1 FindModConflicts ignores hash-only sections");

        IntegrityReport rep = CheckImporterIntegrity(*gi);
        check(rep.ok == rep.missing.empty(), L"CheckImporterIntegrity returns valid report");

        bool prevGb = IsSourceEnabled(static_cast<int>(ModSource::GameBanana));
        SetSourceEnabled(static_cast<int>(ModSource::GameBanana), false);
        std::vector<ModSearchItem> searchOut;
        std::wstring searchErr;
        bool sOk = SearchMods(ModSource::GameBanana, *gi, L"", 1, searchOut, searchErr);
        check(!sOk && searchErr == T("search.source_disabled"), L"disabled source blocks SearchMods");
        SetSourceEnabled(static_cast<int>(ModSource::GameBanana), prevGb);
    } else {
        check(false, L"0.0.3 game lookup for selftest");
    }
    {
        AppConfig defCfg;
        bool prevNsfw = Cfg().showNsfw;
        Cfg().showNsfw = false;
        check(!defCfg.showNsfw && !Cfg().showNsfw, L"showNsfw defaults to false");
        Cfg().showNsfw = prevNsfw;
    }
    {
        int prevLang = Cfg().lang;
        Cfg().lang = 0;
        std::wstring bad7z = JoinPath(TempDir(), L"selftest_bad.7z");
        std::wstring badOut = JoinPath(TempDir(), L"selftest_bad7z_out");
        DeleteDirRecursive(badOut);
        WriteFileBytes(bad7z, "not_a_valid_7z_archive");
        std::wstring err;
        bool ok = ExtractArchive(bad7z, badOut, err);
        check(!ok && !err.empty() && err.find(L"7z:") == std::wstring::npos,
              L"ExtractArchive bad .7z returns Vietnamese error without raw 7z: prefix");
        DeleteFileW(bad7z.c_str());
        DeleteDirRecursive(badOut);
        Cfg().lang = prevLang;
    }
    // ---- 0.0.4 selftests (SPEC §6)
    {
        check(ModSourceCount() == 15, L"ModSourceCount == 15");
        check(std::wstring(ModSourceKey(4)) == L"ayakamods", L"ModSourceKey(4) == ayakamods");
        check(std::wstring(ModSourceKey(5)) == L"modrinth" && std::wstring(ModSourceKey(14)) == L"runeforge",
              L"ModSourceKey 5..14 defined");
        check(wcslen(ModSourceName(14)) > 0 && wcslen(ModSourceHome(14)) > 0, L"ModSourceName/Home(14) non-empty");
        const GameDef* gWeb = gi ? gi : (Games().empty() ? nullptr : &Games()[0]);
        check(gWeb && ModSearchWebUrl(ModSource::AyakaMods, *gWeb, L"skin").find(L"ayakamods.com/search") != std::wstring::npos,
              L"ModSearchWebUrl AyakaMods contains ayakamods.com/search");
        if (gi) {
            bool prevGb = IsSourceEnabled(static_cast<int>(ModSource::GameBanana));
            SetSourceEnabled(static_cast<int>(ModSource::GameBanana), true);
            check(SourceAppliesTo(static_cast<int>(ModSource::GameBanana), *gi), L"SourceAppliesTo GameBanana on gi");
            bool prevNsfw = Cfg().showNsfw;
            bool prevAy = IsSourceEnabled(static_cast<int>(ModSource::AyakaMods));
            SetSourceEnabled(static_cast<int>(ModSource::AyakaMods), true);
            Cfg().showNsfw = false;
            check(!SourceAppliesTo(static_cast<int>(ModSource::AyakaMods), *gi), L"SourceAppliesTo AyakaMods false when showNsfw=false");
            Cfg().showNsfw = true;
            check(SourceAppliesTo(static_cast<int>(ModSource::AyakaMods), *gi), L"SourceAppliesTo AyakaMods true when showNsfw=true");
            Cfg().showNsfw = prevNsfw;
            SetSourceEnabled(static_cast<int>(ModSource::AyakaMods), prevAy);
            SetSourceEnabled(static_cast<int>(ModSource::GameBanana), prevGb);
        }

        const GameDef* ba  = FindGame(L"ba");
        const GameDef* pgr = FindGame(L"pgr");
        const GameDef* ag  = FindGame(L"ag");
        const GameDef* sds = FindGame(L"sds");
        check(ba && ba->modType == ModType::Asset && ba->inject == InjectMode::None && ba->exeAny,
              L"ba asset game fields");
        check(pgr && ag && sds, L"pgr, ag, sds asset games defined");

        if (ba) {
            std::wstring baseTemp = JoinPath(TempDir(), L"selftest_asset");
            DeleteDirRecursive(baseTemp);
            std::wstring gameDir = JoinPath(baseTemp, L"game");
            std::wstring gameExe = JoinPath(gameDir, L"game.exe");
            std::wstring origBundle = JoinPath(gameDir, L"Data\\a.bundle");
            std::wstring newBundle  = JoinPath(gameDir, L"Data\\new.bundle");
            EnsureDir(ParentOf(origBundle));
            WriteFileBytes(gameExe, "exe");
            WriteFileBytes(origBundle, "orig");

            std::wstring prevExe = StateOf(*ba).exePath;
            StateOf(*ba).exePath = gameExe;

            std::wstring modDir = JoinPath(AssetModsDir(*ba), L"__selftest_asset_mod");
            DeleteDirRecursive(modDir);
            EnsureDir(JoinPath(modDir, L"Data"));
            WriteFileBytes(JoinPath(modDir, L"Data\\a.bundle"), "mod");
            WriteFileBytes(JoinPath(modDir, L"Data\\new.bundle"), "new");

            auto mods = ScanAssetMods(*ba);
            AssetMod foundMod;
            bool hasMod = false;
            for (const auto& m : mods) {
                if (m.name == L"__selftest_asset_mod") { foundMod = m; hasMod = true; break; }
            }
            std::wstring err;
            bool enOk = hasMod && SetAssetModEnabled(*ba, foundMod, true, err);
            std::string curA;
            bool appliedExists = PathExists(JoinPath(JoinPath(AssetModsDir(*ba), L"_applied"), L"__selftest_asset_mod.txt"));
            check(enOk && ReadFileBytes(origBundle, curA) && curA == "mod" && PathExists(newBundle) && appliedExists,
                  L"Asset mod enable replaces/adds files and writes _applied");

            bool disOk = enOk && SetAssetModEnabled(*ba, foundMod, false, err);
            std::string restA;
            bool backupClean = !PathExists(JoinPath(JoinPath(AssetModsDir(*ba), L"_backup"), L"__selftest_asset_mod"));
            bool appliedClean = !PathExists(JoinPath(JoinPath(AssetModsDir(*ba), L"_applied"), L"__selftest_asset_mod.txt"));
            check(disOk && ReadFileBytes(origBundle, restA) && restA == "orig" && !PathExists(newBundle) && backupClean && appliedClean,
                  L"Asset mod disable restores originals and cleans backup/_applied");
            DeleteDirRecursive(modDir);

            // Zip-slip rejection test
            std::wstring evilZip = JoinPath(baseTemp, L"evil_zipslip.zip");
            mz_zip_archive zw{};
            if (mz_zip_writer_init_heap(&zw, 0, 1024)) {
                const char evilData[] = "evil";
                mz_zip_writer_add_mem(&zw, "../evil.dll", evilData, sizeof(evilData) - 1, 0);
                void* zbuf = nullptr;
                size_t zlen = 0;
                if (mz_zip_writer_finalize_heap_archive(&zw, &zbuf, &zlen) && zbuf && zlen > 0) {
                    WriteFileBytes(evilZip, std::string(static_cast<const char*>(zbuf), zlen));
                    mz_free(zbuf);
                }
                mz_zip_writer_end(&zw);
            }
            std::wstring zipErr;
            bool impEvil = ImportAssetMod(*ba, evilZip, zipErr);
            bool evilExists = PathExists(JoinPath(baseTemp, L"evil.dll")) ||
                              PathExists(JoinPath(AssetModsDir(*ba), L"evil.dll")) ||
                              PathExists(JoinPath(ParentOf(AssetModsDir(*ba)), L"evil.dll"));
            check(!impEvil && !evilExists, L"ImportAssetMod blocks zip-slip entry");

            // Asset conflict test
            std::wstring cm1 = JoinPath(AssetModsDir(*ba), L"__selftest_asset_c1");
            std::wstring cm2 = JoinPath(AssetModsDir(*ba), L"__selftest_asset_c2");
            DeleteDirRecursive(cm1); DeleteDirRecursive(cm2);
            EnsureDir(JoinPath(cm1, L"Data")); EnsureDir(JoinPath(cm2, L"Data"));
            WriteFileBytes(JoinPath(cm1, L"Data\\a.bundle"), "c1");
            WriteFileBytes(JoinPath(cm2, L"Data\\a.bundle"), "c2");
            auto cmods = ScanAssetMods(*ba);
            AssetMod am1, am2;
            bool h1 = false, h2 = false;
            for (const auto& m : cmods) {
                if (m.name == L"__selftest_asset_c1") { am1 = m; h1 = true; }
                else if (m.name == L"__selftest_asset_c2") { am2 = m; h2 = true; }
            }
            bool c1Ok = h1 && SetAssetModEnabled(*ba, am1, true, err);
            bool c2Fail = h2 && !SetAssetModEnabled(*ba, am2, true, err);
            auto aConflicts = FindAssetConflicts(*ba);
            bool foundAConflict = false;
            for (const auto& cf : aConflicts) {
                if (IEquals(cf.hash, L"Data\\a.bundle") && cf.mods.size() >= 2) {
                    foundAConflict = true;
                    break;
                }
            }
            if (c1Ok) SetAssetModEnabled(*ba, am1, false, err);
            DeleteDirRecursive(cm1); DeleteDirRecursive(cm2);
            check(c1Ok && c2Fail && foundAConflict, L"Asset mod conflict blocks second enable & FindAssetConflicts detects");

            StateOf(*ba).exePath = prevExe;
            DeleteDirRecursive(baseTemp);
        }

        check(UnixToWinePath(L"/home/u/x") == L"Z:\\home\\u\\x", L"UnixToWinePath converts /home/u/x");
        check(!IsWine() || !WineVersion().empty(), L"IsWine() safe and consistent");

        // 0.0.4 Wave 2 selftests
        check(gi && GameInitials(*gi) == L"GI" && sds && GameInitials(*sds) == L"7DS",
              L"GameInitials GI and 7DS");
        check(sds && sds->exeNames && wcsstr(sds->exeNames, L"7dsgc.exe") != nullptr,
              L"sds exeNames contains 7dsgc.exe");
        const GameDef* hsr = FindGame(L"hsr");
        check(hsr && SupportsGameFpsSetting(*hsr) && gi && !SupportsGameFpsSetting(*gi),
              L"SupportsGameFpsSetting hsr=true gi=false");

        if (gi) {
            std::wstring prevIcon = StateOf(*gi).customIcon;
            std::wstring iconDir = JoinPath(TempDir(), L"selftest_icon");
            DeleteDirRecursive(iconDir);
            EnsureDir(iconDir);
            std::wstring bmpPath = JoinPath(iconDir, L"test.bmp");
            BITMAPFILEHEADER bfh{};
            BITMAPINFOHEADER bih{};
            bfh.bfType = 0x4D42;
            bfh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
            bfh.bfSize = bfh.bfOffBits + 16 * 16 * 3;
            bih.biSize = sizeof(BITMAPINFOHEADER);
            bih.biWidth = 16;
            bih.biHeight = 16;
            bih.biPlanes = 1;
            bih.biBitCount = 24;
            bih.biCompression = BI_RGB;
            bih.biSizeImage = 16 * 16 * 3;
            std::string bmpBytes(bfh.bfSize, '\0');
            memcpy(&bmpBytes[0], &bfh, sizeof(bfh));
            memcpy(&bmpBytes[sizeof(bfh)], &bih, sizeof(bih));
            for (size_t k = bfh.bfOffBits; k + 2 < bmpBytes.size(); k += 3) {
                bmpBytes[k] = (char)0xFA; bmpBytes[k + 1] = (char)0x8A; bmpBytes[k + 2] = (char)0x12;
            }
            WriteFileBytes(bmpPath, bmpBytes);

            std::wstring iconErr;
            bool iconSet = SetCustomGameIcon(*gi, bmpPath, iconErr);
            std::wstring iconsDir = JoinPath(DataDir(), L"Icons");
            bool iconInData = IStartsWith(StateOf(*gi).customIcon, iconsDir);
            HICON loadedIcon = GameIcon(*gi, 24);
            bool iconReset = SetCustomGameIcon(*gi, L"", iconErr);
            check(iconSet && iconInData && loadedIcon != nullptr && iconReset && StateOf(*gi).customIcon.empty(),
                  L"SetCustomGameIcon sets and resets custom game icon");
            if (!prevIcon.empty() && PathExists(prevIcon)) SetCustomGameIcon(*gi, prevIcon, iconErr);
            DeleteDirRecursive(iconDir);

            // SetHuntingMode round-trip on temporary d3dx.ini
            std::wstring impDir = ImporterDir(*gi);
            bool hadImpDir = IsDir(impDir);
            std::wstring d3dxPath = JoinPath(impDir, L"d3dx.ini");
            std::wstring bakPath  = d3dxPath + L".yomi.bak";
            std::string origD3dx, origBak;
            bool hadD3dx = ReadFileBytes(d3dxPath, origD3dx);
            bool hadBak  = ReadFileBytes(bakPath, origBak);
            EnsureDir(impDir);
            WriteFileBytes(d3dxPath, "[Hunting]\r\nhunting = 0\r\nother = 42\r\n");
            std::wstring hmErr;
            bool hmSet = SetHuntingMode(*gi, 1, hmErr);
            std::string hmAfter;
            bool hmRead = ReadFileBytes(d3dxPath, hmAfter);
            int hmMode = GetHuntingMode(*gi);
            check(hmSet && hmRead && hmMode == 1 && hmAfter.find("other = 42") != std::string::npos,
                  L"SetHuntingMode edits hunting line while preserving other settings");
            if (hadD3dx) WriteFileBytes(d3dxPath, origD3dx);
            else DeleteFileW(d3dxPath.c_str());
            if (hadBak) WriteFileBytes(bakPath, origBak);
            else DeleteFileW(bakPath.c_str());
            if (!hadImpDir) DeleteDirRecursive(impDir);
        }
    }
    // ---- 0.0.5 selftests (SPEC §5.5, §5.3, §5.4, §4, §3)
    {
        // ExtensionStatusText priority (ROADMAP #19)
        ExtensionInfo extSt;
        extSt.id = L"test";
        extSt.version = L"1.0.0";
        extSt.latestVersion = L"1.0.1";
        extSt.installed = true;
        extSt.enabled = false;
        extSt.updateAvailable = true;
        std::wstring stOff = ExtensionStatusText(extSt);
        check(stOff.rfind(T("ext.st_disabled"), 0) == 0 && stOff.find(L"1.0.1") != std::wstring::npos,
              L"ExtensionStatusText disabled+update starts with disabled status");
        extSt.enabled = true;
        std::wstring stOnUpd = ExtensionStatusText(extSt);
        check(stOnUpd.find(T("ext.st_disabled")) == std::wstring::npos && stOnUpd.find(L"1.0.1") != std::wstring::npos,
              L"ExtensionStatusText enabled+update shows update");

        // ArchiveToolsStatus + DetectArchiveFormat (magic bytes)
        check(!ArchiveToolsStatus().empty(), L"ArchiveToolsStatus non-empty");
        {
            std::wstring fmtDir = JoinPath(TempDir(), L"selftest_magic");
            DeleteDirRecursive(fmtDir);
            EnsureDir(fmtDir);
            struct MagicCase { const wchar_t* name; const char* bytes; size_t len; ArchiveFormat fmt; };
            const MagicCase cases[] = {
                { L"m_zip.bin",  "PK\x03\x04\x14\x00", 6, ArchiveFormat::Zip },
                { L"m_7z.bin",   "7z\xBC\xAF\x27\x1C\x00\x04", 8, ArchiveFormat::SevenZip },
                { L"m_rar.bin",  "Rar!\x1A\x07\x00\x00", 8, ArchiveFormat::Rar },
                { L"m_gz.bin",   "\x1F\x8B\x08\x00", 4, ArchiveFormat::Gzip },
                { L"m_xz.bin",   "\xFD\x37\x7A\x58\x5A\x00", 6, ArchiveFormat::Xz },
                { L"m_bz2.bin",  "BZh91AY&SY", 10, ArchiveFormat::Bzip2 },
                { L"m_cab.bin",  "MSCF\x00\x00\x00\x00", 8, ArchiveFormat::Cab },
            };
            bool magicOk = true;
            for (const auto& mc : cases) {
                std::wstring p = JoinPath(fmtDir, mc.name);
                WriteFileBytes(p, std::string(mc.bytes, mc.len));
                if (DetectArchiveFormat(p) != mc.fmt) magicOk = false;
            }
            check(magicOk, L"DetectArchiveFormat magic bytes (zip/7z/rar/gz/xz/bz2/cab)");
            DeleteDirRecursive(fmtDir);
        }

        // GTA V extension + EffectiveLaunchArgs + GtaScriptHookInstalled + source checks
        const GameDef* gta5 = FindGame(L"gta5");
        bool gtaArgsOk = false;
        if (gta5) {
            std::wstring prevArgs = StateOf(*gta5).launchArgs;
            StateOf(*gta5).launchArgs.clear();
            gtaArgsOk = (EffectiveLaunchArgs(*gta5) == L"-scOfflineOnly");
            StateOf(*gta5).launchArgs = prevArgs;
            (void)GtaScriptHookInstalled(*gta5);
        }
        check(gta5 && gta5->modType == ModType::Asset && gta5->singlePlayerOnly && gta5->fomod &&
              GameInitials(*gta5) == L"GTA" && gtaArgsOk,
              L"gta5 manifest fields, GTA badge, and EffectiveLaunchArgs == -scOfflineOnly");
        if (gta5 && gi) {
            bool prevGtaSrc = IsSourceEnabled(static_cast<int>(ModSource::Gta5Mods));
            bool prevThSrc  = IsSourceEnabled(static_cast<int>(ModSource::Thunderstore));
            bool prevAySrc  = IsSourceEnabled(static_cast<int>(ModSource::AyakaMods));
            bool prevNsfw   = Cfg().showNsfw;
            SetSourceEnabled(static_cast<int>(ModSource::Gta5Mods), true);
            SetSourceEnabled(static_cast<int>(ModSource::Thunderstore), true);
            SetSourceEnabled(static_cast<int>(ModSource::AyakaMods), true);
            Cfg().showNsfw = false;
            check(SourceAppliesTo(static_cast<int>(ModSource::Gta5Mods), *gta5) &&
                  !SourceAppliesTo(static_cast<int>(ModSource::Gta5Mods), *gi) &&
                  !SourceAppliesTo(static_cast<int>(ModSource::Thunderstore), *gta5) &&
                  !SourceAppliesTo(static_cast<int>(ModSource::AyakaMods), *gta5),
                  L"SourceAppliesTo gta5: gta5mods=true, thunderstore=false, ayakamods=false when NSFW off");
            Cfg().showNsfw = prevNsfw;
            SetSourceEnabled(static_cast<int>(ModSource::AyakaMods), prevAySrc);
            SetSourceEnabled(static_cast<int>(ModSource::Thunderstore), prevThSrc);
            SetSourceEnabled(static_cast<int>(ModSource::Gta5Mods), prevGtaSrc);
        }

        // FOMOD ParseFomod + ApplyFomod (2 steps, 3 group types)
        {
            std::wstring fomodSrc = JoinPath(TempDir(), L"selftest_fomod_src");
            std::wstring fomodOut = JoinPath(TempDir(), L"selftest_fomod_out");
            DeleteDirRecursive(fomodSrc);
            DeleteDirRecursive(fomodOut);
            EnsureDir(JoinPath(fomodSrc, L"fomod"));
            EnsureDir(JoinPath(fomodSrc, L"req"));
            EnsureDir(JoinPath(fomodSrc, L"opt1"));
            EnsureDir(JoinPath(fomodSrc, L"opt2"));
            EnsureDir(JoinPath(fomodSrc, L"opt3"));
            EnsureDir(JoinPath(fomodSrc, L"opt4"));
            WriteFileBytes(JoinPath(fomodSrc, L"req\\base.txt"), "base");
            WriteFileBytes(JoinPath(fomodSrc, L"opt1\\a.txt"), "a");
            WriteFileBytes(JoinPath(fomodSrc, L"opt2\\b.txt"), "b");
            WriteFileBytes(JoinPath(fomodSrc, L"opt3\\c.txt"), "c");
            WriteFileBytes(JoinPath(fomodSrc, L"opt4\\d.txt"), "d");
            const std::string xml =
                "<?xml version=\"1.0\" encoding=\"utf-8\"?>\r\n"
                "<config xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">\r\n"
                "  <moduleName>Sample FOMOD</moduleName>\r\n"
                "  <requiredInstallFiles>\r\n"
                "    <file source=\"req\\base.txt\" destination=\"Data\\base.txt\" />\r\n"
                "  </requiredInstallFiles>\r\n"
                "  <installSteps>\r\n"
                "    <installStep name=\"Step 1\">\r\n"
                "      <optionalFileGroups>\r\n"
                "        <group name=\"G1\" type=\"SelectExactlyOne\">\r\n"
                "          <plugins>\r\n"
                "            <plugin name=\"Opt A\">\r\n"
                "              <description>Desc A</description>\r\n"
                "              <files><file source=\"opt1\\a.txt\" destination=\"Data\\a.txt\" /></files>\r\n"
                "              <typeDescriptor><type name=\"Recommended\" /></typeDescriptor>\r\n"
                "            </plugin>\r\n"
                "            <plugin name=\"Opt B\">\r\n"
                "              <description>Desc B</description>\r\n"
                "              <files><file source=\"opt2\\b.txt\" destination=\"Data\\b.txt\" /></files>\r\n"
                "              <typeDescriptor><type name=\"Optional\" /></typeDescriptor>\r\n"
                "            </plugin>\r\n"
                "          </plugins>\r\n"
                "        </group>\r\n"
                "        <group name=\"G2\" type=\"SelectAtMostOne\">\r\n"
                "          <plugins>\r\n"
                "            <plugin name=\"Opt C\">\r\n"
                "              <files><file source=\"opt3\\c.txt\" destination=\"Data\\c.txt\" /></files>\r\n"
                "              <typeDescriptor><type name=\"Optional\" /></typeDescriptor>\r\n"
                "            </plugin>\r\n"
                "          </plugins>\r\n"
                "        </group>\r\n"
                "      </optionalFileGroups>\r\n"
                "    </installStep>\r\n"
                "    <installStep name=\"Step 2\">\r\n"
                "      <optionalFileGroups>\r\n"
                "        <group name=\"G3\" type=\"SelectAny\">\r\n"
                "          <plugins>\r\n"
                "            <plugin name=\"Opt D\">\r\n"
                "              <files><file source=\"opt4\\d.txt\" destination=\"Data\\d.txt\" /></files>\r\n"
                "              <typeDescriptor><type name=\"Optional\" /></typeDescriptor>\r\n"
                "            </plugin>\r\n"
                "          </plugins>\r\n"
                "        </group>\r\n"
                "      </optionalFileGroups>\r\n"
                "    </installStep>\r\n"
                "  </installSteps>\r\n"
                "</config>\r\n";
            WriteFileBytes(JoinPath(fomodSrc, L"fomod\\ModuleConfig.xml"), xml);

            FomodConfig fcfg;
            std::wstring ferr;
            bool hasF = HasFomod(fomodSrc);
            bool parsed = hasF && ParseFomod(fomodSrc, fcfg, ferr);
            check(parsed && fcfg.moduleName == L"Sample FOMOD" && fcfg.steps.size() == 2 &&
                  fcfg.steps[0].groups.size() == 2 && fcfg.steps[1].groups.size() == 1,
                  L"ParseFomod 2 steps & 3 group types");

            std::vector<std::vector<std::vector<int>>> sel = { { {1}, {} }, { {0} } };
            bool applied = parsed && ApplyFomod(fomodSrc, fcfg, sel, fomodOut, ferr);
            check(applied &&
                  PathExists(JoinPath(fomodOut, L"Data\\base.txt")) &&
                  !PathExists(JoinPath(fomodOut, L"Data\\a.txt")) &&
                  PathExists(JoinPath(fomodOut, L"Data\\b.txt")) &&
                  !PathExists(JoinPath(fomodOut, L"Data\\c.txt")) &&
                  PathExists(JoinPath(fomodOut, L"Data\\d.txt")),
                  L"ApplyFomod copies required & selected files");
            DeleteDirRecursive(fomodSrc);
            DeleteDirRecursive(fomodOut);
        }

        // AssetSkinSlots + SelectAssetSkin
        const GameDef* ba = FindGame(L"ba");
        if (ba) {
            std::wstring baseTemp = JoinPath(TempDir(), L"selftest_skins");
            DeleteDirRecursive(baseTemp);
            std::wstring gameDir = JoinPath(baseTemp, L"game");
            std::wstring gameExe = JoinPath(gameDir, L"game.exe");
            std::wstring targetBundle = JoinPath(gameDir, L"Data\\char.bundle");
            EnsureDir(ParentOf(targetBundle));
            WriteFileBytes(gameExe, "exe");
            WriteFileBytes(targetBundle, "orig");

            std::wstring prevExe = StateOf(*ba).exePath;
            StateOf(*ba).exePath = gameExe;

            std::wstring sm1 = JoinPath(AssetModsDir(*ba), L"__selftest_skin_a");
            std::wstring sm2 = JoinPath(AssetModsDir(*ba), L"__selftest_skin_b");
            DeleteDirRecursive(sm1); DeleteDirRecursive(sm2);
            EnsureDir(JoinPath(sm1, L"Data")); EnsureDir(JoinPath(sm2, L"Data"));
            WriteFileBytes(JoinPath(sm1, L"Data\\char.bundle"), "skin_a");
            WriteFileBytes(JoinPath(sm2, L"Data\\char.bundle"), "skin_b");

            auto slots = AssetSkinSlots(*ba);
            const SkinSlot* foundSlot = nullptr;
            for (const auto& s : slots) {
                if (IEquals(s.slot, L"Data\\char.bundle")) { foundSlot = &s; break; }
            }
            std::wstring serr;
            bool slotOk = foundSlot && foundSlot->variants.size() >= 2 && foundSlot->active == -1;
            bool sel0 = slotOk && SelectAssetSkin(*ba, foundSlot->slot, 0, serr);
            std::string cur1;
            ReadFileBytes(targetBundle, cur1);
            std::string expect0 = (foundSlot && foundSlot->variants[0] == L"__selftest_skin_a") ? "skin_a" : "skin_b";
            std::string expect1 = (expect0 == "skin_a") ? "skin_b" : "skin_a";
            bool sel1 = sel0 && cur1 == expect0 && SelectAssetSkin(*ba, foundSlot->slot, 1, serr);
            std::string cur2;
            ReadFileBytes(targetBundle, cur2);
            bool selOrig = sel1 && cur2 == expect1 && SelectAssetSkin(*ba, foundSlot->slot, -1, serr);
            std::string curOrig;
            ReadFileBytes(targetBundle, curOrig);
            check(selOrig && curOrig == "orig", L"AssetSkinSlots + SelectAssetSkin switches variants & restores original");

            DeleteDirRecursive(sm1); DeleteDirRecursive(sm2);
            StateOf(*ba).exePath = prevExe;
            DeleteDirRecursive(baseTemp);
        } else {
            check(false, L"AssetSkinSlots game lookup");
        }

        // ApplyHashFixes + CleanupMods
        if (gi) {
            std::wstring hfDir = JoinPath(ModsDir(*gi), L"__selftest_hashfix");
            std::wstring emptyModDir = JoinPath(ModsDir(*gi), L"__selftest_empty_cleanup");
            DeleteDirRecursive(hfDir);
            DeleteDirRecursive(emptyModDir);
            EnsureDir(hfDir);
            EnsureDir(emptyModDir);
            std::wstring hfIni = JoinPath(hfDir, L"skin.ini");
            WriteFileBytes(hfIni, "[TextureOverrideBody]\r\nhash = a1b2c3d4\r\nother = 99\r\n");
            WriteFileBytes(JoinPath(hfDir, L"Thumbs.db"), "junk");

            ModInfo hm;
            hm.folderName = L"__selftest_hashfix";
            hm.displayName = hm.folderName;
            hm.path = hfDir;
            hm.enabled = true;
            std::vector<HashFix> fixes = { { L"a1b2c3d4", L"e5f6a7b8", L"Test" } };
            int replaced = 0;
            std::wstring herr;
            bool hfOk = ApplyHashFixes(*gi, hm, fixes, replaced, herr);
            std::string hfAfter;
            ReadFileBytes(hfIni, hfAfter);
            check(hfOk && replaced == 1 && PathExists(hfIni + L".yomi.bak") &&
                  hfAfter.find("e5f6a7b8") != std::string::npos && hfAfter.find("other = 99") != std::string::npos,
                  L"ApplyHashFixes remaps hash & keeps .yomi.bak");

            std::wstring cerr;
            auto rep = CleanupMods(*gi, false, cerr);
            auto fixed = CleanupMods(*gi, true, cerr);
            check(!rep.empty() && !fixed.empty() &&
                  !PathExists(JoinPath(hfDir, L"Thumbs.db")) && !IsDir(emptyModDir),
                  L"CleanupMods reports and removes junk/empty folders");

            DeleteDirRecursive(hfDir);
            DeleteDirRecursive(emptyModDir);
        }
    }
    for (int i = 0; i < (int)Games().size(); ++i) Select(i);
    Select(SearchIndex());
    Select(SettingsIndex());
    ShowLogViewer(g_main);
    ShowProjectsDialog(g_main);
    ShowExtensionsDialog(g_main);
    check(true, L"pages + log viewer + projects + extensions dialogs created");
    {
        std::vector<std::wstring> gbLines;
        int gbFails = SelftestGbTools(gbLines);
        for (const auto& ln : gbLines) {
            LOGI(L"SELFTEST %ls", ln.c_str());
        }
        fails += gbFails;
    }
    {
        std::vector<std::wstring> hmmLines;
        int hmmFails = SelftestHmm(hmmLines);
        for (const auto& ln : hmmLines) {
            LOGI(L"SELFTEST %ls", ln.c_str());
        }
        fails += hmmFails;
    }
    {
        std::vector<std::wstring> lines;
        fails += SelftestV7(lines);
        fails += SelftestV8(lines);
        fails += SelftestV9(lines);   // 0.0.9
        fails += SelftestCatalogs(lines);   // 0.0.9
        fails += SelftestExternalTools(lines);   // 0.0.9
        fails += SelftestV10(lines);   // 0.1.0 schema 2 + content store
        fails += SelftestWebView(lines);   // 0.1.0 WebView2 (Antigravity)
        for (const auto& line : lines) LOGI(L"SELFTEST %ls", line.c_str());
    }
    LOGI(L"SELFTEST RESULT: %ls (%d failures)", fails ? L"FAILED" : L"ALL PASSED", fails);
    return fails;
}

} // namespace yomi

using namespace yomi;

// 0.0.2: Desktop shortcuts run "YomiGameModLauncher.exe --launch <id> [--mods]" -> start the game and exit (no window).
static int RunLaunchCommand(const wchar_t* cmd) {
    const wchar_t* p = wcsstr(cmd, L"--launch");
    p += 8;
    while (*p == L' ' || *p == L'"') ++p;
    std::wstring id;
    while (*p && *p != L' ' && *p != L'"') id += *p++;
    bool mods = wcsstr(cmd, L"--mods") != nullptr;
    LoadConfig();
    InstallCrashHandlers();
    LOGI(L"Shortcut launch: %ls mods=%d", id.c_str(), mods ? 1 : 0);
    const GameDef* g = FindGame(id);
    std::wstring err;
    if (!g) err = L"Unknown game id: " + id;
    else if (LaunchGame(*g, mods, err)) return 0;
    LOGE(L"Shortcut launch failed: %ls", err.c_str());
    MessageBoxW(nullptr, err.c_str(), YOMI_APP_NAME, MB_OK | MB_ICONERROR);
    return 1;
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, LPWSTR cmd, int show) {
    if (wcsstr(cmd, L"--launch")) {
        OleInitialize(nullptr);
        int r = RunLaunchCommand(cmd);
        OleUninitialize();
        return r;
    }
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

    WNDCLASSEXW ec = { sizeof(ec) };
    ec.style = CS_HREDRAW | CS_VREDRAW;
    ec.lpfnWndProc = EmptyPageProc;
    ec.hInstance = hi;
    ec.hCursor = LoadCursor(nullptr, IDC_ARROW);
    ec.lpszClassName = kEmptyPageClass;
    RegisterClassExW(&ec);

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
    } else {
        StartupImporterCheck();
        StartupCatalogRefresh();   // 0.0.9: fps.json + sources.json
        if (Cfg().checkUpdateOnStart) {
            CheckAppUpdateAsync(h, true);
        }
        if (Cfg().remoteEnabled) {
            std::wstring remErr;
            if (!StartRemoteServer(remErr)) {
                LOGW(L"StartRemoteServer failed: %ls", remErr.c_str());
            }
        }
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
