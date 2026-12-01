# Yomi-Game Mod Launcher

Trình quản lý mod cho Windows và Linux (Wine/Proton), với ứng dụng Android dự kiến trong 0.0.9. Mỗi game sử dụng extension riêng.

Mod manager for Windows and Linux (Wine/Proton), with a planned Android app in 0.0.9. Each game uses a separate extension.

> **0.0.9 đang chuẩn bị phát hành / 0.0.9 release pending:** Các liên kết và SHA-256 dưới đây là dự kiến, chưa xác minh asset phát hành. / The links and hashes below are placeholders; release assets have not been verified.

## Mục lục / Contents

- [Giới thiệu / About](#about)
- [Tải về / Downloads](#downloads)
- [Bắt đầu / Getting started](#getting-started)
- [Sử dụng / Usage](#usage)
- [Kiểm thử / Tests](#tests)
- [Phát hành / Deployment](#deployment)
- [Công nghệ / Built using](#built-using)
- [Tác giả / Authors](#authors)
- [Ghi nhận / Acknowledgements](#acknowledgements)

## Giới thiệu / About

<a id="about"></a>

### Mới trong 0.0.9 / New in 0.0.9

- **Android:** ứng dụng Kotlin/Compose cho Android 6.0 (API 23) trở lên, dự kiến có ba APK arm64-v8a, armeabi-v7a và x86_64. Các chức năng chỉ có trên PC được đánh dấu “Chỉ có trên Windows”. / Planned Kotlin/Compose app for Android 6.0+ with three ABI-specific APKs; PC-only functions are marked Windows-only.
- **MSI:** gói x86, x64, ARM64 bổ sung cho Setup, Portable và MSIX. Windows 7 SP1 chỉ hỗ trợ x86/x64; ARM64 cần Windows 10/11. / MSI packages add x86, x64 and ARM64 choices. Windows 7 SP1 supports x86/x64 only; ARM64 requires Windows 10/11.
- **The Witcher 3:** thư mục `modXXX` trong `mods\`, `dlcXXX` trong `dlc\`; công cụ [Script Merger](https://github.com/AnotherSymbiote/WitcherScriptMerger) hỗ trợ xử lý xung đột script. / Folder mods, DLC and Script Merger support.
- **League of Legends:** công cụ [cslol-manager](https://github.com/LeagueToolkit/cslol-manager), mod `.fantome` trong `installed\<mod>`. Mod skin có thể vi phạm điều khoản Riot và gây rủi ro tài khoản; người dùng tự chịu trách nhiệm. / Skin mods may violate Riot's terms and risk account penalties.
- **Danh mục FPS và Search:** [Yomi-Game-Mod-FPS](https://github.com/YomiHub-Project/Yomi-Game-Mod-FPS) và [Yomi-Game-Mode-Search](https://github.com/YomiHub-Project/Yomi-Game-Mode-Search). / FPS and search catalogs are maintained separately.
- **Công cụ theo game:** menu “Công cụ (game tương ứng)” lấy liên kết từ `toolLinks`; cảnh báo nội dung theo `contentNote` của từng extension. / Game-specific tools use extension `toolLinks`; per-game content warnings use `contentNote`.

Các tính năng 0.0.9 và tương thích thực tế cần được xác nhận bằng build và kiểm thử cuối. / Final builds and testing must confirm 0.0.9 features and compatibility.

## Tải về / Downloads

<a id="downloads"></a>

Tên và liên kết dự kiến cho `v0.0.9`; chưa khẳng định các tệp đã có. Kiểm tra [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases) trước khi tải. / Planned names and links, not a claim that assets are available. Check Releases before downloading.

| Tệp dự kiến / Planned asset | SHA-256 |
|---|---|
| [YomiGameModLauncher-0.0.9-arm64-v8a.apk](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-arm64-v8a.apk) | (cập nhật khi phát hành) |
| [YomiGameModLauncher-0.0.9-armeabi-v7a.apk](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-armeabi-v7a.apk) | (cập nhật khi phát hành) |
| [YomiGameModLauncher-0.0.9-x86_64.apk](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-x86_64.apk) | (cập nhật khi phát hành) |
| [YomiGameModLauncher-0.0.9-Setup.exe](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-Setup.exe) | (cập nhật khi phát hành) |
| [YomiGameModLauncher-0.0.9-x64.msi](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-x64.msi) | (cập nhật khi phát hành) |
| [YomiGameModLauncher-0.0.9-x86.msi](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-x86.msi) | (cập nhật khi phát hành) |
| [YomiGameModLauncher-0.0.9-arm64.msi](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-arm64.msi) | (cập nhật khi phát hành) |
| [YomiGameModLauncher-0.0.9-Portable-x64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-Portable-x64.zip) | (cập nhật khi phát hành) |
| [YomiGameModLauncher-0.0.9-Portable-x86.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-Portable-x86.zip) | (cập nhật khi phát hành) |
| [YomiGameModLauncher-0.0.9-Portable-arm64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-Portable-arm64.zip) | (cập nhật khi phát hành) |
| [YomiGameModLauncher-0.0.9.appxbundle](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9.appxbundle) | (cập nhật khi phát hành) |
| [YomiGameModLauncher-0.0.9-x86_64.AppImage](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-x86_64.AppImage) | (cập nhật khi phát hành) |
| [YomiGameModLauncher-0.0.9-Linux-x86_64.tar.gz](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-Linux-x86_64.tar.gz) | (cập nhật khi phát hành) |
| [Yomi-Project.cer](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/Yomi-Project.cer) | (cập nhật khi phát hành) |

[Ghi chú phát hành / Release notes](Output/RELEASE_NOTES_v0.0.9.md) · [Website](https://yomihub-project.github.io/Yomi-Website/game-mod/)

## Bắt đầu / Getting started

<a id="getting-started"></a>

Windows x86/x64 cần Windows 7 SP1 trở lên; Windows ARM64 cần Windows 10/11. `.appxbundle` cần Windows 10 1809 trở lên. Linux x86_64 dùng Wine/Proton; xem [hướng dẫn Linux](docs/LINUX.md). Android dự kiến cần Android 6.0 trở lên và APK đúng kiến trúc thiết bị.

Windows x86/x64 requires Windows 7 SP1+, ARM64 requires Windows 10/11, and `.appxbundle` requires Windows 10 1809+. Linux uses Wine/Proton. Android is planned for Android 6.0+ with the matching ABI.

Chọn gói phù hợp khi đã phát hành. Setup và MSI dùng cùng thư mục cài; không cài đè hai loại lên nhau. Dữ liệu bản cài nằm ở `%LOCALAPPDATA%\YomiGameModLauncher`; bản Portable dùng `Data\` cạnh chương trình.

Choose a suitable package once released. Setup and MSI use the same installation directory; do not install one over the other. Installed data lives under `%LOCALAPPDATA%\YomiGameModLauncher`; Portable uses the adjacent `Data\` directory.

## Sử dụng / Usage

<a id="usage"></a>

Chọn game và extension phù hợp, đọc cảnh báo của game, chọn đường dẫn game hoặc công cụ, rồi nhập và quản lý mod. Xem [hướng dẫn extension](docs/EXTENSION_GUIDE.md) và [hướng dẫn website](https://yomihub-project.github.io/Yomi-Website/game-mod/guide.html). Kiểm tra điều khoản và giấy phép của game, mod và công cụ trước khi sử dụng.

Select the game and extension, read its warning, choose the game or tool path, then import and manage mods. Review the terms and licenses of each game, mod and tool.

## Kiểm thử / Tests

<a id="tests"></a>

Windows: `YomiGameModLauncher.exe --selftest --exit`. Kết quả kiểm thử và SHA-256 của build 0.0.9 phải được cập nhật sau build cuối; không suy ra thành công từ tài liệu này.

Windows: run `YomiGameModLauncher.exe --selftest --exit`. Final 0.0.9 test results and hashes must be recorded after the release build.

## Phát hành / Deployment

<a id="deployment"></a>

Xem [quy trình build và phát hành](A.I%20Brain%20-%20Second%20Brain/03_build_release_xay_dung_ban_phat_hanh.md). Xác minh từng asset, chữ ký, SHA-256 và khả năng cài/gỡ/nâng cấp trước khi công bố; không đưa khóa hoặc mật khẩu vào kho.

Verify every asset, signature, SHA-256 and install/uninstall/upgrade before release; never commit keys or passwords.

## Công nghệ / Built using

<a id="built-using"></a>

- Windows: C++17, Win32, MSVC, [7-Zip](https://github.com/ip7z/7zip), NSIS và WiX.
- Android: Kotlin và Jetpack Compose (0.0.9 dự kiến).
- Linux: Wine/Proton; các gói AppImage và tar.gz.
- Extension, tác giả và giấy phép: [docs/EXTENSION_GUIDE.md](docs/EXTENSION_GUIDE.md), [docs/CREDITS.md](docs/CREDITS.md).

## Tác giả / Authors

<a id="authors"></a>

[YomiHub-Project](https://github.com/YomiHub-Project) — ý tưởng và quản lý dự án; Claude — điều phối và lõi; Google Antigravity — Android; GitHub Copilot — MSI, danh mục và tài liệu; ChatGPT Codex và Google Gemini — các đóng góp trước đây. Xem lịch sử Git và [ghi chú kỹ thuật](TECHNICAL_UPDATE_NOTES.md).

## Ghi nhận / Acknowledgements

<a id="acknowledgements"></a>

Cảm ơn LeagueToolkit, AnotherSymbiote, tác giả 7-Zip, các dự án Model Importer và cộng đồng mod. Danh sách tác giả, nguồn và giấy phép: [docs/CREDITS.md](docs/CREDITS.md). Tên và nhãn hiệu trò chơi thuộc chủ sở hữu tương ứng; dự án không liên kết với các nhà phát hành.

Giấy phép dự án / Project license: [GPL-3.0](LICENSE); công cụ bên thứ ba có giấy phép riêng.
