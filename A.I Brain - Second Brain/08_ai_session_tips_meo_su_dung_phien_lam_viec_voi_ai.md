# 08 — Mẹo làm việc với phiên AI

- Phiên cloud của Claude có 2 môi trường: **container** (có toolchain, mạng GitHub) và **device_bash** (VM Linux mount các thư mục D:\\ của chủ dự án; không chạy được .exe Windows).
- Đồng bộ: dùng `tar czf` trong container, đưa sang máy bằng `device_commit_files` vào `_sync/`, rồi `tar --overwrite -xzf` trên device. Chiều ngược lại: `device_stage_files`.
- device_bash **không xoá được tệp** (cần xin quyền xoá). Vì vậy git commit trên D:\\ sẽ kẹt lock file. Hãy làm git trong container, hoặc dùng GitHub Desktop.
- Chạy chương trình Windows: viết `.bat` vào `QA/` rồi nhấp đúp trong File Explorer bằng computer use.
- Cửa sổ chưa được cấp quyền sẽ hiện thành ô đen. Xin quyền theo tên Start Menu, hoặc theo tên process (`xxx.exe`) khi app đang chạy.
- Hộp thoại lưu/mở tệp: bấm vào ô tên tệp, Ctrl+A rồi mới gõ đường dẫn đầy đủ (triple-click không chọn hết).
- Quyền ghi GitHub: tổ chức **YomiHub-Project** phải cài Claude GitHub App (https://github.com/apps/claude/installations/select_target). Nếu chưa có thì đẩy qua GitHub Desktop trên máy.
- Logo game, thương hiệu: không tải về để đóng gói (xem 00).
- **Release GitHub:** phiên Claude cloud bị nền tảng chặn tạo Release (HTTP 403), và quyền chủ dự án cấp không gỡ được giới hạn đó. Claude không lách bằng trình duyệt, GitHub Desktop hay bằng cách giao cho tác nhân khác. Claude chuẩn bị `Output/RELEASE_NOTES_vX.md` + `QA/0_MO_TRANG_RELEASE.bat`; chủ dự án tự tạo hoặc tự giao cho Antigravity. Sau đó Claude kiểm tra asset, link README và SHA-256.
- Trước khi push phải `git fetch`: Antigravity có thể đã đẩy commit lên `main`. Đặt commit của mình lên trên commit mới nhất, rồi rà xem có lọt bí mật không.

- 0.0.4: chủ dự án hay gửi yêu cầu bổ sung giữa chừng (About repo, logo, Twintail/MIMITools, chia việc) → ghi ngay vào PROGRESS + danh sách việc, trả lời ngắn rồi làm; giao Antigravity theo "đợt" (đợt 2) thay vì chen vào lúc nó đang build.
- `device_bash` dùng giờ UTC: ghi PROGRESS bằng `TZ=Asia/Ho_Chi_Minh date`.
- Proxy của máy chủ dự án chặn ayakamods/gamebanana/steam qua curl; container chặn site ngoài GitHub → dùng WebSearch hoặc trình duyệt tích hợp.


- 0.0.5: Antigravity hết credit lần 2 (23:15) → chủ dự án đăng nhập lại (màn hình đăng nhập phủ toàn màn hình: KHÔNG nhấp, hỏi chủ dự án). Hẹn giờ tiếp tục bằng `send_later` (03:10) theo yêu cầu.
- Clipboard bị chặn khi app hạng "click" (Explorer, PowerShell do Antigravity mở) đang trên cùng → dán ra nội dung cũ: luôn `zoom` kiểm tra ô chat trước khi Enter; nếu sai thì Ctrl+A, Delete.

## Danh sách quyền chuẩn (0.1.0)
- Xem bài học 113 trong 04_. Xin toàn bộ trong MỘT lượt ngay sau khi đọc Brain: computer use (10 app + process app đang test), clipboard đọc/ghi, phím hệ thống, xoá tệp 6 thư mục, add_repo push cho 20 repo, script tạo Release, chạy/cài/gỡ bản build + emulator/adb.
