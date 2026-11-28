# Yomi-Game Mod Launcher 0.0.2 — Đặc tả & phân công (SPEC)

> Bắt buộc đọc trước: `A.I Brain - Second Brain/` (13 tệp), `TECHNICAL_UPDATE_NOTES.md`, `docs/SPEC_0.0.1.md`, `src/core.h`, `src/ui.h`.
> Ngày lập: 2026-11-28. Điều phối + tích hợp + build: **Claude**. Thực hiện module giao: **Google Antigravity (`/swarm`)**.
> Ràng buộc giữ nguyên từ 0.0.1: C++17, Win32 thuần, không `<filesystem>`, không `#pragma comment(lib)`, Win7 SP1+ (x86/x64),
> Win10+ (ARM64), phải biên dịch bằng mingw-w64 GCC 13 + llvm-mingw + MSVC v143 (`/utf-8`), tệp UTF-8 không BOM,
> mọi chuỗi UI qua `T("key")` (Tiếng Việt có dấu + English), mọi lỗi ghi `LOGE`, việc nặng chạy luồng phụ.
> **Không** cheat / mod menu / vượt anti-cheat / vượt kiểm tra chữ ký .pak. **Không** đóng gói logo game bên thứ ba.

## 1. Phạm vi 0.0.2 (đã được chủ dự án xác nhận 28/11/2026 09:52)
| # | Hạng mục | Nguồn tham khảo | Người làm |
|---|---|---|---|
| A | Hệ thống **Extension** (mỗi game = 1 extension, cài/gỡ/bật/tắt/cập nhật/thêm repo) trong Cài đặt | Aniyomi, Mangayomi, Nekoyomi | Claude (lõi `extensions.cpp`) + Antigravity (UI) |
| B | Tách 7 bộ cài mod thành 7 extension, đẩy lên 7 repo `YomiHub-Project/*-Mod-Tool-Yomi` | — | Claude |
| C | Mục **Tìm kiếm mod** trên GameBanana / Nexus Mods / ModDB / CurseForge, tải + cài 1 chạm | HoyoModManagerGo, Integrated Mod Manager, Modboy, cf-search | Antigravity (`search.cpp`, `ui_search.cpp`) |
| D | Giải nén mod **.7z / .rar** | HoyoModManagerGo | Claude (`archive.cpp`) |
| E | Tự dò game qua **Steam / Epic / HoYoPlay / Kuro** | XXMI Launcher platforms | Claude (`platforms.cpp`), Antigravity gọi trong `AutoDetectGameExe` |
| F | **Shortcut** Desktop cho từng game (`--launch <id> [--mods]`) | XXMI create_shortcut | Claude (util + main), Antigravity (nút) |
| G | **Tự cập nhật** tại chỗ (Portable / Setup; MSIX mở trang Releases) + tuỳ chọn tự động | XXMI updater | Claude (`net.cpp`), Antigravity (UI) |
| H | **GI FPS Unlocker** + **nút bật/tắt** + ô FPS mục tiêu | XXMI GenshinFpsUnlockerPackage | Claude (`fps.cpp`), Antigravity (UI + `LaunchGame`) |
| I | **Mod skin .pak** (Unreal) cho Tower of Fantasy + Wuthering Waves | thay cho Glacier (xem §8) | Antigravity (`pakmods.cpp` + tab UI) |
| J | **Chọn vị trí lưu mod** (StorageDir) + di chuyển dữ liệu | sheet Update dòng 13 | Claude (`config.cpp`), Antigravity (UI) |
| K | Logo app từ `YomiHub-Project/Yomi-Logo` (đã có ở 0.0.1, kiểm tra lại) | sheet Update | Claude |
| L | Tối ưu dung lượng/tốc độ toàn bộ mã | A.I Brain 07 | cả hai (tệp của mình) |

## 2. Phân công tệp (FILE OWNERSHIP — chỉ sửa tệp của mình)
**Claude:** `src/core.h`, `src/ui.h`, `src/main.cpp`, `src/ui.cpp`, `src/games.cpp`, `src/config.cpp`, `src/util.cpp`, `src/log.cpp`,
`src/net.cpp`, **mới:** `src/extensions.cpp`, `src/archive.cpp`, `src/platforms.cpp`, `src/fps.cpp`, `third_party/lzma/`,
`res/`, `build.sh`, `package.sh`, `installer/`, `appx/`, `extensions/` (7 manifest), README, tài liệu.

**Antigravity:** `src/i18n.cpp`, `src/mods.cpp`, `src/packages.cpp`, `src/ui_game.cpp`, `src/ui_settings.cpp`, `loader/yomiloader.cpp`,
**mới:** `src/pakmods.cpp`, `src/search.cpp`, `src/ui_search.cpp`, `tests/stubs_ag_002.cpp` (stub các hàm của Claude để tự biên dịch thử).

Hợp đồng là `src/core.h` + `src/ui.h` (đã cập nhật cho 0.0.2, các mục có ghi `0.0.2`). Cần thêm/đổi chữ ký → ghi yêu cầu vào
`docs/HANDOFF_ANTIGRAVITY.md`, Claude sửa hợp đồng.

## 3. Định dạng extension (`extension.json`, UTF-8)
```json
{
  "schema": 1,
  "id": "gi",
  "version": "1.0.0",
  "name": { "vi": "Genshin Impact", "en": "Genshin Impact" },
  "description": { "vi": "Bộ cài mod GIMI cho Genshin Impact", "en": "GIMI mod tool for Genshin Impact" },
  "minAppVersion": "0.0.2",
  "importer": "GIMI",
  "package": { "owner": "SilentNightSound", "repo": "GIMI-Package", "asset": "GIMI-PACKAGE" },
  "xxmiLibs": true,
  "exe": ["GenshinImpact.exe", "YuanShen.exe"],
  "process": "GenshinImpact.exe",
  "folderHints": ["Genshin Impact Game", "Genshin Impact", "GenshinImpact"],
  "inject": "hook",               // hook | direct | cbt
  "accent": "#E8B04B",
  "pakSubdir": null,              // ví dụ ToF: "Hotta\\Content\\Paks\\~mods"
  "fpsUnlock": true,
  "search": { "gamebanana": 8552, "nexus": "genshinimpact", "curseforge": 0 },
  "steamAppIds": [], "epicAppNames": []
}
```
- Repo extension: `extension.json` ở gốc nhánh `main` + `README.md` + `LICENSE`. App đọc qua
  `https://raw.githubusercontent.com/<owner>/<repo>/main/extension.json`.
- 7 extension chính thức được nhúng sẵn trong exe (`games.cpp`) → lần chạy đầu cài sẵn, chạy offline được.
- Bản cài nằm ở `DataDir()\Extensions\<id>.json`. `Games()` = các extension đã cài và đang bật, theo thứ tự id chính thức rồi tới extension thêm.
- Bảo mật: chỉ nhận repo trên `github.com`; chỉ nhận `id` dạng `[a-z0-9_-]{1,24}`; `package.owner/repo` chỉ là chuỗi GitHub (không chạy mã).

## 4. Đặc tả module giao cho Antigravity

### 4.1 `src/search.cpp` (mới) — tìm kiếm mod trực tuyến
- **GameBanana** (không cần key): tìm kiếm
  `https://gamebanana.com/apiv11/Util/Search/Results?_sModelName=Mod&_sOrder=best_match&_idGameRow=<gameBananaId>&_sSearchString=<q url-encoded>&_nPage=<page>`;
  danh sách mới nhất khi `q` rỗng: `https://gamebanana.com/apiv11/Mod/Index?_nPage=<p>&_nPerpage=20&_aFilters[Generic_Game]=<id>&_sSort=Generic_Newest`;
  tệp tải: `https://gamebanana.com/apiv11/Mod/<id>?_csvProperties=_aFiles,_sName,_aSubmitter` → `_aFiles[]._sFile/_sDownloadUrl/_nFilesize`.
  Kiểm tra lại endpoint thật trước khi code (mở trình duyệt hoặc curl); nếu khác thì làm theo API thật và ghi vào HANDOFF.
- **Nexus Mods**: GraphQL v2 `https://api.nexusmods.com/v2/graphql` (query `mods(filter: {gameDomainName, name})`, không cần key để tìm).
  Tải tệp cần `Cfg().nexusApiKey` (header `apikey`) qua API v1 `/v1/games/<domain>/mods/<id>/files.json` và `download_link.json`
  (tài khoản không Premium sẽ bị Nexus từ chối link trực tiếp → mở trang web mod, báo rõ cho người dùng).
- **CurseForge**: chỉ khi có `Cfg().curseforgeApiKey` (header `x-api-key`, `https://api.curseforge.com/v1/mods/search?gameId=..&searchFilter=..`); không có key → mở web.
- **ModDB**: không có API → `SearchMods` trả false + `err` rỗng; UI mở `ModSearchWebUrl()`.
- JSON: dùng parser tối giản đã có trong `net.cpp`? Không có API công khai → tự viết parser JSON nhỏ trong `search.cpp`
  (hàm static, không phụ thuộc thư viện ngoài). Giới hạn 2 MB phản hồi.
- `DownloadAndInstallMod`: `HttpDownloadFile` vào `TempDir()`, tên tệp an toàn; `.pak` → `ImportPakMod`; còn lại `ImportModArchive`. Ghi `LOGI/LOGE`.

### 4.2 `src/ui_search.cpp` (mới) — trang "Tìm mod"
- Thanh trên: nhãn game hiện tại (chấm màu accent), ComboBox nguồn (GameBanana/Nexus Mods/ModDB/CurseForge), ô tìm kiếm, nút Tìm, nút "Mở trên web".
- ListView: Tên, Tác giả, Lượt thích, Lượt tải, Danh mục; ô xem trước ảnh thu nhỏ (GDI+ từ tệp tải về TempDir, tải lười, luồng phụ).
- Chọn mod → nút "Tải & cài": lấy danh sách tệp (`GetModFiles`), nếu >1 thì cho chọn; tải với thanh tiến trình; xong → thông báo + game page tự refresh.
- Trang/next page; Enter để tìm; mọi gọi mạng ở luồng phụ, báo về bằng `WM_YOMI_SEARCH`/`WM_YOMI_PROGRESS`.
- Game không có `gameBananaId`/`nexusDomain` → ẩn nguồn tương ứng, có nút mở web.
- `RegisterSearchPageClass(HINSTANCE)` được gọi trong `RegisterPageClasses` (ui_settings.cpp).

### 4.3 `src/pakmods.cpp` (mới) — mod skin .pak (Unreal)
- Theo hợp đồng `core.h`. Nhóm `.pak/.utoc/.ucas` cùng tên gốc thành 1 mod. Tắt = đổi tên thêm `.disabled`; bật = bỏ hậu tố.
- `ImportPakMod`: nhận `.pak` (tự kéo theo `.utoc/.ucas` cùng tên trong cùng thư mục) hoặc archive (`ExtractArchive` vào Temp, lấy mọi `.pak/.utoc/.ucas`).
- Tạo thư mục `~mods` nếu chưa có. Chống ghi đè: trùng tên → hỏi qua tham số? Không — tự đổi tên `name (2).pak`.

### 4.4 `src/ui_game.cpp` — bổ sung
- Nút mới: **"Tìm mod"** (`Navigate(NavTarget::Search)`), **"Tạo shortcut"** (`CreateGameShortcut(g, true)`), "Mở thư mục ~mods" (khi có pak).
- **FPS Unlocker** (chỉ khi `g.fpsUnlock`): Row Toggle "Mở khoá FPS" (lưu `StateOf(g).fpsUnlock`, `SaveConfig()`), ô số FPS mục tiêu 30–360,
  trạng thái gói (Chưa cài → nút "Cài FPS Unlocker" gọi `InstallFpsUnlocker` ở luồng phụ). Ghi chú nhỏ: dùng công cụ bên thứ ba
  `34736384/genshin-fps-unlock` qua gói SpectrumQT, chỉ mở khoá FPS.
- **Tab ".pak mods"** (chỉ khi `g.pakSubdir`): ListView checkbox giống mod 3Dmigoto (tên, kích thước, trạng thái), nhập/xoá/mở thư mục,
  dòng cảnh báo cố định: "Game có thể kiểm tra chữ ký .pak; mod .pak có thể không được nạp hoặc gây rủi ro khoá tài khoản."
- Nhập mod: bộ lọc hộp thoại + kéo thả nhận `.zip;.7z;.rar` (và `.pak` khi game có pak).
- Nhận `WM_YOMI_GAMES` → đọc lại `Games()`.

### 4.5 `src/ui_settings.cpp` — bổ sung
- Mục **Extension**: danh sách extension (tên, phiên bản cài / mới nhất, nguồn repo), hành động: Cài / Cập nhật / Gỡ / Bật-Tắt,
  "Thêm repo extension" (InputBox nhận `owner/name` hoặc URL GitHub), "Kiểm tra cập nhật extension" (`RefreshExtensionCatalog` luồng phụ).
  Sau thay đổi gọi `ReloadGames()`. Cũng mở được bằng `ShowExtensionsDialog`.
- Mục **Lưu trữ**: Value "Thư mục lưu mod" = `StorageDir()`; "Đổi thư mục…" (`PickFolder` → xác nhận → `MoveStorage` luồng phụ có tiến trình);
  "Khôi phục mặc định".
- Mục **Tìm kiếm mod**: Nexus API key, CurseForge API key (InputBox, hiển thị dạng `••••abcd`), link hướng dẫn lấy key.
- Mục **Cập nhật**: Toggle "Tự động cài bản cập nhật" (`Cfg().autoUpdate`); "Kiểm tra cập nhật" giữ như 0.0.1, khi có bản mới thì
  `ShowUpdateResult` (Claude) có nút "Cập nhật ngay".
- Mục Giới thiệu: giữ đủ 8 chức năng của 0.0.1; danh sách "Dự án GitHub đã sử dụng" thêm: XXMI GI-FPS-Unlocker-Package,
  34736384/genshin-fps-unlock, LZMA SDK (7-Zip), GameBanana API, Nexus Mods API, CurseForge API, Aniyomi/Mangayomi extension model.

### 4.6 `src/packages.cpp` — bổ sung
- `AutoDetectGameExe`: gộp kết quả `DetectFromLaunchers(g)` (bỏ trùng, không phân biệt hoa thường).
- `LaunchGame`: nếu `g.fpsUnlock && StateOf(g).fpsUnlock` → `PrepareFpsUnlocker(g, exe, err)`; khởi chạy `exe` thay cho game
  (có mod: loader nhận thêm `--exe "<unlocker>"`, vẫn inject vào `g.processExe`). Lỗi → `LOGE` + trả lỗi.
- Đọc `StorageDir()` (không còn giả định DataDir).

### 4.7 `loader/yomiloader.cpp` — bổ sung tham số `--exe <path>` (exe được khởi chạy, mặc định = game exe cũ).

### 4.8 `src/mods.cpp` — `ImportModArchive` dùng `ExtractArchive` (zip/7z/rar). `ImportModFolder` giữ nguyên.

### 4.9 `src/i18n.cpp` — thêm toàn bộ key mới (`search.*`, `ext.*`, `fps.*`, `pak.*`, `storage.*`, `shortcut.*`, `selfupdate.*`, `nav.search`).
Claude dùng trong main.cpp/net.cpp các key: `nav.search`, `selfupdate.title`, `selfupdate.now`, `selfupdate.downloading`,
`selfupdate.restart`, `selfupdate.msix`, `shortcut.done`, `ext.reloaded`, `archive.no_rar_tool`.

## 5. Phần của Claude (tóm tắt để Antigravity biết hành vi)
- `extensions.cpp`: đọc/ghi `extension.json`, catalog 7 repo chính thức + `Cfg().extRepos`, `ReloadGames()` đăng `WM_YOMI_GAMES`.
- `archive.cpp`: zip (miniz), 7z (LZMA SDK `7zDec`), rar (7z.exe / UnRAR.exe / tar.exe nếu có; không có → lỗi `archive.no_rar_tool`).
- `platforms.cpp`, `fps.cpp`, self-update trong `net.cpp`, `StorageDir/MoveStorage/PickFolder/GameRootDir/CreateGameShortcut`.
- `main.cpp`: thêm mục "Tìm mod" trên sidebar, `Navigate()`, dòng lệnh `--launch <id> [--mods]` (khởi chạy rồi thoát), xử lý `WM_YOMI_GAMES`.

## 6. Quy trình phối hợp
1. Antigravity đọc tài liệu, làm các tệp ở §2, tự biên dịch `-c` từng tệp bằng mingw và MSVC (`/std:c++17 /utf-8`), có thể link thử với
   `tests/stubs_ag_002.cpp`.
2. Báo tiến độ: append 1 dòng vào `PROGRESS_TIEN_DO.md` mỗi ≤ 5 phút. Báo xong: ghi `ANTIGRAVITY 0.0.2 DONE` cuối `docs/HANDOFF_ANTIGRAVITY.md`
   kèm danh sách tệp, các key i18n mới, ghi chú API thật của GameBanana/Nexus.
3. Không chạm tệp của Claude. Không commit/push git (Claude đồng bộ GitHub).
4. Claude tích hợp, build 3 kiến trúc, đóng gói, kiểm thử UI bằng computer use.

## 7. Tiêu chí hoàn thành
- Build sạch 0 lỗi trên mingw x86/x64, llvm-mingw ARM64, MSVC x64. Bảng import x86/x64 không có `api-ms-win-*`.
- exe < 1,2 MB mỗi kiến trúc; Setup < 2 MB.
- `--selftest` mở rộng: extension load, ExtractArchive zip/7z, GameBanana search (nếu có mạng), pak scan trên thư mục giả.
- Kiểm thử tay mọi tính năng (danh sách trong A.I Brain 05 + các mục A–L).

## 8. Glacier
Thư mục `Glacier` (Tower of Fantasy) **không có mã nguồn**: chỉ có `glaicer.exe` bị pack (section rác, entropy 7,78, version info giả
"Certificate Store Desktop"), `launcher.exe` ("Pijogrutio Client") và 140 tệp mã hoá hoàn toàn; `anti-ban.json` rỗng. Đặc điểm khớp với
"cheat game giả" phát tán mã độc. **Không chạy, không giải mã, không tích hợp, không commit.** Phần "mod skin" cho ToF được làm mới hoàn toàn
bằng mục I (.pak) + 3Dmigoto sẵn có. `Glacier/` được thêm vào `.gitignore`.
