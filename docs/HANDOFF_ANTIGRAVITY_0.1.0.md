# HANDOFF — Google Antigravity, Yomi-Game Mod Launcher 0.1.0 (A: Android · B: Windows WebView2 + Tìm mod)

Người giao: Claude, 03/12/2026. Đọc trước: `A.I Brain - Second Brain/` (13 tệp), `TECHNICAL_UPDATE_NOTES.md`, `docs/SPEC_0.1.0.md` (mục 1, 2, 3), `src/core.h` (khối 0.1.0), `docs/AUDIT_0.0.9_THIEU_SOT.md`.

## Thư mục làm việc
- Phần A Android: `D:\A.I Project\GitHub\Yomi-Game-Mode\android\` (chỉ sửa trong `android/**`).
- Phần B Windows: `D:\A.I Project\A.I Project - Game Mode\Game Mod Launcher\` — chỉ sửa `src/webview.cpp` (mới), `src/ui_search.cpp`, `src/search.cpp`, `third_party/webview2/**` (mới). C++17/Win32 Unicode, MSVC v143 /MT, Win7 SP1+ x86/x64, ARM64 Win10+.
- Các tệp Windows khác (chỉ đọc): `D:\A.I Project\A.I Project - Game Mode\Game Mod Launcher\src\`.
- Không sửa tệp ngoài danh sách trên, `docs/**` (trừ tệp này), `extensions/**`. Cần thay đổi ngoài phạm vi → ghi vào mục "Yêu cầu gửi Claude" bên dưới.

## Thứ tự: làm phần A trước (A1→A7), xong A ghi `ANTIGRAVITY 0.1.0 ANDROID DONE` rồi làm phần B (B1→B5), xong ghi `ANTIGRAVITY 0.1.0 WEBVIEW DONE`.

## Phần A — Android (SPEC_0.1.0 mục 3)
1. **A1 WebView tải trong app**: `SearchModsScreen.kt` gắn `DownloadListener` cho 8 nguồn web-only → hàng chờ `DownloadManager` của app → giải nén/cài vào thư viện mod của game đang chọn; ghi `.yomi_source.json` `{source,pageUrl,downloadUrl,fileName,time}` + `source_url.txt`. Sửa lỗi WebView tự tải lại URL tìm kiếm; GameBanana khi `gameBananaId == 0` không trả mod game khác (mở WebView đúng game).
2. **A2 `ExtensionStore.kt`** đúng đặc tả kho SHA-256 (SPEC mục 1): `filesDir/extensions/store/<aa>/<sha256>`, chỉ mục `<id>.files` ("sha256\tsize\trole\tpath"), không tải lại tệp đã có, kiểm SHA-256, GC khi gỡ; Kho Extension hiện thống kê (đối tượng / dùng chung / dung lượng tiết kiệm). Manifest schema 1 vẫn chạy.
3. **A3 Danh mục**: đọc `Yomi-Game-Mod-FPS/fps.json`, `Yomi-Game-Mode-Search/sources.json`, `Yomi-Game-Mod-Fix/tools.json` (raw GitHub, cache, dự phòng trong assets).
4. **A4 Menu Mods**: mở các mục làm được trên Android (danh sách SPEC mục 3.4), giữ "Chỉ có trên Windows" cho mục cần exe Windows. Báo số mục hoạt động / 52.
5. **A5** Giải nén `.tar.xz`, `.tar.bz2`, tệp chia phần (`.001`, `.part2.rar`); GIF động (coil-gif, API 23+); sắp xếp/lọc như IMM v4.8.9 (Mới cập nhật theo thời gian sửa, nhân vật A–Z).
6. **A6** `versionName 0.1.0`, `versionCode` tăng; 3 APK tách ABI ký keystore hiện có (KHÔNG commit keystore/mật khẩu) → `D:\A.I Project\A.I Project - Game Mode\Game Mod Launcher\Output\YomiGameModLauncher-0.1.0-{arm64-v8a,armeabi-v7a,x86_64}.apk`.
7. **A7 Kiểm thử**: `gradlew lintRelease` (0 lỗi NewApi, chú ý API 23: không dùng `Map.putIfAbsent`, `java.time`, `String.repeat`…), emulator `OOS_Android6_API23` + Galaxy Note 9 qua adb (applicationId `com.yomiproject.gamemodlauncher`). Chụp ảnh + quay video `adb shell screenrecord` mọi tính năng → `Game Mod Launcher\QA\0.1.0\android\` (không chụp thông tin tài khoản).

## Phần B — Windows WebView2 + Tìm mod (SPEC_0.1.0 mục 2)
1. **B1 SDK**: NuGet `Microsoft.Web.WebView2` (bản ổn định mới nhất, BSD-3-Clause) → `third_party/webview2/include/{WebView2.h,WebView2EnvironmentOptions.h}`, `third_party/webview2/{x86,x64,arm64}/WebView2Loader.dll`, `LICENSE.txt`. Nạp DLL **động** (`LoadLibraryW` + `GetProcAddress("CreateCoreWebView2EnvironmentWithOptions")`, `GetAvailableCoreWebView2BrowserVersionString`) để exe vẫn mở trên Win7 không có DLL/runtime.
2. **B2 `webview.cpp`**: thực hiện `WebViewAvailable`, `WebViewRuntimeVersion`, `OpenModBrowser`, `WriteModSourceInfo`, `SelftestWebView` đúng chú thích core.h. Cửa sổ con modeless, bo tròn theo UI hiện có (`ui.h`), hỗ trợ theme tối/sáng, tiếng Việt/Anh (`T()`/`TT()`). UserDataFolder = `DataDir()\WebView2`. `ICoreWebView2_4::add_DownloadStarting`: đặt `ResultFilePath` vào `TempDir()\web\`, theo dõi `ICoreWebView2DownloadOperation` (BytesReceived/TotalBytesToReceive/State) → thanh Tải xuống (`dlbar.cpp`), xong thì cài theo loại tệp (`ImportModArchive` / `ImportPakMod` cho .pak/.utoc/.ucas / `ImportAssetMod` cho game modType Asset) cho game `g` (null → hộp chọn game), ghi `WriteModSourceInfo`. Không tự vượt Cloudflare/CAPTCHA.
3. **B3 `ui_search.cpp`**: 8 nguồn web-only gọi `OpenModBrowser(owner, &game, src, ModSearchWebUrl(...))` khi `WebViewAvailable()`, ngược lại hành vi cũ (ShellExecute). Nút "Mở trong ứng dụng / Mở trong trình duyệt" ở khung chi tiết mod.
4. **B4 `search.cpp`**: `GetModDetail` thêm Nexus (GraphQL v2 / v1 khi có key), CurseForge (khi có key), Thunderstore, SpaceDock, ModWorkshop — mô tả, tác giả, giấy phép, ngày, ảnh, tệp. Ngang bản Android `SearchRepository.kt`.
5. **B5 Kiểm tra**: `cl /Zs /std:c++17 /DUNICODE /D_UNICODE` x86 + x64 cho 3 tệp; liệt kê selftest đã chạy được.

## Quy định
- Mỗi lệnh từ Claude bắt đầu bằng `/swarm`.
- **Append** một dòng vào `Game Mod Launcher\PROGRESS_TIEN_DO.md` tối đa **5 phút/lần**: `- HH:MM (Antigravity) <việc vừa xong / đang làm>`.
- Khi sắp hết token/credit: ghi ngay vào PROGRESS dòng `ANTIGRAVITY HẾT TOKEN — còn: A?, A?` để Claude nhận phần còn lại.
- Xong: ghi kết quả từng mục + lỗi phát hiện/cách sửa vào "Nhật ký Antigravity" bên dưới, rồi dòng tín hiệu tương ứng. Không ký số, không tạo Release (Claude build chính thức).

## Yêu cầu gửi Claude
1. **`tools_src/build_win_impl.ps1` & `build.sh`**:
   - Thêm `src/webview.cpp` vào danh sách file biên dịch của `YomiGameModLauncher` (x86, x64, arm64).
   - Thêm cờ include `/Ithird_party\webview2\include` (MSVC) / `-Ithird_party/webview2/include` (MinGW). **Không** link tĩnh `WebView2Loader.lib` (`webview.cpp` nạp `WebView2Loader.dll` động bằng `LoadLibraryW` để chạy được trên Windows 7/8).
2. **Đóng gói (`package_win.ps1`, `installer/YomiGameModLauncher.nsi`, `installer/wix/Product.wxs`, `appx/`)**:
   - Đóng gói `third_party/webview2/<arch>/WebView2Loader.dll` (`x86`, `x64`, `arm64`) nằm cạnh `YomiGameModLauncher.exe` trong cả Setup.exe, MSI, Portable zip và `.appxbundle` (nên ký Authenticode `CN=Yomi-Project` hoặc giữ nguyên chữ ký Microsoft của DLL).
   - Lưu ý bổ sung `third_party/webview2/LICENSE.txt` (BSD-3-Clause) và ghi nhận `Microsoft.Web.WebView2` `1.0.4370.26` vào `docs/credits.json`.
3. **`src/main.cpp`**:
   - Gọi `SelftestWebView(lines)` trong cụm selftest 0.1.0.
4. **Đồng bộ Android (`android/`)**:
   - Toàn bộ mã Android 0.1.0 đã sửa trực tiếp trong `D:\A.I Project\GitHub\Yomi-Game-Mode\android\`; khi đồng bộ sang `Game Mod Launcher\android\`, nhớ chép đầy đủ cả `assets/catalogs/`, `ExtensionStore.kt`, `CatalogRepository.kt`, `ModIniTools.kt`, và giữ `keystore.properties` nằm ngoài git.

## Nhật ký Antigravity
### Phần A — Android 0.1.0 (`D:\A.I Project\GitHub\Yomi-Game-Mode\android\`)
- **A1 (WebView tải trong app & sửa tìm kiếm)**:
  - `ui/screens/SearchModsScreen.kt` + `data/DownloadManager.kt`: sửa lỗi `InAppModWebView` tự `loadUrl` lại trang tìm kiếm khi người dùng điều hướng (`lastLoadedPropUrl`); bổ sung nút `<`, `>`, `⟳`, `Mở trình duyệt`; gắn `WebView.setDownloadListener` lấy `CookieManager` + `URLUtil.guessFileName` đưa thẳng vào `YomiDownloadManager.enqueueModDownload` (kèm header `Cookie`/`User-Agent`) cho 8 nguồn web-only và GameBanana khi `gameBananaId == 0`; khi `gameBananaId <= 0` chuyển thẳng sang `InAppModWebView` thay vì gọi API toàn trang tránh lẫn game (LoL/W3).
  - `data/ModRepository.kt`: đảm bảo `importArchiveFile` luôn ghi cả `.yomi_source.json` (`source`, `pageUrl`, `downloadUrl`, `fileName`, `time`, `modId`, `category`) và `source_url.txt`.
- **A2 (Kho SHA-256 `ExtensionStore.kt` + Schema 2)**:
  - `data/ExtensionStore.kt` (mới): lưu `filesDir/extensions/store/<aa>/<sha256>` và chỉ mục `<id>.files` (`sha256\tsize\trole\tpath`), bỏ qua tải lại nếu khớp size+SHA-256, kiểm tra SHA-256 khi tải xong (hỗ trợ cả `http(s)` và `file:` URI), `gc()` dọn đối tượng mồ côi, `getStats()` tính `objects`, `references`, `shared`, `bytes`, `savedBytes`.
  - `data/ExtensionRepository.kt` + `ui/screens/ExtensionStoreScreen.kt`: hỗ trợ schema 2 (`files[]`, `toolLinks[]`, `hashFixes[]`) tương thích ngược schema 1; tự tải vào kho khi cài/cập nhật và `gc()` khi gỡ; thẻ thống kê "Kho tệp SHA-256" + nút "Dọn kho (GC)".
- **A3 (Danh mục trực tuyến)**:
  - `assets/catalogs/{fps,sources,tools,importers}.json` + `data/CatalogRepository.kt` (mới): đọc & cache `fps.json`, `sources.json`, `tools.json`, `importers.json`, và `hashdb/<gameId>.tsv` với fallback bundled; thêm mục "Danh mục trực tuyến" trong `SettingsScreen.kt` kèm nút "Làm mới danh mục".
- **A4 (Menu Mods mở khóa trên Android)**:
  - `ui/MenuModsCatalog.kt` + `core/ModIniTools.kt` (mới) + `ui/screens/GameModsScreen.kt`: mở khóa **35/51** mục khả dụng trên Android (giữ **16/51** mục cần exe Windows ở trạng thái "Chỉ có trên Windows"). Các tính năng mới hoạt động: `shortcut` (`ShortcutManagerCompat`), `game_tools` (`toolLinks`), `mimi_docs`, `update_hashdb` + lọc nhân vật xếp **A–Z**, `install_importer`, `mod_menu_skin` (đọc/sửa `[Key*]` + `$swapvar` + sao lưu/khôi phục `.yomi.bak`), `hash_fix` (manifest + CSV), `mod_fix_tools` (ORFix/NNFix xem trước/áp dụng/hoàn tác + danh sách `tools.json`), `check_mod_updates`/`update_all_mods`, `reapply_all`, và chuyển tab loại mod.
- **A5 (Giải nén, GIF, IMM v4.8.9, Unit Tests)**:
  - `core/ArchiveExtractor.kt`: hỗ trợ `.tar.xz`, `.tar.bz2`, tệp chia phần `.001`/`.part1.rar` (gộp tuần tự để giải nén, chặn `.002+` kèm thông báo rõ ràng) và giải nén lồng 1 cấp.
  - `YomiApp.kt` + `build.gradle.kts`: tích hợp `io.coil-kt:coil-gif:2.7.0` (`ImageDecoderDecoder` API 28+ / `GifDecoder` API 23–27) hỗ trợ GIF động.
  - `data/SearchRepository.kt`: thêm `SearchSortOrder` (`UPDATED` → `Generic_LatestModified`, `NEWEST` → `Generic_Newest`, `BEST_MATCH` → `best_match`) theo IMM v4.8.9 và lấy override từ `CatalogRepository`.
  - `YomiUnitTest.kt`: **9/9 PASS** (`menuModsHasExact51ItemsIn7Groups`, `archiveExtractorTarXzTarBz2SplitAndNested`, `extensionStoreDedupGcAndSchemaCompat`, `modIniToolsKeybindsBackupHashFixAndCharacterDetect`, `searchSortOrderEnumAndGameBananaUrls`, ...).
- **A6 (Build & Ký 3 APK 0.1.0)**:
  - `versionCode = 10`, `versionName = "0.1.0"`.
  - `.\gradlew.bat testDebugUnitTest :app:lintRelease :app:assembleRelease --no-daemon`: `BUILD SUCCESSFUL`, **`0` lỗi `NewApi`** trong `lint-results-release.html`.
  - Đã xác minh `apksigner verify --verbose` (`v1 = true`, `v2 = true`, `CN=Yomi-Project`) và chép ra `Output\`:
    - `YomiGameModLauncher-0.1.0-arm64-v8a.apk`: `4413439` bytes (`sha256: 2d6602c7d889b3fc16cae1d8fbb721cbbafcf6995c76d20be2cd3620b04db46f`)
    - `YomiGameModLauncher-0.1.0-armeabi-v7a.apk`: `3593895` bytes (`sha256: 7ecee14c18137549bdb382874fac58044f5bbc67e9847546527f95909a31fb25`)
    - `YomiGameModLauncher-0.1.0-x86_64.apk`: `4815374` bytes (`sha256: 24e0e18f9a924ce3db24bb7025b70a92e1002bcb2ea16d937a4cb06cfa9f2c97`)
- **A7 (Kiểm thử thiết bị thật & Android 6.0 API 23)**:
  - **Galaxy Note 9 (`SM-N960N`, `281038ac31217ece`, Android 10 `arm64-v8a`)**: cài đặt & chạy đạt, Kho Extension tải catalog `v1.1.0`, cài Genshin Impact `v1.1.0` tải thật 5 tệp (`70,8 KB`) vào Kho tệp SHA-256, Menu Mods hiện `7 nhóm · 35/51 khả dụng`, Tìm mod GameBanana hiện kết quả + chip sắp xếp `Mới cập nhật / Mới nhất / Phù hợp nhất`, Giới thiệu hiện `0.1.0 (Android 10 / ABI arm64-v8a) · Publisher: Yomi-Project`. `0` `FATAL EXCEPTION` trong `logcat`. Ảnh + video (`note9_qa.mp4`) lưu tại `QA\0.1.0\android\note9\`.
  - **Emulator `OOS_Android6_API23` (Android 6.0 API 23 `x86_64`)**: cài đặt & chạy đạt, Kho Extension tải catalog qua TLS + hiện Kho tệp SHA-256 + Danh mục trực tuyến bình thường, `0` `NoSuchMethodError` / `FATAL EXCEPTION`. Ảnh + video (`api23_qa.mp4`) lưu tại `QA\0.1.0\android\api23\`.

`ANTIGRAVITY 0.1.0 ANDROID DONE`

### Phần B — Windows WebView2 + Tìm mod (`D:\A.I Project\A.I Project - Game Mode\Game Mod Launcher\`)
- **B1 (SDK `Microsoft.Web.WebView2` `1.0.4370.26`, BSD-3-Clause)**:
  - Đã tải và giải nén vào `third_party\webview2\`: `include\{WebView2.h, WebView2EnvironmentOptions.h}`, `{x86,x64,arm64}\WebView2Loader.dll`, `LICENSE.txt`, `VERSION.txt`.
- **B2 (`src\webview.cpp` mới)**:
  - Nạp động `WebView2Loader.dll` (`LoadLibraryW` + `GetProcAddress`, không link tĩnh `.lib`) để exe vẫn khởi động an toàn trên Windows 7/8.
  - Thực hiện `WebViewAvailable`, `WebViewRuntimeVersion`, `WriteModSourceInfo` (`.yomi_source.json` + `source_url.txt`), `OpenModBrowser` (cửa sổ con modeless hỗ trợ dark/light theme, `MakeRoundedInput`, nút điều hướng `<`/`>`/`⟳`/`Mở trong trình duyệt`, COM thuần không cần WRL/WIL, `ICoreWebView2_4::add_DownloadStarting` lưu `TempDir()\web\` → thanh tiến trình `DownloadBar*` → `ImportAssetMod` / `ImportPakMod` / `ImportModArchive` + chọn game nếu `g == nullptr` + `WriteModSourceInfo`), và `SelftestWebView`.
- **B3 (`src\ui_search.cpp`)**:
  - 8 nguồn web-only (`ModDB`, `AyakaMods` khi bật NSFW, `SteamWorkshop`, `GTA5Mods`, `ModTheSims`, `PlanetMinecraft`, `FlightsimTo`, `RuneForge`) và `GameBanana` khi `gameBananaId == 0` gọi `OpenModBrowser` khi `WebViewAvailable() == true`, giữ `ShellExecuteW` khi `false`. Thêm nút "Mở trong ứng dụng" trong khung chi tiết và combobox sắp xếp kết quả.
- **B4 (`src\search.cpp`)**:
  - Mở rộng `GetModDetail` hỗ trợ đầy đủ **Nexus**, **CurseForge** (+ ForgeCDN fallback), **Thunderstore**, **SpaceDock**, **ModWorkshop**; bổ sung `SearchModsSorted` hỗ trợ `Generic_LatestModified` / `Generic_Newest` / `best_match`.
- **B5 (Kiểm tra biên dịch MSVC v143)**:
  - `cl /Zs` x86 và x64 cho `src\webview.cpp src\search.cpp src\ui_search.cpp`: `exit=0` (0 lỗi, 0 cảnh báo).
  - `cl /c /std:c++17 /utf-8 /O1 /Os /MT` x86 và x64 tạo `.obj` thành công (`exit=0`).
  - `webview.cpp` đã kiểm tra thêm với `/W4 /WX` trên x86/x64/arm64 và MinGW-w64 `g++`.

`ANTIGRAVITY 0.1.0 WEBVIEW DONE`

### Lỗi QA Windows từ Claude (03/12 23:33, Portable x64 build 2) — giao Antigravity (src\webview.cpp)
- **QA #3**: sau khi Cloudflare tự xác minh và trang ModDB tải xong (tiêu đề "Mods for Games - ModDB"), thanh trạng thái cửa sổ trình duyệt vẫn ghi "Không tải được trang." → trạng thái lỗi của lần điều hướng trung gian không được xoá khi NavigationCompleted thành công / khi NavigationStarting mới.
- **QA #4**: tải `DefaultSummonerRift_16.23.2.fantome` (1,0 MB, RuneForge): log "download started" 23:31:09 → "completed/installed" 23:31:28, nhưng thanh Tải xuống đứng "0% · 0 B / 1,0 MB" suốt quá trình và không chuyển sang "Đã tải xong" → cập nhật BytesReceived (add_BytesReceivedChanged hoặc timer đọc get_BytesReceived) + kết thúc DownloadBar khi State = COMPLETED.
- Đạt: mở WebView2 cho nguồn web-only, Cloudflare tự qua, bắt DownloadStarting, cài vào AssetMods\lol, `.yomi_source.json` + `source_url.txt` đúng.

### Cập nhật 23:50 (Claude) — QA #3 #4 do Claude nhận làm (Antigravity đang bận QA APK đợt 2, KHÔNG sửa trùng)
- #3: NavigationCompleted bỏ qua WebErrorStatus OPERATION_CANCELED/CONNECTION_ABORTED (chuỗi chuyển hướng Cloudflare); thêm cờ `navFailed`, xoá lỗi cũ khi DocumentTitleChanged có tiêu đề thật; hiện mã HTTP (≥400) khi lỗi thật.
- #4: tách `FinishWebDownload()` dùng chung cho sự kiện StateChanged và `PollWebDownload()` trong WM_TIMER 250 ms (đọc BytesReceived/TotalBytes/State) → thanh tải luôn chạy và kết thúc kể cả khi Runtime không bắn sự kiện.

## Nhật ký Antigravity — đợt 2
- **Đã ghi nhận**: cập nhật 23:50 của Claude (tự nhận QA #3 #4 trên `src\webview.cpp`); Antigravity không sửa đụng `src\webview.cpp` trong đợt 2.
- **C1 (Windows, IMM v4.8.9 — `src\search.cpp`, `src\ui_search.cpp`, giữ nguyên `src\core.h`)**:
  - Sắp xếp `"Mới cập nhật"` trên GameBanana giữ `_sSort=Generic_LatestModified` (không dùng `Generic_LatestUpdated` vì API thực tế trả ít mod hơn — ví dụ 853 mod với `Generic_LatestModified` vs 459 mod với `Generic_LatestUpdated`), sắp xếp giảm dần theo thời gian sửa mới nhất.
  - Bổ sung `GbCharCategory`, `FetchGameBananaCharCategories` và `SearchModsWithCategory`: danh mục nhân vật ZZZ đọc cả nhóm (`_nCategoryCount > 0`, ví dụ `Sunbringer`) lẫn danh mục đơn (`_nCategoryCount == 0`, sắp xếp A-Z); thêm combobox bo tròn `ID_CMB_CAT` trên `ui_search.cpp`.
  - Kiểm tra biên dịch MSVC v143: `cl /nologo /Zs` và `cl /nologo /c /std:c++17 /utf-8 /O1 /Os /MT` trên cả **x86** và **x64** đều `exit=0` (0 lỗi, 0 cảnh báo).
- **C2 (Android — dữ liệu từ `ExtensionStore`, `android\app\...`)**:
  - Tạo mới `GiModFixer.kt`: đọc `data/fix_gi41.json` (`rows` `[position_vb, old_draw_vb, new_draw_vb, name]`) và `data/fix_gi72.json` (`groups[{version, rows[[old, new, name]]}]` + `remaps[{trigger, name, map[]}]`) từ `ExtensionStore`, khớp logic `Gi41` + `Gi72` + remap VertexGroup của `src\gbtools.cpp`; luôn sao lưu `.yomi.bak` (giữ bản `.yomi.bak` đầu tiên, không ghi đè) và hỗ trợ khôi phục `restoreGiBackups`.
  - Cập nhật `ModIniTools.kt` (đọc `data/hashfix.csv` từ `ExtensionStore`, sao lưu `.yomi.bak`), `GameModsScreen.kt` (giao diện chọn GI 4.1 / GI 7.2 / CSV, xem trước `dryRun`, hoàn tác `.yomi.bak`; nút `Sửa skin sau cập nhật game` chủ đích kiểm tra `mods.isEmpty()` trước khi mở hộp thoại), và `YomiUnitTest.kt` (12 test cases bao phủ GI 4.1, GI 7.2 + VG remap, backup/restore, `hashfix.csv`).
  - Rà soát tương thích Android 6.0 (API 23): 0 API Java 8/API 24+ (`putIfAbsent`, `getOrDefault`, `computeIfAbsent`, `removeIf`, `java.time`, `.repeat`).
- **C3 (Mã Kotlin riêng cho repo extension)**:
  - Đặt bản sao đồng nhất `GiModFixer.kt` và `README.md` tại `D:\A.I Project\GitHub\Yomi-Game-Mode\android\extension-src\gi\` để Claude đẩy lên `src/android` của repo `Genshin-Impact-Mod-Tool-Yomi`.
- **C4 (Build 3 APK 0.1.0, kiểm thử, ký & QA thực tế)**:
  - `.\gradlew.bat testDebugUnitTest :app:lintRelease :app:assembleRelease --no-daemon --console=plain`: `BUILD SUCCESSFUL`.
  - `YomiUnitTest`: `12/12 PASS` (`0 failures, 0 errors, 0 skipped`). `:app:lintRelease`: `NewApi = 0`.
  - 3 APK ký v1+v2 (`CN=Yomi-Project`, `apksigner verify` pass) tại `Game Mod Launcher\Output\`:
    - `YomiGameModLauncher-0.1.0-arm64-v8a.apk`: `4429820` bytes (SHA-256: `8348e3695aa9058761dd43364b389d06c6d5cba2cfed1c7961609b08f6f10293`)
    - `YomiGameModLauncher-0.1.0-armeabi-v7a.apk`: `3610276` bytes (SHA-256: `6e0983c38e65cdf41749552dab85b8a345314f7e2df07c11d461850a89e1a975`)
    - `YomiGameModLauncher-0.1.0-x86_64.apk`: `4831754` bytes (SHA-256: `83efad04cdd09d9a45ac6660c02afd4e2000f88fe6d961254ced043991739b6d`)
  - **QA thực tế đợt 2**:
    - **Galaxy Note 9** (`281038ac31217ece`, Android 10): cài đặt `arm64-v8a`, 0 `FATAL EXCEPTION` / `NoSuchMethodError` (`logcat_note9_r2.txt`), quay video `note9_r2_qa.mp4`, chụp ảnh `Menu Mods` (`Sửa & bảo trì (9)`), hộp thoại `Công cụ sửa mod (ORFix/NNFix)` (`note9_03_mod_fix_tools_dialog.png`), tìm kiếm IMM 4.8.9 `Mới cập nhật` (`note9_04_search_imm489.png`).
    - **Emulator `OOS_Android6_API23`** (Android 6.0 API 23 `x86_64`, `-no-window`): cài đặt `x86_64`, 0 `FATAL EXCEPTION` / `NoSuchMethodError` (`logcat_api23_r2.txt`), `ExtensionStore` tải gói Genshin `v1.1.0` (`Kho tệp SHA-256: 5 tệp (70.8 KB)`), tìm kiếm `Mới cập nhật` live GameBanana (`api23_04_search_imm489.png`), quay video `api23_r2_qa.mp4`.
    - Ảnh/video lưu tại `Game Mod Launcher\QA\0.1.0\android\{note9_round2,api23_round2}\`.
- **Lỗi phát hiện & đã sửa trong đợt 2**:
  - Kiểm chứng API trực tiếp phát hiện GameBanana `_sSort=Generic_LatestUpdated` bỏ sót mod (459 vs 853 mod) → chuyển sang `_sSort=Generic_LatestModified` + sắp xếp theo timestamp sửa đổi mới nhất.
  - Sửa lỗi quy trình chụp ảnh QA qua PowerShell `>` (ghi stdout nhị phân thành UTF-16LE làm hỏng PNG) sang `adb shell screencap -p /sdcard/... && adb pull`; thay ảnh chụp dialog `Sửa skin sau cập nhật game` (không mở khi `0 mod` theo thiết kế guard `mods.isEmpty()`) bằng ảnh chụp hợp lệ `note9_03_mod_fix_tools_dialog.png`.

`ANTIGRAVITY 0.1.0 ĐỢT 2 DONE`
