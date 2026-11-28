# Yomi-Game Mod Launcher 0.0.3 — Ghi chú phát hành (28/11/2026)

Nhà phát hành: **Yomi-Project** (mọi tệp đã ký số `CN=Yomi-Project`).

## Tính năng mới
1. **Mod Menu (skin)** — chỉ cài đặt skin, không can thiệp gameplay: liệt kê các phím đổi skin/biến thể (`[Key*]` có biến `$`) trong INI của mod; **đổi phím** (bấm "Nhấn phím muốn gán"), **đặt biến thể mặc định**, **khôi phục bản gốc** (tự sao lưu `*.ini.yomi.bak`, giữ nguyên định dạng tệp).
2. **Nạp lại mod (F10)**: nút trên trang game, tự sáng khi game đang chạy; tuỳ chọn tự nạp lại sau khi bật/tắt mod, áp preset, đổi phím.
3. **Phím nóng đổi preset** Ctrl+Alt+PageDown / PageUp khi đang chơi (Cài đặt → Mod Menu, mặc định tắt).
4. **Phát hiện xung đột mod**: cảnh báo khi 2 mod đang bật cùng ghi đè một hash 3Dmigoto, xem chi tiết mod nào.
5. **Kiểm tra toàn vẹn importer** + "Sửa (cài lại)" 1 chạm (kiểm tra trước khi Khởi chạy + Mod).
6. **Bật/tắt từng nguồn mod** (GameBanana, Nexus Mods, ModDB, CurseForge) trong Cài đặt → Nguồn mod.
7. **Bật/tắt nội dung NSFW (18+)**: mặc định tắt, bật cần xác nhận đủ 18 tuổi; mod 18+ được gắn nhãn đỏ.
8. **Nhà phát hành Yomi-Project + ký số Authenticode** (exe, YomiLoader64, Setup, Uninstall, MSIX; dấu thời gian DigiCert).

## Lỗi đã sửa / cải tiến so với 0.0.2
- Ảnh thu nhỏ Nexus Mods bị trống → lấy `thumbnailUrl`, giải mã WebP qua WIC, gửi Referer.
- Thông báo lỗi giải nén tiếng Anh thô ("7z: not a 7z archive") → thông báo tiếng Việt/English dễ hiểu, chi tiết kỹ thuật ghi Nhật ký.
- YomiLoader64 giảm từ 313.856 xuống 129.656 byte (bỏ STL, icon riêng nhỏ).
- Shortcut Start Menu/Desktop của bộ cài tạo cho mọi người dùng (trước đây chỉ người cài); xoá shortcut cũ khi nâng cấp.
- Lỗi phát hiện khi kiểm thử 0.0.3 và đã sửa trước khi phát hành: sửa importer không báo hoàn tất; hộp "Đặt mặc định" lặp giá trị; Nhật ký mở ở bản ghi cũ nhất; trạng thái sau "Khôi phục bản gốc".
- Bộ chuỗi giao diện ~355 khoá (Tiếng Việt có dấu + English).

## Lưu ý nâng cấp
- Chứng chỉ ký mới `CN=Yomi-Project` thay `CN=YomiHub-Project`. **MSIX 0.0.2 phải gỡ trước** khi cài MSIX 0.0.3. Setup.exe và Portable nâng cấp bình thường (ứng dụng tự cập nhật được từ 0.0.2).
- Chứng chỉ là tự ký: cài `Yomi-Project.cer` vào *Trusted Root* + *Trusted Publishers* để Windows hiện "Verified publisher: Yomi-Project" (hướng dẫn trong README).

## Đã biết
- Tải tệp Nexus cần tài khoản Premium (giới hạn của Nexus).
- Chưa kiểm thử trên máy Windows ARM64 và Windows 7 thật (đã kiểm tra bảng import tương thích Windows 7 SP1).

## Kiểm thử
Build 0 lỗi x86/x64/ARM64; `--selftest` ALL PASSED (27 mục, x86 + x64 + bản cài); kiểm thử giao diện mọi tính năng trên bản Portable x64, bản cài Setup.exe và MSIX trên Windows 11 (3 video + 118 ảnh lưu cục bộ); `Get-AuthenticodeSignature` = Valid. Chi tiết: `TECHNICAL_UPDATE_NOTES.md`.
