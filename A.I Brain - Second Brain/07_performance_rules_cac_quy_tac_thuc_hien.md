# 07 — Quy tắc hiệu năng & dung lượng

- Không dùng `<filesystem>`, iostream hay thư viện lớn. Chỉ dùng Win32 + STL tối thiểu.
- Build với `-Os -s -ffunction-sections -fdata-sections -Wl,--gc-sections`, link tĩnh (không cần DLL runtime).
- Mục tiêu dung lượng: exe dưới 1 MB, Setup dưới 1,5 MB (0.0.1: exe 0,70–0,80 MB, Setup 1,01 MB).
- **Không bao giờ chặn luồng UI.** Tải mạng, giải nén, quét mod, cài đặt, khởi chạy đều chạy trên luồng phụ và báo về bằng `PostMessage`.
- Vẽ tay: dùng double-buffer (memory DC), `WM_ERASEBKGND` trả 1 để chống nhấp nháy.
- Watchdog treo: `SendMessageTimeout(WM_NULL, 5 s)`. Nếu UI không phản hồi thì ghi `HANG` vào Nhật ký.
- Đọc tệp lớn theo khối 1 MB. Tải xuống theo khối 256 KB vào tệp `.part`, xong mới đổi tên.
- YomiLoader64 hiện nặng 388 KB vì link tĩnh libstdc++. Bản sau có thể bỏ `std::wstring` để giảm xuống khoảng 50 KB.
