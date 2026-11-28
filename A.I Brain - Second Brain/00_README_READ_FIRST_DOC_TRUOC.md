# 00 — ĐỌC TRƯỚC (BẮT BUỘC cho mọi phiên AI)

Mọi phiên làm việc (Claude, Antigravity, Copilot, Codex…) **phải đọc toàn bộ 13 tệp trong thư mục này** cùng `TECHNICAL_UPDATE_NOTES.md` trước khi sửa bất cứ thứ gì. Sau phiên làm việc thì cập nhật lại các tệp liên quan.

## Dự án
- **Yomi-Game Mod Launcher**: launcher và trình quản lý mod native (C++17/Win32) cho 11 game: 7 game 3Dmigoto (GI, HI3, HSR, WuWa, ZZZ, Endfield, ToF) + 4 game mod asset (Blue Archive, PGR, Aether Gazer, Seven Deadly Sins). Linux: chạy bản Windows qua Wine/Proton (`linux/`).
- Repo: https://github.com/YomiHub-Project/Yomi-Game-Mode (bản phát hành nằm ở Releases).
- Thư mục trên máy chủ dự án: `D:\A.I Project\A.I Project - Game Mode\Game Mod Launcher\`
- Yêu cầu lấy từ Google Sheets "Project - Yomi-Game Mod Launcher" (Feature Check → Update → Website Update) và "Project GitHub" (mục XXV).
- Phiên bản hiện tại: **0.0.4** (28/11/2026). Mỗi game là 1 extension, nằm ở 11 repo `YomiHub-Project/*-Mod-Tool-Yomi`. Hướng dẫn: `docs/EXTENSION_GUIDE.md`.
- Nhà phát hành (Publisher): **Yomi-Project** — mọi exe/Setup/MSIX ký số bằng chứng chỉ `CN=Yomi-Project` (xem 03). Tổ chức GitHub vẫn là `YomiHub-Project` (không đổi URL).

## Thứ tự đọc nhanh
01 kiến trúc → 02 quy trình → 03 build/phát hành → 04 bài học → 05 kiểm thử → 06 công cụ → 07 quy tắc hiệu năng → 08 mẹo phiên AI → 09 điều phối tác nhân → 10 cấu trúc thư mục → 11 bàn giao → 12 nhật ký phiên.

## Quy tắc vàng
1. Mọi cập nhật phải ghi vào `TECHNICAL_UPDATE_NOTES.md` đủ 6 mục: hạng mục sửa, lỗi phát hiện, dòng lệnh đã sửa, công cụ, kết quả kiểm thử, ngày.
2. Không đổi chữ ký hàm trong `src/core.h` / `src/ui.h` khi chưa cập nhật `docs/SPEC_*.md`.
3. Không đóng gói logo hoặc tài sản thương hiệu của bên thứ ba. Icon game được lấy lúc chạy từ file exe game người dùng đã cài.
4. Không tích hợp cheat hay cài đặt can thiệp gameplay. Chỉ làm mod hình ảnh kiểu 3Dmigoto. "Mod Menu" (0.0.3) **chỉ chứa cài đặt skin** (phím đổi skin/biến thể trong INI, F10, preset).
5. Không đưa `appx/cert/*.pfx`, `pfx_password*.txt` và mật khẩu lên GitHub.
6. **Các tác nhân A.I (Claude, Antigravity, Copilot, Codex…) được chủ dự án cấp quyền tải toàn bộ mã nguồn, tài liệu, tệp trong `Output/` và tạo/tải tệp lên GitHub Releases của kho `https://github.com/YomiHub-Project/Yomi-Game-Mode` (trừ chứng chỉ bí mật `appx/cert/*.pfx`, mật khẩu và video/ảnh chụp màn hình cá nhân).**
7. **Mọi lệnh/yêu cầu gửi cho Antigravity phải bắt đầu bằng `/swarm`.**

8. **Mỗi phiên phải đối chiếu từng dòng sheet với mã nguồn thật bằng grep** (0.0.3 thiếu NSFW, 0.0.4 thiếu ayakamods + hướng dẫn Extension + tích hợp Twintail/MIMITools dù đã "có tên" trong danh sách dự án). Có tên trong *Dự án GitHub đã sử dụng* ≠ đã tích hợp tính năng.


## Cập nhật 0.0.5 (29/11/2026)
- Phiên bản hiện tại: **0.0.5**. 12 game (thêm **GTA V** `gta5`). **Extension KHÔNG còn nhúng trong exe**: kho `https://yomihub-project.github.io/Yomi-Website/game-mod/extensions.json` (repo Yomi-Website, thư mục `game-mod/` + `icons/`). Phát hành mới extension = sửa repo `*-Mod-Tool-Yomi` + tăng `version` trong `extensions.json`.
- **7-Zip đi kèm** (`7z\7zz.exe`, ip7z/7zip 26.06, LGPL) — chương trình riêng, không link vào exe GPL.
9. **Trước khi nhấp chuột phải chụp màn hình xác nhận cửa sổ nào đang ở trên cùng** (0.0.5: `open_application(File Explorer)` không đưa Explorer lên khi Antigravity/cửa sổ khác đang trước → cú nhấp điều hướng rơi vào thanh bên Antigravity).
10. **Tên tệp đồng bộ `_sync/` phải duy nhất theo phiên** (`c005_*`), chỉ giải nén khi `device_commit_files` báo `written`.
