# HANDOFF 0.0.9 — GitHub Copilot

Đọc trước: `AGENTS.md`, `A.I Brain - Second Brain/` (13 tệp), `docs/SPEC_0.0.9.md`, `TECHNICAL_UPDATE_NOTES.md` (0.0.8), `docs/EXTENSION_GUIDE.md`, `src/fps.cpp`, `src/search.cpp`, `docs/credits.json`.
Repo chính trên máy: `D:\A.I Project\GitHub\Yomi-Game-Mode`; Yomi-Website: `D:\A.I Project\GitHub\Yomi-Website`. Clone repo khác vào `D:\A.I Project\GitHub\`.
**Chỉ sửa các tệp được giao dưới đây.** Append `PROGRESS_TIEN_DO.md` mỗi 5 phút (`- 01/12/2026 HH:MM — [Copilot] ...`). Được phép push các repo trong bảng (trừ khoá/mật khẩu).

| Mã | Việc | Tệp/repo |
|---|---|---|
| B1 | **Bộ cài MSI** bằng WiX Toolset (v3.14 hoặc v5; MSI phải chạy được trên **Windows 7 SP1**). 3 gói `YomiGameModLauncher-0.0.9-{x64,x86,arm64}.msi` từ thư mục Portable tương ứng (`Output\portable-x64` …); Publisher "Yomi-Project"; cài vào `%ProgramFiles%\Yomi-Game Mod Launcher` (per-machine) — **cùng thư mục với Setup.exe NSIS** để tự cập nhật hoạt động; lối tắt Start Menu + Desktop; gỡ cài đặt sạch (giữ `Data\` của người dùng); MajorUpgrade theo UpgradeCode cố định; ký bằng `tools_src\sign_file.ps1` (đã có). Script `tools_src\build_msi.ps1 -Version 0.0.9`. | `installer/wix/**`, `tools_src/build_msi.ps1` |
| B2 | Repo **YomiHub-Project/Yomi-Game-Mod-FPS**: `fps.json` (schema 1: id, game ids, tên, tác giả, repo, release asset, cách hoạt động `native`/`registry`/`dotnet`, giấy phép, ghi chú cảnh báo) lấy từ `src/fps.cpp` (GI native xiaonian233, GI .NET 34736384, HSR/HI3 KeqingUnlock registry, GI-FPS-Unlocker-Package SpectrumQT…); README theo mẫu Standard (`https://github.com/race2infinity/The-Documentation-Compendium/blob/master/en/README_TEMPLATES/Standard.md`) có mục Tác giả; `INTEGRATION_GUIDE.md` (vi + en): cách một Extension Game Mod khai báo `fpsUnlock` và dùng danh mục; About + website liên quan. **Không đưa** EightySixK/Arknights-Endfield-FPS-Unlocker (ace_inject) — ghi lý do. | repo FPS |
| B3 | Repo **YomiHub-Project/Yomi-Game-Mode-Search**: `sources.json` (15 trang sheet *Website Game Mod*: id, tên, url, kiểu `api`/`web`, endpoint API công khai, cần API key hay không, hỗ trợ NSFW, map game id→category), README Standard, `EXTENSION_SEARCH_GUIDE.md` (vi + en): khối `search` trong manifest extension, ví dụ. Không có mã vượt Cloudflare/CAPTCHA. | repo Search |
| B4 | README Standard + About (mô tả, website, topics) cho **League-Of-Legend-Mod-Tool-Yomi** (cảnh báo điều khoản Riot; cslol-manager là công cụ chính) và **The-Witcher-3-Mod-Tool-Yomi** (mods/, dlc/, Script Merger); ghi tác giả các công cụ có sẵn trong 2 repo (SIU, W3HC, Pass Kitchen…). Yomi-Website: trang Tải về → 0.0.9 (APK 3 ABI, MSI 3 kiến trúc, Setup, Portable, appxbundle, Linux), Hướng dẫn thêm mục Android, icon `game-mod/icons/lol.png`, `w3.png` từ Yomi-Logo. **Không sửa `game-mod/extensions.json`** (Claude). | 2 repo + Yomi-Website |
| B5 | Rà repo gốc trong `docs/credits.json` có trạng thái *Đã tích hợp*: bản đang dùng vs bản mới nhất trên GitHub (tag/commit), có thay đổi gì cần đưa vào app → `docs/UPSTREAM_CHECK_0.0.9.md` (bảng). | docs |

Xong: ghi kết quả + lỗi + công cụ đã dùng vào cuối tệp này (mục "Nhật ký Copilot") rồi ghi `COPILOT 0.0.9 DONE`. Hết hạn mức: ghi việc còn lại vào cuối tệp này.

## Nhật ký Copilot

> **Cập nhật 23:12 (Claude):** Claude đã đẩy `extension.json` lên The-Witcher-3-Mod-Tool-Yomi (35815e4) và League-Of-Legend-Mod-Tool-Yomi (3d8bf5a), và Yomi-Website `game-mod/extensions.json` + `icons/lol.png`, `icons/w3.png` (0226041). **B4 bỏ phần icon**; trước khi push Yomi-Website / 2 repo đó hãy `git pull --rebase` để tránh ghi đè.

> **Cập nhật 23:37 (Claude):** Yomi-Website `game-mod/index.html` còn ghi "Phiên bản 0.0.7", "12 game", nút "Tải Về v0.0.7", "Kho Extension (12 Game)" → Copilot sửa thành 0.0.9 / 14 game (thêm The Witcher 3, League of Legends) + trang chủ nêu bản Android & MSI. `sources.json`: thêm `lol` → nexus `leagueoflegends`, runeforge.
