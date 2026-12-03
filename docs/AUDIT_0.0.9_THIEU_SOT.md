# Rà soát thiếu sót bản 0.0.9 — đầu vào cho 0.1.0

Ngày: 03/12/2026 22:05–22:40 (Claude). Mã kiểm tra: `YomiHub-Project/Yomi-Game-Mode` commit `f98c70c`, các repo vệ tinh (clone nông), sheet "Project - Yomi-Game Mod Launcher" + "Project GitHub". Chi tiết từng repo gốc: `UPSTREAM_STATUS_2026-12-03.md`.

## 1. Repo gốc (upstream)
- Sheet có **237 repo GitHub** liên quan (mục XXV + các dự án nêu ở dòng 29 Update Apps). `UPSTREAM_CHECK_0.0.9.md` chỉ ghi 52 repo, và gần như mọi dòng là "Chưa xác định baseline; chưa kết luận" → thực chất **chưa so sánh**.
- 180 repo chưa từng được kiểm tra; **110 repo không có trong `credits.json`** (chưa đánh giá tích hợp/loại trừ).
- 6 repo có commit mới sau 0.0.9: libarchive (sau v3.8.11), PeakyModManager_v3 **v1.4.0**, EndfieldModController **v1.7.3**, Integrated_Mod_Manager **v4.8.9**, BA-Modding-Toolkit (commit mới sau v2.13.0), Yomi-Game-Mod-Fix (701b159, của dự án).
- 6 repo không truy cập được (đã xoá/đổi tên): kodjodevf/mangayomi, kodjodevf/M-Extension-Server, elkar5334/thunderstore-mod-manager, 3 repo mod menu ZZZ/GTA V.
- Repo hữu ích chưa đánh giá: LeagueToolkit (cslol-manager, ltk-manager, league-mod, LeagueToolkit), WitcherScriptMerger, Systemcluster/w3modmanager, Aelto/tw3-modlist-manager, djkovrik/W3ModMerger, Vonksdesu/ZZZ-Mod-Fixer, natanarcosta/zzz-mm, yyIntsuki/IniAnchor, Agent-0808 (Blue-Archive-Mod-Loader, BA-Font-Replacer, BA-Term-Replacer), SilvVF/mod_dini, KSP-SpaceDock/SpaceDock, crosire/reshade-shaders và các bộ shader ReShade, CloudScraper, CloakBrowser, fingerprintjs/creepjs, 7 dự án GIF Viewer.
- Cần ghi lý do loại trừ (cheat/hack/mod menu/vượt anti-cheat/NSFW): DrHaZe1888/Zenless-Zone-Zero-Hack, Tower-of-Fantasy-Cheats, Leoquinity/BypassDebuggerDetection, Kramar1337/AHK, các repo "mod-menu", zzz nsfw-enhancer/patchworks, Android-Mod-Menu-BNM, Tool-injector-Mod-Menu…

## 2. Tìm mod (Update Apps dòng 29)
- Windows: chỉ 7/15 nguồn tìm và tải trong app (GameBanana, Nexus*, CurseForge*, Modrinth, Thunderstore, SpaceDock, ModWorkshop; *cần API key). **8 nguồn mở trình duyệt ngoài**: ModDB, AyakaMods, Steam Workshop, GTA5-Mods, ModTheSims, Planet Minecraft, Flightsim.to, RuneForge → trái yêu cầu "không cần vào trình duyệt".
- Windows: trang thông tin mod lấy từ web chỉ có GameBanana + Modrinth (`GetModDetail`); Android có 7 nguồn → hai nền tảng không đồng nhất.
- Windows: không có WebView2 trong app, không xử lý Cloudflare (0 kết quả grep), dù sheet yêu cầu dùng Chromium/Cloudflare/CloudScraper/CloakBrowser/Browser Fingerprint.
- Android: WebView trong app **không có DownloadListener** → bấm tải trên trang web-only không tải về app, không lưu link mod/trang tải.

## 3. Android
- Menu Mods: chỉ **22/52 mục** hoạt động; 30 mục làm mờ "Chỉ có trên Windows". Một số làm được trên Android: Kiểm tra cập nhật mod, Cập nhật tất cả, Áp dụng lại tất cả, Công cụ (game tương ứng) (`toolLinks`), Tài liệu MMT/MIMITools, Tạo shortcut (ShortcutManager), Cập nhật bảng nhân vật (hashdb), Model Importer (tải về thư mục mod).
- Không đọc danh mục `fps.json`, `sources.json`, `tools.json` (0 kết quả grep).

## 4. FPS Unlocker (dòng 23)
- `fps.json` chỉ 3 mục: GI (2 bản) + HSR/HI3 (KeqingUnlock). 11/14 game không có mục FPS hoặc lý do "không hỗ trợ". Repo FPS không chứa bộ cài "tải sẵn" như sheet yêu cầu.

## 5. Repo vệ tinh
- Thiếu CREDITS.md (quy tắc 0.0.8): League-Of-Legend-Mod-Tool-Yomi, The-Witcher-3-Mod-Tool-Yomi, Yomi-Game-Mod-FPS, Yomi-Game-Mode-Search.
- README chưa đủ mẫu Standard (3 mục so với 7 ở các repo khác): 4 repo trên.
- League-Of-Legend-Mod-Tool-Yomi chứa 57 tệp nhị phân `siu_434-lite/` (Skin Installer Ultimate bản cũ, .exe/.dll) trong git, không có CREDITS/giấy phép rõ.
- 14 repo extension chỉ có `extension.json` + README (+CREDITS): mã xử lý vẫn nằm trong app. Sheet ghi "đẩy toàn bộ code liên quan lên đó" → cần chủ dự án chốt cách hiểu.

## 6. Không phải thiếu sót (đã kiểm tra)
- Glacier: chỉ exe + dữ liệu mã hoá + `anti-ban.json`, không có mã nguồn → giữ quyết định không tích hợp (0.0.4).
- Website: đủ 4 trang (Trang chủ, Tải về, Hướng dẫn, Quyền riêng tư) + Kho Extension trong guide.html.
- Windows: Kiểm tra cập nhật mod, preset, playlist, F10, ReShade, Script Hook V, FrameAnalysis, khôi phục game gốc, NSFW, bật/tắt extension, nhật ký, tự cập nhật — có trong mã.
