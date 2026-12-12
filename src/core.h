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

#define YOMI_VERSION      L"0.1.1"     // 0.1.1 (12/12/2026): logo set (ICO 10 sizes, Appx scale/targetsize), GIF/multi preview, sort, upstream sync. 0.1.0 (03/12/2026): extension packages (code + data in each *-Mod-Tool-Yomi repo, SHA-256 content store, no duplicate downloads), WebView2 in-app mod browser (Win10+), Android parity, upstream review of 237 repos
//#define YOMI_VERSION_PREV L"0.0.9"     // 0.0.9 (01/12/2026): Android app (3 APK), MSI installers, The Witcher 3 + League of Legends extensions (assetRootUp/assetWrap), FPS + Search catalogs (repos Yomi-Game-Mod-FPS / Yomi-Game-Mode-Search)
//#define YOMI_VERSION_PREV L"0.0.8"     // 0.0.8 (30/11/2026): Model Importer catalog (repo Yomi-Game-Mod-Model-Importer), unified Menu Mods, credits (authors+licenses), Win7..11 x86/x64/ARM64 + Linux audit
//#define YOMI_VERSION_PREV L"0.0.7"     // 0.0.7 (29/11/2026): native GI FPS unlocker, character hash db, Genshin tools, ReShade, GB 16433/23016, mod
                                       // detail from web, suggested mods, CurseForge direct download. 0.0.6: 0.0.6 (29/11/2026): HoyoModManagerGo parity (space saver, exclusions, playlists, alt textures, remote
                                       // control server), 6 more GameBanana tools, companion apps, game-running guard. 0.0.5.1: gbtools.cpp
#define YOMI_APP_NAME     L"Yomi-Game Mod Launcher"
#define YOMI_REPO_OWNER   L"YomiHub-Project"
#define YOMI_REPO_NAME    L"Yomi-Game-Mode"
#define YOMI_REPO_URL     L"https://github.com/YomiHub-Project/Yomi-Game-Mode"
#define YOMI_RELEASES_URL L"https://github.com/YomiHub-Project/Yomi-Game-Mode/releases"
#define YOMI_ISSUES_URL   L"https://github.com/YomiHub-Project/Yomi-Game-Mode/issues/new"
#define YOMI_LOADER_EXE   L"YomiLoader64.exe"
// 0.0.5: extensions are NOT bundled any more. The app reads the catalog published by the Yomi-Website repo
// (sheet "Update": "Ứng dụng sẽ quét website này để lấy Extension Game Mod" -> Settings > Extensions > "Thêm Repo Extension").
#define YOMI_EXT_INDEX_URL      L"https://yomihub-project.github.io/Yomi-Website/game-mod/extensions.json"
#define YOMI_EXT_INDEX_FALLBACK L"https://raw.githubusercontent.com/YomiHub-Project/Yomi-Website/main/game-mod/extensions.json"
#define YOMI_WEBSITE_URL        L"https://yomihub-project.github.io/Yomi-Website/game-mod/"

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
enum class ModType { Migoto = 0 /* 3Dmigoto importer + Mods folder */, Asset = 1 /* 0.0.4: file-replacement mods (Unity/UE games;
                                                                                    0.0.5 also GTA V: files mirror the game root) */ };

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
    // ---- 0.0.9 (extension.json "assetRootUp", "assetWrap") — The Witcher 3 (exe in bin\x64), League of Legends (cslol-manager)
    const wchar_t* contentNoteVi = nullptr;    // 0.0.9 manifest "contentNote" (warning band on the game page; GTA V keeps its own text)
    const wchar_t* contentNoteEn = nullptr;
    const wchar_t* toolLinks = nullptr;        // 0.0.9 "toolLinks": "name\turl\n..." shown under Menu Mods > Công cụ (game tương ứng)
    int            assetRootUp = 0;            // Asset games: go up N (0..3) folders from the exe folder before appending assetRoot
    const wchar_t* assetWrap = nullptr;        // "pattern=prefix|..." top-level entries of an imported mod matching pattern (*,?) are moved
                                               // into prefix\ ("mod*=mods", "dlc*=dlc"); prefix "{mod}" = wrap everything into a folder named
                                               // after the mod (cslol-manager installed\<mod>\META,WAD). Entries equal to prefix are kept.
    // ---- 0.0.5 (extension.json "icon", "launchArgs", "singlePlayerOnly", "fomod", "steamAppIds", "search.*")
    const wchar_t* iconUrl = nullptr;          // logo URL from the manifest (Yomi-Website/Yomi-Logo). Downloaded at install to
                                               // DataDir()\Icons\ext\<id>.png - never compiled into the exe
    const wchar_t* defaultLaunchArgs = nullptr;// used when StateOf(g).launchArgs is empty (GTA V: L"-scOfflineOnly")
    bool           singlePlayerOnly = false;   // GTA V: mods are for Story Mode only -> warning banner + offline launch args
    bool           fomod = false;              // archives may contain fomod\ModuleConfig.xml (Nexus FOMOD installer) -> option dialog
    int            steamAppId = 0;             // first of "steamAppIds" (launch via steam://rungameid when the exe is a Steam copy)
    const wchar_t* modrinthQuery = nullptr;    // search.modrinth   : Modrinth facet/game slug (nullptr = source not offered)
    const wchar_t* thunderstoreCommunity = nullptr; // search.thunderstore : community slug, e.g. L"lethal-company"
    int            workshopAppId = 0;          // search.steamWorkshop: Steam AppID whose Workshop is searched (0 = none)
    const wchar_t* webSources = nullptr;       // search.web: '|' list of extra web-only source keys for this game,
                                               // e.g. L"gta5mods" ("modthesims","planetminecraft","flightsimto","spacedock",
                                               // "modworkshop","runeforge" are offered only when listed here or on the site-wide search)
};
// Games() now returns the games of all ENABLED, INSTALLED extensions (extensions.cpp keeps the storage alive).
// 0.0.5: NOTHING is built in. First run = empty list + "Kho Extension" (catalog from YOMI_EXT_INDEX_URL). Installed manifests live
// in DataDir()\Extensions (users upgrading from <= 0.0.4 keep the ones already there).
// After ReloadGames() indices can change: pages must re-read Games() when they receive WM_YOMI_GAMES.
const std::vector<GameDef>& Games();
const GameDef* FindGame(const std::wstring& id);
// Icon of the user's own installed game exe (extracted at runtime, never bundled). nullptr if exe unknown. Cached; do not destroy.
HICON GameIcon(const GameDef& g, int size);
// 0.0.4 (games.cpp, Claude). GameIcon order: StateOf(g).customIcon -> 0.0.5: extension logo DataDir()\Icons\ext\<id>.png
// (downloaded from g.iconUrl when the extension is installed/updated) -> icon of the user's game exe -> nullptr.
// When GameIcon returns nullptr the UI draws a letter badge: GameInitials(g) on g.accent (never a bundled logo).
std::wstring GameInitials(const GameDef& g);   // "GI", "HI3", "HSR", "WW", "ZZZ", "AE", "ToF", "BA", "PGR", "AG", "7DS"; others: first letters
// Copies an image the user picked (.ico .png .jpg .jpeg .bmp, <= 5 MB) to DataDir()\Icons\<id>.<ext>, sets StateOf(g).customIcon,
// SaveConfig(), clears the icon cache. imagePath "" = remove the custom icon (back to the exe icon / badge).
bool SetCustomGameIcon(const GameDef& g, const std::wstring& imagePath, std::wstring& err);
void ClearGameIconCache();
// 0.0.5 GTA V helpers (games.cpp, Claude). Script Hook V (dev-c.com, not redistributable) = ScriptHookV.dll + dinput8.dll in the
// game folder. The app only reports it and links the official page; it never downloads or bundles it.
bool GtaScriptHookInstalled(const GameDef& g);
std::wstring EffectiveLaunchArgs(const GameDef& g);   // StateOf(g).launchArgs, or g.defaultLaunchArgs when empty

// ---------------------------------------------------------------- config & paths (config.cpp, owner: Claude)
struct CompanionApp { std::wstring path, args; };   // 0.0.6: app started together with a game (hmm.cpp)
struct GameState {
    std::wstring exePath;       // full path to the game exe chosen/detected
    std::wstring launchArgs;    // extra command line
    std::wstring lastPreset;
    bool fpsUnlock = false;     // 0.0.2: launch through GI FPS Unlocker (only if GameDef::fpsUnlock)
    int  fpsTarget = 120;       // 0.0.2: FPS target written to fps_config.json (30..360)
    std::wstring customIcon;    // 0.0.4: user-chosen icon copied to DataDir()\Icons\<id>.<ext> ("" = icon of the game exe)
    // ---- 0.0.6
    std::vector<std::wstring> excluded;     // mod folder names batch actions never touch (HoyoModManagerGo exclusions)
    std::vector<CompanionApp> companions; // apps started with the game (GB 15208 / 16627)
    bool closeCompanions = true;            // close them again when the game exits
    bool elevatedShortcut = false;          // Task Scheduler shortcut created (GB 19615)
    // ---- 0.0.7
    bool fpsNative = true;                  // GI: use bundled tools\FpsUnlock\unlockfps.exe (xiaonian233, no .NET); false = SpectrumQT package
    std::wstring charFilter;                // game page: show only mods of this character ("" = all)
    int sortMode = 0;                       // 0.1.1 game page sort: 0 = name A-Z, 1 = recently updated, 2 = best match (search), 3 = enabled first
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
    // ---- 0.0.5
    std::vector<std::wstring> extIndexes; // extension catalog URLs (websites). Default { YOMI_EXT_INDEX_URL }. Settings > Extensions > Thêm Repo Extension
    bool extAutoUpdate = false;       // install extension updates automatically after the catalog refresh at startup
    // ---- 0.0.6
    bool spaceSaver = false;          // pack disabled mods into ModArchive zips (HoyoModManagerGo "space saver")
    bool remoteEnabled = false;       // remote-control server (phone companion web app)
    int  remotePort = 8642;
    std::wstring remoteToken;         // generated on first enable
    bool warnGameRunning = true;      // ROADMAP #24
    // ---- 0.0.7
    int  giServer = 0;                // Genshin tools: 0 = Asia (UTC+8), 1 = America (UTC-5), 2 = Europe (UTC+1) — domain schedule reset 04:00
    bool suggestedMods = true;        // show "Mod gợi ý" block in Tìm mod
    // ---- 0.0.8 (Settings > Model Importer)
    int  impSource = 0;               // 0 = Yomi catalog (repo Yomi-Game-Mod-Model-Importer, importers.json), 1 = upstream repos only (GameDef pkgOwner/pkgRepo)
    bool impCheckOnStart = true;      // check installed importers for new releases in the background at startup (no download)
    bool impAutoUpdate = false;       // also download + install importer updates found at startup (skipped while the game runs)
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

// 0.0.3: mod sources on/off (config.cpp, Claude). 0.0.4: 5 sources (AyakaMods = 4). 0.0.5: 15 (sheet "Website Game Mod")
const wchar_t* ModSourceKey(int src);          // 0..14 -> L"gamebanana", L"nexus", L"moddb", L"curseforge", L"ayakamods", L"modrinth",
                                               // L"thunderstore", L"steamworkshop", L"gta5mods", L"modthesims", L"planetminecraft",
                                               // L"flightsimto", L"spacedock", L"modworkshop", L"runeforge"
const wchar_t* ModSourceName(int src);         // display name: "GameBanana", "Nexus Mods", ... "RuneForge"
const wchar_t* ModSourceHome(int src);         // site home URL (sheet "Website Game Mod")
int  ModSourceCount();                         // 0.0.5: 15
// 0.0.5: true when src can search for g: enabled in settings AND (GameBanana/ModDB/ModWorkshop: always; Nexus: g.nexusDomain;
// CurseForge: g.curseforgeId; AyakaMods: showNsfw; Modrinth: g.modrinthQuery; Thunderstore: g.thunderstoreCommunity;
// SteamWorkshop: g.workshopAppId; others: listed in g.webSources).
bool SourceAppliesTo(int src, const GameDef& g);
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
bool PickFiles(HWND owner, const wchar_t* filter, std::vector<std::wstring>& out);
// 0.0.8 QA fix (Claude): while a ModBatchScope lives on the current thread, SetModEnabled() does not send F10 itself; the bulk
// operation (Bật/Tắt tất cả, Bật/Tắt đã chọn, "Chỉ bật mod này") sends ONE reload at the end (was one F10 per mod).
struct ModBatchScope { ModBatchScope(); ~ModBatchScope(); bool prev; };   // 0.0.8: multi-select (OFN_ALLOWMULTISELECT)
bool PickSaveFile(HWND owner, const wchar_t* filter, const wchar_t* defName, std::wstring& out);
bool ExtractZip(const std::wstring& zipPath, const std::wstring& destDir, std::wstring& err, std::function<void(int)> pct = nullptr);
bool PickFolder(HWND owner, const std::wstring& title, std::wstring& out);              // 0.0.2 (SHBrowseForFolder, Win7-safe)
std::wstring GameRootDir(const GameDef& g);   // 0.0.2: folder of the game exe walked up until pakSubdir's first segment exists ("" if unknown)
// 0.0.2: Desktop shortcut "<game name> (Yomi)" -> this exe with "--launch <id>" (+ " --mods" when withMods). Icon = game exe icon.
bool CreateGameShortcut(const GameDef& g, bool withMods, std::wstring& err);

// ---------------------------------------------------------------- archives (archive.cpp, owner: Claude) — 0.0.2
bool IsArchiveFile(const std::wstring& path);       // .zip / .7z / .rar (case-insensitive)
// 0.0.5 (Rar/Zip Unpack project: PeaZip, libarchive, mholt/archiver, ratarmount, ZipXtract, Keka, MacPacker, HatchZip):
// also .tar .tar.gz .tgz .tar.xz .txz .tar.bz2 .tbz2 .gz .xz .bz2 .cab .iso .zipx and split archives (.7z.001, .zip.001,
// .part1.rar). The format is detected from the file's magic bytes, not only the extension (renamed .zip that is really .rar etc.).
// Order: built-in (zip miniz, 7z LZMA SDK) -> 7-Zip / PeaZip's 7z.exe -> WinRAR UnRAR.exe -> Windows tar.exe (libarchive).
// A mod archive that contains exactly one inner archive is extracted again (nested). Password-protected -> clear err.
enum class ArchiveFormat { Unknown, Zip, SevenZip, Rar, Tar, Gzip, Xz, Bzip2, Cab, Iso };
ArchiveFormat DetectArchiveFormat(const std::wstring& path);   // magic bytes
std::wstring ArchiveToolsStatus();   // Settings > About "Công cụ giải nén"
// 0.0.5 QA fix #7: file name without archive extensions -> mod name ("Skin.tar.gz" -> "Skin", "Skin.zip.001" -> "Skin",
// "Skin.part1.rar" -> "Skin", "Skin.zip" -> "Skin"). Used by ImportModArchive / ImportAssetMod.
std::wstring ArchiveBaseName(const std::wstring& path);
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
    bool installed = false, builtin = false /* 0.0.5: "official" = listed by YOMI_EXT_INDEX_URL */, enabled = true, updateAvailable = false;
    // 0.0.5
    std::wstring iconPath;    // local PNG (DataDir()\Icons\ext\<id>.png) or ""
    std::wstring catalog;     // index URL that lists it ("" = added as a GitHub repo)
    std::wstring nsfwNote;    // manifest "contentNote" (shown under the name)
    // UI status priority (fixes 0.0.4 ROADMAP #19): !installed -> "Chưa cài"; installed && !enabled -> "Đã tắt" (+ " · có bản x"
    // when updateAvailable); updateAvailable -> "Có bản cập nhật x"; else "Đã cài x". Use ExtensionStatusText(e).
};
std::wstring ExtensionStatusText(const ExtensionInfo& e);   // extensions.cpp (Claude), translated
std::wstring ExtensionIconPath(const std::wstring& id);    // DataDir()\Icons\ext\<id>.png if downloaded, else ""
// 0.0.5 (sheet line 15 "lưu vào cả trong ứng dụng"): ExeDir()\docs\EXTENSION_GUIDE.html when shipped with the app (Setup,
// Portable, MSIX), else the GitHub URL. Settings > Extensions > "Hướng dẫn tạo Extension" opens this.
std::wstring ExtensionGuideUrl();
std::wstring ExtensionsDir();                            // DataDir()\Extensions\<id>.json
std::vector<ExtensionInfo> ListExtensions();             // installed + catalog (website indexes + Cfg().extRepos). Local only, fast.
bool RefreshExtensionCatalog(std::wstring& err);         // worker thread: fetches each repo's extension.json -> latestVersion/updateAvailable
bool InstallExtension(const std::wstring& repoOrUrl, std::function<void(int, const std::wstring&)> progress, std::wstring& err); // install or update
bool UninstallExtension(const std::wstring& id, std::wstring& err);   // removes the definition only; mods/importer files are kept
bool SetExtensionEnabled(const std::wstring& id, bool enabled, std::wstring& err);
bool AddExtensionRepo(const std::wstring& repoOrUrl, std::wstring& err); // validates + stores in Cfg().extRepos
// 0.0.5: catalog websites. url = an index JSON ("…/extensions.json") or a site folder ("…/game-mod/" -> + "extensions.json").
// Index schema (docs/SPEC_0.0.5.md §2): { "schema":1, "name":"…", "extensions":[ { "id","repo","version","name":{vi,en},
// "icon","manifest","nsfw" } ] }. Validates by downloading it; stores in Cfg().extIndexes. RemoveExtensionIndex never removes the default.
bool AddExtensionIndex(const std::wstring& url, std::wstring& err);
bool RemoveExtensionIndex(const std::wstring& url, std::wstring& err);
// Installs every extension of the default catalog that is not installed and not removed by the user (first-run "Cài tất cả").
bool InstallAllFromCatalog(std::function<void(int, const std::wstring&)> progress, std::wstring& err);
// selftest only: installs the test manifests compiled into the selftest (never called by the normal UI).
void SelftestInstallTestExtensions();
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
enum class InstallKind { Portable, Setup, Msix, Msi /* 0.0.9: installed by the WiX .msi (marker file install_source.msi) */ };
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
    // ---- 0.0.6
    bool packed = false;       // stored as zip in ModArchiveDir(g) (space saver); path = zip path
    bool excluded = false;     // IsModExcluded()
    bool noIni = false;        // ROADMAP #26: image/texture-only mod without .ini -> UI shows "Không có INI" (not an error)
    // ---- 0.0.7
    std::wstring character;    // DetectModCharacter() result ("" = unknown). Filled by ScanMods when the game's hashdb is cached
    // ---- 0.1.1 (Claude)
    std::vector<std::wstring> previews;  // every preview image (preview.* first, junk textures filtered, <= 12); previews[0] == preview
    ULONGLONG mtime = 0;       // last write time of the mod folder (FILETIME as 64-bit), for the "Mới cập nhật" sort
};
std::vector<std::wstring> FindPreviewImages(const std::wstring& modDir);   // 0.1.1: png/jpg/jpeg/bmp/gif in the mod root + preview(s)/screenshots/images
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
                                        offered ONLY when Cfg().showNsfw is on */,
                       // 0.0.5 (sheet "Website Game Mod"). API = in-app results; web = opens ModSearchWebUrl() in the browser.
                       Modrinth = 5 /* API api.modrinth.com/v2/search */, Thunderstore = 6 /* API thunderstore.io/c/<community> */,
                       SteamWorkshop = 7 /* web steamcommunity.com/workshop/browse/?appid= */, Gta5Mods = 8 /* web gta5-mods.com */,
                       ModTheSims = 9 /* web */, PlanetMinecraft = 10 /* web */, FlightsimTo = 11 /* web */,
                       SpaceDock = 12 /* API spacedock.info/api/search/mod */, ModWorkshop = 13 /* API api.modworkshop.net */,
                       RuneForge = 14 /* web */ };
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
std::wstring AssetTargetDir(const GameDef& g);  // ParentOf(StateOf(g).exePath) [up g.assetRootUp] + g.assetRoot ("" if the exe is unknown)
bool AssetWrapMatches(const GameDef& g, const std::wstring& topName, bool includeModWrap);  // 0.0.9: name matches an assetWrap rule
int  ApplyAssetWrap(const GameDef& g, const std::wstring& modDir, const std::wstring& modName); // 0.0.9: returns entries moved, -1 on error
std::vector<AssetMod> ScanAssetMods(const GameDef& g);
bool ImportAssetMod(const GameDef& g, const std::wstring& pathOrArchive, std::wstring& err); // archive or folder -> stored (not applied)
bool SetAssetModEnabled(const GameDef& g, AssetMod& m, bool enable, std::wstring& err);      // apply / restore (rolls back on error)
bool ReapplyAssetMods(const GameDef& g, std::wstring& err);     // re-copies every enabled mod (after a game update)
bool RestoreAllAssetMods(const GameDef& g, std::wstring& err);  // disables every applied mod -> game files back to original
bool DeleteAssetMod(const GameDef& g, const AssetMod& m, std::wstring& err);                 // disables first, then Recycle Bin
std::vector<ModConflict> FindAssetConflicts(const GameDef& g);  // stored mods that provide the same relative file (hash = that path)


// ---------------------------------------------------------------- 0.0.5 FOMOD installer (fomod.cpp, owner: Antigravity)
// From Nexus-Mods/fomod-installer: archives with fomod\ModuleConfig.xml (+ optional fomod\info.xml) describe install steps,
// option groups (SelectExactlyOne / SelectAtMostOne / SelectAtLeastOne / SelectAny / SelectAll) and file/folder mappings.
// Only XML is read (C# script installers are NOT executed). Paths are zip-slip checked. Used by ImportAssetMod for games with
// g.fomod and by DownloadAndInstallMod. Encoding: UTF-8 / UTF-16 (BOM) XML.
struct FomodPlugin { std::wstring name, description, image /* relative */; std::vector<std::pair<std::wstring,std::wstring>> files;
                     /* source (relative to archive root) -> destination (relative to the mod root); folder when source ends with '\' */
                     bool required = false, recommended = false, notUsable = false; };
struct FomodGroup  { std::wstring name, type /* SelectExactlyOne|SelectAtMostOne|SelectAtLeastOne|SelectAny|SelectAll */;
                     std::vector<FomodPlugin> plugins; };
struct FomodStep   { std::wstring name; std::vector<FomodGroup> groups; };
struct FomodConfig { std::wstring moduleName, author, version, image;
                     std::vector<std::pair<std::wstring,std::wstring>> requiredFiles;   // always installed
                     std::vector<FomodStep> steps; };
bool HasFomod(const std::wstring& extractedDir);                                     // fomod\ModuleConfig.xml (case-insensitive)
bool ParseFomod(const std::wstring& extractedDir, FomodConfig& out, std::wstring& err);
// selection[step][group] = indexes of chosen plugins. Copies requiredFiles + chosen plugin files into outDir.
bool ApplyFomod(const std::wstring& extractedDir, const FomodConfig& cfg, const std::vector<std::vector<std::vector<int>>>& selection,
                const std::wstring& outDir, std::wstring& err);
// UI (ui_game.cpp): modal wizard, one page per step, radio/checkbox per group type, description + image preview. false = cancelled.
bool ShowFomodWizard(HWND owner, const std::wstring& extractedDir, const FomodConfig& cfg,
                     std::vector<std::vector<std::vector<int>>>& selection);

// ---------------------------------------------------------------- 0.0.5 skin menu (assetmods.cpp + modmenu.cpp, owner: Antigravity)
// Sheet: "cập nhật các tính năng liên quan tới menu mod liên quan đến mod skin". Visual/skin only - never gameplay.
// (a) Asset games (BA, PGR, AG, 7DS, GTA V): stored mods that replace the same game file are skin VARIANTS of one slot
//     (e.g. 3 outfits for one character). The Skin Menu shows one row per slot with a combobox of variants (+ "Gốc / Original").
struct SkinSlot { std::wstring slot /* shared relative file, or the first one */; std::vector<std::wstring> variants /* mod names */;
                  int active = -1 /* index in variants, -1 = original game file */; };
std::vector<SkinSlot> AssetSkinSlots(const GameDef& g);
bool SelectAssetSkin(const GameDef& g, const std::wstring& slot, int variant /* -1 = original */, std::wstring& err); // disables the
                                                     // other variants of that slot, enables the chosen one (rollback on error)
// (b) 3Dmigoto games: skin-fix after a game update (hash remap like the community GIMI/SRMI/ZZMI fix scripts). Table source:
//     manifest "hashFixes":[{"old":"a1b2c3d4","new":"e5f6a7b8","note":"Raiden 5.4"}] and/or a user .txt/.csv "old,new" file.
//     Rewrites only "hash = <old>" lines (case-insensitive) in the mod's .ini files; "<ini>.yomi.bak" once before the first edit.
struct HashFix { std::wstring oldHash, newHash, note; };
std::vector<HashFix> ManifestHashFixes(const GameDef& g);                         // from the installed extension.json
bool LoadHashFixFile(const std::wstring& path, std::vector<HashFix>& out, std::wstring& err);
bool ApplyHashFixes(const GameDef& g, const ModInfo& m, const std::vector<HashFix>& fixes, int& replaced, std::wstring& err);
// (c) Mod cleanup (XXMI "optimize mods" idea, safe subset): reports + (when fix=true) removes junk files (Thumbs.db, desktop.ini,
//     .DS_Store, __MACOSX\, *.tmp), empty mod folders, duplicate [TextureOverride*] section names inside one .ini (report only),
//     *.yomi.bak older than the current .ini (report only). Returns human-readable lines.
std::vector<std::wstring> CleanupMods(const GameDef& g, bool fix, std::wstring& err);

// ---------------------------------------------------------------- 0.0.5 update: GameBanana community tools (gbtools.cpp, owner: Claude)
// Native C++ ports (no Python / no 8-50 MB PyInstaller exe) of GameBanana 3Dmigoto repair tools, used with the authors' permission
// (confirmed by the project owner 29/11/2026, see docs/GB_TOOLS.md). All edits: preview first; before the first write of a batch every
// touched file is copied to <modDir>\_yomi_fix_backup\<yyyymmdd-hhmmss>\<relative path>; RollbackModFix restores the newest batch.
// Only .ini files are edited. Never touches files outside modDir. Works on one mod folder (refuses ModsDir(g) itself: "pick one mod").
enum class ModFixKind {
    ORFix,          // GB 25017 ORFix Repair (Flying Edelweiss / wonidie66) + LeoTools ORFixGuide: add/restore ORFix/NNFix runs in
                    //   character [TextureOverride*] sections (standard 2/3/4-slot layouts, keeps t70 outline / TexFx masks)
    ORFixComplex,   // GB 21138 ORFix Applier for Complex Toggle Mods (Sanddino): per selected section, insert run lines inside every
                    //   if/else branch that binds ps-t0..t2 (merged / many-toggle single .ini) — sections from ListFixSections()
    FaceFix,        // GB 21052 Face Fix (Sanddino) + ORFix Repair FACE-*: face Diffuse via "this =", stop makeup vanishing/rings
    Slot57,         // GB 20070 GI 5.7 fix (ZaRe4p3r): ps-t0/t1/t2 -> ps-t6/t0/t1 in texture sections; marker line keeps it idempotent
    Slot57Undo,     //   undo of Slot57 (only files carrying the Yomi/57fix marker)
    Gi72,           // 0.0.7: GB 16433 "7.2 Fix All Character Mods" (SilentNightSound/Gustav0_) - GI mods 3.0..5.5 (Genshin only)
    Gi41            // 0.0.6: GB 14912 "4.1 Fix All Character Mods" (SilentNightSound v2.6) - old -> 4.1 hashes (Genshin only)
};
struct ModFixChange { std::wstring file /* relative to modDir */; int line = 0; std::wstring ruleId, before, after; };
struct ModFixReport {
    int filesScanned = 0, filesChanged = 0;
    std::vector<ModFixChange> changes;      // preview == what will be / was written
    std::vector<std::wstring> notes;        // skipped / unsupported (SAFE-001: unchanged when evidence is insufficient)
    std::wstring backupDir;                 // set after a real run
};
struct FixSection { std::wstring file, section; int bindings = 0; bool hasFix = false; };
std::vector<FixSection> ListFixSections(const std::wstring& modDir);              // [TextureOverride*]/[CommandList*] with ps-t binds
bool RunModFix(const GameDef& g, const std::wstring& modDir, ModFixKind kind, bool preview, ModFixReport& rep, std::wstring& err,
               const std::vector<FixSection>* onlySections = nullptr /* ORFixComplex: chosen sections; others: all */);
bool RollbackModFix(const std::wstring& modDir, std::wstring& err);               // newest _yomi_fix_backup batch
bool HasModFixBackup(const std::wstring& modDir);
// ORFix.ini runtime library (LeoTools, MPL-2.0, bundled as ExeDir()\tools\ORFix\ORFix.ini): copies into ImporterDir(g)\Mods\ (folder)
// ORFix\ (or updates when older). GI/HI3/HSR/ZZZ importers only. Required by ORFix/NNFix runs added above.
bool EnsureORFixLibrary(const GameDef& g, std::wstring& version, std::wstring& err);
// GB 18776 Add_Skin (beast_w11 / CODER-T101): merge skin variant .ini files into one master .ini with namespaces + a $swapvar
// cycle key. preview=true fills rep without writing. Originals renamed "DISABLED_<name>.ini" (+ backup batch like RunModFix).
bool MergeSkinsIntoMaster(const std::wstring& masterIni, const std::vector<std::wstring>& newInis, const std::wstring& cycleKey,
                          bool preview, ModFixReport& rep, std::wstring& err);

// Community tools catalog (Settings -> "Công cụ cộng đồng"; UI owner: Antigravity). Script tools above are built in; full mod
// managers are downloaded on demand from their official GameBanana file (not bundled: 14–136 MB each) into StorageDir()\Tools\<id>.
struct CommunityTool {
    const wchar_t* id; int gbId; const wchar_t* name; const wchar_t* author; const wchar_t* license;
    const wchar_t* builtIn;       // L"" = external app; else short Vietnamese name of the built-in feature
    const wchar_t* homepage;      // official GameBanana page
    const wchar_t* source;        // GitHub / source URL or L""
};
const std::vector<CommunityTool>& CommunityTools();

// GTA V skin list for Simple Trainer — port of "AddedPeds Generator and Importer for Simple Trainer" v1.1 (DeathOverload,
// gta5-mods.com; the .bat + .NET importer from the project folder "Game - Grand Theft Auto V"). Cosmetic only: fills the
// [AddedPeds] section (player skin / ped model list) of the user's own trainerv.ini. CSV: header "No,Enable,ModelName,DisplayName",
// ";" = comment, %1..%4 in fields 3/4 = that line's fields 1..4 (not recursive). Output "<Key2><No>=<v>" lines like the .bat.
bool GenerateAddedPeds(const std::wstring& csvPath, std::wstring& iniText, int& count, std::wstring& err);
// Replaces (or appends) [AddedPeds] in trainerv.ini with iniText; trainerv.ini.yomi.bak written first. preview: no write.
bool ImportAddedPeds(const std::wstring& trainerIni, const std::wstring& iniText, bool preview, std::wstring& err);
// 0.0.5 update selftest of gbtools.cpp (temp folder; ORFix/NNFix, complex, face, 5.7 + undo, rollback, merge, AddedPeds).
// Returns number of failures; lines "PASS ..."/"FAIL ...". Called by main.cpp --selftest (Antigravity wires it).
int SelftestGbTools(std::vector<std::wstring>& lines);

// ================================================================ 0.0.6 (SPEC docs/SPEC_0.0.6.md) =================================
// ---------------------------------------------------------------- HoyoModManagerGo parity (hmm.cpp, owner: Claude)
// (a) Space saver: a DISABLED 3Dmigoto mod can be packed into StorageDir()\ModArchive\<id>\<folderName>.zip (miniz, store+deflate)
//     and its folder removed (Recycle Bin). ScanMods() lists packed mods too (ModInfo::packed = true, enabled = false).
//     Enabling a packed mod unpacks it back into ModsDir(g) first. Cfg().spaceSaver = pack automatically when a mod is disabled.
std::wstring ModArchiveDir(const GameDef& g);                                   // StorageDir()\ModArchive\<id>
bool PackMod(const GameDef& g, const std::wstring& modFolder, std::wstring& err);      // folder (disabled) -> zip, folder to Recycle Bin
bool UnpackMod(const GameDef& g, const std::wstring& folderName, std::wstring& err);   // zip -> ModsDir(g)\<folderName>, zip removed
std::vector<std::wstring> ListPackedMods(const GameDef& g);                     // folder names stored as zip
bool ZipFolder(const std::wstring& srcDir, const std::wstring& zipPath, std::wstring& err, std::function<void(int)> pct = nullptr);
// (b) Exclusions: folders inside ModsDir(g) the batch actions never touch ("Chỉ bật mod này", presets, playlists, cleanup, pack,
//     "Bật đã chọn"). Stored in GameState::excluded (folder names, case-insensitive). ModInfo::excluded = true for them.
bool IsModExcluded(const GameDef& g, const std::wstring& folderName);
void SetModExcluded(const GameDef& g, const std::wstring& folderName, bool excluded);   // caller SaveConfig()
// (c) Playlists (HMMGo "Create and load playlists"): a playlist = named, shareable list of enabled mods (+ GameBanana ids) saved as
//     PresetsDir(g)\<name>.yomiplaylist.json. Load = enable exactly those mods (excluded folders untouched); missing mods reported
//     in missing[] (with their GameBanana link when known so the user can download them from Tìm kiếm Mod).
struct PlaylistEntry { std::wstring folder, gbUrl; };
struct Playlist { std::wstring name, game; std::vector<PlaylistEntry> mods; };
std::vector<std::wstring> ListPlaylists(const GameDef& g);
bool SavePlaylist(const GameDef& g, const std::wstring& name, std::wstring& err);       // from the currently enabled mods
bool LoadPlaylist(const GameDef& g, const std::wstring& name, std::vector<std::wstring>& missing, std::wstring& err);
bool DeletePlaylist(const GameDef& g, const std::wstring& name, std::wstring& err);
bool ExportPlaylist(const GameDef& g, const std::wstring& name, const std::wstring& destFile, std::wstring& err);
bool ImportPlaylist(const GameDef& g, const std::wstring& file, std::wstring& outName, std::wstring& err);
// (d) Alternative textures (HMMGo "Use alternative textures"): sub-folders of a mod whose name starts with "alt", "texture",
//     "textures", "variant" (case-insensitive) and that contain .dds files are texture packs. Applying copies the pack's .dds files over
//     the same-named .dds files of the mod (originals backed up once to <mod>\_yomi_tex_backup\). "" = restore originals.
struct AltTexturePack { std::wstring name, path; int files = 0; bool active = false; };
std::vector<AltTexturePack> ListAltTextures(const ModInfo& m);
bool ApplyAltTexture(const ModInfo& m, const std::wstring& packName, std::wstring& err);
// (e) Community hash table (ROADMAP #14): downloads <YOMI_HASHFIX_BASE><id>.csv ("old,new,note") from Yomi-Website into
//     DataDir()\HashFix\<id>.csv (cached 24 h). The skin-fix dialog merges it with ManifestHashFixes(g).
bool FetchCommunityHashFixes(const GameDef& g, std::vector<HashFix>& out, std::wstring& err);
// (f) Remote control (HMMGo "HTTP server" + companion app). Opt-in (Cfg().remoteEnabled, default OFF). Winsock server on
//     Cfg().remotePort (default 8642) bound to 0.0.0.0 so a phone on the same Wi-Fi can open http://<pc-ip>:<port>/?t=<token>.
//     Every request needs the token (Cfg().remoteToken, 16 random chars, generated on first enable). "/" serves a small
//     mobile web app (the companion app - works in any phone browser, can be "Add to Home screen"). JSON API:
//       GET  /api/games                       -> [{id,name}]
//       GET  /api/mods?game=<id>              -> [{folder,name,enabled,packed,excluded}]
//       POST /api/mods/toggle?game=&folder=&on=0|1
//       GET  /api/playlists?game=             POST /api/playlists/load?game=&name=
//       POST /api/reload?game=                (SendReloadKey)
//     All mod changes run on the UI thread (SendMessage to MainWindow with WM_YOMI_REMOTE) so the UI and the server never race.
#define WM_YOMI_REMOTE    (WM_APP + 7)  // 0.0.6: wParam = 0, lParam = RemoteCall*. main.cpp: HandleRemoteCall((RemoteCall*)lParam); NEVER delete it
                                        // (the server thread owns and frees it after the done event)
#define YOMI_HASHFIX_BASE L"https://yomihub-project.github.io/Yomi-Website/game-mod/hashfix/"   // + <game id>.csv
struct RemoteCall { std::function<void()> fn; HANDLE done = nullptr; };
bool StartRemoteServer(std::wstring& err);       // idempotent; LOGI the URL
void StopRemoteServer();
bool RemoteServerRunning();
std::wstring RemoteServerUrl();                   // "http://192.168.1.5:8642/?t=abcd..." (first non-loopback IPv4) or ""
void HandleRemoteCall(RemoteCall* c);             // main.cpp WM_YOMI_REMOTE handler calls this

// ---------------------------------------------------------------- companion apps & launch guard (hmm.cpp, owner: Claude)
// GB 15208 (GIMI Launcher+), GB 16627 (QuickModStarter), GB 19615 (Run 3dmigoto and Genshin in one click):
//  - GameState::companions: apps started together with the game (only when not already running - QuickModStarter), closed again
//    when the game exits if GameState::closeCompanions (GIMI Launcher+). LaunchGame() calls StartCompanions(g) after the game
//    started and WatchCompanions(g) (background thread, waits for g.processExe to appear then exit).
//  - CreateElevatedShortcut: one UAC prompt now, then a Task Scheduler task "Yomi\<id>" with "Run with highest privileges" starts
//    "--launch <id> --mods" without UAC every time; Desktop shortcut runs "schtasks /run /tn Yomi\<id>" (GB 19615).
bool StartCompanions(const GameDef& g, std::wstring& err);
void WatchCompanions(const GameDef& g);
bool CreateElevatedShortcut(const GameDef& g, std::wstring& err);
bool RemoveElevatedShortcut(const GameDef& g, std::wstring& err);
// ROADMAP #24: game already running when the user presses Khởi chạy / Khởi chạy + Mod. UI asks: "Đóng game rồi chạy lại" /
// "Chỉ nạp lại mod (F10)" / "Huỷ". CloseGame = WM_CLOSE to its windows, waits 10 s (no TerminateProcess unless force).
bool CloseGame(const GameDef& g, bool force, std::wstring& err);

// ---------------------------------------------------------------- more GameBanana tools (gbtools.cpp, owner: Claude)
// GB 14912 "4.1 Fix All Character Mods" (SilentNightSound, v2.6): ModFixKind::Gi41 = replace old VertexLimitRaise / buffer hashes
//   by the 4.1 ones from the tool's table (run on one mod or, from the UI, on every mod of Genshin). Idempotent (already fixed = skip).
// GB 15928 "Toggle merge mod with correct transparency" (golanah921): MergeSkinsIntoMaster(..., keepTransparency=true) keeps each
//   merged mod's own transparency (per-namespace CustomShaderTransparency) instead of one shared value.
// GB 16145 "NSFW ON/OFF Toggle for Merged Skins" (Freyzer, v2.2): sub-skins whose folder name contains "NSFW" are switched to the
//   next safe skin while the global toggle is OFF. Writes ModsDir(g)\nsfw_toggle.ini (global $nsfw, key N) and edits the merged
//   master .ini (backup batch like RunModFix). Undo = RollbackModFix. The UI offers it only when Cfg().showNsfw is on.
bool MergeSkinsIntoMaster2(const std::wstring& masterIni, const std::vector<std::wstring>& newInis, const std::wstring& cycleKey,
                           bool keepTransparency, bool preview, ModFixReport& rep, std::wstring& err);
bool ApplyNsfwToggle(const GameDef& g, const std::wstring& masterIni, const std::wstring& toggleKey /* L"n" */, bool includeVanilla,
                     bool preview, ModFixReport& rep, std::wstring& err);
int  SelftestHmm(std::vector<std::wstring>& lines);   // 0.0.6 selftest of hmm.cpp + new gbtools kinds; main.cpp --selftest calls it

// ---------------------------------------------------------------- 7-Zip updater (archive.cpp, owner: Claude)
// gist dansmith65/Install-7zip.ps1 idea, without scraping 7-zip.org: latest release of ip7z/7zip on GitHub; "Cập nhật 7-Zip" in
// Settings > Giải nén downloads 7z<ver>-<arch>.exe (official installer) and runs it with /S (UAC). Archive tools then prefer it when
// newer than the bundled 7zz.exe.
bool CheckSevenZipUpdate(std::wstring& bundled, std::wstring& installed, std::wstring& latest, std::wstring& err);
bool InstallSevenZipLatest(std::function<void(int, const std::wstring&)> progress, std::wstring& err);


// ================================================================ 0.0.7 (SPEC docs/SPEC_0.0.7.md) =================================
// ---------------------------------------------------------------- native GI FPS unlocker (fps.cpp, owner: Claude)
// xiaonian233/genshin-fps-unlock (MIT, C++) built by us and shipped as ExeDir()\tools\FpsUnlock\unlockfps.exe (+ LICENSE). Copied to
// PackagesDir()\GI-FPS-Native\ with fps_config.ini ([Setting] Path=<game exe> FPS=<target> hide=1); the exe starts the game itself.
bool NativeFpsUnlockerAvailable();                          // bundled exe exists
bool NetDesktopRuntimeInstalled();
bool IsNativeFpsExe(const std::wstring& exe);
// LaunchGame starts the game normally when the FPS Unlocker cannot be used; the reason is kept here. UI (after a successful launch):
// std::wstring w = TakeLastFpsWarning(); if (!w.empty()) show it as a warning (not an error).
void SetLastFpsWarning(const std::wstring& w);
std::wstring TakeLastFpsWarning();               // launch path is the native unlocker (it forwards its own command line to the game)                          // HKLM\SOFTWARE\dotnet\Setup\InstalledVersions\<arch>\sharedfx\Microsoft.WindowsDesktop.App
// ---------------------------------------------------------------- character hash database (hashdb.cpp, owner: Claude)
#define YOMI_HASHDB_BASE  L"https://yomihub-project.github.io/Yomi-Website/game-mod/hashdb/"   // + <game id>.tsv
struct HashDbEntry { std::wstring hash /* 8 lowercase hex */, name, kind /* char|skin|name */, part; };
bool RefreshHashDb(const GameDef& g, bool force, std::wstring& err);   // worker thread: download -> Data\Cache\hashdb_<id>.tsv (7 days)
bool HashDbAvailable(const GameDef& g);                                // cache exists
std::wstring DetectModCharacter(const GameDef& g, const ModInfo& m);    // "" when unknown; cached by (path, mtime)
std::vector<std::wstring> HashDbNames(const GameDef& g, const wchar_t* kind /* L"char" */);
std::wstring HashDbLookup(const GameDef& g, const std::wstring& hash, const wchar_t* kind /* nullptr = any */);
// ---------------------------------------------------------------- Genshin tools (gitools.cpp core: Claude; ui_gitools.cpp: Codex)
// Data: tokafew420/genshin-impact-tools (MIT) JSON mirrored on Yomi-Website genshin-tools/*.json, cached in Data\GenshinTools\data\.
#define YOMI_GITOOLS_BASE L"https://yomihub-project.github.io/Yomi-Website/genshin-tools/"
struct GiAchievement { std::wstring id, name, desc, category; int primos = 0; };
struct GiItemCount   { std::wstring item; long long count = 0; };            // item = resource display name ("Mora", "Hero's Wit"...)
struct GiCharacter   { std::wstring id, name, element, weapon; int rarity = 0; std::wstring talentBook, weeklyBoss, localSpecialty, ascensionGem, ascensionBoss, common; };
struct GiWeapon      { std::wstring id, name, type; int rarity = 0; std::wstring domainMaterial, eliteMaterial, common; };
struct GiDomainDay   { std::wstring domain, material, kind /* talent|weapon */; std::vector<std::wstring> users; };
bool GiToolsRefresh(bool force, std::wstring& err);          // worker thread; true when cache usable afterwards
bool GiToolsLoaded();
// The vectors below stay valid until the next GiToolsRefresh() that downloads new data: UI re-reads them after a refresh.
const std::vector<GiAchievement>& GiAchievements();
const std::vector<GiCharacter>& GiCharacters();
const std::vector<GiWeapon>& GiWeapons();
bool GiAchievementDone(const std::wstring& id);
void GiSetAchievementDone(const std::wstring& id, bool done);   // saves Data\GenshinTools\achievements.txt
// Materials needed to go from (level, ascended) to target, talents a/b/c from..to (1..10). Results merged by item.
std::vector<GiItemCount> GiCharacterCost(const std::wstring& charId, int fromLv, bool fromAsc, int toLv, bool toAsc,
                                         const int talentFrom[3], const int talentTo[3]);
std::vector<GiItemCount> GiWeaponCost(const std::wstring& weaponId, int fromLv, bool fromAsc, int toLv, bool toAsc);
// Domains open on the server day of `when` (local time; server = Cfg().giServer, reset 04:00 server time). Sunday = all.
std::vector<GiDomainDay> GiDomainsToday(SYSTEMTIME when);
// Tier list: tiers "S","A","B","C","D" -> character ids. Data\GenshinTools\tierlist.json
std::map<std::wstring, std::vector<std::wstring>> GiLoadTierList();
bool GiSaveTierList(const std::map<std::wstring, std::vector<std::wstring>>& t, std::wstring& err);
// Artifact upgrade probability (own math). subs: current substat keys ("CR","CD","ATK_P",...), count 3 or 4; level 0..20 (5-star);
// target keys counted toward a score in roll units (CR=1, CD=1 ... each roll tier 0.7/0.8/0.9/1.0). Returns P(score >= threshold).
double GiArtifactChance(const std::vector<std::wstring>& subs, int level, const std::wstring& mainStat,
                        const std::vector<std::wstring>& targets, double currentScore, double threshold);
// ---------------------------------------------------------------- ReShade (reshade.cpp, owner: Claude)
struct ReShadeInfo { bool installed = false, enabled = false; std::wstring dir, dll /* dxgi.dll|d3d11.dll */, ini, activePreset; std::vector<std::wstring> presets; };
ReShadeInfo DetectReShade(const GameDef& g);                 // looks next to StateOf(g).exePath
bool SetReShadeEnabled(const GameDef& g, bool enable, std::wstring& err);   // rename dll <-> dll.yomi-off
bool SetReShadePreset(const GameDef& g, const std::wstring& presetPath, std::wstring& err);
bool ImportReShadePreset(const GameDef& g, const std::wstring& srcIni, std::wstring& err);  // copies into <dir>\reshade-presets (folder)
#define YOMI_RESHADE_URL L"https://reshade.me/"
// ---------------------------------------------------------------- GameBanana 16433 / 23016, detail, suggestions (gbtools.cpp/search.cpp, Claude)
// ModFixKind::Gi72 added to the enum above: GB 16433 "7.2 Fix All Character Mods" (SilentNightSound, Gustav0_) — GI mods 3.0..5.5.
struct ModDetail {
    std::wstring title, author, description /* plain text */, license, updated /* yyyy-mm-dd */, category, url;
    std::vector<std::wstring> images;      // full-size screenshot URLs
    std::vector<ModFileItem> files;
    ULONGLONG likes = 0, downloads = 0, views = 0; bool nsfw = false;
};
bool GetModDetail(const ModSearchItem& item, ModDetail& out, std::wstring& err);   // worker thread
// GB 23016: after a GameBanana install: first screenshot -> <modDir>\preview.<ext> (if no preview), source_url.txt; allShots = also
// "screenshot 2..N". UI (ui_search.cpp, next to WriteGameBananaSourceMetadata) calls it on a worker thread for each installed mod folder.
bool SaveModPageExtras(const std::wstring& modDir, const ModDetail& d, bool allShots, std::wstring& err);
std::wstring CurseForgeDirectUrl(ULONGLONG fileId, const std::wstring& fileName);  // gist FaustVX (ForgeCDN)
struct SuggestedMod { const wchar_t* gameId; int gbModId; const wchar_t* name; const wchar_t* author; const wchar_t* license; bool nsfw; };
const std::vector<SuggestedMod>& SuggestedMods();   // UI hides nsfw ones unless Cfg().showNsfw
int SelftestV7(std::vector<std::wstring>& lines);    // main.cpp --selftest calls it


// ================================================================ 0.0.8 (SPEC docs/SPEC_0.0.8.md) =================================
// ---------------------------------------------------------------- Model Importer catalog (importers.cpp, owner: Claude)
// Source of truth: https://github.com/YomiHub-Project/Yomi-Game-Mod-Model-Importer (importers.json, schema 1). The app keeps a cached
// copy in DataDir()\Extensions\importers.cache and a compiled-in fallback, so it works offline. Binary packages are still downloaded from
// the upstream authors' GitHub Releases (licences/credits in the catalog), never re-hosted.
struct ImporterDef {
    std::wstring id;                       // "GIMI","HIMI","SRMI","WWMI","ZZMI","EFMI","3DMIGOTO" (== GameDef::importer)
    std::wstring name;                     // "Genshin Impact Model Importer"
    std::vector<std::wstring> games;       // extension ids using it, e.g. {"gi"}
    std::wstring owner, repo, assetMatch;  // upstream release repo + asset name prefix (e.g. "GIMI-PACKAGE")
    bool         usesXxmiLibs = false;     // also needs SpectrumQT/XXMI-Libs-Package
    std::wstring inject;                   // "hook" | "direct" | "cbt"
    std::wstring versionFile, versionKey;  // relative to ImporterDir(g) ("Core\\GIMI\\main.ini", "$version"); empty = yomi_version.txt
    std::vector<std::wstring> requiredFiles; // relative paths checked by integrity (in addition to the built-in checks)
    std::wstring author, license, homepage;  // credits shown in Settings > Model Importer
    std::vector<std::pair<std::wstring, std::wstring>> d3dxDefaults; // {"Section.key", "value"}: written to d3dx.ini only when the key is absent
};
const std::vector<ImporterDef>& ImporterCatalog();            // never empty (fallback); call from any thread (returns a stable snapshot)
const ImporterDef* FindImporterDef(const std::wstring& id);    // case-insensitive, nullptr if unknown
std::wstring ImporterCatalogInfo();                           // e.g. "schema 1 · 2026.11.30 · 7 importer · cache" (for the Settings subtitle)
bool RefreshImporterCatalog(std::wstring& err);               // worker thread: download, validate, write cache, swap snapshot
// Resolves the release source for g following Cfg().impSource (catalog entry if present, else GameDef pkgOwner/pkgRepo/assetMatch).
void ResolveImporterSource(const GameDef& g, std::wstring& owner, std::wstring& repo, std::wstring& assetMatch, bool& usesLibs);
void ApplyImporterD3dxDefaults(const GameDef& g, const std::wstring& d3dxPath);   // packages.cpp calls it after [Loader] is written
struct ImporterRemoteInfo { bool ok = false; std::wstring latest, assetName, url, releasePage, err; ULONGLONG size = 0; };
ImporterRemoteInfo CheckImporterLatest(const GameDef& g);    // worker thread (network). Caches the result for ImporterUpdateAvailable()
bool ImporterUpdateAvailable(const GameDef& g, std::wstring* latest = nullptr);  // no network: cached result of the last check
void StartupImporterCheck();                                 // main.cpp after StartupCatalogAndIcons(): background thread; honours impCheckOnStart/impAutoUpdate
// ---------------------------------------------------------------- credits (credits.cpp + generated credits_data.inc, owner: Claude)
// Generated by tools_src/gen_credits.py from docs/credits.json (single source of truth, also used for README/CREDITS.md/website).
enum class CreditStatus { Integrated = 0, Reference = 1, NotIntegrated = 2, Unavailable = 3, Bundled = 4 };
struct CreditEntry {
    const wchar_t* group;      // "Genshin Impact", "Mod managers", "Phần mềm đi kèm / Bundled software", ...
    const wchar_t* project;    // "SilentNightSound/GI-Model-Importer" or software name ("7-Zip 26.06")
    const wchar_t* author;     // "SilentNightSound" / "Igor Pavlov"
    const wchar_t* url;
    const wchar_t* license;    // SPDX id or "Không có LICENSE" / "EULA"
    CreditStatus   status;
    const wchar_t* noteVi;     // what Yomi uses from it / why it is not integrated
    const wchar_t* noteEn;
    bool           nsfw;       // listed only when Cfg().showNsfw
};
const CreditEntry* GetCredits(size_t* count);
const wchar_t* CreditStatusText(CreditStatus s);            // localized ("Đã tích hợp" / "Integrated" ...)
int SelftestV8(std::vector<std::wstring>& lines);            // main.cpp --selftest calls it after SelftestV7
int SelftestV9(std::vector<std::wstring>& lines);            // 0.0.9 (extensions.cpp): w3/lol manifests, assetRootUp, assetWrap, toolLinks
// ---- 0.0.9 FPS + Search catalogs (catalogs.cpp, Claude): repos YomiHub-Project/Yomi-Game-Mod-FPS (fps.json) and
// YomiHub-Project/Yomi-Game-Mode-Search (sources.json). Cache DataDir()\Extensions\{fps,sources}.cache -> compiled-in fallback.
struct FpsUnlockerInfo { std::wstring id, games /* "gi,hsr" */, name, author, repo, method /* native|registry|dotnet */, license, note; };
struct SearchSourceInfo { std::wstring id, name, url, type; bool apiKeyRequired = false, nsfw = false; std::map<std::wstring, std::wstring> games; };
std::vector<FpsUnlockerInfo>  FpsCatalog();
std::vector<SearchSourceInfo> SearchCatalog();
std::wstring FpsCatalogOrigin();       // "online" | "cache" | "fallback"
std::wstring SearchCatalogOrigin();
std::wstring FpsCatalogSummary();      // one line for Settings > FPS ("GI: repo (method, license) · ... — Catalog ... [origin]")
std::wstring SearchCatalogGameKey(const wchar_t* sourceId, const wchar_t* gameId);   // "" if the catalog has no mapping
bool RefreshFpsCatalog(std::wstring& err);
bool RefreshSearchCatalog(std::wstring& err);
void StartupCatalogRefresh();          // background thread, called once at startup
int  SelftestCatalogs(std::vector<std::wstring>& lines);
// ---- 0.0.9 external mod-fix tools (catalogs.cpp): repo YomiHub-Project/Yomi-Game-Mod-Fix tools.json + Release exe (SHA-256 checked).
// Tools that must run inside the mod folder (GamingFix, HSR 2.0 Fix, 4.1/7.2 updaters). Cache DataDir()\Extensions\exttools.cache,
// exe in DataDir()\Tools\External\<id>\, mod backup DataDir()\Backups\ExternalTools\<mod>_<id>_<time>\ before every run.
struct ExternalToolInfo { std::wstring id, games /* "gi,hsr" */, nameVi, nameEn, author, source, license, url, sha256, exe, args, noteVi, noteEn;
                          bool archive = false, runInModFolder = true, console = true; };
bool RefreshExternalTools(std::wstring& err);
std::vector<ExternalToolInfo> ExternalToolsFor(const GameDef& g);
// Downloads/verifies the tool, backs modDir up, starts it (cwd = modDir). On success err = backup folder.
bool RunExternalTool(const ExternalToolInfo& t, const std::wstring& modDir, std::function<void(int, const std::wstring&)> progress, std::wstring& err);
int  SelftestExternalTools(std::vector<std::wstring>& lines);

// ---------------------------------------------------------------- 0.1.0 extension packages + content store (extstore.cpp, owner: Claude)
// extension.json schema 2 adds "files": [{ "path": "data/hashdb.json", "sha256": "<64 hex>", "size": N, "url": "https://...",
// "role": "hashdb|fixtable|ini|tool|doc|script|code" }] and "code": { "repo": "owner/name", "commit": "<40 hex>", "windows": "src/windows",
// "android": "src/android" }. Files are kept ONCE in DataDir()\Extensions\store\<aa>\<sha256> (content-addressed): a file already in
// the store (same SHA-256, from any extension or any source) is never downloaded again; each extension keeps only an index
// DataDir()\Extensions\<id>.files (UTF-8 lines "sha256\tsize\trole\tpath"). Uninstall drops the index; ExtStoreGc() deletes store
// objects that no index references. Integrity: SHA-256 checked after download and on every ExtFilePath() open (size + lazy hash).
struct ExtFile { std::wstring path, sha256, url, role; ULONGLONG size = 0; };
struct ExtStoreStats { size_t objects = 0, references = 0, shared = 0 /* objects used by >1 extension */; ULONGLONG bytes = 0, savedBytes = 0; };
std::wstring ExtStoreDir();                                                     // DataDir()\Extensions\store
// Returns true and the local store path; downloads only when the object is missing or corrupt. progress may be null.
bool ExtStoreFetch(const ExtFile& f, std::wstring& localPath, std::function<void(int, const std::wstring&)> progress, std::wstring& err);
bool ExtInstallFiles(const std::wstring& extId, const std::vector<ExtFile>& files, std::function<void(int, const std::wstring&)> progress, std::wstring& err);
std::vector<ExtFile> ExtFilesOf(const std::wstring& extId);                     // from <id>.files
std::wstring ExtFilePath(const std::wstring& extId, const std::wstring& relPath);   // "" when not installed / hash mismatch
std::wstring ExtFileByRole(const std::wstring& extId, const std::wstring& role);    // first file with that role
bool ExtReadText(const std::wstring& extId, const std::wstring& relPath, std::string& utf8);
ExtStoreStats ExtStoreGetStats();
size_t ExtStoreGc();                                                            // returns number of objects deleted
int  SelftestExtStore(std::vector<std::wstring>& lines);

// ---------------------------------------------------------------- 0.1.0 WebView2 in-app mod browser (webview.cpp, owner: Antigravity)
// Windows 10+ with the Evergreen WebView2 Runtime: real Chromium engine in the app (Cloudflare/JS pages work like in a browser, no
// bypass tricks). Windows 7/8.x or missing runtime -> WebViewAvailable() false -> callers keep opening ModSearchWebUrl() externally.
// WebView2Loader is loaded dynamically (LoadLibrary "WebView2Loader.dll" shipped next to the exe) so the exe still starts on Win7.
bool WebViewAvailable();                       // cached; runtime version string -> WebViewRuntimeVersion()
std::wstring WebViewRuntimeVersion();          // "" if none
// Modeless window: address bar, back/forward/reload, "Mở trong trình duyệt" button. Every download started in the page
// (ICoreWebView2_4 DownloadStarting) is saved to TempDir()\web\, shown on the Download bar (dlbar.cpp), then installed with
// ImportModArchive / ImportPakMod / ImportAssetMod for game g; the mod folder gets .yomi_source.json {source, pageUrl, downloadUrl,
// fileName, time} + source_url.txt. g may be null (site-wide browsing) -> the user picks the game after the download.
void OpenModBrowser(HWND owner, const GameDef* g, ModSource src, const std::wstring& url);
// Writes .yomi_source.json + source_url.txt (shared by API downloads and WebView downloads). ui_search.cpp keeps its old writer for GB.
bool WriteModSourceInfo(const std::wstring& modDir, const wchar_t* sourceKey, const std::wstring& pageUrl,
                        const std::wstring& downloadUrl, const std::wstring& fileName, std::wstring& err);
int  SelftestWebView(std::vector<std::wstring>& lines);
int  SelftestV10(std::vector<std::wstring>& lines);     // 0.1.0 (extensions.cpp, Claude): schema 2 manifests, store, upstream catalog

} // namespace yomi
