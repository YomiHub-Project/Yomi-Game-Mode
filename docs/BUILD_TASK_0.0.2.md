# Nhiệm vụ BUILD + ĐÓNG GÓI 0.0.2 (Claude giao Antigravity, 28/11/2026)

Thư mục: `D:\A.I Project\A.I Project - Game Mode\Game Mod Launcher\`. Claude đã cập nhật: `build.sh` (đủ 19 tệp src + LZMA SDK + `-lcrypt32`),
phiên bản 0.0.2 ở `res/app.rc`, `res/app.manifest`, `installer/*.nsi`, `appx/stage/*/AppxManifest.xml` (thêm App Execution Alias), `appx/BUILD_APPXBUNDLE.bat`, `package.sh`.

## Việc cần làm (trên Windows, dùng toolchain có sẵn trên máy)
1. Viết `tools_src\BUILD_WIN_0.0.2.bat` (tương đương `build.sh` + `package.sh`) và chạy nó. Ghi toàn bộ log vào `build\BUILD_LOG_0.0.2.txt`.
   - Danh sách nguồn, cờ biên dịch, thư viện: lấy đúng theo `build.sh` (C++17, `-Os`, `-D_WIN32_WINNT=0x0601`, `-municode -mwindows -static -s -Wl,--gc-sections`, `/utf-8` nếu MSVC).
   - Ra: `build\YomiGameModLauncher-x86.exe`, `-x64.exe`, `-arm64.exe`, `build\YomiLoader64.exe`.
   - **Ưu tiên MinGW-w64 bản runtime msvcrt** cho x86/x64 (chạy được Win7). Nếu chỉ có UCRT thì vẫn build nhưng ghi rõ trong log.
     ARM64: llvm-mingw hoặc MSVC ARM64 nếu có; không có thì ghi rõ "thiếu toolchain ARM64" (không bỏ qua im lặng).
   - Sau build: `objdump -p` từng exe, liệt kê DLL import; báo nếu có `api-ms-win-*` hoặc `ucrtbase.dll` ở x86/x64.
2. Nếu có lỗi biên dịch/liên kết: **sửa được ở mọi tệp** (giai đoạn tích hợp), nhưng ghi từng lỗi + cách sửa vào `docs/HANDOFF_ANTIGRAVITY.md` mục "Tích hợp 0.0.2".
3. Chạy `build\YomiGameModLauncher-x64.exe --selftest` (và x86), dán kết quả vào log.
4. Đóng gói vào `Output\`:
   - `YomiGameModLauncher-0.0.2-Setup.exe` bằng NSIS (`makensis installer\YomiGameModLauncher.nsi`). Không có NSIS → cài bằng `winget install NSIS.NSIS`.
   - `YomiGameModLauncher-0.0.2-Portable-{x86,x64,arm64}.zip` giống `package.sh` (có `portable.txt`, `README_PORTABLE.txt`, `LICENSE`, `YomiLoader64.exe`).
   - Chép exe vào `appx\stage\<arch>\` rồi chạy `appx\BUILD_APPXBUNDLE.bat` → `Output\YomiGameModLauncher-0.0.2.appxbundle` (đã ký).
   - Xoá các tệp 0.0.1 cũ trong `Output\` sang `Output\old_0.0.1\` (không xoá hẳn).
5. Không push GitHub (Claude làm). Append 1 dòng vào `PROGRESS_TIEN_DO.md` mỗi ≤5 phút. Xong ghi `ANTIGRAVITY BUILD 0.0.2 DONE` cuối HANDOFF kèm kích thước + SHA-256 các tệp Output.
