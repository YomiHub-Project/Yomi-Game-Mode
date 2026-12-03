## Phần Android 0.1.0 — 03–04/12/2026 (Antigravity)

**Người thực hiện:** Google Antigravity (`/swarm`: đợt 1 phần A `A1–A7`, đợt 2 `C2–C4`, đợt 3 `D1–D4`).

### 1. Hạng mục đã sửa / thêm

| # | Hạng mục (0.1.0) | Nội dung thực hiện | Trạng thái |
|---|---|---|---|
| A1 | WebView `DownloadListener` & nguồn tải | `InAppModWebView` bổ sung điều hướng (`<`, `>`, `⟳`, `Mở trình duyệt`), giữ `lastLoadedPropUrl` tránh tự `loadUrl` lại; gắn `DownloadListener` đọc `CookieManager` + `URLUtil.guessFileName` đẩy vào `YomiDownloadManager.enqueueModDownload` cho 8 nguồn web-only (`ModDB`, `AyakaMods`, `SteamWorkshop`, `GTA5Mods`, `ModTheSims`, `PlanetMinecraft`, `FlightsimTo`, `RuneForge`) và `GameBanana` khi `gameBananaId == 0`; `ModRepository.importArchiveFile` luôn ghi `.yomi_source.json` và `source_url.txt` | Hoàn tất |
| A2 | Kho `ExtensionStore` (SHA-256) & Schema 2 | Tạo `ExtensionStore.kt` quản lý kho đối tượng `filesDir/extensions/store/<aa>/<sha256>` + chỉ mục `<id>.files` (`sha256\tsize\trole\tpath`), bỏ qua tải lại khi trùng SHA-256 & kích thước, kiểm tra SHA-256 sau khi tải, `gc()` dọn đối tượng mồ côi, `getStats()` tính tệp dùng chung & dung lượng tiết kiệm; `ExtensionRepository` hỗ trợ schema 2 (`files[]`, `toolLinks[]`, `hashFixes[]`) tương thích ngược schema 1; `ExtensionStoreScreen` thêm thẻ `Kho tệp SHA-256` + nút `Dọn kho (GC)` | Hoàn tất |
| A3 | Danh mục trực tuyến (`fps`/`sources`/`tools`/`importers`) | Tạo `CatalogRepository.kt` đọc & cache `fps.json`, `sources.json`, `tools.json`, `importers.json` và `hashdb/<gameId>.tsv` kèm bản đóng gói sẵn trong `assets/catalogs/`; thêm mục `Danh mục trực tuyến` + nút `Làm mới danh mục` trong `SettingsScreen.kt` | Hoàn tất |
| A4 | Mở khóa Menu Mods Android (`35/51`) | Cập nhật `MenuModsCatalog.kt`, tạo `ModIniTools.kt` và nối UI trong `GameModsScreen.kt`: mở khóa **35/51** chức năng khả dụng trên Android (giữ 16/51 mục phụ thuộc `.exe` Windows ở trạng thái "Chỉ có trên Windows"), gồm `shortcut`, `game_tools`, `mimi_docs`, `update_hashdb` + lọc nhân vật xếp **A–Z**, `install_importer`, `mod_menu_skin` (đọc/sửa `[Key*]` + `$swapvar` + sao lưu/khôi phục `.yomi.bak`), `hash_fix`, `mod_fix_tools` (ORFix/NNFix + `tools.json`), `check_mod_updates`/`update_all_mods`, `reapply_all`, và chuyển tab loại mod | Hoàn tất |
| A5 | Giải nén mở rộng, GIF động, IMM `v4.8.9` | `ArchiveExtractor.kt`: hỗ trợ `.tar.xz`, `.tar.bz2`, tệp chia phần (`.001`/`.part1.rar`, chặn `.002+` rõ ràng) và giải nén lồng 1 cấp; `YomiApp.kt` + Gradle: tích hợp `coil-gif 2.7.0` (`ImageDecoderDecoder` API 28+ / `GifDecoder` API 23–27); `SearchRepository.kt` + `SearchModsScreen.kt`: thêm `SearchSortOrder` (`UPDATED` → `Generic_LatestModified`, `NEWEST` → `Generic_Newest`, `BEST_MATCH` → `best_match`) | Hoàn tất |
| C2 | Sửa skin GI (`4.1` / `7.2`) & Hash Fix từ `ExtensionStore` | Tạo `GiModFixer.kt` đọc `data/fix_gi41.json` (`rows: [position_vb, old_draw_vb, new_draw_vb, name]`) và `data/fix_gi72.json` (`groups[{version, rows[[old, new, name]]}]` + `remaps[{trigger, name, map[]}]`) từ `ExtensionStore`, tái hiện chính xác logic `Gi41`/`Gi72` + remap VertexGroup của `src/gbtools.cpp`; `ModIniTools.kt` đọc `data/hashfix.csv` từ `ExtensionStore`; luôn sao lưu `.yomi.bak` (không ghi đè bản gốc đầu tiên) + hỗ trợ hoàn tác `restoreGiBackups` | Hoàn tất |
| C3 / D1 | Mã riêng game trong repo extension | GiModFixer được giữ bản mẫu tạm ở `android/extension-src/gi/` rồi Claude đã đẩy lên `Genshin-Impact-Mod-Tool-Yomi/src/android` (commit `b05ed33`); ở đợt 3 (D1) đã xoá `android/extension-src/` trong repo chính để tránh trùng lặp | Hoàn tất |
| A6 / D2 | Phát hành 3 APK `0.1.0` & lưu trữ QA | Nâng `versionCode = 10`, `versionName = "0.1.0"`, build & ký `v1+v2` (`CN=Yomi-Project`) 3 ABI (`arm64-v8a`, `armeabi-v7a`, `x86_64`) vào `Output\`; gom & che thông tin cá nhân trên 21 ảnh + 4 video + 4 log QA Android vào `tests/test app/0.1.0/android/` | Hoàn tất |

### 2. Lỗi phát hiện và đã sửa

| # | Lỗi phát hiện | Cách phát hiện | Cách sửa |
|---|---|---|---|
| 1 | `InAppModWebView` tự nạp lại trang gốc khi Compose recompose trong lúc người dùng đang bấm sang trang khác | Kiểm thử điều hướng WebView | Lưu trạng thái `lastLoadedPropUrl`, chỉ gọi `webView.loadUrl` khi prop URL thay đổi thực sự (`SearchModsScreen.kt`) |
| 2 | Nguồn `GameBanana` của game chưa có ID (`gameBananaId == 0`, ví dụ LoL/W3) gọi API chung gây lẫn mod game khác | Kiểm tra luồng tìm kiếm | Khi `gameBananaId <= 0`, chuyển thẳng sang `InAppModWebView` kèm URL tìm kiếm đúng mục game |
| 3 | Tham số GameBanana `_sSort=Generic_LatestUpdated` trả thiếu mod so với thực tế (ví dụ Endfield trả 459 vs 853 mod) | Đối chiếu live API GameBanana | Giữ `_sSort=Generic_LatestModified` cho bộ lọc `"Mới cập nhật"` (`SearchRepository.kt`) |
| 4 | Rủi ro gọi API Java 8 / API 24+ gây crash `NoSuchMethodError` trên Android 6.0 (API 23) | Quét tĩnh mã Kotlin + `:app:lintRelease` + chạy thực tế trên emulator API 23 | Tránh hoàn toàn `putIfAbsent`, `getOrDefault`, `computeIfAbsent`, `removeIf`, `java.time`, `.repeat`; `:app:lintRelease` đạt **0 lỗi `NewApi`** |
| 5 | Chụp ảnh qua PowerShell `>` chuyển luồng nhị phân `adb exec-out screencap -p` thành UTF-16LE làm hỏng tệp PNG; ảnh chụp Note 9 lộ biểu tượng thông báo trên thanh trạng thái | Kiểm tra trực quan bằng `read_file` | Chuyển sang `adb shell screencap -p /sdcard/... && adb pull`; che thanh trạng thái `y=0..66 px` bằng FFmpeg `drawbox` trên 13 ảnh + 2 video Note 9 trước khi đưa vào `tests/test app/0.1.0/android/` |

### 3. Dòng lệnh / tệp đã sửa (`D:\A.I Project\GitHub\Yomi-Game-Mode\android\`)

**Tệp sửa đổi (14 tệp, `+2,496 / -117` dòng theo `git diff --stat`):**
- `android/app/build.gradle.kts` (`+9` dòng: `versionCode = 10`, `versionName = "0.1.0"`, thêm `coil-gif:2.7.0`, ABI splits `arm64-v8a`, `armeabi-v7a`, `x86_64`)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/YomiApp.kt` (`+13` dòng: đăng ký `ImageDecoderDecoder` / `GifDecoder` cho Coil)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/core/ArchiveExtractor.kt` (`+151` dòng: `.tar.xz`, `.tar.bz2`, split `.001`/`.part1.rar`, nested 1 cấp)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/data/DownloadManager.kt` (`+22` dòng: hỗ trợ header `Cookie`/`User-Agent` từ WebView)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/data/ExtensionRepository.kt` (`+95` dòng: schema 2 + đồng bộ `ExtensionStore` + `gc()`)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/data/ModRepository.kt` (`+142` dòng: `.yomi_source.json`, `source_url.txt`, kiểm tra cập nhật mod)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/data/Models.kt` (`+45` dòng: model schema 2, `SearchSortOrder`, catalog)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/data/SearchRepository.kt` (`+90` dòng: sắp xếp IMM 4.8.9 + `CatalogRepository` sources)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/ui/MenuModsCatalog.kt` (`+29` dòng: mở khóa 35/51 mục trên Android)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/ui/screens/ExtensionStoreScreen.kt` (`+59` dòng: thẻ `Kho tệp SHA-256` & `Dọn kho (GC)`)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/ui/screens/GameModsScreen.kt` (`+1,155` dòng: UI 35/51 mục Menu Mods, `mod_menu_skin`, `hash_fix` GI 4.1/7.2/CSV, `mod_fix_tools`)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/ui/screens/SearchModsScreen.kt` (`+141` dòng: `InAppModWebView` DownloadListener + điều hướng + chip sắp xếp)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/ui/screens/SettingsScreen.kt` (`+109` dòng: mục `Danh mục trực tuyến` + thông tin phiên bản `0.1.0`)
- `android/app/src/test/java/com/yomiproject/gamemodlauncher/YomiUnitTest.kt` (`+553` dòng: 12 unit tests)

**Tệp thêm mới (8 tệp; `android/extension-src/` đã được xoá ở đợt 3 do đã đẩy sang repo `Genshin-Impact-Mod-Tool-Yomi`):**
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/data/ExtensionStore.kt` (`329` dòng, `12,302` B)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/data/CatalogRepository.kt` (`498` dòng, `19,532` B)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/core/ModIniTools.kt` (`777` dòng, `32,143` B)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/ext/gi/GiModFixer.kt` (`614` dòng, `23,915` B)
- `android/app/src/main/assets/catalogs/fps.json` (`47` dòng, `1,718` B)
- `android/app/src/main/assets/catalogs/importers.json` (`227` dòng, `5,125` B)
- `android/app/src/main/assets/catalogs/sources.json` (`31` dòng, `3,358` B)
- `android/app/src/main/assets/catalogs/tools.json` (`64` dòng, `3,546` B)

**Lệnh build & kiểm thử chính đã chạy:**
```powershell
.\gradlew.bat testDebugUnitTest :app:lintRelease :app:assembleRelease --no-daemon --console=plain
apksigner verify --verbose --print-certs <apk>
adb -s 281038ac31217ece install -r Output\YomiGameModLauncher-0.1.0-arm64-v8a.apk
adb -s emulator-5554 install -r Output\YomiGameModLauncher-0.1.0-x86_64.apk
```

### 4. Công cụ đã dùng
- **Build & ngôn ngữ:** Gradle `9.3.1`, Android Gradle Plugin `8.13.1`, Kotlin `2.2.20` (`JVM_17`), Jetpack Compose BOM `2025.04.01`, Coil `2.7.0` + `coil-gif 2.7.0`.
- **Android SDK:** `compileSdk 35`, `minSdk 23` (Android 6.0), `targetSdk 35`, Android SDK Build-Tools `35.0.0` & `36.0.0`, `adb`, `apksigner`.
- **Kiểm thử & xử lý media:** Samsung Galaxy Note 9 (`SM-N960N`, Android 10), Android Emulator (`OOS_Android6_API23`, Android 6.0 API 23 `x86_64`, chế độ `-no-window`), FFmpeg `9.0.2` (che thanh trạng thái ảnh/video QA).
- **Điều phối:** Google Antigravity `/swarm`.

### 5. Kết quả kiểm thử & SHA-256 3 APK

- **Unit test (`YomiUnitTest`):** `12/12 PASS` (`0 failures, 0 errors, 0 skipped`).
- **Lint (`:app:lintRelease`):** `BUILD SUCCESSFUL`, **0 lỗi `NewApi`** (an toàn API 23+).
- **Ký số APK (`apksigner verify --verbose`):** cả 3 APK đều `Verified`, chữ ký `v1 = true`, `v2 = true`, chứng chỉ `CN=Yomi-Project`.
- **QA thiết bị thật & trình giả lập (2 đợt):**
  - **Galaxy Note 9 (`281038ac31217ece`, Android 10, `arm64-v8a`):** chạy ổn định, `Kho tệp SHA-256` xác minh khử trùng lặp khi cài GI + HI3 (`7 tệp (73,2 KB) · 1 dùng chung · Tiết kiệm 2,5 KB`), `Menu Mods (7 nhóm · 35/51 khả dụng)`, hộp thoại `Công cụ sửa mod (ORFix/NNFix)`, tìm kiếm IMM 4.8.9, `0` `FATAL EXCEPTION` / `NoSuchMethodError` (`logcat_note9_r1.txt`, `logcat_note9_r2.txt`).
  - **Emulator `OOS_Android6_API23` (Android 6.0 API 23, `x86_64`):** khởi động lạnh, `ExtensionStore` tải Genshin Impact `v1.1.0` (`5 tệp (70.8 KB)`), `Menu Mods` và tìm kiếm IMM 4.8.9 hoạt động bình thường, `0` `FATAL EXCEPTION` / `NoSuchMethodError` (`logcat_api23_r1.txt`, `logcat_api23_r2.txt`).
  - Toàn bộ bằng chứng QA (21 ảnh, 4 video, 4 logcat) được lưu tại `tests/test app/0.1.0/android/`.

**Bảng SHA-256 và dung lượng 3 tệp APK trong `Game Mod Launcher\Output\`:**

| Tệp APK | ABI | Dung lượng (bytes) | SHA-256 |
|---|---|---:|---|
| `YomiGameModLauncher-0.1.0-arm64-v8a.apk` | `arm64-v8a` | `4,429,820` | `8348e3695aa9058761dd43364b389d06c6d5cba2cfed1c7961609b08f6f10293` |
| `YomiGameModLauncher-0.1.0-armeabi-v7a.apk` | `armeabi-v7a` | `3,610,276` | `6e0983c38e65cdf41749552dab85b8a345314f7e2df07c11d461850a89e1a975` |
| `YomiGameModLauncher-0.1.0-x86_64.apk` | `x86_64` | `4,831,754` | `83efad04cdd09d9a45ac6660c02afd4e2000f88fe6d961254ced043991739b6d` |

### 6. Ngày thực hiện
- **Đợt 1 (`A1–A7`):** `03/12/2026` (`22:29 – 23:13 UTC+7`)
- **Đợt 2 (`C2–C4`):** `03/12/2026` (`23:21 – 23:50 UTC+7`)
- **Đợt 3 (`D1–D4`):** `04/12/2026` (`06:00 – 06:03 UTC+7`)
