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
- Đã cài đặt và kiểm thử thành công `Setup.exe` + `.appxbundle` trên Windows 11 (xác minh cả 5 lỗi UI đã sửa).
- Các tác nhân A.I đã được chủ dự án cấp quyền đẩy mã nguồn, tài liệu, tệp `Output/` và tạo/tải trực tiếp GitHub Releases cho kho `https://github.com/YomiHub-Project/Yomi-Game-Mode` (trừ `appx/cert/*.pfx`, mật khẩu và video/ảnh chụp cá nhân).
- Đang đồng bộ đầy đủ lên GitHub và phát hành Release `v0.0.1` kèm 6 asset (Setup.exe, `.appxbundle`, `YomiHub-Project-Test.cer`, 3 Portable zip) với bảng dung lượng + SHA-256 trong `README.md`.
- Bản tiếp theo đề xuất: **0.0.2** gồm giải nén .7z/.rar, GameBanana, FPS Unlocker, shortcut từng game, tự cập nhật tại chỗ.

## Trạng thái bàn giao 0.0.4
- Mã nguồn + 11 extension (4 mới, 1.0.1). Build MSVC 3 kiến trúc sạch, ký Yomi-Project; selftest ALL PASSED (33 mục); Linux AppImage + tar.gz.
- Kiểm thử UI Portable (27:30 video) + Setup + MSIX (chủ dự án bấm UAC) đạt; 3 lỗi UI tìm thấy (2 đã sửa, 1 nhỏ vào ROADMAP #19).
- Còn treo: chạy thử Wine thật (cần distro WSL/ máy Linux), ARM64/Win7 thật, FPS HSR/HI3 + mod asset với game thật, nhánh AyakaMods khi bật NSFW (chủ dự án tự thử).


## Trạng thái bàn giao 0.0.5
- Mã nguồn + 12 extension (gta5 mới; wuwa/zzz 1.0.3; còn lại 1.0.2) + kho website + 7-Zip đi kèm. Build MSVC 3 kiến trúc sạch, ký Yomi-Project; selftest ALL PASSED (60 mục/kiến trúc); Linux AppImage + tar.gz.
- Kiểm thử UI Portable (video + ảnh) đạt; 9 lỗi QA tìm thấy và đã sửa.
- Còn treo: kiểm thử bản cài Setup/MSIX (cần chủ dự án bấm UAC); Win7/ARM64/Wine thật; Release GitHub (proxy Claude chặn tạo Release → giao Antigravity `/swarm`).

## Trạng thái bàn giao 0.0.8 (30/11/2026)
- Đã phát hành v0.0.8; mã trên `main` khớp build 5. Website, Mod-Fix, Model-Importer, 12 extension đã có CREDITS.md.
- Chưa kiểm trên: Windows 7 thật, ARM64 thật, Linux thật (Wine), FPS trên game thật; không có thiết bị ngoài khi QA.
- Dữ liệu kiểm thử 0.0.8 đã lên `tests/test app/` và đã xoá khỏi máy.
