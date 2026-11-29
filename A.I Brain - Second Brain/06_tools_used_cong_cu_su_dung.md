# 06 — Công cụ sử dụng

| Công cụ | Vai trò |
|---|---|
| mingw-w64 GCC 13.2 | Build x86/x64 (msvcrt, Win7) |
| llvm-mingw 20261117 | Build ARM64 (UCRT) |
| MSVC v143 (VS Build Tools trên máy chủ) | Antigravity build kiểm tra chéo |
| NSIS 3.09 | Setup.exe |
| Windows SDK 10.0.26100 (makeappx, signtool) | .appxbundle |
| OpenSSL | Chứng chỉ ký thử nghiệm |
| ImageMagick | app.ico (16→256), tile MSIX |
| ffmpeg 9.0.2 (`tools/ffmpeg.exe`, giải nén từ `D:\\A.I Project\\yh\\ffmpeg.zip`) | Quay video kiểm thử |
| Claude computer use | Bấm thử UI, đọc clipboard, điều khiển Antigravity |
| Google Antigravity `/swarm` | Viết module theo SPEC |
| VS Code, GitHub Desktop, Git | Biên tập, đồng bộ repo |
| miniz (MIT) | Giải nén zip |

| appimagetool (AppImage/appimagetool continuous) + type2-runtime | AppImage Linux (0.0.4) |
| Kron4ek/Wine-Builds 10.0 | Tải được nhưng **không được chạy** trong container (bị chặn) |
| Trình duyệt tích hợp (Claude) | Gọi GameBanana API `Util/Search/Results?_sModelName=Game` để lấy mã game khi proxy chặn curl |

| 7-Zip 26.06 (ip7z/7zip, nmake MSVC) | `7z\7zz.exe` đi kèm app (0.0.5) |
| Pillow + ImageMagick | Logo extension PNG 128 px từ webp/avif/jpg (0.0.5) |
| python-markdown | `docs/EXTENSION_GUIDE.html` (0.0.5) |


## 0.0.6
- ChatGPT Codex (app ChatGPT, computer use) — tác nhân phụ khi Antigravity hết hạn mức.
- nayuki/QR-Code-generator (MIT) — `third_party/qrcodegen`.
- Git for Windows `C:\Program Files\Git\cmd\git.exe` + thông tin đăng nhập đã lưu → tạo Release qua GitHub API (PowerShell `Invoke-RestMethod`). Không có `gh` trên máy chủ dự án.
