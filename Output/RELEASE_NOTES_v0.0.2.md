# Yomi-Game Mod Launcher 0.0.2 — Ghi chú phát hành (28/11/2026)

## Tính năng mới
1. **Hệ thống Extension**: mỗi game là một extension (`extension.json`); cài / cập nhật / gỡ / bật-tắt / thêm repo GitHub (Cài đặt → Extension). 7 extension chính thức được tách ra 7 repo `YomiHub-Project/*-Mod-Tool-Yomi` và được nhúng sẵn để chạy offline.
2. **Tìm mod trực tuyến**: GameBanana (không cần key), Nexus Mods (tìm không cần key, tải tệp cần API key), CurseForge (cần API key), ModDB (mở web). Xem trước ảnh, chọn tệp khi mod có nhiều tệp, tải & cài 1 chạm, tự hiện danh sách mod mới nhất.
3. **Giải nén .7z và .rar** khi nhập mod (ngoài .zip).
4. **Mod skin .pak (Unreal)** cho Tower of Fantasy và Wuthering Waves (tab riêng, bật/tắt bằng hậu tố `.disabled`).
5. **Tự dò game qua Steam / Epic** (thêm vào dò Registry/ổ đĩa của 0.0.1).
6. **Shortcut Desktop** cho từng game (`--launch <id> [--mods]`).
7. **GI FPS Unlocker** + công tắc bật/tắt + FPS mục tiêu 30–360.
8. **Chọn vị trí lưu mod** + di chuyển dữ liệu + khôi phục mặc định (hộp chọn thư mục kiểu Explorer, có ô đường dẫn).
9. **Tự cập nhật** ứng dụng (Portable/Setup) + tuỳ chọn tự động cài; bản MSIX mở trang Releases.
10. API key Nexus/CurseForge được lưu mã hoá (DPAPI). Bộ chuỗi giao diện tăng từ 169 lên 298 khoá (Tiếng Việt + English).

## Lỗi đã sửa / cải tiến so với 0.0.1
- 0.0.1 từ chối mod `.7z` / `.rar` → nay hỗ trợ.
- Bản build mới dùng MSVC `/MT`: không phụ thuộc `ucrtbase` / `api-ms-win-*`, subsystem 6.1 → vẫn chạy Windows 7 SP1.
- Bộ cài NSIS hỗ trợ nâng cấp im lặng (`/S /UPDATE`); MSIX thêm App Execution Alias (cần Windows 10 1809+).
- Lỗi phát hiện trong kiểm thử 0.0.2 và đã sửa trước khi phát hành: cột lượt tải GameBanana luôn 0; trang Tìm mod trống khi mở; hộp chọn thư mục kiểu cũ không nhập được đường dẫn.

## Đã biết (để 0.0.3)
- Một vài thông báo lỗi giải nén còn tiếng Anh thô (ví dụ "7z: not a 7z archive").
- Kết quả Nexus Mods đôi khi không có ảnh thu nhỏ.
- Tải tệp Nexus cần tài khoản Premium (giới hạn của Nexus) — tài khoản thường được mở trang mod trên web.

## Kiểm thử
Build 0 lỗi x86/x64/ARM64; `--selftest` ALL PASSED (x86, x64); kiểm thử giao diện bản Portable x64, bản cài Setup.exe và bản MSIX trên Windows 11 (ảnh chụp + video lưu cục bộ). Chi tiết: `TECHNICAL_UPDATE_NOTES.md`.

## Cài đặt `.appxbundle`
Nhấp đúp `YomiHub-Project-Test.cer` → Install Certificate → Local Machine → Trusted People, sau đó mở `.appxbundle`.
