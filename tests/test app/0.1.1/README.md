# Dữ liệu kiểm thử 0.1.1 (12/12/2026)

Mọi ảnh/video đã che thông tin cá nhân (cửa sổ chat của trợ lý, tài khoản OneDrive, tên thiết bị; Android: thanh trạng thái).

## windows/
| Tệp | Nội dung |
|---|---|
| `qa011_windows_part1.mp4` (6 phút 45) | Portable x64 build 2: cài 14 extension, GIMI 8.94 + XXMI v1.4.6, nhập 3 mod thử, xung đột thật/giả, xem trước nhiều ảnh + GIF, 4 kiểu sắp xếp, kiểm tra Endfield, giao diện tối, Giới thiệu + kiểm tra cập nhật, Tìm mod GameBanana + Tải & cài, kiểm tra cập nhật mod |
| `qa011_windows_part2.mp4` (2 phút) | Portable x64 build cuối: kiểm lại QA #1 (tên tệp trên thanh tải), #2 (preview.png đứng đầu), #3 (bộ lọc "Không còn tồn tại") |
| `qa011_windows_part3_appx.mp4` | appxbundle 0.1.1 sau khi cài (nâng cấp từ 0.1.0) |
| `qa011_win_p1_*.jpg`, `qa011_win_p2_*.jpg`, `qa011_win_p3_*.jpg` | ảnh trích mỗi 15 s / 10 s / 5 s từ 3 video |
| `install_log_011.txt` | cài/gỡ thật: Setup /S, MSI x64, appxbundle |
| `startup_011.txt` | thời gian khởi động 0.1.0 vs 0.1.1 + dung lượng gói |

## android/ (Google Antigravity)
`note9/` (Galaxy Note 9, 14 ảnh + video), `api23/` (emulator Android 6.0, 6 ảnh + video), `logs/` (logcat, 0 FATAL).

## data/
Mod thử: `Mod Nhieu Anh Xem Truoc 011.zip` (preview/cover/GIF + 4 texture rác), `Xung Dot That A/B.zip` (hash deadbeef có ps-t0 = xung đột thật; cafebabe chỉ hash = không báo), `Endfield Mod Kiem Tra 011.zip` (3 lỗi tương thích).

## QA_scripts/
Script chạy trên máy chủ dự án (nhấp đúp trong Explorer). Chép về `QA\` ở gốc dự án trước khi dùng.
