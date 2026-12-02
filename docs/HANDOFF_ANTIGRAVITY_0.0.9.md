# HANDOFF 0.0.9 — Google Antigravity (`/swarm`): Ứng dụng Android

Đọc trước: `AGENTS.md`, `A.I Brain - Second Brain/` (13 tệp), `docs/SPEC_0.0.9.md`, `docs/EXTENSION_GUIDE.md`, `extensions/*.json`, `src/search.cpp` (API các nguồn mod), `src/ui_game.cpp` (51 mục Menu Mods, 7 nhóm), `src/ui_settings.cpp` (cấu trúc Cài đặt).
Thư mục làm việc: `D:\A.I Project\GitHub\Yomi-Game-Mode\android\` — **chỉ sửa trong `android/`**. Append `PROGRESS_TIEN_DO.md` mỗi 5 phút (`- 01/12/2026 HH:MM — [Antigravity] ...`).

## Yêu cầu kỹ thuật
- Kotlin + Jetpack Compose (Material 3), `minSdk 23` (Android 6.0), `targetSdk 35`, `compileSdk 35`, applicationId `com.yomiproject.gamemodlauncher`, versionName `0.0.9`, versionCode `9`.
- **ABI splits**: `arm64-v8a`, `armeabi-v7a`, `x86_64` (`splits { abi { enable true; reset(); include ...; universalApk false } }`) + versionCode theo ABI. Nếu app không có mã native thì vẫn tách 3 APK (mỗi APK khai báo ABI qua thư viện native nhỏ hoặc `ndk.abiFilters` của thư viện giải nén) — tên đầu ra: `YomiGameModLauncher-0.0.9-<abi>.apk`.
- R8 `minifyEnabled true` + `shrinkResources true`; mục tiêu mỗi APK ≤ 8 MB. Khởi động nguội < 1 s trên emulator API 34.
- Ký: keystore riêng `android/keystore/yomi-release.jks` (tạo bằng keytool, CN=Yomi-Project) — **không commit**, thêm vào `.gitignore`; mật khẩu để trong `android/keystore.properties` (không commit).
- Icon ứng dụng: `https://github.com/YomiHub-Project/Yomi-Logo/blob/main/Yomi-Game%20Mode.png` (adaptive icon). Tên hiển thị "Yomi-Game Mod Launcher", Publisher Yomi-Project. Ngôn ngữ vi (mặc định) + en.

## Tính năng (tương đương bản Windows, phần áp dụng được trên Android)
1. **Kho Extension** (không nhúng sẵn): đọc `https://yomihub-project.github.io/Yomi-Website/game-mod/extensions.json` (schema giống `extensions/*.json`), cài/gỡ/bật-tắt extension, *Thêm Repo Extension* (URL tuỳ chỉnh), báo "có bản mới". Mỗi game là một extension riêng, không lẫn lộn; icon lấy từ trường `icon`.
2. **Tìm mod** (một mục riêng, chọn game theo extension đã cài): GameBanana (apiv11), Modrinth, Thunderstore, SpaceDock qua API công khai; Nexus Mods + CurseForge cần API key người dùng nhập trong Cài đặt; trang không có API (AyakaMods, GTA5-Mods, Steam Workshop, Mod The Sims, Planet Minecraft, Flightsim.to, ModWorkshop, RuneForge, ModDB) mở trong WebView trong app (người dùng vẫn có thể mở trình duyệt ngoài). Bấm mod → trang chi tiết (ảnh, mô tả, tác giả, tệp, giấy phép) lấy trực tiếp từ web. **Không vượt Cloudflare/CAPTCHA, không giả dấu vân tay**.
3. **Tải xuống**: thanh Tải xuống bo tròn 4 góc, hiện đủ tiến trình (%, tốc độ, dung lượng, tạm dừng/tiếp/huỷ), tải nền (WorkManager/ForegroundService). Khi tải xong lưu link mod + link trang tải vào thư viện.
4. **Giải nén**: zip, 7z, rar (Apache Commons Compress + junrar hoặc libarchive JNI), nhận dạng theo nội dung tệp.
5. **Thư viện mod theo game**: danh sách, tìm theo tên/nhóm/phím, bật/tắt từng mod + nút gạt Bật/Tắt tất cả, bật/tắt/xoá đã chọn, Preset (lưu/áp dụng/xoá), Playlist, Nhập mod / nhập thư mục, Làm mới, kiểm tra cập nhật mod, xuất/chia sẻ mod (để chép sang PC).
6. **Menu Mods 51 mục, 7 nhóm, cùng vị trí với Windows** (Khởi chạy 7 · Thư mục & tiện ích 7 · Công cụ 8 · Loại mod 5 · Danh sách mod 11 · Sửa & bảo trì 9 · Preset 4). Mục không chạy được trên Android (Khởi chạy + Mod, F10, Model Importer, 3Dmigoto, ReShade, Script Hook V, FPS Unlocker, MIMITools, FrameAnalysis…) vẫn hiện đúng chỗ nhưng **làm mờ + "Chỉ có trên Windows"**.
7. **Vị trí lưu mod** chọn trong Cài đặt (Storage Access Framework, mặc định thư mục riêng của app).
8. **Bật/Tắt nguồn, mod, NSFW 18+** trong *Cài đặt Extension* (mặc định tắt NSFW).
9. **Cài đặt ứng dụng** thu gọn: bấm nhóm nào mới mở nhóm đó. Nhóm *Giới thiệu ứng dụng*: Phiên bản, Kiểm tra cập nhật khi khởi động, Kiểm tra cập nhật, Dự án GitHub đã sử dụng (đọc `docs/credits.json`, có tác giả/giấy phép), Báo cáo lỗi (mở Issues), Bật ghi nhật ký, Nhật ký ứng dụng, Chia sẻ nhật ký.
10. **Cập nhật**: đọc `https://api.github.com/repos/YomiHub-Project/Yomi-Game-Mode/releases/latest`, nếu mới hơn → tải APK đúng ABI (`Build.SUPPORTED_ABIS`) → mở trình cài đặt hệ thống (FileProvider + `REQUEST_INSTALL_PACKAGES`).
11. **Nhật ký**: bắt crash (`Thread.setDefaultUncaughtExceptionHandler`), lỗi tải mod, lỗi mạng → *Nhật ký ứng dụng*.
12. Giao diện bo tròn (ô nhập, logo, ô chọn), theme sáng/tối.
13. *Hướng dẫn tạo Extension* xem được trong app (đọc `docs/EXTENSION_GUIDE.md` đóng gói vào assets).

## Build + kiểm thử
- `gradlew assembleRelease` bằng JDK của Android Studio (`D:\programs\ads\jbr`). Chép 3 APK vào `Output/` đúng tên.
- Cài và chạy trên **emulator API 23 (x86_64)** và **API 34 (x86_64)**: thử từng tính năng ở trên, chụp ảnh `Output/QA/android/NN_ten.png` (bằng `adb exec-out screencap -p`) + quay `adb shell screenrecord` (≤ 3 phút/đoạn). Nếu `adb devices` thấy thiết bị thật thì cài + thử luôn (bản arm64-v8a/armeabi-v7a).
- Ghi lỗi phát hiện + cách sửa + kết quả vào cuối tệp này (mục "Nhật ký Antigravity"), rồi ghi `ANTIGRAVITY 0.0.9 DONE`.
- Hết hạn mức: ghi ngay việc đang làm + việc còn lại vào cuối tệp này để Claude/Copilot làm tiếp.

## Nhật ký Antigravity

> **Bổ sung 22:45 (Claude):** thiết bị thật đã kết nối: Galaxy Note9 SM-N960N, adb serial `281038ac31217ece`, Android 10 (API 29), ABI arm64-v8a + armeabi-v7a. Sau khi build: `adb -s 281038ac31217ece install -r Output\YomiGameModLauncher-0.0.9-arm64-v8a.apk`, thử đủ tính năng, chụp ảnh `Output/QA/android/note9_NN_*.png`. adb: `%LOCALAPPDATA%\Android\Sdk\platform-tools\adb.exe`.
