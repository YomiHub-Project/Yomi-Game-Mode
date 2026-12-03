# Yomi-Game Mod Launcher

Trình quản lý mod cho Windows và Linux (Wine/Proton), và ứng dụng Android. Mỗi game sử dụng extension riêng.

Mod manager for Windows and Linux (Wine/Proton), and an Android app. Each game uses a separate extension.

> **Bản mới nhất: [v0.1.0](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.1.0)** (04/12/2026) — tải tại [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/latest). / Latest release: v0.1.0.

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

### Mới trong 0.1.0 / New in 0.1.0

- **Extension = dữ liệu + mã trong từng repo `*-Mod-Tool-Yomi` (bản 1.1.0):** bảng nhân vật (`hashdb.tsv`), bảng sửa hash, bảng sửa mod Genshin 4.1/7.2, Menu Mods 51 mục; mã riêng của Genshin nằm trong repo extension và được lấy về lúc build theo commit + SHA-256. / Extensions now carry data files and game-specific code in their own repos.
- **Chống trùng lặp khi tải:** kho nội dung theo SHA-256 — tệp đã có không tải lại, cập nhật chỉ tải tệp thay đổi, gỡ extension tự dọn tệp không còn dùng (14 extension: 28 tệp → 15 đối tượng). Cài đặt → Extension hiển thị thống kê kho. / SHA-256 content store, no duplicate downloads.
- **Trình duyệt trong app (WebView2, Windows 10+):** ModDB, AyakaMods, Steam Workshop, GTA5-Mods, ModTheSims, Planet Minecraft, Flightsim.to, RuneForge mở ngay trong app; mod tải về được tự cài vào đúng game và lưu link nguồn (`.yomi_source.json`). Windows 7/8 vẫn mở trình duyệt ngoài. / In-app browser with one-click install.
- **FPS cho đủ 14 game:** bộ mở khoá tích hợp (Genshin/HSR/HI3), tuỳ chọn trong game (10 game), Endfield không hỗ trợ (anti-cheat ACE). / FPS status for all 14 games.
- **Android:** kho extension SHA-256, Menu Mods đầy đủ, công cụ sửa mod Genshin 4.1/7.2, giải nén .tar.xz/.tar.bz2/tệp chia phần, sắp xếp/lọc kiểu Integrated Mod Manager. / Android parity improvements.
- **Rà soát 237 repo gốc** và ghi công 253 dự án ([`docs/CREDITS.md`](docs/CREDITS.md)); danh sách nhân vật sắp xếp A–Z; bảng nhân vật dùng được khi không có mạng.

Lưu ý / Note:
- **Smart App Control (Windows 11):** máy cài mới có bật Smart App Control sẽ chặn app vì chứng chỉ ký là tự cấp (CN=Yomi-Project). Cần tắt Smart App Control hoặc dùng bản Portable trên máy khác; cách khắc phục lâu dài là ký bằng chứng chỉ code-signing của CA được tin cậy. / Windows 11 Smart App Control blocks the self-signed build.

## Tải về / Downloads

<a id="downloads"></a>

Tất cả tệp nằm ở **[Releases → v0.1.0](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.1.0)** (các bản trước: [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases)). SHA-256: [`Output/SHA256SUMS_v0.1.0.txt`](Output/SHA256SUMS_v0.1.0.txt). / All files are on the v0.1.0 release page.

| Tệp / Asset | SHA-256 |
|---|---|
| [YomiGameModLauncher-0.1.0-Linux-x86_64.tar.gz](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.0/YomiGameModLauncher-0.1.0-Linux-x86_64.tar.gz) | `3e69fed395ed553c48734d060fdba227ef6a70b6c7cae08a979fd4841393c639` |
| [YomiGameModLauncher-0.1.0-Portable-arm64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.0/YomiGameModLauncher-0.1.0-Portable-arm64.zip) | `54addddb219d322a9522f0620a9623b9d7a1a853aebf7e9d868449782678a6f8` |
| [YomiGameModLauncher-0.1.0-Portable-x64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.0/YomiGameModLauncher-0.1.0-Portable-x64.zip) | `3afc007f0e76346e654e43a3969b49933fa8544b3a76427ec44336d7ab1e26bd` |
| [YomiGameModLauncher-0.1.0-Portable-x86.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.0/YomiGameModLauncher-0.1.0-Portable-x86.zip) | `0f167490b2aad5c147bbd21654052788ea1597be97e677e77cf066667644eccd` |
| [YomiGameModLauncher-0.1.0-Setup.exe](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.0/YomiGameModLauncher-0.1.0-Setup.exe) | `0e66df2e638061a403f9d422488c320da20a3acbba40d008039d0a30156bcd6a` |
| [YomiGameModLauncher-0.1.0-arm64-v8a.apk](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.0/YomiGameModLauncher-0.1.0-arm64-v8a.apk) | `8348e3695aa9058761dd43364b389d06c6d5cba2cfed1c7961609b08f6f10293` |
| [YomiGameModLauncher-0.1.0-arm64.msi](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.0/YomiGameModLauncher-0.1.0-arm64.msi) | `a4aea43624abf858aff3c5828e8a0556c7cbc9ab7171912e5bc6a769be598750` |
| [YomiGameModLauncher-0.1.0-armeabi-v7a.apk](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.0/YomiGameModLauncher-0.1.0-armeabi-v7a.apk) | `6e0983c38e65cdf41749552dab85b8a345314f7e2df07c11d461850a89e1a975` |
| [YomiGameModLauncher-0.1.0-x64.msi](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.0/YomiGameModLauncher-0.1.0-x64.msi) | `7cbc20f1e04645b781c8ecd72cfd9fc59a494315de3fc4c55e3fe39a3d061e92` |
| [YomiGameModLauncher-0.1.0-x86.msi](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.0/YomiGameModLauncher-0.1.0-x86.msi) | `558dbf7490c634c1a0e5b356d02a151cae4ff941958d4d12bc6006100dabd4b9` |
| [YomiGameModLauncher-0.1.0-x86_64.apk](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.0/YomiGameModLauncher-0.1.0-x86_64.apk) | `83efad04cdd09d9a45ac6660c02afd4e2000f88fe6d961254ced043991739b6d` |
| [YomiGameModLauncher-0.1.0.appxbundle](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.1.0/YomiGameModLauncher-0.1.0.appxbundle) | `4de176760a19e8e4a00e7fdad332c5c5b9bdc8a7cac4aea3b8b6f071d2af420e` |

[Ghi chú phát hành / Release notes](Output/RELEASE_NOTES_v0.1.0.md) · [Website](https://yomihub-project.github.io/Yomi-Website/game-mod/)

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

Windows: `YomiGameModLauncher.exe --selftest --exit`. Kết quả 0.1.0 (04/12/2026):

- **Windows (MSVC v143):** selftest đạt (ALL PASSED, gồm kho SHA-256 và WebView2); MSI x64/x86/arm64 ký CN=Yomi-Project, chữ ký Valid. Cài trên máy thật (04/12): Setup.exe im lặng cài → selftest đạt → gỡ sạch (registry + tệp); MSI x64 cài → selftest đạt → gỡ sạch; appxbundle 0.1.0 cài OK (Status Ok) và mở được. Portable x64 (có video): cài 14 extension (15 đối tượng, 13 lần dùng lại), tìm mod GameBanana, ModDB qua Cloudflare trong app, tải `.fantome` từ RuneForge và tự cài vào League of Legends.
- **Android:** 12/12 unit test, lint không lỗi NewApi, ký APK hợp lệ; chạy trên Galaxy Note 9 và emulator Android 6.0 (API 23) không crash.
- **Linux:** gói tar.gz (chạy bản Windows qua Wine/Proton); không có AppImage ở bản này.

Ảnh chụp và video kiểm thử (đã che thông tin đăng nhập): [`tests/test app/0.1.0`](tests/test%20app/0.1.0).

Windows: run `YomiGameModLauncher.exe --selftest --exit`. Test screenshots and videos: `tests/test app/0.1.0`.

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
