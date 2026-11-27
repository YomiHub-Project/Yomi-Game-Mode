# 04 — Bài học kỹ thuật (0.0.1)

1. **Win7 và TLS:** WinHTTP trên Win7 cần ép `WINHTTP_OPTION_SECURE_PROTOCOLS` = TLS1.2 (và máy cần KB3140245). Nên thử TLS1.2|1.3 trước, lỗi thì lùi về TLS1.2|1.1.
2. **Proxy:** dùng `WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY (4)` trên Win8.1+, lỗi thì lùi về DEFAULT_PROXY.
3. **API mới:** mọi API sau Win7 (`IsWow64Process2`, `DwmSetWindowAttribute` 19/20, `SetProcessDpiAwarenessContext`) phải nạp động. Sau khi build, quét import bằng `objdump -p` để chắc chắn.
4. **mingw và msvcrt:** bản x86/x64 của Ubuntu mingw link `msvcrt.dll`, nên chạy được Win7. llvm-mingw dùng UCRT, chỉ dùng cho ARM64 (Win10+).
5. **Zip Unicode:** `fopen` của miniz không mở được đường dẫn có dấu. Phải dùng `mz_zip_reader_init` + `m_pRead` callback trên `HANDLE` (CreateFileW). Tên entry: nếu có cờ bit 11 hoặc là UTF-8 hợp lệ thì đọc UTF-8, ngược lại đọc CP437. Phải chặn `..`, `:`, đường dẫn tuyệt đối (zip-slip).
6. **Dark mode Win32:** ListView dùng `SetWindowTheme(L"DarkMode_Explorer")`. Header phải custom-draw (`NM_CUSTOMDRAW` → `SetTextColor`). Progress bar phải bỏ theme (`SetWindowTheme(pb,L"",L"")`) thì `PBM_SETBARCOLOR`/`PBM_SETBKCOLOR` mới có tác dụng. Thanh tiêu đề dùng DWM attribute 20 (lùi về 19).
7. **Nút disabled:** màu phải tách hẳn khỏi trạng thái bật (nền pha 22% accent, chữ `subtext`).
8. **Cửa sổ modeless:** khi đóng phải `SetForegroundWindow(MainWindow())`, nếu không cửa sổ chính sẽ bị app khác che.
9. **Gói importer** (lấy từ mã XXMI): tên asset `GIMI-PACKAGE-v*.zip`, `SRMI-TEST-PACKAGE-v*.zip`, `XXMI-PACKAGE-v*.zip`. bo3b/3Dmigoto chỉ lấy thư mục con `x64`. Phiên bản đọc từ `Core/<IMP>/main.ini` (`global $version`), riêng WWMI đọc `WuWa-Model-Importer.ini`.
10. **Logo bên thứ ba:** không tải về để đóng gói. Dùng `PrivateExtractIconsW`/`ExtractIconExW` trên exe game của người dùng lúc chạy.
11. **Chữ tiếng Việt trong nguồn:** lưu UTF-8 không BOM và biên dịch với `-finput-charset=UTF-8` (GCC) / `/utf-8` (MSVC).
