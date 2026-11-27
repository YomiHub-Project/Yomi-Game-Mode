# Tiến độ — Yomi-Game Mod Launcher 0.0.1
Ghi sau mỗi bước (nhịp ≤ 5 phút). Giờ Việt Nam (UTC+7).

| Giờ | Ai | Hạng mục | Trạng thái |
|---|---|---|---|
| 2026-11-27 22:55 | Claude | Xin quyền GitHub (đọc OK, ghi bị từ chối — chờ cài Claude GitHub App), quyền điều khiển máy, clipboard | Xong |
| 2026-11-27 22:58 | Claude | Clone tham khảo: XXMI-Launcher, XXMI-Installer, 3Dmigoto, HoyoModManagerGo, 2× Integrated Mod Manager, genshin_mod_manager, PeakyModManager | Xong |
| 2026-11-27 23:00 | Claude | Cài toolchain: mingw-w64 GCC 13, llvm-mingw 20261117 (ARM64), NSIS 3.09, osslsigncode 2.8 | Xong |
| 2026-11-27 23:08 | Claude | Viết core.h, ui.h, docs/SPEC_0.0.1.md, phân công Antigravity | Xong |
| 2026-11-27 23:12 | Claude | games.cpp, config.cpp, util.cpp (zip miniz unicode-safe), log.cpp (crash dump + watchdog treo), net.cpp (WinHTTP TLS1.2 + JSON + kiểm tra cập nhật), ui.cpp, main.cpp | Xong — biên dịch x64 sạch |
| 2026-11-27 23:12 | Claude | res/: icon từ Yomi-Logo, manifest Win7→11 (DPI aware), loader.manifest (requireAdministrator), build.sh | Xong |
| 2026-11-27 23:12 | Antigravity | loader/yomiloader.cpp, src/i18n.cpp, src/mods.cpp | Xong (dòng ghi lại bởi Claude sau xung đột ghi file đồng thời) |
| 2026-11-27 23:13 | Antigravity | src/packages.cpp, src/ui_settings.cpp, src/ui_game.cpp | Đã có file — Claude bắt đầu biên dịch tích hợp |
| 2026-11-27 23:19 | Antigravity | Kiểm tra chéo 6 tệp (UTF-8 no BOM, GCC 13 `-c` + MSVC v143 full link 12 tệp + `YomiLoader64.exe`) | Xong — 0 lỗi |
| 2026-11-27 23:22 | Claude | Icon game lấy từ exe game đã cài trên máy người dùng (không đóng gói logo bên thứ ba) — sidebar | Xong |
| 2026-11-27 23:23 | Claude | Build tích hợp x86/x64/ARM64 + YomiLoader64 (0 lỗi), quét import: tương thích Win7 | Xong |
| 2026-11-27 23:23 | Claude | Đóng gói: Setup.exe (NSIS, 3 kiến trúc), 3 bản Portable zip, staging MSIX + chứng chỉ ký tự tạo | Xong |
| 2026-11-27 23:20 | Claude | Selftest bản portable x64 trên Windows 11 build 26300: ALL PASSED | Xong |
| 2026-11-27 23:26–23:35 | Claude | Kiểm thử UI bản portable x64 (video ffmpeg đang quay): Nhật ký, Sao chép, Xuất log, Dự án GitHub, Kiểm tra cập nhật, Ngôn ngữ VI/EN, Giao diện Sáng/Tối, toggle, cài 7 importer thật từ GitHub, nhập mod zip tiếng Việt, preview, bật/tắt DISABLED, tìm kiếm, preset lưu/áp dụng, tắt tất cả, .7z báo lỗi, tự dò game, xoá mod vào Thùng rác, mở thư mục | Đạt — phát hiện 5 lỗi UI |
| 2026-11-27 23:35 | Claude | Sửa 5 lỗi UI (kích hoạt lại cửa sổ chính, nút disabled, header ListView tối, thanh tiến trình tối, danh sách dự án) + build lại toàn bộ + đóng gói lại | Xong |
| 2026-11-27 23:45 | Claude | TECHNICAL_UPDATE_NOTES, README (mẫu Standard), AGENTS.md, 13 tệp A.I Brain; selftest x86 ALL PASSED | Xong |
| 2026-11-27 23:51 | Claude | Push GitHub main (97cfdd5, 078e54f) đã xác minh; Release bị nền tảng chặn → TAO_RELEASE_v0.0.1.bat; video 20:06 + 16 ảnh; tài liệu cuối | Xong — còn chờ: UAC cài thử, chủ dự án tạo Release |
| 2026-11-28 00:02 | Claude | Kiểm thử bản cài Setup.exe + .appxbundle: Đạt (quay bổ sung 1:42, 6 ảnh); xác minh 5 lỗi UI đã sửa; push baaf634 | Xong — chỉ còn: chủ dự án tạo Release |
| 2026-11-28 00:10 | Antigravity | Cập nhật README (link Releases + SHA-256), A.I Brain (quyền tải GitHub), AGENTS.md, TECHNICAL_UPDATE_NOTES | Xong |
| 2026-11-28 00:12 | Antigravity | Đẩy toàn bộ mã nguồn + Output lên main và tạo GitHub Release v0.0.1 (6 assets) | Xong |
