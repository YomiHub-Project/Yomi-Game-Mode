# SPEC 0.0.8 — Yomi-Game Mod Launcher (30/11/2026)

Nguồn yêu cầu: Google Sheet "Project - Yomi-Game Mod Launcher" (Feature Check → Update, Menu Mods, Website Update, Website Game Mod),
"Project GitHub" mục XXV + Rar/Zip Unpack Project + Aniyomi/Mangayomi/Nekoyomi; tin nhắn chủ dự án 30/11/2026 08:33–08:41.
Hợp đồng: khối `0.0.8` cuối `src/core.h`. Phân công: **Claude** = lõi, dữ liệu, repo, build, ký, QA, phát hành; **ChatGPT Codex** = giao diện (`docs/HANDOFF_CODEX_0.0.8.md`).
Quyết định chủ dự án: Linux tiếp tục chạy bản Windows qua Wine/Proton (1a); giao UI cho Codex (2b); **mọi repo phải ghi tác giả các project GitHub và phần mềm liên quan**.

## Kết quả rà sheet với mã 0.0.7 (grep, 30/11/2026)
| # | Yêu cầu (sheet) | Hiện trạng 0.0.7 | Việc 0.0.8 |
|---|---|---|---|
| U32 | Đẩy toàn bộ cài đặt Model Importer lên `Yomi-Game-Mod-Model-Importer`, tích hợp sẵn vào app | Repo trống (LICENSE + README 2 dòng); app tải thẳng từ repo gốc, nguồn ghi cứng trong manifest | **A** (Claude) + **C3** (Codex) |
| U36 + Menu Mods | Mọi extension có đủ 51 mục, cùng vị trí | `ui_game.cpp:1521–1612` ẩn mục theo loại game → bố cục khác nhau | **C1** (Codex) |
| Menu Mods | "Bật/Tắt tất cả (thay bằng nút gạt)" | 2 nút *Bật tất cả* / *Tắt tất cả* | **C2** (Codex) |
| Feature Check 2 + yêu cầu 08:41 | Tác giả các project GitHub & phần mềm liên quan trong mọi repo; *Dự án GitHub đã sử dụng* | `kProjects` 98 mục, thiếu 36 repo của sheet, không có tác giả/giấy phép | **B** (Claude) + **C4** (Codex) |
| Yêu cầu 08:33 | Win7+ x86/x64, ARM64, Linux; tối ưu tốc độ/dung lượng | Đã nhắm Win7 (MSVC /MT, 0x0601) — cần kiểm lại sau mã mới | **D** (Claude) |
| U34 | FPS Unlocker mọi game tải sẵn | GI native + HSR/HI3 registry | Endfield FPS Unlocker (EightySixK) **không tích hợp**: dùng `ace_inject.dll` can thiệp anti-cheat ACE (ghi lý do trong credits) |
| U11 | Glacier | chỉ exe + dữ liệu mã hoá + `anti-ban.json` | Không tích hợp (ghi lý do) |

## A. Model Importer (importers.cpp — Claude)
- Repo `YomiHub-Project/Yomi-Game-Mod-Model-Importer`: `importers.json` (schema 1), `d3dx/<ID>.ini` (giá trị mặc định khuyến nghị), README chuẩn Standard + bảng tác giả/giấy phép từng importer, `CREDITS.md`.
- Trường của mỗi importer = `ImporterDef` trong core.h. 7 mục: GIMI, HIMI, SRMI, WWMI, ZZMI, EFMI, 3DMIGOTO.
- App: snapshot catalog = cache `DataDir()\Extensions\importers.cache` → nếu hỏng dùng bản biên dịch sẵn. `RefreshImporterCatalog` tải
  `https://raw.githubusercontent.com/YomiHub-Project/Yomi-Game-Mod-Model-Importer/main/importers.json`, kiểm `schema==1`, id hợp lệ, owner/repo khác rỗng.
- `InstallOrUpdateImporter` lấy nguồn qua `ResolveImporterSource` (Cfg().impSource 0 = catalog, 1 = repo gốc trong manifest). Gói nhị phân vẫn tải từ Releases của tác giả gốc.
- `d3dxDefaults` chỉ ghi khi khoá chưa có (không đè cài đặt người dùng).
- `StartupImporterCheck`: nếu `impCheckOnStart` → luồng nền, chỉ kiểm importer đã cài; `impAutoUpdate` → cài cập nhật khi game không chạy. Kết quả ghi Nhật ký + cache cho UI.

## B. Ghi công (credits — Claude)
- Nguồn duy nhất `docs/credits.json`: 126 repo của sheet + phần mềm đi kèm (7-Zip, miniz, qrcodegen, genshin-fps-unlock, ORFix/LeoTools, XXMI-Libs…) + công cụ build (MSVC, Windows SDK, NSIS, appimagetool, ffmpeg cho QA). Mỗi mục: nhóm, dự án, **tác giả**, link, **giấy phép** (đọc tệp LICENSE thật), trạng thái, ghi chú vi/en, nsfw.
- `tools_src/gen_credits.py` sinh: `src/credits_data.inc` (app), `CREDITS.md` (repo app + Model Importer + Mod-Fix + 12 extension, mỗi repo phần liên quan + phần chung), khối README "Tác giả / Ghi nhận", trang `Yomi-Website/credits.html`.

## C. Giao diện (Codex) — chi tiết ở HANDOFF_CODEX_0.0.8.md
C1 Menu Mods thống nhất 51 mục; C2 nút gạt Bật/Tắt tất cả; C3 Cài đặt → nhóm *Model Importer*; C4 *Dự án GitHub đã sử dụng* dùng `GetCredits` (cột Tác giả, Giấy phép, Trạng thái).

## D. Tương thích & hiệu năng (Claude)
- Quét import x86/x64: subsystem 6.01, không `api-ms-win-*`, không API Win8+ (danh sách cấm trong `tools_src/check_imports.py`). ARM64: Win10+.
- Đo khởi động (Nhật ký `Startup … ms`) và dung lượng so với 0.0.7; Linux: script Wine/Proton + AppImage/tar.gz.

## E. Selftest
`SelftestV8`: catalog fallback hợp lệ 7 mục, parse JSON mẫu + từ chối JSON sai schema, `ResolveImporterSource` theo impSource, `d3dxDefaults` không đè khoá có sẵn, `GetCredits` > 120 mục, không mục nào thiếu tác giả/giấy phép.
