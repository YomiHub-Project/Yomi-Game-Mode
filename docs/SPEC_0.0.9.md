# SPEC 0.0.9 — Yomi-Game Mod Launcher (01/12/2026)

Nguồn yêu cầu: Google Sheet "Project - Yomi-Game Mod Launcher" (Feature Check → Update Apps 25 dòng, Update Extensions 16 dòng, Website Update, Website Game Mod 15 trang, Menu Mods 51 mục) và "Project GitHub" (mục XXV 33 dự án + Rar/Zip Unpack + Aniyomi/Mangayomi/Nekoyomi); tin nhắn chủ dự án 01/12/2026 22:19 + 22:27.
Quyết định chủ dự án (22:27, "Đồng ý"): Android = app Kotlin native (minSdk 23) quản lý/tìm/tải mod, mục chỉ có trên PC làm mờ "Chỉ có trên Windows"; Windows giữ Setup.exe + **thêm .msi** + Portable + .appxbundle (Win10+); Linux giữ Wine/Proton (AppImage + tar.gz); chia việc Claude / Google Antigravity (`/swarm`) / GitHub Copilot, tác nhân nào hết token thì chia phần còn lại cho tác nhân khác.

## Phân công
| Mã | Việc | Tác nhân | Tệp được sửa |
|---|---|---|---|
| A | **Ứng dụng Android** (`android/`) | **Google Antigravity** (`/swarm`) | chỉ `android/**`, `docs/HANDOFF_ANTIGRAVITY_0.0.9.md` (ghi tiến độ) |
| B1 | **Bộ cài .msi** (WiX) x86/x64/arm64 | **GitHub Copilot** | `installer/wix/**`, `tools_src/build_msi.ps1` |
| B2 | Repo **Yomi-Game-Mod-FPS**: `fps.json` + README Standard + `INTEGRATION_GUIDE.md` | Copilot | repo đó |
| B3 | Repo **Yomi-Game-Mode-Search**: `sources.json` + README + `EXTENSION_SEARCH_GUIDE.md` | Copilot | repo đó |
| B4 | README Standard + About cho **League-Of-Legend-Mod-Tool-Yomi**, **The-Witcher-3-Mod-Tool-Yomi**; Yomi-Website: trang Tải về 0.0.9, mục Android, icon LoL/W3 | Copilot | các repo đó (KHÔNG sửa `game-mod/extensions.json` — Claude sửa) |
| B5 | Báo cáo cập nhật upstream (Feature Check dòng 4): repo gốc nào có bản mới so với bản đang dùng | Copilot | `docs/UPSTREAM_CHECK_0.0.9.md` |
| C | Lõi Windows: extension `lol` + `w3` (kiểu mod mới), danh mục FPS/Search tải từ 2 repo mới, phiên bản 0.0.9, selftest v9, build, ký, QA, video, phát hành, ghi chú, A.I Brain | **Claude** | `src/**`, `extensions/**`, script build, Yomi-Website `game-mod/extensions.json` |

Quy tắc chung: đọc `AGENTS.md`, `A.I Brain - Second Brain/` (13 tệp), `TECHNICAL_UPDATE_NOTES.md` trước; **append** một dòng vào `PROGRESS_TIEN_DO.md` **mỗi 5 phút** (`- dd/mm/yyyy HH:MM — [Tác nhân] việc đã làm / đang làm`); không commit `*.pfx`, keystore, mật khẩu; không cheat/bypass anti-cheat/vượt Cloudflare; không đóng gói logo bên thứ ba (logo Yomi + logo game từ repo Yomi-Logo theo sheet được phép vì chủ dự án cung cấp). Xong phần mình ghi `<TÁC NHÂN> 0.0.9 DONE` cuối tệp HANDOFF của mình.

## A. Android (Antigravity) — xem `docs/HANDOFF_ANTIGRAVITY_0.0.9.md`

## B. Copilot — xem `docs/HANDOFF_COPILOT_0.0.9.md`

## C. Lõi Windows (Claude)
- **C1 Extension `lol` (League of Legends)** — `ModType::Tool`: mod `.fantome`/`.wad.client`/`.zip` quản lý qua **cslol-manager** (LeagueToolkit, GPL-3.0) tải từ Releases của tác giả; app chép mod vào `installed/` của cslol-manager, bật/tắt bằng `profiles`, khởi chạy = mở cslol-manager. Cảnh báo: mod skin vi phạm điều khoản Riot, dùng tự chịu rủi ro. Không tích hợp `siu_434-lite` vào app (công cụ cũ cho client 2013, chỉ để tham khảo trong repo).
- **C2 Extension `w3` (The Witcher 3)** — `ModType::Folder`: mod là thư mục `modXXX` → `<game>\mods\`, DLC `dlcXXX` → `<game>\dlc\`; tắt = chuyển vào `<game>\mods_disabled\`; Script Merger (AnotherSymbiote/WitcherScriptMerger, MIT) mở từ *Công cụ*. Nguồn tìm: Nexus `witcher3`, ModDB.
- **C3** `fps.cpp`/`search.cpp` đọc danh mục `fps.json` / `sources.json` từ 2 repo mới (cache `Data\Extensions\*.cache` → bản biên dịch sẵn), giống importers 0.0.8.
- **C4** YOMI_VERSION 0.0.9; `SelftestV9`; build MSVC x86/x64/ARM64 + ký; gói Setup/MSI/Portable/appxbundle/AppImage/tar.gz; quét import Win7.
- **C5** QA mọi tính năng (Windows + Android APK do Antigravity build) có ảnh + video; phát hành `v0.0.9`; README; TECHNICAL_UPDATE_NOTES (6 mục); A.I Brain; dọn tệp cũ trên máy.

## Tên tệp đầu ra (`Output/`)
`YomiGameModLauncher-0.0.9-arm64-v8a.apk`, `-armeabi-v7a.apk`, `-x86_64.apk`, `-Setup.exe`, `-x64.msi`, `-x86.msi`, `-arm64.msi`, `-Portable-{x64,x86,arm64}.zip`, `.appxbundle`, `-x86_64.AppImage`, `-Linux-x86_64.tar.gz`, `Yomi-Project.cer`.
