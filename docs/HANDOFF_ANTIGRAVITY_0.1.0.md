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
(ghi tại đây)

## Nhật ký Antigravity
