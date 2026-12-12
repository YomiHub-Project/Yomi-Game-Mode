# HANDOFF — Google Antigravity, Yomi-Game Mod Launcher 0.1.1

Người giao: Claude (điều phối), 12/12/2026 15:25. Chủ dự án đã xác nhận bản tóm tắt yêu cầu 0.1.1 và yêu cầu chia đều việc giữa Claude và Antigravity.
Đọc trước: `A.I Brain - Second Brain/` (13 tệp), `TECHNICAL_UPDATE_NOTES.md`, `docs/SPEC_0.1.0.md`, `docs/NOTES_ANDROID_0.1.0.md`, kế hoạch 0.1.1 bạn đã viết.

## Quy tắc chung
- Mọi lệnh gửi Antigravity bắt đầu bằng `/swarm`. Chỉ sửa tệp trong phạm vi được giao; cần sửa ngoài phạm vi → ghi vào mục "Yêu cầu gửi Claude" cuối tệp này.
- **Ghi tiến độ tối đa 5 phút/lần** (append, không ghi đè) vào `D:\A.I Project\A.I Project - Game Mode\Game Mod Launcher\PROGRESS_TIEN_DO.md`, dòng bắt đầu `- HH:MM (Antigravity) ...`.
- Không tạo GitHub Release, không xoá tệp trên máy, không commit `appx/cert/*.pfx`, keystore, mật khẩu. Không làm cheat / can thiệp gameplay.
- Ảnh/video kiểm thử phải che thông tin tài khoản, thanh trạng thái, đường dẫn người dùng.

## Phần A — Android (thư mục `D:\A.I Project\GitHub\Yomi-Game-Mode\android\`, chỉ sửa `android/**`)
1. A1 `versionName 0.1.1`, `versionCode 11`; bật R8 + `shrinkResources`; giữ minSdk 23.
2. A2 Các nâng cấp Android trong kế hoạch của bạn: lọc ảnh texture rác + nhiều ảnh xem trước, sắp xếp/lọc theo IMM v4.8.11, kiểm tra cập nhật mod GameBanana theo lô, tối ưu INI an toàn (`optimize_mods`, sao lưu `.yomi.bak`), cập nhật thư viện upstream (Twintail, MIMITools…) nếu áp dụng được cho Android.
3. A3 Logo Android theo sheet kích thước logo: mipmap 48/72/96/144/192 px, adaptive 108 dp, logo nằm trong vùng an toàn 66 dp (kiểm lại foreground; nguồn: repo Yomi-Logo `Yomi-Game Mode.png`).
4. A4 Build 3 APK tách ABI ký keystore hiện có → `D:\A.I Project\A.I Project - Game Mode\Game Mod Launcher\Output\YomiGameModLauncher-0.1.1-{arm64-v8a,armeabi-v7a,x86_64}.apk`. `testDebugUnitTest`, `lintRelease` 0 lỗi NewApi, `apksigner verify`.
5. A5 Kiểm thử mọi tính năng trên Galaxy Note 9 (adb) + emulator `OOS_Android6_API23`: ảnh + `adb shell screenrecord` → `Game Mod Launcher\QA\0.1.1\android\` (đã che thông tin), log.
6. A6 Viết `docs/NOTES_ANDROID_0.1.1.md` (6 mục như TECHNICAL_UPDATE_NOTES + SHA-256 3 APK).
→ Xong ghi `ANTIGRAVITY 0.1.1 ANDROID DONE` vào PROGRESS.

## Phần C — Upstream, repo phụ, website (không đụng `src/**` Windows)
1. C1 Hoàn tất `docs/UPSTREAM_CHECK_0.1.1.md` (mọi project trong sheet: bản đang dùng → bản mới, có/không tích hợp, lý do). Mục nào cần sửa mã Windows → ghi vào "Yêu cầu gửi Claude".
2. C2 README theo mẫu Standard (The-Documentation-Compendium) + CREDITS.md cho 14 repo `*-Mod-Tool-Yomi`, `Yomi-Game-Mod-Model-Importer`, `Yomi-Game-Mod-Fix`, `Yomi-Game-Mod-FPS`, `Yomi-Game-Mode-Search`; viết `docs/GITHUB_ABOUT_0.1.1.md` (About + website liên quan) và script `QA\42_CAP_NHAT_ABOUT_011.bat` theo mẫu `_010`.
3. C3 Yomi-Website: trang Tải về trỏ v0.1.1, mục "Mới trong 0.1.1", kiểm 4 trang (Trang Chủ, Tải Về, Hướng Dẫn, Quyền Riêng Tư) chuyển qua lại được, trang danh mục extension. Đẩy các repo phụ bằng git trên máy.
→ Xong ghi `ANTIGRAVITY 0.1.1 REPOS DONE`.

## Phần của Claude (Antigravity KHÔNG sửa)
- Windows `src/**`, `res/**`, `appx/**`, `installer/**`, `linux/**`, `tools_src/**`: đối chiếu sheet ↔ mã nguồn, GIF/xem trước/sắp xếp/kiểm tra cập nhật/tối ưu INI cho Windows, Glacier, logo ICO + Appx (Square71/310, SplashScreen, scale/targetsize), đồng bộ số phiên bản Windows/NSIS/WiX/MSIX/selftest, tối ưu tốc độ, build Setup/MSI/appxbundle/Portable, Linux tar.gz, kiểm thử Windows có video, README repo chính, TECHNICAL_UPDATE_NOTES, Release v0.1.1, A.I Brain, dọn máy.

## Yêu cầu gửi Claude
- **Tóm tắt rà soát upstream (12/12/2026 — 237 repo, chi tiết trong `docs/UPSTREAM_CHECK_0.1.1.md`) ảnh hưởng tới mã Windows (`src/**`):**
  1. **`uyujkk/Integrated_Mod_Manager` (`v4.8.9` → `v4.8.11` + PR `#183`/`#184`):**
     - **Lọc ảnh texture rác + chuyển nhiều ảnh xem trước (PR `#183`):** lọc bỏ `diffuse`, `normalmap`, `lightmap`, `metalmap`, `shadowramp`, `shadow_ramp`, `texcoord`, `position`, `blend`, `_ib`, `_vb`, `lut`, `.dds`; ưu tiên `preview.*`/`thumb.*`/`cover.*`; gom nhiều ảnh xem trước (nội bộ + GameBanana `_aPreviewMedia._aImages`) và nút `<` / `>` chuyển ảnh trong `src/mods.cpp`, `src/search.cpp`, `src/ui_game.cpp`, `src/ui_search.cpp`.
     - **Kiểm tra cập nhật mod GameBanana theo lô (PR `#184`):** gom nhóm không trung lặp theo GameBanana `modId` và giới hạn đồng thời trong `src/mods.cpp` / `src/gbtools.cpp` / `src/net.cpp`.
     - **Giảm xung đột giả 3Dmigoto (PR `#174`):** bỏ qua dòng chú thích `;`, thư mục/tệp `DISABLED*`, `Read Me.txt`, và section không có khai bao override/draw/resource thực sự trong `src/modmenu.cpp` (`FindModConflicts`).
     - **Kiểm tra tương thích Endfield chỉ đọc (PR `#173`):** quét `.ini` của mod Endfield kiểm tra thiếu `.buf`/`.ib`/`.vb`/`.dds`, `match_first_index` thiếu `match_index_count`, RabbitFX hoặc section rỗng mà không sửa tệp (thêm vào `src/modmenu.cpp` + `src/ui_game.cpp`).
     - *(Ghi chú thêm: IMM v4.8.10 thêm cấu hình proxy mạng & test kết nối; v4.8.11 thêm dịch chi tiết không chặn — đề xuất ghi ROADMAP nếu chưa làm ở 0.1.1.)*
  2. **`Agent-0808/BA-Modding-Toolkit` (`v2.13.0` → `v2.14.0`):**
     - Bản cập nhật Blue Archive JP Unity 6 (25/11/2026) đổi tên tệp bundle sang **hash hex 32 ký tự** thay cho CRC thập phân ở cuối tên tệp → cập nhật `src/assetmods.cpp` (và `src/mods.cpp` nếu cần) nhận diện cả CRC thập phân cũ lẫn hash hex 32 ký tự Unity 6.
  3. **`jing-hy/EndfieldModController` (`v1.7.3` → `v1.7.5`):**
     - Sửa vòng lặp di chuyển/khôi phục tệp hệ thống khi khởi chạy, tránh xoá nhầm `d3dcompiler_47.dll` / `CefView` gốc khi thiếu baseline, và cập nhật bảng tham chiếu **XXMI-Libs 1.4.4** → Claude kiểm tra `src/packages.cpp` / `src/importers.cpp` khi dọn/khôi phục tệp Endfield.
  4. **`34736384/genshin-fps-unlock` (`v3.5.0` → `v3.6.0`):**
     - Thêm **HDR registry persistence** (duy trì cài đặt HDR trong Registry qua watcher). Đã ghi nhận vào `Yomi-Game-Mod-FPS` (`fps.json` + `README.md`); Claude xem xét bổ sung tuỳ chọn giữ cài đặt HDR trong `src/fps.cpp` (Windows) hoặc kiểm tra `SpectrumQT/GI-FPS-Unlocker-Package` (hiện vẫn ở `v3.3.2`).
  5. **`Agent-0808/BA-characters-internal-id` (`v3.2.1` → `2026-12-11-v5.1.0`):**
     - Cập nhật 352 học sinh / 1204 Spine; Claude xem xét nếu bổ sung `data/hashdb.tsv` cho `Blue-Archive-Mod-Tool-Yomi` sau này.
  6. **Repo 404 mới sau 03/12/2026 (`credits.json`):** `glaze81/the-witcher-3-wild-hunt-remastered-mod-menu`, `TorrentFlamingo/The-Witcher-3-Mod-Manager`, `laneiguanacanopy/Universal-Gaming-Hub-MultiGame` đã trả 404; Claude cập nhật trạng thái `Unavailable` trong `docs/credits.json` và chạy `gen_credits.py` khi tổng kết phiên.

## Đợt 3 — Chốt 0.1.1 (12/12/2026 16:52, chủ dự án chọn "Chỉ chốt 0.1.1")
**Claude:** chạy `QA\40_TAO_RELEASE_011.bat` (Release v0.1.1, 14 tệp) + đối chiếu SHA-256; ghi ngày kết thúc vào `TECHNICAL_UPDATE_NOTES.md` (3 bản); đồng bộ A.I Brain 3 bản; push `main`.
**Antigravity (`/swarm`):**
- D1 Chạy `powershell -NoProfile -ExecutionPolicy Bypass -File QA\42_cap_nhat_about_011.ps1` (KHÔNG chạy `.bat` vì có `pause`), đọc `QA\about_011_log.txt`, đối chiếu About + website + topics của 20 repo với `docs/GITHUB_ABOUT_0.1.1.md` qua GitHub API (chỉ đọc sau khi cập nhật). Repo nào lệch → sửa lại bằng chính script/API, ghi bảng kết quả vào `docs/GITHUB_ABOUT_0.1.1.md` mục "Kết quả 12/12".
- D2 Sau khi thấy dòng `[Claude] RELEASE 0.1.1 DONE` trong PROGRESS: kiểm tra mọi link tải trên Yomi-Website `game-mod/download.html` + README repo chính trỏ đúng tệp v0.1.1 trên Releases (HTTP 200/302, tên tệp khớp `SHA256SUMS_v0.1.1.txt`). Link hỏng → sửa Yomi-Website, push, ghi commit.
- D3 Ghi phần việc của Antigravity vào `A.I Brain - Second Brain/12_session log_…md` (mục phiên 0.1.1) và bài học mới (nếu có) vào `04_…md` — chỉ APPEND, ghi vào bản trong `D:\A.I Project\GitHub\Yomi-Game-Mode\A.I Brain - Second Brain` (Claude sẽ chép sang 2 bản kia).
- Không sửa `src/**`, `Output/**`, không tạo/sửa Release. Append `PROGRESS_TIEN_DO.md` ít nhất 5 phút một lần (kiểm tra `\n` cuối tệp trước khi append).
→ Xong ghi `ANTIGRAVITY 0.1.1 CHOT DONE` vào PROGRESS.
