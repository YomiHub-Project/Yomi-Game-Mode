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
