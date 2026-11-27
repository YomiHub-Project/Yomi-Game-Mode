# 11 — Quy trình bàn giao

Khi kết thúc một phiên hoặc một phiên bản:
1. `TECHNICAL_UPDATE_NOTES.md` ghi đủ 6 mục.
2. `docs/ROADMAP.md` cập nhật các phần chưa làm (có nguồn tính năng và phiên bản dự kiến).
3. A.I Brain: cập nhật 04 (bài học), 05 (kiểm thử), 12 (nhật ký phiên). Nếu kiến trúc thay đổi thì sửa 01 và 10.
4. `PROGRESS_TIEN_DO.md`: thêm dòng kết thúc.
5. Đưa toàn bộ `Output/` lên GitHub Releases. README có link tải. Kiểm tra lại danh sách asset.
6. Báo cáo chủ dự án:
   - Tính năng mới và lỗi đã sửa so với bản trước.
   - Các bước còn treo, ví dụ việc cần chủ dự án làm (bấm UAC, cấp quyền GitHub App).

## Trạng thái bàn giao 0.0.1
- Mã nguồn hoàn chỉnh. Build x86/x64/ARM64 sạch. Đã đóng gói đủ 3 định dạng.
- Đã kiểm thử portable x64 + x86 trên Windows 11.
- Cài đặt thử Setup.exe/appx cần chủ dự án bấm UAC.
- Đẩy GitHub cần tổ chức cài Claude GitHub App, hoặc dùng GitHub Desktop.
- Bản tiếp theo đề xuất: **0.0.2** gồm giải nén .7z/.rar, GameBanana, FPS Unlocker, shortcut từng game, tự cập nhật tại chỗ.
