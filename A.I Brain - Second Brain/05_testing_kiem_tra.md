# 05 — Kiểm thử

## Tự động
- `YomiGameModLauncher.exe --selftest [--exit]`: kết quả ghi vào Nhật ký (`SELFTEST PASS/FAIL`, `SELFTEST RESULT`). Exit code bằng số lỗi.
- Quét tương thích Win7: `x86_64-w64-mingw32-objdump -p <exe> | grep "DLL Name"`. Không được có `api-ms-win-*` trong bản x86/x64, và không được có API sau Vista/7 trong bảng import.

## Thủ công (Windows thật, qua computer use)
- Thư mục `QA/` chứa các script:
  - `1_BAT_DAU_QUAY_VIDEO.bat`: ffmpeg gdigrab, 12 fps, x264 crf30, ra `.mkv`.
  - `9_DUNG_QUAY_VIDEO.bat`: dừng quay.
  - `2_CHAY_PORTABLE_SELFTEST.bat`, `3_CHAY_PORTABLE.bat`, `5_SELFTEST_X86.bat`.
  - `4_CAI_DAT_SETUP_VA_APPX_ADMIN.bat`: tự nâng quyền, chủ dự án phải bấm UAC.
  - `8_DONG_APP.bat`.
- Mod mẫu: `Output/QA/testmods/` (zip tên tiếng Việt có ini + preview, zip thứ hai, file `.7z` giả để thử nhánh lỗi).
- Danh sách kiểm (0.0.1, tất cả Đạt):
  - Nhật ký: làm mới, sao chép, xuất, đóng. Dự án GitHub. Kiểm tra cập nhật. Đổi ngôn ngữ, đổi giao diện, các toggle. Chia sẻ nhật ký.
  - Cài 7 importer thật. Nhập zip, preview, phím tắt. Bật/tắt (DISABLED trên đĩa). Tìm kiếm. Preset lưu/áp dụng. Tắt tất cả.
  - `.7z` báo lỗi. Tự dò game. Chọn file game. Xoá mod vào Thùng rác. Mở thư mục. Tách biệt game.
- Video lưu ở `Output/QA/video/`. Ảnh chụp được trích từ video bằng ffmpeg, lưu ở `Output/QA/screenshots/`.

## Lưu ý
- Exe portable chạy từ thư mục bất kỳ vẫn cấp quyền computer use được theo **tên process** (`yomigamemodlauncher.exe`, xin quyền sau khi app đã mở).
- File Explorer chỉ được cấp mức "click": nhấp đúp mở được file `.bat` nhưng **không gõ phím được** (F5 bị chặn, phải bấm nút Refresh).
- Hộp thoại UAC thì AI không bấm được, chủ dự án phải tự bấm.

## Bài học 0.0.1 (bổ sung)
- **Màn hình bảo mật UAC làm ffmpeg gdigrab dừng quay.** Phải bắt đầu quay lại **sau** khi đã bấm UAC.
- App MSIX không cấp quyền computer use được: cửa sổ bị che, tên hiện "(name withheld)". Muốn kiểm chứng thì chạy `QA/7b_XAC_MINH_BAN_CAI.bat` (Get-Process Path, Get-AppxPackage) và dùng video ghi màn hình thật.
- Shortcut Start Menu mới cài chưa xuất hiện ngay trong danh sách app của computer use. Hãy chạy exe bằng `.bat` rồi xin quyền theo tên process (`yomigamemodlauncher.exe`, bundleId là đường dẫn Program Files).


## Danh sách kiểm thử 0.0.2 (bổ sung)
- `--selftest --exit` x86/x64 (24 mục). Quét import bằng trình đọc PE (subsystem 6.1, không API Win8+).
- Portable x64 (Explorer → `QA\1_BAT_DAU_QUAY_VIDEO.bat`, `QA\3_CHAY_PORTABLE.bat`): Tìm mod GameBanana (tự hiện mới nhất, ảnh, cột Lượt tải/xem), Tải & cài (mod nhiều tệp → menu chọn; .rar), FPS Unlocker bật + cài, game giả `Output\QA\fakegame\Tower of Fantasy\Hotta\Binaries\Win64\QRSL.exe` → tab .pak nhập/tắt (.disabled), nhập .7z (tạo từ `src/selftest_7z.inc`), Tạo shortcut, Extension (kiểm tra cập nhật / tắt-bật), Đổi thư mục lưu trữ → `Output\QA\Kho mod mới` + Khôi phục mặc định, Kiểm tra cập nhật, Dự án GitHub.
- Bản cài: `QA\4_CAI_DAT_SETUP_VA_APPX_ADMIN.bat` (chủ dự án bấm UAC) → `6_`, `7_`, `7b_`, `8_`, `9_`. MSIX: kiểm tra Tìm mod Nexus (ToF).
- Hộp thoại file trong app: chỉ gõ được ở ô **File name**; ô "Folder" và thanh địa chỉ bị chặn → điều hướng bằng nút Up + chọn thư mục.
