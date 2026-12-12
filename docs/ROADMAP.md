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

## Đã làm ở 0.0.5 (29/11/2026)
- #14 **Skin-fix**: *Sửa skin sau cập nhật game* (đổi hash theo bảng `hashFixes` của extension hoặc tệp .csv, có sao lưu `.yomi.bak`) + *Dọn & kiểm tra mod*.
- #19 Extension tắt + có bản mới → "Đã tắt · có bản mới" (`ExtensionStatusText`).
- Mới: Kho Extension trên website (không nhúng sẵn), GTA V (chơi đơn, FOMOD, Skin Menu, Script Hook V), 15 nguồn tìm mod, bo tròn ô nhập, FPS Unlocker trong Cài đặt, 7-Zip 26.06 đi kèm (`7z\7zz.exe`), nhận dạng định dạng nén theo nội dung, website Game Mod, logo extension.

## Còn lại / đề xuất
| # | Hạng mục | Nguồn | Dự kiến |
|---|---|---|---|
| 13 | Tối ưu INI mod tự động (optimize_mods) — 0.0.5 mới có *Dọn & kiểm tra mod* (INI trùng/rác) | XXMI Launcher | 0.0.6 |
| 14 | ~~Skin-fix~~ (xong 0.0.5); còn lại: tự tải bảng hash cộng đồng | HoyoModManagerGo | 0.0.6 |
| 15 | Bản native Linux (GTK) không cần Wine cho phần quản lý mod | — | 0.1.x |
| 16 | Steam AppID chính xác cho 4 game asset (0.0.5: trường `steamAppIds` trong manifest, GTA V 271590/3240220) | XXMI platforms | 0.0.6 |
| 17 | Kiểm thử trên Windows ARM64 thật, Windows 7 thật, Linux thật (Wine/Proton) | — | khi có thiết bị |
| 18 | Chứng chỉ ký mã OV/EV hoặc Azure Trusted Signing | — | chủ dự án |
| 19 | ~~Extension tắt + có bản mới~~ | QA 0.0.4 | **xong 0.0.5** |
| 20 | Cài game Linux bằng distro WSL để kiểm thử Wine thật trên máy chủ dự án | QA 0.0.4 | khi chủ dự án cho phép |
| 21 | Kiểm thử bản cài Setup/MSIX 0.0.5 trên máy chủ dự án (cần bấm UAC) | QA 0.0.5 | ngay sau phát hành |
| 22 | Giảm dung lượng Setup: chỉ tải `7zz.exe` đúng kiến trúc lúc cài (hiện kèm 3 bản) | QA 0.0.5 | 0.0.6 |
| 23 | Nguồn mở web (Steam Workshop, GTA5-Mods, Mod The Sims, Planet Minecraft, Flightsim.to, RuneForge) → kết quả trong app khi có API công khai | sheet Website Game Mod | 0.0.6+ |
| 24 | ~~Phát hiện game đang chạy trước *Khởi chạy + Mod*~~ | QA Genshin thật 0.0.5 | **xong 0.0.6** |
| 25 | ~~Kiểm thử giao diện Công cụ sửa mod trên mod thật~~ (xong 29/11 10:29); còn: xem hiệu quả ORFix trong game | QA 0.0.5.1 | khi chủ dự án chơi |
| 26 | ~~Mod chỉ có ảnh hiện "Không có INI"~~ | QA 0.0.5.1 | **xong 0.0.6** |
| 27 | ~~Nhận diện lại mod GameBanana cài trước 0.0.5.1~~ | QA 0.0.5.1 | **xong 0.0.6** |
| 28 | ~~GI FPS Unlocker cần .NET Desktop Runtime~~ → bản native xiaonian233 đi kèm; gói .NET thiếu runtime thì báo + chạy game thường | QA 0.0.6 | **xong 0.0.7** |
| 29 | Bảng hash cộng đồng `hashfix/*.csv` còn trống — nhận đóng góp | 0.0.6 | liên tục |
| 30 | Kiểm thử trên mod thật: gộp skin giữ trong suốt, NSFW toggle (phím N), lối tắt không UAC | QA 0.0.6 | khi chủ dự án chơi |
| 31 | Kiểm thử FPS Unlocker native trên Genshin thật (cần UAC + game) | QA 0.0.7 | khi chủ dự án chơi |
| 32 | Bổ sung nhân vật mới vào dữ liệu Công cụ Genshin (tokafew420 hiện 118 nhân vật) và bảng `hashdb` | 0.0.7 | liên tục (cập nhật trên Yomi-Website) |
| 33 | Glacier (chỉ có exe, không có mã nguồn) và các repo bị loại ở sheet: không tích hợp | sheet 0.0.7 | — |
| 34 | Blue Archive Unity 6 hash hex 32 cho Windows (cần đóng gói lại bundle, không chỉ đổi tên tệp) | Agent-0808/BA-Modding-Toolkit 2.14 | 0.1.x |
| 35 | Lưu bền vững cài đặt HDR qua Registry cho FPS Unlocker | 34736384/genshin-fps-unlock 3.6.0 | 0.1.x |
| 36 | Cấu hình proxy mạng và kiểm tra kết nối trong ứng dụng | uyujkk/Integrated_Mod_Manager 4.8.10 | 0.1.x |
| 37 | Xem trước nhiều ảnh GameBanana trong trang Tìm mod Windows | uyujkk/Integrated_Mod_Manager 4.8.11 (PR #183) | 0.1.x |
