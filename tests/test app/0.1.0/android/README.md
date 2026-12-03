# QA Android 0.1.0 — Yomi-Game Mod Launcher

Thư mục này tổng hợp toàn bộ bằng chứng kiểm thử Android phiên bản **0.1.0** (`versionCode = 10`, `minSdk = 23`, `targetSdk = 35`) trên máy thật **Samsung Galaxy Note 9 (`SM-N960N`, Android 10, `arm64-v8a`)** và trình giả lập **Android Emulator `OOS_Android6_API23` (Android 6.0 API 23, `x86_64`)** qua cả **2 đợt QA** (`r1` và `r2`).

> **Quyền riêng tư:** Toàn bộ ảnh chụp và video trên thiết bị thật Galaxy Note 9 đã được che phủ vùng thanh trạng thái hệ thống (`y = 0..66 px`) bằng FFmpeg `drawbox` nhằm ẩn biểu tượng thông báo cá nhân. Không chứa mật khẩu, email, số điện thoại, chứng chỉ ký (`.pfx`/`.jks`) hay tên tài khoản người dùng.

---

## 1. Ảnh chụp màn hình (`screenshots/`, 21 tệp)

### A. Emulator Android 6.0 API 23 (`OOS_Android6_API23`, `1080×1920`, `x86_64`)

| Tệp | Kích thước | Nội dung kiểm chứng |
|---|---|---|
| `screenshots/01_api23_r1_launch_extensions.png` | 306,332 B | Đợt 1 — Khởi chạy lần đầu trên Android 6.0 API 23, màn hình `Kho Extension` nạp danh mục thành công qua TLS |
| `screenshots/02_api23_r1_search_mods.png` | 66,626 B | Đợt 1 — Màn hình `Tìm mod trực tuyến` hoạt động trên API 23 |
| `screenshots/03_api23_r1_settings.png` | 125,890 B | Đợt 1 — Màn hình `Cài đặt` phân nhóm thu gọn (Cài đặt chung, Extension & Nguồn mod, Danh mục trực tuyến, Giới thiệu) |
| `screenshots/04_api23_r1_settings_catalogs.png` | 131,454 B | Đợt 1 — Mục `Danh mục trực tuyến` hiển thị `fps.json`, `sources.json`, `tools.json`, `importers.json` |
| `screenshots/05_api23_r1_drawer.png` | 84,114 B | Đợt 1 — Ngăn kéo điều hướng `Yomi-Game Mod Launcher v0.1.0 · Yomi-Project` |
| `screenshots/06_api23_r2_ext_gi_store.png` | 316,805 B | Đợt 2 — `ExtensionStore` tải gói Genshin Impact `v1.1.0` trên API 23 (`Kho tệp SHA-256: 5 tệp (70.8 KB)`) |
| `screenshots/07_api23_r2_menu_repair.png` | 182,827 B | Đợt 2 — Màn hình Genshin Impact `Menu Mods (7 nhóm · 35/51 khả dụng)`, nhóm `Sửa & bảo trì (9)` trên API 23 |
| `screenshots/08_api23_r2_search_imm489.png` | 262,730 B | Đợt 2 — Tìm kiếm GameBanana IMM 4.8.9 (`Mới cập nhật`) trả kết quả thật kèm ảnh thu nhỏ trên API 23 |

### B. Thiết bị thật Samsung Galaxy Note 9 (`SM-N960N`, Android 10, `arm64-v8a`, đã che thanh trạng thái `y=0..66`)

| Tệp | Kích thước | Nội dung kiểm chứng |
|---|---|---|
| `screenshots/09_note9_r1_launch_extensions.png` | 335,723 B | Đợt 1 — Khởi chạy trên Note 9, `Kho Extension` + thẻ `Kho tệp SHA-256` (`0 tệp`) |
| `screenshots/10_note9_r1_search_webview.png` | 71,357 B | Đợt 1 — `InAppModWebView` kèm thanh điều hướng `<`, `>`, `⟳`, `Mở trình duyệt` |
| `screenshots/11_note9_r1_settings.png` | 131,172 B | Đợt 1 — Màn hình `Cài đặt chung` (Ngôn ngữ VI/EN, Giao diện Hệ thống/Sáng/Tối, Vị trí lưu mod) |
| `screenshots/12_note9_r1_settings_catalogs.png` | 133,733 B | Đợt 1 — `Danh mục trực tuyến` hiển thị `fps.json (3)`, `sources.json (15)`, `tools.json (3)`, `importers.json (7)` |
| `screenshots/13_note9_r1_drawer.png` | 88,342 B | Đợt 1 — Ngăn kéo điều hướng trên Note 9 |
| `screenshots/14_note9_r1_ext_installed.png` | 337,092 B | Đợt 1 — Cài thành công Genshin Impact `v1.1.0` (`Kho tệp SHA-256: 5 tệp (70,8 KB)`) |
| `screenshots/15_note9_r1_game_mods_menu.png` | 184,250 B | Đợt 1 — Mở khóa `Menu Mods (7 nhóm · 35/51 khả dụng)`, nhóm `Khởi chạy (7)` và `Thư mục & tiện ích (7)` |
| `screenshots/16_note9_r1_search_api_results.png` | 439,447 B | Đợt 1 — Tìm kiếm GameBanana Genshin Impact + 3 chip sắp xếp (`Mới cập nhật / Mới nhất / Phù hợp nhất`) |
| `screenshots/17_note9_r1_about_010.png` | 153,649 B | Đợt 1 — Mục `Giới thiệu ứng dụng`: `0.1.0 (Android 10 / ABI arm64-v8a) · Publisher: Yomi-Project` |
| `screenshots/18_note9_r2_ext_gi_dedup.png` | 335,427 B | Đợt 2 — Xác minh chống trùng lặp `ExtensionStore`: cài Genshin + Honkai Impact 3rd (`7 tệp (73,2 KB) · 1 dùng chung · Tiết kiệm 2,5 KB`) |
| `screenshots/19_note9_r2_menu_repair.png` | 215,031 B | Đợt 2 — Nhóm `Sửa & bảo trì (9)` với `Sửa skin sau cập nhật game` & `Công cụ sửa mod` khả dụng |
| `screenshots/20_note9_r2_mod_fix_tools_dialog.png` | 210,541 B | Đợt 2 — Hộp thoại `Công cụ sửa mod (ORFix/NNFix)` hiển thị danh sách công cụ ngoài Genshin từ `tools.json` |
| `screenshots/21_note9_r2_search_imm489.png` | 541,757 B | Đợt 2 — Tìm kiếm IMM 4.8.9 (`Mới cập nhật`) tải kết quả và thumbnail thật trên Note 9 |

---

## 2. Video kiểm thử (`video/`, 4 tệp)

| Tệp | Kích thước | Độ phân giải / Ghi chú |
|---|---|---|
| `video/api23_0.1.0_r1_qa.mp4` | 912,505 B | Emulator Android 6.0 API 23 (`1080×1920`, `39.88 s` / ~`41.30 s`) — kiểm thử đợt 1 |
| `video/api23_0.1.0_r2_qa.mp4` | 1,050,620 B | Emulator Android 6.0 API 23 (`1080×1920`, ~`29.67 s`) — kiểm thử đợt 2 (`ExtensionStore`, `Menu Mods`, IMM 4.8.9) |
| `video/note9_0.1.0_r1_qa_masked.mp4` | 259,628 B | Galaxy Note 9 (`1080×2220`, ~`39.88 s`, đã che thanh trạng thái `y=0..66` & bỏ âm thanh) — kiểm thử đợt 1 |
| `video/note9_0.1.0_r2_qa_masked.mp4` | 512,232 B | Galaxy Note 9 (`1080×2220`, ~`29.44 s`, đã che thanh trạng thái `y=0..66` & bỏ âm thanh) — kiểm thử đợt 2 |

---

## 3. Nhật ký Logcat (`logs/`, 4 tệp)

| Tệp | Kích thước | Kết quả kiểm tra |
|---|---|---|
| `logs/logcat_api23_r1.txt` | 9,058 B | `0` `FATAL EXCEPTION`, `0` `NoSuchMethodError` |
| `logs/logcat_api23_r2.txt` | 7,272 B | `0` `FATAL EXCEPTION`, `0` `NoSuchMethodError` |
| `logs/logcat_note9_r1.txt` | 57,711 B | `0` `FATAL EXCEPTION`, `0` `NoSuchMethodError` |
| `logs/logcat_note9_r2.txt` | 44,683 B | `0` `FATAL EXCEPTION`, `0` `NoSuchMethodError` |
