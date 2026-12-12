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

## Danh sách kiểm thử 0.0.3 (bổ sung)
- `--selftest --exit` x86/x64 + bản cài (27 mục). Kiểm tra chữ ký bằng trình đọc PE (Security Directory có `Yomi-Project` + DigiCert) và `Get-AuthenticodeSignature` (Status=Valid sau khi cài `.cer`).
- Mod mẫu 0.0.3: `Output/QA/testmods_003/` — `Skin Menu Test - Áo Hè.zip` (KeySwapOutfit cycle, KeyHat toggle, KeyRunOnly phải bị loại), `Xung đột A/B.zip` (hash `deadbeef`/`DEADBEEF`), `hong_7z_loi.7z`.
- Portable x64: Kiểm tra toàn vẹn (ẩn `d3dx.ini` của HIMI để thử nhánh thiếu + Sửa) → Mod Menu (đổi phím bằng PageDown → `VK_NEXT`, đặt mặc định, khôi phục; `diff` ini trên đĩa) → xung đột → .7z hỏng → Cài đặt: Nguồn mod (tắt Nexus), NSFW (No/Yes, nhãn 18+, 20→18 kết quả) → ảnh Nexus → `QA\10_GIA_LAP_GAME_GI.bat` → nút F10 + Ctrl+Alt+PageDown (Preset QA 1 ↔ QA 2) → hồi quy (cập nhật, nhật ký, dự án GitHub, extension, tải & cài GameBanana, tab .pak ToF).
- Bản cài: `QA\11_CAI_CHUNG_CHI_YOMI_ADMIN.bat` (UAC) → `QA\4_...` (UAC) → `1_` quay lại video → `6_` (selftest bản cài) → `7_` (MSIX, tự dò PFN) → `7b_` (Authenticode + Apps & Features Publisher + shortcut ProgramData) → `8_` → `9_`.
- **UAC tự huỷ sau ~2 phút** nếu chủ dự án không bấm: hỏi chủ dự án "sẵn sàng" (AskUserQuestion) rồi mới mở script cần UAC.
- Video 0.0.3: `Output/QA/video/0.0.3_1_portable_x64_tat_ca_tinh_nang.mkv`, `0.0.3_2_cai_setup_msix_chung_chi.mkv`, `0.0.3_3_cai_lai_setup_cuoi.mkv`; ảnh trích (ffmpeg `fps=1/30`) ở `Output/QA/0.0.3_screenshots/` (118 ảnh). Video có cả cửa sổ chat của chủ dự án → **không** đưa lên GitHub.
- Thiết bị ngoài: kiểm tra Explorer (thanh bên) + `adb devices`. 28/11/2026 chỉ có điện thoại Android Xiaomi 15T (MTP) → không chạy được app Windows, ghi rõ trong báo cáo.

## Danh sách kiểm thử 0.0.4 (bổ sung)
- Game asset giả lập: `QA\12_GIA_LAP_GAME_BA.bat` (charmap → `Output\QA\fakegame\BlueArchive\BlueArchive.exe`, tệp gốc `BlueArchive_Data\StreamingAssets\{a,b}.bundle`), xem tệp: `QA\13_XEM_TEP_GAME_BA.bat` hoặc device bash `cat`.
- Mod mẫu `Output/QA/testmods_004/`: `Skin Shiroko Hè - BA.zip` (R + N + preview + readme), `Xung đột BA.zip` (thư mục gốc là thư mục game), `Gói lồng thư mục BA.zip` (thư mục bọc), `Mod độc hại zip-slip.zip` (`../../evil.dll`). Ảnh icon thử: `Output/QA/icons_004/`.
- Thứ tự: nhập → bật (kiểm `_applied`, `_backup`, nội dung tệp) → mod lồng → zip-slip → xoá → giả lập game cập nhật (ghi đè tệp) → *Cần áp dụng lại* → *Áp dụng lại* → *Khôi phục game gốc* → *Chạy game* (không UAC) → Tìm mod → Cài đặt (AyakaMods/NSFW/Extension cập nhật + bật/tắt/Hướng dẫn) → đợt 2: thanh bên ở kích thước mặc định, huy hiệu, Đổi icon/Icon mặc định (`config.ini game.<id>.icon`), Hunting (`diff` d3dx.ini), FPS HSR (nhánh lỗi), xung đột asset.
- Bản cài: hỏi chủ dự án "sẵn sàng UAC" → `QA\4_…` → **bắt đầu quay lại video sau UAC và kiểm tra tệp .mkv mới đã được tạo** (0.0.4: lần nhấp đầu không tạo tệp) → `6_` → `7_` → `7b_`.
- Video 0.0.4: `0.0.4_1_portable_x64_tat_ca_tinh_nang.mkv` (27:30), `0.0.4_2_ban_cai_setup_msix.mkv` (1:58); 95 ảnh `Output/QA/0.0.4_screenshots/`. Không đưa lên GitHub.
- Linux: `linux/yomi-game-mod-launcher.sh` với HOME giả + wine giả (8 tình huống), `install.sh`/`--uninstall`, chạy AppImage thật với wine giả và `cmp` exe bên trong với exe x64 đã ký.


## Danh sách kiểm thử 0.0.5 (bổ sung)
- Selftest `--selftest --exit`: thêm 15 nguồn, `SourceAppliesTo` (gta5), `ExtensionStatusText` (#19), `DetectArchiveFormat`, `EffectiveLaunchArgs(gta5)`, FOMOD (2 bước, 3 kiểu nhóm), Skin Menu (`AssetSkinSlots`/`SelectAssetSkin`), `ApplyHashFixes`, `CleanupMods`.
- Dữ liệu: `Output/QA/testmods_005/` (tar.gz, tar.xz, FOMOD zip, zip lồng tar.gz, zip chia phần .001–.003, zip đổi đuôi .rar, mod GI hash cũ + `bang_sua_hash_raiden.csv`), `Output/QA/fakegame/GTAV/` (`QA\14_GIA_LAP_GAME_GTA.bat`, xem tệp `15_`).
- Thứ tự UI: `1_` quay video → `20_PORTABLE_005_MOI.bat` (bản mới, không extension) → màn hình trống → Kho Extension (tự tải) → cài 1 (GTA V) → Cài tất cả → tắt/bật → Thêm Repo bằng URL website → GTA V (chọn exe, Script Hook V, -scOfflineOnly, FOMOD, bật mod, chạy game không UAC, Skin Menu với 2 biến thể Banshee) → BA (zip đổi đuôi, chia phần, lồng) → GI (sửa hash, dọn mod) → Tìm mod (15 nguồn, đổi game, tắt nguồn) → Cài đặt (nguồn, NSFW, Giới thiệu, Công cụ giải nén, Dự án GitHub, Hướng dẫn bản trong app) → cập nhật extension 1.0.2 → 1.0.3 (logo) → `21_NANG_CAP_PORTABLE_004_LEN_005.bat` (extension cũ được giữ) → bản cài Setup/MSIX (chủ dự án bấm UAC).
- Máy kiểm thử không có 7-Zip → nhánh tar.exe được thử thật; tệp chia phần cần 7-Zip/PeaZip (thông báo hướng dẫn cài).
- Logo khi nâng cấp: `QA\21_…` (portable-x64 có Data 0.0.4) → Nhật ký phải có "Extension icons backfilled: N" và thanh bên hiện logo không cần bấm.
- 7-Zip đi kèm: Giới thiệu → *Công cụ giải nén* bắt đầu bằng "7-Zip (đi kèm, ip7z/7zip)"; nhập `.zip.001` → Nhật ký "Extract … with …\7z\7zz.exe".
- Video 0.0.5: `Output/QA/video/yomi_qa_7228.mkv` (23:04 → giới hạn 90 phút). Không đưa lên GitHub.


## 0.0.6
- Giả lập game: `QA\10_GIA_LAP_GAME_GI.bat` (charmap đổi tên `GenshinImpact.exe`). Cần cấp quyền computer-use cho `genshinimpact.exe`, `winver.exe` (ứng dụng chạy kèm thử), nếu không hộp thoại của launcher bị che bởi ô đen.
- Kiểm tra bằng log portable `Output\QA\portable-006-x64\Data\Logs\yomi-<ngày>.log` (Companion started / WatchCompanions / CloseGame / Remote: …).
- Thanh tiến trình: *Kiểm tra toàn vẹn* trên portable chưa đủ importer → hỏi sửa → tải thật `xxmi_libs.zip` + `importer_gi.zip` → thấy thanh Tải xuống.
- Cài đặt bản cài: `QA\32_CAI_DAT_SETUP_APPX_006_ADMIN.bat` (chủ dự án bấm UAC), log `QA\install_log_006.txt`; chạy `6_CHAY_BAN_CAI_DAT.bat` / `7_CHAY_BAN_APPX.bat` (cần cấp quyền 2 mục "Yomi-Game Mod Launcher": MSIX + Program Files).

## 0.0.7 — Kiểm tra phần giao diện

- MSVC 2022: thiết lập `vcvarsall.bat amd64_x86` và `vcvarsall.bat amd64` trong hai phiên riêng; chạy `cl /Zs /std:c++17 /utf-8 /DWINVER=0x0601 /D_WIN32_WINNT=0x0601 /DUNICODE /D_UNICODE /EHsc /Ithird_party /Ithird_party\qrcodegen` cho `src/ui_gitools.cpp src/ui_game.cpp src/ui_search.cpp src/ui_settings.cpp src/main.cpp`. Cả hai exit 0 ngày 29/11/2026; warning C4010 chuyển Claude.
- Sau khi ghép lõi, chạy selftest hai kiến trúc và thực hiện kịch bản UI ở cuối `docs/HANDOFF_CODEX_0.0.7.md`. Lượt /Zs kiểm tra cú pháp/kiểu, chưa xác minh hành vi khi chạy.


### 0.0.7 — QA UI đợt 2
- /Zs x86/x64 đạt cho ui_game.cpp, ui_search.cpp, ui_settings.cpp. Khi chạy thật, kiểm tra source_url.txt với nguồn ngoài GameBanana, log bỏ qua PAK/cài đè, thông báo của tám nguồn web-only, cảnh báo FPS ở hai chế độ chạy và thao tác nhấp đúp công cụ GitHub.


### 0.0.7 — QA giao diện (Claude, computer use, có quay video)
- Chuẩn bị: `QA\10_GIA_LAP_GAME_GI.bat` hoặc tạo `Output\QA\fakegame\GI\GenshinImpact.exe` giả + `QA\55_GIA_LAP_RESHADE.bat` (dxgi.dll chứa chữ "ReShade"); mod thử trong `Output\QA\testmods_007\` (skin Aino để thử bảng hash, mod cũ cần sửa 7.2 có `AmberBlend.buf`).
- Mở thẳng mod vào `portable-007-x64\Data\Importers\GIMI\Mods\` bằng device_bash rồi bấm *Làm mới* nhanh hơn dùng hộp thoại.
- Explorer chỉ được cấp tier "click": điều hướng bằng nhấp đúp; hộp thoại Open của app thì gõ đường dẫn đầy đủ được.
- Kiểm tra kết quả trên đĩa sau mỗi thao tác (md5 `.buf` trước/sau khôi phục, nội dung `ReShade.ini`, `source_url.txt`) chứ không chỉ nhìn thông báo "thành công".
- Khi quay video: hộp thoại Open hiện OneDrive cá nhân ở thanh trái → cần che/cắt trước khi tải lên GitHub.

### 0.0.8 — Kiểm thử giao diện Codex
- Kiểm tra cú pháp src/ui_game.cpp, src/ui_settings.cpp, src/main.cpp bằng MSVC /Zs với vcvarsall amd64_x86 và amd64. Đối chiếu số mục theo nhóm 7/7/8/5/11/9/4.
- Trong lượt tích hợp, chuyển qua game 3Dmigoto, .pak và asset khi từng nhóm đang mở. Kiểm tra vị trí, nhãn mục không áp dụng, tab bị khóa, trạng thái nút gạt khi có mod bị loại trừ và khi bật/tắt từng mod. Kiểm tra danh mục importer, kiểm tra bản mới, mở trang nguồn và bộ lọc ghi công.

### 0.0.8 — QA tích hợp (Claude, computer use, có quay video)
- Selftest bản cài: không đọc được console của tiến trình admin → cho script ghi log vào tệp rồi đọc (`install_log_008.txt`). Selftest ReShade **thất bại nếu game giả còn mở** (ReShade từ chối bật/tắt khi game chạy) → đóng game giả trước khi selftest.
- Cấp quyền computer use cho bản MSIX bằng AUMID `YomiHub.YomiGameModLauncher_wga08xepayj4j!YomiGameModLauncher`; bản cài/portable bằng đường dẫn exe.
- 9 lỗi UI phát hiện khi QA (bảng importer trống, F10 lặp, vệt dải xung đột, nhãn Script Hook, ô thay thế không khung, chỉ nhập 1 tệp…) → xem TECHNICAL_UPDATE_NOTES 0.0.8.
- Video: hộp UAC làm dừng gdigrab; bấm "dừng quay" có thể không ăn → kiểm tra thời lượng, cắt bỏ phần ghi nhầm cửa sổ chat. Trước khi đẩy: làm mờ khung chat nổi bên phải + tên tài khoản OneDrive ở thanh bên Explorer, đổi `C:\Users\<tên>` trong log thành `%USERPROFILE%`.

## 0.0.9
- Android: `yh\qa_apk009\70_NOTE9_APK.bat` (cài + mở + ảnh + log crash trên Note 9 và emulator API 23), build lại `71_BUILD_APK.bat` (assembleRelease + lintRelease).
- Cài đặt Windows: `QA\63_KIEM_THU_CAI_DAT_MAY_THAT_ADMIN.bat` (MSI cài/chạy/gỡ giữ Data, Setup đè MSI → exit 2, MSI đè Setup → 1603, appxbundle) → `QA\install_test_009.txt`. Sandbox `61_SANDBOX_MSI.wsb` chỉ dùng cho cài/gỡ MSI (app bị Smart App Control chặn).
- Công cụ gốc: mod giả lập `Data\Importers\GIMI\Mods\QA Gaming Test\GamingQA.ini` (hash Gaming cũ) → Công cụ sửa mod → Công cụ gốc → GamingFix; kiểm tra `.ini`, `Data\Backups\ExternalTools`, log "External tool … started".

## 0.1.1 (12/12/2026)
- Script: `QA\50_PORTABLE_011_MOI.bat` (Portable sạch), `1_BAT_DAU_QUAY_VIDEO.bat`/`9_DUNG_QUAY_VIDEO.bat`, `10_GIA_LAP_GAME_GI.bat`, `54_DO_TOC_DO_KHOI_DONG.bat` (tự tải Portable bản trước từ Releases để so), `64_KIEM_THU_CAI_DAT_011_ADMIN.bat` (UAC), `8b_DONG_GAME_GIA_VA_BUILD_011.bat`.
- Mod thử `Output\QA\testmods_011` (bản lưu: `tests/test app/0.1.1/data`): nhiều ảnh + GIF + texture rác; cặp xung đột thật `deadbeef` (ps-t0) / giả `cafebabe` (chỉ hash); Endfield 3 lỗi.
- Thứ tự: cài 14 extension (xem tên tệp trên thanh tải) → chọn exe game giả → Cài/Cập nhật importer (đọc phiên bản XXMI trên dòng trạng thái) → nhập mod (hộp chọn nhiều tệp: dán đường dẫn thư mục + Enter, Ctrl+click) → băng xung đột → khung xem trước (bấm chuyển ảnh, GIF) → Sắp xếp 4 kiểu → Endfield: Sửa & bảo trì → Dọn & kiểm tra mod → Cài đặt: giao diện tối, Giới thiệu, Dự án GitHub (bộ lọc) → Tìm mod → Tải & cài → Kiểm tra cập nhật mod → đóng game giả → build lại → cài/gỡ thật (UAC) → đo khởi động.
