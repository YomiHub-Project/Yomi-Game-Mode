// Yomi-Game Mod Launcher - UI toolkit contracts (owner: Claude, implemented in ui.cpp).
// Pages (owner: Antigravity) must build their UI ONLY with these helpers + standard Win32 controls,
// so light/dark theme and DPI scaling stay consistent.
#pragma once
#include "core.h"
#include <commctrl.h>

namespace yomi {

struct Theme {
    bool     dark = false;
    COLORREF bg, panel, panelHover, text, subtext, border, accent, accentText, danger, success;
    HBRUSH   bgBrush = nullptr, panelBrush = nullptr;
    HFONT    font = nullptr, fontBold = nullptr, fontTitle = nullptr, fontSmall = nullptr, fontHeader = nullptr;
    int      dpi = 96;
};
Theme& Th();
void ApplyTheme();                 // rebuilds colors/brushes/fonts from Cfg().theme and current DPI
int  S(int px);                    // scale a 96-DPI pixel value to the current DPI
COLORREF Blend(COLORREF a, COLORREF b, double t);

// ---- Row control: an owner-drawn BUTTON used for every list-style item (Aniyomi/Mangayomi style settings rows,
// game action rows, header captions). Create with CreateRow; the parent receives normal WM_COMMAND/BN_CLICKED.
enum class RowKind {
    Header,   // section caption (not clickable)
    Action,   // title + subtitle, chevron on the right
    Toggle,   // title + subtitle, switch on the right (click flips the state automatically before WM_COMMAND)
    Value,    // title + subtitle, value text on the right (SetRowValue)
    Button,   // compact push button (primary == accent filled)
};
HWND CreateRow(HWND parent, int id, RowKind kind, const std::wstring& title,
               const std::wstring& subtitle = L"", bool primary = false);
void SetRowTitle(HWND row, const std::wstring& title);
void SetRowSubtitle(HWND row, const std::wstring& subtitle);
void SetRowValue(HWND row, const std::wstring& value);
void SetRowToggle(HWND row, bool on);
bool GetRowToggle(HWND row);
void SetRowAccent(HWND row, COLORREF accent);   // per-game accent (Button primary / Toggle on color)
void SetRowEnabled(HWND row, bool enabled);
int  RowPreferredHeight(RowKind kind);          // already DPI-scaled

// Call from every WndProc that hosts rows/controls:
//   case WM_DRAWITEM:        if (HandleDrawItem((LPDRAWITEMSTRUCT)lParam)) return TRUE; break;
//   case WM_CTLCOLORSTATIC/WM_CTLCOLOREDIT/WM_CTLCOLORLISTBOX/WM_CTLCOLORBTN: return HandleCtlColor(msg, wParam, lParam);
bool    HandleDrawItem(LPDRAWITEMSTRUCT dis);
LRESULT HandleCtlColor(UINT msg, WPARAM wParam, LPARAM lParam);

// Standard controls pre-themed (font + colors). ListView gets full-row select, double buffer, checkboxes optional.
HWND CreateLabel(HWND parent, int id, const std::wstring& text, HFONT font = nullptr);
HWND CreateEdit(HWND parent, int id, const std::wstring& text, bool multiline = false, bool readonly = false);
HWND CreateListView(HWND parent, int id, bool checkboxes);
// 0.0.5 (ui.cpp, Antigravity) - sheet: "các ô điền, ô chọn được bo tròn lại ở 4 góc". Makes an EDIT or COMBOBOX (CBS_DROPDOWNLIST /
// CBS_DROPDOWN, also the inner edit) look rounded: removes WS_EX_CLIENTEDGE/WS_BORDER, subclasses the control (SetWindowSubclass,
// comctl32 v6 - Win7 OK) and paints a 1px rounded border (radius 8 px at 96 DPI, scaled) in Theme colours in WM_NCPAINT/WM_PAINT,
// accent colour when focused, with SetWindowRgn(CreateRoundRectRgn) so the corners are really cut. Must work in light + dark theme
// and keep keyboard/IME behaviour. CreateEdit() and every CreateWindowExW(L"EDIT"/L"COMBOBOX") in ui_*.cpp must call it.
void MakeRoundedInput(HWND ctl);
// 0.0.6 (dlbar.cpp, Claude): window class of the rounded progress bar (drop-in for PROGRESS_CLASSW: same PBM_* messages).
const wchar_t* RoundProgressClass();
void ThemeListView(HWND lv);
void SetFont(HWND h, HFONT f);

// Simple modal input box (used for preset names etc.). Returns false on cancel.
bool InputBox(HWND owner, const std::wstring& title, const std::wstring& prompt, std::wstring& value);
// Themed message box wrapper (uses MessageBoxW with app title).
int  Msg(HWND owner, const std::wstring& text, UINT flags = MB_OK | MB_ICONINFORMATION);

// Scrollable vertical stack helper: lays out child HWNDs top-to-bottom with given heights and
// handles WM_VSCROLL / WM_MOUSEWHEEL for its host window.
struct VStack {
    struct Item { HWND h; int height; int gapAfter; };
    std::vector<Item> items;
    int scroll = 0, contentHeight = 0;
    int lx = 0, ly = 0, lw = 0, lh = 0;   // last layout box (used by HandleScroll to re-layout)
    void Add(HWND h, int height, int gapAfter = 0) { items.push_back({h, height, gapAfter}); }
    void Clear() { items.clear(); scroll = 0; }
    void Layout(HWND host, int x, int y, int width, int viewHeight); // positions items, updates scrollbar
    bool HandleScroll(HWND host, UINT msg, WPARAM wParam, LPARAM lParam); // returns true if handled
};

// ---- Pages (implemented by Antigravity). Each page is a child window filling the content area.
// Main window (main.cpp, Claude) creates them once, shows one at a time, forwards WM_YOMI_THEME.
HWND CreateGamePage(HWND parent);                // ui_game.cpp
void GamePage_SetGame(HWND page, int gameIndex); // index into Games()
HWND CreateSettingsPage(HWND parent);            // ui_settings.cpp (General + About sections)
void ShowGenshinTools(HWND owner);
void ShowLogViewer(HWND owner);                  // ui_settings.cpp (modeless window: refresh/copy/clear/export/open folder)
void ShowProjectsDialog(HWND owner);             // ui_settings.cpp (list of GitHub projects used, double-click opens URL)
void RegisterPageClasses(HINSTANCE hi);          // ui_game.cpp + ui_settings.cpp register their window classes here
                                                 // 0.0.2: also registers the search page class (RegisterSearchPageClass in ui_search.cpp)
// ---- 0.0.2 pages
HWND CreateSearchPage(HWND parent);              // ui_search.cpp (Antigravity): online mod search GameBanana/Nexus/ModDB/CurseForge
void SearchPage_SetGame(HWND page, int gameIndex);
void ShowExtensionsDialog(HWND owner);           // ui_settings.cpp (Antigravity): manage extensions (also reachable from Settings)
// Main window navigation (main.cpp, Claude). Pages may ask the main window to switch view:
enum class NavTarget { Game = 0, Search = 1, Settings = 2 };
void Navigate(NavTarget t, int gameIndex = -1);   // gameIndex -1 = keep current game

// Main window helpers (main.cpp, Claude)
HWND MainWindow();
void BroadcastTheme();        // re-apply theme to all windows after Cfg().theme / Cfg().lang change
void RefreshSidebar();

// ---- 0.0.6 rounded multi-download bar (ui.cpp, Antigravity; hosted at bottom of main content area in main.cpp)
// Thread-safe: DownloadBarBegin/Progress/End/Cancelled may be called from any worker thread.
HWND CreateDownloadBar(HWND parent);
int  DownloadBarPreferredHeight();   // 0 when idle (no active/queued/recent-error item), DPI-scaled when visible
int  DownloadBarBegin(const std::wstring& name, ULONGLONG total = 0);
void DownloadBarProgress(int id, ULONGLONG done, ULONGLONG total);
void DownloadBarEnd(int id, bool ok, const std::wstring& msg = L"");
bool DownloadBarCancelled(int id);

} // namespace yomi
