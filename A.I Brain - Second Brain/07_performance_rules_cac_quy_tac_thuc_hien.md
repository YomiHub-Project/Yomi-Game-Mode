# 07 — Quy tắc hiệu năng & dung lượng

- Không dùng `<filesystem>`, iostream hay thư viện lớn. Chỉ dùng Win32 + STL tối thiểu.
- Build với `-Os -s -ffunction-sections -fdata-sections -Wl,--gc-sections`, link tĩnh (không cần DLL runtime).
- Mục tiêu dung lượng: exe dưới 1 MB, Setup dưới 1,5 MB (0.0.1: exe 0,70–0,80 MB, Setup 1,01 MB).
- **Không bao giờ chặn luồng UI.** Tải mạng, giải nén, quét mod, cài đặt, khởi chạy đều chạy trên luồng phụ và báo về bằng `PostMessage`.
- Vẽ tay: dùng double-buffer (memory DC), `WM_ERASEBKGND` trả 1 để chống nhấp nháy.
- Watchdog treo: `SendMessageTimeout(WM_NULL, 5 s)`. Nếu UI không phản hồi thì ghi `HANG` vào Nhật ký.
- Đọc tệp lớn theo khối 1 MB. Tải xuống theo khối 256 KB vào tệp `.part`, xong mới đổi tên.
- YomiLoader64: 0.0.3 bỏ STL + icon riêng `res/loader.ico` (16/32/48 px) → 121 856 B (129 656 B khi đã ký). Phần còn lại chủ yếu là CRT `/MT` (~112 KB); muốn nhỏ hơn nữa phải bỏ CRT (`/NODEFAULTLIB` + entry tự viết).
- Trước khi tối ưu code, xem tài nguyên nhúng (`.rsrc`) — icon nhiều kích cỡ có thể chiếm hơn nửa exe nhỏ.
- Mục tiêu 0.0.3 (đã đạt): exe < 1,2 MB/kiến trúc (x64 đã ký 1 225 336 B), Setup < 2 MB (1 364 032 B).

- 0.0.4: exe x64 1 405 048 B, x86 1 109 624 B, ARM64 1 397 368 B, Setup 1 516 080 B, appxbundle 2 440 502 B, AppImage 1 686 008 B. Mục tiêu mới: exe < 1,5 MB, Setup < 2 MB (tính năng mới + 11 manifest nhúng + 428 khoá dịch).


- 0.0.5: exe x86 1 383 424 B, x64/ARM64 ~1,79 MB (tăng do FOMOD, Skin Menu, 15 nguồn, bo tròn, Kho Extension — `.rsrc` không đổi), Setup 3 972 832 B (kèm 3 bản 7zz.exe ~1,6–2,0 MB, chỉ cài 1), appxbundle 5 885 878 B, Portable x64 1 911 575 B. Chủ dự án: **ưu tiên đủ tính năng hơn dung lượng**. Hướng giảm sau: Setup tải 7zz theo kiến trúc lúc cài, hoặc dùng 7za (ít định dạng hơn).
