// Compile-check stubs for Claude 0.0.2 modules (NOT shipped).
#include "../src/ui.h"
#include "../src/core.h"

namespace yomi {

// config.cpp (0.0.2)
std::wstring StorageDir() {
    return Cfg().storageDir.empty() ? DataDir() : Cfg().storageDir;
}

bool MoveStorage(const std::wstring& newDir, std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    if (progress) progress(100, L"Stub MoveStorage");
    if (newDir.empty()) {
        err = L"Invalid directory";
        return false;
    }
    Cfg().storageDir = newDir;
    return true;
}

// util.cpp (0.0.2)
bool PickFolder(HWND, const std::wstring&, std::wstring&) {
    return false;
}

std::wstring GameRootDir(const GameDef& g) {
    const std::wstring& exe = StateOf(g).exePath;
    return exe.empty() ? L"" : ParentOf(exe);
}

bool CreateGameShortcut(const GameDef&, bool, std::wstring&) {
    return true;
}

// archive.cpp (0.0.2)
static bool HasSuffixCI(const std::wstring& path, const wchar_t* ext) {
    size_t plen = path.size();
    size_t elen = wcslen(ext);
    if (plen < elen) return false;
    return _wcsicmp(path.c_str() + (plen - elen), ext) == 0;
}

bool IsArchiveFile(const std::wstring& path) {
    return HasSuffixCI(path, L".zip") || HasSuffixCI(path, L".7z") || HasSuffixCI(path, L".rar");
}

bool ExtractArchive(const std::wstring& archive, const std::wstring& destDir, std::wstring& err, std::function<void(int)> pct) {
    if (HasSuffixCI(archive, L".zip")) {
        return ExtractZip(archive, destDir, err, pct);
    }
    err = T("err.archive_unsupported");
    return false;
}

// platforms.cpp (0.0.2)
std::vector<std::wstring> DetectFromLaunchers(const GameDef&) {
    return {};
}

// extensions.cpp (0.0.2)
std::wstring ExtensionsDir() {
    return JoinPath(DataDir(), L"Extensions");
}

std::vector<ExtensionInfo> ListExtensions() {
    return {};
}

bool RefreshExtensionCatalog(std::wstring&) {
    return true;
}

bool InstallExtension(const std::wstring&, std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    if (progress) progress(100, L"Stub InstallExtension");
    err = L"Stub";
    return false;
}

bool UninstallExtension(const std::wstring&, std::wstring& err) {
    err = L"Stub";
    return false;
}

bool SetExtensionEnabled(const std::wstring&, bool, std::wstring& err) {
    err = L"Stub";
    return false;
}

bool AddExtensionRepo(const std::wstring&, std::wstring& err) {
    err = L"Stub";
    return false;
}

void ReloadGames() {
    if (HWND mw = MainWindow()) {
        PostMessageW(mw, WM_YOMI_GAMES, 0, 0);
    }
}

// fps.cpp (0.0.2)
FpsUnlockerStatus GetFpsUnlockerStatus() {
    return {};
}

bool InstallFpsUnlocker(std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    if (progress) progress(100, L"Stub InstallFpsUnlocker");
    err = L"Stub";
    return false;
}

bool PrepareFpsUnlocker(const GameDef&, std::wstring&, std::wstring& err) {
    err = L"Stub";
    return false;
}

// net.cpp (0.0.2)
InstallKind CurrentInstallKind() {
    return IsPortable() ? InstallKind::Portable : InstallKind::Setup;
}

bool DownloadAndApplyUpdate(const ReleaseInfo&, std::function<void(int, const std::wstring&)> progress, std::wstring& err) {
    if (progress) progress(100, L"Stub DownloadAndApplyUpdate");
    err = L"Stub";
    return false;
}

// main.cpp (0.0.2)
void Navigate(NavTarget, int) {}

} // namespace yomi
