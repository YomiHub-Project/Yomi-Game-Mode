# SPEC 0.0.5 — Yomi-Game Mod Launcher (28/11/2026)

Người viết: Claude. Hợp đồng: `src/core.h` (các khối có chữ "0.0.5") và `src/ui.h` (`MakeRoundedInput`).
Nguồn yêu cầu: sheet **Feature Check → Update** (35 dòng), **Website Update**, **Website Game Mod** (15 website), sheet **Project GitHub** mục XXV + mục X.24 (Rar/Zip Unpack).
Quyết định của chủ dự án (22:25): GTA V **chỉ giữ tính năng đổi hình ảnh/skin**; chia 60–70% công việc cho Antigravity (`/swarm`); tối ưu dung lượng nhưng **không được bỏ tính năng hoặc cài đặt nào**; kiểm tra đủ các Project GitHub đã tích hợp.

Ràng buộc chung (giữ như cũ): C++17 + Win32. Windows 7 SP1+ cho x86/x64, Windows 10+ cho ARM64. Phải biên dịch được bằng MSVC `/MT`. Nguồn UTF-8 không BOM. Không chặn luồng UI. Mọi chuỗi giao diện đi qua `T()`/`TT()` (vi + en). Không cheat và không tính năng gameplay. Không đóng gói logo bên thứ ba vào exe.

## 1. Rà soát sheet so với mã 0.0.4 (Claude, grep 22:30)
| Dòng sheet | Trạng thái 0.0.4 | Việc 0.0.5 |
|---|---|---|
| 16 Extension không nhúng sẵn | **Sai**: `builtin_ext.inc` vẫn chứa 11 manifest và tự cài khi chạy lần đầu | Bỏ nhúng; lấy danh sách từ website (§2) |
| 29 GTA V | Chưa có | Extension `gta5` (§4) + repo |
| 30, 41 Website | `Yomi-Website` chưa có phần Game Mod | Thư mục `game-mod/`: 4 trang + `extensions.json` + icons (§6) |
| 33 Bo tròn ô điền/ô chọn | **Sai**: EDIT/COMBOBOX dùng `WS_EX_CLIENTEDGE` (vuông) | `MakeRoundedInput` (§5.2) |
| 36 Tìm mod trên các website | 5/15 nguồn | 15 nguồn (§5.1) |
| 32 Menu mod skin | 3Dmigoto đã có (0.0.3); game asset chưa có | Skin Menu cho game asset + skin-fix hash + dọn mod (§5.4) |
| 10 Rar/Zip Unpack | zip/7z tích hợp sẵn; rar qua công cụ ngoài | Nhận dạng theo magic bytes, thêm tar/gz/xz/bz2/cab/iso, tệp chia phần, giải nén lồng (§3) |
| 35 Bật/tắt extension | Có, nhưng lỗi ROADMAP #19 (tắt mà vẫn hiện "Có bản cập nhật") | `ExtensionStatusText` |
| XXV Nexus `fomod-installer` | Chưa tích hợp | Bộ cài FOMOD (§5.3) |
| "Dự án GitHub đã sử dụng" | Thiếu khoảng 45 repo của sheet | Danh sách đầy đủ, có trạng thái từng repo (§7) |
| 9 Glacier | Chỉ có exe (không có mã nguồn) | Giữ quyết định 0.0.2: tab .pak tự viết |
| 37/34/38/39/40/42 | Đã có từ 0.0.1–0.0.4 | Hồi quy |

## 2. Extension không nhúng sẵn + Kho Extension từ website (Claude: `extensions.cpp`, `config.cpp`)
- Bỏ `builtin_ext.inc` khỏi luồng chạy thường. Lần đầu chạy: danh sách game trống, hiện màn hình **"Chưa có Extension Game Mod"** với 2 nút: *Mở Kho Extension* (Cài đặt → Extension) và *Cài tất cả extension chính thức* (`InstallAllFromCatalog`).
- Người đã cài từ 0.0.4 trở xuống: các tệp `DataDir()\Extensions\*.json` đang có được giữ nguyên.
- Index của website (`YOMI_EXT_INDEX_URL`, dự phòng `YOMI_EXT_INDEX_FALLBACK`) có dạng:
```json
{ "schema": 1, "name": "Yomi-Game Mod — Kho Extension chính thức", "updated": "2026-11-28",
  "extensions": [ { "id": "gi", "repo": "YomiHub-Project/Genshin-Impact-Mod-Tool-Yomi", "version": "1.0.2",
                    "name": {"vi": "Genshin Impact", "en": "Genshin Impact"}, "icon": "icons/gi.png",
                    "manifest": "https://raw.githubusercontent.com/YomiHub-Project/Genshin-Impact-Mod-Tool-Yomi/main/extension.json",
                    "nsfw": false } ] }
```
- `icon` và `manifest` có thể là đường dẫn tương đối so với URL của index. Khi cài: tải manifest, kiểm tra (`ParseManifest`), tải icon PNG ≤ 512 KB về `DataDir()\Icons\ext\<id>.png`.
- **Thêm Repo Extension** (Cài đặt → Extension): một ô nhận URL website/index **hoặc** GitHub `owner/name`. Có danh sách các index đã thêm (xoá được, trừ index mặc định).
- `ExtensionStatusText` sửa lỗi #19.
- Selftest: các manifest thử nằm trong `tests/selftest_ext.inc` (chỉ `--selftest` dùng, qua `SelftestInstallTestExtensions()`).

## 3. Giải nén (Claude: `archive.cpp`)
`DetectArchiveFormat` đọc magic bytes:
- `PK\3\4` = zip, `7z\xBC\xAF\x27\x1C` = 7z, `Rar!\x1A\x07` = rar
- `ustar` ở offset 257 = tar, `1F 8B` = gz, `FD 37 7A 58 5A 00` = xz, `BZh` = bz2, `MSCF` = cab, `CD001` ở offset 0x8001 = iso

Thứ tự công cụ: tích hợp sẵn (zip/7z) → 7z.exe (7-Zip, PeaZip `res\bin\7z\7z.exe`) → UnRAR.exe → `%SystemRoot%\System32\tar.exe` (libarchive, Win10 1803+).
- Tệp chia phần: chỉ nhận phần đầu (`.001`, `.part1.rar`), báo lỗi rõ ràng nếu thiếu phần.
- Nếu trong archive chỉ có đúng 1 archive khác thì giải nén tiếp một lần (giải nén lồng).
- `ArchiveToolsStatus` hiển thị ở Giới thiệu.

## 4. GTA V (Claude: `extensions/gta5.json`, repo, `games.cpp`; Antigravity: UI)
- `modType: asset`, `assetRoot: ""` (thư mục gốc game). Exe: `PlayGTAV.exe | GTA5.exe | GTA5_Enhanced.exe`. Steam 271590/3240220. GameBanana 4745, Nexus `gta5`, web `gta5mods`.
- `launchArgs: -scOfflineOnly`, `singlePlayerOnly: true` → trang game hiện dải cảnh báo vàng "Chỉ dùng mod ở chế độ chơi đơn…" (`contentNote`), không có nút ẩn cảnh báo.
- Trang game GTA V hiện thêm hàng trạng thái **Script Hook V** (`GtaScriptHookInstalled`): Đã có / Chưa có + nút "Trang tải chính thức" (`http://www.dev-c.com/gtav/scripthookv/`). App không tải hay đóng gói Script Hook V.
- **Mod Menu GTA V = chỉ phần hình ảnh/skin** (quyết định của chủ dự án): Skin Menu (§5.4a) cho xe/nhân vật/vũ khí thay tệp, FOMOD (§5.3). **Không** tích hợp mod menu online (BigBaseV2, legacy mod menu): không trainer, không tiền/cấp độ/bất tử, không spawn.
- Các repo GTA trong sheet: gta5-real-mod (preset đồ hoạ) và gta5_fsr (FSR ASI) dùng như **mod hình ảnh** người dùng nhập. NativeUI là thư viện menu cho script (tham khảo). BigBaseV2 và legacy mod menu: **không tích hợp** (gian lận online). FranklinClintonDev source guide và vice-city patcher: tham khảo.

## 5. Việc của Antigravity (`/swarm`, 6 worker)
Tệp được giao và phạm vi sở hữu. **Không sửa** các tệp của Claude: `core.h`, `ui.h`, `config.cpp`, `extensions.cpp`, `archive.cpp`, `games.cpp`, `net.cpp`, `util.cpp`, `platforms.cpp`, `fps.cpp`, `log.cpp`.

### 5.1 W1 `search.cpp` + `ui_search.cpp` — 15 nguồn (sheet dòng 36)
- API:
  - Modrinth: `https://api.modrinth.com/v2/search?query=&facets=` (không cần key, User-Agent `YomiGameModLauncher/0.0.5`).
  - Thunderstore: `https://thunderstore.io/c/<community>/api/v1/package/` (lọc theo tên phía client, có cache 10 phút trong TempDir) hoặc API experimental nếu dùng được.
  - SpaceDock: `https://spacedock.info/api/search/mod?query=`.
  - ModWorkshop: `https://api.modworkshop.net/mods?query=`.
- Web (mở trình duyệt bằng `ModSearchWebUrl`): Steam Workshop (`https://steamcommunity.com/workshop/browse/?appid=<id>&searchtext=`), GTA5-Mods (`https://www.gta5-mods.com/search/<q>`), Mod The Sims, Planet Minecraft, Flightsim.to, RuneForge.
- Trang Tìm mod: combobox **Game** (các extension đã cài, đổi được) + combobox **Nguồn** = chỉ các nguồn `SourceAppliesTo` (Claude viết trong `config.cpp`). Hiện tên và trang chủ bằng `ModSourceName`/`ModSourceHome`.
- Kết quả API có `nsfw` nếu nguồn có cờ, ẩn khi `!showNsfw` (như cũ).
- Tải về bằng `GetModFiles` cho Modrinth (`/v2/project/<id>/version` → files) và ModWorkshop (`/mods/<id>/files`). Nguồn nào không có link trực tiếp thì mở trang.

### 5.2 W2 `ui.cpp` + mọi `ui_*.cpp` — bo tròn (sheet dòng 33)
- `MakeRoundedInput` như mô tả trong `ui.h`. Áp dụng cho `CreateEdit`, `InputBox`, toàn bộ COMBOBOX/EDIT trong `ui_game.cpp`, `ui_search.cpp`, `ui_settings.cpp`.
- Thêm ô tìm kiếm danh sách mod (nếu có). Kiểm tra cả Sáng/Tối, DPI 100/150 %.

### 5.3 W3 `fomod.cpp` (mới) + wizard trong `ui_game.cpp`
- Như hợp đồng trong `core.h`. Parse XML bằng parser tối giản tự viết (không MSXML/COM để giữ Win7 + dung lượng). Hỗ trợ `<moduleName>`, `<requiredInstallFiles>`, `<installSteps>/<installStep>/<optionalFileGroups>/<group type>/<plugins>/<plugin>` với `<description>`, `<image path>`, `<files>/<file|folder source destination>`, `<typeDescriptor><type name="Required|Recommended|NotUsable|Optional">`.
- `ImportAssetMod`/`ImportModArchive`: sau khi giải nén, nếu `g.fomod && HasFomod(dir)` → `ShowFomodWizard` (luồng UI qua SendMessage) → `ApplyFomod` vào thư mục tạm → nhập như mod thường. Selftest: 1 ModuleConfig.xml mẫu (2 bước, 3 kiểu nhóm).

### 5.4 W4 Skin Menu (`assetmods.cpp`, `modmenu.cpp`, `ui_game.cpp`)
- (a) `AssetSkinSlots`/`SelectAssetSkin`: tab **"Skin Menu"** trên trang game asset (BA/PGR/AG/7DS/GTA V). Mỗi slot 1 hàng: tên tệp, combobox biến thể (Gốc + tên mod), ảnh preview của mod đang chọn.
- (b) `ManifestHashFixes`/`LoadHashFixFile`/`ApplyHashFixes`: trong Mod Menu 3Dmigoto thêm nút **"Sửa skin sau cập nhật game"** (chọn mod → dùng bảng của extension hoặc nạp tệp .txt/.csv → xem trước số dòng sẽ đổi → áp dụng). Sửa ini kiểu "phẫu thuật" như 0.0.3.
- (c) `CleanupMods`: nút **"Dọn & kiểm tra mod"** → hộp báo cáo; nút "Dọn" xoá vào Thùng rác.
- GTA V UI: dải cảnh báo `singlePlayerOnly`, hàng Script Hook V, ô "Tham số khởi chạy" hiện `EffectiveLaunchArgs` (người dùng đổi được).

### 5.5 W5 `ui_settings.cpp` + `i18n.cpp` + `main.cpp`
- Cài đặt → Extension: Kho Extension (catalog từ website, icon PNG, mô tả, `contentNote`), **Thêm Repo Extension** (URL website hoặc GitHub), danh sách index, tự cập nhật extension (`extAutoUpdate`), trạng thái theo `ExtensionStatusText`.
- Cài đặt → Nguồn mod: 15 công tắc (AyakaMods vẫn mờ khi NSFW tắt), mỗi dòng có link trang chủ.
- Giới thiệu: thêm dòng "Công cụ giải nén" (`ArchiveToolsStatus`), "Website" (`YOMI_WEBSITE_URL`).
- "Dự án GitHub đã sử dụng": dùng đúng bảng §7 (nhóm, repo, trạng thái *Đã tích hợp / Tham khảo / Không tích hợp – lý do*).
- `main.cpp`: màn hình trống khi chưa có extension (§2); thanh bên vẫn cuộn với 12 game; huy hiệu GTA "GTA".
- i18n: mọi khoá mới vi + en.

### 5.6 W6 Website `Yomi-Website/game-mod/` (sheet dòng 30, 41)
- Thư mục `D:\A.I Project\GitHub\Yomi-Website\game-mod\` (repo đã clone).
- Trang: `index.html` (Trang Chủ), `download.html` (Tải Về: tự lấy bản mới nhất từ GitHub API `releases/latest` của Yomi-Game-Mode, có link cố định 0.0.5 làm dự phòng), `guide.html` (Hướng Dẫn Sử Dụng, gồm phần **Extension Game Mod**: danh sách 12 extension đọc từ `extensions.json`, cách cài, cách thêm repo, link hướng dẫn tạo extension), `privacy.html` (Chính Sách Quyền Riêng Tư: app không thu thập dữ liệu, chỉ gọi GitHub/website mod khi người dùng dùng).
- Thanh điều hướng chung để 4 trang chuyển qua lại được. Song ngữ Việt/Anh trong cùng trang (nút đổi ngôn ngữ, giống `applied-astrology/`). Dùng `assets/fonts` sẵn có, không tải tài nguyên từ máy chủ ngoài (trừ GitHub API).
- `extensions.json` và `icons/*.png` do Claude tạo (không sửa). Cập nhật README của Yomi-Website (thêm bảng Game Mod) và `projects/index.html` (thêm thẻ Yomi-Game Mod Launcher).

### 5.7 W-build (sau khi W1–W5 xong)
- `tools_src\BUILD_WIN_0.0.5.bat` (sao từ 0.0.4, thêm `fomod.cpp`, bỏ `builtin_ext.inc` khỏi build thường, thêm `tests\selftest_ext.inc`). MSVC x86/x64/ARM64 `/MT /O1 /Os /GL`, ký `Yomi-Project`.
- Selftest `--selftest --exit` phải **ALL PASSED**, ghi `build\BUILD_LOG_0.0.5.txt`.
- Đóng gói: Setup.exe (NSIS 0.0.5), `.appxbundle` 0.0.5.0, 3 Portable zip, vào `Output\`. Chuyển bản 0.0.4 vào `Output\old_0.0.4\`.
- Ghi tiến độ: chỉ append một dòng vào `PROGRESS_TIEN_DO.md`. Khi xong ghi `ANTIGRAVITY DONE 0.0.5` vào `docs/HANDOFF_ANTIGRAVITY.md`.

## 6. Dung lượng
Mục tiêu: exe x64 < 1,6 MB, Setup < 2,2 MB. Không bỏ tính năng nào. Các bản 0.0.4 đã dùng sẵn cờ tối ưu. Việc bỏ 11 manifest nhúng (~25 KB) bù lại phần code mới.

## 7. Bảng "Dự án GitHub đã sử dụng" (sheet XXV + Rar/Zip) — trạng thái
Ký hiệu: ✔ = tích hợp tính năng, ◐ = tham khảo dữ liệu/cách làm, ✖ = không tích hợp (lý do).
- **Genshin Impact**: SilentNightSound/GI-Model-Importer ✔, SpectrumQT/GIMI-TEST ✔, SpectrumQT/GI-FPS-Unlocker-Package ✔, traveling-lumine/genshin_mod_manager ✔ (bật/tắt, preview), leotorrez/GI-Model-Importer-Assets ◐, leotorrez/GI-Model-Importer ✔, SilentNightSound/GIMI-Package ✔
- **Honkai Impact 3rd**: SilentNightSound/HI-Model-Importer ✔, BuIlDaLiBlE/BetterHI3Launcher ◐ (dò cài đặt), leotorrez/HIMI-Package ✔
- **Honkai: Star Rail**: SilentNightSound/SR-Model-Importer ✔, ReZeroE/StarRail ◐, Sycamore0/SRStudio ◐, SpectrumQT/SRMI-Package ✔
- **Wuthering Waves**: SpectrumQT/WWMI-Package ✔, JiuYue-sky/dsh-ww-auto-model-extractor ◐, FateRiddle/wuwa-mod ✔ (.pak)
- **Zenless Zone Zero**: leotorrez/ZZ-Model-Importer ✔, htoopuae-blip/zenless-zone-zero-mod-menu ✖ (repo đã bị xoá, 404), Tian-W001/PeakyModManager_v3 ✔ (preset), leotorrez/ZZ-Model-Importer-Assets ◐
- **Arknights: Endfield**: uyujkk/EndfieldBridge ◐, SpectrumQT/EFMI-Tools ◐, wakka810/3dmigoto-arknights-endfield ✔, jing-hy/EndfieldModController ✔, SpectrumQT/EFMI-Package ✔
- **Tower of Fantasy**: tadeoabbruzzese/TowerOfFantasy-Project ✔ (.pak), Julienraptor01/OLD-ToF-Input-Patcher ✖ (sửa input/gameplay), smmeneze/tower-of-fantasy-adult-enhancements ◐ (chỉ hiện khi NSFW)
- **Quản lý mod**: uyujkk/Integrated_Mod_Manager ✔, SpectrumQT/XXMI-Launcher ✔, Nexus-Mods/NexusMods.App ✔ (nguồn Nexus, profile/preset), Nexus-Mods/fomod-installer ✔ **0.0.5**, Nexus-Mods/nexus-build-image ◐, Nexus-Mods/nexus-release-image ◐, Nexus-Mods/node-7z ◐ (gọi 7z.exe), Nexus-Mods/node-nexus-api ✔, Nexus-Mods/Nexus-Mod-Manager ◐, SpectrumQT/XXMI-Installer ✔, SilvVF/HoyoModManagerGo ✔, jpbhatt21/integrated-mod-manager ✔, bo3b/3Dmigoto ✔
- **Nguồn mod**: curseforge ✔, superstormer/cf-search ✔, FaustVX gist ◐, dartraiden/curseforge-launcher ◐, banana-org/Modboy ✔, banana-org/testapp ◐, banana-org/GB.Net ✔, banana-org/gbapi_basic_wrapper ✔, banana-org/phaser_tanks ✖ (game demo), lutris discussion 3872 ◐, ClementJ18/moddb ✔, moddbms/specification ◐, moddbms/ModDBMS.Server ◐, EpicMorg/modDB_downloader ✔
- **Blue Archive**: dungdinhmanh/Blue-Archive-Linux ✔ (Linux/Wine), SchaleDB/SchaleDB ◐ (tên nhân vật cho Skin Menu), dungdinhmanh/BlueArchiveAPI ◐, lihaohong6/BlueArchiveModels ◐, Agent-0808/BA-Modding-Toolkit ✔, dungdinhmanh/blue-archive-data ◐
- **Twintail**: TwintailTeam/TwintailLauncher ✔ (game-manifests, Linux), TwintailTeam/KeqingUnlock ✔ (FPS HSR/HI3)
- **MIMITools**: StarBobis/MIMITools ✔ (Hunting/FrameAnalysis), StarBobis/MIMIBlender ◐
- **Punishing: Gray Raven**: Kengxxiao/Punishing_GrayRaven_Tab ✖ (công cụ bảng dữ liệu/datamine), Roflane/PGRTool ✖ (can thiệp tiến trình), UserIsntAvailable/PgrTools ◐ (định dạng tệp), CrackerCat/Riru-…-Il2CppDumper ✖ (dump bộ nhớ Android)
- **Aether Gazer**: qstdnx/AetherGazer-ahk ✖ (macro tự động), alt3ri/AetherGazer_Data ◐, Sid-1996/AetherGazer-SemiAuto-AHK ✖ (macro tự động)
- **The Seven Deadly Sins**: freevps2021/…-Datamining ◐, JeSuisJo/7DSGC_Semi-LegitBot ✖ (bot), teslabyte/GrandCrossTranslationApp ◐, drianopinheiro/The-Seven-Deadly-Sins ◐
- **Grand Theft Auto V**: LukeRoss00/gta5-real-mod ◐ (mod hình ảnh, người dùng nhập), Fontaine512/…-legacy-pc-mod-menu ✖ (mod menu gian lận; chỉ giữ ý tưởng đổi skin → Skin Menu), NarutoUA/gta5_fsr ◐ (ASI hình ảnh), Pocakking/BigBaseV2 ✖ (base menu online), FranklinClintonDev/gta-v-source-code-guide ◐, Simon4188/…-patcher-installe ◐, Guad/NativeUI ◐
- **Rar/Zip Unpack**: peazip/PeaZip ✔ (dò 7z.exe của PeaZip), mholt/archiver ◐ (nhận dạng định dạng), libarchive/libarchive ✔ (tar.exe), xevrion/hatchzip ◐, bitcookies/winrar-keygen ✖ (bẻ khoá bản quyền), sarensw/MacPacker ◐, mxmlnkn/ratarmount ◐, WirelessAlien/ZipXtract ◐ (giải nén lồng/chia phần), aonez/Keka ◐
- **Ứng dụng nền**: aniyomiorg/aniyomi ✔, kodjodevf/mangayomi ✔, Seguaz/Nekoyomi ✔ (mô hình extension/repo/cài đặt), richgel999/miniz ✔, ip7z/7zip ✔ (LZMA SDK)

## 9. Cập nhật 0.0.5 (29/11/2026) — Công cụ cộng đồng GameBanana (dùng với sự đồng ý của tác giả)
Nguồn: GB tools 25017 (ORFix Repair), 24597 (ARG Mod Manager), 21138 (ORFix cho mod nhiều toggle), 22534 (Mod Manager Pro), 21052 (Face Fix), 17415 (In-Game Mod Manager / Global Merger), 18776 (Add_Skin), 20486 (FlairX Mod Manager), 20342 (EMMM), 20070 (GI 5.7 fix). Chủ dự án xác nhận các tác giả đã đồng ý cho sửa/tích hợp (29/11/2026). Ghi công đầy đủ trong `docs/GB_TOOLS.md` + *Cài đặt → Công cụ cộng đồng* + *Dự án GitHub đã sử dụng*.

| Phần | Tệp | Chủ |
|---|---|---|
| API `ModFixKind`, `RunModFix`, `RollbackModFix`, `ListFixSections`, `EnsureORFixLibrary`, `MergeSkinsIntoMaster`, `CommunityTools` (core.h) | `src/gbtools.cpp` (mới), `tools/ORFix/ORFix.ini` (LeoTools, MPL-2.0) | Claude |
| Tải bản gốc 10 công cụ từ GameBanana → `third_party/gb_tools/<id>/` (+ SHA-256, không commit exe > 5 MB) | `third_party/gb_tools/` | Antigravity |
| Hộp thoại **Công cụ sửa mod** (trang game 3Dmigoto): ORFix / ORFix mod phức tạp (chọn section) / Face Fix (xác nhận) / Sửa 5.7 + Hoàn tác / Gộp skin / Khôi phục bản trước; Xem trước → Áp dụng | `ui_game.cpp`, `i18n.cpp` | Antigravity |
| Quản lý mod (học từ ARG / Mod Manager Pro / EMMM / FlairX): chọn nhiều + bật/tắt/xoá hàng loạt, **Chỉ bật mod này** (tắt các mod cùng nhóm/nhân vật), **Kiểm tra cập nhật mod GameBanana / Cập nhật tất cả** (lưu `gbModId` khi cài từ Tìm mod) | `mods.cpp`, `ui_game.cpp`, `ui_search.cpp` | Antigravity |
| *Cài đặt → Công cụ cộng đồng*: 10 công cụ (tác giả, giấy phép, quyền dùng, "Tích hợp sẵn" hoặc **Tải & mở** bản gốc vào `StorageDir()\Tools\<id>`) | `ui_settings.cpp` | Antigravity |
| Build + selftest + đóng gói + thay asset Release v0.0.5 | build scripts | Antigravity |
