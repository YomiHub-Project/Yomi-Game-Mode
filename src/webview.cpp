// Yomi-Game Mod Launcher - WebView2 in-app mod browser (owner: Antigravity)
// Target: C++17, Win32 Unicode, MSVC v143 /MT & MinGW-w64 compatible, Win7 SP1+ x86/x64 & Win10+ ARM64.
// Dynamically loads WebView2Loader.dll (never statically linked) so Win7/8 or machines without
// the Evergreen WebView2 Runtime still launch cleanly and fall back to the system browser.
#include "ui.h"
#include "json.h"
#include <WebView2.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <objbase.h>
#include <shellapi.h>
#include <uxtheme.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <functional>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace yomi {

extern void NotifyGamePageRefresh();

namespace {

// ---------------------------------------------------------------- Dynamic WebView2Loader
using FnGetAvailableBrowserVersion = HRESULT(STDAPICALLTYPE*)(PCWSTR, LPWSTR*);
using FnCreateEnvironmentWithOpts  = HRESULT(STDAPICALLTYPE*)(
    PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions*,
    ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*);

std::once_flag               g_wvInitOnce;
bool                         g_wvAvailable = false;
std::wstring                 g_wvVersion;
HMODULE                      g_wvLoader = nullptr;
FnGetAvailableBrowserVersion g_fnGetVersion = nullptr;
FnCreateEnvironmentWithOpts  g_fnCreateEnv = nullptr;

// Isolated C-style helper without C++ unwindable objects so MSVC /EHsc allows __try/__except.
HRESULT GuardedGetWebViewVersion(FnGetAvailableBrowserVersion fn, LPWSTR* verOut) {
    if (!fn || !verOut) return E_POINTER;
    *verOut = nullptr;
#ifdef _MSC_VER
    __try {
        return fn(nullptr, verOut);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *verOut = nullptr;
        return E_FAIL;
    }
#else
    return fn(nullptr, verOut);
#endif
}

void InitWebViewLoader() {
    std::wstring localDll = JoinPath(ExeDir(), L"WebView2Loader.dll");
    HMODULE mod = LoadLibraryW(localDll.c_str());
    if (!mod) {
        mod = LoadLibraryW(L"WebView2Loader.dll");
    }
    if (!mod) {
        LOGI(L"WebView2Loader.dll not found (in-app browser unavailable; using system browser fallback)");
        return;
    }

    auto fnVer = reinterpret_cast<FnGetAvailableBrowserVersion>(
        reinterpret_cast<void*>(GetProcAddress(mod, "GetAvailableCoreWebView2BrowserVersionString")));
    auto fnEnv = reinterpret_cast<FnCreateEnvironmentWithOpts>(
        reinterpret_cast<void*>(GetProcAddress(mod, "CreateCoreWebView2EnvironmentWithOptions")));
    if (!fnVer || !fnEnv) {
        LOGW(L"WebView2Loader.dll missing required exports");
        FreeLibrary(mod);
        return;
    }

    LPWSTR verStr = nullptr;
    HRESULT hr = GuardedGetWebViewVersion(fnVer, &verStr);
    std::wstring ver;
    if (SUCCEEDED(hr) && verStr && verStr[0]) {
        ver = verStr;
    }
    if (verStr) {
        CoTaskMemFree(verStr);
    }

    if (ver.empty()) {
        LOGI(L"WebView2 Runtime not installed (hr=0x%08X; using system browser fallback)",
             static_cast<unsigned int>(hr));
        FreeLibrary(mod);
        return;
    }

    g_wvLoader = mod;
    g_fnGetVersion = fnVer;
    g_fnCreateEnv = fnEnv;
    g_wvVersion = std::move(ver);
    g_wvAvailable = true;
    LOGI(L"WebView2 Runtime detected: %ls", g_wvVersion.c_str());
}

// ---------------------------------------------------------------- JSON & Filename helpers
std::string JsonEscapeUtf8(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 16);
    for (unsigned char ch : s) {
        switch (ch) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b";  break;
        case '\f': out += "\\f";  break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if (ch < 0x20) {
                char hex[8];
                std::snprintf(hex, sizeof(hex), "\\u%04x", static_cast<unsigned int>(ch));
                out += hex;
            } else {
                out.push_back(static_cast<char>(ch));
            }
            break;
        }
    }
    return out;
}

std::string LocalIso8601Timestamp() {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%04u-%02u-%02uT%02u:%02u:%02u",
                  static_cast<unsigned>(st.wYear),
                  static_cast<unsigned>(st.wMonth),
                  static_cast<unsigned>(st.wDay),
                  static_cast<unsigned>(st.wHour),
                  static_cast<unsigned>(st.wMinute),
                  static_cast<unsigned>(st.wSecond));
    return std::string(buf);
}

std::wstring TrimStr(const std::wstring& s) {
    size_t b = 0;
    while (b < s.size() && std::iswspace(s[b])) ++b;
    size_t e = s.size();
    while (e > b && std::iswspace(s[e - 1])) --e;
    return s.substr(b, e - b);
}

std::wstring ToLowerStr(std::wstring s) {
    if (!s.empty()) {
        CharLowerBuffW(&s[0], static_cast<DWORD>(s.size()));
    }
    return s;
}

bool EndsWithStrI(const std::wstring& s, const std::wstring& suffix) {
    if (s.size() < suffix.size()) return false;
    return IEquals(s.substr(s.size() - suffix.size()), suffix);
}

std::wstring SanitizeWebFileName(std::wstring raw) {
    raw = FileNameOf(TrimStr(raw));
    for (wchar_t& ch : raw) {
        if (static_cast<unsigned int>(ch) < 32u || wcschr(L"\\/:*?\"<>|", ch) != nullptr) {
            ch = L'_';
        }
    }
    while (!raw.empty() && (raw.back() == L' ' || raw.back() == L'.')) {
        raw.pop_back();
    }
    if (raw.empty() || raw == L"." || raw == L"..") {
        raw = L"mod_download.zip";
    }
    return raw;
}

std::wstring FileNameFromUrl(const std::wstring& url) {
    std::wstring u = url;
    size_t q = u.find_first_of(L"?#");
    if (q != std::wstring::npos) u.resize(q);
    while (!u.empty() && (u.back() == L'/' || u.back() == L'\\')) u.pop_back();
    size_t slash = u.find_last_of(L"/\\");
    if (slash != std::wstring::npos && slash + 1 < u.size()) {
        return u.substr(slash + 1);
    }
    return L"";
}

std::wstring UniqueWebDownloadPath(const std::wstring& webDir, const std::wstring& fileName) {
    std::wstring cand = JoinPath(webDir, fileName);
    if (!PathExists(cand)) return cand;
    if (DeleteFileW(cand.c_str())) return cand;

    size_t dot = fileName.rfind(L'.');
    std::wstring stem = (dot == std::wstring::npos) ? fileName : fileName.substr(0, dot);
    std::wstring ext  = (dot == std::wstring::npos) ? L"" : fileName.substr(dot);
    for (int i = 2; i < 1000; ++i) {
        std::wstring alt = JoinPath(webDir, stem + L" (" + std::to_wstring(i) + L")" + ext);
        if (!PathExists(alt)) return alt;
    }
    return JoinPath(webDir, stem + L"_" + std::to_wstring(GetTickCount64()) + ext);
}

std::wstring GetControlText(HWND h) {
    if (!h) return L"";
    int len = GetWindowTextLengthW(h);
    if (len <= 0) return L"";
    std::wstring out(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(h, &out[0], len + 1);
    out.resize(static_cast<size_t>(len));
    return out;
}

void ApplyDwmTitleBarTheme(HWND hwnd) {
    if (!hwnd) return;
    BOOL dark = Th().dark ? TRUE : FALSE;
    if (FAILED(DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark)))) {
        DwmSetWindowAttribute(hwnd, 19, &dark, sizeof(dark));
    }
}

void CenterWindowOver(HWND hwnd, HWND owner) {
    RECT rc{}, ref{};
    GetWindowRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (owner && IsWindow(owner)) {
        GetWindowRect(owner, &ref);
    } else {
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &ref, 0);
    }
    RECT wa{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int x = ref.left + ((ref.right - ref.left) - w) / 2;
    int y = ref.top  + ((ref.bottom - ref.top) - h) / 2;
    x = std::max<int>(wa.left, std::min<int>(x, wa.right - w));
    y = std::max<int>(wa.top,  std::min<int>(y, wa.bottom - h));
    SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);
}

// ---------------------------------------------------------------- Snapshot / Install helpers
std::vector<std::wstring> CollectSubdirs(const std::wstring& root) {
    std::vector<std::wstring> dirs;
    if (root.empty() || !IsDir(root)) return dirs;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(JoinPath(root, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return dirs;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        if (fd.cFileName[0] == L'.') continue;
        if (IEquals(fd.cFileName, L"_backup") || IEquals(fd.cFileName, L"_applied") ||
            IEquals(fd.cFileName, L"_yomi_fix_backup")) {
            continue;
        }
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            dirs.push_back(JoinPath(root, fd.cFileName));
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return dirs;
}

void SnapshotGameMods(const GameDef& g, std::set<std::wstring>& scanPaths, std::set<std::wstring>& topDirs) {
    scanPaths.clear();
    topDirs.clear();
    if (g.modType == ModType::Migoto) {
        for (const auto& m : ScanMods(g)) {
            if (!m.path.empty()) scanPaths.insert(ToLowerStr(m.path));
        }
    }
    const std::wstring root = (g.modType == ModType::Asset) ? AssetModsDir(g) : ModsDir(g);
    for (const auto& d : CollectSubdirs(root)) {
        topDirs.insert(ToLowerStr(d));
    }
}

std::vector<std::wstring> FindInstalledModDirs(const GameDef& g,
                                               const std::set<std::wstring>& beforeScan,
                                               const std::set<std::wstring>& beforeDirs) {
    std::vector<std::wstring> out;
    if (g.modType == ModType::Migoto) {
        for (const auto& m : ScanMods(g)) {
            if (!m.path.empty() && beforeScan.find(ToLowerStr(m.path)) == beforeScan.end()) {
                out.push_back(m.path);
            }
        }
    }
    if (!out.empty()) return out;

    const std::wstring root = (g.modType == ModType::Asset) ? AssetModsDir(g) : ModsDir(g);
    for (const auto& d : CollectSubdirs(root)) {
        if (beforeDirs.find(ToLowerStr(d)) == beforeDirs.end()) {
            out.push_back(d);
        }
    }
    return out;
}

// ---------------------------------------------------------------- Modal Game Picker (when g == nullptr)
struct GamePickerCtx {
    std::vector<GameDef> games;
    int selected = -1;
    bool ok = false;
    bool done = false;
    HWND combo = nullptr;
};

constexpr wchar_t kGamePickerClass[] = L"YomiWebViewGamePicker";
enum { ID_PICK_COMBO = 3001 };

LRESULT CALLBACK GamePickerProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    auto* ctx = reinterpret_cast<GamePickerCtx*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE:
        SetWindowLongPtrW(h, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
        return 0;
    case WM_COMMAND:
        if (!ctx) break;
        if (LOWORD(wp) == IDOK) {
            LRESULT sel = SendMessageW(ctx->combo, CB_GETCURSEL, 0, 0);
            if (sel != CB_ERR) {
                LRESULT idx = SendMessageW(ctx->combo, CB_GETITEMDATA, static_cast<WPARAM>(sel), 0);
                if (idx >= 0 && idx < static_cast<LRESULT>(ctx->games.size())) {
                    ctx->selected = static_cast<int>(idx);
                    ctx->ok = true;
                    ctx->done = true;
                }
            }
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

bool PickTargetGameModal(HWND owner, const std::wstring& fileName, GameDef& outGame) {
    const auto& games = Games();
    if (games.empty()) {
        Msg(owner, TT("search.no_games",
                      L"Chưa có extension game nào được cài.",
                      L"No game extensions installed yet."),
            MB_OK | MB_ICONWARNING);
        return false;
    }

    static bool reg = false;
    HINSTANCE hi = GetModuleHandleW(nullptr);
    if (!reg) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = GamePickerProc;
        wc.hInstance = hi;
        wc.lpszClassName = kGamePickerClass;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1));
        wc.hIconSm = wc.hIcon;
        RegisterClassExW(&wc);
        reg = true;
    }

    GamePickerCtx ctx;
    ctx.games = games;

    int W = S(440), H = S(200);
    std::wstring title = TT("webview.pick_game_title", L"Chọn game cài mod", L"Select Game for Mod");
    HWND h = CreateWindowExW(WS_EX_DLGMODALFRAME, kGamePickerClass, title.c_str(),
                             WS_POPUP | WS_CAPTION | WS_SYSMENU,
                             0, 0, W, H, owner, nullptr, hi, &ctx);
    if (!h) return false;
    ApplyDwmTitleBarTheme(h);
    CenterWindowOver(h, owner);

    RECT cr{};
    GetClientRect(h, &cr);
    int cw = cr.right;
    std::wstring prompt = std::wstring(TT("webview.pick_game_prompt",
                                          L"Chọn game để cài mod: ",
                                          L"Select target game for: ")) + fileName;
    HWND lbl = CreateLabel(h, 100, prompt);
    MoveWindow(lbl, S(16), S(14), cw - S(32), S(24), FALSE);

    ctx.combo = CreateWindowExW(0, L"COMBOBOX", L"",
                                WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                                S(16), S(44), cw - S(32), S(220), h,
                                reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_PICK_COMBO)), hi, nullptr);
    SetFont(ctx.combo, Th().font);
    MakeRoundedInput(ctx.combo);
    for (int i = 0; i < static_cast<int>(ctx.games.size()); ++i) {
        const GameDef& gd = ctx.games[i];
        const wchar_t* gname = (Cfg().lang == 0) ? gd.nameVi : gd.nameEn;
        if (!gname || !gname[0]) gname = gd.nameEn ? gd.nameEn : (gd.nameVi ? gd.nameVi : gd.id);
        int pos = static_cast<int>(SendMessageW(ctx.combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(gname ? gname : L"")));
        if (pos >= 0) SendMessageW(ctx.combo, CB_SETITEMDATA, static_cast<WPARAM>(pos), static_cast<LPARAM>(i));
    }
    SendMessageW(ctx.combo, CB_SETCURSEL, 0, 0);

    HWND btnOk = CreateRow(h, IDOK, RowKind::Button, T("app.ok"), L"", true);
    HWND btnCancel = CreateRow(h, IDCANCEL, RowKind::Button, T("app.cancel"));
    MoveWindow(btnOk, cw - S(16) - S(208), cr.bottom - S(48), S(100), S(34), FALSE);
    MoveWindow(btnCancel, cw - S(16) - S(100), cr.bottom - S(48), S(100), S(34), FALSE);

    if (owner && IsWindow(owner)) EnableWindow(owner, FALSE);
    ShowWindow(h, SW_SHOW);
    SetFocus(ctx.combo);

    MSG m{};
    while (!ctx.done) {
        BOOL r = GetMessageW(&m, nullptr, 0, 0);
        if (r == 0) {
            PostQuitMessage(static_cast<int>(m.wParam));
            break;
        }
        if (r < 0) break;
        if (m.message == WM_KEYDOWN && m.wParam == VK_RETURN && IsChild(h, m.hwnd)) {
            SendMessageW(h, WM_COMMAND, IDOK, 0);
            continue;
        }
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE) {
            ctx.done = true;
            continue;
        }
        if (!IsDialogMessageW(h, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }

    if (owner && IsWindow(owner)) {
        EnableWindow(owner, TRUE);
        SetForegroundWindow(owner);
    }
    DestroyWindow(h);

    if (ctx.ok && ctx.selected >= 0 && ctx.selected < static_cast<int>(ctx.games.size())) {
        outGame = ctx.games[ctx.selected];
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- Pure Win32 COM callback helpers (no WRL/WIL)
class EnvCompletedHandler final : public ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler {
public:
    using Fn = std::function<HRESULT(HRESULT, ICoreWebView2Environment*)>;
    explicit EnvCompletedHandler(Fn fn) : ref_(1), fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler)) {
            *ppv = static_cast<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++ref_; }
    ULONG STDMETHODCALLTYPE Release() override { ULONG r = --ref_; if (r == 0) delete this; return r; }
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT err, ICoreWebView2Environment* res) override { return fn_(err, res); }
private:
    ~EnvCompletedHandler() = default;
    std::atomic<ULONG> ref_;
    Fn fn_;
};

class CtrlCompletedHandler final : public ICoreWebView2CreateCoreWebView2ControllerCompletedHandler {
public:
    using Fn = std::function<HRESULT(HRESULT, ICoreWebView2Controller*)>;
    explicit CtrlCompletedHandler(Fn fn) : ref_(1), fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler)) {
            *ppv = static_cast<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++ref_; }
    ULONG STDMETHODCALLTYPE Release() override { ULONG r = --ref_; if (r == 0) delete this; return r; }
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT err, ICoreWebView2Controller* res) override { return fn_(err, res); }
private:
    ~CtrlCompletedHandler() = default;
    std::atomic<ULONG> ref_;
    Fn fn_;
};

class NavCompletedHandler final : public ICoreWebView2NavigationCompletedEventHandler {
public:
    using Fn = std::function<HRESULT(ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs*)>;
    explicit NavCompletedHandler(Fn fn) : ref_(1), fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ICoreWebView2NavigationCompletedEventHandler)) {
            *ppv = static_cast<ICoreWebView2NavigationCompletedEventHandler*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++ref_; }
    ULONG STDMETHODCALLTYPE Release() override { ULONG r = --ref_; if (r == 0) delete this; return r; }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender, ICoreWebView2NavigationCompletedEventArgs* args) override {
        return fn_(sender, args);
    }
private:
    ~NavCompletedHandler() = default;
    std::atomic<ULONG> ref_;
    Fn fn_;
};

class SourceChangedHandler final : public ICoreWebView2SourceChangedEventHandler {
public:
    using Fn = std::function<HRESULT(ICoreWebView2*, ICoreWebView2SourceChangedEventArgs*)>;
    explicit SourceChangedHandler(Fn fn) : ref_(1), fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ICoreWebView2SourceChangedEventHandler)) {
            *ppv = static_cast<ICoreWebView2SourceChangedEventHandler*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++ref_; }
    ULONG STDMETHODCALLTYPE Release() override { ULONG r = --ref_; if (r == 0) delete this; return r; }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender, ICoreWebView2SourceChangedEventArgs* args) override {
        return fn_(sender, args);
    }
private:
    ~SourceChangedHandler() = default;
    std::atomic<ULONG> ref_;
    Fn fn_;
};

class TitleChangedHandler final : public ICoreWebView2DocumentTitleChangedEventHandler {
public:
    using Fn = std::function<HRESULT(ICoreWebView2*, IUnknown*)>;
    explicit TitleChangedHandler(Fn fn) : ref_(1), fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ICoreWebView2DocumentTitleChangedEventHandler)) {
            *ppv = static_cast<ICoreWebView2DocumentTitleChangedEventHandler*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++ref_; }
    ULONG STDMETHODCALLTYPE Release() override { ULONG r = --ref_; if (r == 0) delete this; return r; }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender, IUnknown* args) override {
        return fn_(sender, args);
    }
private:
    ~TitleChangedHandler() = default;
    std::atomic<ULONG> ref_;
    Fn fn_;
};

class NewWindowRequestedHandler final : public ICoreWebView2NewWindowRequestedEventHandler {
public:
    using Fn = std::function<HRESULT(ICoreWebView2*, ICoreWebView2NewWindowRequestedEventArgs*)>;
    explicit NewWindowRequestedHandler(Fn fn) : ref_(1), fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ICoreWebView2NewWindowRequestedEventHandler)) {
            *ppv = static_cast<ICoreWebView2NewWindowRequestedEventHandler*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++ref_; }
    ULONG STDMETHODCALLTYPE Release() override { ULONG r = --ref_; if (r == 0) delete this; return r; }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender, ICoreWebView2NewWindowRequestedEventArgs* args) override {
        return fn_(sender, args);
    }
private:
    ~NewWindowRequestedHandler() = default;
    std::atomic<ULONG> ref_;
    Fn fn_;
};

class DownloadStartingHandler final : public ICoreWebView2DownloadStartingEventHandler {
public:
    using Fn = std::function<HRESULT(ICoreWebView2*, ICoreWebView2DownloadStartingEventArgs*)>;
    explicit DownloadStartingHandler(Fn fn) : ref_(1), fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ICoreWebView2DownloadStartingEventHandler)) {
            *ppv = static_cast<ICoreWebView2DownloadStartingEventHandler*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++ref_; }
    ULONG STDMETHODCALLTYPE Release() override { ULONG r = --ref_; if (r == 0) delete this; return r; }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender, ICoreWebView2DownloadStartingEventArgs* args) override {
        return fn_(sender, args);
    }
private:
    ~DownloadStartingHandler() = default;
    std::atomic<ULONG> ref_;
    Fn fn_;
};

class BytesReceivedChangedHandler final : public ICoreWebView2BytesReceivedChangedEventHandler {
public:
    using Fn = std::function<HRESULT(ICoreWebView2DownloadOperation*, IUnknown*)>;
    explicit BytesReceivedChangedHandler(Fn fn) : ref_(1), fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ICoreWebView2BytesReceivedChangedEventHandler)) {
            *ppv = static_cast<ICoreWebView2BytesReceivedChangedEventHandler*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++ref_; }
    ULONG STDMETHODCALLTYPE Release() override { ULONG r = --ref_; if (r == 0) delete this; return r; }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2DownloadOperation* sender, IUnknown* args) override {
        return fn_(sender, args);
    }
private:
    ~BytesReceivedChangedHandler() = default;
    std::atomic<ULONG> ref_;
    Fn fn_;
};

class StateChangedHandler final : public ICoreWebView2StateChangedEventHandler {
public:
    using Fn = std::function<HRESULT(ICoreWebView2DownloadOperation*, IUnknown*)>;
    explicit StateChangedHandler(Fn fn) : ref_(1), fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ICoreWebView2StateChangedEventHandler)) {
            *ppv = static_cast<ICoreWebView2StateChangedEventHandler*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++ref_; }
    ULONG STDMETHODCALLTYPE Release() override { ULONG r = --ref_; if (r == 0) delete this; return r; }
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2DownloadOperation* sender, IUnknown* args) override {
        return fn_(sender, args);
    }
private:
    ~StateChangedHandler() = default;
    std::atomic<ULONG> ref_;
    Fn fn_;
};

// ---------------------------------------------------------------- Browser Window State
constexpr wchar_t kModBrowserClass[] = L"YomiModBrowserWindow";
constexpr UINT    WM_WV_INSTALL_DONE = WM_APP + 61;

enum BrowserControlId {
    ID_WV_BACK = 5101,
    ID_WV_FORWARD,
    ID_WV_RELOAD,
    ID_WV_URL,
    ID_WV_GO,
    ID_WV_OPEN_EXT,
    ID_WV_STATUS
};

struct BrowserState;

struct DownloadSession {
    ICoreWebView2DownloadOperation* op = nullptr;
    EventRegistrationToken bytesToken{};
    EventRegistrationToken stateToken{};
    int barId = 0;
    std::wstring fileName;
    std::wstring destPath;
    std::wstring dlUri;
    std::wstring pageUrl;
    ModSource src = ModSource::GameBanana;
    bool hasGame = false;
    std::wstring gameId;
    GameDef gameCopy{};
    std::weak_ptr<BrowserState> ownerState;
    bool finished = false;
};

struct InstallDonePayload {
    bool ok = false;
    std::wstring fileName;
    std::wstring err;
};

struct BrowserState {
    HWND hwnd = nullptr;
    HWND btnBack = nullptr;
    HWND btnForward = nullptr;
    HWND btnReload = nullptr;
    HWND editUrl = nullptr;
    HWND btnGo = nullptr;
    HWND btnExtBrowser = nullptr;
    HWND lblStatus = nullptr;

    ModSource src = ModSource::GameBanana;
    bool hasGame = false;
    std::wstring gameId;
    GameDef gameCopy{};
    std::wstring initialUrl;
    std::wstring currentUrl;

    bool alive = true;
    bool navBusy = false;
    bool statusStale = false;   // 0.1.0 QA #3/#6: status shows an init/error text that a loaded page should replace

    ICoreWebView2Environment* env = nullptr;
    ICoreWebView2Controller*  controller = nullptr;
    ICoreWebView2*            webview = nullptr;
    ICoreWebView2_4*          webview4 = nullptr;

    EventRegistrationToken tokNav{};
    EventRegistrationToken tokSrc{};
    EventRegistrationToken tokTitle{};
    EventRegistrationToken tokNewWin{};
    EventRegistrationToken tokDlStart{};

    std::vector<std::shared_ptr<DownloadSession>> activeDownloads;
};

HWND g_browserWnd = nullptr;

struct BrowserHolder {
    std::shared_ptr<BrowserState> st;
};

std::shared_ptr<BrowserState> GetBrowserState(HWND hwnd) {
    auto* h = reinterpret_cast<BrowserHolder*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    return h ? h->st : nullptr;
}

void SetBrowserStatus(const std::shared_ptr<BrowserState>& st, const std::wstring& msg) {
    if (!st || !st->alive || !st->lblStatus || !IsWindow(st->lblStatus)) return;
    SetWindowTextW(st->lblStatus, msg.c_str());
}

void UpdateBrowserNavButtons(const std::shared_ptr<BrowserState>& st) {
    if (!st || !st->alive) return;
    BOOL canBack = FALSE, canFwd = FALSE;
    if (st->webview) {
        st->webview->get_CanGoBack(&canBack);
        st->webview->get_CanGoForward(&canFwd);
    }
    if (st->btnBack) SetRowEnabled(st->btnBack, canBack != FALSE);
    if (st->btnForward) SetRowEnabled(st->btnForward, canFwd != FALSE);
    if (st->btnReload) SetRowEnabled(st->btnReload, st->webview != nullptr);
    if (st->btnGo) SetRowEnabled(st->btnGo, st->webview != nullptr);
}

void UpdateWebViewBackground(const std::shared_ptr<BrowserState>& st) {
    if (!st || !st->controller) return;
    ICoreWebView2Controller2* ctrl2 = nullptr;
    if (SUCCEEDED(st->controller->QueryInterface(IID_ICoreWebView2Controller2,
                                                 reinterpret_cast<void**>(&ctrl2))) && ctrl2) {
        COREWEBVIEW2_COLOR bgColor{};
        bgColor.A = 255;
        bgColor.R = GetRValue(Th().bg);
        bgColor.G = GetGValue(Th().bg);
        bgColor.B = GetBValue(Th().bg);
        ctrl2->put_DefaultBackgroundColor(bgColor);
        ctrl2->Release();
    }
}

void LayoutBrowserWindow(const std::shared_ptr<BrowserState>& st) {
    if (!st || !st->hwnd || !IsWindow(st->hwnd)) return;
    RECT rc{};
    GetClientRect(st->hwnd, &rc);
    int w = static_cast<int>(rc.right);
    int h = static_cast<int>(rc.bottom);

    int pad = S(10);
    int gap = S(6);
    int topH = S(34);
    int statusH = S(24);
    int topY = pad;

    int navW = S(34);
    int goW = S(64);
    int extW = S(176);

    int x = pad;
    if (st->btnBack)    { MoveWindow(st->btnBack, x, topY, navW, topH, TRUE); x += navW + gap; }
    if (st->btnForward) { MoveWindow(st->btnForward, x, topY, navW, topH, TRUE); x += navW + gap; }
    if (st->btnReload)  { MoveWindow(st->btnReload, x, topY, navW, topH, TRUE); x += navW + gap; }

    int rightEdge = w - pad;
    if (st->btnExtBrowser) {
        MoveWindow(st->btnExtBrowser, std::max(x, rightEdge - extW), topY, extW, topH, TRUE);
        rightEdge -= extW + gap;
    }
    if (st->btnGo) {
        MoveWindow(st->btnGo, std::max(x, rightEdge - goW), topY, goW, topH, TRUE);
        rightEdge -= goW + gap;
    }
    if (st->editUrl) {
        int editW = std::max(S(100), rightEdge - x);
        MoveWindow(st->editUrl, x, topY + S(2), editW, topH - S(4), TRUE);
    }

    int webTop = topY + topH + pad;
    int webBottom = std::max(webTop, h - statusH - S(6));
    if (st->lblStatus) {
        MoveWindow(st->lblStatus, pad, webBottom + S(3), std::max(0, w - pad * 2), statusH - S(4), TRUE);
    }

    if (st->controller) {
        RECT bounds{ 0, webTop, w, webBottom };
        st->controller->put_Bounds(bounds);
    }
}

std::wstring NormalizeInputUrl(std::wstring raw) {
    raw = TrimStr(raw);
    if (raw.empty()) return L"";
    std::wstring low = ToLowerStr(raw);
    if (low.rfind(L"http://", 0) == 0 || low.rfind(L"https://", 0) == 0 ||
        low.rfind(L"about:", 0) == 0 || low.rfind(L"file://", 0) == 0) {
        return raw;
    }
    return L"https://" + raw;
}

void NavigateBrowserTo(const std::shared_ptr<BrowserState>& st, const std::wstring& rawUrl) {
    if (!st || !st->alive) return;
    std::wstring url = NormalizeInputUrl(rawUrl);
    if (url.empty()) return;
    st->currentUrl = url;
    if (st->editUrl) SetWindowTextW(st->editUrl, url.c_str());
    if (st->webview) {
        st->webview->Navigate(url.c_str());
    } else {
        st->initialUrl = url;
    }
}

void ApplyBrowserThemeAndTexts(const std::shared_ptr<BrowserState>& st) {
    if (!st || !st->alive) return;
    ApplyDwmTitleBarTheme(st->hwnd);
    if (st->editUrl) {
        SetFont(st->editUrl, Th().font);
        SetWindowTheme(st->editUrl, Th().dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
    }
    if (st->lblStatus) SetFont(st->lblStatus, Th().fontSmall);
    if (st->btnGo) SetRowTitle(st->btnGo, TT("webview.go", L"Đi", L"Go"));
    if (st->btnExtBrowser) {
        SetRowTitle(st->btnExtBrowser, TT("webview.open_external", L"Mở trong trình duyệt", L"Open in browser"));
    }

    COLORREF acc = st->hasGame ? st->gameCopy.accent : Th().accent;
    if (st->btnGo) SetRowAccent(st->btnGo, acc);

    UpdateWebViewBackground(st);
    LayoutBrowserWindow(st);
    InvalidateRect(st->hwnd, nullptr, TRUE);
    if (st->editUrl) InvalidateRect(st->editUrl, nullptr, TRUE);
}

void StartInstallDownloadedMod(const std::shared_ptr<BrowserState>& st,
                             const std::shared_ptr<DownloadSession>& sess) {
    if (!sess) return;
    HWND hostWnd = (st && st->alive && st->hwnd && IsWindow(st->hwnd)) ? st->hwnd : MainWindow();

    GameDef targetGame{};
    if (sess->hasGame) {
        const GameDef* found = FindGame(sess->gameId);
        targetGame = found ? *found : sess->gameCopy;
    } else {
        if (!PickTargetGameModal(hostWnd, sess->fileName, targetGame)) {
            LOGI(L"WebView2 download install cancelled (no game chosen): %ls", sess->destPath.c_str());
            SetBrowserStatus(st, TT("webview.install_cancelled",
                                    L"Đã tải xong (chưa chọn game để cài).",
                                    L"Downloaded (no game selected for install)."));
            return;
        }
    }

    SetBrowserStatus(st, std::wstring(TT("webview.installing", L"Đang cài mod: ", L"Installing mod: ")) + sess->fileName);

    std::weak_ptr<BrowserState> weakSt = st;
    std::wstring filePath = sess->destPath;
    std::wstring fileName = sess->fileName;
    std::wstring pageUrl  = sess->pageUrl;
    std::wstring dlUri    = sess->dlUri;
    ModSource src         = sess->src;

    std::thread([weakSt, hostWnd, targetGame, filePath, fileName, pageUrl, dlUri, src]() {
        std::set<std::wstring> beforeScan;
        std::set<std::wstring> beforeDirs;
        bool isPakFile = EndsWithStrI(filePath, L".pak") ||
                         EndsWithStrI(filePath, L".utoc") ||
                         EndsWithStrI(filePath, L".ucas");

        if (!isPakFile || targetGame.modType == ModType::Asset) {
            SnapshotGameMods(targetGame, beforeScan, beforeDirs);
        }

        std::wstring err;
        bool ok = false;
        if (targetGame.modType == ModType::Asset) {
            ok = ImportAssetMod(targetGame, filePath, err);
        } else if (isPakFile) {
            ok = ImportPakMod(targetGame, filePath, err);
        } else {
            ok = ImportModArchive(targetGame, filePath, err);
        }

        if (ok) {
            if (!isPakFile || targetGame.modType == ModType::Asset) {
                auto newDirs = FindInstalledModDirs(targetGame, beforeScan, beforeDirs);
                const wchar_t* srcKey = ModSourceKey(static_cast<int>(src));
                for (const auto& dir : newDirs) {
                    std::wstring metaErr;
                    if (!WriteModSourceInfo(dir, srcKey, pageUrl, dlUri, fileName, metaErr)) {
                        LOGW(L"WriteModSourceInfo failed for %ls: %ls", dir.c_str(), metaErr.c_str());
                    }
                }
            }
            DeleteFileW(filePath.c_str());
            LOGI(L"WebView2 mod installed '%ls' for game '%ls'",
                 fileName.c_str(), targetGame.id ? targetGame.id : L"?");
        } else {
            LOGE(L"WebView2 mod install failed for '%ls': %ls", fileName.c_str(), err.c_str());
        }

        auto stLocked = weakSt.lock();
        if (stLocked && stLocked->alive && stLocked->hwnd && IsWindow(stLocked->hwnd)) {
            auto* payload = new InstallDonePayload{ ok, fileName, err };
            if (!PostMessageW(stLocked->hwnd, WM_WV_INSTALL_DONE, 0, reinterpret_cast<LPARAM>(payload))) {
                delete payload;
            }
        } else if (HWND mw = MainWindow()) {
            // Browser closed before install finished; notify main window on UI thread if needed.
            if (ok) {
                std::function<void()>* fn = new std::function<void()>([]() { NotifyGamePageRefresh(); });
                if (!PostMessageW(mw, WM_APP + 15, 0, reinterpret_cast<LPARAM>(fn))) {
                    delete fn;
                }
            }
            (void)hostWnd;
        }
    }).detach();
}

void CleanupDownloadSession(const std::shared_ptr<DownloadSession>& sess) {
    if (!sess || !sess->op) return;
    if (sess->bytesToken.value != 0) {
        sess->op->remove_BytesReceivedChanged(sess->bytesToken);
        sess->bytesToken.value = 0;
    }
    if (sess->stateToken.value != 0) {
        sess->op->remove_StateChanged(sess->stateToken);
        sess->stateToken.value = 0;
    }
    sess->op->Release();
    sess->op = nullptr;
}

// 0.1.0 QA #4: shared by the StateChanged event and the browser window's 250 ms poll, because on some
// Runtime builds BytesReceivedChanged/StateChanged arrive late or not at all for fast downloads.
void FinishWebDownload(const std::shared_ptr<DownloadSession>& sess, COREWEBVIEW2_DOWNLOAD_STATE dlState) {
    if (!sess || sess->finished) return;
    sess->finished = true;
    auto stLocked = sess->ownerState.lock();
    if (stLocked) {
        auto& vec = stLocked->activeDownloads;
        vec.erase(std::remove(vec.begin(), vec.end(), sess), vec.end());
    }
    CleanupDownloadSession(sess);

    if (dlState == COREWEBVIEW2_DOWNLOAD_STATE_COMPLETED) {
        DownloadBarEnd(sess->barId, true);
        LOGI(L"WebView2 download completed: %ls", sess->destPath.c_str());
        StartInstallDownloadedMod(stLocked, sess);
    } else {
        bool cancelled = DownloadBarCancelled(sess->barId);
        DownloadBarEnd(sess->barId, false,
                       cancelled ? TT("dl.cancelled", L"Đã huỷ", L"Cancelled")
                                 : TT("dl.failed", L"Tải thất bại", L"Download failed"));
        DeleteFileW(sess->destPath.c_str());
        LOGW(L"WebView2 download interrupted (cancelled=%d): %ls",
             cancelled ? 1 : 0, sess->fileName.c_str());
        SetBrowserStatus(stLocked,
                         cancelled ? TT("dl.cancelled", L"Đã huỷ", L"Cancelled")
                                   : TT("dl.failed", L"Tải thất bại", L"Download failed"));
    }
}

void PollWebDownload(const std::shared_ptr<DownloadSession>& sess) {
    if (!sess || sess->finished || !sess->op) return;
    INT64 recv = 0, tot = 0;
    sess->op->get_BytesReceived(&recv);
    sess->op->get_TotalBytesToReceive(&tot);
    DownloadBarProgress(sess->barId, recv > 0 ? static_cast<ULONGLONG>(recv) : 0ULL,
                        tot > 0 ? static_cast<ULONGLONG>(tot) : 0ULL);
    COREWEBVIEW2_DOWNLOAD_STATE dlState = COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS;
    if (SUCCEEDED(sess->op->get_State(&dlState)) && dlState != COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS) {
        FinishWebDownload(sess, dlState);
    }
}


void AttachWebViewEvents(const std::shared_ptr<BrowserState>& st) {
    if (!st || !st->webview) return;

    auto* srcHandler = new SourceChangedHandler(
        [st](ICoreWebView2* sender, ICoreWebView2SourceChangedEventArgs*) -> HRESULT {
            if (!st->alive || !sender) return S_OK;
            LPWSTR uri = nullptr;
            if (SUCCEEDED(sender->get_Source(&uri)) && uri) {
                st->currentUrl = uri;
                if (st->editUrl && IsWindow(st->editUrl) && GetFocus() != st->editUrl) {
                    SetWindowTextW(st->editUrl, uri);
                }
                CoTaskMemFree(uri);
            }
            UpdateBrowserNavButtons(st);
            return S_OK;
        });
    st->webview->add_SourceChanged(srcHandler, &st->tokSrc);
    srcHandler->Release();

    auto* titleHandler = new TitleChangedHandler(
        [st](ICoreWebView2* sender, IUnknown*) -> HRESULT {
            if (!st->alive || !sender || !st->hwnd || !IsWindow(st->hwnd)) return S_OK;
            LPWSTR title = nullptr;
            if (SUCCEEDED(sender->get_DocumentTitle(&title)) && title) {
                std::wstring full = title[0]
                    ? (std::wstring(title) + L" — " + YOMI_APP_NAME)
                    : (std::wstring(ModSourceName(static_cast<int>(st->src))) + L" — " + YOMI_APP_NAME);
                SetWindowTextW(st->hwnd, full.c_str());
                if (st->statusStale && title[0]) {   // 0.1.0 QA #3/#6: page has a real title -> drop stale init/error text
                    st->statusStale = false;
                    SetBrowserStatus(st, st->currentUrl.empty() ? std::wstring(T("app.ready")) : st->currentUrl);
                }
                CoTaskMemFree(title);
            }
            return S_OK;
        });
    st->webview->add_DocumentTitleChanged(titleHandler, &st->tokTitle);
    titleHandler->Release();

    auto* navHandler = new NavCompletedHandler(
        [st](ICoreWebView2* sender, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
            if (!st->alive) return S_OK;
            BOOL ok = TRUE;
            if (args) args->get_IsSuccess(&ok);
            if (sender) {
                LPWSTR uri = nullptr;
                if (SUCCEEDED(sender->get_Source(&uri)) && uri) {
                    st->currentUrl = uri;
                    if (st->editUrl && IsWindow(st->editUrl) && GetFocus() != st->editUrl) {
                        SetWindowTextW(st->editUrl, uri);
                    }
                    CoTaskMemFree(uri);
                }
            }
            UpdateBrowserNavButtons(st);
            if (ok) {
                st->statusStale = false;
                SetBrowserStatus(st, st->currentUrl.empty() ? std::wstring(T("app.ready")) : st->currentUrl);
            } else {
                // 0.1.0 QA #3: Cloudflare/redirect chains cancel the intermediate navigation; that is not a failure
                // of the page the user ends up on, so do not leave "Failed to load page" behind.
                COREWEBVIEW2_WEB_ERROR_STATUS werr = COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN;
                if (args) args->get_WebErrorStatus(&werr);
                if (werr == COREWEBVIEW2_WEB_ERROR_STATUS_OPERATION_CANCELED ||
                    werr == COREWEBVIEW2_WEB_ERROR_STATUS_CONNECTION_ABORTED) {
                    return S_OK;
                }
                int http = 0;
                ICoreWebView2NavigationCompletedEventArgs2* args2 = nullptr;
                if (args && SUCCEEDED(args->QueryInterface(IID_ICoreWebView2NavigationCompletedEventArgs2,
                                                           reinterpret_cast<void**>(&args2))) && args2) {
                    args2->get_HttpStatusCode(&http);
                    args2->Release();
                }
                st->statusStale = true;
                std::wstring msg = TT("webview.nav_error", L"Không tải được trang.", L"Failed to load page.");
                if (http >= 400) msg += L" (HTTP " + std::to_wstring(http) + L")";
                SetBrowserStatus(st, msg);
            }
            return S_OK;
        });
    st->webview->add_NavigationCompleted(navHandler, &st->tokNav);
    navHandler->Release();

    auto* newWinHandler = new NewWindowRequestedHandler(
        [st](ICoreWebView2* sender, ICoreWebView2NewWindowRequestedEventArgs* args) -> HRESULT {
            if (!st->alive || !args) return S_OK;
            LPWSTR uri = nullptr;
            if (SUCCEEDED(args->get_Uri(&uri)) && uri) {
                args->put_Handled(TRUE);
                if (sender && uri[0]) {
                    sender->Navigate(uri);
                }
                CoTaskMemFree(uri);
            }
            return S_OK;
        });
    st->webview->add_NewWindowRequested(newWinHandler, &st->tokNewWin);
    newWinHandler->Release();

    if (st->webview4) {
        auto* dlHandler = new DownloadStartingHandler(
            [st](ICoreWebView2* sender, ICoreWebView2DownloadStartingEventArgs* args) -> HRESULT {
                if (!st->alive || !args) return S_OK;

                ICoreWebView2DownloadOperation* op = nullptr;
                if (FAILED(args->get_DownloadOperation(&op)) || !op) return S_OK;

                LPWSTR uriPtr = nullptr;
                std::wstring dlUri;
                if (SUCCEEDED(op->get_Uri(&uriPtr)) && uriPtr) {
                    dlUri = uriPtr;
                    CoTaskMemFree(uriPtr);
                }

                LPWSTR resPtr = nullptr;
                std::wstring suggestedName;
                if (SUCCEEDED(args->get_ResultFilePath(&resPtr)) && resPtr) {
                    suggestedName = FileNameOf(resPtr);
                    CoTaskMemFree(resPtr);
                }
                if (suggestedName.empty()) {
                    suggestedName = FileNameFromUrl(dlUri);
                }
                std::wstring fileName = SanitizeWebFileName(suggestedName);

                std::wstring webDir = JoinPath(TempDir(), L"web");
                EnsureDir(webDir);
                std::wstring destPath = UniqueWebDownloadPath(webDir, fileName);

                args->put_ResultFilePath(destPath.c_str());
                args->put_Handled(TRUE);

                INT64 totalBytes = 0;
                op->get_TotalBytesToReceive(&totalBytes);
                ULONGLONG totalU64 = (totalBytes > 0) ? static_cast<ULONGLONG>(totalBytes) : 0ULL;

                std::wstring pageUrl = st->currentUrl;
                if (sender) {
                    LPWSTR srcPtr = nullptr;
                    if (SUCCEEDED(sender->get_Source(&srcPtr)) && srcPtr) {
                        if (srcPtr[0]) pageUrl = srcPtr;
                        CoTaskMemFree(srcPtr);
                    }
                }

                auto sess = std::make_shared<DownloadSession>();
                sess->op = op;  // takes ownership of initial AddRef from get_DownloadOperation
                sess->fileName = fileName;
                sess->destPath = destPath;
                sess->dlUri = dlUri;
                sess->pageUrl = pageUrl;
                sess->src = st->src;
                sess->hasGame = st->hasGame;
                sess->gameId = st->gameId;
                sess->gameCopy = st->gameCopy;
                sess->ownerState = st;
                sess->barId = DownloadBarBegin(fileName, totalU64);

                st->activeDownloads.push_back(sess);
                SetBrowserStatus(st, std::wstring(TT("webview.downloading", L"Đang tải: ", L"Downloading: ")) + fileName);
                LOGI(L"WebView2 download started: %ls -> %ls", dlUri.c_str(), destPath.c_str());

                auto* bytesHandler = new BytesReceivedChangedHandler(
                    [sess](ICoreWebView2DownloadOperation* dlOp, IUnknown*) -> HRESULT {
                        if (!dlOp || sess->finished) return S_OK;
                        INT64 recv = 0, tot = 0;
                        dlOp->get_BytesReceived(&recv);
                        dlOp->get_TotalBytesToReceive(&tot);
                        DownloadBarProgress(sess->barId,
                                            recv > 0 ? static_cast<ULONGLONG>(recv) : 0ULL,
                                            tot  > 0 ? static_cast<ULONGLONG>(tot)  : 0ULL);
                        if (DownloadBarCancelled(sess->barId)) {
                            dlOp->Cancel();
                        }
                        return S_OK;
                    });
                op->add_BytesReceivedChanged(bytesHandler, &sess->bytesToken);
                bytesHandler->Release();

                auto* stateHandler = new StateChangedHandler(
                    [sess](ICoreWebView2DownloadOperation* dlOp, IUnknown*) -> HRESULT {
                        if (!dlOp || sess->finished) return S_OK;
                        COREWEBVIEW2_DOWNLOAD_STATE dlState = COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS;
                        if (FAILED(dlOp->get_State(&dlState))) return S_OK;
                        if (dlState == COREWEBVIEW2_DOWNLOAD_STATE_IN_PROGRESS) return S_OK;
                        FinishWebDownload(sess, dlState);
                        return S_OK;
                    });
                op->add_StateChanged(stateHandler, &sess->stateToken);
                stateHandler->Release();

                return S_OK;
            });
        st->webview4->add_DownloadStarting(dlHandler, &st->tokDlStart);
        dlHandler->Release();
    }
}

void StartWebViewInit(const std::shared_ptr<BrowserState>& st) {
    if (!g_fnCreateEnv || !st || !st->alive) return;

    std::wstring userData = JoinPath(DataDir(), L"WebView2");
    EnsureDir(userData);
    SetBrowserStatus(st, TT("webview.loading", L"Đang khởi tạo trình duyệt…", L"Initializing browser…"));
    st->statusStale = true;   // 0.1.0 QA #6: SPA pages (RuneForge) may never raise NavigationCompleted quickly

    auto* envHandler = new EnvCompletedHandler(
        [st](HRESULT hr, ICoreWebView2Environment* env) -> HRESULT {
            if (!st->alive || !st->hwnd || !IsWindow(st->hwnd)) return S_OK;
            if (FAILED(hr) || !env) {
                LOGE(L"CreateCoreWebView2EnvironmentWithOptions failed (hr=0x%08X)",
                     static_cast<unsigned int>(hr));
                SetBrowserStatus(st, TT("webview.init_failed",
                                        L"Không khởi tạo được WebView2; mở bằng trình duyệt ngoài.",
                                        L"WebView2 init failed; opening in external browser."));
                OpenUrl(st->currentUrl.empty() ? st->initialUrl : st->currentUrl);
                return S_OK;
            }
            st->env = env;
            st->env->AddRef();

            auto* ctrlHandler = new CtrlCompletedHandler(
                [st](HRESULT hrCtrl, ICoreWebView2Controller* ctrl) -> HRESULT {
                    if (!st->alive || !st->hwnd || !IsWindow(st->hwnd)) {
                        if (ctrl) ctrl->Close();
                        return S_OK;
                    }
                    if (FAILED(hrCtrl) || !ctrl) {
                        LOGE(L"CreateCoreWebView2Controller failed (hr=0x%08X)",
                             static_cast<unsigned int>(hrCtrl));
                        SetBrowserStatus(st, TT("webview.init_failed",
                                                L"Không khởi tạo được WebView2.",
                                                L"WebView2 initialization failed."));
                        return S_OK;
                    }
                    st->controller = ctrl;
                    st->controller->AddRef();

                    UpdateWebViewBackground(st);
                    LayoutBrowserWindow(st);
                    st->controller->put_IsVisible(TRUE);

                    ICoreWebView2* wv = nullptr;
                    if (SUCCEEDED(st->controller->get_CoreWebView2(&wv)) && wv) {
                        st->webview = wv;
                        wv->QueryInterface(IID_ICoreWebView2_4, reinterpret_cast<void**>(&st->webview4));
                        AttachWebViewEvents(st);
                        UpdateBrowserNavButtons(st);
                        std::wstring target = !st->currentUrl.empty() ? st->currentUrl : st->initialUrl;
                        if (!target.empty()) {
                            st->webview->Navigate(target.c_str());
                        }
                    }
                    return S_OK;
                });

            HRESULT hrC = env->CreateCoreWebView2Controller(st->hwnd, ctrlHandler);
            ctrlHandler->Release();
            if (FAILED(hrC)) {
                LOGE(L"env->CreateCoreWebView2Controller returned 0x%08X", static_cast<unsigned int>(hrC));
            }
            return S_OK;
        });

    HRESULT hr = g_fnCreateEnv(nullptr, userData.c_str(), nullptr, envHandler);
    envHandler->Release();
    if (FAILED(hr)) {
        LOGE(L"CreateCoreWebView2EnvironmentWithOptions returned 0x%08X", static_cast<unsigned int>(hr));
        SetBrowserStatus(st, TT("webview.init_failed",
                                L"Không khởi tạo được WebView2; mở bằng trình duyệt ngoài.",
                                L"WebView2 init failed; opening in external browser."));
        OpenUrl(st->currentUrl.empty() ? st->initialUrl : st->currentUrl);
    }
}

LRESULT CALLBACK UrlEditSubclass(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR dwRefData) {
    if (msg == WM_KEYDOWN && wp == VK_RETURN) {
        HWND parent = reinterpret_cast<HWND>(dwRefData);
        if (parent) PostMessageW(parent, WM_COMMAND, MAKEWPARAM(ID_WV_GO, BN_CLICKED), 0);
        return 0;
    }
    if (msg == WM_CHAR && wp == L'\r') {
        return 0;
    }
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(h, UrlEditSubclass, 71);
    }
    return DefSubclassProc(h, msg, wp, lp);
}

LRESULT CALLBACK BrowserWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto st = GetBrowserState(hwnd);

    switch (msg) {
    case WM_CREATE: {
        auto* holder = reinterpret_cast<BrowserHolder*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(holder));
        st = holder ? holder->st : nullptr;
        if (!st) return -1;
        st->hwnd = hwnd;

        st->btnBack       = CreateRow(hwnd, ID_WV_BACK, RowKind::Button, L"<");
        st->btnForward    = CreateRow(hwnd, ID_WV_FORWARD, RowKind::Button, L">");
        st->btnReload     = CreateRow(hwnd, ID_WV_RELOAD, RowKind::Button, L"\x27F3");
        st->editUrl       = CreateEdit(hwnd, ID_WV_URL, st->currentUrl, false, false);
        st->btnGo         = CreateRow(hwnd, ID_WV_GO, RowKind::Button, TT("webview.go", L"Đi", L"Go"), L"", true);
        st->btnExtBrowser = CreateRow(hwnd, ID_WV_OPEN_EXT, RowKind::Button,
                                      TT("webview.open_external", L"Mở trong trình duyệt", L"Open in browser"));
        st->lblStatus     = CreateLabel(hwnd, ID_WV_STATUS, T("app.ready"), Th().fontSmall);

        SetWindowSubclass(st->editUrl, UrlEditSubclass, 71, reinterpret_cast<DWORD_PTR>(hwnd));
        SetTimer(hwnd, 1, 250, nullptr);
        ApplyBrowserThemeAndTexts(st);
        UpdateBrowserNavButtons(st);
        StartWebViewInit(st);
        return 0;
    }
    case WM_TIMER:
        if (st && wp == 1 && !st->activeDownloads.empty()) {
            auto pending = st->activeDownloads;
            for (auto& sess : pending) {
                if (sess && !sess->finished && sess->op && DownloadBarCancelled(sess->barId)) {
                    sess->op->Cancel();
                }
                PollWebDownload(sess);   // 0.1.0 QA #4
            }
        }
        return 0;
    case WM_SIZE:
        if (st) LayoutBrowserWindow(st);
        return 0;
    case WM_MOVE:
    case WM_WINDOWPOSCHANGED:
        if (st && st->controller) st->controller->NotifyParentWindowPositionChanged();
        break;
    case WM_YOMI_THEME:
        if (st) ApplyBrowserThemeAndTexts(st);
        return 0;
    case WM_ERASEBKGND: {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(reinterpret_cast<HDC>(wp), &rc, Th().bgBrush);
        return 1;
    }
    case WM_DRAWITEM:
        if (HandleDrawItem(reinterpret_cast<LPDRAWITEMSTRUCT>(lp))) return TRUE;
        break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return HandleCtlColor(msg, wp, lp);
    case WM_COMMAND: {
        if (!st) break;
        int id = LOWORD(wp);
        if (HIWORD(wp) != BN_CLICKED && HIWORD(wp) != 0) break;
        switch (id) {
        case ID_WV_BACK:
            if (st->webview) st->webview->GoBack();
            return 0;
        case ID_WV_FORWARD:
            if (st->webview) st->webview->GoForward();
            return 0;
        case ID_WV_RELOAD:
            if (st->webview) st->webview->Reload();
            return 0;
        case ID_WV_GO:
            NavigateBrowserTo(st, GetControlText(st->editUrl));
            return 0;
        case ID_WV_OPEN_EXT: {
            std::wstring u = TrimStr(GetControlText(st->editUrl));
            if (u.empty()) u = st->currentUrl;
            if (!u.empty()) OpenUrl(u);
            return 0;
        }
        default:
            break;
        }
        break;
    }
    case WM_WV_INSTALL_DONE: {
        std::unique_ptr<InstallDonePayload> res(reinterpret_cast<InstallDonePayload*>(lp));
        if (!st || !res) return 0;
        NotifyGamePageRefresh();
        if (res->ok) {
            SetBrowserStatus(st, std::wstring(T("search.install_ok")) + L" (" + res->fileName + L")");
            Msg(hwnd, std::wstring(T("search.install_ok")) + L"\n\n" + res->fileName, MB_OK | MB_ICONINFORMATION);
        } else {
            std::wstring errText = res->err.empty() ? T("search.install_fail") : res->err;
            SetBrowserStatus(st, errText);
            Msg(hwnd, std::wstring(T("search.install_fail")) + L"\n\n" + errText, MB_OK | MB_ICONERROR);
        }
        return 0;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY: {
        KillTimer(hwnd, 1);
        if (st) {
            st->alive = false;
            auto pending = std::move(st->activeDownloads);
            st->activeDownloads.clear();
            for (auto& sess : pending) {
                if (sess && !sess->finished) {
                    sess->finished = true;
                    if (sess->op) sess->op->Cancel();
                    DownloadBarEnd(sess->barId, false, TT("dl.cancelled", L"Đã huỷ", L"Cancelled"));
                    CleanupDownloadSession(sess);
                }
            }

            if (st->webview4) {
                if (st->tokDlStart.value != 0) {
                    st->webview4->remove_DownloadStarting(st->tokDlStart);
                    st->tokDlStart.value = 0;
                }
                st->webview4->Release();
                st->webview4 = nullptr;
            }
            if (st->webview) {
                if (st->tokNav.value != 0)    st->webview->remove_NavigationCompleted(st->tokNav);
                if (st->tokSrc.value != 0)    st->webview->remove_SourceChanged(st->tokSrc);
                if (st->tokTitle.value != 0)  st->webview->remove_DocumentTitleChanged(st->tokTitle);
                if (st->tokNewWin.value != 0) st->webview->remove_NewWindowRequested(st->tokNewWin);
                st->webview->Release();
                st->webview = nullptr;
            }
            if (st->controller) {
                st->controller->Close();
                st->controller->Release();
                st->controller = nullptr;
            }
            if (st->env) {
                st->env->Release();
                st->env = nullptr;
            }
        }
        auto* holder = reinterpret_cast<BrowserHolder*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        delete holder;
        if (g_browserWnd == hwnd) g_browserWnd = nullptr;
        if (HWND mw = MainWindow()) SetForegroundWindow(mw);  // A.I Brain lesson #8
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace

// ---------------------------------------------------------------- Public API (core.h)

bool WebViewAvailable() {
    std::call_once(g_wvInitOnce, InitWebViewLoader);
    return g_wvAvailable;
}

std::wstring WebViewRuntimeVersion() {
    WebViewAvailable();
    return g_wvVersion;
}

bool WriteModSourceInfo(const std::wstring& modDir, const wchar_t* sourceKey, const std::wstring& pageUrl,
                        const std::wstring& downloadUrl, const std::wstring& fileName, std::wstring& err) {
    err.clear();
    if (modDir.empty() || !EnsureDir(modDir)) {
        err = T("err.access_denied");
        LOGE(L"WriteModSourceInfo: cannot access modDir '%ls'", modDir.c_str());
        return false;
    }

    const std::string srcUtf8  = JsonEscapeUtf8(WToUtf8(sourceKey ? sourceKey : L""));
    const std::string pageUtf8 = JsonEscapeUtf8(WToUtf8(pageUrl));
    const std::string dlUtf8   = JsonEscapeUtf8(WToUtf8(downloadUrl));
    const std::string fileUtf8 = JsonEscapeUtf8(WToUtf8(fileName));
    const std::string timeUtf8 = JsonEscapeUtf8(LocalIso8601Timestamp());

    std::string json =
        "{\n"
        "  \"source\": \"" + srcUtf8 + "\",\n"
        "  \"pageUrl\": \"" + pageUtf8 + "\",\n"
        "  \"downloadUrl\": \"" + dlUtf8 + "\",\n"
        "  \"fileName\": \"" + fileUtf8 + "\",\n"
        "  \"time\": \"" + timeUtf8 + "\"\n"
        "}\n";

    std::wstring jsonPath = JoinPath(modDir, L".yomi_source.json");
    if (!WriteFileBytes(jsonPath, json)) {
        err = T("err.access_denied");
        LOGE(L"WriteModSourceInfo: failed writing %ls", jsonPath.c_str());
        return false;
    }

    std::string urlText;
    if (!pageUrl.empty()) {
        urlText = WToUtf8(pageUrl) + "\r\n";
        if (!downloadUrl.empty()) {
            urlText += WToUtf8(downloadUrl) + "\r\n";
        }
    } else if (!downloadUrl.empty()) {
        urlText = WToUtf8(downloadUrl) + "\r\n";
    } else {
        urlText = "\r\n";
    }

    std::wstring txtPath = JoinPath(modDir, L"source_url.txt");
    if (!WriteFileBytes(txtPath, urlText)) {
        err = T("err.access_denied");
        LOGE(L"WriteModSourceInfo: failed writing %ls", txtPath.c_str());
        return false;
    }

    return true;
}

void OpenModBrowser(HWND owner, const GameDef* g, ModSource src, const std::wstring& url) {
    std::wstring targetUrl = TrimStr(url);
    if (targetUrl.empty()) {
        targetUrl = ModSourceHome(static_cast<int>(src));
    }

    if (!WebViewAvailable()) {
        OpenUrl(targetUrl);
        return;
    }

    if (g_browserWnd && IsWindow(g_browserWnd)) {
        auto st = GetBrowserState(g_browserWnd);
        if (st && st->alive) {
            st->src = src;
            st->hasGame = (g != nullptr);
            st->gameId = (g && g->id) ? g->id : L"";
            if (g) st->gameCopy = *g;
            else st->gameCopy = GameDef{};
            if (st->btnGo) SetRowAccent(st->btnGo, st->hasGame ? st->gameCopy.accent : Th().accent);
            NavigateBrowserTo(st, targetUrl);
        }
        if (IsIconic(g_browserWnd)) ShowWindow(g_browserWnd, SW_RESTORE);
        ShowWindow(g_browserWnd, SW_SHOW);
        SetForegroundWindow(g_browserWnd);
        return;
    }

    static bool reg = false;
    HINSTANCE hi = GetModuleHandleW(nullptr);
    if (!reg) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = BrowserWndProc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1));
        wc.hIconSm = wc.hIcon;
        wc.lpszClassName = kModBrowserClass;
        RegisterClassExW(&wc);
        reg = true;
    }

    auto st = std::make_shared<BrowserState>();
    st->src = src;
    st->hasGame = (g != nullptr);
    st->gameId = (g && g->id) ? g->id : L"";
    if (g) st->gameCopy = *g;
    st->initialUrl = targetUrl;
    st->currentUrl = targetUrl;

    auto* holder = new BrowserHolder{ st };
    std::wstring title = std::wstring(ModSourceName(static_cast<int>(src))) + L" — " + YOMI_APP_NAME;

    RECT wa{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int W = std::min<int>(S(1140), wa.right - wa.left);
    int H = std::min<int>(S(760),  wa.bottom - wa.top);

    HWND parentRef = (owner && IsWindow(owner)) ? owner : MainWindow();
    HWND hwnd = CreateWindowExW(0, kModBrowserClass, title.c_str(),
                                WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                CW_USEDEFAULT, CW_USEDEFAULT, W, H,
                                parentRef, nullptr, hi, holder);
    if (!hwnd) {
        delete holder;
        LOGE(L"OpenModBrowser: CreateWindowExW failed (%lu), falling back to OpenUrl", GetLastError());
        OpenUrl(targetUrl);
        return;
    }

    g_browserWnd = hwnd;
    CenterWindowOver(hwnd, parentRef);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
}

int SelftestWebView(std::vector<std::wstring>& lines) {
    int fails = 0;
    auto check = [&](bool ok, const std::wstring& what) {
        lines.push_back(std::wstring(ok ? L"PASS " : L"FAIL ") + what);
        if (!ok) ++fails;
    };

    bool avail = WebViewAvailable();
    std::wstring ver = WebViewRuntimeVersion();
    if (avail) {
        check(!ver.empty(), L"WebViewAvailable() == true & WebViewRuntimeVersion() -> " + ver);
    } else {
        check(ver.empty(), L"WebViewAvailable() == false (clean fallback, empty version)");
    }

    std::wstring testDir = JoinPath(TempDir(), L"__selftest_wv_" + std::to_wstring(GetTickCount64()));
    DeleteDirRecursive(testDir);
    EnsureDir(testDir);

    const std::wstring pageUrl  = L"https://www.moddb.com/mods/test?a=1&b=\"q\"";
    const std::wstring dlUrl    = L"https://www.moddb.com/downloads/mirror/123\\x";
    const std::wstring fileName = L"Test \"Mod\".zip";
    std::wstring err;

    bool wOk = WriteModSourceInfo(testDir, L"moddb", pageUrl, dlUrl, fileName, err);
    std::string jsonBytes, txtBytes;
    bool rJson = wOk && ReadFileBytes(JoinPath(testDir, L".yomi_source.json"), jsonBytes);
    bool rTxt  = wOk && ReadFileBytes(JoinPath(testDir, L"source_url.txt"), txtBytes);

    JVal root;
    bool parsed = rJson && ParseJson(jsonBytes, root) && root.type == JVal::Obj;
    bool fieldsOk = parsed &&
                    root.wstr("source") == L"moddb" &&
                    root.wstr("pageUrl") == pageUrl &&
                    root.wstr("downloadUrl") == dlUrl &&
                    root.wstr("fileName") == fileName &&
                    !root.wstr("time").empty();
    std::string expectedTxt = WToUtf8(pageUrl) + "\r\n" + WToUtf8(dlUrl) + "\r\n";
    check(wOk && rJson && rTxt && fieldsOk && txtBytes == expectedTxt,
          L"WriteModSourceInfo writes escaped .yomi_source.json + 2-line source_url.txt");

    // Also verify single-line source_url.txt when downloadUrl is empty
    std::wstring testDir2 = JoinPath(testDir, L"single");
    bool w2 = WriteModSourceInfo(testDir2, L"gta5mods", L"https://www.gta5-mods.com/scripts/test", L"", L"mod.zip", err);
    std::string txt2;
    bool r2 = w2 && ReadFileBytes(JoinPath(testDir2, L"source_url.txt"), txt2);
    check(w2 && r2 && txt2 == "https://www.gta5-mods.com/scripts/test\r\n",
          L"WriteModSourceInfo writes single-line source_url.txt when downloadUrl is empty");

    DeleteDirRecursive(testDir);
    return fails;
}

} // namespace yomi
