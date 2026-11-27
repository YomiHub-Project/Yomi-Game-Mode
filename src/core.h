// Yomi-Game Mod Launcher - shared contracts (owner: Claude). DO NOT change signatures without updating SPEC.md.
// Target: C++17, Win32 API only, Windows 7 SP1+ (x86/x64), Windows 10+ (ARM64).
// Compilers: mingw-w64 GCC 13 (x86/x64), llvm-mingw clang (ARM64), MSVC v143 must also compile it.
#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef WINVER
#define WINVER 0x0601
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <vector>
#include <map>
#include <functional>

#define YOMI_VERSION      L"0.0.1"
#define YOMI_APP_NAME     L"Yomi-Game Mod Launcher"
#define YOMI_REPO_OWNER   L"YomiHub-Project"
#define YOMI_REPO_NAME    L"Yomi-Game-Mode"
#define YOMI_REPO_URL     L"https://github.com/YomiHub-Project/Yomi-Game-Mode"
#define YOMI_RELEASES_URL L"https://github.com/YomiHub-Project/Yomi-Game-Mode/releases"
#define YOMI_ISSUES_URL   L"https://github.com/YomiHub-Project/Yomi-Game-Mode/issues/new"
#define YOMI_LOADER_EXE   L"YomiLoader64.exe"

// Private window messages shared by all pages.
#define WM_YOMI_THEME     (WM_APP + 1)  // re-apply theme/language, repaint. wParam/lParam unused.
#define WM_YOMI_PROGRESS  (WM_APP + 2)  // worker progress. wParam = percent (0..100), lParam = std::wstring* (heap, receiver deletes) or 0.
#define WM_YOMI_DONE      (WM_APP + 3)  // worker finished. wParam = 1 ok / 0 fail, lParam = std::wstring* message (heap, receiver deletes) or 0.
#define WM_YOMI_UPDATE    (WM_APP + 4)  // update-check result (main window). lParam = ReleaseResult* (heap).

namespace yomi {

// ---------------------------------------------------------------- games (games.cpp, owner: Claude)
enum class InjectMode { Hook, Direct, CbtLoader };

struct GameDef {
    const wchar_t* id;            // short id, used for folders/config: "gi","hi3","hsr","wuwa","zzz","ef","tof"
    const wchar_t* nameVi;
    const wchar_t* nameEn;
    const wchar_t* importer;      // "GIMI","HIMI","SRMI","WWMI","ZZMI","EFMI","3DMIGOTO"
    const wchar_t* pkgOwner;      // GitHub owner of importer package
    const wchar_t* pkgRepo;       // GitHub repo of importer package
    const wchar_t* assetMatch;    // substring the release asset name must contain ("GIMI-PACKAGE", "3Dmigoto-")
    const wchar_t* exeNames;      // '|' separated exe names accepted when the user picks/auto-detects the game
    const wchar_t* processExe;    // process name that 3Dmigoto must be injected into
    const wchar_t* folderHints;   // '|' separated install folder names used by auto-detect
    InjectMode     inject;
    COLORREF       accent;        // per-game accent so games are never confused visually
    bool           usesXxmiLibs;  // true: needs SpectrumQT/XXMI-Libs-Package (d3d11.dll, d3dcompiler_47.dll, 3dmloader.dll)
};
const std::vector<GameDef>& Games();
const GameDef* FindGame(const std::wstring& id);
// Icon of the user's own installed game exe (extracted at runtime, never bundled). nullptr if exe unknown. Cached; do not destroy.
HICON GameIcon(const GameDef& g, int size);

// ---------------------------------------------------------------- config & paths (config.cpp, owner: Claude)
struct GameState {
    std::wstring exePath;       // full path to the game exe chosen/detected
    std::wstring launchArgs;    // extra command line
    std::wstring lastPreset;
};
struct AppConfig {
    int  lang = 0;                  // 0 = Tieng Viet, 1 = English
    int  theme = 0;                 // 0 = follow system, 1 = light, 2 = dark
    bool checkUpdateOnStart = true;
    bool loggingEnabled = true;
    bool confirmDelete = true;
    int  lastGame = 0;
    std::map<std::wstring, GameState> games;  // key = GameDef::id
};
AppConfig& Cfg();
void LoadConfig();
void SaveConfig();
GameState& StateOf(const GameDef& g);

bool         IsPortable();          // "portable.txt" next to the exe
std::wstring ExeDir();              // folder of the running exe, no trailing slash
std::wstring DataDir();             // portable ? ExeDir()\Data : %LOCALAPPDATA%\YomiGameModLauncher
std::wstring PackagesDir();         // DataDir()\Packages           (XXMI libs live in PackagesDir()\XXMI)
std::wstring ImporterDir(const GameDef& g); // DataDir()\Importers\<importer>
std::wstring ModsDir(const GameDef& g);     // ImporterDir(g)\Mods
std::wstring PresetsDir(const GameDef& g);  // DataDir()\Presets\<id>
std::wstring LogsDir();             // DataDir()\Logs
std::wstring TempDir();             // DataDir()\Temp

// ---------------------------------------------------------------- logging (log.cpp, owner: Claude)
enum class LogLevel { Info, Warn, Error };
void Log(LogLevel lv, const wchar_t* fmt, ...);
#define LOGI(...) ::yomi::Log(::yomi::LogLevel::Info,  __VA_ARGS__)
#define LOGW(...) ::yomi::Log(::yomi::LogLevel::Warn,  __VA_ARGS__)
#define LOGE(...) ::yomi::Log(::yomi::LogLevel::Error, __VA_ARGS__)
std::wstring CurrentLogPath();
std::wstring ReadRecentLogs(size_t maxChars = 400000);
void ClearLogs();
void InstallCrashHandlers();          // SEH filter + minidump + std::terminate hook
void StartHangWatchdog(HWND mainWnd); // logs "UI not responding" when main thread stalls > 5 s
bool ExportLogs(HWND owner);          // Save-As dialog, writes merged log text

// ---------------------------------------------------------------- i18n (i18n.cpp, owner: Antigravity)
const wchar_t* T(const char* key);    // translated text for Cfg().lang; unknown key -> returns key widened (never null)
// Fallback-aware helper (net.cpp, Claude): T(key) if the key exists, otherwise vi/en text by Cfg().lang.
const wchar_t* TT(const char* key, const wchar_t* vi, const wchar_t* en);

// ---------------------------------------------------------------- util (util.cpp, owner: Claude)
std::wstring Utf8ToW(const std::string& s);
std::string  WToUtf8(const std::wstring& s);
bool ReadFileBytes(const std::wstring& path, std::string& out);
bool WriteFileBytes(const std::wstring& path, const std::string& data);
bool ReadTextFile(const std::wstring& path, std::wstring& out); // detects UTF-8 (BOM/no BOM) / UTF-16LE BOM
bool PathExists(const std::wstring& p);
bool IsDir(const std::wstring& p);
bool EnsureDir(const std::wstring& p);         // recursive
std::wstring JoinPath(const std::wstring& a, const std::wstring& b);
std::wstring FileNameOf(const std::wstring& p);
std::wstring ParentOf(const std::wstring& p);
std::vector<std::wstring> SplitBar(const wchar_t* s);  // splits "a|b|c"
bool IEquals(const std::wstring& a, const std::wstring& b);
bool IStartsWith(const std::wstring& s, const std::wstring& prefix);
ULONGLONG DirSize(const std::wstring& dir);
std::wstring FormatSize(ULONGLONG bytes);
bool CopyFileReplace(const std::wstring& from, const std::wstring& to);
bool CopyDirRecursive(const std::wstring& from, const std::wstring& to);
bool MoveToRecycleBin(const std::wstring& path);
bool DeleteDirRecursive(const std::wstring& dir);
void OpenInExplorer(const std::wstring& path);   // opens folder, or selects file
void OpenUrl(const std::wstring& url);
bool CopyTextToClipboard(HWND owner, const std::wstring& text);
bool PickFile(HWND owner, const wchar_t* filter, std::wstring& out); // filter like L"Game (*.exe)\0*.exe\0"
bool PickSaveFile(HWND owner, const wchar_t* filter, const wchar_t* defName, std::wstring& out);
bool ExtractZip(const std::wstring& zipPath, const std::wstring& destDir, std::wstring& err, std::function<void(int)> pct = nullptr);
std::wstring OsDescription();      // e.g. "Windows 10.0.19045 x64"
std::wstring NowStamp();           // "2026-11-27 23:05:01"

// ---------------------------------------------------------------- network & update (net.cpp, owner: Claude)
bool HttpGetString(const std::wstring& url, std::string& out, std::wstring& err);
bool HttpDownloadFile(const std::wstring& url, const std::wstring& dest, std::wstring& err,
                      std::function<void(ULONGLONG done, ULONGLONG total)> progress = nullptr);
struct ReleaseAsset { std::wstring name, url; ULONGLONG size = 0; };
struct ReleaseInfo  { std::wstring tag, name, htmlUrl, body; std::vector<ReleaseAsset> assets; };
bool GetLatestRelease(const std::wstring& owner, const std::wstring& repo, ReleaseInfo& out, std::wstring& err);
int  CompareVersions(const std::wstring& a, const std::wstring& b); // "v0.0.2" vs "0.0.1" -> 1
struct ReleaseResult { bool ok; bool newer; ReleaseInfo info; std::wstring err; bool silent; };
void CheckAppUpdateAsync(HWND notify, bool silent);  // posts WM_YOMI_UPDATE with ReleaseResult* to notify
void ShowUpdateResult(HWND owner, ReleaseResult* r); // shows dialog, deletes r

// ---------------------------------------------------------------- mods (mods.cpp, owner: Antigravity)
struct ModInfo {
    std::wstring folderName;   // real folder name on disk (may start with "DISABLED")
    std::wstring displayName;  // folderName without the DISABLED prefix
    std::wstring path;         // full path
    std::wstring category;     // parent group: "" for top-level mods, else first-level folder name
    std::wstring preview;      // full path to preview image (preview.png/jpg/jpeg/webp-not-supported) or ""
    std::wstring iniError;     // non-empty if the mod has no .ini or an .ini could not be parsed
    std::vector<std::wstring> keys; // toggle keys found in .ini: "key = VK_F5" -> L"F5"
    ULONGLONG size = 0;
    int  iniCount = 0;
    bool enabled = true;
};
std::vector<ModInfo> ScanMods(const GameDef& g);   // never throws; logs problems with LOGW/LOGE
bool SetModEnabled(const GameDef& g, ModInfo& m, bool enable, std::wstring& err); // rename with/without "DISABLED " prefix
bool ImportModArchive(const GameDef& g, const std::wstring& archivePath, std::wstring& err); // .zip (7z/rar -> roadmap)
bool ImportModFolder(const GameDef& g, const std::wstring& folderPath, std::wstring& err);
bool DeleteMod(const GameDef& g, const ModInfo& m, std::wstring& err); // to Recycle Bin
std::vector<std::wstring> ListPresets(const GameDef& g);
bool SavePreset(const GameDef& g, const std::wstring& name, std::wstring& err);   // stores enabled mod folder names
bool ApplyPreset(const GameDef& g, const std::wstring& name, std::wstring& err);  // enables exactly the preset's mods
bool DeletePreset(const GameDef& g, const std::wstring& name, std::wstring& err);

// ---------------------------------------------------------------- importer packages & launch (packages.cpp, owner: Antigravity)
struct ImporterStatus {
    bool installed = false;      std::wstring version;      // game importer package (Core/<IMPORTER>/main.ini etc.)
    bool libsInstalled = false;  std::wstring libsVersion;  // XXMI libs (only if g.usesXxmiLibs)
    bool d3dxIni = false;
};
ImporterStatus GetImporterStatus(const GameDef& g);
// Runs on a worker thread. Calls progress(pct, statusText). Downloads latest release assets from GitHub,
// extracts into ImporterDir(g) (keeps Mods/ and user d3dx.ini values), deploys XXMI libs, writes [Loader] target.
bool InstallOrUpdateImporter(const GameDef& g, std::function<void(int, const std::wstring&)> progress, std::wstring& err);
std::vector<std::wstring> AutoDetectGameExe(const GameDef& g);   // registry uninstall keys + common folders + HoYoPlay
bool LaunchGame(const GameDef& g, bool withMods, std::wstring& err); // withMods: runs ExeDir()\YomiLoader64.exe
bool UpdateD3dxLoaderSection(const std::wstring& d3dxIniPath, const std::wstring& target, const std::wstring& loader, std::wstring& err);

} // namespace yomi
