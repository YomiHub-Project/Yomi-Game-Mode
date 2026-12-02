# Yomi-Game Mod Launcher 0.0.9

Phát hành 02/12/2026. / Released 2026-12-02.

## Mới trong 0.0.9 / New in 0.0.9

- **Android:** ứng dụng Kotlin/Compose cho Android 6.0+ (API 23), với 3 APK arm64-v8a, armeabi-v7a và x86_64; tính năng chỉ có trên PC được đánh dấu “Chỉ có trên Windows”. / Kotlin/Compose Android 6.0+ app with three ABI-specific APKs; PC-only features are marked Windows-only.
- **Windows MSI:** x64, x86 và ARM64 bên cạnh Setup, Portable và appxbundle. / MSI for x64, x86 and ARM64 alongside Setup, Portable and appxbundle.
- **The Witcher 3:** mod `modXXX` vào `mods\`, DLC `dlcXXX` vào `dlc\`; [Script Merger](https://github.com/AnotherSymbiote/WitcherScriptMerger) hỗ trợ xử lý xung đột script. / Folder mods, DLC and Script Merger support.
- **League of Legends:** [cslol-manager](https://github.com/LeagueToolkit/cslol-manager) dùng `installed\<mod>` cho mod `.fantome`. Mod skin có thể vi phạm điều khoản Riot và gây rủi ro tài khoản; người dùng tự chịu trách nhiệm. / Skin mods may violate Riot's terms and risk account penalties.
- **Danh mục FPS/Search:** [FPS](https://github.com/YomiHub-Project/Yomi-Game-Mod-FPS) và [Search](https://github.com/YomiHub-Project/Yomi-Game-Mode-Search) tách riêng. / Separate FPS and Search catalogs.
- **Công cụ gốc:** trang Genshin → Công cụ sửa mod → *Công cụ gốc (chạy trong thư mục mod)* tải tệp chạy của tác giả từ [Yomi-Game-Mod-Fix Releases](https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix/releases/tag/external-tools-2026.12.02) theo `tools.json` (GamingFix 4.8, 4.1 Fix V2.6, 7.2 Fix), kiểm tra SHA-256 và sao lưu thư mục mod trước khi chạy. / Original mod-fix tools downloaded from Releases with SHA-256 check and backup.
- **Công cụ theo game:** menu “Công cụ (game tương ứng)” theo `toolLinks`, cảnh báo nội dung theo `contentNote` của từng extension. / Game-specific tool links and content warnings come from extension manifests.

## Tương thích và lưu ý / Compatibility and notes

- Windows 7 SP1: x86/x64; Windows 10/11: ARM64; appxbundle: Windows 10 1809+. Linux x86_64 chạy qua Wine/Proton. / Windows 7 SP1: x86/x64; ARM64: Windows 10/11; appxbundle: Windows 10 1809+. Linux x86_64 uses Wine/Proton.
- Setup và MSI dùng cùng thư mục; không cài đè hai loại lên nhau. Dữ liệu bản cài trong `%LOCALAPPDATA%\YomiGameModLauncher`; bản Portable dùng `Data\`. / Setup and MSI share an install directory; do not install one over the other. Installed data lives under `%LOCALAPPDATA%\YomiGameModLauncher`; Portable uses `Data\`.
- MSI cho phép nâng cấp cùng phiên bản (WiX cảnh báo ICE61, chấp nhận được). / MSI permits same-version upgrades (WiX ICE61 warning).
- **Smart App Control (Windows 11):** máy cài mới có bật Smart App Control sẽ chặn app vì chứng chỉ ký là tự cấp (CN=Yomi-Project). Cần tắt Smart App Control hoặc dùng bản Portable trên máy khác; cách khắc phục lâu dài là ký bằng chứng chỉ code-signing của CA được tin cậy. / Windows 11 Smart App Control blocks the self-signed build.

## Tệp phát hành / Assets

Kiểm tra: `sha256sum -c SHA256SUMS_v0.0.9.txt` (tệp có trong thư mục `Output/` của repo). / Verify with the SHA256SUMS file.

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

## Kiểm thử / Testing

- **Windows (build 6, MSVC v143):** selftest x64/x86 đạt (exit 0); 12 tệp Windows/Linux ký CN=Yomi-Project. Cài trên máy thật: MSI x64 cài/chạy/gỡ (giữ `Data\`), Setup.exe nâng 0.0.8 → 0.0.9, Setup đè lên MSI bị chặn (exit 2), MSI đè lên Setup bị chặn (1603), appxbundle 0.0.9 cài OK, chữ ký Valid. Windows Sandbox: MSI cài/gỡ/lối tắt/Publisher đạt.
- **Công cụ gốc (Yomi-Game-Mod-Fix):** Genshin → Công cụ sửa mod → GamingFix: tải danh mục online (3 công cụ), tải 57,9 MB từ Release, SHA-256 khớp, sao lưu mod, chạy trong thư mục mod, `.ini` sửa đúng.
- **Android:** cài và mở trên Galaxy Note 9 (Android 10, arm64) và emulator Android 6.0 (API 23, x86_64), không crash; ký v1 + v2/v3; lint không còn lỗi.
- **Linux:** tar.gz + AppImage đóng gói đúng cấu trúc (appimagetool); chưa chạy thử qua Wine trong lượt này.

## Tác giả / Credits

YomiHub-Project và các tác giả công cụ, extension, thư viện: xem [danh sách tác giả và giấy phép](../docs/CREDITS.md). / YomiHub-Project and the upstream tool, extension and library authors: see [credits and licenses](../docs/CREDITS.md).
