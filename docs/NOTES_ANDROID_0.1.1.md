## Phần Android 0.1.1 — 12/12/2026 (Antigravity)

**Người thực hiện:** Google Antigravity (`/swarm`: `w-android-core` thực hiện `A1–A4`; `w-android-qa` thực hiện `A5–A6`).

### 1. Hạng mục đã sửa / thêm

| # | Hạng mục (0.1.1) | Nội dung thực hiện | Trạng thái |
|---|---|---|---|
| A1 | Nâng phiên bản `0.1.1` & cấu hình build | `android/app/build.gradle.kts`: nâng `versionCode = 11`, `versionName = "0.1.1"`, `baseCode = 11` trong `androidComponents`, giữ nguyên `minSdk = 23`, `targetSdk = 35`, `isMinifyEnabled = true`, `isShrinkResources = true`; quét `android/app/src`: `0` chuỗi `"0.1.0"` còn sót (`SettingsScreen.kt` và `MainActivity.kt` dùng `BuildConfig.VERSION_NAME`); cập nhật `assets/catalogs/fps.json` (`"updated": "2026-12-12"`, ghi nhận `genshin-fps-unlock v3.6.0` HDR persistence) | Hoàn tất |
| A2a | Lọc ảnh texture rác & chuyển nhiều ảnh xem trước (IMM `v4.8.11`) | `Models.kt`: thêm `previewPaths` (`ModItem`) và `previewUrls` (`ModDetail`); `ModRepository.kt`: thêm `isLikelyTextureImage` (lọc `diffuse`, `normalmap`, `lightmap`, `metalmap`, `shadowramp`, `shadow_ramp`, `texcoord`, `position`, `blend`, `_ib`, `_vb`, `lut`, `.dds`), `collectPreviewPaths` (ưu tiên `preview`/`thumb`/`cover`); `SearchRepository.kt`: gom & lọc `previewUrls` (GameBanana `_aPreviewMedia._aImages`, Modrinth, Nexus, SpaceDock); `GameModsScreen.kt` & `SearchModsScreen.kt`: nút `<` / `>` kèm chỉ số (`1/N`) | Hoàn tất |
| A2b | Kiểm tra cập nhật mod GameBanana theo lô (IMM `v4.8.11`) | `ModRepository.kt`: `checkGameBananaUpdatesBatch` gom trùng theo `modId`, chạy song song giới hạn `Semaphore(4)` + `async`/`awaitAll` và cache 60 giây | Hoàn tất |
| A2c | Giảm xung đột giả 3Dmigoto, kiểm tra Endfield chỉ đọc, hash Unity 6 BA & tối ưu INI | `ModIniTools.kt`: `detectHashConflicts` bỏ qua chú thích `;`, thư mục/tệp `DISABLED`, section không có override/draw/resource thực sự; `checkEndfieldCompatibility` (chỉ đọc `.ini` + tham chiếu `.buf`/`.ib`/`.vb`/`.dds`, cảnh báo section rỗng/lỗi); `isUnity6BundleHashName` + `classifyBlueArchiveBundleHash` (hex 32 ký tự Unity 6 + CRC thập phân cũ); `optimizeModInis` (sao lưu `.yomi.bak` lần đầu, giữ BOM & CRLF/LF, cắt khoảng trắng cuối dòng, gộp >2 dòng trống); nối UI vào `Dọn & kiểm tra mod` và `Công cụ sửa mod` trong `GameModsScreen.kt` | Hoàn tất |
| A3 | Bộ icon launcher Android mới từ `Yomi-Logo/Yomi-Game Mode.png` | Cắt viền trong suốt (`500×500 → 402×402`), xuất 15 PNG cho `mipmap-{mdpi,hdpi,xhdpi,xxhdpi,xxxhdpi}`: `ic_launcher.png` & `ic_launcher_round.png` (`48/72/96/144/192 px`, bbox `91.7%–92.2%`), `ic_launcher_foreground.png` (`108/162/216/324/432 px`, bbox `59.3%–60.0%` ≤ `61%` vùng an toàn `66/108 dp`); giữ nguyên liên kết `mipmap-anydpi-v26/*.xml` | Hoàn tất |
| A4 | Unit test, Lint, ký số & xuất 3 APK `0.1.1` | Chạy `testDebugUnitTest :app:lintRelease :app:assembleRelease`, xác minh `apksigner verify --verbose --print-certs` (`v1=true, v2=true, CN=Yomi-Project`), xuất 3 APK sang `Game Mod Launcher\Output\` và `GitHub\Yomi-Game-Mode\Output\` | Hoàn tất |
| A5 | QA thực tế trên Samsung Galaxy Note 9 & Emulator Android 6.0 API 23 | Kiểm thử cài đặt + chạy lạnh + đầy đủ tính năng `0.1.1`; quay video + chụp ảnh màn hình che thanh trạng thái bằng `ffmpeg.exe`; kiểm tra ảnh sau khi che bằng `read_file`; thu logcat sạch (`0` `FATAL EXCEPTION`, `0` `NoSuchMethodError`) lưu tại `QA\0.1.1\android\` | Hoàn tất |

### 2. Lỗi phát hiện và đã sửa

| # | Lỗi phát hiện | Cách phát hiện | Cách sửa |
|---|---|---|---|
| 1 | Test `optimizeModInis` trong `YomiUnitTest.kt:714` kỳ vọng `linesRemoved == 2` nhưng với 3 dòng trống liên tiếp giữ lại 2 dòng thì chỉ xóa `1` dòng trống thừa | Chạy `:app:testDebugUnitTest` (`17/18` pass) | Sửa assertion `linesRemoved` về `1` trong `YomiUnitTest.kt:714`; chạy lại đạt `18/18 PASS` |
| 2 | Độ phân giải Note 9 ở chế độ WQHD+ (`1440×2960`) có thanh trạng thái cao `84 px` (lớn hơn `66 px` ở chế độ FHD+ `1080×2220`) | Kiểm tra `uiautomator dump` (`status_bar_container` `[0,0][1440,84]`) & `read_file` ảnh chụp | Dùng `drawbox=x=0:y=0:w=iw:h=88:color=black:t=fill` cho toàn bộ `14` ảnh + `1` video Note 9 (`1440×2960`), và `h=66` cho `6` ảnh + `1` video Emulator API 23 (`1080×1920`); kiểm tra lại bằng `read_file` xác nhận che kín hoàn toàn |
| 3 | Khi tạo mod thử nghiệm bằng PowerShell double-quoted string, biến `$swapvar` bị PowerShell mở rộng rỗng nên `[KeyOutfit]` trong `mod.ini` không chứa biến `$` | Kiểm thử UI `Mod Menu (Skin)` trên Note 9 hiện thông báo không tìm thấy phím tắt có biến `$` (hành vi từ chối của app đúng thiết kế với `[Key*]` không có `$`) | Ghi nhận đúng hành vi từ chối `[Key*]` không có biến `$` theo quy tắc "Mod Menu chỉ chứa cài đặt skin"; đồng thời `optimizeModInis`, `detectHashConflicts` và `checkEndfieldCompatibility` hoạt động chính xác trên `mod.ini` thử nghiệm |

### 3. Dòng lệnh / tệp đã sửa (`D:\A.I Project\GitHub\Yomi-Game-Mode\android\`)

**Tổng hợp thay đổi `git diff --stat -- android/`:** `24 files changed, 1420 insertions(+), 83 deletions(-)`

- `android/app/build.gradle.kts` (`+3 / -3` dòng: `versionCode = 11`, `versionName = "0.1.1"`, `baseCode = 11`)
- `android/app/src/main/assets/catalogs/fps.json` (`+2 / -2` dòng: `updated: "2026-12-12"`, ghi chú `genshin-fps-unlock v3.6.0`)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/data/Models.kt` (`+2` dòng: `previewPaths`, `previewUrls`)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/data/ModRepository.kt` (`+234 / -20` dòng: `isLikelyTextureImage`, `collectPreviewPaths`, `checkGameBananaUpdatesBatch` với `Semaphore(4)` + cache 60s)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/data/SearchRepository.kt` (`+48 / -11` dòng: thu thập & lọc `previewUrls` đa ảnh)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/core/ModIniTools.kt` (`+402 / -15` dòng: giảm xung đột giả 3Dmigoto, `checkEndfieldCompatibility` chỉ đọc, `isUnity6BundleHashName` / `classifyBlueArchiveBundleHash`, `optimizeModInis` giữ BOM/CRLF/LF + `.yomi.bak`)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/ui/screens/GameModsScreen.kt` (`+386 / -28` dòng: chuyển ảnh `<`/`>` `1/N`, nối `optimizeModInis`, khôi phục `.yomi.bak`, `checkEndfieldCompatibility`, `detectHashConflicts`)
- `android/app/src/main/java/com/yomiproject/gamemodlauncher/ui/screens/SearchModsScreen.kt` (`+42 / -4` dòng: chuyển ảnh `<`/`>` `1/N` trong chi tiết mod)
- `android/app/src/main/res/mipmap-{mdpi,hdpi,xhdpi,xxhdpi,xxxhdpi}/ic_launcher{,_round,_foreground}.png` (`15` tệp PNG cập nhật từ `Yomi-Logo/Yomi-Game Mode.png`)
- `android/app/src/test/java/com/yomiproject/gamemodlauncher/YomiUnitTest.kt` (`+301` dòng: nâng tổng số unit test lên `18` test)

**Lệnh build, ký số & kiểm thử chính đã chạy:**
```powershell
$env:JAVA_HOME = 'D:\Programs\ADS\jbr'
$env:ANDROID_HOME = "$env:LOCALAPPDATA\Android\Sdk"
.\gradlew.bat testDebugUnitTest :app:lintRelease :app:assembleRelease --no-daemon --console=plain
apksigner.bat verify --verbose --print-certs Output\YomiGameModLauncher-0.1.1-<abi>.apk
adb -s 281038ac31217ece install -r Output\YomiGameModLauncher-0.1.1-arm64-v8a.apk
emulator.exe -avd OOS_Android6_API23 -no-window -no-audio -gpu swiftshader_indirect
adb -s emulator-5554 install -r Output\YomiGameModLauncher-0.1.1-x86_64.apk
```

### 4. Công cụ đã dùng
- **Build & ngôn ngữ:** Android Studio JBR (`D:\Programs\ADS\jbr`), Gradle / AGP, Kotlin + Jetpack Compose, `minSdk 23` / `targetSdk 35`, `apksigner.bat` (`build-tools\36.0.0`).
- **Tạo tài nguyên icon:** Python + Pillow (`Yomi-Logo/Yomi-Game Mode.png`).
- **Kiểm thử & xử lý media:**
  - Thiết bị thật: Samsung Galaxy Note 9 (`281038ac31217ece`, `SM-N960N`, Android 10, `arm64-v8a`, `1440×2960`).
  - Trình giả lập: Android Emulator `OOS_Android6_API23` (`emulator-5554`, Android 6.0 API 23, `x86_64`, `1080×1920`, `-no-window -no-audio -gpu swiftshader_indirect`).
  - `adb.exe`, `uiautomator`, `ffmpeg.exe` `9.0.2` (che thanh trạng thái ảnh/video QA).
- **Điều phối:** Google Antigravity `/swarm` (`w-android-core`, `w-android-qa`).

### 5. Kết quả kiểm thử & SHA-256 3 APK

- **Unit test (`YomiUnitTest`):** `18/18 PASS` (`0 skipped, 0 failures, 0 errors`).
- **Lint (`:app:lintRelease`):** `BUILD SUCCESSFUL`, **0 errors, 55 warnings, 0 lỗi `NewApi`** (an toàn API 23+).
- **Ký số APK (`apksigner verify --verbose --print-certs`):** cả 3 APK đều `Verified`, `v1 = true`, `v2 = true`, chứng chỉ `CN=Yomi-Project, O=YomiHub-Project, C=VN` (SHA-256 `1fa8f3591ceecccd8430e94ae822a0c9942644343111a7ef6d7f8a35131351ae`).
- **QA thiết bị thật & trình giả lập (`QA\0.1.1\android\`):**
  - **Samsung Galaxy Note 9 (`281038ac31217ece`, Android 10, `arm64-v8a`):**
    - Điều hướng `v0.1.1 · Yomi-Project`, cài đặt `Arknights: Endfield` (`ef`) vào `Kho Extension` cùng `Genshin Impact` + `Honkai Impact 3rd`: `Kho tệp SHA-256` tăng tái sử dụng (`8 tệp (73,6 KB) · 1 dùng chung · Tiết kiệm 4,9 KB`), `Dọn kho (GC)` hoạt động ổn định.
    - Nhập mod thử `QA_Endfield_Test_011.zip` (gồm `mod.ini`, `preview.png`, `preview2.png`, `diffuse.png`): `isLikelyTextureImage` lọc bỏ `diffuse.png`, hiển thị chuyển ảnh `< 1/2 >` → `< 2/2 >`; `optimizeModInis` tối ưu 1 tệp, xóa 1 dòng trống thừa, tiết kiệm `8 B`, giữ `.yomi.bak`; `Kiểm tra xung đột` báo `0` xung đột giả; `★ Kiểm tra Endfield (chỉ đọc)` phát hiện chính xác thiếu tệp `mod.ini L15: missing.dds` mà không sửa tệp.
    - `Tìm mod trực tuyến` (`Mới cập nhật` IMM 4.8.11), chi tiết mod GameBanana (`Rossi Collab Lolita Skin`) chuyển nhiều ảnh `< 1/6 >` → `< 2/6 >`, `InAppModWebView` (`ModDB (Web)`), `Cài đặt → Giới thiệu ứng dụng` (`0.1.1 (Android 10 / ABI arm64-v8a) · Publisher: Yomi-Project`).
    - Bằng chứng: `14` ảnh chụp (`note9/01..13` + `11b`) và `1` video `45s` (`note9/yomi_qa_note9_011_masked.mp4`, `1,582,206` B) đã che thanh trạng thái; `logs/logcat_note9_011.txt` (`213,903` B): `0` `FATAL EXCEPTION`, `0` `NoSuchMethodError`.
  - **Emulator `OOS_Android6_API23` (Android 6.0 API 23, `x86_64`):**
    - Khởi động lạnh thành công (`2074 ms`), `Kho Extension` nạp danh mục `v1.1.0` qua TLS trên API 23; cài `HI3` cạnh `GI` xác minh khử trùng lặp (`7 tệp (73.2 KB) · 1 dùng chung · Tiết kiệm 2.5 KB`) + `Dọn kho (GC)`; `Menu Mods (7 nhóm · 35/51 khả dụng)`, `Tìm mod trực tuyến` (`Mới cập nhật`), `Danh mục trực tuyến` (`fps.json 3`, `sources.json 15`, `tools.json 3`, `importers.json 7`), `Giới thiệu ứng dụng` (`0.1.1 (Android 6.0 / ABI x86_64) · Publisher: Yomi-Project`).
    - Quay video `screenrecord` trực tiếp trên `OOS_Android6_API23` hoạt động bình thường (`api23/yomi_qa_api23_011.mp4`, `326,872` B) kèm `6` ảnh chụp (`api23/02..07`) đã che thanh trạng thái; `logs/logcat_api23_011.txt` (`13,877` B): `0` `FATAL EXCEPTION`, `0` `NoSuchMethodError`. Đã tắt emulator sạch sẽ bằng `adb -s emulator-5554 emu kill`.

**Bảng SHA-256 và dung lượng 3 tệp APK trong `Output\`:**

| Tệp APK | ABI | Dung lượng (bytes) | SHA-256 |
|---|---|---:|---|
| `YomiGameModLauncher-0.1.1-arm64-v8a.apk` | `arm64-v8a` | `4,627,962` | `e456044e32e0251c69c345e87ce0b0f2ee73ecccd69eb25572e098374213283c` |
| `YomiGameModLauncher-0.1.1-armeabi-v7a.apk` | `armeabi-v7a` | `3,808,410` | `dc51f8f96e79404aad5edb376e5a24706e3991c1eed530936902e8e399d6c982` |
| `YomiGameModLauncher-0.1.1-x86_64.apk` | `x86_64` | `5,029,895` | `9301c8567747cdd0f429f16ea6e582356d46f25e0dc3653ac4e35d1a930bbc24` |

### 6. Ngày thực hiện
- `12/12/2026` (`15:15 – 15:48 UTC+7`).
