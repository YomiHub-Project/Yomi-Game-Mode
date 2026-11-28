// ui.cpp - theme, owner-drawn Row control (Aniyomi/Mangayomi style), themed standard controls,
// VStack scroller, InputBox (owner: Claude). Drawing uses GDI+ for anti-aliased shapes and GDI for ClearType text.
#include "ui.h"
#include <uxtheme.h>
#include <windowsx.h>
#include <algorithm>
#include <gdiplus.h>

namespace yomi {

static Theme g_th;
Theme& Th() { return g_th; }
int S(int px) { return MulDiv(px, g_th.dpi, 96); }

COLORREF Blend(COLORREF a, COLORREF b, double t) {
    auto mix = [t](int x, int y) { return (int)(x + (y - x) * t + 0.5); };
    return RGB(mix(GetRValue(a), GetRValue(b)), mix(GetGValue(a), GetGValue(b)), mix(GetBValue(a), GetBValue(b)));
}

static bool SystemPrefersDark() {
    DWORD v = 1, sz = sizeof(v);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &sz) == ERROR_SUCCESS)
        return v == 0;
    return false;  // Windows 7/8: no app dark mode -> light
}

static HFONT MakeFont(int pt10, int weight, const wchar_t* face = L"Segoe UI") {
    LOGFONTW lf = {};
    lf.lfHeight = -MulDiv(pt10, g_th.dpi, 720);
    lf.lfWeight = weight;
    lf.lfQuality = CLEARTYPE_QUALITY;
    lf.lfCharSet = DEFAULT_CHARSET;
    wcsncpy(lf.lfFaceName, face, LF_FACESIZE - 1);
    return CreateFontIndirectW(&lf);
}

void ApplyTheme() {
    HDC dc = GetDC(nullptr);
    g_th.dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(nullptr, dc);
    int mode = Cfg().theme;
    g_th.dark = mode == 2 || (mode == 0 && SystemPrefersDark());
    if (g_th.dark) {
        g_th.bg = RGB(0x16, 0x17, 0x1B); g_th.panel = RGB(0x21, 0x23, 0x29); g_th.panelHover = RGB(0x2B, 0x2E, 0x36);
        g_th.text = RGB(0xEC, 0xED, 0xEF); g_th.subtext = RGB(0x9A, 0xA0, 0xAA); g_th.border = RGB(0x33, 0x36, 0x3E);
        g_th.danger = RGB(0xF2, 0x6D, 0x6D); g_th.success = RGB(0x4C, 0xC3, 0x8A);
    } else {
        g_th.bg = RGB(0xF4, 0xF5, 0xF8); g_th.panel = RGB(0xFF, 0xFF, 0xFF); g_th.panelHover = RGB(0xEC, 0xEE, 0xF2);
        g_th.text = RGB(0x1D, 0x1F, 0x23); g_th.subtext = RGB(0x66, 0x6D, 0x78); g_th.border = RGB(0xDE, 0xE1, 0xE6);
        g_th.danger = RGB(0xD6, 0x3B, 0x3B); g_th.success = RGB(0x1E, 0x9E, 0x5E);
    }
    g_th.accent = RGB(0x7C, 0x5C, 0xFF);     // Yomi purple (pages override with the game accent)
    g_th.accentText = RGB(0xFF, 0xFF, 0xFF);
    if (g_th.bgBrush) DeleteObject(g_th.bgBrush);
    if (g_th.panelBrush) DeleteObject(g_th.panelBrush);
    g_th.bgBrush = CreateSolidBrush(g_th.bg);
    g_th.panelBrush = CreateSolidBrush(g_th.panel);
    HFONT* fonts[] = { &g_th.font, &g_th.fontBold, &g_th.fontTitle, &g_th.fontSmall, &g_th.fontHeader };
    for (auto f : fonts) if (*f) { DeleteObject(*f); *f = nullptr; }
    g_th.font = MakeFont(95, FW_NORMAL);
    g_th.fontBold = MakeFont(95, FW_SEMIBOLD);
    g_th.fontTitle = MakeFont(170, FW_SEMIBOLD);
    g_th.fontSmall = MakeFont(85, FW_NORMAL);
    g_th.fontHeader = MakeFont(90, FW_BOLD);
}

void SetFont(HWND h, HFONT f) { SendMessageW(h, WM_SETFONT, (WPARAM)(f ? f : g_th.font), TRUE); }

// ---------------------------------------------------------------- Row control
struct RowData {
    RowKind kind;
    std::wstring title, subtitle, value;
    bool primary = false, toggle = false, hover = false, tracking = false;
    COLORREF accent = CLR_INVALID;
};
static RowData* RD(HWND h) { return (RowData*)GetPropW(h, L"YomiRow"); }

static LRESULT CALLBACK RowSubclass(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    RowData* d = RD(h);
    switch (msg) {
    case WM_MOUSEMOVE:
        if (d && !d->tracking) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, h, 0 };
            TrackMouseEvent(&tme);
            d->tracking = true; d->hover = true;
            InvalidateRect(h, nullptr, FALSE);
        }
        break;
    case WM_MOUSELEAVE:
        if (d) { d->tracking = false; d->hover = false; InvalidateRect(h, nullptr, FALSE); }
        break;
    case WM_LBUTTONUP:
        if (d && d->kind == RowKind::Toggle && GetCapture() == h) {
            POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) }; RECT rc; GetClientRect(h, &rc);
            if (PtInRect(&rc, pt)) { d->toggle = !d->toggle; InvalidateRect(h, nullptr, FALSE); }
        }
        break;
    case WM_KEYUP:
        if (d && d->kind == RowKind::Toggle && wp == VK_SPACE) { d->toggle = !d->toggle; InvalidateRect(h, nullptr, FALSE); }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, RowSubclass, 1);
        delete d;
        RemovePropW(h, L"YomiRow");
        break;
    }
    return DefSubclassProc(h, msg, wp, lp);
}

int RowPreferredHeight(RowKind kind) {
    switch (kind) {
    case RowKind::Header: return S(34);
    case RowKind::Button: return S(34);
    default: return S(58);
    }
}

HWND CreateRow(HWND parent, int id, RowKind kind, const std::wstring& title, const std::wstring& subtitle, bool primary) {
    HWND h = CreateWindowExW(0, L"BUTTON", title.c_str(), WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | (kind == RowKind::Header ? WS_DISABLED : WS_TABSTOP),
                             0, 0, 10, 10, parent, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
    auto* d = new RowData();
    d->kind = kind; d->title = title; d->subtitle = subtitle; d->primary = primary;
    SetPropW(h, L"YomiRow", d);
    SetWindowSubclass(h, RowSubclass, 1, 0);
    SetFont(h, g_th.font);
    return h;
}
void SetRowTitle(HWND row, const std::wstring& t)    { if (auto d = RD(row)) { d->title = t; SetWindowTextW(row, t.c_str()); InvalidateRect(row, nullptr, FALSE); } }
void SetRowSubtitle(HWND row, const std::wstring& s) { if (auto d = RD(row)) { d->subtitle = s; InvalidateRect(row, nullptr, FALSE); } }
void SetRowValue(HWND row, const std::wstring& v)    { if (auto d = RD(row)) { d->value = v; InvalidateRect(row, nullptr, FALSE); } }
void SetRowToggle(HWND row, bool on)                 { if (auto d = RD(row)) { d->toggle = on; InvalidateRect(row, nullptr, FALSE); } }
bool GetRowToggle(HWND row)                          { auto d = RD(row); return d && d->toggle; }
void SetRowAccent(HWND row, COLORREF a)              { if (auto d = RD(row)) { d->accent = a; InvalidateRect(row, nullptr, FALSE); } }
void SetRowEnabled(HWND row, bool en)                { EnableWindow(row, en); InvalidateRect(row, nullptr, FALSE); }

static ULONG_PTR g_gdipToken = 0;
static void EnsureGdip() {
    if (!g_gdipToken) {
        Gdiplus::GdiplusStartupInput in;
        Gdiplus::GdiplusStartup(&g_gdipToken, &in, nullptr);
    }
}
static Gdiplus::Color GC(COLORREF c, BYTE a = 255) { return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c)); }
static void RoundRectPath(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float r) {
    float d = r * 2;
    if (d > h) d = h;
    if (d > w) d = w;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
}

static void DrawRow(LPDRAWITEMSTRUCT dis, RowData* d) {
    EnsureGdip();
    RECT rc = dis->rcItem;
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    HDC mem = CreateCompatibleDC(dis->hDC);
    HBITMAP bmp = CreateCompatibleBitmap(dis->hDC, w, h);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    // Parent background
    HWND parent = GetParent(dis->hwndItem);
    HBRUSH parentBg = (HBRUSH)SendMessageW(parent, WM_CTLCOLORBTN, (WPARAM)mem, (LPARAM)dis->hwndItem);
    RECT local = { 0, 0, w, h };
    FillRect(mem, &local, parentBg ? parentBg : g_th.bgBrush);

    bool enabled = !(dis->itemState & ODS_DISABLED) || d->kind == RowKind::Header;
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    bool focused = (dis->itemState & ODS_FOCUS) != 0 && !(dis->itemState & ODS_NOFOCUSRECT);
    COLORREF accent = d->accent != CLR_INVALID ? d->accent : g_th.accent;
    COLORREF textC = enabled ? g_th.text : Blend(g_th.text, g_th.panel, 0.55);
    COLORREF subC = enabled ? g_th.subtext : Blend(g_th.subtext, g_th.panel, 0.5);

    SetBkMode(mem, TRANSPARENT);
    if (d->kind == RowKind::Header) {
        SelectObject(mem, g_th.fontHeader);
        SetTextColor(mem, accent);
        RECT tr = { S(6), 0, w - S(6), h - S(4) };
        DrawTextW(mem, d->title.c_str(), -1, &tr, DT_LEFT | DT_BOTTOM | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    } else {
        {
            Gdiplus::Graphics g(mem);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            Gdiplus::GraphicsPath path;
            float r = (float)S(d->kind == RowKind::Button ? 7 : 10);
            RoundRectPath(path, 0.5f, 0.5f, (float)w - 1.5f, (float)h - 1.5f, r);
            COLORREF fill;
            if (d->kind == RowKind::Button && d->primary)
                fill = !enabled ? Blend(g_th.panel, accent, 0.22) : pressed ? Blend(accent, RGB(0, 0, 0), 0.18) : d->hover ? Blend(accent, RGB(255, 255, 255), 0.12) : accent;
            else
                fill = pressed ? Blend(g_th.panelHover, g_th.text, 0.06) : (d->hover && enabled) ? g_th.panelHover : g_th.panel;
            Gdiplus::SolidBrush br(GC(fill));
            g.FillPath(&br, &path);
            if (!(d->kind == RowKind::Button && d->primary)) {
                Gdiplus::Pen pen(GC(focused ? accent : g_th.border), (float)(focused ? S(2) : 1));
                g.DrawPath(&pen, &path);
            }
            if (d->kind == RowKind::Toggle) {
                float tw = (float)S(40), th = (float)S(22);
                float tx = (float)w - tw - S(16), ty = (h - th) / 2.0f;
                Gdiplus::GraphicsPath tp; RoundRectPath(tp, tx, ty, tw, th, th / 2);
                COLORREF on = enabled ? accent : Blend(accent, g_th.panel, 0.6);
                Gdiplus::SolidBrush tb(GC(d->toggle ? on : Blend(g_th.border, g_th.subtext, 0.35)));
                g.FillPath(&tb, &tp);
                float kd = th - S(6);
                float kx = d->toggle ? tx + tw - kd - S(3) : tx + S(3);
                Gdiplus::SolidBrush kb(GC(RGB(255, 255, 255)));
                g.FillEllipse(&kb, kx, ty + S(3), kd, kd);
            }
        }
        if (d->kind == RowKind::Button) {
            SelectObject(mem, g_th.fontBold);
            SetTextColor(mem, d->primary ? (enabled ? g_th.accentText : subC) : textC);
            RECT tr = { S(8), 0, w - S(8), h };
            DrawTextW(mem, d->title.c_str(), -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        } else {
            int right = w - S(16);
            if (d->kind == RowKind::Toggle) right -= S(52);
            if (d->kind == RowKind::Action || d->kind == RowKind::Value) {
                SelectObject(mem, g_th.fontBold);
                SetTextColor(mem, subC);
                RECT cr = { w - S(30), 0, w - S(12), h };
                DrawTextW(mem, L"›", -1, &cr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                right = w - S(34);
            }
            if (d->kind == RowKind::Value && !d->value.empty()) {
                SelectObject(mem, g_th.font);
                SetTextColor(mem, accent);
                SIZE sz; GetTextExtentPoint32W(mem, d->value.c_str(), (int)d->value.size(), &sz);
                int vw = std::min<int>(sz.cx, w / 2);
                RECT vr = { right - vw, 0, right, h };
                DrawTextW(mem, d->value.c_str(), -1, &vr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                right -= vw + S(12);
            }
            int left = S(16);
            if (d->subtitle.empty()) {
                SelectObject(mem, g_th.font);
                SetTextColor(mem, textC);
                RECT tr = { left, 0, right, h };
                DrawTextW(mem, d->title.c_str(), -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            } else {
                SelectObject(mem, g_th.font);
                SetTextColor(mem, textC);
                RECT tr = { left, S(9), right, h / 2 + S(2) };
                DrawTextW(mem, d->title.c_str(), -1, &tr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                SelectObject(mem, g_th.fontSmall);
                SetTextColor(mem, subC);
                RECT sr = { left, h / 2 + S(2), right, h - S(4) };
                DrawTextW(mem, d->subtitle.c_str(), -1, &sr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            }
        }
    }
    BitBlt(dis->hDC, rc.left, rc.top, w, h, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

bool HandleDrawItem(LPDRAWITEMSTRUCT dis) {
    if (!dis || dis->CtlType != ODT_BUTTON) return false;
    RowData* d = RD(dis->hwndItem);
    if (!d) return false;
    DrawRow(dis, d);
    return true;
}

LRESULT HandleCtlColor(UINT msg, WPARAM wParam, LPARAM) {
    HDC dc = (HDC)wParam;
    switch (msg) {
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetTextColor(dc, g_th.text);
        SetBkColor(dc, g_th.panel);
        return (LRESULT)g_th.panelBrush;
    case WM_CTLCOLORSTATIC:
        SetTextColor(dc, g_th.text);
        SetBkColor(dc, g_th.bg);
        SetBkMode(dc, TRANSPARENT);
        return (LRESULT)g_th.bgBrush;
    case WM_CTLCOLORBTN:
    default:
        SetTextColor(dc, g_th.text);
        SetBkColor(dc, g_th.bg);
        return (LRESULT)g_th.bgBrush;
    }
}

HWND CreateLabel(HWND parent, int id, const std::wstring& text, HFONT font) {
    HWND h = CreateWindowExW(0, L"STATIC", text.c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS,
                             0, 0, 10, 10, parent, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
    SetFont(h, font ? font : g_th.font);
    return h;
}

HWND CreateEdit(HWND parent, int id, const std::wstring& text, bool multiline, bool readonly) {
    DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL;
    if (multiline) style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | WS_HSCROLL | ES_NOHIDESEL;
    if (readonly) style |= ES_READONLY;
    HWND h = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", text.c_str(), style, 0, 0, 10, 10, parent,
                             (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
    SetFont(h, g_th.font);
    if (multiline) SendMessageW(h, EM_SETLIMITTEXT, 0, 0);
    SetWindowTheme(h, g_th.dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
    MakeRoundedInput(h);
    return h;
}

// ---------------------------------------------------------------- MakeRoundedInput (0.0.5)
namespace {

constexpr UINT_PTR kRoundedSubId      = 4;
constexpr UINT_PTR kRoundedInnerSubId = 5;
constexpr const wchar_t* kRoundedProp = L"YomiRoundedData";

struct RoundedData {
    bool isCombo     = false;
    bool isEdit      = false;
    bool hover       = false;
    bool tracking    = false;
    bool lastDark    = false;
    bool inThemeSync = false;
    int  lastDpi     = 0;
    int  lastW       = 0;
    int  lastH       = 0;
    int  textH       = 17;
    HWND innerEdit   = nullptr;
};

RoundedData* GetRD(HWND h) {
    return (RoundedData*)GetPropW(h, kRoundedProp);
}

int MeasureControlTextH(HWND h) {
    int textH = S(17);
    HFONT hf = (HFONT)SendMessageW(h, WM_GETFONT, 0, 0);
    if (!hf) hf = g_th.font;
    if (hf) {
        HDC dc = GetDC(nullptr);
        if (dc) {
            HGDIOBJ old = SelectObject(dc, hf);
            TEXTMETRICW tm = {};
            if (GetTextMetricsW(dc, &tm) && tm.tmHeight > 0) textH = (int)tm.tmHeight;
            SelectObject(dc, old);
            ReleaseDC(nullptr, dc);
        }
    }
    return textH;
}

void ComputeEditPads(HWND h, RoundedData* d, int w, int hgt, int& padX, int& padY) {
    DWORD style = (DWORD)GetWindowLongPtrW(h, GWL_STYLE);
    bool multiline = (style & ES_MULTILINE) != 0;
    int targetX = S(7);
    int targetY = multiline ? S(5) : (std::max)(S(2), (hgt - (d->textH + S(2))) / 2);
    if (!multiline) targetY = (std::min)(targetY, S(8));
    padX = (w > 4) ? (std::min)(targetX, (w - 4) / 2) : 0;
    padY = (hgt > 4) ? (std::min)(targetY, (hgt - 4) / 2) : 0;
}

void ApplyRoundedRegion(HWND h, RoundedData* d, int w = -1, int hgt = -1) {
    if (!h || !IsWindow(h)) return;
    if (w < 0 || hgt < 0) {
        RECT wr{};
        if (!GetWindowRect(h, &wr)) return;
        w = wr.right - wr.left;
        hgt = wr.bottom - wr.top;
    }
    if (w <= 0 || hgt <= 0) return;
    if (d && d->lastW == w && d->lastH == hgt && d->lastDpi == g_th.dpi) return;
    if (d) { d->lastW = w; d->lastH = hgt; d->lastDpi = g_th.dpi; }
    int r = (std::max)(1, S(8));
    HRGN rgn = CreateRoundRectRgn(0, 0, w + 1, hgt + 1, r * 2, r * 2);
    if (rgn) {
        if (!SetWindowRgn(h, rgn, TRUE)) DeleteObject(rgn);
    }
}

void DrawRoundedBoxGdip(HDC mem, int w, int hgt, COLORREF bgFill, COLORREF borderCol, bool drawChevron, COLORREF arrowCol) {
    EnsureGdip();
    RECT full = { 0, 0, w, hgt };
    FillRect(mem, &full, g_th.bgBrush);
    Gdiplus::Graphics g(mem);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::GraphicsPath path;
    float r = (float)S(8);
    RoundRectPath(path, 0.5f, 0.5f, (float)w - 1.5f, (float)hgt - 1.5f, r);
    Gdiplus::SolidBrush br(GC(bgFill));
    g.FillPath(&br, &path);
    Gdiplus::Pen pen(GC(borderCol), 1.0f);
    g.DrawPath(&pen, &path);

    if (drawChevron) {
        float cx = (float)w - (float)S(14);
        float cy = (float)hgt * 0.5f;
        float dx = (float)S(4);
        float dy = (float)S(2);
        float pw = 1.35f * (float)g_th.dpi / 96.0f;
        Gdiplus::Pen ap(GC(arrowCol), pw);
        ap.SetStartCap(Gdiplus::LineCapRound);
        ap.SetEndCap(Gdiplus::LineCapRound);
        ap.SetLineJoin(Gdiplus::LineJoinRound);
        Gdiplus::PointF pts[3] = {
            { cx - dx, cy - dy },
            { cx,      cy + dy },
            { cx + dx, cy - dy }
        };
        g.DrawLines(&ap, pts, 3);
    }
}

void SyncControlTheme(HWND h, RoundedData* d) {
    if (!d || d->inThemeSync) return;
    d->inThemeSync = true;
    d->lastDark = g_th.dark;
    if (d->isEdit) {
        SetWindowTheme(h, g_th.dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
    } else if (d->isCombo) {
        SetWindowTheme(h, g_th.dark ? L"DarkMode_CFD" : L"Explorer", nullptr);
        if (d->innerEdit && IsWindow(d->innerEdit)) {
            SetWindowTheme(d->innerEdit, g_th.dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        }
    }
    d->inThemeSync = false;
}

void PaintEditNc(HWND h, RoundedData* d, WPARAM wp) {
    DWORD style = (DWORD)GetWindowLongPtrW(h, GWL_STYLE);
    if (style & (WS_VSCROLL | WS_HSCROLL)) {
        DefSubclassProc(h, WM_NCPAINT, wp, 0);
    }
    RECT wr{};
    if (!GetWindowRect(h, &wr)) return;
    int w = wr.right - wr.left, hgt = wr.bottom - wr.top;
    if (w <= 0 || hgt <= 0) return;

    RECT excl{};
    if (style & (WS_VSCROLL | WS_HSCROLL)) {
        int padX = 0, padY = 0;
        ComputeEditPads(h, d, w, hgt, padX, padY);
        excl = { padX, padY, (std::max)(padX, w - padX), (std::max)(padY, hgt - padY) };
    } else {
        GetClientRect(h, &excl);
        MapWindowPoints(h, nullptr, (LPPOINT)&excl, 2);
        OffsetRect(&excl, -wr.left, -wr.top);
    }

    HDC wdc = GetWindowDC(h);
    if (!wdc) return;
    HDC mem = CreateCompatibleDC(wdc);
    HBITMAP bmp = mem ? CreateCompatibleBitmap(wdc, w, hgt) : nullptr;
    if (mem && bmp) {
        HGDIOBJ oldBmp = SelectObject(mem, bmp);
        bool readonlyOrDisabled = (style & ES_READONLY) != 0 || !IsWindowEnabled(h);
        COLORREF fill = readonlyOrDisabled ? g_th.bg : g_th.panel;
        COLORREF border = (GetFocus() == h) ? g_th.accent : g_th.border;
        DrawRoundedBoxGdip(mem, w, hgt, fill, border, false, 0);

        int saved = SaveDC(wdc);
        ExcludeClipRect(wdc, excl.left, excl.top, excl.right, excl.bottom);
        BitBlt(wdc, 0, 0, w, hgt, mem, 0, 0, SRCCOPY);
        if (saved) RestoreDC(wdc, saved);

        SelectObject(mem, oldBmp);
    }
    if (bmp) DeleteObject(bmp);
    if (mem) DeleteDC(mem);
    ReleaseDC(h, wdc);
}

void PaintCombo(HWND h, RoundedData* d) {
    PAINTSTRUCT ps{};
    HDC dc = BeginPaint(h, &ps);
    RECT rc{};
    GetClientRect(h, &rc);
    int w = rc.right - rc.left, hgt = rc.bottom - rc.top;
    if (w > 0 && hgt > 0) {
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bmp = mem ? CreateCompatibleBitmap(dc, w, hgt) : nullptr;
        if (mem && bmp) {
            HGDIOBJ oldBmp = SelectObject(mem, bmp);
            DWORD style = (DWORD)GetWindowLongPtrW(h, GWL_STYLE);
            bool enabled = IsWindowEnabled(h) != FALSE;
            HWND foc = GetFocus();
            bool dropped = SendMessageW(h, CB_GETDROPPEDSTATE, 0, 0) != 0;
            bool focused = (foc == h) || (d->innerEdit && foc == d->innerEdit) || dropped;
            COLORREF fill = !enabled ? g_th.bg : (d->hover && !d->innerEdit ? g_th.panelHover : g_th.panel);
            COLORREF border = focused ? g_th.accent : g_th.border;
            COLORREF arrowCol = enabled ? g_th.subtext : Blend(g_th.subtext, g_th.bg, 0.5);
            DrawRoundedBoxGdip(mem, w, hgt, fill, border, true, arrowCol);

            if (!d->innerEdit) {
                bool hasStrings = !(style & (CBS_OWNERDRAWFIXED | CBS_OWNERDRAWVARIABLE)) || (style & CBS_HASSTRINGS);
                LRESULT sel = hasStrings ? SendMessageW(h, CB_GETCURSEL, 0, 0) : CB_ERR;
                if (sel != CB_ERR) {
                    LRESULT len = SendMessageW(h, CB_GETLBTEXTLEN, (WPARAM)sel, 0);
                    if (len > 0 && len != CB_ERR) {
                        std::wstring txt((size_t)len + 1, L'\0');
                        LRESULT got = SendMessageW(h, CB_GETLBTEXT, (WPARAM)sel, (LPARAM)&txt[0]);
                        if (got != CB_ERR) {
                            txt.resize((size_t)got);
                            HFONT hf = (HFONT)SendMessageW(h, WM_GETFONT, 0, 0);
                            if (!hf) hf = g_th.font;
                            HGDIOBJ oldF = hf ? SelectObject(mem, hf) : nullptr;
                            SetBkMode(mem, TRANSPARENT);
                            SetTextColor(mem, enabled ? g_th.text : Blend(g_th.text, g_th.bg, 0.5));
                            RECT tr = { S(10), 0, (std::max)(S(10), w - S(24)), hgt };
                            DrawTextW(mem, txt.c_str(), (int)txt.size(), &tr,
                                      DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                            if (oldF) SelectObject(mem, oldF);
                        }
                    }
                }
            }

            int saved = 0;
            if (d->innerEdit && IsWindow(d->innerEdit) && IsWindowVisible(d->innerEdit)) {
                RECT er{};
                GetWindowRect(d->innerEdit, &er);
                MapWindowPoints(nullptr, h, (LPPOINT)&er, 2);
                saved = SaveDC(dc);
                ExcludeClipRect(dc, er.left, er.top, er.right, er.bottom);
            }
            BitBlt(dc, 0, 0, w, hgt, mem, 0, 0, SRCCOPY);
            if (saved) RestoreDC(dc, saved);

            SelectObject(mem, oldBmp);
        }
        if (bmp) DeleteObject(bmp);
        if (mem) DeleteDC(mem);
    }
    EndPaint(h, &ps);
}

void ClampComboInnerEdit(HWND combo, RoundedData* d) {
    if (!d || !d->innerEdit || !IsWindow(d->innerEdit)) return;
    RECT cr{};
    GetClientRect(combo, &cr);
    if (cr.right <= 0 || cr.bottom <= 0) return;
    RECT er{};
    GetWindowRect(d->innerEdit, &er);
    MapWindowPoints(nullptr, combo, (LPPOINT)&er, 2);
    int minL = S(5), minT = S(3);
    int maxR = (std::max)(minL + 1, (int)cr.right - S(24));
    int maxB = (std::max)(minT + 1, (int)cr.bottom - S(3));
    int nl = (std::max)(minL, (int)er.left);
    int nt = (std::max)(minT, (int)er.top);
    int nr = (std::min)(maxR, (int)er.right);
    int nb = (std::min)(maxB, (int)er.bottom);
    if (nl != er.left || nt != er.top || nr != er.right || nb != er.bottom) {
        MoveWindow(d->innerEdit, nl, nt, (std::max)(1, nr - nl), (std::max)(1, nb - nt), TRUE);
    }
}

LRESULT CALLBACK RoundedInnerEditSubclass(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR dwRefData) {
    HWND combo = reinterpret_cast<HWND>(dwRefData);
    switch (msg) {
    case WM_SETFOCUS:
    case WM_KILLFOCUS: {
        LRESULT r = DefSubclassProc(h, msg, wp, lp);
        if (combo && IsWindow(combo)) InvalidateRect(combo, nullptr, FALSE);
        return r;
    }
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, RoundedInnerEditSubclass, kRoundedInnerSubId);
        break;
    }
    return DefSubclassProc(h, msg, wp, lp);
}

LRESULT CALLBACK RoundedSubclass(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    RoundedData* d = GetRD(h);
    switch (msg) {
    case WM_NCCALCSIZE:
        if (d && d->isEdit) {
            if (wp) {
                auto* ncp = (NCCALCSIZE_PARAMS*)lp;
                int w = ncp->rgrc[0].right - ncp->rgrc[0].left;
                int hgt = ncp->rgrc[0].bottom - ncp->rgrc[0].top;
                int padX = 0, padY = 0;
                ComputeEditPads(h, d, w, hgt, padX, padY);
                ncp->rgrc[0].left   += padX;
                ncp->rgrc[0].top    += padY;
                ncp->rgrc[0].right  -= padX;
                ncp->rgrc[0].bottom -= padY;
            } else {
                auto* rc = (RECT*)lp;
                int w = rc->right - rc->left;
                int hgt = rc->bottom - rc->top;
                int padX = 0, padY = 0;
                ComputeEditPads(h, d, w, hgt, padX, padY);
                rc->left   += padX;
                rc->top    += padY;
                rc->right  -= padX;
                rc->bottom -= padY;
            }
            return DefSubclassProc(h, msg, wp, lp);
        }
        break;

    case WM_NCPAINT:
        if (d && d->isEdit) {
            PaintEditNc(h, d, wp);
            return 0;
        }
        break;

    case WM_ERASEBKGND:
        if (d && d->isCombo) return 1;
        break;

    case WM_PAINT:
        if (d && d->isCombo) {
            PaintCombo(h, d);
            return 0;
        }
        break;

    case WM_MOUSEMOVE:
        if (d && d->isCombo && !d->tracking) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, h, 0 };
            TrackMouseEvent(&tme);
            d->tracking = true;
            d->hover = true;
            InvalidateRect(h, nullptr, FALSE);
        }
        break;

    case WM_MOUSELEAVE:
        if (d && d->isCombo) {
            d->tracking = false;
            d->hover = false;
            InvalidateRect(h, nullptr, FALSE);
        }
        break;

    case WM_SIZE: {
        LRESULT r = DefSubclassProc(h, msg, wp, lp);
        if (d) {
            if (d->isCombo) ClampComboInnerEdit(h, d);
            ApplyRoundedRegion(h, d);
            if (d->isEdit) RedrawWindow(h, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
            else InvalidateRect(h, nullptr, FALSE);
        }
        return r;
    }

    case WM_WINDOWPOSCHANGED: {
        LRESULT r = DefSubclassProc(h, msg, wp, lp);
        auto* wpos = (WINDOWPOS*)lp;
        if (d && wpos && !(wpos->flags & SWP_NOSIZE)) {
            if (d->isCombo) ClampComboInnerEdit(h, d);
            ApplyRoundedRegion(h, d);
        }
        return r;
    }

    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_ENABLE: {
        LRESULT r = DefSubclassProc(h, msg, wp, lp);
        if (d) {
            if (d->isEdit) RedrawWindow(h, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
            else { InvalidateRect(h, nullptr, FALSE); UpdateWindow(h); }
        }
        return r;
    }

    case CB_SETCURSEL:
    case CB_RESETCONTENT:
    case WM_CAPTURECHANGED: {
        LRESULT r = DefSubclassProc(h, msg, wp, lp);
        if (d && d->isCombo) {
            InvalidateRect(h, nullptr, FALSE);
            if (msg == CB_SETCURSEL) UpdateWindow(h);
        }
        return r;
    }

    case WM_SETFONT: {
        LRESULT r = DefSubclassProc(h, msg, wp, lp);
        if (d) {
            if (d->lastDark != g_th.dark) SyncControlTheme(h, d);
            if (d->isEdit) {
                d->textH = MeasureControlTextH(h);
                SetWindowPos(h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
            }
            d->lastDpi = 0;
            ApplyRoundedRegion(h, d);
            if (d->isEdit) RedrawWindow(h, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
            else InvalidateRect(h, nullptr, FALSE);
        }
        return r;
    }

    case WM_YOMI_THEME:
        if (d) {
            SyncControlTheme(h, d);
            if (d->isEdit) {
                d->textH = MeasureControlTextH(h);
                SetWindowPos(h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
            } else if (d->isCombo && d->innerEdit && IsWindow(d->innerEdit)) {
                SetFont(d->innerEdit, g_th.font);
            }
            d->lastDpi = 0;
            ApplyRoundedRegion(h, d);
            if (d->isEdit) RedrawWindow(h, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
            else InvalidateRect(h, nullptr, FALSE);
        }
        return 0;

    case WM_THEMECHANGED: {
        LRESULT r = DefSubclassProc(h, msg, wp, lp);
        if (d && !d->inThemeSync) {
            d->lastDpi = 0;
            ApplyRoundedRegion(h, d);
            if (d->isEdit) RedrawWindow(h, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
            else InvalidateRect(h, nullptr, FALSE);
        }
        return r;
    }

    case WM_NCDESTROY:
        RemoveWindowSubclass(h, RoundedSubclass, kRoundedSubId);
        delete d;
        RemovePropW(h, kRoundedProp);
        break;
    }
    return DefSubclassProc(h, msg, wp, lp);
}

} // namespace

void MakeRoundedInput(HWND ctl) {
    if (!ctl || !IsWindow(ctl)) return;

    if (RoundedData* existing = GetRD(ctl)) {
        if (existing->lastDark != g_th.dark) SyncControlTheme(ctl, existing);
        existing->lastDpi = 0;
        if (existing->isEdit) existing->textH = MeasureControlTextH(ctl);
        ApplyRoundedRegion(ctl, existing);
        if (existing->isEdit) RedrawWindow(ctl, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
        else InvalidateRect(ctl, nullptr, FALSE);
        return;
    }

    wchar_t cls[64] = {};
    GetClassNameW(ctl, cls, 64);
    bool isEdit = _wcsicmp(cls, L"EDIT") == 0;
    bool isCombo = _wcsicmp(cls, L"COMBOBOX") == 0;
    if (!isEdit && !isCombo) return;

    LONG_PTR ex = GetWindowLongPtrW(ctl, GWL_EXSTYLE);
    if (ex & WS_EX_CLIENTEDGE) SetWindowLongPtrW(ctl, GWL_EXSTYLE, ex & ~WS_EX_CLIENTEDGE);
    LONG_PTR st = GetWindowLongPtrW(ctl, GWL_STYLE);
    if (st & WS_BORDER) SetWindowLongPtrW(ctl, GWL_STYLE, st & ~WS_BORDER);

    auto* d = new RoundedData();
    d->isEdit = isEdit;
    d->isCombo = isCombo;
    d->lastDark = g_th.dark;
    if (isEdit) d->textH = MeasureControlTextH(ctl);

    if (isCombo) {
        COMBOBOXINFO cbi = {};
        cbi.cbSize = sizeof(cbi);
        if (GetComboBoxInfo(ctl, &cbi) && cbi.hwndItem && cbi.hwndItem != ctl && IsWindow(cbi.hwndItem)) {
            d->innerEdit = cbi.hwndItem;
            LONG_PTR iex = GetWindowLongPtrW(d->innerEdit, GWL_EXSTYLE);
            if (iex & WS_EX_CLIENTEDGE) SetWindowLongPtrW(d->innerEdit, GWL_EXSTYLE, iex & ~WS_EX_CLIENTEDGE);
            LONG_PTR ist = GetWindowLongPtrW(d->innerEdit, GWL_STYLE);
            if (ist & WS_BORDER) SetWindowLongPtrW(d->innerEdit, GWL_STYLE, ist & ~WS_BORDER);
            SendMessageW(d->innerEdit, EM_SETMARGINS, EC_LEFTMARGIN, MAKELONG(S(4), 0));
            SetWindowSubclass(d->innerEdit, RoundedInnerEditSubclass, kRoundedInnerSubId, (DWORD_PTR)ctl);
        }
    }

    SetPropW(ctl, kRoundedProp, d);
    SetWindowSubclass(ctl, RoundedSubclass, kRoundedSubId, 0);
    SyncControlTheme(ctl, d);
    SetWindowPos(ctl, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    if (isCombo) ClampComboInnerEdit(ctl, d);
    ApplyRoundedRegion(ctl, d);
    if (isEdit) RedrawWindow(ctl, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
    else InvalidateRect(ctl, nullptr, FALSE);
}

// Claude QA fix: header text was unreadable in dark mode -> custom-draw header item text with theme color.
static LRESULT CALLBACK LvSubclass(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_NOTIFY) {
        auto nm = (LPNMHDR)lp;
        if (nm->hwndFrom == ListView_GetHeader(h) && nm->code == NM_CUSTOMDRAW) {
            auto cd = (LPNMCUSTOMDRAW)lp;
            if (cd->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (cd->dwDrawStage == CDDS_ITEMPREPAINT) { SetTextColor(cd->hdc, g_th.text); return CDRF_DODEFAULT; }
        }
    } else if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(h, LvSubclass, 2);
    }
    return DefSubclassProc(h, msg, wp, lp);
}

void ThemeListView(HWND lv) {
    SetWindowSubclass(lv, LvSubclass, 2, 0);
    ListView_SetBkColor(lv, g_th.panel);
    ListView_SetTextBkColor(lv, g_th.panel);
    ListView_SetTextColor(lv, g_th.text);
    SetWindowTheme(lv, g_th.dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
    HWND hdr = ListView_GetHeader(lv);
    if (hdr) SetWindowTheme(hdr, g_th.dark ? L"DarkMode_ItemsView" : L"Explorer", nullptr);
    SetFont(lv, g_th.font);
    InvalidateRect(lv, nullptr, TRUE);
}

HWND CreateListView(HWND parent, int id, bool checkboxes) {
    HWND lv = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SHOWSELALWAYS | LVS_SINGLESEL,
                              0, 0, 10, 10, parent, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
    DWORD ex = LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP;
    if (checkboxes) ex |= LVS_EX_CHECKBOXES;
    ListView_SetExtendedListViewStyle(lv, ex);
    ThemeListView(lv);
    return lv;
}

int Msg(HWND owner, const std::wstring& text, UINT flags) {
    return MessageBoxW(owner, text.c_str(), YOMI_APP_NAME, flags);
}

// ---------------------------------------------------------------- VStack
void VStack::Layout(HWND host, int x, int y, int width, int viewHeight) {
    lx = x; ly = y; lw = width; lh = viewHeight;
    contentHeight = 0;
    for (auto& it : items) contentHeight += it.height + it.gapAfter;
    int maxScroll = std::max(0, contentHeight - viewHeight);
    scroll = std::max(0, std::min(scroll, maxScroll));
    SCROLLINFO si = { sizeof(si), SIF_RANGE | SIF_PAGE | SIF_POS, 0, std::max(0, contentHeight - 1), (UINT)std::max(0, viewHeight), scroll, 0 };
    SetScrollInfo(host, SB_VERT, &si, TRUE);
    HDWP dwp = BeginDeferWindowPos((int)items.size());
    int cy = y - scroll;
    for (auto& it : items) {
        if (dwp) dwp = DeferWindowPos(dwp, it.h, nullptr, x, cy, width, it.height, SWP_NOZORDER | SWP_NOACTIVATE);
        cy += it.height + it.gapAfter;
    }
    if (dwp) EndDeferWindowPos(dwp);
    InvalidateRect(host, nullptr, TRUE);
}

bool VStack::HandleScroll(HWND host, UINT msg, WPARAM wParam, LPARAM) {
    int old = scroll, line = S(40);
    if (msg == WM_MOUSEWHEEL) {
        scroll -= GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA * line * 2;
    } else if (msg == WM_VSCROLL) {
        SCROLLINFO si = { sizeof(si), SIF_ALL };
        GetScrollInfo(host, SB_VERT, &si);
        switch (LOWORD(wParam)) {
        case SB_LINEUP: scroll -= line; break;
        case SB_LINEDOWN: scroll += line; break;
        case SB_PAGEUP: scroll -= (int)si.nPage; break;
        case SB_PAGEDOWN: scroll += (int)si.nPage; break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION: scroll = si.nTrackPos; break;
        case SB_TOP: scroll = 0; break;
        case SB_BOTTOM: scroll = contentHeight; break;
        }
    } else return false;
    if (scroll != old) Layout(host, lx, ly, lw, lh);
    return true;
}

// ---------------------------------------------------------------- InputBox (modal, no resources)
struct InputCtx { std::wstring* value; bool ok = false; bool done = false; HWND edit = nullptr; };

static LRESULT CALLBACK InputProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    InputCtx* c = (InputCtx*)GetWindowLongPtrW(h, GWLP_USERDATA);
    switch (msg) {
    case WM_CREATE:
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
        return 0;
    case WM_COMMAND:
        if (!c) break;
        if (LOWORD(wp) == IDOK) {
            int n = GetWindowTextLengthW(c->edit);
            std::wstring v(n, L'\0');
            GetWindowTextW(c->edit, &v[0], n + 1);
            *c->value = v; c->ok = true; c->done = true;
        } else if (LOWORD(wp) == IDCANCEL) c->done = true;
        return 0;
    case WM_CLOSE: if (c) c->done = true; return 0;
    case WM_DRAWITEM: if (HandleDrawItem((LPDRAWITEMSTRUCT)lp)) return TRUE; break;
    case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT: case WM_CTLCOLORBTN: return HandleCtlColor(msg, wp, lp);
    case WM_ERASEBKGND: { RECT rc; GetClientRect(h, &rc); FillRect((HDC)wp, &rc, g_th.bgBrush); return 1; }
    }
    return DefWindowProcW(h, msg, wp, lp);
}

bool InputBox(HWND owner, const std::wstring& title, const std::wstring& prompt, std::wstring& value) {
    static bool reg = false;
    HINSTANCE hi = GetModuleHandleW(nullptr);
    if (!reg) {
        WNDCLASSEXW wc = { sizeof(wc) };
        wc.lpfnWndProc = InputProc; wc.hInstance = hi; wc.lpszClassName = L"YomiInputBox";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1));
        RegisterClassExW(&wc); reg = true;
    }
    InputCtx ctx; ctx.value = &value;
    int W = S(420), H = S(190);
    RECT orc; GetWindowRect(owner ? owner : GetDesktopWindow(), &orc);
    int x = orc.left + (orc.right - orc.left - W) / 2, y = orc.top + (orc.bottom - orc.top - H) / 2;
    HWND h = CreateWindowExW(WS_EX_DLGMODALFRAME, L"YomiInputBox", title.c_str(), WS_POPUP | WS_CAPTION | WS_SYSMENU,
                             x, y, W, H, owner, nullptr, hi, &ctx);
    RECT cr; GetClientRect(h, &cr);
    int cw = cr.right;
    HWND lbl = CreateLabel(h, 100, prompt);
    MoveWindow(lbl, S(16), S(14), cw - S(32), S(22), FALSE);
    ctx.edit = CreateEdit(h, 101, value);
    MoveWindow(ctx.edit, S(16), S(42), cw - S(32), S(28), FALSE);
    MakeRoundedInput(ctx.edit);
    HWND ok = CreateRow(h, IDOK, RowKind::Button, L"OK", L"", true);
    HWND cancel = CreateRow(h, IDCANCEL, RowKind::Button, Cfg().lang == 0 ? L"Huỷ" : L"Cancel");
    MoveWindow(ok, cw - S(16) - S(200) - S(8), cr.bottom - S(50), S(100), S(34), FALSE);
    MoveWindow(cancel, cw - S(16) - S(100), cr.bottom - S(50), S(100), S(34), FALSE);
    if (owner) EnableWindow(owner, FALSE);
    ShowWindow(h, SW_SHOW);
    SetFocus(ctx.edit);
    SendMessageW(ctx.edit, EM_SETSEL, 0, -1);
    MSG m;
    while (!ctx.done && GetMessageW(&m, nullptr, 0, 0)) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_RETURN && (m.hwnd == ctx.edit || IsChild(h, m.hwnd))) { SendMessageW(h, WM_COMMAND, IDOK, 0); continue; }
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE) { ctx.done = true; continue; }
        if (!IsDialogMessageW(h, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    }
    if (owner) { EnableWindow(owner, TRUE); SetForegroundWindow(owner); }
    DestroyWindow(h);
    return ctx.ok;
}

void ShutdownGdip() {
    if (g_gdipToken) { Gdiplus::GdiplusShutdown(g_gdipToken); g_gdipToken = 0; }
}
void StartupGdip() { EnsureGdip(); }

} // namespace yomi
