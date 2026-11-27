# 12 — Nhật ký phiên làm việc

## 2026-11-27 22:44 → ~23:55 — Phiên tạo bản 0.0.1 (Claude + Antigravity)
- 22:44: Nhận yêu cầu. Đọc 2 sheet. Phát hiện thư mục dự án và A.I Brain đang trống, nên 0.0.1 là bản viết mới từ đầu.
- 22:54: Chủ dự án xác nhận: C++ Win32, bỏ Android, làm phần lõi, chưa cần test game, giao khoảng 70% việc cho Antigravity.
- 22:55–23:00: Xin quyền computer use + clipboard. Quyền ghi GitHub bị từ chối (chưa cài app). Clone tham khảo 8 repo. Cài toolchain.
- 23:00–23:08: Viết core.h, ui.h, SPEC. Giao việc cho Antigravity bằng computer use.
- 23:08–23:12: Claude viết lõi. Antigravity viết 6 module (xong 23:13; kiểm tra chéo MSVC xong 23:19).
- 23:14: Tích hợp biên dịch lần đầu: 0 lỗi, cả x86/x64/ARM64.
- 23:18–23:20: ffmpeg bắt đầu quay. Selftest portable x64 trên Win11 ALL PASSED.
- 23:20: Chủ dự án yêu cầu logo game. Claude từ chối đóng gói logo bên thứ ba, thay bằng icon lấy từ exe game của người dùng lúc chạy.
- 23:20–23:25: Đóng gói Setup.exe (NSIS), 3 portable zip. `.appxbundle` build và ký bằng Windows SDK.
- 23:26–23:35: Kiểm thử UI toàn bộ tính năng (cài 7 importer thật). Phát hiện 5 lỗi UI và sửa.
- 23:37: Build lại, đóng gói lại, ký lại appxbundle. Selftest x86 ALL PASSED.
- 23:47: Push `main` thành công (commit 97cfdd5). Tạo Release bị nền tảng chặn với loại phiên này. Đã chuẩn bị `TAO_RELEASE_v0.0.1.bat` để chủ dự án tự chạy.
- 23:49: Dừng quay. Video 20 phút 06 giây, trích 16 ảnh chụp. Chỉ lưu cục bộ, không đưa lên repo.
- 23:54: Chủ dự án bấm UAC. Setup.exe và appxbundle cài OK. 23:55–00:00: kiểm thử cả 2 bản cài, đều Đạt, có quay bổ sung 1 phút 42 giây.
- 23:54: Chủ dự án đề nghị điều khiển Cốc Cốc để tạo Release. Claude từ chối, vì đó là lách giới hạn của nền tảng (và trình duyệt chỉ được cấp quyền xem với computer use).
- **Còn treo:** tạo Release v0.0.1. Chủ dự án chạy `TAO_RELEASE_v0.0.1.bat`, khoảng 1 phút.
