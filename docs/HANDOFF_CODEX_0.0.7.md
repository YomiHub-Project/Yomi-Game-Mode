# HANDOFF — Claude → ChatGPT Codex (Yomi-Game Mod Launcher 0.0.7) — 2026-11-29 21:45 UTC+7

Thư mục: `D:\A.I Project\A.I Project - Game Mode\Game Mod Launcher`. Đọc trước: `AGENTS.md`, `A.I Brain - Second Brain/00…12`,
`TECHNICAL_UPDATE_NOTES.md` (mục 0.0.6), **`docs/SPEC_0.0.7.md`**, khối `0.0.7` cuối `src/core.h`, `src/ui.h`.

## BƯỚC 1 — RÀ SOÁT YÊU CẦU (làm trước, ~10 phút)
Chủ dự án yêu cầu Codex tự tóm tắt yêu cầu bản 0.0.7 để bắt chỗ Claude còn sót. Đọc `docs/REQUIREMENTS_0.0.7_SHEETS.md` (bản chép
2 Google Sheet) + `docs/SPEC_0.0.7.md`, rồi ghi vào cuối tệp này mục **"CODEX REVIEW 0.0.7"**:
1. Tóm tắt (tiếng Việt, gạch đầu dòng) toàn bộ yêu cầu của bản cập nhật theo cách Codex hiểu.
2. Danh sách **thiếu sót / mâu thuẫn**: dòng sheet nào hoặc dự án GitHub nào trong sheet chưa có trong SPEC hoặc chưa có trong mã
   (grep `src/` để chứng minh), và đề xuất.
Không sửa mã ở bước này.

## BƯỚC 2 — VIỆC CỦA CODEX (chỉ sửa các tệp sau; Claude làm lõi song song)
1. **`src/ui_gitools.cpp` (mới) + khai báo `void ShowGenshinTools(HWND owner);` trong `src/ui.h`** — cửa sổ *Công cụ Genshin* (SPEC mục D):
   5 tab: Thành tựu (ListView có checkbox, lọc nhóm + tìm, đếm đã đạt/tổng + nguyên thạch), Máy tính nguyên liệu (chọn nhân vật/vũ khí,
   cấp từ→tới, đột phá, 3 thiên phú; bảng kết quả `GiCharacterCost`/`GiWeaponCost`), Lịch bí cảnh (`GiDomainsToday`, chọn ngày; máy chủ
   `Cfg().giServer`), Tier list (5 hàng S–D, thêm/bớt nhân vật bằng menu, `GiSaveTierList`), Thánh di vật (`GiArtifactChance`).
   Lần đầu mở: luồng phụ `GiToolsRefresh(false, err)`, hiện thanh tiến trình `RoundProgressClass()`. Ghi công: "Dữ liệu: tokafew420/genshin-impact-tools (MIT)".
2. **`src/ui_game.cpp`**: (a) nút *Công cụ Genshin* (chỉ game `gi`) → `ShowGenshinTools`; (b) cột **Nhân vật** (`m.character`) + ô lọc nhân vật
   (`StateOf(g).charFilter`, danh sách `HashDbNames(g, L"char")`); nút *Cập nhật bảng nhân vật* → `RefreshHashDb(g,true,err)` luồng phụ rồi quét lại;
   (c) mục **ReShade** (SPEC E): trạng thái `DetectReShade`, công tắc bật/tắt, chọn preset (combo), *Nhập preset…*, *Tải ReShade* (mở `YOMI_RESHADE_URL`);
   (d) Công cụ sửa mod: thêm *Sửa mod 7.2 (GB 16433)* = `ModFixKind::Gi72` (chỉ `gi`, xem trước → áp dụng, như Gi41);
   (e) tham số khởi chạy GI có sẵn mẫu: Cửa sổ không viền, Độ phân giải, Màn hình (ghi vào `launchArgs`).
3. **`src/ui_search.cpp`**: (a) bấm 1 mod → luồng phụ `GetModDetail` → panel chi tiết hiện mô tả đầy đủ, tác giả, giấy phép, ngày cập nhật,
   ảnh (lướt qua lại), danh sách tệp; nút *Mở trên web* vẫn giữ; (b) khối **Mod gợi ý** (`SuggestedMods()` lọc theo game đang chọn, ẩn `nsfw` khi
   `!Cfg().showNsfw`, ẩn cả khối khi `!Cfg().suggestedMods`) với nút *Cài*; (c) hộp chọn *Tải cả ảnh chụp* (truyền cho `SaveModPageExtras`).
4. **`src/ui_settings.cpp`** (accordion có sẵn): nhóm *FPS Unlocker*: lựa chọn "Bản native (khuyến nghị, không cần .NET)" / "Gói SpectrumQT (.NET)"
   = `StateOf(gi).fpsNative`; hiện cảnh báo khi chọn gói .NET mà `!NetDesktopRuntimeInstalled()`. Nhóm *Công cụ Genshin*: máy chủ (Asia/America/Europe =
   `Cfg().giServer`), nút mở. Nhóm *Tìm mod*: công tắc *Hiện mod gợi ý* (`Cfg().suggestedMods`).
5. **`src/main.cpp`**: `--selftest` gọi thêm `SelftestV7(lines)`.
6. Mọi chuỗi mới: `TT("key", L"…vi…", L"…en…")`. Không sửa i18n.cpp.

Ràng buộc: C++17, Win32 thuần, Win7 SP1 x86/x64 + ARM64, không `<filesystem>`, việc mạng/đĩa nặng ở luồng phụ (PostMessage về UI),
ô nhập bo tròn (`MakeRoundedInput`), thanh tiến trình `RoundProgressClass()` (không `PROGRESS_CLASSW`), theme sáng/tối, vi/en.
Không đổi chữ ký trong core.h/ui.h (trừ thêm `ShowGenshinTools`). Không sửa tệp của Claude (`core.h fps.cpp hashdb.cpp gitools.cpp reshade.cpp
gbtools.cpp search.cpp config.cpp mods.cpp packages.cpp build scripts`). Lỗi ở tệp của Claude → ghi cuối tệp này.
Kiểm tra: `cl /Zs /std:c++17 /utf-8 /DWINVER=0x0601` x86 + x64 cho các tệp đã sửa (Developer Command Prompt for VS 2022).
Báo tiến độ: append 1 dòng `PROGRESS_TIEN_DO.md` mỗi bước (tên "Codex"). Xong ghi **"CODEX 0.0.7 UI DONE"** + danh sách tệp ở cuối tệp này.
KHÔNG build chính thức, không ký, không push GitHub (Claude làm).

## CODEX REVIEW 0.0.7

- Giữ launcher C++17/Win32, hỗ trợ Win7 SP1 x86/x64, ARM64 trên Windows có hỗ trợ ARM64 và Linux qua Wine/Proton. Dựng Setup, appxbundle, Portable, AppImage và tar.gz; kiểm tra bộ cài, audit import, đo tốc độ/dung lượng so với 0.0.6 và tự kiểm thử x86/x64.
- Feature Check yêu cầu kiểm tra từng dòng Update: quản lý mod và extension riêng từng game, kho website, thiết lập nguồn/NSFW/lưu trữ, giải nén, skin, tìm và tải mod, cập nhật, nhật ký và báo lỗi. Giữ giao diện bo góc, thanh tải tiến trình và cài đặt thu gọn.
- Phạm vi SPEC A–O: FPS native GI và fallback .NET, hashdb nhân vật/skin, năm Công cụ Genshin, ReShade, GB 16433/23016, chi tiết mod, ảnh, mod gợi ý, tải CurseForge, công cụ cộng đồng, mẫu tham số khởi chạy, vi/en, gói phát hành và dữ liệu website.
- Claude phụ trách lõi/build/ký/QA/phát hành. Gemini rà dữ liệu/i18n/web. Codex phụ trách review và UI. QA toàn bộ tính năng, chụp ảnh/quay video, che thông tin đăng nhập và vùng chat trước khi đưa lên GitHub; xác minh Release/Output/README rồi Claude dọn bản cũ. Cập nhật tiến độ, ghi sáu mục kỹ thuật và bài học.

### Thiếu sót và mâu thuẫn

- Update (bản chép dòng 45) yêu cầu tìm và tải trong app cho các website liệt kê. `src/search.cpp:1692,1703` chỉ mở web với ModDB và nhóm nguồn web-only. SPEC I cho phép tóm tắt/mở web; cần ghi rõ phạm vi theo nguồn và test riêng đường fallback.
- Update dòng 17 yêu cầu toàn bộ Glacier. SPEC §4 loại trừ vì chỉ có exe. Tìm `Glacier` trong src không có triển khai mang tên đó; quản lý PAK ở `src/pakmods.cpp` chỉ chứng minh chức năng thay thế. Cần đánh dấu ngoại lệ trong Feature Check.
- Project GitHub X.24: `ratarmount|ZipXtract` chỉ xuất hiện ở chú thích `src/archive.cpp:8` và danh sách tham khảo `src/ui_settings.cpp:2699–2700`; đường chạy `src/archive.cpp:299–337` dò backend 7-Zip/PeaZip và công cụ hệ thống. SPEC chưa có ma trận định dạng/backend để chứng minh bao phủ.
- XXV #2 và #21: BetterHI3Launcher và PgrTools có tên tham khảo ở `src/ui_settings.cpp:2602,2673` nhưng thiếu ánh xạ yêu cầu/chức năng trong SPEC. XXV #1: `Nevvy/genshin-unlock` không có kết quả trong src và chưa được phân loại rõ trong SPEC. Đề nghị chốt trạng thái từng nguồn theo tính năng và ghi ngoại lệ an toàn ở §4.
- Update dòng 26–37 yêu cầu 12 repo extension riêng; `src/extensions.cpp` chứng minh đường đọc manifest/catalog, còn đồng bộ đủ 12 repo là tiêu chí phát hành bên ngoài src. Website bốn trang (dòng 50) cũng cần đối chiếu ở Yomi-Website; SPEC O chỉ nêu Tải về/Hướng dẫn và dữ liệu.
- Hợp đồng `src/core.h:442,758` chưa có tham số tùy chọn ảnh trên DownloadAndInstallMod và chưa trả đường dẫn mod đã cài. UI sẽ gọi SaveModPageExtras trên các thư mục mới mà luồng cài hiện có phát hiện; lõi cần chốt hành vi cài đè hoặc trả chính xác thư mục đích. SPEC nhắc giToolsLang, nhưng trường này không có trong core.h tại thời điểm rà.
- SPEC M ghi audit Win7 và ARM64 chung; cần ma trận tách Win7 x86/x64, ARM64 và khả năng cài appxbundle. Feature Check còn cần đo baseline và kiểm thử thiết bị ngoài nếu có.

Các mốc cần giữ trong ma trận Feature Check:

| Dòng bản chép | Đối chiếu |
|---|---|
| 10–11 | Hai dòng Feature Check yêu cầu đối chiếu cả repo liên quan. SPEC chia hạng mục theo tệp, chưa có cột kết quả/tiêu chí nghiệm thu từng dòng sheet. |
| 15–18, 20–25 | Các luồng quản lý game, mod, giải nén và extension đã có entry point trong `games.cpp`, `mods.cpp`, `archive.cpp`, `extensions.cpp`, `config.cpp`; SPEC 0.0.7 chỉ mô tả phần thay đổi. Việc tách repo, phân loại tool và soát quyền/giấy phép vẫn cần xác nhận khi phát hành. |
| 38, 42–44, 46–49, 51 | Catalog website, bo góc/cài đặt thu gọn, publisher, bật/tắt extension, About, cập nhật và ghi log có đầu mối trong `extensions.cpp`, `ui.cpp`, `dlbar.cpp`, `ui_settings.cpp`, `net.cpp`, `log.cpp`. README chuẩn và publisher của gói phải kiểm tra riêng ngoài src. |
| 60–74 | `src/config.cpp:212–231` khai báo các nguồn Website Game Mod; khả năng tìm nội bộ phải căn cứ nhánh thực thi `SearchMods` trong `search.cpp`, vì có tên nguồn chưa đồng nghĩa có tìm/tải nội bộ. |
| 102, 108, 116, 121, 181, 185, 190, 194, 218 | So khớp chuỗi owner/repo trong src và slug trong SPEC không thấy các tên đầy đủ này. SPEC vẫn nhắc alias của chúng: YJX-01 (ý tưởng), Genshindle và dumper PGR (loại trừ), HI/SR Model-Importer Assets (nguồn dữ liệu B), 7DS-Datamining (C), và nhóm GTA legacy/patcher, Universal Gaming Hub (loại trừ). Chuẩn hóa tên ghi công theo đúng URL sheet. |

Rà cục bộ bằng Select-String trên src và đọc luồng xử lý. Workspace hiện tại không có metadata Git để xác minh thay đổi theo tag hoặc trạng thái các repo riêng.


## CLAUDE CORE 0.0.7 READY (2026-11-29 22:05 UTC+7)
Lõi đã có trên D:: `fps.cpp` (FPS native + NetDesktopRuntimeInstalled + SetLastFpsWarning/TakeLastFpsWarning), `hashdb.cpp`, `gitools.cpp`,
`reshade.cpp`, `search.cpp` (GetModDetail, SaveModPageExtras, CurseForgeDirectUrl, SuggestedMods), `gbtools.cpp` (CommunityTools +7),
`config.cpp`, `mods.cpp` (ScanMods điền `m.character`), `packages.cpp`, `selftest_v7.cpp`, build scripts 0.0.7 (đã thêm ui_gitools vào danh sách).
Trả lời CODEX REVIEW: xem `docs/SPEC_0.0.7.md` mục 5 (ma trận nguồn, giải nén, ngoại lệ Glacier, phân loại BetterHI3Launcher/PgrTools/Nevvy, 5.8 SaveModPageExtras).
Bổ sung cho Codex:
- Sau `LaunchGame` thành công: `std::wstring w = TakeLastFpsWarning(); if (!w.empty())` hiện cảnh báo (không phải lỗi) — FPS Unlocker không dùng được nên game chạy thường.
- `CommunityTools()` có mục `gbId == 0` (repo GitHub): nút trong Cài đặt → Công cụ cộng đồng phải **mở `homepage`**, không gọi tải từ GameBanana.
- `Gi72` (GB 16433) đã có trong enum; lõi RunModFix cho Gi72 sẽ xong sau (đang chờ mã nguồn) — UI cứ gọi, lõi trả lỗi "chưa hỗ trợ" tới khi xong.
- Đừng sửa `src/main.cpp` phần build list; chỉ thêm `SelftestV7` vào `--selftest`.

## CODEX 0.0.7 UI DONE

- `src/ui_gitools.cpp` (mới) và `src/ui.h`: cửa sổ 5 tab Thành tựu, Nguyên liệu, Lịch bí cảnh, Tier list, Thánh di vật. Tải dữ liệu trên worker, báo kết quả bằng PostMessage, hiển thị RoundProgressClass.
- `src/ui_game.cpp`: nút Công cụ Genshin, cột/lọc nhân vật, tải lại hashdb và quét lại, ReShade (trạng thái, bật/tắt, dropdown preset, nhập và link tải), Gi72 theo luồng xem trước/áp dụng, bộ mẫu tham số khởi chạy GI đưa vào ô chỉnh sửa để xác nhận trước khi lưu.
- `src/ui_search.cpp`: tải panel chi tiết và ảnh trên worker, bỏ kết quả thuộc lựa chọn cũ, duyệt ảnh, mục mod gợi ý theo game và NSFW, checkbox lưu toàn bộ ảnh. Lưu metadata và ảnh cho thư mục cài mới tìm được ở đường cài Migoto/Asset. Tệp PAK rời và cài đè cần API lõi trả đích chính xác để gắn ảnh đúng mod.
- `src/ui_settings.cpp`: chọn FPS native hoặc SpectrumQT (.NET) và cảnh báo thiếu runtime, nhóm Công cụ Genshin (máy chủ, mở cửa sổ), công tắc mod gợi ý.
- `src/main.cpp`: gọi SelftestV7 trong --selftest, cộng số lỗi và ghi log.
- **MSVC 2022 17.14.41 /Zs, x86 và x64: PASS (exit 0)**, cả năm đơn vị biên dịch. Cờ: `/std:c++17 /utf-8 /DWINVER=0x0601 /D_WIN32_WINNT=0x0601 /DUNICODE /D_UNICODE /EHsc /Ithird_party /Ithird_party\qrcodegen`. Chưa liên kết hoặc chạy kiểm thử giao diện/selftest trong lượt Codex.

### Claude cần kiểm tra khi ghép lõi

1. `src/core.h:745–746`: chú thích của ImportReShadePreset kết thúc bằng dấu gạch chéo ngược. MSVC cảnh báo C4010 và nối dòng, che macro YOMI_RESHADE_URL. UI có nhánh URL dự phòng; sửa chú thích trong core.h để nhánh macro hoạt động.
2. Tại mốc kiểm tra, `config.cpp` chưa có load/save `fpsNative`, `charFilter`, `giServer`, `suggestedMods`. UI đã gọi SaveConfig. Kiểm tra lưu lại sau khi thoát/mở app khi lõi ghép xong.
3. Thêm `ui_gitools.cpp` và các tệp lõi mới vào danh sách nguồn Windows/Linux; tại mốc kiểm tra chưa thấy `ui_gitools` trong `tools_src/build_win_impl.ps1` hay `build.sh`. /Zs chỉ chứng minh cú pháp và kiểu của phía gọi.
4. Chốt bên chịu trách nhiệm lưu ảnh để tránh tải hai lần khi lõi cũng thêm SaveModPageExtras. UI hiện so thư mục trước/sau và cố ý bỏ fallback chọn thư mục mới sửa gần nhất. Cần đường dẫn kết quả từ lõi để bao phủ cài đè, PAK và cài đồng thời.
5. QA sau khi link: mở/đóng Công cụ Genshin trong lúc tải, thử dữ liệu cache và offline, đổi tab và tick thành tựu, nguyên liệu cả hai loại, đổi server/ngày, lưu tier, kiểm tra đầu vào thánh di vật; đổi game trong khi tải chi tiết mod, duyệt ảnh, bật/tắt NSFW và mục đề xuất, cài GameBanana có/không tick ảnh; thử hashdb, ReShade trên thư mục game giả, Gi72 xem trước/áp dụng/hoàn tác và mẫu khởi chạy.


## BỔ SUNG SAU RÀ SOÁT CỦA GEMINI (2026-11-29 22:12 UTC+7) — áp dụng cho UI
1. **ReShade**: mục ReShade hiện ở trang của **mọi game** (lõi `DetectReShade` dùng thư mục exe của từng game), không chỉ Genshin.
2. **SaveModPageExtras cho mọi nguồn**: sau khi cài mod từ BẤT KỲ nguồn nào trong Tìm mod (không chỉ GameBanana), gọi `GetModDetail` (nếu chưa có) rồi
   `SaveModPageExtras(thư mục mod mới, detail, chkAllShots)` trên luồng phụ → mọi mod tải về đều có `source_url.txt` (sheet dòng 39 "lưu lại đường link").
3. Panel chi tiết: nguồn web-only (ModDB, AyakaMods, Steam Workshop, GTA5-Mods, Mod The Sims, Planet Minecraft, Flightsim.to, RuneForge) → hiện dòng
   "Nguồn này không có API — mở trang web để xem chi tiết" + nút mở web (SPEC mục 5.1).

## CODEX 0.0.7 UI DONE 2

- `src/ui_game.cpp`: xác nhận ReShade hiện với mọi game hợp lệ, kể cả game Asset. Dùng lại macro YOMI_RESHADE_URL đã được sửa ở lõi. Cả Khởi chạy và Khởi chạy + Mod lấy TakeLastFpsWarning trên worker và chỉ hiện MB_ICONWARNING khi khởi chạy thành công.
- `src/ui_search.cpp`: mọi nguồn cài trong app đều gọi SaveModPageExtras trên worker cho từng thư mục mới xác định bằng so sánh trước/sau. Dùng chi tiết đã tải nếu khớp mod, nếu thiếu URL trang thì lưu URL tải. GameBanana vẫn giữ metadata riêng. PAK rời hoặc không tìm thấy thư mục mới (có thể cài đè) ghi log và bỏ qua extras. Tám nguồn web-only hiện thông báo không có API và nút mở trang tìm kiếm web trong panel.
- `src/ui_settings.cpp`: công cụ gbId == 0 mở homepage, kể cả khi nhấp đúp, và có chặn ID không hợp lệ trước khi gọi API GameBanana.
- **MSVC 2022 17.14.41 /Zs x86 và x64: PASS (exit 0)** cho cả ba tệp; C++17, UTF-8 và WINVER/_WIN32_WINNT 0x0601. Kiểm thử runtime và build chính thức do Claude thực hiện.
- Ghi chú cho QA: `SaveModPageExtras` trong `src/search.cpp:2063` chưa kiểm tra kết quả `WriteFileBytes` cho source_url.txt. Khi thử cài từ nguồn khác GameBanana, nên xác nhận tệp thật sự có trên đĩa.

