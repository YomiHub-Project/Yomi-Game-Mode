// net.cpp - WinHTTP client (TLS 1.2 forced for Windows 7), tiny JSON reader, GitHub releases, update check (owner: Claude).
#include "core.h"
#include "ui.h"
#include <winhttp.h>
#include <shellapi.h>
#include <commctrl.h>
#include <cstdio>
#include <algorithm>
#include "json.h"

namespace yomi {

// Fallback-aware translation used by Claude's files: if i18n has no key, use the given vi/en text.
const wchar_t* TT(const char* key, const wchar_t* vi, const wchar_t* en) {
    const wchar_t* r = T(key);
    std::wstring k(key, key + strlen(key));
    if (!r || k == r) return Cfg().lang == 0 ? vi : en;
    return r;
}

#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 0x00000800
#endif
#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1 0x00000200
#endif
#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3 0x00002000
#endif

static HINTERNET OpenSession() {
    std::wstring ua = L"YomiGameModLauncher/" YOMI_VERSION L" (+https://github.com/YomiHub-Project/Yomi-Game-Mode)";
    // 4 = WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY (Win 8.1+); fall back to default proxy on Windows 7.
    HINTERNET s = WinHttpOpen(ua.c_str(), 4, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) s = WinHttpOpen(ua.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) return nullptr;
    DWORD proto = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3;
    if (!WinHttpSetOption(s, WINHTTP_OPTION_SECURE_PROTOCOLS, &proto, sizeof(proto))) {
        proto = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1;
        if (!WinHttpSetOption(s, WINHTTP_OPTION_SECURE_PROTOCOLS, &proto, sizeof(proto)))
            LOGW(L"Net: cannot enable TLS 1.2 (Windows 7 needs update KB3140245), err %lu", GetLastError());
    }
    WinHttpSetTimeouts(s, 10000, 15000, 20000, 60000);
    return s;
}

// Performs GET; sink receives body chunks. Returns HTTP status (0 on transport error).
static DWORD HttpGet(const std::wstring& url, std::wstring& err,
                     const std::function<bool(const char*, DWORD, ULONGLONG, ULONGLONG)>& sink) {
    URL_COMPONENTS uc = {}; uc.dwStructSize = sizeof(uc);
    wchar_t host[256], path[4096];
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;  uc.dwUrlPathLength = 4096;
    wchar_t extra[4096]; uc.lpszExtraInfo = extra; uc.dwExtraInfoLength = 4096;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) { err = L"Invalid URL: " + url; return 0; }
    std::wstring fullPath = std::wstring(path, uc.dwUrlPathLength) + std::wstring(extra, uc.dwExtraInfoLength);
    HINTERNET s = OpenSession();
    if (!s) { err = L"WinHttpOpen failed (" + std::to_wstring(GetLastError()) + L")"; return 0; }
    HINTERNET c = WinHttpConnect(s, std::wstring(host, uc.dwHostNameLength).c_str(), uc.nPort, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", fullPath.c_str(), nullptr, WINHTTP_NO_REFERER,
                                         WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : nullptr;
    DWORD status = 0;
    if (!r) {
        err = L"Connection failed (" + std::to_wstring(GetLastError()) + L")";
    } else {
        const wchar_t* hdr = L"Accept: application/vnd.github+json, application/octet-stream, */*\r\n";
        DWORD redir = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
        WinHttpSetOption(r, WINHTTP_OPTION_REDIRECT_POLICY, &redir, sizeof(redir));
        if (!WinHttpSendRequest(r, hdr, (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(r, nullptr)) {
            DWORD e = GetLastError();
            err = L"Network error " + std::to_wstring(e);
            if (e == 12175 || e == 12157) err += L" (TLS/SSL - Windows 7: install KB3140245 + KB2533623)";
            else if (e == 12007) err += L" (DNS - no internet?)";
            else if (e == 12002) err += L" (timeout)";
        } else {
            DWORD sz = sizeof(status);
            WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &sz, nullptr);
            ULONGLONG total = 0;
            wchar_t lenBuf[32]; DWORD lenSz = sizeof(lenBuf);
            if (WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_LENGTH, nullptr, lenBuf, &lenSz, nullptr))
                total = _wcstoui64(lenBuf, nullptr, 10);
            std::vector<char> buf(256 * 1024);
            ULONGLONG done = 0;
            for (;;) {
                DWORD avail = 0, rd = 0;
                if (!WinHttpQueryDataAvailable(r, &avail)) { err = L"Read error " + std::to_wstring(GetLastError()); status = 0; break; }
                if (avail == 0) break;
                if (!WinHttpReadData(r, buf.data(), std::min<DWORD>(avail, (DWORD)buf.size()), &rd) || rd == 0) break;
                done += rd;
                if (!sink(buf.data(), rd, done, total)) { err = L"Write error"; status = 0; break; }
            }
        }
    }
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return status;
}

bool HttpGetString(const std::wstring& url, std::string& out, std::wstring& err) {
    out.clear();
    DWORD st = HttpGet(url, err, [&](const char* d, DWORD n, ULONGLONG, ULONGLONG) { out.append(d, n); return out.size() < 32 * 1024 * 1024; });
    if (st == 200) return true;
    if (st) err = L"HTTP " + std::to_wstring(st);
    LOGW(L"Net: GET %ls failed: %ls", url.c_str(), err.c_str());
    return false;
}

bool HttpDownloadFile(const std::wstring& url, const std::wstring& dest, std::wstring& err,
                      std::function<void(ULONGLONG, ULONGLONG)> progress) {
    EnsureDir(ParentOf(dest));
    std::wstring part = dest + L".part";
    HANDLE f = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) { err = L"Cannot create " + part; LOGE(L"Download: %ls", err.c_str()); return false; }
    // 0.0.6: every download shows on the rounded Download bar (dlbar.cpp) with speed / time left / Cancel.
    // 0.1.1 QA #1 (Claude): callers that download into "<name>.part"/"<name>.tmp" (extension icons, catalogs) showed that temp
    // name on the Download bar ("lol.png.part"); show the real file name instead.
    std::wstring shown = FileNameOf(dest);
    for (const wchar_t* suf : { L".part", L".tmp" }) {
        size_t n = wcslen(suf);
        if (shown.size() > n && _wcsicmp(shown.c_str() + shown.size() - n, suf) == 0) { shown.resize(shown.size() - n); break; }
    }
    int barId = DownloadBarBegin(shown, 0);
    bool cancelled = false;
    DWORD st = HttpGet(url, err, [&](const char* d, DWORD n, ULONGLONG done, ULONGLONG total) {
        if (DownloadBarCancelled(barId)) { cancelled = true; return false; }
        DWORD wr = 0;
        if (!WriteFile(f, d, n, &wr, nullptr) || wr != n) return false;
        DownloadBarProgress(barId, done, total);
        if (progress) progress(done, total);
        return true;
    });
    CloseHandle(f);
    if (cancelled) { st = 0; err = TT("dl.cancelled", L"Đã huỷ tải xuống.", L"Download cancelled."); }
    DownloadBarEnd(barId, st == 200, st == 200 ? L"" : (err.empty() ? L"HTTP " + std::to_wstring(st) : err));
    if (st != 200) {
        if (st) err = L"HTTP " + std::to_wstring(st);
        DeleteFileW(part.c_str());
        LOGE(L"Download failed %ls: %ls", url.c_str(), err.c_str());
        return false;
    }
    if (!MoveFileExW(part.c_str(), dest.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        err = L"Cannot rename downloaded file";
        LOGE(L"Download: %ls", err.c_str());
        return false;
    }
    LOGI(L"Downloaded %ls -> %ls", url.c_str(), dest.c_str());
    return true;
}

// ---------------------------------------------------------------- minimal JSON (enough for GitHub API)
bool GetLatestRelease(const std::wstring& owner, const std::wstring& repo, ReleaseInfo& out, std::wstring& err) {
    std::wstring url = L"https://api.github.com/repos/" + owner + L"/" + repo + L"/releases/latest";
    std::string body;
    if (!HttpGetString(url, body, err)) {
        if (err == L"HTTP 404") err = L"404";  // repo has no published release yet
        else if (err == L"HTTP 403") err = L"GitHub API rate limit (HTTP 403) - try again later";
        return false;
    }
    JVal root; JParser jp{ body.data(), body.data() + body.size() };
    if (!jp.parse(root) || root.type != JVal::Obj) { err = L"Invalid JSON from GitHub"; LOGE(L"Release %ls/%ls: %ls", owner.c_str(), repo.c_str(), err.c_str()); return false; }
    out.tag = root.wstr("tag_name");
    out.name = root.wstr("name");
    out.htmlUrl = root.wstr("html_url");
    out.body = root.wstr("body");
    out.assets.clear();
    if (auto a = root.get("assets"); a && a->type == JVal::Arr) {
        for (auto& it : a->arr) {
            ReleaseAsset ra;
            ra.name = it.wstr("name");
            ra.url = it.wstr("browser_download_url");
            if (auto s = it.get("size")) ra.size = (ULONGLONG)s->num;
            if (!ra.url.empty()) out.assets.push_back(ra);
        }
    }
    LOGI(L"Release %ls/%ls latest = %ls (%zu assets)", owner.c_str(), repo.c_str(), out.tag.c_str(), out.assets.size());
    return !out.tag.empty();
}

static std::vector<int> VersionParts(const std::wstring& v) {
    std::vector<int> parts; int cur = -1;
    for (wchar_t c : v) {
        if (c >= L'0' && c <= L'9') cur = (cur < 0 ? 0 : cur * 10) + (c - L'0');
        else { if (cur >= 0) parts.push_back(cur); cur = -1; if (c == L'-' || c == L'+') break; }
    }
    if (cur >= 0) parts.push_back(cur);
    return parts;
}
int CompareVersions(const std::wstring& a, const std::wstring& b) {
    auto x = VersionParts(a), y = VersionParts(b);
    size_t n = std::max(x.size(), y.size());
    for (size_t i = 0; i < n; ++i) {
        int p = i < x.size() ? x[i] : 0, q = i < y.size() ? y[i] : 0;
        if (p != q) return p < q ? -1 : 1;
    }
    return 0;
}

struct UpdateJob { HWND notify; bool silent; };
static DWORD WINAPI UpdateThread(LPVOID param) {
    UpdateJob* job = (UpdateJob*)param;
    auto* r = new ReleaseResult();
    r->silent = job->silent;
    LOGI(L"Update check started (%ls)", YOMI_RELEASES_URL);
    r->ok = GetLatestRelease(YOMI_REPO_OWNER, YOMI_REPO_NAME, r->info, r->err);
    if (!r->ok && r->err == L"404") { r->ok = true; r->newer = false; r->err.clear(); r->info.tag = YOMI_VERSION; }
    else if (r->ok) r->newer = CompareVersions(r->info.tag, YOMI_VERSION) > 0;
    LOGI(L"Update check finished: ok=%d newer=%d tag=%ls err=%ls", r->ok, r->newer, r->info.tag.c_str(), r->err.c_str());
    if (!IsWindow(job->notify) || !PostMessageW(job->notify, WM_YOMI_UPDATE, 0, (LPARAM)r)) delete r;
    delete job;
    return 0;
}

void CheckAppUpdateAsync(HWND notify, bool silent) {
    HANDLE t = CreateThread(nullptr, 0, UpdateThread, new UpdateJob{ notify, silent }, 0, nullptr);
    if (t) CloseHandle(t);
}

// ---------------------------------------------------------------- 0.0.2 self-update
InstallKind CurrentInstallKind() {
    if (IsPortable()) return InstallKind::Portable;
    std::wstring d = ExeDir();
    for (auto& c : d) c = (wchar_t)towlower(c);
    if (d.find(L"\\windowsapps\\") != std::wstring::npos) return InstallKind::Msix;
    if (PathExists(JoinPath(ExeDir(), L"install_source.msi"))) return InstallKind::Msi;   // 0.0.9: marker written by the WiX package
    return InstallKind::Setup;
}

static const wchar_t* ArchName() {
#if defined(_M_ARM64) || defined(__aarch64__)
    return L"arm64";
#elif defined(_WIN64)
    return L"x64";
#else
    return L"x86";
#endif
}

static bool EndsWithI(const std::wstring& s, const wchar_t* suf) {
    size_t n = wcslen(suf);
    return s.size() >= n && IEquals(s.substr(s.size() - n), suf);
}

// Finds the folder (stage or one level below) that contains YomiGameModLauncher.exe.
static std::wstring FindAppRoot(const std::wstring& stage) {
    if (PathExists(JoinPath(stage, L"YomiGameModLauncher.exe"))) return stage;
    WIN32_FIND_DATAW fd; std::wstring found;
    HANDLE h = FindFirstFileW(JoinPath(stage, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return L"";
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && wcscmp(fd.cFileName, L".") && wcscmp(fd.cFileName, L"..") &&
            PathExists(JoinPath(JoinPath(stage, fd.cFileName), L"YomiGameModLauncher.exe"))) found = JoinPath(stage, fd.cFileName);
    } while (found.empty() && FindNextFileW(h, &fd));
    FindClose(h);
    return found;
}

bool DownloadAndApplyUpdate(const ReleaseInfo& rel, std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    InstallKind kind = CurrentInstallKind();
    if (kind == InstallKind::Msix) {   // Store-style packages are updated by installing the new .appxbundle
        OpenUrl(rel.htmlUrl.empty() ? YOMI_RELEASES_URL : rel.htmlUrl);
        err.clear();
        return false;
    }
    const ReleaseAsset* asset = nullptr;
    for (auto& a : rel.assets) {
        if (kind == InstallKind::Portable && a.name.find(std::wstring(L"Portable-") + ArchName()) != std::wstring::npos && EndsWithI(a.name, L".zip")) asset = &a;
        if (kind == InstallKind::Setup && a.name.find(L"Setup") != std::wstring::npos && EndsWithI(a.name, L".exe")) asset = &a;
        if (kind == InstallKind::Msi && EndsWithI(a.name, (std::wstring(L"-") + ArchName() + L".msi").c_str())) asset = &a;   // 0.0.9
    }
    if (!asset) { err = L"Release " + rel.tag + L" has no file for this edition (" + ArchName() + L")"; LOGE(L"Self-update: %ls", err.c_str()); return false; }
    EnsureDir(TempDir());
    std::wstring file = JoinPath(TempDir(), asset->name);
    LOGI(L"Self-update: downloading %ls", asset->url.c_str());
    if (!HttpDownloadFile(asset->url, file, err, [&](ULONGLONG done, ULONGLONG total) {
            if (progress && total) progress((int)(done * 80 / total), asset->name);
        })) { LOGE(L"Self-update download: %ls", err.c_str()); return false; }
    if (asset->size && DirSize(TempDir()) == 0) { err = L"download empty"; return false; }

    if (kind == InstallKind::Setup) {
        if (progress) progress(90, TT("selfupdate.running_setup", L"Đang chạy bộ cài…", L"Running setup…"));
        SHELLEXECUTEINFOW sei{ sizeof(sei) };
        sei.fMask = SEE_MASK_NOASYNC;
        sei.lpVerb = L"runas";
        sei.lpFile = file.c_str();
        sei.lpParameters = L"/S /UPDATE";
        sei.nShow = SW_SHOWNORMAL;
        if (!ShellExecuteExW(&sei)) { err = L"Setup could not start (UAC cancelled?)"; LOGE(L"Self-update: %ls (%lu)", err.c_str(), GetLastError()); return false; }
        LOGI(L"Self-update: setup %ls started, app will exit", asset->name.c_str());
        return true;   // the setup waits for us to exit, installs silently and starts the new version
    }

    if (kind == InstallKind::Msi) {   // 0.0.9: MajorUpgrade package of the same UpgradeCode; the app exits right after msiexec starts
        if (progress) progress(90, TT("selfupdate.running_msi", L"Đang chạy bộ cài MSI…", L"Running the MSI installer…"));
        std::wstring args = L"/i \"" + file + L"\" /passive /norestart";
        SHELLEXECUTEINFOW sei{ sizeof(sei) };
        sei.fMask = SEE_MASK_NOASYNC;
        sei.lpVerb = L"runas";
        sei.lpFile = L"msiexec.exe";
        sei.lpParameters = args.c_str();
        sei.nShow = SW_SHOWNORMAL;
        if (!ShellExecuteExW(&sei)) { err = L"msiexec could not start (UAC cancelled?)"; LOGE(L"Self-update: %ls (%lu)", err.c_str(), GetLastError()); return false; }
        LOGI(L"Self-update: msiexec %ls started, app will exit", asset->name.c_str());
        return true;
    }

    // Portable: unzip next to Temp, rename the running exe (allowed by Windows), drop the new files in place, restart.
    std::wstring stage = JoinPath(TempDir(), L"update-stage");
    DeleteDirRecursive(stage);
    if (progress) progress(85, L"unzip");
    if (!ExtractZip(file, stage, err)) { LOGE(L"Self-update unzip: %ls", err.c_str()); return false; }
    DeleteFileW(file.c_str());
    std::wstring root = FindAppRoot(stage);
    if (root.empty()) { err = L"YomiGameModLauncher.exe not found in update"; DeleteDirRecursive(stage); LOGE(L"%ls", err.c_str()); return false; }
    wchar_t me[MAX_PATH * 2]; DWORD n = GetModuleFileNameW(nullptr, me, MAX_PATH * 2);
    std::wstring self(me, n), old = self + L".old";
    DeleteFileW(old.c_str());
    if (!MoveFileExW(self.c_str(), old.c_str(), MOVEFILE_REPLACE_EXISTING)) { err = L"Cannot rename the running exe (" + std::to_wstring(GetLastError()) + L")"; LOGE(L"Self-update: %ls", err.c_str()); return false; }
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(JoinPath(root, L"*").c_str(), &fd);
    bool ok = h != INVALID_HANDLE_VALUE;
    if (ok) {
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            std::wstring nm = fd.cFileName;
            if (IEquals(nm, L"portable.txt")) continue;
            std::wstring to = JoinPath(ExeDir(), nm);
            if (IEquals(nm, FileNameOf(self))) to = self;
            if (!CopyFileReplace(JoinPath(root, nm), to)) {
                std::wstring alt = to + L".old";          // e.g. YomiLoader64.exe in use: rename then copy
                DeleteFileW(alt.c_str());
                if (!(MoveFileExW(to.c_str(), alt.c_str(), MOVEFILE_REPLACE_EXISTING) && CopyFileReplace(JoinPath(root, nm), to))) {
                    LOGE(L"Self-update: cannot replace %ls", to.c_str()); ok = false;
                }
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    DeleteDirRecursive(stage);
    if (!ok || !PathExists(self)) {
        MoveFileExW(old.c_str(), self.c_str(), MOVEFILE_REPLACE_EXISTING);   // roll back
        err = L"Update failed while copying files; the previous version was restored";
        LOGE(L"Self-update: %ls", err.c_str());
        return false;
    }
    if (progress) progress(100, rel.tag);
    STARTUPINFOW si{ sizeof(si) }; PROCESS_INFORMATION pi{};
    std::wstring cmd = L"\"" + self + L"\" --after-update";
    std::vector<wchar_t> cb(cmd.begin(), cmd.end()); cb.push_back(0);
    if (CreateProcessW(nullptr, cb.data(), nullptr, nullptr, FALSE, 0, nullptr, ExeDir().c_str(), &si, &pi)) {
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    }
    LOGI(L"Self-update: portable updated to %ls, restarting", rel.tag.c_str());
    return true;
}

// Called at startup: removes "*.old" files left by a portable self-update.
void CleanupAfterUpdate() {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(JoinPath(ExeDir(), L"*.old").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring p = JoinPath(ExeDir(), fd.cFileName);
        for (int i = 0; i < 20 && !DeleteFileW(p.c_str()); ++i) Sleep(150);   // old process may still be exiting
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

// ---- small progress window shown while the update downloads
struct UpdJob { ReleaseInfo rel; HWND wnd; HWND bar; HWND label; };
#define WM_UPD_PROGRESS (WM_APP + 40)
#define WM_UPD_DONE     (WM_APP + 41)
static LRESULT CALLBACK UpdProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    UpdJob* job = (UpdJob*)GetWindowLongPtrW(h, GWLP_USERDATA);
    switch (m) {
    case WM_UPD_PROGRESS:
        if (job) {
            SendMessageW(job->bar, PBM_SETPOS, wp, 0);
            if (lp) { auto* s = (std::wstring*)lp; SetWindowTextW(job->label, s->c_str()); delete s; }
        }
        return 0;
    case WM_UPD_DONE: {
        auto* msg = (std::wstring*)lp;
        bool exitNow = wp != 0;
        if (!exitNow && msg && !msg->empty()) {
            std::wstring t = std::wstring(TT("selfupdate.failed", L"Cập nhật thất bại:", L"Update failed:")) + L"\n" + *msg;
            MessageBoxW(h, t.c_str(), YOMI_APP_NAME, MB_OK | MB_ICONWARNING);
        }
        delete msg;
        delete job;
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        DestroyWindow(h);
        extern HWND MainWindow();
        if (exitNow && MainWindow()) PostMessageW(MainWindow(), WM_CLOSE, 0, 0);
        return 0;
    }
    case WM_CLOSE: return 0;   // not cancellable mid-download
    }
    return DefWindowProcW(h, m, wp, lp);
}
static DWORD WINAPI UpdThread(LPVOID p) {
    UpdJob* job = (UpdJob*)p;
    std::wstring err;
    HWND w = job->wnd;
    bool ok = DownloadAndApplyUpdate(job->rel, [w](int pct, const std::wstring& s) {
        PostMessageW(w, WM_UPD_PROGRESS, pct, (LPARAM)new std::wstring(s));
    }, err);
    PostMessageW(w, WM_UPD_DONE, ok ? 1 : 0, (LPARAM)new std::wstring(err));
    return 0;
}
static void StartUpdate(HWND owner, const ReleaseInfo& rel) {
    static bool reg = false;
    HINSTANCE hi = GetModuleHandleW(nullptr);
    if (!reg) {
        WNDCLASSW wc{}; wc.lpfnWndProc = UpdProc; wc.hInstance = hi; wc.lpszClassName = L"YomiUpdateWnd";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        RegisterClassW(&wc); reg = true;
    }
    RECT pr; GetWindowRect(owner, &pr);
    int W = 460, H = 130;
    HWND w = CreateWindowExW(WS_EX_DLGMODALFRAME, L"YomiUpdateWnd", TT("selfupdate.title", L"Đang cập nhật Yomi-Game Mod Launcher", L"Updating Yomi-Game Mod Launcher"),
                             WS_POPUP | WS_CAPTION | WS_VISIBLE, pr.left + (pr.right - pr.left - W) / 2, pr.top + (pr.bottom - pr.top - H) / 2, W, H,
                             owner, nullptr, hi, nullptr);
    auto* job = new UpdJob{ rel, w, nullptr, nullptr };
    job->label = CreateWindowExW(0, L"STATIC", TT("selfupdate.downloading", L"Đang tải bản cập nhật…", L"Downloading update…"), WS_CHILD | WS_VISIBLE | SS_ENDELLIPSIS,
                                 16, 14, W - 40, 20, w, nullptr, hi, nullptr);
    job->bar = CreateWindowExW(0, RoundProgressClass(), nullptr, WS_CHILD | WS_VISIBLE, 16, 44, W - 40, 22, w, nullptr, hi, nullptr);
    SendMessageW(job->label, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)job);
    HANDLE t = CreateThread(nullptr, 0, UpdThread, job, 0, nullptr);
    if (t) CloseHandle(t);
}

void ShowUpdateResult(HWND owner, ReleaseResult* r) {
    if (!r) return;
    if (!r->ok) {
        if (!r->silent) {
            std::wstring m = std::wstring(TT("update.error", L"Không kiểm tra được cập nhật:", L"Could not check for updates:")) + L"\n" + r->err;
            MessageBoxW(owner, m.c_str(), YOMI_APP_NAME, MB_OK | MB_ICONWARNING);
        }
    } else if (r->newer) {
        InstallKind kind = CurrentInstallKind();
        if (r->silent && Cfg().autoUpdate && kind != InstallKind::Msix) {
            LOGI(L"Auto-update to %ls", r->info.tag.c_str());
            StartUpdate(owner, r->info);
        } else {
            std::wstring m = std::wstring(TT("update.available", L"Đã có phiên bản mới", L"A new version is available")) + L": " + r->info.tag +
                             L"\n" + TT("update.current", L"Phiên bản hiện tại", L"Current version") + L": " YOMI_VERSION L"\n\n";
            if (kind == InstallKind::Msix) {
                m += TT("selfupdate.msix", L"Bản cài .appxbundle: mở trang Releases để tải gói mới?", L"MSIX edition: open the Releases page to get the new package?");
                if (MessageBoxW(owner, m.c_str(), YOMI_APP_NAME, MB_YESNO | MB_ICONINFORMATION) == IDYES)
                    OpenUrl(r->info.htmlUrl.empty() ? YOMI_RELEASES_URL : r->info.htmlUrl);
            } else {
                m += TT("selfupdate.ask", L"Có = Cập nhật ngay (tự tải và cài, app sẽ khởi động lại)\nKhông = Mở trang Releases", L"Yes = Update now (download, install and restart)\nNo = Open the Releases page");
                int a = MessageBoxW(owner, m.c_str(), YOMI_APP_NAME, MB_YESNOCANCEL | MB_ICONINFORMATION);
                if (a == IDYES) StartUpdate(owner, r->info);
                else if (a == IDNO) OpenUrl(r->info.htmlUrl.empty() ? YOMI_RELEASES_URL : r->info.htmlUrl);
            }
        }
    } else if (!r->silent) {
        std::wstring m = std::wstring(TT("update.latest", L"Bạn đang dùng phiên bản mới nhất", L"You are using the latest version")) + L" (" YOMI_VERSION L").";
        MessageBoxW(owner, m.c_str(), YOMI_APP_NAME, MB_OK | MB_ICONINFORMATION);
    }
    delete r;
}

} // namespace yomi
