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

#define YOMI_VERSION      L"0.0.4"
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
#define WM_YOMI_GAMES     (WM_APP + 5)  // 0.0.2: Games() changed (extension installed/removed/enabled). Main window rebuilds sidebar + pages.
#define WM_YOMI_SEARCH    (WM_APP + 6)  // 0.0.2: search worker result for ui_search.cpp. lParam = page-defined heap object (receiver deletes).

namespace yomi {

// ---------------------------------------------------------------- games (games.cpp, owner: Claude)
enum class InjectMode { Hook, Direct, CbtLoader, None /* 0.0.4: no 3Dmigoto (asset-mod games) - the exe is started directly */ };
enum class ModType { Migoto = 0 /* 3Dmigoto importer + Mods folder */, Asset = 1 /* 0.0.4: file-replacement mods (Unity/UE games) */ };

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
    // ---- 0.0.2 (filled from the game's extension manifest; all strings stay valid for the process lifetime)
    const wchar_t* pakSubdir = nullptr;    // Unreal Engine .pak skin-mod folder relative to the game root
                                           // (ToF: L"Hotta\\Content\\Paks\\~mods", WuWa: L"Client\\Content\\Paks\\~mod"). nullptr = no .pak tab
    int            gameBananaId = 0;       // GameBanana game id used by the mod search (0 = not on GameBanana)
    const wchar_t* nexusDomain = nullptr;  // Nexus Mods game domain, e.g. L"genshinimpact" (nullptr = none)
    int            curseforgeId = 0;       // CurseForge game id (0 = none)
    bool           fpsUnlock = false;      // supports SpectrumQT/GI-FPS-Unlocker-Package (Genshin only)
    const wchar_t* extRepo = nullptr;      // extension repo "owner/name" this game came from
    const wchar_t* extVersion = nullptr;   // installed extension version, e.g. L"1.0.0"
    // ---- 0.0.4 (extension.json "modType", "assetRoot", "exeAny")
    ModType        modType = ModType::Migoto;  // Asset: no importer, no YomiLoader; mods = files copied over the game (assetmods.cpp)
    const wchar_t* assetRoot = nullptr;        // Asset games: folder (relative to the game exe folder) the mod files mirror. nullptr = exe folder
    bool           exeAny = false;             // true: the user may pick any .exe for this game (exe names not stable / not known)
};
// Games() now returns the games of all ENABLED, INSTALLED extensions (extensions.cpp keeps the storage alive).
// The 7 official extensions are built in and installed on first run, so the app works offline.
// After ReloadGames() indices can change: pages must re-read Games() when they receive WM_YOMI_GAMES.
const std::vector<GameDef>& Games();
const GameDef* FindGame(const std::wstring& id);
// Icon of the user's own installed game exe (extracted at runtime, never bundled). nullptr if exe unknown. Cached; do not destroy.
HICON GameIcon(const GameDef& g, int size);
// 0.0.4 (games.cpp, Claude). GameIcon order: StateOf(g).customIcon -> icon of the user's game exe -> nullptr.
// When GameIcon returns nullptr the UI draws a letter badge: GameInitials(g) on g.accent (never a bundled logo).
std::wstring GameInitials(const GameDef& g);   // "GI", "HI3", "HSR", "WW", "ZZZ", "AE", "ToF", "BA", "PGR", "AG", "7DS"; others: first letters
// Copies an image the user picked (.ico .png .jpg .jpeg .bmp, <= 5 MB) to DataDir()\Icons\<id>.<ext>, sets StateOf(g).customIcon,
// SaveConfig(), clears the icon cache. imagePath "" = remove the custom icon (back to the exe icon / badge).
bool SetCustomGameIcon(const GameDef& g, const std::wstring& imagePath, std::wstring& err);
void ClearGameIconCache();

// ---------------------------------------------------------------- config & paths (config.cpp, owner: Claude)
struct GameState {
    std::wstring exePath;       // full path to the game exe chosen/detected
    std::wstring launchArgs;    // extra command line
    std::wstring lastPreset;
    bool fpsUnlock = false;     // 0.0.2: launch through GI FPS Unlocker (only if GameDef::fpsUnlock)
    int  fpsTarget = 120;       // 0.0.2: FPS target written to fps_config.json (30..360)
    std::wstring customIcon;    // 0.0.4: user-chosen icon copied to DataDir()\Icons\<id>.<ext> ("" = icon of the game exe)
};
struct AppConfig {
    int  lang = 0;                  // 0 = Tieng Viet, 1 = English
    int  theme = 0;                 // 0 = follow system, 1 = light, 2 = dark
    bool checkUpdateOnStart = true;
    bool loggingEnabled = true;
    bool confirmDelete = true;
    int  lastGame = 0;
    std::map<std::wstring, GameState> games;  // key = GameDef::id
    // ---- 0.0.2
    std::wstring storageDir;          // user-chosen root for Importers/Mods/Presets/Packages ("" = DataDir()). Settings > Storage
    bool autoUpdate = false;          // download + install app updates automatically when found at startup
    std::wstring nexusApiKey;         // optional, user's personal Nexus Mods API key (search + download through API)
    std::wstring curseforgeApiKey;    // optional, user's CurseForge API key
    std::vector<std::wstring> extRepos;   // extra extension repos added by the user ("owner/name")
    std::vector<std::wstring> extDisabled;// ids of installed extensions the user disabled
    // ---- 0.0.3 (Settings > Extensions)
    bool showNsfw = false;            // show NSFW (18+) mods in search results. Default OFF; turning on needs an 18+ confirmation dialog
    std::vector<std::wstring> srcDisabled; // disabled mod sources by key: "gamebanana" | "nexus" | "moddb" | "curseforge"
    // ---- 0.0.3 (Settings > Mod Menu, skin-only)
    bool modAutoReload = true;        // after enabling/disabling a mod or editing a skin key while the game runs -> SendReloadKey(g)
    bool presetHotkeys = false;       // global hotkeys Ctrl+Alt+PageDown / Ctrl+Alt+PageUp = next / previous preset of the running game
};
AppConfig& Cfg();
void LoadConfig();
void SaveConfig();
GameState& StateOf(const GameDef& g);

bool         IsPortable();          // "portable.txt" next to the exe
std::wstring ExeDir();              // folder of the running exe, no trailing slash
std::wstring DataDir();             // portable ? ExeDir()\Data : %LOCALAPPDATA%\YomiGameModLauncher  (config.ini, Logs, Temp, Extensions)
std::wstring StorageDir();          // 0.0.2: Cfg().storageDir if set and writable, else DataDir()
std::wstring PackagesDir();         // StorageDir()\Packages        (XXMI libs live in PackagesDir()\XXMI, FPS unlocker in PackagesDir()\GI-FPS-Unlocker)
std::wstring ImporterDir(const GameDef& g); // StorageDir()\Importers\<importer>
std::wstring ModsDir(const GameDef& g);     // ImporterDir(g)\Mods
std::wstring PresetsDir(const GameDef& g);  // StorageDir()\Presets\<id>
// 0.0.2: moves Importers/Presets/Packages from the current StorageDir() to newDir (worker thread), then sets Cfg().storageDir.
bool MoveStorage(const std::wstring& newDir, std::function<void(int, const std::wstring&)> progress, std::wstring& err);
std::wstring LogsDir();             // DataDir()\Logs
std::wstring TempDir();             // DataDir()\Temp

// 0.0.3: mod sources on/off (config.cpp, Claude). 0.0.4: 5 sources (AyakaMods = 4)
const wchar_t* ModSourceKey(int src);          // 0..4 -> L"gamebanana", L"nexus", L"moddb", L"curseforge", L"ayakamods"
int  ModSourceCount();                         // 0.0.4: 5
bool IsSourceEnabled(int src);                 // !in Cfg().srcDisabled
void SetSourceEnabled(int src, bool on);       // edits Cfg().srcDisabled (caller saves)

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
bool PickFolder(HWND owner, const std::wstring& title, std::wstring& out);              // 0.0.2 (SHBrowseForFolder, Win7-safe)
std::wstring GameRootDir(const GameDef& g);   // 0.0.2: folder of the game exe walked up until pakSubdir's first segment exists ("" if unknown)
// 0.0.2: Desktop shortcut "<game name> (Yomi)" -> this exe with "--launch <id>" (+ " --mods" when withMods). Icon = game exe icon.
bool CreateGameShortcut(const GameDef& g, bool withMods, std::wstring& err);

// ---------------------------------------------------------------- archives (archive.cpp, owner: Claude) — 0.0.2
bool IsArchiveFile(const std::wstring& path);       // .zip / .7z / .rar (case-insensitive)
// .zip: miniz; .7z: embedded LZMA SDK decoder (LZMA/LZMA2/BCJ/BCJ2/Delta); .rar: external 7-Zip (7z.exe), WinRAR (UnRAR.exe)
// or Windows tar.exe (libarchive, Win10 1803+) when found. Zip-slip safe. Unicode paths. err is user-readable.
bool ExtractArchive(const std::wstring& archive, const std::wstring& destDir, std::wstring& err, std::function<void(int)> pct = nullptr);

// ---------------------------------------------------------------- launchers / platforms (platforms.cpp, owner: Claude) — 0.0.2
// Steam (libraryfolders.vdf + appmanifest_*.acf), Epic (ProgramData\Epic\EpicGamesLauncher\Data\Manifests\*.item),
// HoYoPlay / Kuro launcher registry + config. Returns existing exe paths matching g.exeNames. Never blocks > 2 s.
std::vector<std::wstring> DetectFromLaunchers(const GameDef& g);

// ---------------------------------------------------------------- extensions (extensions.cpp, owner: Claude) — 0.0.2
// An extension = one game definition, stored as <repo>/extension.json (schema in docs/SPEC_0.0.2.md §3).
struct ExtensionInfo {
    std::wstring id, nameVi, nameEn, version, latestVersion, repo /* owner/name */, description;
    bool installed = false, builtin = false, enabled = true, updateAvailable = false;
};
std::wstring ExtensionsDir();                            // DataDir()\Extensions\<id>.json
std::vector<ExtensionInfo> ListExtensions();             // installed + known catalog (official 7 + Cfg().extRepos). Local only, fast.
bool RefreshExtensionCatalog(std::wstring& err);         // worker thread: fetches each repo's extension.json -> latestVersion/updateAvailable
bool InstallExtension(const std::wstring& repoOrUrl, std::function<void(int, const std::wstring&)> progress, std::wstring& err); // install or update
bool UninstallExtension(const std::wstring& id, std::wstring& err);   // removes the definition only; mods/importer files are kept
bool SetExtensionEnabled(const std::wstring& id, bool enabled, std::wstring& err);
bool AddExtensionRepo(const std::wstring& repoOrUrl, std::wstring& err); // validates + stores in Cfg().extRepos
void ReloadGames();                                      // rebuilds Games(); then posts WM_YOMI_GAMES to MainWindow()

// ---------------------------------------------------------------- GI FPS Unlocker (fps.cpp, owner: Claude) — 0.0.2
// Same model as XXMI Launcher: SpectrumQT/GI-FPS-Unlocker-Package (asset GENSHIN-FPS-UNLOCK-PACKAGE-v*.zip) in
// PackagesDir()\GI-FPS-Unlocker. The app never writes game memory itself; unlockfps_nc.exe starts the game.
struct FpsUnlockerStatus { bool installed = false; std::wstring version; };
FpsUnlockerStatus GetFpsUnlockerStatus();
bool InstallFpsUnlocker(std::function<void(int, const std::wstring&)> progress, std::wstring& err);
// Writes fps_config.json (GamePath, FPSTarget, AdditionalCommandLine) and returns the exe to start instead of the game.
bool PrepareFpsUnlocker(const GameDef& g, std::wstring& unlockerExe, std::wstring& err);
// ---- 0.0.4 settings-level FPS (fps.cpp, Claude; from TwintailTeam/KeqingUnlock). HSR + HI3 store their frame-rate cap in their own
// graphics settings (JSON in HKCU REG_BINARY). We change only those numbers (backup in DataDir()\Backups). No game memory access.
// UI (Settings > FPS Unlocker, Antigravity): one row per supported installed game: combobox GameFpsOptions(g) + "Apply", current value
// from ReadGameFpsSetting; "Apply on launch" = StateOf(g).fpsUnlock + StateOf(g).fpsTarget -> LaunchGame calls ApplyGameFpsSetting first.
bool SupportsGameFpsSetting(const GameDef& g);            // hsr, hi3
std::vector<int> GameFpsOptions(const GameDef& g);       // hsr {30,60,120}; hi3 {30,60,90,120}
bool ReadGameFpsSetting(const GameDef& g, int& fps, std::wstring& err);
bool ApplyGameFpsSetting(const GameDef& g, int fps, std::wstring& err);
// ---- 0.0.4 mod creator tools (fps.cpp, Claude) for MIMITools (MMT) / MIMIBlender users: 3Dmigoto [Hunting] in ImporterDir(g)\d3dx.ini
int  GetHuntingMode(const GameDef& g);                    // 0 off, 1 on, 2 on-but-hidden, -1 unknown (no d3dx.ini)
bool SetHuntingMode(const GameDef& g, int mode, std::wstring& err);   // edits only the "hunting =" line (d3dx.ini.yomi.bak once)
std::wstring FrameAnalysisDir(const GameDef& g);          // newest FrameAnalysis-* (F8 dump) or ImporterDir(g)
std::wstring OsDescription();      // e.g. "Windows 10.0.19045 x64"; 0.0.4 under Wine: "Windows 10.0.19045 x64 (Wine 10.0 / Linux)"
// ---- 0.0.4 Linux (Wine / Proton) support (util.cpp, Claude). The Windows build is the Linux build: it runs inside the game's
// Wine/Proton prefix (so 3Dmigoto can hook the game exactly like on Windows). See linux/ and docs/LINUX.md.
bool IsWine();                     // ntdll exports wine_get_version
std::wstring WineVersion();        // "10.0" or ""
std::wstring WineHostSystem();     // "Linux" / "Darwin" (wine_get_host_version) or ""
std::wstring WineHomeDir();        // Unix home as a Windows path ("Z:\home\user"), from WINEHOMEDIR / HOME; "" when not Wine
std::wstring UnixToWinePath(const std::wstring& unixPath); // "/home/u/x" -> "Z:\home\u\x" (Z: = "/" in every Wine prefix)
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
void ShowUpdateResult(HWND owner, ReleaseResult* r); // shows dialog (0.0.2: offers "Update now"), deletes r
// 0.0.2 self-update
enum class InstallKind { Portable, Setup, Msix };
InstallKind CurrentInstallKind();   // portable.txt -> Portable; running from WindowsApps -> Msix; else Setup
// Portable: downloads the matching Portable-<arch>.zip, replaces files after exit via a tiny cmd script, restarts.
// Setup: downloads Setup.exe and runs it with /S /UPDATE, then restarts. Msix: opens the Releases page (returns false, err empty).
// Returns true when the app must exit now (caller: PostMessage(MainWindow(), WM_CLOSE)).
bool DownloadAndApplyUpdate(const ReleaseInfo& rel, std::function<void(int, const std::wstring&)> progress, std::wstring& err);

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
bool ImportModArchive(const GameDef& g, const std::wstring& archivePath, std::wstring& err); // 0.0.2: .zip/.7z/.rar via ExtractArchive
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
std::vector<std::wstring> AutoDetectGameExe(const GameDef& g);   // registry uninstall keys + common folders + HoYoPlay + 0.0.2: DetectFromLaunchers(g)
// withMods: runs ExeDir()\YomiLoader64.exe. 0.0.2: if g.fpsUnlock && StateOf(g).fpsUnlock -> PrepareFpsUnlocker() and start that exe
// instead of the game exe (loader: "--exe <unlocker>"), still injecting into g.processExe.
bool LaunchGame(const GameDef& g, bool withMods, std::wstring& err);
bool UpdateD3dxLoaderSection(const std::wstring& d3dxIniPath, const std::wstring& target, const std::wstring& loader, std::wstring& err);

// ---------------------------------------------------------------- Unreal .pak skin mods (pakmods.cpp, owner: Antigravity) — 0.0.2
// For games with GameDef::pakSubdir (ToF, WuWa). Pure file management in the game's own ~mods folder; no signature bypass.
struct PakMod {
    std::wstring name;                 // base name without extension
    std::vector<std::wstring> files;   // full paths of .pak/.utoc/.ucas (+ ".disabled" when off) belonging to this mod
    ULONGLONG size = 0;
    bool enabled = true;
};
std::wstring PakModsDir(const GameDef& g);     // JoinPath(GameRootDir(g), g.pakSubdir) or "" when unknown
std::vector<PakMod> ScanPakMods(const GameDef& g);
bool SetPakModEnabled(const GameDef& g, PakMod& m, bool enable, std::wstring& err);   // rename <file> <-> <file>.disabled
bool ImportPakMod(const GameDef& g, const std::wstring& pathOrArchive, std::wstring& err); // .pak(+utoc/ucas siblings) or archive
bool DeletePakMod(const GameDef& g, const PakMod& m, std::wstring& err);               // to Recycle Bin

// ---------------------------------------------------------------- online mod search (search.cpp, owner: Antigravity) — 0.0.2
enum class ModSource { GameBanana = 0, Nexus = 1, ModDB = 2, CurseForge = 3,
                       AyakaMods = 4 /* 0.0.4: XenForo site, no API -> web search only (like ModDB). Mostly uncensored content:
                                        offered ONLY when Cfg().showNsfw is on */ };
struct ModSearchItem {
    ModSource src = ModSource::GameBanana;
    std::wstring id, name, author, url /* web page */, thumbUrl, summary, category;
    ULONGLONG likes = 0, downloads = 0, views = 0;
    bool nsfw = false;   // 0.0.3: GameBanana _aContentRatings/_sInitialVisibility, Nexus adultContent. Hidden unless Cfg().showNsfw
};
struct ModFileItem { std::wstring name, url; ULONGLONG size = 0; };
// GameBanana: public API apiv11. Nexus: GraphQL v2 (+ API key for downloads). CurseForge: needs Cfg().curseforgeApiKey.
// ModDB / AyakaMods: no API -> returns false with err empty and callers open ModSearchWebUrl(). Runs on worker threads only.
// 0.0.4: when g.gameBananaId == 0 GameBanana falls back to a site-wide search "<game name> <query>".
bool SearchMods(ModSource src, const GameDef& g, const std::wstring& query, int page, std::vector<ModSearchItem>& out, std::wstring& err);
bool GetModFiles(const ModSearchItem& item, std::vector<ModFileItem>& out, std::wstring& err);
std::wstring ModSearchWebUrl(ModSource src, const GameDef& g, const std::wstring& query);
// Downloads file into TempDir() and imports it (ImportModArchive or ImportPakMod for .pak). Worker thread.
bool DownloadAndInstallMod(const GameDef& g, const ModFileItem& f, std::function<void(int, const std::wstring&)> progress, std::wstring& err);

// ---------------------------------------------------------------- 0.0.3 Mod Menu (skin only) + tools (modmenu.cpp, owner: Antigravity)
// Skin-only "mod menu": reads 3Dmigoto [Key*] sections of a mod's .ini files (the keys mod authors give to switch skin
// variants / outfits / accessories). The user can rebind the key and choose the default variant ($var in [Constants]).
// NO gameplay settings: sections that do not write a $variable, and any non-[Key*] section, are never shown or edited.
struct ModKeyBind {
    std::wstring iniPath;        // full path of the .ini
    std::wstring section;        // e.g. L"KeySwapOutfit" (without brackets)
    std::wstring key;            // current "key = " value, e.g. L"VK_UP", L"ctrl alt 1"
    std::wstring type;           // "cycle" | "toggle" | "hold" | "activate" (3Dmigoto default when absent)
    std::wstring varName;        // first $variable the section writes, e.g. L"$swapvar"
    std::wstring values;         // its value list as written, e.g. L"0,1,2"
    std::wstring defaultValue;   // value in [Constants] "global persist $swapvar = 0" ("" if not found)
};
std::vector<ModKeyBind> ReadModKeyBinds(const ModInfo& m);
// Rewrites only the "key =" line of b.section and the "$var =" initialiser in [Constants]. Keeps encoding/BOM/line endings.
// Creates "<ini>.yomi.bak" once before the first edit. Empty newKey/newDefault = keep.
bool WriteModKeyBind(const ModKeyBind& b, const std::wstring& newKey, const std::wstring& newDefault, std::wstring& err);
bool RestoreModIniBackup(const ModInfo& m, std::wstring& err);   // copies every *.ini.yomi.bak back
bool IsGameRunning(const GameDef& g);                            // process g.processExe exists (Toolhelp32)
// Focuses the game window and sends F10 (3Dmigoto "reload_fixes") with SendInput; returns false if the game is not running.
bool SendReloadKey(const GameDef& g);

// Enabled mods that override the same 3Dmigoto hash (TextureOverride*/ShaderOverride* "hash =") -> skins fighting each other.
struct ModConflict { std::wstring hash; std::vector<std::wstring> mods; /* displayName */ };
std::vector<ModConflict> FindModConflicts(const GameDef& g);

// Importer integrity (XXMI style): d3dx.ini, d3d11.dll (or 3dmloader/XXMI libs), Core/<importer>/main.ini, ShaderFixes/, Mods/.
struct IntegrityReport { bool ok = false; std::vector<std::wstring> missing; /* relative paths */ };
IntegrityReport CheckImporterIntegrity(const GameDef& g);

// Preset cycling for the global hotkeys: applies the next (dir=+1) / previous (dir=-1) preset of g in alphabetical order,
// stores it in StateOf(g).lastPreset, then SendReloadKey(g) when Cfg().modAutoReload. outName = applied preset.
bool CyclePreset(const GameDef& g, int dir, std::wstring& outName, std::wstring& err);


// ---------------------------------------------------------------- 0.0.4 asset mods (assetmods.cpp, owner: Antigravity)
// For games with GameDef::modType == ModType::Asset (Blue Archive, Punishing: Gray Raven, Aether Gazer, The Seven Deadly Sins).
// A mod is a folder stored in AssetModsDir(g)\<name>\ whose files mirror AssetTargetDir(g) (e.g. "BlueArchive_Data\...\x.bundle").
// Enabling = back up every original file it replaces into AssetModsDir(g)\_backup\<name>\ (and remember files it adds) in
// AssetModsDir(g)\_applied\<name>.txt, then copy the mod files over the game. Disabling = restore originals + delete added files.
// Never touches files outside AssetTargetDir(g); rejects "..", ":" and absolute paths (zip-slip). Visual/skin mods only.
struct AssetMod {
    std::wstring name;                 // folder name in AssetModsDir(g)
    std::wstring path;                 // full path of the stored copy
    std::wstring preview;              // preview.png/jpg in the mod root or ""
    std::vector<std::wstring> files;   // relative paths the mod provides (relative to AssetTargetDir(g))
    ULONGLONG size = 0;
    bool enabled = false;              // currently applied to the game folder (_applied\<name>.txt exists)
    bool outdated = false;             // applied, but a game file no longer matches the mod copy (game update) -> Re-apply
};
std::wstring AssetModsDir(const GameDef& g);    // StorageDir()\AssetMods\<id>
std::wstring AssetTargetDir(const GameDef& g);  // ParentOf(StateOf(g).exePath) + g.assetRoot ("" if the exe is unknown)
std::vector<AssetMod> ScanAssetMods(const GameDef& g);
bool ImportAssetMod(const GameDef& g, const std::wstring& pathOrArchive, std::wstring& err); // archive or folder -> stored (not applied)
bool SetAssetModEnabled(const GameDef& g, AssetMod& m, bool enable, std::wstring& err);      // apply / restore (rolls back on error)
bool ReapplyAssetMods(const GameDef& g, std::wstring& err);     // re-copies every enabled mod (after a game update)
bool RestoreAllAssetMods(const GameDef& g, std::wstring& err);  // disables every applied mod -> game files back to original
bool DeleteAssetMod(const GameDef& g, const AssetMod& m, std::wstring& err);                 // disables first, then Recycle Bin
std::vector<ModConflict> FindAssetConflicts(const GameDef& g);  // stored mods that provide the same relative file (hash = that path)

} // namespace yomi
