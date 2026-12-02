# Yomi-Game Mod Launcher

Trình quản lý mod cho Windows và Linux (Wine/Proton), và ứng dụng Android (từ 0.0.9). Mỗi game sử dụng extension riêng.

Mod manager for Windows and Linux (Wine/Proton), and an Android app (since 0.0.9). Each game uses a separate extension.

> **Bản mới nhất: [v0.0.9](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.9)** (02/12/2026) — tải tại [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/latest). / Latest release: v0.0.9.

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

- **Android:** ứng dụng Kotlin/Compose cho Android 6.0 (API 23) trở lên, có ba APK arm64-v8a, armeabi-v7a và x86_64. Các chức năng chỉ có trên PC được đánh dấu “Chỉ có trên Windows”. / Kotlin/Compose app for Android 6.0+ with three ABI-specific APKs; PC-only functions are marked Windows-only.
- **MSI:** gói x86, x64, ARM64 bổ sung cho Setup, Portable và MSIX. Windows 7 SP1 chỉ hỗ trợ x86/x64; ARM64 cần Windows 10/11. / MSI packages add x86, x64 and ARM64 choices. Windows 7 SP1 supports x86/x64 only; ARM64 requires Windows 10/11.
- **The Witcher 3:** thư mục `modXXX` trong `mods\`, `dlcXXX` trong `dlc\`; công cụ [Script Merger](https://github.com/AnotherSymbiote/WitcherScriptMerger) hỗ trợ xử lý xung đột script. / Folder mods, DLC and Script Merger support.
- **League of Legends:** công cụ [cslol-manager](https://github.com/LeagueToolkit/cslol-manager), mod `.fantome` trong `installed\<mod>`. Mod skin có thể vi phạm điều khoản Riot và gây rủi ro tài khoản; người dùng tự chịu trách nhiệm. / Skin mods may violate Riot's terms and risk account penalties.
- **Danh mục FPS và Search:** [Yomi-Game-Mod-FPS](https://github.com/YomiHub-Project/Yomi-Game-Mod-FPS) và [Yomi-Game-Mode-Search](https://github.com/YomiHub-Project/Yomi-Game-Mode-Search). / FPS and search catalogs are maintained separately.
- **Công cụ gốc:** Công cụ sửa mod → *Công cụ gốc (chạy trong thư mục mod)* tải tệp chạy của tác giả từ [Yomi-Game-Mod-Fix](https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix) (`tools.json`), kiểm tra SHA-256, sao lưu mod rồi chạy. / Original mod-fix tools with SHA-256 check and backup.
- **Công cụ theo game:** menu “Công cụ (game tương ứng)” lấy liên kết từ `toolLinks`; cảnh báo nội dung theo `contentNote` của từng extension. / Game-specific tools use extension `toolLinks`; per-game content warnings use `contentNote`.

Lưu ý / Note:
- **Smart App Control (Windows 11):** máy cài mới có bật Smart App Control sẽ chặn app vì chứng chỉ ký là tự cấp (CN=Yomi-Project). Cần tắt Smart App Control hoặc dùng bản Portable trên máy khác; cách khắc phục lâu dài là ký bằng chứng chỉ code-signing của CA được tin cậy. / Windows 11 Smart App Control blocks the self-signed build.

## Tải về / Downloads

<a id="downloads"></a>

Tất cả tệp nằm ở **[Releases → v0.0.9](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.9)** (các bản trước: [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases)). SHA-256: [`Output/SHA256SUMS_v0.0.9.txt`](Output/SHA256SUMS_v0.0.9.txt). / All files are on the v0.0.9 release page.

| Tệp / Asset | SHA-256 |
|---|---|
| [YomiGameModLauncher-0.0.9-arm64-v8a.apk](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-arm64-v8a.apk) | `9c9c39cb54397e543f1782e448f661fa13cc43da84a450e73105625b166cf800` |
| [YomiGameModLauncher-0.0.9-armeabi-v7a.apk](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-armeabi-v7a.apk) | `7375d8a01356bb46a00826cb6c7af9c9ddc2dd761086278a8a2cccd81cc78714` |
| [YomiGameModLauncher-0.0.9-x86_64.apk](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-x86_64.apk) | `534217874c0677de49a9667ebf2c9213193771132a8066e01d5c7aaccaa0c8ff` |
| [YomiGameModLauncher-0.0.9-Setup.exe](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-Setup.exe) | `fbc141eeb5812fb653d6999b65332755db8580aae852df17141711c373d53480` |
| [YomiGameModLauncher-0.0.9-x64.msi](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-x64.msi) | `0069b5c86b4e485d9dae29216e4837d8c91316dcab024025ea105bb5c7292c98` |
| [YomiGameModLauncher-0.0.9-x86.msi](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-x86.msi) | `1e58d2b29d0b993a9dc25b0ebcf2b8692c24dc9cff61f78a88bfcb245a3ef196` |
| [YomiGameModLauncher-0.0.9-arm64.msi](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-arm64.msi) | `3a55dd69138f46d919fc8fcea21b3bfb2f8125b01e390ab7f20b00f64c5744da` |
| [YomiGameModLauncher-0.0.9-Portable-x64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-Portable-x64.zip) | `657605774921056a24d83d36ebf3958789e2e1a1cb7522d1d3e2145d1a55416f` |
| [YomiGameModLauncher-0.0.9-Portable-x86.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-Portable-x86.zip) | `bbfe5195ec0668e5163e4a7a3be54841100ef9f23e372087395dca75b62b4a77` |
| [YomiGameModLauncher-0.0.9-Portable-arm64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-Portable-arm64.zip) | `38c977edb95f8246cd422887e99d39629bc2130fb0980f32bea6bbb4fdd2e267` |
| [YomiGameModLauncher-0.0.9.appxbundle](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9.appxbundle) | `02307c275f39f4357ffff3b68b100dcc243489450d0b4080508e06f0a5fcb3a1` |
| [YomiGameModLauncher-0.0.9-x86_64.AppImage](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-x86_64.AppImage) | `1402f0d71151bbdefd179423925098ad03ce37d5a4307e98e7cfe3e77b2c2c88` |
| [YomiGameModLauncher-0.0.9-Linux-x86_64.tar.gz](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/YomiGameModLauncher-0.0.9-Linux-x86_64.tar.gz) | `43f9b98bdb4b474d3361b5e57fc7c62ff65c718655b0bcfcaf0ffa97ddde723c` |
| [Yomi-Project.cer](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.9/Yomi-Project.cer) | `ad44f201f8b81b3cb970aa4a638858d6967d32749e035c0b60ba73ec0c1a5132` |

[Ghi chú phát hành / Release notes](Output/RELEASE_NOTES_v0.0.9.md) · [Website](https://yomihub-project.github.io/Yomi-Website/game-mod/)

## Bắt đầu / Getting started

<a id="getting-started"></a>

Windows x86/x64 cần Windows 7 SP1 trở lên; Windows ARM64 cần Windows 10/11. `.appxbundle` cần Windows 10 1809 trở lên. Linux x86_64 dùng Wine/Proton; xem [hướng dẫn Linux](docs/LINUX.md). Android cần Android 6.0 trở lên và APK đúng kiến trúc thiết bị.

Windows x86/x64 requires Windows 7 SP1+, ARM64 requires Windows 10/11, and `.appxbundle` requires Windows 10 1809+. Linux uses Wine/Proton. Android is planned for Android 6.0+ with the matching ABI.

Chọn gói phù hợp khi đã phát hành. Setup và MSI dùng cùng thư mục cài; không cài đè hai loại lên nhau. Dữ liệu bản cài nằm ở `%LOCALAPPDATA%\YomiGameModLauncher`; bản Portable dùng `Data\` cạnh chương trình.

Choose a suitable package once released. Setup and MSI use the same installation directory; do not install one over the other. Installed data lives under `%LOCALAPPDATA%\YomiGameModLauncher`; Portable uses the adjacent `Data\` directory.

## Sử dụng / Usage

<a id="usage"></a>

Chọn game và extension phù hợp, đọc cảnh báo của game, chọn đường dẫn game hoặc công cụ, rồi nhập và quản lý mod. Xem [hướng dẫn extension](docs/EXTENSION_GUIDE.md) và [hướng dẫn website](https://yomihub-project.github.io/Yomi-Website/game-mod/guide.html). Kiểm tra điều khoản và giấy phép của game, mod và công cụ trước khi sử dụng.

Select the game and extension, read its warning, choose the game or tool path, then import and manage mods. Review the terms and licenses of each game, mod and tool.

## Kiểm thử / Tests

<a id="tests"></a>

Windows: `YomiGameModLauncher.exe --selftest --exit`. Kết quả 0.0.9 (02/12/2026):

- **Windows (build 6, MSVC v143):** selftest x64/x86 đạt (exit 0); 12 tệp Windows/Linux ký CN=Yomi-Project. Cài trên máy thật: MSI x64 cài/chạy/gỡ (giữ `Data\`), Setup.exe nâng 0.0.8 → 0.0.9, Setup đè lên MSI bị chặn (exit 2), MSI đè lên Setup bị chặn (1603), appxbundle 0.0.9 cài OK, chữ ký Valid. Windows Sandbox: MSI cài/gỡ/lối tắt/Publisher đạt.
- **Công cụ gốc (Yomi-Game-Mod-Fix):** Genshin → Công cụ sửa mod → GamingFix: tải danh mục online (3 công cụ), tải 57,9 MB từ Release, SHA-256 khớp, sao lưu mod, chạy trong thư mục mod, `.ini` sửa đúng.
- **Android:** cài và mở trên Galaxy Note 9 (Android 10, arm64) và emulator Android 6.0 (API 23, x86_64), không crash; ký v1 + v2/v3; lint không còn lỗi.
- **Linux:** tar.gz + AppImage đóng gói đúng cấu trúc (appimagetool); chưa chạy thử qua Wine trong lượt này.

Ảnh chụp và video kiểm thử (đã che thông tin đăng nhập): [`tests/test app/0.0.9`](tests/test%20app/0.0.9).

Windows: run `YomiGameModLauncher.exe --selftest --exit`. Test screenshots and videos: `tests/test app/0.0.9`.

## Phát hành / Deployment

<a id="deployment"></a>

Xem [quy trình build và phát hành](A.I%20Brain%20-%20Second%20Brain/03_build_release_xay_dung_ban_phat_hanh.md). Xác minh từng asset, chữ ký, SHA-256 và khả năng cài/gỡ/nâng cấp trước khi công bố; không đưa khóa hoặc mật khẩu vào kho.

Verify every asset, signature, SHA-256 and install/uninstall/upgrade before release; never commit keys or passwords.

## Công nghệ / Built using

<a id="built-using"></a>

- Windows: C++17, Win32, MSVC, [7-Zip](https://github.com/ip7z/7zip), NSIS và WiX.
- Android: Kotlin và Jetpack Compose (từ 0.0.9).
- Linux: Wine/Proton; các gói AppImage và tar.gz.
- Extension, tác giả và giấy phép: [docs/EXTENSION_GUIDE.md](docs/EXTENSION_GUIDE.md), [docs/CREDITS.md](docs/CREDITS.md).

## Tác giả / Authors

<a id="authors"></a>

[YomiHub-Project](https://github.com/YomiHub-Project) — ý tưởng và quản lý dự án; Claude — điều phối và lõi; Google Antigravity — Android; GitHub Copilot — MSI, danh mục và tài liệu; ChatGPT Codex và Google Gemini — các đóng góp trước đây. Xem lịch sử Git và [ghi chú kỹ thuật](TECHNICAL_UPDATE_NOTES.md).

## Ghi nhận / Acknowledgements

<a id="acknowledgements"></a>

Cảm ơn LeagueToolkit, AnotherSymbiote, tác giả 7-Zip, các dự án Model Importer và cộng đồng mod. Danh sách tác giả, nguồn và giấy phép: [docs/CREDITS.md](docs/CREDITS.md). Tên và nhãn hiệu trò chơi thuộc chủ sở hữu tương ứng; dự án không liên kết với các nhà phát hành.

Giấy phép dự án / Project license: [GPL-3.0](LICENSE); công cụ bên thứ ba có giấy phép riêng.
