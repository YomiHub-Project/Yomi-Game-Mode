# SPEC 0.0.7 — Yomi-Game Mod Launcher (29/11/2026)

Nguồn: sheet "Project - Yomi-Game Mod Launcher" (Feature Check → Update 37 dòng, Website Update, Website Game Mod) và sheet
"Project GitHub" (mục X.24 Rar/Zip, XXV). Rà bằng grep 29/11/2026 21:40: **30 nguồn mới** chưa có trong mã 0.0.6.

Chủ dự án xác nhận (29/11/2026 21:27–21:40):
- Linux = Wine/Proton (giữ bản Windows chạy qua Wine; AppImage + tar.gz).
- FPS Unlocker Genshin chuyển sang **xiaonian233/genshin-fps-unlock** (MIT, C++ native, không cần .NET) → hết ROADMAP #28. Giữ gói
  SpectrumQT (.NET) làm dự phòng; nếu dùng gói .NET mà máy thiếu .NET Desktop Runtime thì báo lỗi + chạy game thường.
- **Không tiêm DLL** vào game (lanylow/genshin-utility, FOV của z3lx/genshin-unlock): chỉ học ý tưởng tham số khởi chạy.
- Làm mục **Công cụ Genshin** native (dữ liệu từ tokafew420/genshin-impact-tools, MIT).
- GameBanana 16433 (7.2 Fix All Character Mods) và 23016 (Arknights download tool): **tác giả đã đồng ý** → viết lại C++.
- Chia việc: Claude (lõi, build, kiểm thử, phát hành) + **ChatGPT Codex** (giao diện) + **Gemini** (một phần: dữ liệu/i18n/trang web, rà soát).
- Video/ảnh kiểm thử: che vùng chat trước khi đưa lên `tests/test app/`.

Hợp đồng: `src/core.h` khối `0.0.7` (cuối tệp) + trường mới `ModInfo::character`, `GameState::fpsNative`, `GameState::charFilter`, `AppConfig::giServer`, `AppConfig::suggestedMods`.

## 1. Hạng mục & chủ sở hữu tệp

| # | Hạng mục | Nguồn (sheet) | Tệp | Chủ |
|---|---|---|---|---|
| A | **FPS Unlocker native**: `tools\FpsUnlock\unlockfps.exe` (build MSVC x64 từ mã MIT, ký Yomi-Project) đóng gói sẵn trong Setup/Portable/MSIX (dòng 33 "tải sẵn, tích hợp sẵn"). `PrepareFpsUnlocker` chép exe vào `PackagesDir()\GI-FPS-Native\`, ghi `fps_config.ini` (`[Setting] Path= FPS= hide=1`) rồi chạy (exe tự mở game). Gói SpectrumQT giữ làm dự phòng (`GameState::fpsNative=false`); thiếu .NET → `NetDesktopRuntimeInstalled()` = false → LOGW + chạy game thường + thông báo | xiaonian233/genshin-fps-unlock, 34736384, ROADMAP #28 | `src/fps.cpp`, `third_party/genshin-fps-unlock/`, build scripts | Claude |
| B | **Nhận diện nhân vật theo hash** (CODER-T101 genshin-mod-manager): bảng `hashdb/<id>.tsv` trên Yomi-Website (`hash\tnhân vật\tphần`) tải + cache `Data\Cache\hashdb_<id>.tsv`; `DetectModCharacter` đọc `hash = ` trong .ini của mod → tên nhân vật; cột **Nhân vật** + lọc theo nhân vật ở trang game. Dữ liệu GI/HI3/HSR/ZZZ/WuWa từ *-Model-Importer-Assets (tên thư mục = nhân vật) | CODER-T101, HI/SR/GI-Model-Importer-Assets | `src/hashdb.cpp` (mới) + Yomi-Website `game-mod/hashdb/` | Claude |
| C | **Tên skin HI3** (HonkaiImpactSkinID) + **tên nhân vật 7DS** (7DS-Datamining): cùng bảng hashdb, loại `skin`/`name` — Skin Menu HI3 hiện tên skin, extension sds có danh sách nhân vật để đặt tên mod asset | HonkaiImpactSkinID, 7DS-Datamining | `src/hashdb.cpp`, Yomi-Website | Claude (dữ liệu: Gemini rà) |
| D | **Công cụ Genshin** (cửa sổ riêng, mở từ trang game GI + Cài đặt): (1) Thành tựu – đánh dấu đã đạt, lọc theo nhóm, tìm; (2) Máy tính nguyên liệu nhân vật/vũ khí (cấp hiện tại → mục tiêu: Mora, EXP, nguyên liệu đột phá/thiên phú); (3) Lịch bí cảnh theo thứ trong tuần (múi giờ máy chủ Asia/America/Europe); (4) Tier list tự sắp xếp (S–D, lưu); (5) Xác suất cường hoá thánh di vật (tự viết toán, không chép YJX-01 vì không có giấy phép). Dữ liệu JSON tokafew420 (MIT) host ở Yomi-Website `genshin-tools/`, tải + cache, không nhúng vào exe | tokafew420/genshin-impact-tools, YJX-01 (ý tưởng), Genshin.Models | lõi `src/gitools.cpp` (Claude) · UI `src/ui_gitools.cpp` (Codex) |
| E | **ReShade**: phát hiện ReShade trong thư mục game (`dxgi.dll`/`d3d11.dll` + `ReShade.ini`), bật/tắt (đổi tên `.yomi-off`), chọn preset (`ReShade.ini` `PresetPath`), nhập preset `.ini`, mở trang tải reshade.me. Không đóng gói tệp Stella (EULA) | Genshin-Stella-Mod/Genshin-Impact-ReShade (ý tưởng) | `src/reshade.cpp` (mới, Claude) · UI trong `ui_game.cpp` (Codex) |
| F | **GB 16433 "7.2 Fix All Character Mods"** (SilentNightSound/Gustav0_): `ModFixKind::Gi72` (mod GI 3.0–5.5 → hash/buffer mới, gộp fix 4.4/4.5/4.6, Lisa/Barbara/Yelan/Cyno 3.4/3.6), xem trước + sao lưu như các fix khác | GB 16433 | `src/gbtools.cpp`, repo Yomi-Game-Mod-Fix | Claude |
| G | **GB 23016 cách lưu mod tải về** (mọi game): sau khi cài mod từ GameBanana, lưu ảnh chụp đầu tiên thành `preview.<ext>` (nếu mod chưa có preview), `source_url.txt` (link trang mod) cạnh `.yomi_source.json`; nút *Tải cả ảnh chụp* lưu `screenshot 2..N` | GB 23016 | `src/search.cpp` (`SaveModPageExtras`) | Claude |
| H | **Mod gợi ý** (cài 1 chạm, tải từ GameBanana, không phân phối lại): GI Hide UI 7.2.1 (500840), TexFx (485763, CC BY-SA), Remove Underwater Censorship (462790, chỉ khi bật NSFW) | GB mods | `SuggestedMods()` (Claude) · UI ở Tìm mod (Codex) |
| I | **Thông tin mod lấy trực tiếp từ web khi bấm** (dòng 39 — còn thiếu một phần): `GetModDetail` → mô tả đầy đủ (bỏ HTML), ảnh, tệp, giấy phép, ngày cập nhật, tác giả; GameBanana `apiv11/Mod/<id>/ProfilePage`, Nexus GraphQL, Modrinth/Thunderstore API; nguồn không có API → tóm tắt hiện có + nút mở web | sheet dòng 39 | `src/search.cpp` (Claude) · panel chi tiết `ui_search.cpp` (Codex) |
| J | **CurseForge tải trực tiếp không cần API key** (gist FaustVX CurseForgeDDL): `https://mediafilez.forgecdn.net/files/<id/1000>/<id%1000>/<tên tệp>` | gist FaustVX | `src/search.cpp` | Claude |
| K | **Công cụ cộng đồng** thêm: Blender-GenshinPBR (festivities), mihoyo-face-normal-mask (ACIIL) — link + ghi công | sheet XXV | `CommunityTools()` | Claude |
| L | Tham số khởi chạy GI kiểu z3lx (`-screen-width/-height`, `-window-mode borderless`, `-monitor`) chọn trong Cài đặt game (không tiêm DLL) | z3lx/genshin-unlock (ý tưởng) | `games.cpp` `EffectiveLaunchArgs` + UI (Codex) | Claude + Codex |
| M | Phiên bản **0.0.7** mọi nơi; build MSVC /MT x86/x64/ARM64 + loader + unlockfps x64; ký; Win7 import audit; selftest x64/x86 ALL PASSED; Setup/appxbundle/Portable×3 + AppImage/tar.gz | — | `tools_src/BUILD_WIN_0.0.7.bat`, rc/NSIS/MSIX/linux | Claude |
| N | i18n vi/en cho chuỗi mới (dùng `TT(key, vi, en)`), rà nội dung Công cụ Genshin + trang web | — | Gemini (rà) → Codex/Claude dán |
| O | Website: trang *Tải về* (0.0.7), *Hướng dẫn* (Công cụ Genshin, ReShade, FPS native, nhận diện nhân vật), `genshin-tools/*.json`, `game-mod/hashdb/*.tsv` | sheet dòng 26, 38 | repo Yomi-Website | Claude + Gemini |

## 2. Chi tiết lõi (Claude)
- **FPS native**: `third_party/genshin-fps-unlock/` (mã gốc MIT + LICENSE, ghi rõ commit). Exe cần quyền admin (manifest
  `requireAdministrator`) — giống gói cũ; Yomi chỉ ghi `fps_config.ini` và chạy exe; Yomi **không** ghi bộ nhớ game. `hide=1` để không hiện cửa sổ.
  Với *Khởi chạy + Mod*: YomiLoader64 hook `d3d11` trước (chế độ Hook) rồi unlockfps.exe mở game (như gói cũ).
- **hashdb**: định dạng TSV UTF-8, dòng `#` = chú thích, cột `hash` (8 hex thường) / `name` / `kind` (`char`|`skin`|`name`) / `part`.
  `DetectModCharacter`: duyệt tối đa 64 .ini (≤ 1 MB mỗi tệp) của mod, đếm phiếu theo tên, trả tên nhiều phiếu nhất; cache kết quả theo
  (đường dẫn, mtime) trong `Data\Cache\modchar_<id>.tsv`.
- **gitools**: `GiToolsData` nạp từ cache, tải lại khi cũ > 7 ngày. Thành tựu đã đạt lưu `Data\GenshinTools\achievements.txt` (mỗi dòng 1 id).
  Tier list `Data\GenshinTools\tierlist.json`. Lịch bí cảnh: ngày reset 04:00 theo máy chủ (Asia UTC+8, America UTC−5, Europe UTC+1);
  Chủ nhật = mọi nguyên liệu.
- **Xác suất thánh di vật**: thánh di vật 5★ 3/4 dòng phụ ban đầu, +4 mỗi 4 cấp (5 lần), mỗi lần cộng 1 trong 4 dòng hiện có (đều nhau)
  hoặc thêm dòng mới (trọng số theo bảng chuẩn của game) khi mới có 3 dòng; giá trị mỗi lần 70/80/90/100 %. Trả phân phối tổng giá trị
  dòng mục tiêu (ví dụ Crit Value) bằng quy hoạch động; đầu vào: các dòng hiện có + cấp hiện tại + ngưỡng.
- **ReShade**: chỉ thao tác tệp trong thư mục game người dùng chọn; sao lưu `ReShade.ini.yomi.bak` trước lần ghi đầu.
- **GB 16433**: bảng hash lấy từ mã nguồn `gifixversion72.zip` (Python); viết lại thành `gi72_table.inc`; idempotent.

## 3. Selftest 0.0.7
`SelftestV7`: hashdb (parse + DetectModCharacter trên mod giả), gitools (parse JSON mẫu, máy tính nguyên liệu 1→90, lịch theo ngày,
xác suất thánh di vật tổng = 1), ReShade (thư mục game giả: phát hiện, tắt/bật, đổi preset), Gi72 (xem trước + idempotent),
SaveModPageExtras (preview + source_url.txt), CurseForge URL, fps_config.ini. Mục tiêu x64 + x86 ALL PASSED.

## 4. Không làm (an toàn / pháp lý)
Universal Gaming Hub (README dẫn tới exe ở repo khác — mồi mã độc), Genshin-Impact-Mod-Menu (cheat), Impact-Sex-AddOn & Genshin-Adult-Mod
(link mediafire, mồi), Genshin-Impact-Skinchanger (.github, link lạ), GTA *legacy mod menu* + *pro patcher installer* (repo đã bị xoá),
Riru-PGR-Il2CppDumper (vượt bảo vệ), James081105/genshin-impact-mod (kho mod người khác, có r18), Genshindle (bỏ dở), Create_Download_Genshin_Fabric
(mod Minecraft), lanylow/genshin-utility + FOV z3lx (tiêm DLL), Stella (EULA đóng), Glacier (chỉ có exe), winrar-keygen.

## 5. Trả lời rà soát của Codex (CODEX REVIEW 0.0.7) và Gemini

**5.1 Nguồn tìm mod (sheet dòng 39 "tìm và tải trong app")** — ma trận 0.0.7:

| Nguồn | Tìm trong app | Chi tiết khi bấm (`GetModDetail`) | Tải trong app |
|---|---|---|---|
| GameBanana | API apiv11 | ProfilePage đầy đủ (mô tả, ảnh, giấy phép, ngày) | có |
| Nexus Mods | GraphQL v2 | kết quả tìm kiếm + tệp | cần API key cá nhân (chính sách Nexus) |
| CurseForge | API (cần key) | kết quả tìm kiếm + tệp | có; tệp tác giả chặn phân phối → link ForgeCDN (gist FaustVX) |
| Modrinth | API v2 | project API (mô tả, ảnh, giấy phép) | có |
| Thunderstore | API | kết quả tìm kiếm + tệp | có |
| SpaceDock, ModWorkshop | API | kết quả tìm kiếm + tệp | có |
| ModDB, AyakaMods, Steam Workshop, GTA5-Mods, Mod The Sims, Planet Minecraft, Flightsim.to, RuneForge | không có API công khai / chống bot → mở trang tìm trên trình duyệt (vẫn lọc theo game) | — | qua trình duyệt (người dùng tải rồi kéo thả vào app) |
Ngoại lệ ghi rõ trong Feature Check; kiểm thử riêng đường mở web.

**5.2 Rar/Zip Unpack Project (X.24)** — backend thực tế (`archive.cpp`): zip (miniz, tích hợp) · 7z (LZMA tích hợp + `7z\7zz.exe` đi kèm ip7z/7zip 26.06)
· rar/rar5/zip chia phần/iso/cab/tar.* (7zz đi kèm) · 7-Zip/PeaZip hệ thống nếu mới hơn · UnRAR (WinRAR) · `tar.exe` Windows 10+ (libarchive) · nút cài 7-Zip hệ thống (gist dansmith65).
mholt/archiver, hatchzip, MacPacker, ratarmount, ZipXtract, Keka = tham khảo (Go/Swift/Kotlin/FUSE, không dùng được trong app Win32); winrar-keygen = từ chối.

**5.3 Glacier (Update dòng 4)**: thư mục chỉ có `glaicer.exe` + `launcher.exe` (đóng gói, không mã nguồn) → **ngoại lệ**; chức năng thay thế = quản lý mod `.pak` ToF (`pakmods.cpp`).

**5.4 Phân loại nguồn XXV còn mơ hồ**: BetterHI3Launcher = tham khảo dò thư mục cài HI3 (đã dùng trong `games.cpp` folderHints); PgrTools = tham khảo định dạng tệp PGR
(mod asset); Nevvy/genshin-unlock = fork của z3lx/genshin-unlock → chỉ lấy ý tưởng tham số khởi chạy (mục L), không tiêm DLL.

**5.5 Ngoài `src`**: kiểm tra trước khi phát hành — 12 repo `*-Mod-Tool-Yomi` (README mẫu Standard, logo, `extension.json` cùng chuẩn), Yomi-Website
4 trang (Trang chủ, Tải về, Hướng dẫn, Chính sách quyền riêng tư — có từ 0.0.4) + `extensions.json` + `hashdb/` + `genshin-tools/`.

**5.6 Ma trận nền tảng**: Win7 SP1 x86/x64 — Setup .exe + Portable (audit import subsystem 6.01, không api-ms-win/ucrtbase); Win8.1 x86/x64 — như Win7;
Win10/11 x86/x64/ARM64 — Setup, Portable, `.appxbundle` (MSIX cần Win10 1709+); Linux — AppImage/tar.gz chạy bản x64 qua Wine/Proton.
FPS native (`unlockfps.exe`) chỉ x64 (Genshin chỉ có bản x64). Thiết bị ngoài: kiểm tra `adb devices` + Explorer, ghi kết quả.

**5.7 Hiệu năng**: đo dung lượng exe/Setup/Portable/appxbundle và thời gian khởi động (đến cửa sổ chính, trung bình 3 lần) 0.0.6 so với 0.0.7.

**5.8 DownloadAndInstallMod**: giữ chữ ký; UI phát hiện thư mục mod mới (như ghi `.yomi_source.json`) rồi gọi `SaveModPageExtras` cho từng thư mục.
