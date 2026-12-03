# SPEC 0.1.0 — Yomi-Game Mod Launcher

Ngày: 03/12/2026. Điều phối: Claude. Tác nhân: Google Antigravity (`/swarm`). (ChatGPT Desktop Codex hết token 03/12 22:25 → bỏ, chủ dự án yêu cầu chia đều Claude + Antigravity.) Nguồn yêu cầu: sheet "Project - Yomi-Game Mod Launcher" (Feature Check, Update Apps 25 dòng, Update Extensions 16 dòng, Website Update, Website Game Mod 15 trang, Menu Mods 51 mục), sheet "Project GitHub", rà soát `docs/AUDIT_0.0.9_THIEU_SOT.md` + `docs/UPSTREAM_STATUS_2026-12-03.md`, kế hoạch 0.1.0 của Antigravity (03/12 22:10).

## Quyết định của chủ dự án (03/12/2026 22:17)
1. **Đẩy mã lên từng repo extension** (`*-Mod-Tool-Yomi`) + **cơ chế tránh trùng lặp khi tải về ứng dụng**.
2. **WebView2** trong app Windows cho các nguồn web-only (Win10+); Win7/8 quay về trình duyệt ngoài.
3. Dọn repo LoL (57 tệp nhị phân `siu_434-lite/`) — Claude quyết.
4. Giữ như cũ: Linux = Wine/Proton (AppImage + tar.gz); Windows = Setup.exe + MSI + Portable + appxbundle; hoãn chứng chỉ code-signing.
5. Chia đều việc cho Claude và Antigravity (22:25: bỏ Codex vì hết token); Antigravity hết token thì Claude nhận phần còn lại. Mọi tác nhân **append** `PROGRESS_TIEN_DO.md` tối đa 5 phút/lần.

## Phân công (file ownership — KHÔNG sửa tệp của người khác)
| Tác nhân | Tệp sở hữu | Tín hiệu xong |
|---|---|---|
| **Claude** | `src/core.h`, `src/ui.h`, `src/extstore.cpp` (mới), `src/extensions.cpp`, `src/catalogs.cpp`, `src/fps.cpp`, `src/credits.cpp`/`credits_data.inc`, `src/main.cpp` (selftest), `src/gitools.cpp`, `src/gbtools.cpp`, `src/games.cpp`, `src/hashdb.cpp`, `docs/**`, `extensions/**`, build/package/installer, 14 repo `*-Mod-Tool-Yomi`, Yomi-Game-Mod-FPS/Search/Fix/Model-Importer, Yomi-Website | `CLAUDE CORE 0.1.0 READY` trong PROGRESS |
| **Antigravity** | `android/**` (phần A) + `src/webview.cpp` (mới), `src/ui_search.cpp`, `src/search.cpp`, `third_party/webview2/**` (phần B) | `ANTIGRAVITY 0.1.0 ANDROID DONE`, `ANTIGRAVITY 0.1.0 WEBVIEW DONE` trong `docs/HANDOFF_ANTIGRAVITY_0.1.0.md` |

Các tệp khác (`ui_game.cpp`, `ui_settings.cpp`, `dlbar.cpp`, …): chỉ Claude sửa; tác nhân cần thay đổi thì ghi yêu cầu vào HANDOFF của mình.

## 1. Gói extension (schema 2) + kho nội dung chống trùng lặp — Claude
- Mỗi repo `YomiHub-Project/<Game>-Mod-Tool-Yomi` chứa:
  - `extension.json` (schema 2) — như schema 1 + `files[]` + `code{}` (xem `core.h` mục 0.1.0).
  - `data/` — dữ liệu riêng game, chuyển từ mã biên dịch sẵn sang JSON: bảng hash nhân vật (`hashdb.json`), bảng sửa mod (`fix_*.json`, ví dụ GI 4.1/7.2), danh sách công cụ, mẫu khởi chạy, `toolLinks`, ghi chú nội dung.
  - `src/windows/` — mã C++ riêng game (Công cụ Genshin, FPS theo game, GTA V AddedPeds/Script Hook, hồ sơ assetWrap…); `src/android/` — phần Kotlin tương ứng (Antigravity cung cấp, Claude đẩy).
  - `README.md` (mẫu Standard), `CREDITS.md`, `LICENSE`, `CHANGELOG.md`.
- Repo chính chỉ giữ **lõi chung**; mã riêng game được lấy về lúc build theo `extensions.lock` (repo + commit) bằng `tools_src/fetch_ext_src.py` vào `build/ext-src/<id>/`. Tệp giống hệt nhau giữa các repo (so SHA-256) chỉ chép **một lần** vào `build/ext-src/_shared/` → không biên dịch trùng.
- Lúc chạy: `ExtInstallFiles()` tải các tệp `files[]` vào **kho nội dung theo SHA-256** `Data\Extensions\store\<aa>\<sha256>`. Tệp đã có trong kho (cùng SHA-256, từ bất kỳ extension/nguồn nào) **không tải lại**; mỗi extension chỉ giữ chỉ mục `<id>.files`. Gỡ extension → xoá chỉ mục; `ExtStoreGc()` xoá đối tượng không còn ai tham chiếu. Cài đặt → Extension hiển thị thống kê kho (đối tượng, dùng chung, dung lượng tiết kiệm).
- Android dùng cùng định dạng (`filesDir/extensions/store/<aa>/<sha256>`, chỉ mục `<id>.files`) — Antigravity viết `ExtensionStore.kt` theo đúng đặc tả này.
- Tương thích: manifest schema 1 vẫn đọc được (không có `files[]`).

## 2. WebView2 — Antigravity phần B (Windows)
- `src/webview.cpp`: cửa sổ trình duyệt trong app (thanh địa chỉ, lùi/tiến/tải lại, "Mở trong trình duyệt"), nạp `WebView2Loader.dll` động (đi kèm cạnh exe x86/x64/arm64; exe vẫn chạy trên Win7). `DownloadStarting` → lưu `TempDir()\web\`, hiện tiến trình trên thanh Tải xuống (`DlBarBegin/Update/End` có sẵn ở `dlbar.cpp`), cài bằng `ImportModArchive`/`ImportPakMod`/`ImportAssetMod`, ghi `.yomi_source.json` + `source_url.txt` qua `WriteModSourceInfo`.
- Không vượt Cloudflare/CAPTCHA bằng thủ thuật: WebView2 là trình duyệt Chromium thật, người dùng tự qua bước kiểm tra nếu có.
- `ui_search.cpp`: 8 nguồn web-only (ModDB, AyakaMods*, Steam Workshop, GTA5-Mods, ModTheSims, Planet Minecraft, Flightsim.to, RuneForge) mở `OpenModBrowser()` khi `WebViewAvailable()`; ngược lại giữ hành vi cũ. (*AyakaMods chỉ khi bật NSFW.)
- `search.cpp`: `GetModDetail` thêm Nexus, CurseForge, Thunderstore, SpaceDock, ModWorkshop (ngang Android); xem trước ảnh GIF động trong khung chi tiết nếu đã có giải mã GIF ở `ui_search.cpp`.
- Selftest `SelftestWebView`: không có runtime → `WebViewAvailable()==false` không crash; `WriteModSourceInfo` ghi/đọc lại đúng.
- Bộ SDK: NuGet `Microsoft.Web.WebView2` (BSD-3-Clause) → `third_party/webview2/{include,x86,x64,arm64}` + LICENSE. Build: thêm vào `tools_src/build_win_impl.ps1` — ghi yêu cầu vào HANDOFF, Claude sửa script.

## 3. Android 0.1.0 — Antigravity
Theo mục C trong kế hoạch Antigravity + rà soát:
1. `SearchModsScreen.kt`: WebView trong app gắn `DownloadListener` (8 nguồn web-only) → hàng chờ tải `DownloadManager` của app + lưu `.yomi_source.json` + `source_url.txt`; sửa lỗi WebView tự tải lại URL; GameBanana khi `gameBananaId == 0` không trả mod game khác.
2. `ExtensionStore.kt` (schema 2, kho SHA-256, chỉ mục `<id>.files`, GC) + Kho Extension hiện thống kê.
3. Đọc danh mục `fps.json`, `sources.json`, `tools.json` (cache + dự phòng) như Windows.
4. Menu Mods: mở thêm các mục làm được trên Android: Kiểm tra cập nhật mod, Cập nhật tất cả, Áp dụng lại tất cả, Công cụ (game tương ứng) (`toolLinks`), Tài liệu MMT/MIMITools, Tạo shortcut (`ShortcutManagerCompat` pin), Cập nhật bảng nhân vật (hashdb), Mod Menu (Skin) đọc/sửa phím + biến thể `.ini` (sao lưu `.yomi.bak`), Sửa skin sau cập nhật (Hash Fix từ dữ liệu extension), Công cụ sửa mod (ORFix/NNFix), Model Importer (tải gói về thư mục mod). Mục thật sự cần Windows (khởi chạy/tiêm 3Dmigoto, Script Hook V, ReShade, FrameAnalysis, tham số khởi chạy…) giữ "Chỉ có trên Windows".
5. Giải nén thêm `.tar.xz`, `.tar.bz2`, tệp chia phần; ảnh GIF động (coil-gif); sắp xếp/lọc kết quả như IMM v4.8.9.
6. Kiểm thử: `gradlew lintRelease` 0 lỗi `NewApi`; emulator Android 6.0 API 23 (x86_64) + Galaxy Note 9 (arm64); chụp ảnh + quay video (`adb shell screenrecord`) vào `QA/0.1.0/android/`; 3 APK ký `keystore` hiện có, đặt tên `YomiGameModLauncher-0.1.0-<abi>.apk` vào `Output/`.

## 4. Repo gốc, ghi công, FPS — Claude
- `docs/UPSTREAM_CHECK_0.1.0.md`: 237 repo, có baseline commit/tag; mỗi repo một kết luận: tích hợp / tham khảo / loại trừ (lý do: cheat, hack, mod menu, vượt anti-cheat, không giấy phép, đã xoá).
- Tích hợp bản mới: Integrated Mod Manager v4.8.9 (sắp xếp "Mới cập nhật" theo thời gian sửa + sắp xếp nhân vật A–Z, nhân vật Endfield mới), EndfieldModController v1.7.3, PeakyModManager v1.4.0 (preset/nhóm), BA-Modding-Toolkit mới nhất (danh mục), libarchive.
- `credits.json`: thêm các repo chưa đánh giá (≈110) → sinh lại CREDITS cho mọi repo.
- `Yomi-Game-Mod-FPS/fps.json`: đủ 14 game — mỗi game có bộ mở FPS (tải sẵn, tích hợp) hoặc trạng thái rõ ràng ("cài đặt trong game", "bị anti-cheat chặn — không hỗ trợ", "không cần").
- Repo LoL: bỏ `siu_434-lite/` khỏi git (giữ nguồn gốc trong CREDITS), thêm CREDITS; README Standard + CREDITS cho W3, FPS, Search.

## 5. Build, kiểm thử, phát hành — Claude (Antigravity hỗ trợ khi rảnh)
- Windows MSVC x86/x64/ARM64 (`tools_src\BUILD_WIN_0.1.0.bat`), selftest (V9 + V10 + ExtStore + WebView), quét import Win7, ký `CN=Yomi-Project`; Setup.exe, 3 MSI, 3 Portable, appxbundle; Linux AppImage + tar.gz; 3 APK.
- QA có video ffmpeg + ảnh: mọi tính năng trang game (Menu Mods 51 mục), Tìm mod 15 nguồn (API + WebView2), Kho Extension (cài 2 extension dùng chung tệp → xác nhận không tải lại), Cài đặt, Giới thiệu, cập nhật; cài/gỡ Setup/MSI/appx (chủ dự án bấm UAC).
- `TECHNICAL_UPDATE_NOTES.md` (6 mục), README (chỉ 0.1.0 + link Release), Release `v0.1.0`, `tests/test app/0.1.0/` (đã làm mờ thông tin đăng nhập), A.I Brain, dọn máy.
