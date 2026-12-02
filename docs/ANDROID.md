# Yomi-Game Mod Launcher — Android (0.0.9+)

> Tiếng Việt bên dưới · English follows below.

---

## Tiếng Việt

### 1. Yêu cầu môi trường build
- **JDK:** JDK của Android Studio (`D:\programs\ads\jbr`, OpenJDK 25) hoặc JDK 17+.
- **Android SDK:** `compileSdk = 35`, `targetSdk = 35`, `minSdk = 23` (Android 6.0 Marshmallow trở lên), `buildToolsVersion = "36.0.0"` (trên máy chủ dự án, thư mục `build-tools\35.0.0` bị thiếu tệp nên dùng `36.0.0`).
- **Gradle:** Gradle `9.3.1` + Android Gradle Plugin `8.13.1` + Kotlin `2.2.20` (Jetpack Compose Material 3).
- **Công cụ dòng lệnh:** `adb` và `apksigner` trong `%LOCALAPPDATA%\Android\Sdk\`.

### 2. Cấu trúc thư mục `android/`
```text
android/
├── settings.gradle.kts, build.gradle.kts, gradle.properties
├── gradle/wrapper/gradle-wrapper.properties
├── gradlew, gradlew.bat
├── .gitignore                          # loại trừ keystore/, *.jks, keystore.properties, build/
├── keystore.properties                 # KHÔNG commit (tạo cục bộ khi build release)
├── keystore/yomi-release.jks           # KHÔNG commit (chứng chỉ CN=Yomi-Project)
└── app/
    ├── build.gradle.kts                # ABI splits + R8 minify/shrink + signing
    ├── proguard-rules.pro
    └── src/
        ├── main/
        │   ├── AndroidManifest.xml
        │   ├── assets/
        │   │   ├── credits.json        # đồng bộ từ docs/credits.json
        │   │   └── EXTENSION_GUIDE.md  # đọc trực tiếp trong app
        │   ├── res/
        │   │   ├── mipmap-*/           # adaptive icon từ res/logo.png
        │   │   ├── raw/extra_roots.pem # 17 Root CA công khai cho Android 6.0–7.1
        │   │   ├── values/, values-en/, xml/file_paths.xml
        │   └── java/com/yomiproject/gamemodlauncher/
        │       ├── YomiApp.kt                  # Conscrypt TLS, Coil ImageLoader, CrashHandler
        │       ├── MainActivity.kt             # Drawer điều hướng + màn hình chính
        │       ├── core/                       # AppLogger, AppPrefs, ArchiveExtractor (zip/7z/rar/tar)
        │       ├── data/                       # ExtensionRepository, ModRepository, SearchRepository,
        │       │                               # HttpClientProvider, DownloadManager (WorkManager),
        │       │                               # UpdateChecker, CreditsRepository
        │       └── ui/                         # Theme, MenuModsCatalog (51 mục/7 nhóm), DownloadBar,
        │                                       # GameModsScreen, ExtensionStoreScreen,
        │                                       # SearchModsScreen (+ WebView), SettingsScreen
        └── test/java/.../YomiUnitTest.kt       # 5 unit test (51 mục, zip-slip, catalog, ABI)
```

### 3. Tách ABI & đặt tên APK
`app/build.gradle.kts` bật `splits.abi` với 3 kiến trúc riêng biệt (`isUniversalApk = false`), cộng thêm phần bù `versionCode`:
- `armeabi-v7a`: `versionCode = 1009` → `YomiGameModLauncher-0.0.9-armeabi-v7a.apk`
- `arm64-v8a`: `versionCode = 3009` → `YomiGameModLauncher-0.0.9-arm64-v8a.apk`
- `x86_64`: `versionCode = 4009` → `YomiGameModLauncher-0.0.9-x86_64.apk`

Thư viện `org.conscrypt:conscrypt-android:2.5.2` cung cấp TLS hiện đại cho Android 6.0 và mang sẵn thư viện `.so` cho từng ABI.

### 4. Ký số (Keystore — KHÔNG commit)
Tệp keystore và mật khẩu bị chặn bởi `android/.gitignore` và không bao giờ được đẩy lên GitHub. Để build bản Release mới trên máy khác, tạo `android/keystore/yomi-release.jks` bằng `keytool` (`CN=Yomi-Project`) và tạo tệp `android/keystore.properties` theo mẫu:
```properties
storeFile=keystore/yomi-release.jks
storePassword=<mat_khau_keystore>
keyAlias=yomi-release
keyPassword=<mat_khau_key>
```

### 5. Cách build & kiểm thử
```powershell
$env:JAVA_HOME = "D:\programs\ads\jbr"
$env:ANDROID_HOME = "$env:LOCALAPPDATA\Android\Sdk"
cd "D:\A.I Project\GitHub\Yomi-Game-Mode\android"
.\gradlew.bat testReleaseUnitTest assembleRelease --no-daemon
```
Đầu ra nằm ở `android\app\build\outputs\apk\release\`, chép 3 tệp APK vào `Output\`. Kiểm tra chữ ký:
```powershell
& "$env:LOCALAPPDATA\Android\Sdk\build-tools\36.0.0\apksigner.bat" verify --print-certs Output\YomiGameModLauncher-0.0.9-arm64-v8a.apk
```
Cài qua ADB trên thiết bị thật hoặc Emulator:
```powershell
adb -s <serial> install -r Output\YomiGameModLauncher-0.0.9-arm64-v8a.apk   # điện thoại ARM64
adb -s <serial> install -r Output\YomiGameModLauncher-0.0.9-x86_64.apk      # emulator x86_64 (API 23 / 34)
```

### 6. Tính năng & Giới hạn trên Android
- **Hỗ trợ đầy đủ:** Kho Extension từ `Yomi-Website` (không nhúng sẵn, cài/gỡ/bật-tắt, *Thêm Repo Extension*, báo bản mới), Tìm mod 15 nguồn (API: GameBanana, Modrinth, Thunderstore, SpaceDock, ModWorkshop, Nexus Mods, CurseForge; WebView trong app cho nguồn web-only; không vượt Cloudflare/CAPTCHA), thanh Tải xuống bo tròn 4 góc chạy nền (tạm dừng/tiếp/huỷ, lưu `source_url.txt` + `.yomi_source.json`), giải nén `.zip`/`.7z`/`.rar`/`.tar.gz` (chống zip-slip), quản lý thư viện mod tách biệt từng game, Preset, Playlist, xuất `.zip` để chép sang PC, vị trí lưu SAF, NSFW 18+ (mặc định tắt), Cài đặt thu gọn + Giới thiệu 8 mục (`credits.json`, Nhật ký, Tự cập nhật APK theo ABI), Hướng dẫn tạo Extension trong app, giao diện Sáng/Tối/Hệ thống + Việt/Anh.
- **Giới hạn (chỉ có trên Windows):** Trong Menu Mods 51 mục / 7 nhóm, các tính năng phụ thuộc hệ điều hành hoặc phần mềm PC (*Khởi chạy + Mod*, *Chạy không mod*, *Cài/Cập nhật Model Importer*, *Nạp lại mod F10*, *3Dmigoto*, *ReShade*, *Script Hook V*, *MIMITools*, *FrameAnalysis*, *FPS Unlocker*, *Sửa skin/hash/ModFix PC*) vẫn hiển thị đúng vị trí nhưng được **làm mờ và ghi rõ `"Chỉ có trên Windows"`**.

---

## English

### 1. Build Prerequisites
- **JDK:** Android Studio bundled JBR (`D:\programs\ads\jbr`) or JDK 17+.
- **Android SDK:** `compileSdk = 35`, `targetSdk = 35`, `minSdk = 23` (Android 6.0+), `buildToolsVersion = "36.0.0"`.
- **Toolchain:** Gradle `9.3.1`, AGP `8.13.1`, Kotlin `2.2.20`, Jetpack Compose (Material 3).

### 2. ABI Splits & Signing
`android/app/build.gradle.kts` enables per-ABI splits (`armeabi-v7a`, `arm64-v8a`, `x86_64`; `isUniversalApk = false`) with R8 minification & resource shrinking (`<= 5 MB` per APK).
- Release signing reads `android/keystore.properties` (pointing to `android/keystore/yomi-release.jks`, `CN=Yomi-Project`). Both files are gitignored and must **never** be committed.

### 3. Build & Test Commands
```powershell
$env:JAVA_HOME = "D:\programs\ads\jbr"
$env:ANDROID_HOME = "$env:LOCALAPPDATA\Android\Sdk"
cd android
.\gradlew.bat testReleaseUnitTest assembleRelease --no-daemon
```
Install on device/emulator via `adb install -r Output\YomiGameModLauncher-0.0.9-<abi>.apk`. Tested on **Galaxy Note9 (`SM_N960N`, Android 10 `arm64-v8a`)**, **Android 14 Emulator (API 34 `x86_64`)**, and **Android 6.0 Emulator (API 23 `x86_64`, using Conscrypt + bundled public Root CAs in `res/raw/extra_roots.pem`)**.

### 4. Feature Scope & Windows-Only Limitations
Android implements the full extension store, 15-source mod search (API + in-app WebView), background 4-corner rounded download bar, `.zip`/`.7z`/`.rar`/`.tar.gz` extraction, per-game mod library, presets/playlists, `.zip` export for PC transfer, SAF storage picker, NSFW 18+ gating (default off), accordion settings, 8-item About section (Credits, crash/app logs, self-update APK), and in-app Extension Guide. All PC-exclusive slots in the 51-item / 7-group Menu Mods layout remain in their exact positions, dimmed and labeled `"Windows only"`.
