# Yomi-Game Mod Launcher 0.0.9 — dự thảo / draft

**Chưa xác minh phát hành:** nội dung, asset, chữ ký, SHA-256 và kết quả kiểm thử phải được xác nhận sau build cuối. Liên kết có thể chưa hoạt động.

**Release not verified:** content, assets, signatures, hashes and test results must be confirmed after the final build. Links may not work yet.

## Mới trong 0.0.9 / New in 0.0.9

- **Android:** ứng dụng Kotlin/Compose cho Android 6.0+ (API 23), với APK dự kiến cho arm64-v8a, armeabi-v7a và x86_64; tính năng chỉ có trên PC được đánh dấu “Chỉ có trên Windows”. / Planned Kotlin/Compose Android 6.0+ app with three ABI-specific APKs; PC-only features are marked Windows-only.
- **Windows MSI:** x64, x86 và ARM64 bên cạnh Setup, Portable và appxbundle. / MSI for x64, x86 and ARM64 alongside Setup, Portable and appxbundle.
- **The Witcher 3:** mod `modXXX` vào `mods\`, DLC `dlcXXX` vào `dlc\`; [Script Merger](https://github.com/AnotherSymbiote/WitcherScriptMerger) hỗ trợ xử lý xung đột script. / Folder mods, DLC and Script Merger support.
- **League of Legends:** [cslol-manager](https://github.com/LeagueToolkit/cslol-manager) dùng `installed\<mod>` cho mod `.fantome`. Mod skin có thể vi phạm điều khoản Riot và gây rủi ro tài khoản; người dùng tự chịu trách nhiệm. / Skin mods may violate Riot's terms and risk account penalties.
- **Danh mục FPS/Search:** [FPS](https://github.com/YomiHub-Project/Yomi-Game-Mod-FPS) và [Search](https://github.com/YomiHub-Project/Yomi-Game-Mode-Search) tách riêng. / Separate FPS and Search catalogs.
- **Công cụ theo game:** menu “Công cụ (game tương ứng)” theo `toolLinks`, cảnh báo nội dung theo `contentNote` của từng extension. / Game-specific tool links and content warnings come from extension manifests.

## Tương thích và lưu ý / Compatibility and notes

- Windows 7 SP1: x86/x64; Windows 10/11: ARM64; appxbundle: Windows 10 1809+. Linux x86_64 chạy qua Wine/Proton. / Windows 7 SP1: x86/x64; ARM64: Windows 10/11; appxbundle: Windows 10 1809+. Linux x86_64 uses Wine/Proton.
- Setup và MSI dùng cùng thư mục; không cài đè hai loại lên nhau. Dữ liệu bản cài trong `%LOCALAPPDATA%\YomiGameModLauncher`; bản Portable dùng `Data\`. / Setup and MSI share an install directory; do not install one over the other. Installed data lives under `%LOCALAPPDATA%\YomiGameModLauncher`; Portable uses `Data\`.
- MSI cho phép nâng cấp cùng phiên bản và WiX cảnh báo ICE61; build thực, ký và cài/gỡ/nâng cấp cần được xác minh trước phát hành. / MSI permits same-version upgrades and WiX reports ICE61; production build, signing and lifecycle tests remain to be verified.

## Tệp dự kiến / Planned assets

Các tên và URL sau chưa xác nhận tồn tại; SHA-256 chờ build và công bố cuối. / These names and URLs are not yet confirmed; SHA-256 values await the final build and publication.

| Tệp / Asset | SHA-256 |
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

## Kiểm thử / Testing

Chưa có kết quả kiểm thử build phát hành 0.0.9 trong bản dự thảo này. Cần xác nhận từng gói, chữ ký, hash và kiểm thử thiết bị/hệ điều hành trước công bố. / No release-build test results are recorded in this draft. Verify each package, signature, hash and target platform before publication.

## Tác giả / Credits

YomiHub-Project và các tác giả công cụ, extension, thư viện: xem [danh sách tác giả và giấy phép](../docs/CREDITS.md). / YomiHub-Project and the upstream tool, extension and library authors: see [credits and licenses](../docs/CREDITS.md).
