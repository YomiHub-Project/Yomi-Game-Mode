# AGENTS.md — Quy định cho mọi tác nhân AI (Claude, Antigravity, Copilot, Codex…)

1. **Trước khi làm bất cứ việc gì**: đọc toàn bộ thư mục `A.I Brain - Second Brain/` (13 tệp, bắt đầu từ `00_README_READ_FIRST_DOC_TRUOC.md`) và `TECHNICAL_UPDATE_NOTES.md`.
2. Mọi thay đổi phải được ghi vào `TECHNICAL_UPDATE_NOTES.md` với 6 mục: hạng mục đã sửa, lỗi phát hiện, dòng lệnh/tệp đã sửa, công cụ, kết quả kiểm thử, ngày thực hiện.
3. Sau phiên làm việc: cập nhật các bài học, cách kiểm thử và nhật ký phiên vào A.I Brain.
4. Không đổi chữ ký hàm trong `src/core.h` / `src/ui.h` khi chưa cập nhật `docs/SPEC_*.md`. Mỗi tác nhân chỉ sửa các tệp được giao.
5. Không đóng gói logo/tài sản thương hiệu bên thứ ba. Không làm cheat/mod menu. Không commit `appx/cert/*.pfx` hoặc mật khẩu.
6. Ghi `PROGRESS_TIEN_DO.md` bằng cách **append** một dòng sau mỗi bước, không ghi đè.
7. Các tác nhân A.I (Claude, Antigravity, Copilot, Codex…) được chủ dự án cấp quyền đẩy mã nguồn, tài liệu, tệp `Output/` và tạo/tải trực tiếp GitHub Releases trên `https://github.com/YomiHub-Project/Yomi-Game-Mode` (trừ `appx/cert/*.pfx`, mật khẩu và video/ảnh chụp màn hình cá nhân).
8. Mọi lệnh/yêu cầu gửi cho Antigravity phải bắt đầu bằng `/swarm`.
