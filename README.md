# Yomi-Game Mod Launcher

Trình quản lý mod cho Windows và Linux (Wine/Proton), và ứng dụng Android. Mỗi game sử dụng extension riêng.

Mod manager for Windows and Linux (Wine/Proton), and an Android app. Each game uses a separate extension.

> **Bản mới nhất: [v0.1.1](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.1.1)** (12/12/2026) — tải tại [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/latest). / Latest release: v0.1.1.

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

### Mới trong 0.1.1 / New in 0.1.1

- **Logo mới đủ cỡ cho mọi nền tảng** (theo bảng kích thước chuẩn): icon Windows 10 cỡ 16–256 px, Appx có scale-100…400 + targetsize (thanh tác vụ nét ở 125–200 %), ô Start 71/150/310; Android mipmap 48–192 px + adaptive; Linux 48–512 px. / New logo set for every platform.
- **Xem trước nhiều ảnh + GIF động:** bấm vào ảnh để chuyển (‹ 1 / n ›), tự bỏ texture rác (Diffuse, LightMap, NormalMap, tên hash…), ảnh `preview` luôn đứng đầu. / Multiple previews, animated GIF, junk textures filtered.
- **Sắp xếp mod:** Tên A–Z · Mới cập nhật · Phù hợp nhất · Đang bật trước (nhớ theo từng game). / Mod sorting.
- **Ít báo xung đột giả hơn** (chỉ tính section override có lệnh thật) và **kiểm tra tương thích Arknights: Endfield** (chỉ đọc) trong *Dọn & kiểm tra mod*. / Fewer false conflicts, Endfield compatibility check.
- **Kiểm tra cập nhật mod GameBanana nhanh hơn** (4 luồng, không trùng mod); **khởi động nhanh hơn** 349 → 308 ms (Portable x64). / Faster update check and start-up.
- **Android 0.1.1:** R8 thu gọn mã, tối ưu INI an toàn (giữ `.yomi.bak`), nhận diện bundle Blue Archive Unity 6 và các tính năng trên. / Android parity.
- Bảng *Dự án GitHub đã sử dụng* có bộ lọc *Không còn tồn tại*; rà soát lại 237 repo gốc và 14 repo extension ([`docs/UPSTREAM_CHECK_0.1.1.md`](docs/UPSTREAM_CHECK_0.1.1.md)).

Lưu ý / Note:
- **Smart App Control (Windows 11):** máy cài mới có bật Smart App Control sẽ chặn app vì chứng chỉ ký là tự cấp (CN=Yomi-Project). Cần tắt Smart App Control hoặc dùng bản Portable trên máy khác; cách khắc phục lâu dài là ký bằng chứng chỉ code-signing của CA được tin cậy. / Windows 11 Smart App Control blocks the self-signed build.

## Tải về / Downloads

<a id="downloads"></a>

Tất cả tệp nằm ở **[Releases → v0.1.1](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.1.1)** (các bản trước: [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases)). SHA-256: [`Output/SHA256SUMS_v0.1.1.txt`](Output/SHA256SUMS_v0.1.1.txt). / All files are on the v0.1.1 release page.

| Nền tảng / Platform | Tệp / Asset | SHA-256 |
|---|---|---|
| Windows — cài đặt (.exe) | [YomiGameModLauncher-0.1.1-Setup.exe](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/YomiGameModLauncher-0.1.1-Setup.exe) | `e14ef69af8be22a97c5e24b5a0a9cd3f04df02a98467828a02b37db379a6563e` |
| Windows — MSI x64 | [YomiGameModLauncher-0.1.1-x64.msi](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/YomiGameModLauncher-0.1.1-x64.msi) | `96c7091767da6444808121b9e2fed74529c8659776bc6f917c00654ccb23c8c7` |
| Windows — MSI x86 | [YomiGameModLauncher-0.1.1-x86.msi](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/YomiGameModLauncher-0.1.1-x86.msi) | `6841858264f7acbc33c6a3ed9f12dec86652c3ada82ec7dc65da8ba3ab33d98e` |
| Windows — MSI ARM64 | [YomiGameModLauncher-0.1.1-arm64.msi](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/YomiGameModLauncher-0.1.1-arm64.msi) | `12a0e3a7689ddd65c4f8793d92a3c695ad62764337af62347d2236de433e28c2` |
| Windows 10+ — MSIX | [YomiGameModLauncher-0.1.1.appxbundle](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/YomiGameModLauncher-0.1.1.appxbundle) | `baf1fe113aac36aea00ab69a4dd68a8b6e2e74cec4547a4fe137120a36a90781` |
| Windows — chứng chỉ (cho MSIX) | [Yomi-Project.cer](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/Yomi-Project.cer) | `ad44f201f8b81b3cb970aa4a638858d6967d32749e035c0b60ba73ec0c1a5132` |
| Windows — Portable x64 | [YomiGameModLauncher-0.1.1-Portable-x64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/YomiGameModLauncher-0.1.1-Portable-x64.zip) | `7ceb668c58f0f74f47b7560182f0c74690b685e908bf41a58961073f339fee42` |
| Windows — Portable x86 | [YomiGameModLauncher-0.1.1-Portable-x86.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/YomiGameModLauncher-0.1.1-Portable-x86.zip) | `115b060734c92617ce9f80ee85effc1344e971700cef5cb4301371faf8394b4b` |
| Windows — Portable ARM64 | [YomiGameModLauncher-0.1.1-Portable-arm64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/YomiGameModLauncher-0.1.1-Portable-arm64.zip) | `2ee2bf35779b414c823005e0d8c6ee1b270dadf3fcf7c773ad738c345feea9a4` |
| Android 6.0+ arm64-v8a | [YomiGameModLauncher-0.1.1-arm64-v8a.apk](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/YomiGameModLauncher-0.1.1-arm64-v8a.apk) | `e456044e32e0251c69c345e87ce0b0f2ee73ecccd69eb25572e098374213283c` |
| Android 6.0+ armeabi-v7a | [YomiGameModLauncher-0.1.1-armeabi-v7a.apk](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/YomiGameModLauncher-0.1.1-armeabi-v7a.apk) | `dc51f8f96e79404aad5edb376e5a24706e3991c1eed530936902e8e399d6c982` |
| Android 6.0+ x86_64 | [YomiGameModLauncher-0.1.1-x86_64.apk](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/YomiGameModLauncher-0.1.1-x86_64.apk) | `9301c8567747cdd0f429f16ea6e582356d46f25e0dc3653ac4e35d1a930bbc24` |
| Linux x86_64 (Wine/Proton) | [YomiGameModLauncher-0.1.1-Linux-x86_64.tar.gz](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.1/YomiGameModLauncher-0.1.1-Linux-x86_64.tar.gz) | `f0045596be2e543211ffeb6a6e175ebd86aaf3a2334cfae7802d229d2be26102` |

[Ghi chú phát hành / Release notes](Output/RELEASE_NOTES_v0.1.1.md) · [Website](https://yomihub-project.github.io/Yomi-Website/game-mod/)

## Bắt đầu / Getting started

<a id="getting-started"></a>

Windows x86/x64 cần Windows 7 SP1 trở lên; Windows ARM64 cần Windows 10/11. `.appxbundle` cần Windows 10 1809 trở lên. Linux x86_64 dùng Wine/Proton; xem [hướng dẫn Linux](docs/LINUX.md). Android cần Android 6.0 trở lên và APK đúng kiến trúc thiết bị.

Windows x86/x64 requires Windows 7 SP1+, ARM64 requires Windows 10/11, and `.appxbundle` requires Windows 10 1809+. Linux uses Wine/Proton. Android needs Android 6.0+ and the APK matching the device ABI.

Chọn gói phù hợp khi đã phát hành. Setup và MSI dùng cùng thư mục cài; không cài đè hai loại lên nhau. Dữ liệu bản cài nằm ở `%LOCALAPPDATA%\YomiGameModLauncher`; bản Portable dùng `Data\` cạnh chương trình.

Choose a suitable package once released. Setup and MSI use the same installation directory; do not install one over the other. Installed data lives under `%LOCALAPPDATA%\YomiGameModLauncher`; Portable uses the adjacent `Data\` directory.

## Sử dụng / Usage

<a id="usage"></a>

Chọn game và extension phù hợp, đọc cảnh báo của game, chọn đường dẫn game hoặc công cụ, rồi nhập và quản lý mod. Xem [hướng dẫn extension](docs/EXTENSION_GUIDE.md) và [hướng dẫn website](https://yomihub-project.github.io/Yomi-Website/game-mod/guide.html). Kiểm tra điều khoản và giấy phép của game, mod và công cụ trước khi sử dụng.

Select the game and extension, read its warning, choose the game or tool path, then import and manage mods. Review the terms and licenses of each game, mod and tool.

## Kiểm thử / Tests

<a id="tests"></a>

Windows: `YomiGameModLauncher.exe --selftest --exit`. Kết quả 0.1.1 (12/12/2026):

- **Windows (MSVC v143):** build cuối `COMPLETED SUCCESSFULLY`, selftest x64/x86 đạt (thêm bài kiểm tra danh sách ảnh xem trước và xung đột giả). Cài trên máy thật: Setup.exe cài im lặng → chữ ký Valid → selftest đạt → gỡ sạch; MSI x64 cài → Valid → selftest đạt → gỡ sạch; appxbundle 0.1.1.0 Status Ok, nâng cấp từ 0.1.0 giữ dữ liệu. Portable x64 (có video): 14 extension, GIMI + XXMI-Libs v1.4.6, xem trước nhiều ảnh + GIF, sắp xếp, xung đột, kiểm tra Endfield, tìm & cài mod GameBanana, kiểm tra cập nhật mod.
- **Android:** 18/18 unit test, lint không lỗi NewApi, APK ký v1+v2 hợp lệ; Galaxy Note 9 và emulator Android 6.0 (API 23) không crash.
- **Linux:** gói tar.gz; `install.sh` / `--uninstall` đạt.

Ảnh chụp và video kiểm thử (đã che thông tin cá nhân): [`tests/test app/0.1.1`](tests/test%20app/0.1.1).

Windows: run `YomiGameModLauncher.exe --selftest --exit`. Test screenshots and videos: `tests/test app/0.1.1`.

## Phát hành / Deployment

<a id="deployment"></a>

Xem [quy trình build và phát hành](A.I%20Brain%20-%20Second%20Brain/03_build_release_xay_dung_ban_phat_hanh.md). Xác minh từng asset, chữ ký, SHA-256 và khả năng cài/gỡ/nâng cấp trước khi công bố; không đưa khóa hoặc mật khẩu vào kho.

Verify every asset, signature, SHA-256 and install/uninstall/upgrade before release; never commit keys or passwords.

## Công nghệ / Built using

<a id="built-using"></a>

- Windows: C++17, Win32, MSVC, [7-Zip](https://github.com/ip7z/7zip), NSIS và WiX.
- Android: Kotlin và Jetpack Compose (từ 0.0.9).
- Linux: Wine/Proton; gói tar.gz.
- Extension, tác giả và giấy phép: [docs/EXTENSION_GUIDE.md](docs/EXTENSION_GUIDE.md), [docs/CREDITS.md](docs/CREDITS.md).

## Tác giả / Authors

<a id="authors"></a>

[YomiHub-Project](https://github.com/YomiHub-Project) — ý tưởng và quản lý dự án; Claude — điều phối và lõi; Google Antigravity — Android; GitHub Copilot — MSI, danh mục và tài liệu; ChatGPT Codex và Google Gemini — các đóng góp trước đây. Xem lịch sử Git và [ghi chú kỹ thuật](TECHNICAL_UPDATE_NOTES.md).

## Ghi nhận / Acknowledgements

<a id="acknowledgements"></a>

Cảm ơn LeagueToolkit, AnotherSymbiote, tác giả 7-Zip, các dự án Model Importer và cộng đồng mod. Danh sách tác giả, nguồn và giấy phép: [docs/CREDITS.md](docs/CREDITS.md). Tên và nhãn hiệu trò chơi thuộc chủ sở hữu tương ứng; dự án không liên kết với các nhà phát hành.

Giấy phép dự án / Project license: [GPL-3.0](LICENSE); công cụ bên thứ ba có giấy phép riêng.
