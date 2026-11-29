// dlbar.cpp - 0.0.6 (owner: Claude; API in ui.h written by Antigravity). Sheet "Thiết kế lại bộ giao diện": the Download bar has
// rounded corners and shows the full progress: file name, %, downloaded / total, speed, time left, queue, Cancel.
// Every HttpDownloadFile() reports here automatically (net.cpp), so mods, importers, FPS unlocker, extensions, 7-Zip and app updates
// all appear. Thread-safe: Begin/Progress/End/Cancelled may be called from any thread; the window repaints on a 250 ms timer.
#include "ui.h"
#include <mutex>
#include <algorithm>

namespace yomi {

namespace {
struct DlItem {
    int id = 0; std::wstring name, msg;
    ULONGLONG done = 0, total = 0, speedDone = 0; DWORD start = 0, speedTick = 0, endTick = 0;
    double speed = 0;   // bytes/s, smoothed
    int state = 0;      // 0 running, 1 ok, 2 failed
    bool cancel = false;
    RECT cancelRc{};
};
std::mutex g_mu;
std::vector<DlItem> g_items;
int g_nextId = 1;
HWND g_bar = nullptr;
int g_lastHeight = -1;
const int kMaxRows = 3;
const UINT_PTR kTimer = 1;
const UINT kLayoutMsg = WM_APP + 17;   // main.cpp WM_YOMI_DLBAR_LAYOUT

std::wstring Fmt(double bytes) { return FormatSize((ULONGLONG)(bytes < 0 ? 0 : bytes)); }
std::wstring Eta(ULONGLONG left, double speed) {
    if (speed < 1) return L"";
    ULONGLONG s = (ULONGLONG)(left / speed);
    wchar_t b[32];
    if (s >= 3600) swprintf_s(b, L"%llu:%02llu:%02llu", s / 3600, (s / 60) % 60, s % 60);
    else swprintf_s(b, L"%llu:%02llu", s / 60, s % 60);
    return b;
}
// rows shown: running first (oldest first), then finished ones that are still "recent" (ok 4 s, failed 10 s)
std::vector<DlItem*> Visible(int& queued) {
    std::vector<DlItem*> run, fin;
    DWORD now = GetTickCount();
    for (auto& it : g_items) {
        if (it.state == 0) run.push_back(&it);
        else if (now - it.endTick < (DWORD)(it.state == 1 ? 4000 : 10000)) fin.push_back(&it);
    }
    std::vector<DlItem*> v;
    for (auto* p : run) if ((int)v.size() < kMaxRows) v.push_back(p);
    for (auto* p : fin) if ((int)v.size() < kMaxRows) v.push_back(p);
    queued = (int)(run.size() + fin.size()) - (int)v.size();
    return v;
}
void Prune() {
    DWORD now = GetTickCount();
    g_items.erase(std::remove_if(g_items.begin(), g_items.end(), [&](const DlItem& it) {
        return it.state != 0 && now - it.endTick > 15000; }), g_items.end());
}
int RowH() { return S(46); }
int HeightLocked() {
    int q = 0; auto v = Visible(q);
    if (v.empty()) return 0;
    return S(12) + (int)v.size() * RowH() + (q > 0 ? S(18) : 0);
}
void NotifyLayout() {
    int h; { std::lock_guard<std::mutex> lk(g_mu); h = HeightLocked(); }
    if (h != g_lastHeight && g_bar) { g_lastHeight = h; PostMessageW(GetParent(g_bar), kLayoutMsg, 0, 0); }
}

void Paint(HWND w, HDC dc) {
    RECT rc; GetClientRect(w, &rc);
    Theme& t = Th();
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
    HGDIOBJ ob = SelectObject(mem, bmp);
    FillRect(mem, &rc, t.bgBrush);
    int r = S(14);
    HBRUSH panel = CreateSolidBrush(t.panel);
    HPEN pen = CreatePen(PS_SOLID, 1, t.border);
    HGDIOBJ obr = SelectObject(mem, panel), opn = SelectObject(mem, pen);
    RoundRect(mem, 0, 0, rc.right, rc.bottom, r, r);
    SetBkMode(mem, TRANSPARENT);
    std::lock_guard<std::mutex> lk(g_mu);
    int q = 0; auto v = Visible(q);
    int y = S(6);
    for (auto* it : v) {
        int x = S(14), right = rc.right - S(14);
        // cancel "✕" (running) / state mark
        RECT cx = { right - S(22), y + S(4), right, y + S(26) };
        it->cancelRc = it->state == 0 ? cx : RECT{};
        SelectObject(mem, t.fontBold);
        SetTextColor(mem, it->state == 2 ? t.danger : it->state == 1 ? t.success : t.subtext);
        DrawTextW(mem, it->state == 0 ? (it->cancel ? L"…" : L"✕") : it->state == 1 ? L"✓" : L"!", -1, &cx, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        // name
        RECT nr = { x, y + S(2), right - S(220), y + S(22) };
        SetTextColor(mem, t.text);
        DrawTextW(mem, it->name.c_str(), -1, &nr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        // info text
        std::wstring info;
        if (it->state == 0) {
            if (it->cancel) info = TT("dl.cancelling", L"Đang huỷ…", L"Cancelling…");
            else if (it->total) {
                int pct = (int)(it->done * 100 / it->total);
                info = std::to_wstring(pct) + L"%  ·  " + Fmt((double)it->done) + L" / " + Fmt((double)it->total);
                if (it->speed >= 1) {
                    info += L"  ·  " + Fmt(it->speed) + L"/s";
                    std::wstring e = Eta(it->total - std::min(it->done, it->total), it->speed);
                    if (!e.empty()) info += L"  ·  " + std::wstring(TT("dl.left", L"còn ", L"left ")) + e;
                }
            } else {
                info = Fmt((double)it->done);
                if (it->speed >= 1) info += L"  ·  " + Fmt(it->speed) + L"/s";
            }
        } else if (it->state == 1) info = TT("dl.done", L"Đã tải xong", L"Downloaded") + std::wstring(L"  ·  ") + Fmt((double)it->done);
        else info = it->msg.empty() ? std::wstring(TT("dl.failed", L"Tải thất bại", L"Download failed")) : it->msg;
        SelectObject(mem, t.fontSmall);
        SetTextColor(mem, it->state == 2 ? t.danger : t.subtext);
        RECT ir = { right - S(420), y + S(2), right - S(28), y + S(22) };
        DrawTextW(mem, info.c_str(), -1, &ir, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        // progress track (rounded)
        int by = y + S(28), bh = S(8);
        HBRUSH track = CreateSolidBrush(Blend(t.panel, t.text, t.dark ? 0.18 : 0.10));
        HPEN np = CreatePen(PS_NULL, 0, 0);
        HGDIOBJ op2 = SelectObject(mem, np), ob2 = SelectObject(mem, track);
        RoundRect(mem, x, by, right - S(28), by + bh, bh, bh);
        double f = it->state == 1 ? 1.0 : it->total ? std::min(1.0, (double)it->done / (double)it->total) : 0.0;
        if (it->state == 0 && !it->total) f = ((GetTickCount() / 30) % 100) / 100.0;   // unknown size: moving marker
        int fw = (int)((right - S(28) - x) * f);
        if (fw > 0) {
            HBRUSH fill = CreateSolidBrush(it->state == 2 ? t.danger : it->state == 1 ? t.success : t.accent);
            SelectObject(mem, fill);
            if (it->state == 0 && !it->total) RoundRect(mem, x + std::max(0, fw - S(60)), by, x + fw, by + bh, bh, bh);
            else RoundRect(mem, x, by, x + std::max(fw, bh), by + bh, bh, bh);
            SelectObject(mem, track); DeleteObject(fill);
        }
        SelectObject(mem, op2); SelectObject(mem, ob2); DeleteObject(track); DeleteObject(np);
        y += RowH();
    }
    if (q > 0) {
        RECT qr = { S(14), y - S(4), rc.right - S(14), y + S(14) };
        SelectObject(mem, t.fontSmall); SetTextColor(mem, t.subtext);
        std::wstring s = L"+" + std::to_wstring(q) + L" " + TT("dl.queued", L"tệp khác đang tải / chờ", L"more downloading / queued");
        DrawTextW(mem, s.c_str(), -1, &qr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    SelectObject(mem, obr); SelectObject(mem, opn);
    DeleteObject(panel); DeleteObject(pen);
    BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, ob); DeleteObject(bmp); DeleteDC(mem);
}

LRESULT CALLBACK BarProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CREATE: SetTimer(w, kTimer, 250, nullptr); return 0;
    case WM_TIMER: {
        { std::lock_guard<std::mutex> lk(g_mu); Prune(); }
        NotifyLayout();
        if (IsWindowVisible(w)) InvalidateRect(w, nullptr, FALSE);
        return 0;
    }
    case WM_SIZE: {
        RECT rc; GetClientRect(w, &rc);
        int r = S(14);
        SetWindowRgn(w, rc.right > 0 && rc.bottom > 0 ? CreateRoundRectRgn(0, 0, rc.right + 1, rc.bottom + 1, r, r) : nullptr, TRUE);
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps); Paint(w, dc); EndPaint(w, &ps); return 0; }
    case WM_SETCURSOR: {
        POINT p; GetCursorPos(&p); ScreenToClient(w, &p);
        std::lock_guard<std::mutex> lk(g_mu);
        for (auto& it : g_items) if (it.state == 0 && PtInRect(&it.cancelRc, p)) { SetCursor(LoadCursor(nullptr, IDC_HAND)); return TRUE; }
        break;
    }
    case WM_LBUTTONUP: {
        POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) };
        std::lock_guard<std::mutex> lk(g_mu);
        for (auto& it : g_items) if (it.state == 0 && PtInRect(&it.cancelRc, p)) { it.cancel = true; LOGI(L"Download cancelled by user: %ls", it.name.c_str()); }
        InvalidateRect(w, nullptr, FALSE);
        return 0;
    }
    case WM_YOMI_THEME: InvalidateRect(w, nullptr, FALSE); return 0;
    case WM_DESTROY: KillTimer(w, kTimer); if (g_bar == w) g_bar = nullptr; return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}
} // namespace

HWND CreateDownloadBar(HWND parent) {
    static bool reg = false;
    if (!reg) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = BarProc; wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"YomiDownloadBar"; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassW(&wc); reg = true;
    }
    g_bar = CreateWindowExW(0, L"YomiDownloadBar", L"", WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 0, 0, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
    g_lastHeight = -1;
    return g_bar;
}

int DownloadBarPreferredHeight() { std::lock_guard<std::mutex> lk(g_mu); return HeightLocked(); }

int DownloadBarBegin(const std::wstring& name, ULONGLONG total) {
    int id;
    {
        std::lock_guard<std::mutex> lk(g_mu);
        DlItem it; it.id = id = g_nextId++; it.name = name.empty() ? L"download" : name; it.total = total;
        it.start = it.speedTick = GetTickCount();
        g_items.push_back(it);
    }
    NotifyLayout();
    return id;
}

void DownloadBarProgress(int id, ULONGLONG done, ULONGLONG total) {
    std::lock_guard<std::mutex> lk(g_mu);
    for (auto& it : g_items) if (it.id == id) {
        it.done = done; if (total) it.total = total;
        DWORD now = GetTickCount();
        if (now - it.speedTick >= 500) {
            double inst = (double)(done - std::min(done, it.speedDone)) * 1000.0 / (double)(now - it.speedTick);
            it.speed = it.speed < 1 ? inst : it.speed * 0.6 + inst * 0.4;
            it.speedTick = now; it.speedDone = done;
        }
        break;
    }
}

void DownloadBarEnd(int id, bool ok, const std::wstring& msg) {
    {
        std::lock_guard<std::mutex> lk(g_mu);
        for (auto& it : g_items) if (it.id == id) { it.state = ok ? 1 : 2; it.msg = msg; it.endTick = GetTickCount(); if (ok && it.total) it.done = it.total; break; }
    }
    NotifyLayout();
}

bool DownloadBarCancelled(int id) {
    std::lock_guard<std::mutex> lk(g_mu);
    for (auto& it : g_items) if (it.id == id) return it.cancel;
    return false;
}

} // namespace yomi

// ============================================================================================================================
// 0.0.6 (Claude, chủ dự án 14:08 "thanh tiến trình vẫn chưa bo tròn"): rounded progress control used everywhere instead of the
// square msctls_progress32. Understands the PBM_* messages the pages already send (SETRANGE/SETRANGE32/SETPOS/GETPOS/DELTAPOS/
// SETSTEP/STEPIT/SETBARCOLOR/SETBKCOLOR/SETMARQUEE), so call sites only change the class name: RoundProgressClass().
// ============================================================================================================================
namespace yomi {
namespace {
struct RpState { int lo = 0, hi = 100, pos = 0, step = 10; COLORREF bar = CLR_DEFAULT, bk = CLR_DEFAULT; bool marquee = false; int mq = 0; };
LRESULT CALLBACK RoundProgProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    RpState* s = (RpState*)GetWindowLongPtrW(w, GWLP_USERDATA);
    auto clampPos = [&](int p) { return std::max(s->lo, std::min(s->hi, p)); };
    switch (m) {
    case WM_NCCREATE: SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)new RpState()); break;
    case WM_NCDESTROY: delete s; SetWindowLongPtrW(w, GWLP_USERDATA, 0); break;
    case PBM_SETRANGE: { int old = MAKELONG(s->lo, s->hi); s->lo = LOWORD(lp); s->hi = HIWORD(lp); if (s->hi <= s->lo) s->hi = s->lo + 1; s->pos = clampPos(s->pos); InvalidateRect(w, nullptr, FALSE); return old; }
    case PBM_SETRANGE32: { int old = MAKELONG(s->lo, s->hi); s->lo = (int)wp; s->hi = (int)lp; if (s->hi <= s->lo) s->hi = s->lo + 1; s->pos = clampPos(s->pos); InvalidateRect(w, nullptr, FALSE); return old; }
    case PBM_GETRANGE: if (lp) { ((PPBRANGE)lp)->iLow = s->lo; ((PPBRANGE)lp)->iHigh = s->hi; } return wp ? s->lo : s->hi;
    case PBM_SETPOS: { int old = s->pos; s->pos = clampPos((int)wp); if (old != s->pos) InvalidateRect(w, nullptr, FALSE); return old; }
    case PBM_GETPOS: return s->pos;
    case PBM_DELTAPOS: { int old = s->pos; s->pos = clampPos(s->pos + (int)wp); InvalidateRect(w, nullptr, FALSE); return old; }
    case PBM_SETSTEP: { int old = s->step; s->step = (int)wp; return old; }
    case PBM_STEPIT: { int old = s->pos; s->pos += s->step; if (s->pos > s->hi) s->pos = s->lo + (s->pos - s->hi); InvalidateRect(w, nullptr, FALSE); return old; }
    case PBM_SETBARCOLOR: { COLORREF old = s->bar; s->bar = (COLORREF)lp; InvalidateRect(w, nullptr, FALSE); return old; }
    case PBM_SETBKCOLOR: { COLORREF old = s->bk; s->bk = (COLORREF)lp; InvalidateRect(w, nullptr, FALSE); return old; }
    case PBM_SETMARQUEE: s->marquee = wp != 0; if (s->marquee) SetTimer(w, 7, lp ? (UINT)lp : 30, nullptr); else KillTimer(w, 7); InvalidateRect(w, nullptr, FALSE); return TRUE;
    case WM_TIMER: if (wp == 7) { s->mq = (s->mq + 2) % 100; InvalidateRect(w, nullptr, FALSE); } return 0;
    case WM_SIZE: { RECT rc; GetClientRect(w, &rc); int r = std::max(2, (int)rc.bottom);
        SetWindowRgn(w, rc.right > 0 && rc.bottom > 0 ? CreateRoundRectRgn(0, 0, rc.right + 1, rc.bottom + 1, r, r) : nullptr, TRUE); return 0; }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps);
        RECT rc; GetClientRect(w, &rc);
        Theme& t = Th();
        HDC mem = CreateCompatibleDC(dc); HBITMAP bmp = CreateCompatibleBitmap(dc, std::max(1L, rc.right), std::max(1L, rc.bottom));
        HGDIOBJ ob = SelectObject(mem, bmp);
        HWND parent = GetParent(w);
        HBRUSH pb = (HBRUSH)SendMessageW(parent, WM_CTLCOLORSTATIC, (WPARAM)mem, (LPARAM)w);   // parent background behind the corners
        FillRect(mem, &rc, pb ? pb : t.bgBrush);
        int r = std::max(2, (int)rc.bottom);
        COLORREF track = s->bk != CLR_DEFAULT ? s->bk : Blend(t.panel, t.text, t.dark ? 0.16 : 0.10);
        COLORREF fill = s->bar != CLR_DEFAULT ? s->bar : t.accent;
        HPEN np = (HPEN)GetStockObject(NULL_PEN); HGDIOBJ op = SelectObject(mem, np);
        HBRUSH tb = CreateSolidBrush(track); HGDIOBJ obr = SelectObject(mem, tb);
        RoundRect(mem, 0, 0, rc.right + 1, rc.bottom + 1, r, r);
        HBRUSH fb = CreateSolidBrush(fill); SelectObject(mem, fb);
        if (s->marquee) {
            int segW = std::max(r * 2, (int)rc.right / 4), x = (int)((rc.right + segW) * s->mq / 100) - segW;
            RoundRect(mem, x, 0, x + segW, rc.bottom + 1, r, r);
        } else if (s->pos > s->lo) {
            int fw = (int)((long long)rc.right * (s->pos - s->lo) / (s->hi - s->lo));
            if (fw > 0) RoundRect(mem, 0, 0, std::max(fw, r) + 1, rc.bottom + 1, r, r);
        }
        SelectObject(mem, obr); SelectObject(mem, op); DeleteObject(tb); DeleteObject(fb);
        BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, ob); DeleteObject(bmp); DeleteDC(mem);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_YOMI_THEME: InvalidateRect(w, nullptr, FALSE); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}
} // namespace

const wchar_t* RoundProgressClass() {
    static bool reg = false;
    if (!reg) {
        WNDCLASSW wc = {}; wc.lpfnWndProc = RoundProgProc; wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"YomiRoundProgress"; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassW(&wc); reg = true;
    }
    return L"YomiRoundProgress";
}
} // namespace yomi
