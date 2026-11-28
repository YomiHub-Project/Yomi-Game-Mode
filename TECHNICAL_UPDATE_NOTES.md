# Yomi-Game Mod Launcher — Ghi chú kỹ thuật cập nhật

**BẮT BUỘC ĐỌC TRƯỚC MỖI LẦN CẬP NHẬT.**

Chủ dự án yêu cầu tạo và duy trì tài liệu này từ ngày 25/10/2026. Quy định này cũng được ghi trong `AGENTS.md` ở gốc dự án. Mỗi người hoặc tác nhân tự động cập nhật ứng dụng phải đọc toàn bộ tài liệu này cùng thư mục `A.I Brain - Second Brain`, kiểm tra trạng thái hiện tại và bổ sung kết quả sau khi làm việc.

Mỗi lần cập nhật phải ghi đủ 6 mục:
1. Hạng mục đã sửa / thêm
2. Lỗi phát hiện
3. Dòng lệnh / tệp đã sửa
4. Công cụ đã dùng
5. Kết quả kiểm thử
6. Ngày thực hiện

---

## Phiên bản 0.0.1 — 27/11/2026 (bản đầu tiên)

**Người thực hiện:** Claude (Anthropic, Opus 5.5) điều phối, tích hợp, build, đóng gói và kiểm thử. Google Antigravity (Orchestrator Gemini 4 Neon High, chế độ `/swarm`) viết khoảng 70% số module được giao.

**Nguồn yêu cầu:** Google Sheets "Project - Yomi-Game Mod Launcher" (các sheet Feature Check, Update, Website Update) và "Project GitHub" (mục XXV).

**Thời gian:** 22:54 → khoảng 23:50 ngày 27/11/2026 (UTC+7).

### 1. Hạng mục đã thực hiện

| # | Hạng mục (theo sheet Update) | Trạng thái | Tệp |
|---|---|---|---|
| 1 | Quét và gộp các project XXV (GIMI, HIMI, SRMI, WWMI, ZZMI, EFMI, ToF, Integrated Mod Manager ×2, XXMI Launcher, Nexus Mods App, XXMI Installer, HoyoModManagerGo, 3Dmigoto) thành Yomi-Game Mod Launcher | Xong phần lõi. Phần còn lại ghi trong `docs/ROADMAP.md` | toàn bộ `src/`, `loader/` |
| 2 | Ứng dụng native | Xong: C++17 + Win32 API, không runtime ngoài | `src/*` |
| 3 | Các game phân biệt nhau, không lẫn lộn | Xong: mỗi game có Importer, Mods, Presets, cấu hình, màu nhấn riêng. Selftest có kiểm tra điều này | `src/games.cpp`, `src/config.cpp` |
| 4 | Logo ứng dụng = `Yomi-Logo/Yomi-Game Mode.png` | Xong: `res/app.ico` (16→256 px), dùng cho exe, bộ cài và tile MSIX | `res/` |
| 5 | README theo mẫu Standard (The-Documentation-Compendium) | Xong | `README.md` |
| 6 | Cài đặt chung kiểu Aniyomi/Mangayomi/Nekoyomi + mục Giới thiệu đủ 8 chức năng | Xong | `src/ui_settings.cpp` |
| 7 | Kiểm tra cập nhật theo các link trong sheet Website Update | Xong: GitHub API `releases/latest` của repo `YomiHub-Project/Yomi-Game-Mode`, mở trang `/releases` | `src/net.cpp` |
| 8 | Ghi lỗi vào Nhật ký khi app treo hoặc không tải được mod | Xong: watchdog treo trên 5 s, crash + minidump, LOGE khi tải mod/cài/khởi chạy lỗi | `src/log.cpp`, `src/mods.cpp`, `src/packages.cpp` |
| 9 | Windows 7+ x86/x64/ARM: 3 bản `.appxbundle`, `.exe` cài đặt, portable | Xong | `installer/`, `appx/`, `package.sh` |
| 10 | Icon game | Lấy từ chính file exe game đã cài trên máy người dùng. Không đóng gói logo bên thứ ba (lý do bản quyền/thương hiệu) | `src/games.cpp` (`GameIcon`), `src/main.cpp` |

### 2. Lỗi phát hiện và đã sửa trong phiên

| # | Lỗi | Phát hiện bằng | Cách sửa (tệp / dòng) |
|---|---|---|---|
| 1 | `build.sh`: `local arch=$1 … obj="$OUT/obj-$arch"` báo *unbound variable* khi chạy `set -u` | Chạy build | Tách thành 2 lệnh `local` (`build.sh`, hàm `build_app`) |
| 2 | Repo miniz chưa được amalgamate, thiếu `miniz_export.h` | Biên dịch | Thêm `third_party/miniz/miniz_export.h` và `miniz_all.c` (gộp 4 tệp `.c` thành một đơn vị biên dịch) |
| 3 | Đóng dialog Dự án GitHub hoặc Nhật ký thì cửa sổ chính không được kích hoạt lại (bị Explorer che) | Kiểm thử UI (computer use) | `src/ui_settings.cpp`: thêm `SetForegroundWindow(MainWindow())` trong 2 nhánh `WM_DESTROY` |
| 4 | Nút chính "Khởi chạy + Mod" khi bị vô hiệu hoá trông vẫn như đang bật | Kiểm thử UI | `src/ui.cpp` `DrawRow`: nền `Blend(panel, accent, 0.22)`, chữ màu `subtext` khi disabled |
| 5 | Chữ trên header ListView gần như không đọc được ở chế độ Tối | Kiểm thử UI | `src/ui.cpp`: subclass ListView, xử lý `NM_CUSTOMDRAW` của header, `SetTextColor(Th().text)` |
| 6 | Thanh tiến trình màu trắng ở chế độ Tối | Kiểm thử UI | `src/ui_game.cpp`: thêm hàm `StyleProgressBar()` (bỏ visual style, `PBM_SETBKCOLOR`/`PBM_SETBARCOLOR` theo theme và màu game), gọi khi tạo và khi `WM_YOMI_THEME` |
| 7 | Danh sách "Dự án GitHub đã sử dụng" chứa 2 repo không thực sự được dùng (ZZZ mod-menu, ToF adult-enhancements) | Kiểm thử UI | `src/ui_settings.cpp`: xoá 2 dòng khỏi bảng dự án |
| 8 | Hai bên cùng ghi `PROGRESS_TIEN_DO.md` nên mất dòng tiến độ của Antigravity | Đối chiếu tiến độ | Ghi lại thủ công. Bài học được lưu trong A.I Brain (`09_…`): mỗi tác nhân chỉ append, không ghi đè file chung |
| 9 | Tar trên `device_bash` không ghi đè được file (không được phép xoá) | Đồng bộ | Dùng `tar --overwrite` |
| 10 | Script cài đặt dùng `^&` trong khối `( … )` nên không tự nâng quyền | Đọc lại script | Đổi thành `&` (`QA/4_CAI_DAT_SETUP_VA_APPX_ADMIN.bat`) |

### 3. Tệp và mã nguồn (0.0.1)

| Tệp | Người viết | Dòng | Nội dung |
|---|---|---|---|
| `src/core.h`, `src/ui.h` | Claude | 190 / 90 | Hợp đồng chung giữa các module |
| `src/main.cpp` | Claude | ~340 | Cửa sổ chính, sidebar 7 game, đơn thể (mutex), selftest, kiểm tra cập nhật khi khởi động |
| `src/ui.cpp` | Claude | ~470 | Theme Sáng/Tối, Row control (GDI+ khử răng cưa), VStack, InputBox |
| `src/games.cpp` | Claude | ~65 | Bảng 7 game, `GameIcon()` |
| `src/config.cpp` | Claude | ~140 | `config.ini` UTF-8, đường dẫn dữ liệu, chế độ Portable |
| `src/util.cpp` | Claude | ~360 | Tệp/chuỗi/shell, giải nén zip unicode-safe (miniz + HANDLE), chống zip-slip |
| `src/log.cpp` | Claude | ~185 | Nhật ký, crash handler + minidump, watchdog treo |
| `src/net.cpp` | Claude | ~320 | WinHTTP (ép TLS 1.2), JSON tối giản, GitHub Releases, kiểm tra cập nhật |
| `src/i18n.cpp` | Antigravity | 262 | 169 khoá Việt/Anh |
| `src/mods.cpp` | Antigravity | 772 | Quét mod, DISABLED, preview, phím tắt, nhập zip/thư mục, xoá, preset |
| `src/packages.cpp` | Antigravity | 1058 | Trạng thái và cài importer, d3dx.ini, tự dò game, khởi chạy |
| `src/ui_game.cpp` | Antigravity (+ sửa nhỏ của Claude) | ~1690 | Trang game |
| `src/ui_settings.cpp` | Antigravity (+ sửa nhỏ của Claude) | ~1040 | Cài đặt, Giới thiệu, Nhật ký, Dự án GitHub |
| `loader/yomiloader.cpp` | Antigravity | 537 | YomiLoader64.exe: hook / direct / cbt |
| `build.sh`, `package.sh`, `installer/*.nsi`, `appx/*` | Claude | — | Build và đóng gói |

### 4. Công cụ đã dùng
- **Biên dịch:** mingw-w64 GCC 13.2 (x86, x64), llvm-mingw 20261117 clang (ARM64), MSVC v143 (Antigravity build kiểm tra chéo trên máy chủ dự án: 0 lỗi, 0 cảnh báo).
- **Đóng gói:** NSIS 3.09 (Setup.exe), Python zipfile (portable), Windows SDK 10.0.26100 `makeappx.exe` + `signtool.exe` (MSIX), OpenSSL (chứng chỉ ký thử nghiệm `CN=YomiHub-Project`, RSA-3072, SHA-256, 5 năm), ImageMagick (icon, tile).
- **Kiểm thử:** Claude computer use trên Windows 11 build 26300 (máy `kiritokmn-lap`), ffmpeg 9.0.2 gdigrab (quay video), `--selftest`, `objdump` (quét import để xác nhận tương thích Win7).
- **Phối hợp:** Google Antigravity `/swarm`, VS Code, GitHub Desktop, File Explorer, Git.

### 5. Kết quả kiểm thử

**Tương thích:**
- Bản x86/x64 chỉ import `KERNEL32, USER32, GDI32, ADVAPI32, SHELL32, COMCTL32, COMDLG32, OLE32, UxTheme, dwmapi, gdiplus, WINHTTP, msvcrt`. API mới nhất là `GetTickCount64`, `RegGetValueW`, `SleepConditionVariableCS` (đều có từ Vista), nên chạy được Windows 7 SP1.
- Bản ARM64 dùng UCRT (có sẵn từ Windows 10).
- API mới hơn Win7 (`IsWow64Process2`, `DwmSetWindowAttribute` 19/20) được nạp động hoặc tự bỏ qua.

**Dung lượng:**

| Tệp | Dung lượng |
|---|---|
| exe x86 | 799 KB |
| exe x64 | 700 KB |
| exe ARM64 | 706 KB |
| YomiLoader64 | 388 KB |
| Setup.exe (gộp 3 kiến trúc) | 1,01 MB |
| Portable zip | 515–557 KB |
| .appxbundle | 1,93 MB |

**Selftest (Windows 11 build 26300):**
- Portable x64: ALL PASSED (0 lỗi).
- Portable x86 chạy qua WOW64: ALL PASSED, exit code 0.

**Kiểm thử thủ công bản Portable x64** (có ảnh chụp và video ffmpeg trong `Output/QA/`). Tất cả các mục dưới đây đều **Đạt**:

| Tính năng | Kết quả |
|---|---|
| Mở app, sidebar 7 game có màu nhấn riêng | Đạt |
| Nhật ký ứng dụng: Làm mới, Sao chép (đã đọc clipboard xác nhận), Xuất file (`exported-log-test.txt`), Đóng | Đạt |
| Dự án GitHub đã sử dụng (danh sách repo, cuộn) | Đạt |
| Kiểm tra cập nhật: repo chưa có Release (HTTP 404) nên báo "đang dùng phiên bản mới nhất (0.0.1)" | Đạt |
| Ngôn ngữ Việt ⇄ English đổi tức thì | Đạt |
| Giao diện Theo hệ thống → Sáng → Tối (gồm cả thanh tiêu đề) | Đạt |
| Toggle Xác nhận xoá, Chia sẻ nhật ký (menu 3 lựa chọn) | Đạt |
| Cài importer **thật** từ GitHub: XXMI-Libs v1.3.3, GIMI v8.9.4, SRMI v2.4.3, HIMI v1.0.2, WWMI v1.2.2, ZZMI v1.5.2, EFMI v1.5.1, 3Dmigoto v1.3.16 (ToF, dùng thư mục `x64`). Mỗi game một thư mục riêng | Đạt |
| `d3dx.ini [Loader]`: `target=<game exe>`, `loader=YomiLoader64.exe` | Đạt |
| Nhập mod `.zip` tên tiếng Việt, đọc phím `F5, UP`, 1 INI, 27 KB, ảnh preview GDI+ | Đạt |
| Bỏ tick thì thư mục đổi thành `DISABLED …` trên đĩa, tick lại thì khôi phục | Đạt |
| Lưu preset, Tắt tất cả, Áp dụng preset (mod được bật lại) | Đạt |
| Nhập `.7z` hiện thông báo lỗi rõ ràng và ghi `LOGE` vào Nhật ký | Đạt |
| Tự dò game: máy chưa cài Genshin nên báo "không tìm thấy". Hộp chọn file game mở và huỷ được | Đạt |
| Ô tìm kiếm lọc theo tên/phím | Đạt |
| Xoá mod bằng phím Delete: có hộp xác nhận, mod vào Thùng rác | Đạt |
| Mở thư mục Mods / Importer | Đạt |
| Tách biệt game: trang HSR trống mod/preset, trạng thái SRMI riêng | Đạt |

**Chưa kiểm thử trên máy thật:**
- Khởi chạy game kèm mod: chủ dự án yêu cầu chưa cần test game, máy cũng chưa cài game.
- Bản ARM64: không có thiết bị ARM.
- Windows 7 thật: chỉ xác nhận qua phân tích import.

**Bộ cài:**
- Setup.exe và `.appxbundle`: build và ký thành công (`makeappx` pack ×3, bundle, `signtool sign` → *Successfully signed*).
- Cài đặt thử cần quyền Administrator (UAC), xem mục 6.

### 5b. Bằng chứng kiểm thử
- **Video:** `Output/QA/video/yomi_qa_0.0.1_test_video.mp4`, dài 20 phút 06 giây, 1920×1080, 12 fps, quay bằng ffmpeg gdigrab, từ 23:18 đến khoảng 23:38.
  - Video và ảnh chụp chỉ lưu cục bộ và gửi cho chủ dự án, **không đưa lên repo công khai** vì có thể lộ thông tin cá nhân trên màn hình.
- **Ảnh chụp:** `Output/QA/screenshots/QA_01…QA_16.jpg`, trích từ video. Nội dung: dialog Dự án GitHub, Cài đặt sáng/tối, Xuất log, trang 7 game, cài importer, mod và preview, preset, hộp thoại lỗi `.7z`.
- **Log kiểm thử:** `Output/QA/exported-log-test.txt` (do chính tính năng Xuất nhật ký tạo ra), `appx/build_appx_log.txt`.

### 5c. Phát hành GitHub
- 23:47: push commit `97cfdd5` lên `main` của `YomiHub-Project/Yomi-Game-Mode` thành công. Đã kiểm tra lại qua API: 121 mục, `Output/` có đủ 6 tệp với dung lượng khớp từng byte, 13 tệp A.I Brain.
- **Release v0.0.1:** Ở phiên trước, API của phiên cũ trả về *"Creating, editing, or deleting releases is not permitted for this session type"* (HTTP 403) nên tạm chuẩn bị `TAO_RELEASE_v0.0.1.bat` và `Output/RELEASE_NOTES_v0.0.1.md`. **Cập nhật (28/11/2026):** Chủ dự án đã chính thức cấp quyền cho các tác nhân A.I trực tiếp đẩy toàn bộ mã nguồn, tài liệu, tệp `Output/` và tạo/tải tệp lên GitHub Releases trên `YomiHub-Project/Yomi-Game-Mode` (trừ `appx/cert/*.pfx`, mật khẩu và video/ảnh chụp màn hình cá nhân).
  - Các link tải trong README trỏ tới `releases/download/v0.0.1/…` kèm dung lượng byte chính xác và bảng SHA-256.
- **Cài thử Setup.exe và .appxbundle** (`QA/4_CAI_DAT_SETUP_VA_APPX_ADMIN.bat`, chủ dự án bấm UAC lúc 23:54): **Đạt**. Chi tiết ở mục 5d.

### 5d. Kiểm thử bản cài đặt (28/11/2026, 23:54–00:00)

**Setup.exe /S:**
- Cài đặt: exit 0, cài vào `C:\Program Files\Yomi-Game Mod Launcher` (tự chọn bản x64). Gỡ cài đặt được đăng ký ở `HKLM\…\WOW6432Node\…\Uninstall\YomiGameModLauncher` (DisplayVersion 0.0.1).
- Chạy app: selftest **ALL PASSED**, chế độ "Đã cài đặt", dữ liệu nằm ở `%LOCALAPPDATA%\YomiGameModLauncher`.
- Tính năng: cài GIMI 8.9.4 thành công, nhập mod `Second Test Mod.zip` (phím F6), kiểm tra cập nhật hoạt động, giữ đúng theme đã lưu.
- Xác minh 5 lỗi UI đã sửa:
  - Đóng dialog thì cửa sổ chính vẫn ở trên cùng.
  - Nút "Khởi chạy + Mod" khi bị khoá hiện màu xám rõ ràng.
  - Thanh tiến trình mang màu của game.
  - Header ListView đọc rõ ở chế độ Tối.
  - Danh sách dự án không còn 2 repo không dùng.

**.appxbundle:**
- Cài đặt: `certutil -addstore TrustedPeople` thành công, `Add-AppxPackage` thành công. Windows chọn gói **X64**, `SignatureKind: Developer`, `Status: Ok`.
- Chạy app: mở qua `shell:AppsFolder\YomiHub.YomiGameModLauncher_s2nzpqhm4qvqm!YomiGameModLauncher`. Tiến trình chạy từ `C:\Program Files\WindowsApps\YomiHub.YomiGameModLauncher_0.0.1.0_x64__s2nzpqhm4qvqm\`, tiêu đề cửa sổ "Yomi-Game Mod Launcher 0.0.1".
- Tự kiểm tra cập nhật khi khởi động: gặp HTTP 404 (chưa có Release) và xử lý êm.

**Bằng chứng:** `QA/install_log.txt`, `QA/verify_installed.txt`, video `Output/QA/video/yomi_qa_0.0.1_installed_builds_video.mp4` (1 phút 42 giây), ảnh `QA_INST_*.jpg`.

**Phát hiện thêm (ghi cho bản sau, chưa ảnh hưởng người dùng):**
- **ffmpeg gdigrab tự dừng quay khi UAC chuyển sang màn hình bảo mật.** Hai bản ghi trước đều dừng đúng lúc UAC hiện lên. Phải quay lại sau khi đã bấm UAC.
- NSIS 32-bit ghi khoá gỡ cài đặt vào nhánh WOW6432Node, shortcut nằm trong Start Menu của người dùng hiện tại. Windows vẫn hiển thị app trong Apps & features. Bản 0.0.2 nên dùng `SetRegView 64` và `SetShellVarContext all` cho x64/ARM64.
- Bản MSIX full-trust trên Windows 11 ghi vào chung `%LOCALAPPDATA%\YomiGameModLauncher` với bản cài bằng Setup, nên hai bản dùng chung dữ liệu. Đây là hành vi chấp nhận được.

### 6. Ghi chú phát hành và việc cần làm tiếp
- **Chứng chỉ:** `.appxbundle` được ký bằng chứng chỉ tự ký. Người dùng phải cài `YomiHub-Project-Test.cer` vào *Local Machine → Trusted People* trước khi cài.
  - File `.pfx` và mật khẩu chỉ lưu cục bộ ở `appx/cert/` và **không** đưa lên GitHub.
  - Muốn cài không cần bước này thì phải dùng chứng chỉ code-signing thương mại hoặc Microsoft Store.
- **Windows 7:** cần KB3140245 (TLS 1.2 cho WinHTTP) để tải gói từ GitHub.
- **Lộ trình:** các tính năng chưa làm được ghi trong `docs/ROADMAP.md` (.7z/.rar, GameBanana, FPS Unlocker, overlay, loadout kiểu Nexus, app đồng hành Android, …).

---

## 28/11/2026 — Đồng bộ GitHub, phát hành Release v0.0.1 & cập nhật quyền A.I Brain

**Người thực hiện:** Google Antigravity (`/swarm`: `w-docs-brain` cập nhật tài liệu & A.I Brain; `w-gh-publisher` đồng bộ GitHub & phát hành Release `v0.0.1`).

### 1. Hạng mục đã sửa / thêm
- Tính kích thước byte chính xác và mã kiểm tra SHA-256 cho toàn bộ 6 tệp phát hành trong `Output/`.
- Cập nhật `README.md`: giữ nguyên cấu trúc mẫu Standard, kiểm chứng 6 liên kết `releases/download/v0.0.1/<filename>` + liên kết `releases`, bổ sung dung lượng byte chính xác và bảng kiểm tra toàn vẹn SHA-256.
- Cập nhật A.I Brain (`00_`, `03_`, `11_`, `12_`) và `AGENTS.md` (cả bản gốc dự án và bản trong `Game Mod Launcher/`) ghi nhận chính thức quyền cho mọi tác nhân A.I tải toàn bộ mã nguồn, tài liệu, tệp `Output/` và tạo/tải tệp lên GitHub Releases của `YomiHub-Project/Yomi-Game-Mode` (trừ `appx/cert/*.pfx`, mật khẩu và video/ảnh chụp màn hình cá nhân).
- Đồng bộ nguyên vẹn 13 tệp từ `A.I Brain - Second Brain/` sang `Game Mod Launcher/A.I Brain - Second Brain/`.
- Cập nhật `TECHNICAL_UPDATE_NOTES.md` (mục 5c + phụ lục 6 mục này) và append 1 dòng vào `PROGRESS_TIEN_DO.md`.

### 2. Lỗi phát hiện
- Không phát hiện lỗi mới trong khâu tài liệu/kiểm tra băm. Ghi nhận lại bối cảnh trước đó: mục 5c trước đây phản ánh giới hạn HTTP 403 của phiên cũ khi tạo Release, nay đã được chủ dự án cấp quyền trực tiếp cho các tác nhân A.I thực hiện phát hành Release.

### 3. Dòng lệnh / tệp đã sửa
- Đọc & tính hash bằng PowerShell (`Get-FileHash -Algorithm SHA256`, `Get-Item`).
- Các tệp đã sửa:
  - `Game Mod Launcher/README.md`
  - `A.I Brain - Second Brain/00_README_READ_FIRST_DOC_TRUOC.md`
  - `A.I Brain - Second Brain/03_build_release_xay_dung_ban_phat_hanh.md`
  - `A.I Brain - Second Brain/11_project_handover_process_quy_trinh_ban_giao_du_an.md`
  - `A.I Brain - Second Brain/12_session log_nhat_ky_phien_lam_viec.md`
  - `Game Mod Launcher/A.I Brain - Second Brain/*` (đồng bộ nguyên vẹn 13 tệp)
  - `AGENTS.md` và `Game Mod Launcher/AGENTS.md`
  - `Game Mod Launcher/TECHNICAL_UPDATE_NOTES.md`
  - `Game Mod Launcher/PROGRESS_TIEN_DO.md`

### 4. Công cụ đã dùng
- PowerShell (`Get-FileHash`, `Get-Item`, `Copy-Item`), bộ công cụ chỉnh sửa tệp của Google Antigravity `/swarm`.

### 5. Kết quả kiểm thử
- Xác minh toàn bộ 6 tệp trong `Output/` khớp kích thước byte và SHA-256:
  - `YomiGameModLauncher-0.0.1-Setup.exe`: `1011822` bytes (`561848e0075d0589eea4ffdba89bef79456d742cfa161edf68116ccb8dfbcada`)
  - `YomiGameModLauncher-0.0.1.appxbundle`: `1933636` bytes (`3817629fff51a43860e0dbde714f58b21363e1badf3f3552673b0de9d360972d`)
  - `YomiHub-Project-Test.cer`: `1083` bytes (`b674b186bab2f1fb6aa31e9b4c1984cfdeea683d7f1107235790a616579fc016`)
  - `YomiGameModLauncher-0.0.1-Portable-x64.zip`: `524485` bytes (`2957582e76b5f5a0e0ef7b0d5b9601a27174d0d9151fcd0e73ae29551a32f369`)
  - `YomiGameModLauncher-0.0.1-Portable-x86.zip`: `556983` bytes (`ded47d4a80339942560f048fa5042d88e49cc1d8ad828275912530c01246dd51`)
  - `YomiGameModLauncher-0.0.1-Portable-arm64.zip`: `514980` bytes (`6d1cb7ad8480ae5e259d34c3f0ddd260b518d410f1280b852cd3e36770f8e430`)
- Kiểm tra đồng bộ 13 tệp giữa `A.I Brain - Second Brain/` và `Game Mod Launcher/A.I Brain - Second Brain/` khớp 100% SHA-256; mọi tệp đều lưu dạng UTF-8 không BOM.

### 6. Ngày thực hiện
- 28/11/2026 (00:06–00:15 UTC+7).

### Xác minh Release v0.0.1 (Claude, 28/11/2026 00:21 UTC+7)
- Kiểm tra qua GitHub API: `v0.0.1` đã phát hành (không phải nháp) lúc 2026-11-27T17:08:50Z, có đủ **6 asset** ở trạng thái `uploaded`, dung lượng khớp từng byte với bản build.
- Tải lại cả 6 link `releases/download/v0.0.1/…` trong README: tất cả trả **HTTP 200**, **SHA-256 khớp** bản build gốc và khớp bảng SHA-256 trong README.
- Kiểm tra commit `a884d0f` của Antigravity: chỉ thêm `appx/cert/cert.pem` (**chứng chỉ công khai**, không có khoá riêng). Không có `.pfx`, mật khẩu, log cá nhân hay video bị đẩy lên. Antigravity có đưa lại thư mục test của miniz vào repo; mục này chỉ làm repo nặng hơn, không ảnh hưởng gì.
- **Ghi chú cho các phiên Claude cloud sau:** nền tảng chặn phiên Claude Code cloud tạo/sửa/xoá Release (HTTP 403 "not permitted for this session type"). Quyền chủ dự án cấp ở `AGENTS.md` mục 7 **không gỡ được** giới hạn này. Claude vẫn đẩy code và Output bình thường. Release do chủ dự án tạo, hoặc chủ dự án tự giao cho Antigravity.

---

## Phiên bản 0.0.2 — 28/11/2026

**Người thực hiện:** Claude (điều phối, hợp đồng `core.h`/`ui.h`, lõi, tích hợp, kiểm thử UI, phát hành) + Google Antigravity `/swarm` (module UI/tìm kiếm/.pak/i18n/loader, build & đóng gói trên Windows).
**Yêu cầu nguồn:** Google Doc "Yomi-Game Mod Launcher Update 0.0.2", sheet *Feature Check* → *Update* → *Website Update* / *Website Game Mod*, sheet *Project GitHub* mục XXV + Rar/Zip Unpack Project. Đặc tả chi tiết: `docs/SPEC_0.0.2.md`.

### 1. Hạng mục đã sửa / thêm
| # | Hạng mục | Tệp chính |
|---|---|---|
| A | **Hệ thống Extension** (mô hình kho extension của Aniyomi/Mangayomi): mỗi game là 1 extension; cài / cập nhật / gỡ / bật-tắt / thêm repo GitHub; 7 extension chính thức nhúng sẵn (chạy offline) | `extensions.cpp`, `json.h`, `builtin_ext.inc`, `ui_settings.cpp` |
| B | **Tách 7 bộ cài mod** thành 7 repo `YomiHub-Project/*-Mod-Tool-Yomi` (`extension.json` + README + LICENSE) | `extensions/*.json` |
| C | **Tìm mod trực tuyến**: GameBanana (apiv11, không cần key), Nexus Mods (GraphQL v2; tải tệp cần API key), CurseForge (cần key), ModDB (mở web); xem trước ảnh, chọn tệp, tải & cài 1 chạm | `search.cpp`, `ui_search.cpp` |
| D | **Giải nén .7z** (LZMA SDK nhúng) và **.rar** (7-Zip / WinRAR / `tar.exe` của Windows nếu có) — từ Rar/Zip Unpack Project | `archive.cpp`, `third_party/lzma/` |
| E | **Tự dò game qua Steam / Epic** (gộp với dò Registry/ổ đĩa của 0.0.1) | `platforms.cpp`, `packages.cpp` |
| F | **Shortcut Desktop** cho từng game (`--launch <id> [--mods]`); bản MSIX dùng App Execution Alias | `util.cpp`, `main.cpp`, `appx/stage/*/AppxManifest.xml` |
| G | **Tự cập nhật** (Portable thay tệp + khởi động lại; Setup chạy `/S /UPDATE`; MSIX mở trang Releases) + công tắc "Tự động cài bản cập nhật" | `net.cpp`, `ui_settings.cpp` |
| H | **GI FPS Unlocker** (gói SpectrumQT / 34736384) + **công tắc bật/tắt** + ô FPS mục tiêu 30–360 | `fps.cpp`, `ui_game.cpp`, `packages.cpp`, `loader/yomiloader.cpp` (`--exe`) |
| I | **Mod skin .pak (Unreal)** cho Tower of Fantasy + Wuthering Waves: nhóm .pak/.utoc/.ucas, bật/tắt bằng hậu tố `.disabled`, cảnh báo chữ ký .pak. *Thay cho Glacier* (thư mục Glacier chỉ có exe đóng gói, không có mã nguồn, có dấu hiệu đáng ngờ → **không tích hợp**) | `pakmods.cpp`, `ui_game.cpp` |
| J | **Chọn vị trí lưu mod** (StorageDir) + di chuyển dữ liệu + khôi phục mặc định | `config.cpp`, `ui_settings.cpp` |
| K | Logo app từ `YomiHub-Project/Yomi-Logo` (giữ từ 0.0.1, đã kiểm tra) | `res/app.ico` |
| L | API key Nexus/CurseForge lưu mã hoá **DPAPI**; i18n 298 khoá (Tiếng Việt có dấu + English) | `config.cpp`, `i18n.cpp` |
| — | Nâng phiên bản 0.0.2 (rc, manifest, NSIS, MSIX, script); build Windows bằng MSVC 2022 `/MT` (Win7-safe) | `res/*`, `installer/*.nsi`, `appx/*`, `tools_src/BUILD_WIN_0.0.2.bat` |

### 2. Lỗi phát hiện
1. Phiên trước chưa lưu xuống D: phần nâng phiên bản 0.0.2 (rc/manifest/NSIS/MSIX) và `BUILD_MSVC.bat` → làm lại.
2. `build.sh` thiếu 7 tệp src mới, 17 tệp LZMA SDK, `-lcrypt32`.
3. Máy Windows chỉ có MinGW UCRT x64 → chuyển sang MSVC `/MT` cho x86/x64/ARM64 (không phụ thuộc `ucrtbase`/`api-ms-win-*`).
4. `BUILD_WIN_0.0.2.bat` lưu xuống dòng LF → cmd báo "cannot find the batch label" → Antigravity chuyển CRLF.
5. Shell của Antigravity chạy trong job cô lập: không giữ được app đang chạy và ffmpeg `gdigrab` bị Access Denied → app/quay video phải mở từ File Explorer.
6. (Kiểm thử UI) Cột "Lượt tải" trên GameBanana luôn 0 (API tìm kiếm không trả số lượt tải).
7. (Kiểm thử UI) Trang Tìm mod trống khi mới mở.
8. (Kiểm thử UI) Hộp chọn thư mục kiểu cũ (SHBrowseForFolder) không có ô nhập đường dẫn, không mở ở thư mục hiện tại.
9. (Kiểm thử UI, chưa sửa — để 0.0.3) Thông báo lỗi giải nén còn tiếng Anh thô ("7z: not a 7z archive").

### 3. Dòng lệnh / tệp đã sửa (do kiểm thử)
- `src/ui_search.cpp`: `dlStr = to_wstring(m.downloads ? m.downloads : m.views)` (danh sách + khung chi tiết); `SearchPage_SetGame`: khi đổi game, nguồn GameBanana và ô tìm trống → `StartSearch(st, 1)`.
- `src/i18n.cpp`: `search.col_downloads` = "Lượt tải/xem" / "Downloads/views".
- `src/util.cpp`: thêm `PickFolderModern()` (IFileOpenDialog + `FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST`, GUID khai báo cục bộ, `SHCreateItemFromParsingName` nạp động); fallback `SHBrowseForFolder` thêm `BIF_EDITBOX`.
- `src/ui_settings.cpp`: "Đổi thư mục lưu trữ" mở sẵn ở `StorageDir()`.

### 4. Công cụ đã dùng
Visual Studio 2022 Build Tools (MSVC 14.44, x86/x64/ARM64), Windows SDK 10.0.26100 (`makeappx`, `signtool`), NSIS 3.11, PowerShell, ffmpeg (quay video QA), Claude (computer use, device bash, GitHub git), Google Antigravity `/swarm`, GitHub.

### 5. Kết quả kiểm thử
- Build: 0 lỗi trên x86 / x64 / ARM64 + YomiLoader64. Bảng import x86/x64/loader: subsystem 6.1, 0 `api-ms-win-*`/`ucrtbase`, 0 API Win8+ (Claude kiểm tra lại bằng trình đọc PE riêng).
- `--selftest --exit` x64 + x86: **ALL PASSED** (24 mục, gồm extension tắt/bật, giải nén .7z tên Unicode, StorageDir, phiên bản 0.0.2).
- Kiểm thử UI bản Portable x64 trên Windows 11 26300 (có video + ảnh): Tìm mod GameBanana ✔, Tải & cài mod .rar 43,5 MB ✔ (giải nén → 4 INI, 250 MB, hiện ở trang GI), FPS Unlocker bật/tắt + cài 3.3.2 ✔, ToF chọn exe ✔, tab .pak nhập (gộp .pak/.utoc/.ucas) ✔ + tắt (đổi tên `.disabled` cả 3 tệp) ✔, nhập .7z tên Unicode ✔ (nhận phím F5), Tạo shortcut ✔, Extension: kiểm tra cập nhật đọc 7 repo ✔, tắt/bật ẩn/hiện game ✔, Kiểm tra cập nhật app ✔, Dự án GitHub ✔. Phát hiện 3 lỗi UI (mục 2.6–2.8) → đã sửa, build lại.

### 6. Ngày thực hiện
- 28/11/2026, 09:54–11:40 UTC+7.

### 7. Phát hành
- Mã nguồn + Output đẩy lên `main` (commit `7bff9fe`, Claude). Release **v0.0.2** (Antigravity `gh`, vì proxy Claude chặn tạo Release): đủ 6 asset; Claude tải lại cả 6 link README → HTTP 200, SHA-256 khớp bản build.
- Kiểm thử bản cài: `QA\4_...bat` (chủ dự án bấm UAC): Setup.exe nâng cấp 0.0.1→0.0.2 (exe mới 1.094.144 B trong `C:\Program Files\Yomi-Game Mod Launcher`), MSIX `0.0.2.0` Status Ok, chữ ký Developer; chạy thử cả 2 bản OK; Tìm mod Nexus trong MSIX OK. Video QA 17 phút (dừng khi UAC bật) + 50 ảnh `Output/QA/0.0.2_screenshots` (lưu cục bộ, không đưa lên GitHub).
- Mục About (description/homepage/topics) của 8 repo cập nhật xong (Antigravity), Claude xác minh qua GitHub API.
- 7 repo extension: `extension.json` + README + LICENSE (Claude, đã xác minh commit remote).

---

## Phiên bản 0.0.3 — 28/11/2026

**Người thực hiện:** Claude (điều phối, hợp đồng `core.h`, `config.cpp`, `archive.cpp`, `util.cpp`, nâng phiên bản, SPEC, kiểm thử UI có video, phát hành) + Google Antigravity `/swarm` (4 worker: `modmenu.cpp`, tìm kiếm/NSFW, UI trang game, cài đặt/i18n/main; build MSVC, ký số, đóng gói).
**Yêu cầu nguồn:** sheet *Feature Check* → *Update* (23 dòng) → *Website Update* / *Website Game Mod*; sheet *Project GitHub* mục XXV + Rar/Zip Unpack Project. Quyết định chủ dự án 12:09: giữ "mod menu" nhưng **chỉ cài đặt skin**, bỏ gameplay; giao Antigravity. 12:51: **Publisher = Yomi-Project**, Windows phải nhận diện được nhà phát hành. Đặc tả: `docs/SPEC_0.0.3.md`.

### 1. Hạng mục đã sửa / thêm
| # | Hạng mục | Tệp chính |
|---|---|---|
| A | **Bật/tắt từng nguồn mod** (GameBanana / Nexus Mods / ModDB / CurseForge) trong *Cài đặt → Nguồn mod*; trang Tìm mod chỉ hiện nguồn đang bật (sheet Update dòng 16 — 0.0.2 còn thiếu) | `config.cpp` (`IsSourceEnabled`/`SetSourceEnabled`), `search.cpp`, `ui_search.cpp`, `ui_settings.cpp` |
| B | **Bật/tắt nội dung NSFW (18+)** — mặc định tắt, bật phải xác nhận đủ 18 tuổi; GameBanana `_bHasContentRatings`/`_aContentRatings`/`_sInitialVisibility`, Nexus `adultContent` + bộ lọc GraphQL; nhãn **[18+]** đỏ (0.0.2 còn thiếu) | `search.cpp`, `ui_search.cpp`, `ui_settings.cpp` |
| C | **Mod Menu (skin)** — chỉ cài đặt skin: đọc section `[Key*]` có ghi biến `$` trong INI mod (bỏ qua section chỉ `run =`), đổi phím (nhấn phím để gán → `VK_*`), đặt biến thể mặc định (`[Constants] global persist $var`), khôi phục bản gốc (`*.ini.yomi.bak`). Giữ BOM/CRLF/chú thích. **Không có cài đặt gameplay** | `modmenu.cpp` (mới), `ui_game.cpp` |
| D | **Nạp lại mod (F10)**: nút trên trang game (tự sáng khi tiến trình game chạy) + tự nạp lại sau khi bật/tắt mod, áp preset, sửa phím (tuỳ chọn) | `modmenu.cpp` (`IsGameRunning`, `SendReloadKey`), `ui_game.cpp`, `ui_settings.cpp` |
| E | **Phím nóng preset toàn cục** Ctrl+Alt+PageDown/PageUp (tuỳ chọn, mặc định tắt) luân phiên preset của game đang chạy | `modmenu.cpp` (`CyclePreset`), `main.cpp` |
| F | **Phát hiện xung đột mod** (2 mod đang bật cùng ghi đè 1 hash `TextureOverride*/ShaderOverride*`) — dải cảnh báo vàng + chi tiết | `modmenu.cpp` (`FindModConflicts`), `ui_game.cpp` |
| G | **Kiểm tra toàn vẹn importer** + "Sửa (cài lại)" (XXMI style) | `modmenu.cpp` (`CheckImporterIntegrity`), `ui_game.cpp` |
| H | **Sửa ảnh thu nhỏ Nexus trống** (lỗi tồn 0.0.2): lấy `thumbnailUrl` + `pictureUrl`, giải mã WIC (WebP) khi GDI+ lỗi, header `Referer` | `search.cpp`, `ui_search.cpp` |
| I | **Việt hoá thông báo lỗi giải nén / shortcut** (lỗi tồn 0.0.2), chi tiết kỹ thuật chỉ ghi log | `archive.cpp`, `util.cpp`, `i18n.cpp` |
| J | **YomiLoader64 giảm 313 856 → 121 856 byte** (bỏ STL; icon riêng `res/loader.ico` 16/32/48 px 6,9 KB thay `app.ico` 166 KB) | `loader/yomiloader.cpp`, `res/loader.rc`, `res/loader.ico` |
| K | **Publisher = Yomi-Project** + **ký số Authenticode** toàn bộ exe, Setup, Uninstall và MSIX bằng chứng chỉ ký mã `CN=Yomi-Project` (thay `CN=YomiHub-Project`) | `res/*.rc`, `installer/*.nsi`, `appx/stage/*/AppxManifest.xml`, `appx/BUILD_APPXBUNDLE.bat`, `tools_src/build_win_impl.ps1`, `QA/11_CAI_CHUNG_CHI_YOMI_ADMIN.bat` |
| L | Nâng phiên bản 0.0.3 (rc, manifest, NSIS, MSIX, script); `BUILD_WIN_0.0.3.bat` tự chuyển tệp cũ vào `Output/old_0.0.x`; selftest 27 mục | `tools_src/*`, `main.cpp` |

### 2. Lỗi phát hiện
1. (Rà soát đầu phiên) 0.0.2 **chưa có** bật/tắt nguồn mod và NSFW 18+ dù sheet Update dòng 16 yêu cầu → làm ở mục A, B.
2. (Tồn 0.0.2) Lỗi giải nén tiếng Anh thô ("7z: not a 7z archive") → mục I.
3. (Tồn 0.0.2) Ảnh Nexus đôi khi trống → mục H.
4. Repo `htoopuae-blip/zenless-zone-zero-mod-menu` trong sheet đã bị xoá (GitHub 404) → Mod Menu skin tự thiết kế theo mô hình 3Dmigoto/XXMI.
5. YomiLoader64 281 KB dù đã bỏ STL: 168 KB là `app.ico` nhiều kích cỡ nhúng vào loader → icon riêng.
6. (Kiểm thử UI) Sửa importer xong không có thông báo hoàn tất → đã sửa.
7. (Kiểm thử UI) Hộp "Đặt mặc định" lặp giá trị hiện tại ("0, 0, 1, 2") → đã sửa.
8. (Kiểm thử UI) Nhật ký ứng dụng mở ở đầu tệp (bản ghi cũ nhất) → cuộn tới cuối như "Làm mới".
9. (Kiểm thử UI) Sau "Khôi phục bản gốc" dòng trạng thái vẫn "Đã lưu…" → key `modmenu.restored`.
10. (QA) Bản sao `charmap.exe` dùng làm game giả tự thoát vì thiếu tệp MUI → script QA chép kèm `en-US\*.mui`.
11. Setup.exe/exe chưa ký số → UAC/SmartScreen báo "Unknown publisher" → mục K.

### 3. Dòng lệnh / tệp đã sửa
- `src/core.h`: `YOMI_VERSION L"0.0.3"`; `AppConfig` thêm `showNsfw`, `srcDisabled`, `modAutoReload`, `presetHotkeys`; `ModSearchItem::nsfw`; khai báo `ModSourceKey/IsSourceEnabled/SetSourceEnabled`, `ModKeyBind`, `ReadModKeyBinds`, `WriteModKeyBind`, `RestoreModIniBackup`, `IsGameRunning`, `SendReloadKey`, `ModConflict`, `FindModConflicts`, `IntegrityReport`, `CheckImporterIntegrity`, `CyclePreset`.
- `src/config.cpp`: đọc/ghi `showNsfw=`, `srcDisabled=`, `modAutoReload=`, `presetHotkeys=`; hàm nguồn mod.
- `src/archive.cpp`: `SzErr()` trả chuỗi `TT("archive.*")`; các `err = L"Cannot open/create/Write failed/Cannot start/timed out"` → `TT(...)`; mã thoát extractor chỉ ghi `LOGW`.
- `src/util.cpp`: `ExtractZip` + `CreateGameShortcut` dùng `TT("archive.*"/"shortcut.*")`, chi tiết miniz chỉ ghi log.
- `res/loader.rc`: `1 ICON "loader.ico"`; `res/app.rc`, `res/loader.rc`: `CompanyName`/`LegalCopyright` = Yomi-Project.
- `installer/YomiGameModLauncher.nsi`: `!define PUBLISHER "Yomi-Project"`, `!finalize`/`!uninstfinalize` ký số.
- `appx/stage/*/AppxManifest.xml`: `Publisher="CN=Yomi-Project"`, `PublisherDisplayName` Yomi-Project, phiên bản 0.0.3.0.
- `tools_src/build_win_impl.ps1`: thêm `modmenu` vào danh sách biên dịch; chuyển tệp 0.0.1/0.0.2 vào `Output/old_*`; ký Authenticode sau build.
- Mã nguồn module của Antigravity: `src/modmenu.cpp` (mới), `search.cpp`, `ui_search.cpp`, `ui_game.cpp`, `ui_settings.cpp`, `i18n.cpp`, `mods.cpp`, `packages.cpp`, `main.cpp`, `loader/yomiloader.cpp` (chi tiết trong `docs/HANDOFF_ANTIGRAVITY.md`).
- QA: `QA/10_GIA_LAP_GAME_GI.bat` (game giả lập vô hại để thử F10/phím nóng), `QA/11_CAI_CHUNG_CHI_YOMI_ADMIN.bat`, mod mẫu `Output/QA/testmods_003/`.

### 4. Công cụ đã dùng
Visual Studio 2022 Build Tools (MSVC 14.44 `/MT /O1 /Os /GL`, x86/x64/ARM64), Windows SDK 10.0.26100 (`makeappx`, `signtool`), NSIS 3.11, PowerShell (`New-SelfSignedCertificate`, `Get-AuthenticodeSignature`), ffmpeg (quay video QA, trích ảnh), Git (container Claude) + GitHub Desktop/`gh` (Antigravity), Claude (computer use, device bash), Google Antigravity `/swarm` (Gemini 4 Neon High, 4 worker).

### 5. Kết quả kiểm thử
- **Build** (MSVC, `tools_src/BUILD_WIN_0.0.3.bat all`): 0 lỗi x86 / x64 / ARM64 + YomiLoader64. Dung lượng (đã ký): x86 968 312 B, x64 1 225 336 B, ARM64 1 214 072 B, YomiLoader64 129 656 B (0.0.2: 313 856 B). Import Win7: 0 `api-ms-win-*`/`ucrtbase` (x86/x64/loader), subsystem 6.01.
- **Selftest** `--selftest --exit` x86 + x64: **ALL PASSED (27 mục)** — thêm 0.0.3: ReadModKeyBinds bỏ `[Key*]` không có `$var`, WriteModKeyBind sửa ini + tạo `.yomi.bak`, RestoreModIniBackup, FindModConflicts, CheckImporterIntegrity, nguồn tắt chặn SearchMods, `showNsfw` mặc định false, `.7z` hỏng trả lỗi tiếng Việt, phiên bản 0.0.3. Bản Setup đã cài chạy selftest 2 lần (13:25, 13:34): ALL PASSED.
- **Kiểm thử UI Portable x64** (12:34–13:12, Windows 11 26300, video `Output/QA/video/0.0.3_1_portable_x64_tat_ca_tinh_nang.mkv` 38 phút + 76 ảnh):
  - Kiểm tra toàn vẹn GI → "Importer đầy đủ" ✔; HI3 (ẩn `d3dx.ini`) → "Thiếu tệp: d3dx.ini — Sửa (cài lại)?" → tải lại HIMI v1.0.2, giữ `Mods/`/`ShaderFixes/` ✔.
  - Nhập zip tên tiếng Việt "Skin Menu Test - Áo Hè" ✔ (phím: UP, CTRL 5, F7). **Mod Menu (skin)**: hiện KeySwapOutfit/KeyHat, **loại đúng `[KeyRunOnly]`** ✔; "Nhấn phím muốn gán" PageDown → `VK_NEXT` ✔; đặt mặc định `$swapvar = 2` ✔; INI trên đĩa chỉ đổi đúng 2 dòng, giữ CRLF, có `mod.ini.yomi.bak` ✔; Khôi phục bản gốc ✔.
  - **Xung đột**: 2 mod hash `deadbeef`/`DEADBEEF` → dải "⚠ 1 xung đột" + chi tiết ✔; tắt 1 mod → hết cảnh báo ✔.
  - `.7z` hỏng → "Tệp không phải là tệp nén hợp lệ." (tiếng Việt) + `[ERROR]` trong Nhật ký ✔.
  - **Nguồn mod**: tắt Nexus → combobox Tìm mod chỉ còn GameBanana/ModDB ✔; bật lại ✔.
  - **NSFW**: bật → hộp xác nhận 18+; "No" → công tắc về tắt ✔; "Yes" → kết quả Nexus có nhãn **[18+]** đỏ ✔; tắt → kết quả giảm 20 → 18 ✔.
  - **Ảnh Nexus**: Hide Notifications, Fatui Diluc, Rhinedottir, ElegantDate đều có ảnh ✔ (lỗi tồn 0.0.2 đã hết).
  - **F10 / phím nóng** (game giả lập `QA/10_GIA_LAP_GAME_GI.bat` = bản sao Character Map tên `GenshinImpact.exe`): nút "Nạp lại mod (F10)" tự sáng ✔, log `SendReloadKey(gi): sent F10 … sent=2` ✔; Ctrl+Alt+PageDown → "Preset QA 1", lần 2 → "Preset QA 2", trạng thái mod trên đĩa đúng preset, tự gửi F10 ✔.
  - Hồi quy 0.0.1/0.0.2: Kiểm tra cập nhật ("đang dùng bản mới nhất 0.0.3") ✔, Nhật ký (Làm mới/Sao chép) ✔, Dự án GitHub ✔, Quản lý extension (kiểm tra 7 repo 1.0.0, tắt/bật HI3 ẩn/hiện) ✔, Tìm mod GameBanana + Tải & cài "Fake Uid" ✔, ToF tab `.pak` ✔.
  - Phát hiện 4 lỗi UI nhỏ (mục 2.6–2.9) → Antigravity sửa, build lại 12:52 → kiểm lại: nhật ký mở ở bản ghi mới nhất ✔.
- **Chữ ký số & bản cài** (13:18–13:35, video `0.0.3_2_cai_setup_msix_chung_chi.mkv` + `0.0.3_3_cai_lai_setup_cuoi.mkv`, chủ dự án bấm UAC):
  - Cài `Yomi-Project.cer` vào Root/TrustedPublisher/TrustedPeople (`QA/cert_install_log.txt`) ✔.
  - `Get-AuthenticodeSignature`: Setup.exe, YomiGameModLauncher.exe, YomiLoader64.exe, Uninstall.exe → **Valid**, Signer **CN=Yomi-Project**, timestamp DigiCert ✔. `signtool verify /pa` appxbundle: 0 lỗi, 0 cảnh báo ✔.
  - Setup.exe 0.0.2 → 0.0.3 (`/S`, exit 0), Apps & Features: **Publisher = Yomi-Project**, DisplayVersion 0.0.3 ✔. Shortcut Start Menu chung (ProgramData) sau khi sửa NSIS ✔.
  - MSIX 0.0.3.0 x64: `Publisher CN=Yomi-Project`, PublisherId `wga08xepayj4j`, SignatureKind Developer, **Status Ok**; gói 0.0.2 (publisher cũ) tự gỡ; app chạy từ `WindowsApps`, cửa sổ "Yomi-Game Mod Launcher 0.0.3" ✔.
- **Không kiểm thử được**: Portable ARM64 (không có máy Windows ARM); Windows 7 thật (chỉ kiểm tra bảng import). Thiết bị ngoài duy nhất đang kết nối là điện thoại Android **Xiaomi 15T** (MTP) — không chạy được ứng dụng Windows native nên không cài/kiểm thử trên đó.

### 6. Ngày thực hiện
- 28/11/2026, 12:02–13:45 UTC+7.

### 7. Phát hành
- Release **v0.0.3**: `YomiGameModLauncher-0.0.3-Setup.exe`, `YomiGameModLauncher-0.0.3.appxbundle`, `Yomi-Project.cer`, 3 Portable zip (x86/x64/arm64). Dung lượng và SHA-256 trong README.
- **Lưu ý nhà phát hành**: chứng chỉ `CN=Yomi-Project` là chứng chỉ tự ký → Windows chỉ hiện "Yomi-Project" (thay vì "Unknown publisher") trên máy **đã cài `Yomi-Project.cer`** (Root + TrustedPublisher). Muốn mọi máy tự nhận diện cần chứng chỉ ký mã thương mại (OV/EV) hoặc Azure Trusted Signing — chủ dự án phải tự xác minh danh tính; quy trình build đã sẵn sàng thay `.pfx`.
- Danh tính MSIX đổi (`CN=YomiHub-Project` → `CN=Yomi-Project`): bản MSIX 0.0.2 không tự nâng cấp, phải gỡ rồi cài 0.0.3 (script QA làm tự động). Setup.exe và Portable không bị ảnh hưởng.

- Xác minh (Claude, 13:50): Release https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.3 — 6/6 asset đúng byte, Latest; 6 link README HTTP 200, SHA-256 khớp; mã nguồn commit `038c4e2` trên `main`. 7 repo extension không đổi (extension.json giữ minAppVersion 0.0.2).
