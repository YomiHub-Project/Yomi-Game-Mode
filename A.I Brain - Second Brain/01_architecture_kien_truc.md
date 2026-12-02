# 01 — Kiến trúc

## Tổng quan
```
YomiGameModLauncher.exe (asInvoker, x86/x64/ARM64)
 ├─ main.cpp      cửa sổ chính, sidebar game (vẽ tay), đơn thể (mutex Local\\YomiGameModLauncher.SingleInstance), --selftest
 ├─ ui.cpp        Theme (Sáng/Tối/Hệ thống), Row control owner-draw (GDI+), VStack cuộn, InputBox
 ├─ ui_game.cpp   trang game: header, nút, ListView mod (checkbox), preset, preview GDI+, tiến trình (luồng phụ)
 ├─ ui_settings.cpp  Cài đặt (Chung + Giới thiệu 8 mục), cửa sổ Nhật ký, dialog Dự án GitHub
 ├─ games.cpp     BẢNG GAME — thêm game mới = thêm 1 dòng GameDef
 ├─ config.cpp    config.ini UTF-8 key=value; DataDir (Portable: Data\\ cạnh exe | Cài đặt: %LOCALAPPDATA%\\YomiGameModLauncher)
 ├─ mods.cpp      quét mod, DISABLED, preview, phím tắt ini, nhập zip/thư mục, preset
 ├─ packages.cpp  GitHub Releases → XXMI-Libs + gói importer; d3dx.ini [Loader]; tự dò game; LaunchGame
 ├─ net.cpp       WinHTTP (ép TLS1.2), JSON tối giản, kiểm tra cập nhật
 ├─ log.cpp       nhật ký ngày, crash filter + minidump, watchdog treo > 5 s
 └─ util.cpp      tệp/chuỗi, ExtractZip (miniz + HANDLE, chống zip-slip)
YomiLoader64.exe (requireAdministrator, x64) — nạp 3Dmigoto: --mode hook|direct|cbt
```

## Thư mục dữ liệu (mỗi game tách biệt)
```
DataDir/
  config.ini
  Packages/XXMI/        3dmloader.dll, d3d11.dll, d3dcompiler_47.dll (dùng chung, giống XXMI Launcher)
  Importers/<GIMI|HIMI|SRMI|WWMI|ZZMI|EFMI|3DMIGOTO>/  Core/, Mods/, ShaderFixes/, d3dx.ini, d3d11.dll…
  Presets/<gi|hi3|hsr|wuwa|zzz|ef|tof>/*.txt
  Logs/yomi-YYYYMMDD.log, loader.log, crash-*.dmp
  Temp/
```

## Cơ chế nạp mod (học từ XXMI Launcher)
- **Hook** (GI, HI3, HSR, ZZZ): gọi `HookLibrary(d3d11.dll)` của `3dmloader.dll`, khởi chạy game, `WaitForInjection(dll, process, 60)`, rồi `UnhookLibrary`.
- **Direct** (WuWa, Endfield): khởi chạy game, dò process bằng Toolhelp32, gọi `Inject(pid, dll, timeout)`.
- **CBT** (ToF, 3Dmigoto gốc của bo3b): `SetWindowsHookExW(WH_CBT, CBTProc của d3d11.dll)`.
- `d3dx.ini [Loader]`: `target = <processExe>`, `loader = YomiLoader64.exe`.
- YomiLoader64 cần quyền admin (game chạy với quyền admin, UIPI chặn hook từ tiến trình quyền thấp).

## Thông điệp riêng
`WM_YOMI_THEME` (áp lại theme/ngôn ngữ), `WM_YOMI_PROGRESS`/`WM_YOMI_DONE` (luồng phụ báo tiến trình; lParam là `std::wstring*` cấp trên heap, bên nhận phải delete), `WM_YOMI_UPDATE` (kết quả kiểm tra cập nhật).


## Bổ sung 0.0.3
- `src/modmenu.cpp` (Antigravity): Mod Menu skin (`ReadModKeyBinds`/`WriteModKeyBind`/`RestoreModIniBackup`), `IsGameRunning`/`SendReloadKey` (F10 qua SendInput), `FindModConflicts`, `CheckImporterIntegrity`, `CyclePreset` (phím nóng toàn cục Ctrl+Alt+PageDown/PageUp đăng ký trong `main.cpp` khối `// 0.0.3 hotkeys`).
- `config.cpp`: `showNsfw`, `srcDisabled`, `modAutoReload`, `presetHotkeys` + `IsSourceEnabled/SetSourceEnabled/ModSourceKey`. `search.cpp` gắn `ModSearchItem::nsfw` và lọc khi `!showNsfw`.
- Hợp đồng: `src/core.h` (mục "0.0.3"), đặc tả `docs/SPEC_0.0.3.md`.

## Bổ sung 0.0.4
- `GameDef::modType` (`ModType::Migoto` | `ModType::Asset`), `InjectMode::None`, `assetRoot`, `exeAny`. Game asset: không importer, không YomiLoader; `LaunchGame` chạy exe trực tiếp.
- `src/assetmods.cpp` (Antigravity): `StorageDir()\AssetMods\<id>\<mod>\` (cấu trúc soi gương thư mục game), `_backup\<mod>\` (bản gốc), `_applied\<mod>.txt` (dòng `R\t<rel>` = thay, `N\t<rel>` = thêm). Thư mục dành riêng: `_backup`, `_applied`, `DISABLED*`, `.*`.
- `games.cpp`: `GameIcon` = icon tuỳ chọn (`Data\Icons\<id>.<ext>`) → icon exe → nullptr ⇒ UI vẽ huy hiệu `GameInitials` trên màu accent.
- `fps.cpp`: FPS HSR/HI3 (JSON trong HKCU REG_BINARY, thay số tại chỗ), Hunting 3Dmigoto (`[Hunting] hunting =`).
- `util.cpp`/`platforms.cpp`: Wine (`wine_get_version`), `UnixToWinePath` (Z: = /), Steam Linux qua `WineHomeDir()`.
- Nguồn mod: 5 (`ModSourceCount()`), AyakaMods web-only + chỉ khi NSFW.


## Bổ sung 0.0.5
- `extensions.cpp`: catalog website (`ParseIndex`, cache `Data\Extensions\catalog.cache`), `InstallExtension(id|repo|manifest URL)`, logo `Data\Icons\ext\<id>.png`, `BackfillExtensionIcons` + `StartupCatalogAndIcons` (luồng nền khi khởi động), `ExtensionStatusText`, `ExtensionGuideUrl` (`docs\EXTENSION_GUIDE.html` cạnh exe). Selftest cài manifest từ `extensions\` của repo (`--ext-dir`).
- `archive.cpp`: `DetectArchiveFormat` (magic), `IsArchiveFile` (đuôi + phần chia + magic), công cụ: tích hợp (zip miniz, 7z LZMA) → **`ExeDir()\7z\7zz.exe`** → 7-Zip/PeaZip → UnRAR → `tar.exe` (hard link tên ASCII); giải nén lồng; `ArchiveBaseName`.
- `config.cpp`: 15 nguồn (`kSrc` key/tên/trang chủ) + `SourceAppliesTo(src, g)`; `extIndexes`, `extAutoUpdate`.
- `fomod.cpp` (Antigravity): parser XML tự viết + `ShowFomodWizard`; `assetmods.cpp`: `AssetSkinSlots/SelectAssetSkin`; `modmenu.cpp`: `ApplyHashFixes`, `CleanupMods`; `ui.cpp`: `MakeRoundedInput`.
- `GameDef` 0.0.5: `iconUrl, defaultLaunchArgs, singlePlayerOnly, fomod, steamAppId, modrinthQuery, thunderstoreCommunity, workshopAppId, webSources`.
- FPS Unlocker (GI gói SpectrumQT + HSR/HI3 registry) chỉ ở *Cài đặt → FPS Unlocker* (sheet dòng 31).

## Bổ sung 0.0.8
- `importers.cpp`: `ImporterCatalog()` (cache → fallback), `ResolveImporterSource` (nguồn Yomi hoặc repo gốc theo `impSource`), `CheckImporterLatest`/`ImporterUpdateAvailable` (so **tag phát hành với tag trong `yomi_version.txt`**, không so chuỗi phiên bản trong exe), `ApplyImporterD3dxDefaults`, `StartupImporterCheck()` (cấu hình `impCheckOnStart`, `impAutoUpdate`).
- `credits.cpp`: `GetCredits()`, `CreditStatus{Integrated,Reference,NotIntegrated,Unavailable,Bundled}`.
- `ModBatchScope` (mods.cpp): bọc mọi thao tác bật/tắt hàng loạt → chỉ gửi F10 một lần. `PickFiles()` (util.cpp) chọn nhiều tệp.
