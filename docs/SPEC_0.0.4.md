# SPEC 0.0.4 — Yomi-Game Mod Launcher

Ngày: 28/11/2026 · Điều phối: Claude · Thực hiện module + build: Google Antigravity (`/swarm`)
Nguồn yêu cầu: sheet *Feature Check* → *Update* (30 dòng) → *Website Update* / *Website Game Mod*; sheet *Project GitHub* mục XXV.
Quyết định của chủ dự án (28/11/2026 15:45): Linux = **chạy bản Windows qua Wine/Proton**; 4 game mới = **chỉ mod skin/asset**; chia việc như 0.0.3.

> Ràng buộc chung (giữ nguyên): C++17 + Win32, Windows 7 SP1+ (x86/x64), Windows 10+ (ARM64), MSVC `/MT` + mingw biên dịch được, UTF-8 không BOM.
> **Không** cheat, bot tự động, AHK auto-play, can thiệp gameplay/bộ nhớ, vượt anti-cheat, datamining/Il2CppDumper. **Không** đóng gói logo game.
> Không đổi chữ ký cũ trong `core.h`; mọi API mới đã được khai báo sẵn (mục "0.0.4").

## 1. Kết quả rà soát sheet Update (đối chiếu mã nguồn 0.0.3, commit 49a4365)
| Dòng | Yêu cầu | Trạng thái 0.0.3 | Việc 0.0.4 |
|---|---|---|---|
| 8, 28 | Tích hợp các project game (XXV) | 7 game 3Dmigoto | **+4 game**: Blue Archive, PGR, Aether Gazer, The Seven Deadly Sins (mục 3) |
| 9 | Glacier | Chỉ có exe đóng gói, không có mã nguồn (bài học 20) | Giữ nguyên |
| 10 | Rar/Zip Unpack | .zip/.7z/.rar | Giữ |
| 12 | App native | C++/Win32 | Giữ; Linux qua Wine (mục 5) |
| 13 | Game không lẫn lộn | accent + thư mục riêng | 4 game mới có accent + `AssetMods\<id>` riêng |
| 14 | Chọn thư mục lưu mod | Có | Áp dụng cả `AssetMods` |
| 15 | Extension chuẩn chung + **hướng dẫn tạo Extension trên GitHub** | Chỉ có trong SPEC_0.0.2 §3 | **Mới** `docs/EXTENSION_GUIDE.md` (Claude) + link trong app (mục 4) |
| 16 | Bật/tắt nguồn, mod, NSFW | Có | +nguồn AyakaMods |
| 17–27 | Mỗi game 1 extension → repo riêng | 7 repo | **+4 repo** (Claude đẩy `extension.json` + README chuẩn) |
| 29 | Mod menu skin | Có | Giữ |
| 30 | Publisher Yomi-Project | Có | Giữ, ký số như 0.0.3 |
| 31 | Bật/tắt extension | Có | Giữ |
| 32 | Tìm mod trên web sheet *Website Game Mod* | gamebanana/nexus/moddb/curseforge | **Thiếu ayakamods.com** → thêm (mục 2) |
| 33 | Logo | Có | Giữ |
| 34 | README theo mẫu Standard | Có | Cập nhật 0.0.4 + README 4 repo mới |
| 35 | Giới thiệu 8 chức năng | Có | Thêm dòng "Hệ điều hành / Wine" |
| 36 | Kiểm tra update | Có | Giữ; trên Linux dùng bản Portable |
| 37 | Treo / lỗi tải mod → Nhật ký | Có | Áp dụng cho asset mod |

## 2. Nguồn AyakaMods (search.cpp, ui_search.cpp, ui_settings.cpp, i18n.cpp — Antigravity)
- `ModSource::AyakaMods = 4`, key `ayakamods`, `ModSourceCount() == 5` (config.cpp, Claude — đã xong).
- Site XenForo (`https://ayakamods.com/mods/<slug>.<id>/`), **không có API**, phải đăng nhập mới tải → giống ModDB: `SearchMods` trả `false`, `err` rỗng; `ModSearchWebUrl(AyakaMods, g, q)` = `https://ayakamods.com/search/?q=<urlencode(game name + " " + q)>&t=resource&o=relevance` (q rỗng → `https://ayakamods.com/mods/`).
- Nội dung chủ yếu **không kiểm duyệt** → nguồn này **chỉ hiện trong combobox Tìm mod khi `Cfg().showNsfw` = true** và nguồn đang bật; nhãn `AyakaMods (18+)`.
- Cài đặt → Nguồn mod: thêm công tắc thứ 5 "AyakaMods (18+)" (mờ/disabled khi NSFW tắt, kèm chú thích).
- GameBanana khi `g.gameBananaId == 0`: tìm toàn site với chuỗi `"<nameEn> <query>"` (không lọc game).

## 3. Game dùng mod asset (assetmods.cpp mới, ui_game.cpp, packages.cpp, mods.cpp — Antigravity)
- Manifest 0.0.4 (Claude, xong): `"modType": "asset"`, `"inject": "none"`, `"importer": "NONE"`, `"assetRoot"` (tuỳ chọn), `"exeAny": true`.
  `GameDef::modType == ModType::Asset`, `GameDef::assetRoot`, `GameDef::exeAny`. 4 manifest: `extensions/{ba,pgr,ag,sds}.json` (GameBanana 22951 / 19942 / 21772 / 24456).
- **assetmods.cpp** (mới) cài đặt đúng các hàm khai báo trong `core.h` mục "0.0.4 asset mods":
  - Lưu mod: `AssetModsDir(g)\<tên>\` (giải nén bằng `ExtractArchive`; nếu archive chỉ có 1 thư mục gốc thì lấy nội dung bên trong). Bỏ qua `preview.*`, `readme*`, `*.txt`, `*.md` khi áp dụng.
  - Bật: với từng tệp tương đối: nếu đích tồn tại → chép bản gốc sang `_backup\<tên>\<rel>` (chỉ lần đầu) ghi dòng `R\t<rel>`; nếu chưa tồn tại → ghi `N\t<rel>`; rồi `CopyFileReplace`. Ghi `_applied\<tên>.txt` (UTF-8). Lỗi giữa chừng → hoàn tác các tệp đã chép.
  - Tắt: đọc `_applied\<tên>.txt`, `R` → chép trả bản gốc; `N` → xoá tệp đã thêm; xoá `_applied\<tên>.txt` và `_backup\<tên>\`.
  - Không cho bật 2 mod cùng ghi 1 tệp (báo lỗi tiếng Việt nêu tên mod và tệp). `FindAssetConflicts` liệt kê.
  - `outdated`: mod đang bật nhưng kích thước tệp trong game ≠ bản trong mod.
  - An toàn: chặn `..`, `:`, đường dẫn tuyệt đối; không ghi ra ngoài `AssetTargetDir(g)`; cảnh báo khi game đang chạy (`IsGameRunning`).
- **ui_game.cpp**: khi `g.modType == ModType::Asset`:
  - Ẩn phần importer/3Dmigoto (Cài importer, Kiểm tra toàn vẹn, Mod Menu, F10, Preset, nút "Chạy có mod"); nút chính = "Chạy game".
  - Danh sách mod asset (checkbox bật/tắt, tên, dung lượng, số tệp, trạng thái "Cần áp dụng lại"), nút: Nhập mod (zip/7z/rar/thư mục), Áp dụng lại tất cả, Khôi phục game gốc, Mở thư mục mod, Xoá mod, Tìm mod.
  - Dòng thông tin: "Mod asset thay tệp của game (có sao lưu). Chỉ mod hình ảnh. Mod có thể vi phạm điều khoản game — dùng tài khoản của bạn với rủi ro tự chịu."
  - Chọn exe: `g.exeAny` → bộ lọc `*.exe` bất kỳ (không bắt khớp `exeNames`).
- **packages.cpp**: `LaunchGame` với `g.inject == InjectMode::None` → `CreateProcessW` exe trực tiếp (thư mục làm việc = thư mục exe, kèm `launchArgs`), bỏ qua YomiLoader; `GetImporterStatus`/`InstallOrUpdateImporter` với game asset → trả `installed=false`, không tải gì, không lỗi. `AutoDetectGameExe` dùng `folderHints` như cũ.
- **mods.cpp**: `ScanMods` với game asset trả rỗng (không tạo thư mục importer).

## 4. Hướng dẫn Extension (Claude)
- `docs/EXTENSION_GUIDE.md` (song ngữ): cấu trúc repo, toàn bộ trường `extension.json` (kể cả 0.0.4), quy tắc bảo mật, ví dụ 3Dmigoto + asset, cách thêm vào app, quy trình phát hành.
- App (ui_settings.cpp, Antigravity): trong *Cài đặt → Extension* thêm dòng "Hướng dẫn tạo Extension" → `OpenUrl(YOMI_REPO_URL L"/blob/main/docs/EXTENSION_GUIDE.md")`.

## 5. Linux (Wine/Proton) — Claude
- Không có bản native GTK (ROADMAP 0.1.x). Bản Linux = Portable x64 + script.
- `util.cpp` (xong): `IsWine`, `WineVersion`, `WineHostSystem`, `WineHomeDir`, `UnixToWinePath`; `OsDescription()` thêm `(Wine x / Linux)`.
- `platforms.cpp` (xong): dò thư viện Steam Linux (`~/.local/share/Steam`, `~/.steam/steam`, Flatpak, Snap) qua `Z:`, đổi đường dẫn Unix trong `libraryfolders.vdf`.
- `linux/`: `yomi-game-mod-launcher.sh` (chọn Wine: `$YOMI_WINE` → Proton của Steam → `umu-run` → `wine` hệ thống; `--steam-appid <id>` dùng prefix `compatdata/<id>/pfx` của game để 3Dmigoto hook được; mặc định prefix riêng), `install.sh` (cài vào `~/.local/share`, tạo `.desktop` + icon), `AppRun` cho AppImage. Đóng gói: `YomiGameModLauncher-0.0.4-Linux-x86_64.tar.gz` + `.AppImage` (appimagetool).
- `ui_settings.cpp` (Antigravity): mục Giới thiệu hiện `OsDescription()` (đã có Wine). Khi `IsWine()`: ẩn "Tạo shortcut Desktop" (shortcut Windows vô nghĩa trên Linux) hoặc ghi chú dùng `.desktop` của `install.sh`; tự cập nhật: Portable như cũ.
- `docs/LINUX.md`: hướng dẫn cài, yêu cầu (Wine ≥ 8 hoặc Proton ≥ 8, Steam Linux), cách chạy cùng prefix game.

## 6. Selftest mới (main.cpp, Antigravity) — tổng ≥ 33 mục
1. `ModSourceCount()==5`, `ModSourceKey(4)==L"ayakamods"`, `ModSearchWebUrl(AyakaMods,…)` chứa `ayakamods.com/search`.
2. `Games()` có 11 game; `FindGame(L"ba")->modType == ModType::Asset`, `inject == InjectMode::None`, `exeAny`.
3. Asset mod: thư mục giả `Temp\selftest_asset\game\game.exe` + `Data\a.bundle` (nội dung "orig"); mod chứa `Data\a.bundle` ("mod") + `Data\new.bundle` → bật: a.bundle = "mod", new.bundle tồn tại, `_applied` có; tắt: a.bundle = "orig", new.bundle bị xoá, backup sạch.
4. Asset mod chặn zip-slip (`..\evil.dll` bị từ chối).
5. Xung đột asset: 2 mod cùng `Data\a.bundle` → bật mod thứ 2 thất bại, `FindAssetConflicts` = 1.
6. `UnixToWinePath(L"/home/u/x") == L"Z:\\home\\u\\x"`; `IsWine()` không crash (Windows thật = false).
7. Phiên bản `0.0.4`.

## 7. Build / đóng gói (Antigravity, trên Windows)
- `tools_src/BUILD_WIN_0.0.4.bat` (sao từ 0.0.3, thêm `assetmods` vào danh sách biên dịch trong `build_win_impl.ps1`), tự chuyển tệp 0.0.3 sang `Output/old_0.0.3/`.
- Ký Authenticode `CN=Yomi-Project` (như 0.0.3) cho 4 exe, Setup, Uninstall, MSIX.
- MSIX 0.0.4.0 (x86/x64/arm64) → `.appxbundle`. NSIS Setup 0.0.4. 3 Portable zip.
- Selftest `--selftest --exit` x86 + x64 phải ALL PASSED. Quét import Win7 (0 `api-ms-win-*`/`ucrtbase`, subsystem 6.01).
- Ghi `docs/HANDOFF_ANTIGRAVITY.md` mục 0.0.4 và kết thúc bằng `ANTIGRAVITY DONE 0.0.4`.

## 8. Phân công tệp (file ownership)
| Tác nhân | Tệp |
|---|---|
| Claude (xong trước khi giao) | `src/core.h`, `config.cpp`, `util.cpp`, `platforms.cpp`, `extensions.cpp`, `builtin_ext.inc`, `extensions/*.json`, `tools_src/gen_builtin_ext.py`, `docs/SPEC_0.0.4.md`, `docs/EXTENSION_GUIDE.md`, `docs/LINUX.md`, `linux/*` |
| Antigravity | `src/assetmods.cpp` (mới), `ui_game.cpp`, `search.cpp`, `ui_search.cpp`, `ui_settings.cpp`, `i18n.cpp`, `main.cpp` (selftest), `packages.cpp`, `mods.cpp`, `res/*.rc` + `appx/stage/*/AppxManifest.xml` + `installer/*.nsi` (0.0.4), `tools_src/BUILD_WIN_0.0.4.bat`, `build_win_impl.ps1` |
| Claude (sau build) | Kiểm thử UI có video, đóng gói Linux, README, TECHNICAL_UPDATE_NOTES, A.I Brain, đẩy GitHub, 4 repo extension |

## 9. Đợt 2 (28/11/2026 16:21, theo yêu cầu bổ sung của chủ dự án)
| Hạng mục | API (core.h) | UI | Nguồn |
|---|---|---|---|
| Huy hiệu chữ khi không có icon + Đổi icon / Icon mặc định | `GameInitials`, `SetCustomGameIcon`, `ClearGameIconCache`, `GameState::customIcon` | `main.cpp` sidebar, `ui_game.cpp` header + 2 nút | chủ dự án 16:16 |
| Thanh bên cuộn (lỗi UI #1) | — | `main.cpp` (`g_scroll`, clip) | QA Claude |
| FPS HSR / HI3 (chỉnh cài đặt đồ hoạ trong HKCU, không ghi bộ nhớ) | `SupportsGameFpsSetting`, `GameFpsOptions`, `Read/ApplyGameFpsSetting` | `ui_settings.cpp` mục FPS Unlocker, `packages.cpp` tự áp dụng | TwintailTeam/KeqingUnlock |
| Công cụ tạo mod: Hunting, FrameAnalysis, tài liệu MMT | `Get/SetHuntingMode`, `FrameAnalysisDir` | `ui_game.cpp` | StarBobis/MIMITools, MIMIBlender |
| Exe chuẩn PGR/AG/7DS (extension 1.0.1) | — | — | TwintailTeam/game-manifests |
Không tích hợp: tải/cài game từ server chính thức (ngoài phạm vi trình quản lý mod), *jadeite* (vượt anti-cheat), MMT (mã nguồn đóng).
