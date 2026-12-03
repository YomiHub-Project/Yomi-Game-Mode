# Kiểm thử Windows 0.1.0 (Claude, 03–04/12/2026)

Bản Portable x64 0.1.0, máy Windows 11 của chủ dự án. Phần thông tin cá nhân trong ảnh (thanh điều hướng File Explorer) đã được làm mờ; video chỉ cắt đoạn có cửa sổ ứng dụng.

| Tệp | Nội dung |
|---|---|
| `qa windows 0.1.0 portable x64.mp4` | 6 phút: cài 14 extension (kho SHA-256), trang Genshin, Tìm mod GameBanana, ModDB qua Cloudflare trong app, RuneForge tải `.fantome` và tự cài vào League of Legends (bản build trước khi sửa QA #1/#3/#4) |
| `01 … 07` | Ảnh tách từ video (bản trước khi sửa): 01 cho thấy lỗi QA #1 (thanh tải hiện tên `<sha256>.part`) |
| `08 sau sua QA1 …` | Sau sửa: thanh tải hiện tên tệp thật (`hashdb.tsv`, `fix_gi41.json`, `fix_gi72.json`) |
| `09 sau sua QA3 …` | Sau sửa: ModDB tải xong, thanh trạng thái hiện URL (không còn "Không tải được trang") |
| `10 sau sua QA4 …` | Sau sửa: thanh tải WebView "Đã tải xong · 1,0 MB ✓", mod được cài |
| `11 sau sua QA6 …` | Build cuối: RuneForge (SPA) thanh trạng thái hiện URL (không còn kẹt "Đang khởi tạo trình duyệt…") |

Selftest build cuối: `SELFTEST RESULT: ALL PASSED (0 failures)`.

`install_log_010.txt` — cài/gỡ thật trên máy (04/12/2026 06:42): Setup.exe, MSI x64, appxbundle — tất cả ĐẠT.
