# Lộ trình — các hạng mục chưa làm ở 0.0.1 (cập nhật ở bản sau)
| # | Hạng mục | Nguồn tính năng | Dự kiến |
|---|---|---|---|
| 1 | Giải nén mod .7z / .rar | HoyoModManagerGo (unarr/xtractr) | 0.0.2 |
| 2 | Duyệt & tải mod GameBanana trong app | HoyoModManagerGo, Integrated Mod Manager | 0.0.2 |
| 3 | GI FPS Unlocker, HDR, tuỳ chọn DCR của Genshin | XXMI Launcher (genshin_fps_unlock_package) | 0.0.2 |
| 4 | Tối ưu INI mod (optimize_mods), kiểm tra toàn vẹn file importer | XXMI Launcher | 0.0.3 |
| 5 | Overlay trong game, đổi slot/preset bằng phím nóng, gửi F10 | Integrated Mod Manager | 0.0.3 |
| 6 | Collections / Loadouts / profile kiểu Nexus Mods, mod của game khác ngoài 3Dmigoto | NexusMods.App | 0.1.x |
| 7 | HTTP server + app đồng hành Android điều khiển mod | HoyoModManagerGo | 0.1.x |
| 8 | Texture thay thế, skin-fix tự động | HoyoModManagerGo | 0.0.3 |
| 9 | Tự dò game qua Steam/Epic library (VDF/manifest) đầy đủ | XXMI Launcher platforms | 0.0.2 |
| 10 | Better HI3 Launcher (tải/cập nhật client HI3) | BetterHI3Launcher | 0.1.x |
| 11 | Tạo shortcut khởi chạy trực tiếp từng game trên Desktop | XXMI Launcher create_shortcut | 0.0.2 |
| 12 | Tự cập nhật ứng dụng tại chỗ (tải & thay exe) — 0.0.1 chỉ kiểm tra & mở trang Releases | XXMI updater_package | 0.0.2 |

## Đã làm ở 0.0.3 (28/11/2026)
- #4 (một phần): **kiểm tra toàn vẹn importer** + sửa 1 chạm. Còn lại: tối ưu INI mod tự động (optimize_mods) → 0.0.4.
- #5: **nạp lại mod F10** + **phím nóng đổi preset** (Ctrl+Alt+PageDown/PageUp). Overlay trong game chưa làm (cần inject, cân nhắc an toàn) → 0.1.x.
- #8 (một phần): **phát hiện xung đột hash** giữa các mod. Skin-fix tự động → 0.0.4.
- Mới: Mod Menu (skin), bật/tắt nguồn mod, NSFW 18+, ảnh Nexus (WIC/WebP), Publisher Yomi-Project + ký Authenticode.
- Đề xuất tiếp: chứng chỉ ký mã thương mại / Azure Trusted Signing; kiểm thử trên Windows ARM64 và Windows 7 thật.

## Đã làm ở 0.0.4 (28/11/2026)
- **4 game mới** (extension `ba`, `pgr`, `ag`, `sds`) với **mod asset** (thay tệp có sao lưu/khôi phục, phát hiện xung đột, áp dụng lại sau khi game cập nhật). Không tích hợp bot/AHK/datamining/Il2CppDumper từ các repo trong sheet.
- **Nguồn AyakaMods** (sheet *Website Game Mod*): tìm trên web, chỉ hiện khi bật NSFW 18+.
- **Linux qua Wine/Proton**: `linux/` (script chọn Wine/Proton/umu, `--steam-appid` dùng prefix game), AppImage + tar.gz, dò thư viện Steam Linux.
- **Hướng dẫn tạo Extension** `docs/EXTENSION_GUIDE.md` (sheet dòng 15).

## Còn lại / đề xuất
| # | Hạng mục | Nguồn | Dự kiến |
|---|---|---|---|
| 13 | Tối ưu INI mod tự động (optimize_mods) | XXMI Launcher | 0.0.5 |
| 14 | Skin-fix tự động | HoyoModManagerGo | 0.0.5 |
| 15 | Bản native Linux (GTK) không cần Wine cho phần quản lý mod | — | 0.1.x |
| 16 | Steam AppID chính xác cho 4 game asset (tự dò qua appmanifest) | XXMI platforms | 0.0.5 |
| 17 | Kiểm thử trên Windows ARM64 thật, Windows 7 thật, Linux thật (Wine/Proton) | — | khi có thiết bị |
| 18 | Chứng chỉ ký mã OV/EV hoặc Azure Trusted Signing | — | chủ dự án |
| 19 | Quản lý Extension: extension đang tắt nhưng có bản mới phải hiện "Đã tắt (có bản mới)" | QA 0.0.4 | 0.0.5 |
| 20 | Cài game Linux bằng distro WSL để kiểm thử Wine thật trên máy chủ dự án | QA 0.0.4 | khi chủ dự án cho phép |
