# 03 — Build & phát hành

## Build (Linux / container)
```bash
apt-get install -y mingw-w64 nsis osslsigncode imagemagick
# llvm-mingw cho ARM64: https://github.com/mstorsjo/llvm-mingw/releases (ucrt-ubuntu-22.04-x86_64)
LLVM_MINGW=/path/llvm-mingw ./build.sh all   # build/YomiGameModLauncher-{x86,x64,arm64}.exe + YomiLoader64.exe
./package.sh                                 # Output/: Setup.exe, 3 Portable zip; cập nhật appx/stage/*
```
- Cờ quan trọng: `-D_WIN32_WINNT=0x0601 -static -s -Os -ffunction-sections -Wl,--gc-sections -municode -mwindows -finput-charset=UTF-8`.
- miniz: `third_party/miniz/miniz_all.c`, kèm `-DMINIZ_NO_STDIO -DMINIZ_NO_TIME`. Dùng callback HANDLE nên đọc được đường dẫn Unicode.

## MSIX (.appxbundle) — trên Windows
- Nhấp đúp `appx\\BUILD_APPXBUNDLE.bat`. Script dùng Windows SDK `10.0.26100.0\\x64\\makeappx.exe` (pack ×3, rồi bundle) và `signtool sign /fd SHA256 /f appx\\cert\\YomiHub-Project-Test.pfx`.
- `Publisher` trong `AppxManifest.xml` **phải trùng** với subject của chứng chỉ (`CN=YomiHub-Project`).
- `signtool verify` báo "root not trusted" là bình thường với chứng chỉ tự ký.
- Log nằm ở `appx/build_appx_log.txt`.

## Bộ cài .exe (NSIS)
- `installer/YomiGameModLauncher.nsi`: một Setup duy nhất chứa cả 3 exe, tự chọn theo `${IsNativeARM64}` / `${RunningX64}`. Hỗ trợ Win7 SP1+, cài im lặng bằng `/S`.
- Gỡ cài đặt: tuỳ chọn xoá dữ liệu người dùng (mặc định giữ lại).

## Portable
- Zip có thêm `portable.txt`. Khi có file này, dữ liệu nằm trong `Data\\` cạnh exe.

## Phát hành GitHub
- Các tác nhân A.I (Claude, Antigravity, Copilot, Codex…) được chủ dự án cấp quyền trực tiếp đẩy toàn bộ mã nguồn, tài liệu, tệp phát hành trong `Output/` và tạo/tải asset lên GitHub Releases của kho `https://github.com/YomiHub-Project/Yomi-Game-Mode` (không cần chờ thao tác thủ công từ chủ dự án).
- Tag `vX.Y.Z`. Asset gồm: Setup.exe, .appxbundle, `Yomi-Project.cer` (từ 0.0.3; trước đó `YomiHub-Project-Test.cer`), 3 Portable zip.
- README có link `releases/download/vX.Y.Z/<tệp>`, dung lượng chính xác và bảng SHA-256. Sau khi tải lên phải kiểm tra lại số lượng và dung lượng asset.
- **Không** commit `appx/cert/*.pfx`, `pfx_password.txt`, mật khẩu, `build/obj-*`, `Output/QA/*/Data`, và video/ảnh chụp màn hình QA cá nhân.

## Ký số & nhà phát hành (từ 0.0.3)
- Publisher hiển thị: **Yomi-Project** (`CompanyName` trong `res/*.rc`, `!define PUBLISHER` trong NSIS, `PublisherDisplayName` MSIX). Danh tính MSIX: `Publisher="CN=Yomi-Project"` — phải trùng subject chứng chỉ.
- Chứng chỉ ký mã tự ký: `appx\cert\Yomi-Project.pfx` + `pfx_password_yomi.txt` (**không commit**, đã có trong `.gitignore`), công khai `Yomi-Project.cer` (thumbprint SHA1 `E330883B1EC6CEB57078EC2AC444E044D2E3081E`, hạn 28/11/2036).
- `build_win_impl.ps1` ký 4 exe ngay sau build (`tools_src\sign_file.ps1`, signtool `/fd SHA256 /tr http://timestamp.digicert.com /td SHA256`); NSIS ký Setup (`!finalize`) + Uninstall (`!uninstfinalize`); `BUILD_APPXBUNDLE.bat` ký MSIX. Chế độ `BUILD_WIN_0.0.3.bat package` chỉ đóng gói lại (dùng exe đã ký trong `build\`).
- Muốn Windows mọi máy hiện "Verified publisher" không cần cài `.cer`: thay `.pfx` bằng chứng chỉ OV/EV thương mại hoặc dùng Azure Trusted Signing (việc của chủ dự án).

## Linux (từ 0.0.4)
- `tools_src/package_linux.sh 0.0.4` (chạy trong container Claude, cần `unzip`; AppImage cần `APPIMAGETOOL=/path/appimagetool` + `APPIMAGE_EXTRACT_AND_RUN=1`): lấy `Output/…-Portable-x64.zip` → `Output/YomiGameModLauncher-<v>-Linux-x86_64.tar.gz` + `…-x86_64.AppImage`.
- Tệp từ NTFS có quyền 0700 → script `chmod -R u=rwX,go=rX` (appimagetool từ chối nếu không).
- Asset Release 0.0.4: 8 tệp (Setup, appxbundle, cer, 3 Portable, AppImage, tar.gz).


## Build 0.0.5
- `tools_src\BUILD_WIN_0.0.5.bat all` (không còn `builtin_ext.inc`; thêm `fomod.cpp`; staging `build\7z\7zz.exe` trước selftest; đóng gói `7z\` + `docs\EXTENSION_GUIDE.html` vào Setup/Portable/MSIX).
- 7-Zip: `D:\A.I Project\GitHub\7zip` tag 26.06 → `CPP\7zip\Bundles\Alone2`: `nmake NEW_COMPILER=1 MY_STATIC_LINK=1 MY_CONSOLE=1 SUB_SYS_VER=1 MY_SUB_SYS_VER=6.01` (x86/x64), ARM64 thêm `NO_ASM_GNU=1`; kết quả `third_party\7zip\bin\<arch>\7zz.exe` + `License.txt` + `readme.txt`, ký Yomi-Project.
- Kiểm tra nhanh lõi Claude: nhấp đúp `QA\CHECK_CLAUDE_CORE.bat` → `build\CHECK_CLAUDE_CORE.txt`.
- Linux: `APPIMAGETOOL=… APPIMAGE_EXTRACT_AND_RUN=1 tools_src/package_linux.sh 0.0.5` (đã sửa `cp -rf` cho thư mục con).
- `docs/EXTENSION_GUIDE.html` sinh bằng `python3 tools_src/gen_guide_html.py` (sau mỗi lần sửa .md).
- Asset Release 0.0.5: 8 tệp (Setup, appxbundle, cer, 3 Portable, AppImage, tar.gz).


## 0.0.6
- Build: nhấp đúp `tools_src\BUILD_WIN_0.0.6.bat` trong Explorer (KHÔNG chạy qua sandbox Codex/Antigravity: signtool timestamp + `Get-AuthenticodeSignature` lỗi). ~6 phút; log `build\BUILD_LOG_0.0.6.txt` phải có `[selftest-x64] exit=0`, `[selftest-x86] exit=0`, `==== BUILD_WIN_0.0.6 COMPLETED SUCCESSFULLY ====`.
- `sign_file.ps1`: signtool chạy với `ErrorActionPreference=Continue`, thử DigiCert → Sectigo → ký không timestamp.
- Gói Linux trong container: chép Portable x64 vào `Output/`, `APPIMAGETOOL=/home/claude/tools/appimagetool APPIMAGE_EXTRACT_AND_RUN=1 bash tools_src/package_linux.sh <ver>`.
- Release: `QA\40_TAO_RELEASE_006.bat` (sửa số phiên bản trong `.ps1` cho bản sau) — tạo Release, tải tệp, kiểm tra `digest` = SHA-256 cục bộ, `latest`.

### 0.0.7
- `BUILD_WIN_0.0.7.bat` còn build thêm `tools\FpsUnlock\unlockfps.exe` (x64, ký số) từ `third_party/genshin-fps-unlock`; `tools/` nằm trong `.gitignore` → `git add -f tools/FpsUnlock/LICENSE tools/FpsUnlock/README.txt` (không commit exe).
- Sau QA có sửa mã thì **build lại toàn bộ** rồi mới phát hành; SHA-256 trong README/Release phải lấy từ build cuối (`build\BUILD_LOG_0.0.7.txt`, cuối log).
- Video QA tải lên GitHub: cắt bỏ đoạn chỉ có cửa sổ chat, làm mờ khung chat nổi và tên tài khoản (ffmpeg `crop+boxblur+overlay`, chia đoạn ≤ 160 s vì lệnh device_bash tối đa 180 s và tiến trình nền bị dừng khi lệnh kết thúc).

### 0.0.8
- Build: nhấp đúp `tools_src\BUILD_WIN_0.0.8.bat` (MSVC 2022 `/MT`, x64/x86/arm64, ký `CN=Yomi-Project`, selftest x64/x86). Danh sách nguồn trong `build_win_impl.ps1` và `build.sh` phải thêm `importers`, `credits`.
- `tools_src/check_imports.py`: quét bảng import PE của mọi exe, báo hàm không có trên Windows 7 (0.0.8: 6/6 exe đạt).
- `tools_src/gen_credits.py`: sinh `src/credits_data.inc`, `docs/CREDITS.md`, CREDITS.md cho repo khác, trang website.
- Release tạo bằng `QA\40_TAO_RELEASE_008.bat` hoặc do Codex qua GitHub Desktop; luôn đối chiếu SHA-256 tệp trên Release với build cuối.

## 0.0.9
- Windows: `tools_src\BUILD_WIN_0.0.9.bat` (x86/x64/ARM64 + NSIS + appx + MSI qua `make_msi_0.0.9.ps1`, WiX ở `tools\wix`). Android: `gradlew :app:assembleRelease` với JAVA_HOME = JBR của Android Studio, ANDROID_HOME = SDK; 3 APK ký v1+v2/v3 (keystore không commit). Linux: `tools_src/package_linux.sh` trong container với `APPIMAGETOOL`, `APPIMAGE_EXTRACT_AND_RUN=1`.
- Release: `QA\40_TAO_RELEASE_009.bat` (15 tệp, gồm `SHA256SUMS_v0.0.9.txt`), kiểm tra `digest` từng asset trong log.
