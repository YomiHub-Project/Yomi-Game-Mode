# Test app — dữ liệu kiểm thử Yomi-Game Mod Launcher

Tất cả tệp kiểm thử thủ công (QA) từ 0.0.1 đến 0.0.6, chuyển từ máy chủ dự án lên đây ngày 29/11/2026 theo yêu cầu chủ dự án.

| Thư mục | Nội dung |
|---|---|
| `QA_scripts/` | Script QA (`*.bat`, `*.ps1`) và log cài đặt / phát hành. Script cũ dùng đường dẫn tương đối `%~dp0..\Output`: muốn chạy lại thì chép về thư mục `QA\` ở gốc repo. |
| `screenshots/` | Ảnh chụp từng phiên bản (`0.0.2_…` → `0.0.6_screenshots`). 0.0.6: `claude_qa/` (ảnh chụp lúc kiểm thử) + `video_frames/` (mỗi 30 giây một khung từ video). |
| `video/` | Video quay màn hình lúc kiểm thử (ffmpeg gdigrab). Bản trùng nội dung đã bỏ. |
| `data/` | Mod thử tự tạo (`testmods*`), game giả lập (`fakegame`, tệp exe giả lập được tạo lại bằng `QA_scripts/10_GIA_LAP_GAME_GI.bat`), các thư mục portable dùng để thử (đã bỏ `Data\`). |

Không đưa lên: `portable-*\Data\` (Model Importer và mod Genshin của tác giả khác, cấu hình có mã truy cập đã mã hoá), tệp exe Windows dùng làm game giả lập, một ảnh lộ thông tin cá nhân.
