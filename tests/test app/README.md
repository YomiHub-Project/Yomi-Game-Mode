# Test app — dữ liệu kiểm thử Yomi-Game Mod Launcher

Tất cả tệp kiểm thử thủ công (QA) từ 0.0.1 đến 0.0.7, chuyển từ máy chủ dự án lên đây ngày 29/11/2026 theo yêu cầu chủ dự án.

| Thư mục | Nội dung |
|---|---|
| `QA_scripts/` | Script QA (`*.bat`, `*.ps1`) và log cài đặt / phát hành. Script cũ dùng đường dẫn tương đối `%~dp0..\Output`: muốn chạy lại thì chép về thư mục `QA\` ở gốc repo. |
| `screenshots/` | Ảnh chụp từng phiên bản (`0.0.2_…` → `0.0.6_screenshots`). 0.0.6: `claude_qa/` (ảnh chụp lúc kiểm thử) + `video_frames/` (mỗi 30 giây một khung từ video). |
| `video/` | Video quay màn hình lúc kiểm thử (ffmpeg gdigrab). Bản trùng nội dung đã bỏ. |
| `data/` | Mod thử tự tạo (`testmods*`), game giả lập (`fakegame`, tệp exe giả lập được tạo lại bằng `QA_scripts/10_GIA_LAP_GAME_GI.bat`), các thư mục portable dùng để thử (đã bỏ `Data\`). |

Không đưa lên: `portable-*\Data\` (Model Importer và mod Genshin của tác giả khác, cấu hình có mã truy cập đã mã hoá), tệp exe Windows dùng làm game giả lập, một ảnh lộ thông tin cá nhân.

## 0.0.7 (29/11/2026)
- `video/0.0.7_QA_giao_dien_da_che.mp4` — 15 phút 38 giây cắt từ bản quay 72 phút: Công cụ Genshin, Sửa mod 7.2 (xem trước/áp dụng/khôi phục), ReShade, bộ lọc nhân vật, Tìm mod (chi tiết, Tải & cài, mod gợi ý), Cài đặt FPS/Công cụ cộng đồng, build lại và chạy bản mới. Đã **bỏ** các đoạn chỉ có cửa sổ chat và **làm mờ** khung chat nổi + tên tài khoản OneDrive.
- `screenshots/0.0.7_screenshots/claude_qa/` — 75 ảnh chụp lúc kiểm thử (đã làm mờ tên tài khoản OneDrive; bỏ ảnh Task View và ảnh trang Home của Explorer).
- `QA_scripts/50_…60_*` + `install_log_007.txt` (Setup + MSIX 0.0.7) + `startup_007.txt` (đo khởi động).
- `data/testmods_007/` — mod thử tự tạo (skin Aino để thử bảng hash, mod cũ cần sửa 7.2, preset ReShade).

## 0.0.8 (30/11/2026)
- `video/0.0.8_QA_1_portable_da_che.mp4` — 34 phút, bản Portable x64 0.0.8: Menu Mods 51 mục/7 nhóm trên Genshin, Blue Archive, GTA V; bật/tắt tất cả (nút gạt), nhập nhiều tệp mod, preset, dải xung đột; Cài đặt → Model Importer (bảng 7 importer, kiểm tra bản mới); Giới thiệu → Dự án GitHub đã sử dụng (bộ lọc trạng thái); build lại bằng `BUILD_WIN_0.0.8.bat`.
- `video/0.0.8_QA_2_ban_cai_setup_msix_da_che.mp4` — 7 phút đầu bản quay thứ hai: bản cài Setup và MSIX 0.0.8 (phần sau bị ghi nhầm cửa sổ khác nên đã bỏ).
- Cả hai video: **làm mờ** khung chat nổi bên phải, tên tài khoản OneDrive, các đoạn trang Home của Explorer (tệp gần đây) và đường dẫn thư mục người dùng trong cửa sổ Nhật ký; không có âm thanh.
- `screenshots/0.0.8_screenshots/claude_qa/` — 52 ảnh chụp lúc kiểm thử (làm mờ tên tài khoản; bỏ ảnh cửa sổ ChatGPT/Codex, trang Home của Explorer và hộp thoại Open có thư mục cá nhân).
- `QA_scripts/`: script 0.0.8 (`50_…56_*`, `40_tao_release_008.*`), `build_log_008.txt` (build 5: selftest x64/x86 ALL PASSED, quét import Win7 6/6 exe đạt), `install_log_008.txt` (Setup: chữ ký Valid, selftest bản cài 118 mục đạt; MSIX Status Ok), `startup_008.txt` (khởi động 312 ms, 0.0.7: 318 ms), `devices_008.txt` (không có thiết bị ngoài), `app_log_portable_008.txt`. Đường dẫn thư mục người dùng trong log đã đổi thành `%USERPROFILE%`.
