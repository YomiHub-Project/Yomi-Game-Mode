# 02 — Quy trình một bản cập nhật

1. Đọc A.I Brain (13 tệp) và `TECHNICAL_UPDATE_NOTES.md`.
2. Đọc sheet **Feature Check**, sau đó làm theo sheet được chỉ định (hiện là **Update**). Link cập nhật nằm ở sheet **Website Update**.
2b. **Liệt kê và xin TOÀN BỘ quyền cần cho phiên trong một lượt** (bài học 113).
3. Tóm tắt toàn bộ yêu cầu bằng tiếng Việt và gửi chủ dự án xác nhận trước khi làm. Nêu rõ giới hạn kỹ thuật (ví dụ: Win7 không có ARM; `.appxbundle` chỉ chạy trên Win10+).
4. Lập danh sách công việc và ghi `PROGRESS_TIEN_DO.md` sau mỗi bước (nhịp ≤ 5 phút, **chỉ append**).
5. Viết hoặc cập nhật SPEC (`docs/SPEC_x.y.z.md`) và hợp đồng (`core.h`/`ui.h`) trước, rồi mới chia việc cho tác nhân khác (xem 09).
6. Build bằng `./build.sh all`, quét import (xem 05), đóng gói bằng `./package.sh`, rồi chạy `appx\\BUILD_APPXBUNDLE.bat` trên Windows.
7. Kiểm thử trên Windows thật: chạy selftest, bấm thử mọi tính năng, quay video ffmpeg, chụp ảnh (xem 05).
8. Sửa lỗi, build lại, đóng gói lại.
9. Ghi `TECHNICAL_UPDATE_NOTES.md`, `docs/ROADMAP.md`, README, A.I Brain.
10. Đẩy lên GitHub, tạo Release `vX.Y.Z` kèm các tệp trong `Output/`, kiểm tra lại danh sách asset.
