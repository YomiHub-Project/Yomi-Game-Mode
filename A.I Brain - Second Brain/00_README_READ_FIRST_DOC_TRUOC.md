# 00 — ĐỌC TRƯỚC (BẮT BUỘC cho mọi phiên AI)

Mọi phiên làm việc (Claude, Antigravity, Copilot, Codex…) **phải đọc toàn bộ 13 tệp trong thư mục này** cùng `TECHNICAL_UPDATE_NOTES.md` trước khi sửa bất cứ thứ gì. Sau phiên làm việc thì cập nhật lại các tệp liên quan.

## Dự án
- **Yomi-Game Mod Launcher**: launcher và trình quản lý mod native (C++17/Win32) cho 11 game: 7 game 3Dmigoto (GI, HI3, HSR, WuWa, ZZZ, Endfield, ToF) + 4 game mod asset (Blue Archive, PGR, Aether Gazer, Seven Deadly Sins). Linux: chạy bản Windows qua Wine/Proton (`linux/`).
- Repo: https://github.com/YomiHub-Project/Yomi-Game-Mode (bản phát hành nằm ở Releases).
- Thư mục trên máy chủ dự án: `D:\A.I Project\A.I Project - Game Mode\Game Mod Launcher\`
- Yêu cầu lấy từ Google Sheets "Project - Yomi-Game Mod Launcher" (Feature Check → Update → Website Update) và "Project GitHub" (mục XXV).
- Phiên bản hiện tại: **0.0.4** (28/11/2026). Mỗi game là 1 extension, nằm ở 11 repo `YomiHub-Project/*-Mod-Tool-Yomi`. Hướng dẫn: `docs/EXTENSION_GUIDE.md`.
- Nhà phát hành (Publisher): **Yomi-Project** — mọi exe/Setup/MSIX ký số bằng chứng chỉ `CN=Yomi-Project` (xem 03). Tổ chức GitHub vẫn là `YomiHub-Project` (không đổi URL).

## Thứ tự đọc nhanh
01 kiến trúc → 02 quy trình → 03 build/phát hành → 04 bài học → 05 kiểm thử → 06 công cụ → 07 quy tắc hiệu năng → 08 mẹo phiên AI → 09 điều phối tác nhân → 10 cấu trúc thư mục → 11 bàn giao → 12 nhật ký phiên.

## Quy tắc vàng
1. Mọi cập nhật phải ghi vào `TECHNICAL_UPDATE_NOTES.md` đủ 6 mục: hạng mục sửa, lỗi phát hiện, dòng lệnh đã sửa, công cụ, kết quả kiểm thử, ngày.
2. Không đổi chữ ký hàm trong `src/core.h` / `src/ui.h` khi chưa cập nhật `docs/SPEC_*.md`.
3. Không đóng gói logo hoặc tài sản thương hiệu của bên thứ ba. Icon game được lấy lúc chạy từ file exe game người dùng đã cài.
4. Không tích hợp cheat hay cài đặt can thiệp gameplay. Chỉ làm mod hình ảnh kiểu 3Dmigoto. "Mod Menu" (0.0.3) **chỉ chứa cài đặt skin** (phím đổi skin/biến thể trong INI, F10, preset).
5. Không đưa `appx/cert/*.pfx`, `pfx_password*.txt` và mật khẩu lên GitHub.
6. **Các tác nhân A.I (Claude, Antigravity, Copilot, Codex…) được chủ dự án cấp quyền tải toàn bộ mã nguồn, tài liệu, tệp trong `Output/` và tạo/tải tệp lên GitHub Releases của kho `https://github.com/YomiHub-Project/Yomi-Game-Mode` (trừ chứng chỉ bí mật `appx/cert/*.pfx`, mật khẩu và video/ảnh chụp màn hình cá nhân).**
7. **Mọi lệnh/yêu cầu gửi cho Antigravity phải bắt đầu bằng `/swarm`.**

8. **Mỗi phiên phải đối chiếu từng dòng sheet với mã nguồn thật bằng grep** (0.0.3 thiếu NSFW, 0.0.4 thiếu ayakamods + hướng dẫn Extension + tích hợp Twintail/MIMITools dù đã "có tên" trong danh sách dự án). Có tên trong *Dự án GitHub đã sử dụng* ≠ đã tích hợp tính năng.


## Cập nhật 0.0.5 (29/11/2026)
- Phiên bản hiện tại: **0.0.5**. 12 game (thêm **GTA V** `gta5`). **Extension KHÔNG còn nhúng trong exe**: kho `https://yomihub-project.github.io/Yomi-Website/game-mod/extensions.json` (repo Yomi-Website, thư mục `game-mod/` + `icons/`). Phát hành mới extension = sửa repo `*-Mod-Tool-Yomi` + tăng `version` trong `extensions.json`.
- **7-Zip đi kèm** (`7z\7zz.exe`, ip7z/7zip 26.06, LGPL) — chương trình riêng, không link vào exe GPL.
9. **Trước khi nhấp chuột phải chụp màn hình xác nhận cửa sổ nào đang ở trên cùng** (0.0.5: `open_application(File Explorer)` không đưa Explorer lên khi Antigravity/cửa sổ khác đang trước → cú nhấp điều hướng rơi vào thanh bên Antigravity).
10. **Tên tệp đồng bộ `_sync/` phải duy nhất theo phiên** (`c005_*`), chỉ giải nén khi `device_commit_files` báo `written`.


## Cập nhật 0.0.6 (29/11/2026)
- Phiên bản hiện tại: **0.0.6** — Release `v0.0.6` (Latest, 8 tệp). Thêm `src/hmm.cpp` (tính năng HoyoModManagerGo: nén mod tắt vào `ModArchive`, loại trừ, playlist, texture thay thế, điều khiển từ điện thoại + QR, ứng dụng chạy kèm, lối tắt không UAC), `src/dlbar.cpp` (thanh Tải xuống + `RoundProgressClass()` — **mọi thanh tiến trình mới phải dùng lớp này, không dùng `PROGRESS_CLASSW`**), `third_party/qrcodegen` (MIT).
- Tác nhân: Claude (điều phối/lõi/build/phát hành), **ChatGPT Codex** (giao diện trang game, build MSVC — xem `docs/HANDOFF_CODEX.md`), Google Antigravity (`/swarm`, hết hạn mức tới 02/12/2026).
11. **README chỉ giữ nội dung cập nhật mới nhất** (yêu cầu chủ dự án 29/11/2026): bảng tải + SHA-256 của bản mới, một khối "Mới trong <bản mới>"; bản cũ chỉ để link tới Releases.
12. **Không tự tạo được Release từ cloud (403)** → dùng git/GitHub trên máy chủ dự án: `QA\40_TAO_RELEASE_006.bat` (+ `.ps1`) lấy thông tin đăng nhập git đã lưu (`git credential fill`, không in token) rồi gọi GitHub API tạo Release, tải 8 tệp, đối chiếu kích thước + SHA-256. Máy chủ dự án KHÔNG có `gh`.
13. Việc còn lại sau 0.0.6: ROADMAP #28 (FPS Unlocker cần .NET Desktop Runtime — chủ dự án bảo "để sau"), #29 bảng hash cộng đồng, #30 thử gộp trong suốt / NSFW / lối tắt không UAC trên mod thật.
14. **Dữ liệu kiểm thử (29/11/2026 14:55, theo yêu cầu chủ dự án)**: toàn bộ QA cũ (script, log, ảnh, video, mod thử) đã chuyển lên repo `tests/test app/` và **xoá khỏi máy** (`Output\QA`, `QA\`, `Output\old_*`, tệp 0.0.5.1). Phiên sau: chép script cần dùng từ `tests/test app/QA_scripts/` về `QA\` ở gốc dự án (script dùng `%~dp0..\Output`), tạo lại `Output\QA\` khi kiểm thử. Không đẩy `portable-*\Data` (Importer/mod người khác), exe Windows giả lập game, ảnh lộ thông tin cá nhân (kiểm tra ảnh Winver/hộp thoại tài khoản trước khi đẩy).

## Cập nhật 0.0.9 (02/12/2026) — ĐỌC TRƯỚC
- Phiên bản hiện tại: **0.0.9** — Release `v0.0.9` (15 tệp: 3 APK, Setup, 3 MSI, 3 Portable, appxbundle, AppImage, tar.gz, .cer, SHA256SUMS). Nền tảng: Android 6.0+ (`android/`, Kotlin/Compose), Windows 7+ (Setup/MSI/Portable; appx Win10+), Linux (Wine).
- 14 game (thêm The Witcher 3, League of Legends). Danh mục từ repo: FPS (`Yomi-Game-Mod-FPS/fps.json`), Search (`Yomi-Game-Mode-Search/sources.json`), **Công cụ gốc** (`Yomi-Game-Mod-Fix/tools.json` + Release `external-tools-*`).
- Bài học mới 89–112 trong `04_…`; quan trọng: 104 (Android API 23), 106 (Smart App Control chặn chứng chỉ tự cấp → kiểm thử cài trên máy thật), 108 (cloud không tạo được Release → script PowerShell trên máy).
- Tác nhân 0.0.9: Claude + Google Antigravity (Android, lệnh bắt đầu bằng `/swarm`) + GitHub Copilot (MSI, repo FPS/Search, README). Bàn giao: `docs/HANDOFF_ANTIGRAVITY_0.0.9.md`, `docs/HANDOFF_COPILOT_0.0.9.md`.

## Cập nhật 0.0.8 (30/11/2026)
- Phiên bản hiện tại: **0.0.8** — Release `v0.0.8` (Latest, 8 tệp: Setup, appxbundle, Portable x64/x86/arm64, AppImage, tar.gz, .cer). Trang Tải về trên Yomi-Website trỏ v0.0.8.
- Mới: `src/importers.cpp` (danh mục Model Importer từ repo **`YomiHub-Project/Yomi-Game-Mod-Model-Importer`** → `importers.json`, cache `Data\Extensions\importers.cache`, dự phòng `src/importers_fallback.inc`), `src/credits.cpp` (141 mục tác giả/giấy phép sinh từ **`docs/credits.json`** bằng `tools_src/gen_credits.py`). Menu Mods 51 mục / 7 nhóm giống nhau ở mọi game.
- **Mọi repo GitHub của dự án phải có CREDITS.md** (tác giả các project GitHub và phần mềm liên quan) — sinh từ `docs/credits.json`: `gen_credits.py --repo-out <repo> --scope <gi|hsr|…|importer|modfix>`; website: `--html game-mod/credits.html`. Sửa giấy phép ở credits.json rồi sinh lại cho **mọi** repo.
- **Lưu tiến độ trên máy tối đa 5 phút một lần** vào `Game Mod Launcher\PROGRESS_TIEN_DO.md` (yêu cầu chủ dự án 30/11/2026), để phiên sau/tác nhân khác tiếp tục được khi bị ngắt.
- Tác nhân 0.0.8: Claude (lõi, build, QA, phát hành) + **ChatGPT Desktop Codex** (app ChatGPT Desktop, chế độ Codex — KHÔNG dùng ChatGPT Classic) cho UI; bàn giao `docs/HANDOFF_CODEX_0.0.8.md`.
- Linux: chạy bản Windows qua Wine/Proton (AppImage/tar.gz đóng gói sẵn) — chưa có bản native.

## Cập nhật 0.1.1 (12/12/2026) — ĐỌC TRƯỚC
- Phiên bản hiện tại: **0.1.1** — Release `v0.1.1` (Latest, 14 tệp, 12/12/2026 16:52), About 20 repo đã cập nhật. Mới: bộ logo theo sheet kích thước (`tools_src/gen_logo_assets.py`, Appx + `makepri`), xem trước nhiều ảnh + GIF, sắp xếp mod, xung đột giả ít hơn, kiểm tra Endfield (chỉ đọc), GameBanana 4 luồng. Chi tiết `docs/SPEC_0.1.1.md`, `TECHNICAL_UPDATE_NOTES.md` mục 0.1.1.
- **A.I Brain có 3 bản** — đọc bản mới nhất (repo `GitHub\Yomi-Game-Mode\A.I Brain - Second Brain`), cuối phiên chép đè cả 3 (bài học 0.1.1 trong `04_…`).
- Kiểm tra "extension có update": so `extensions.lock` với HEAD từng repo `*-Mod-Tool-Yomi`, và tag gói importer (xem `docs/UPSTREAM_CHECK_0.1.1.md` mục bổ sung).
- Trước build: đóng game giả (selftest ReShade từ chối khi game chạy).
