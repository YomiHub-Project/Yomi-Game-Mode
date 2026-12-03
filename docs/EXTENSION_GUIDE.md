# Hướng dẫn tạo Extension cho Yomi-Game Mod Launcher / Extension authoring guide

> Áp dụng cho launcher **0.0.5+** (schema 1; các trường 0.0.5 được bản cũ bỏ qua). / Applies to launcher **0.0.5+** (schema 1).
> Bản này cũng được cài kèm ứng dụng: `docs\EXTENSION_GUIDE.html` cạnh tệp exe (Cài đặt → Extension → Hướng dẫn tạo Extension).

## Mục lục / Table of contents
- [1. Extension là gì?](#1-extension-là-gì--what-is-an-extension)
- [2. Cấu trúc repo](#2-cấu-trúc-repo--repository-layout)
- [3. Các trường của extension.json](#3-các-trường-của-extensionjson--fields)
- [4. Ví dụ 3Dmigoto](#4-ví-dụ-3dmigoto--3dmigoto-example)
- [5. Ví dụ mod asset (Unity/Unreal)](#5-ví-dụ-mod-asset-unityunreal--asset-mod-example)
- [6. Quy tắc bảo mật & nội dung](#6-quy-tắc-bảo-mật--nội-dung--security--content-rules)
- [7. Thử và phát hành](#7-thử-và-phát-hành--testing-and-publishing)
- [8. Kho Extension trên website (0.0.5)](#8-kho-extension-trên-website-005--extension-catalog-websites)
- [9. Ví dụ GTA V (0.0.5)](#9-ví-dụ-gta-v-005--gta-v-example)
- [10. Công cụ mod tích hợp & cách extension kết nối](#10-công-cụ-mod-tích-hợp--cách-extension-kết-nối--built-in-mod-tools)
- [11. Tính năng 0.0.7 cho tác giả extension](#11-tính-năng-007-cho-tác-giả-extension--007-features-for-extension-authors)
- [12. Gói extension 0.1.0 (dữ liệu + mã, chống trùng lặp)](#12-gói-extension-010-dữ-liệu--mã-chống-trùng-lặp--010-extension-packages)

## 1. Extension là gì? / What is an extension?
Mỗi game trong Yomi-Game Mod Launcher là một **extension**, theo mô hình kho extension của Aniyomi / Mangayomi / Nekoyomi.
Một extension chỉ là **một tệp dữ liệu `extension.json`** trong một repo GitHub. Tệp này mô tả game (tên, exe, cách nạp mod, nguồn tìm mod…).
Launcher **không bao giờ chạy mã** từ extension.

Every game in the launcher is an **extension**: a single data file `extension.json` in a GitHub repository. The launcher never runs code from an extension.

12 extension chính thức / official extensions: `gi`, `hi3`, `hsr`, `wuwa`, `zzz`, `ef`, `tof` (3Dmigoto), `ba`, `pgr`, `ag`, `sds` (mod asset, từ 0.0.4) và `gta5` (mod asset + FOMOD, từ 0.0.5).

**Từ 0.0.5 không extension nào được nhúng sẵn trong ứng dụng.** Ứng dụng đọc danh sách từ website (mục 8) và tải `extension.json` từ repo của từng game. / Since 0.0.5 no extension is bundled: the app reads catalog websites (section 8).

## 2. Cấu trúc repo / Repository layout
```
<Ten-Game>-Mod-Tool-Yomi/
├─ extension.json   (bắt buộc, UTF-8, ở gốc nhánh main)
├─ README.md        (theo mẫu Standard README)
└─ LICENSE          (khuyên dùng GPL-3.0)
```
Launcher đọc: `https://raw.githubusercontent.com/<owner>/<repo>/main/extension.json`.

## 3. Các trường của extension.json / Fields
| Trường | Kiểu | Bắt buộc | Ý nghĩa |
|---|---|---|---|
| `schema` | số | có | Luôn là `1`. |
| `id` | chuỗi | có | Mã ngắn, duy nhất, dạng `[a-z0-9_-]{1,24}`. Dùng làm tên thư mục: `Importers`, `Presets\<id>`, `AssetMods\<id>`. |
| `version` | chuỗi | có | Phiên bản extension (`1.0.0`). **Tăng mỗi lần sửa** để launcher nhận bản cập nhật. |
| `name` | `{vi,en}` | có | Tên game hiển thị. |
| `description` | `{vi,en}` | nên có | Mô tả ngắn. |
| `minAppVersion` | chuỗi | nên có | Phiên bản launcher tối thiểu (`0.0.4` nếu dùng `modType: asset`). |
| `repo` | chuỗi | có | `owner/name` của chính repo này. |
| `modType` | `"3dmigoto"` \| `"asset"` | không | Mặc định `3dmigoto`. `asset` = mod thay tệp (Unity/Unreal), không cần importer (0.0.4+). |
| `importer` | chuỗi | có | Tên importer 3Dmigoto (`GIMI`, `SRMI`, `ZZMI`, `WWMI`, `HIMI`, `EFMI`, `3DMIGOTO`). Với `asset`: `NONE`. |
| `package` | `{owner,repo,asset}` | 3dmigoto | GitHub Release chứa gói importer; `asset` = chuỗi con của tên tệp (ví dụ `GIMI-PACKAGE`). |
| `xxmiLibs` | bool | không | `true` nếu cần `SpectrumQT/XXMI-Libs-Package`. |
| `exe` | mảng chuỗi | có | Tên tệp exe của game (chỉ tên, không có đường dẫn). |
| `exeAny` | bool | không | `true` = người dùng được chọn exe bất kỳ (khi tên exe không cố định) (0.0.4+). |
| `process` | chuỗi | có | Tiến trình cần nạp 3Dmigoto / kiểm tra "game đang chạy". |
| `folderHints` | mảng chuỗi | nên có | Tên thư mục cài đặt thường gặp (dùng để tự dò qua Steam/Epic/ổ đĩa). |
| `inject` | `"hook"` \| `"direct"` \| `"cbt"` \| `"none"` | có | Cách nạp 3Dmigoto (giống XXMI Launcher). `none` chỉ dùng cùng `modType: asset`. |
| `accent` | `#RRGGBB` | nên có | Màu nhận diện, giúp các game không bị lẫn lộn. |
| `pakSubdir` | chuỗi/null | không | Thư mục mod `.pak` của Unreal (ví dụ `Hotta\\Content\\Paks\\~mods`). |
| `assetRoot` | chuỗi/null | không | (asset) Thư mục con của thư mục exe mà tệp mod "soi gương" theo. Mặc định là thư mục exe. |
| `fpsUnlock` | bool | không | Hỗ trợ GI FPS Unlocker (chỉ Genshin). |
| `search` | `{gamebanana,nexus,curseforge}` | nên có | Mã game GameBanana (số), domain Nexus Mods (chuỗi), mã CurseForge (số). `0`/`""` = không có (GameBanana khi đó tìm toàn site theo tên game). |
| `steamAppIds`, `epicAppNames` | mảng | không | AppID Steam (số) / tên app Epic. Số đầu tiên của `steamAppIds` dùng cho dò game (0.0.5). |
| `icon` | chuỗi (https) | không | **0.0.5** Logo PNG/JPG ≤ 512 KB (khuyên 128×128). Tải về khi cài vào `Data\Icons\ext\<id>.png`; ưu tiên sau icon người dùng tự chọn, trước icon exe. Chỉ nhận `https://`. |
| `contentNote` | `{vi,en}` | không | **0.0.5** Lưu ý hiển thị dưới tên extension và trên trang game (ví dụ "chỉ chơi đơn"). |
| `launchArgs` | chuỗi | không | **0.0.5** Tham số khởi chạy mặc định khi người dùng chưa đặt (GTA V: `-scOfflineOnly`). |
| `singlePlayerOnly` | bool | không | **0.0.5** Hiện dải cảnh báo "chỉ dùng mod ở chế độ chơi đơn". |
| `fomod` | bool | không | **0.0.5** Mod có thể chứa `fomod\ModuleConfig.xml` (Nexus FOMOD) → launcher hiện trình cài chọn tuỳ chọn. Chỉ đọc XML, không chạy script C#. |
| `search.modrinth` | chuỗi | không | **0.0.5** Từ khoá/slug game trên Modrinth. |
| `search.thunderstore` | chuỗi | không | **0.0.5** Slug cộng đồng Thunderstore (ví dụ `lethal-company`). |
| `search.steamWorkshop` | số | không | **0.0.5** AppID có Steam Workshop. |
| `search.web` | mảng chuỗi | không | **0.0.5** Nguồn web thêm cho game: `gta5mods`, `modthesims`, `planetminecraft`, `flightsimto`, `spacedock`, `modworkshop`, `runeforge`, `curseforge`, `modrinth`. GameBanana, ModDB, ModWorkshop luôn tìm được theo tên game; AyakaMods chỉ khi bật NSFW. |
| `hashFixes` | mảng `{old,new,note}` | không | **0.0.5** (3Dmigoto) Bảng đổi hash 8 ký tự hex dùng cho "Sửa skin sau cập nhật game". |

Đường dẫn trong `pakSubdir`/`assetRoot` phải là đường dẫn tương đối, không chứa `..`, `:` hay bắt đầu bằng `\` hoặc `/`. Nếu sai, extension bị từ chối.

## 4. Ví dụ 3Dmigoto / 3Dmigoto example
```json
{
  "schema": 1, "id": "gi", "version": "1.0.0",
  "name": { "vi": "Genshin Impact", "en": "Genshin Impact" },
  "minAppVersion": "0.0.2", "repo": "YomiHub-Project/Genshin-Impact-Mod-Tool-Yomi",
  "importer": "GIMI",
  "package": { "owner": "SilentNightSound", "repo": "GIMI-Package", "asset": "GIMI-PACKAGE" },
  "xxmiLibs": true,
  "exe": ["GenshinImpact.exe", "YuanShen.exe"], "process": "GenshinImpact.exe",
  "folderHints": ["Genshin Impact Game", "Genshin Impact"],
  "inject": "hook", "accent": "#E8B04B", "fpsUnlock": true,
  "search": { "gamebanana": 8552, "nexus": "genshinimpact", "curseforge": 0 }
}
```

## 5. Ví dụ mod asset (Unity/Unreal) / Asset mod example
```json
{
  "schema": 1, "id": "ba", "version": "1.0.0",
  "name": { "vi": "Blue Archive", "en": "Blue Archive" },
  "minAppVersion": "0.0.4", "repo": "YomiHub-Project/Blue-Archive-Mod-Tool-Yomi",
  "modType": "asset", "importer": "NONE", "inject": "none",
  "exe": ["BlueArchive.exe"], "exeAny": true, "process": "BlueArchive.exe",
  "folderHints": ["BlueArchive", "Blue Archive"],
  "accent": "#128AFA",
  "search": { "gamebanana": 22951, "nexus": "", "curseforge": 0 }
}
```
**Cách mod asset hoạt động / How asset mods work:** một mod là một thư mục (hoặc .zip/.7z/.rar) mà cấu trúc tệp "soi gương" thư mục game,
ví dụ `BlueArchive_Data\StreamingAssets\...\abc.bundle`. Khi bật, launcher sao lưu tệp gốc vào `AssetMods\<id>\_backup\` rồi chép tệp mod đè lên.
Khi tắt, launcher trả lại tệp gốc và xoá tệp mod đã thêm. Hai mod không được ghi cùng một tệp. Sau khi game cập nhật, dùng **Áp dụng lại**.

## 6. Quy tắc bảo mật & nội dung / Security & content rules
- Chỉ nhận repo trên `github.com`. Extension là **dữ liệu**, không có mã thực thi.
- Chỉ hỗ trợ **mod hình ảnh/skin**. Không chấp nhận extension cho cheat, bot tự động, macro AHK, đọc/ghi bộ nhớ, vượt anti-cheat hay vượt kiểm tra chữ ký.
- Không nhúng logo vào ứng dụng. Từ 0.0.5, logo hiển thị lấy từ trường `icon` (website của dự án, theo yêu cầu chủ dự án) và chỉ tải khi người dùng cài extension; nếu không có thì dùng icon exe của người dùng hoặc huy hiệu chữ.
- Mod có thể vi phạm điều khoản dịch vụ của game. Người dùng tự chịu rủi ro với tài khoản của mình.

## 7. Thử và phát hành / Testing and publishing
1. Tạo repo `<owner>/<Ten-Game>-Mod-Tool-Yomi` với `extension.json`, `README.md`, `LICENSE`.
2. Trong launcher: **Cài đặt → Extension → Thêm repo extension** → nhập `<owner>/<repo>` → **Cài đặt**.
3. Kiểm tra: game xuất hiện ở thanh bên với màu `accent`; tự dò/chọn exe; tìm mod; (3Dmigoto) cài importer; (asset) nhập mod → bật → tắt → tệp game trở về như cũ.
4. Mỗi lần sửa: tăng `version` → người dùng bấm **Kiểm tra cập nhật extension**.
5. Muốn đưa vào danh sách chính thức: mở issue tại https://github.com/YomiHub-Project/Yomi-Game-Mode/issues.

## 8. Kho Extension trên website (0.0.5) / Extension catalog websites
Ứng dụng quét website để lấy extension (sheet "Update": *"Ứng dụng sẽ quét website này để lấy Extension Game Mod"*). Kho chính thức:
`https://yomihub-project.github.io/Yomi-Website/game-mod/extensions.json` (dự phòng: `raw.githubusercontent.com/YomiHub-Project/Yomi-Website/main/game-mod/extensions.json`).

Ai cũng có thể làm kho riêng: đặt một tệp `extensions.json` trên website https bất kỳ, rồi trong app chọn **Cài đặt → Extension → Thêm Repo Extension** và dán link tệp (hoặc link thư mục, app tự thêm `extensions.json`). Ô này cũng nhận repo GitHub `owner/name`.

```json
{
  "schema": 1,
  "name": { "vi": "Kho của tôi", "en": "My catalog" },
  "extensions": [
    { "id": "mygame", "repo": "me/My-Game-Mod-Tool-Yomi", "version": "1.0.0",
      "name": { "vi": "Game của tôi", "en": "My Game" },
      "icon": "icons/mygame.png",
      "manifest": "https://raw.githubusercontent.com/me/My-Game-Mod-Tool-Yomi/main/extension.json",
      "nsfw": false }
  ]
}
```
- `icon`, `manifest` được phép là đường dẫn tương đối so với vị trí `extensions.json` (không chứa `..`). Bỏ `manifest` thì app dùng `raw.githubusercontent.com/<repo>/main/extension.json`.
- `version` trong index giúp app báo "Có bản cập nhật" mà không cần tải từng manifest.
- `nsfw: true` = chỉ hiện khi người dùng bật nội dung 18+.
- Nếu hai kho có cùng `id`, kho được thêm trước (kho chính thức) thắng. Không xoá được kho chính thức.

## 9. Ví dụ GTA V (0.0.5) / GTA V example
```json
{
  "schema": 1, "id": "gta5", "version": "1.0.0", "minAppVersion": "0.0.5",
  "name": { "vi": "Grand Theft Auto V", "en": "Grand Theft Auto V" },
  "repo": "YomiHub-Project/Grand-Theft-Auto-V-Mod-Tool-Yomi",
  "icon": "https://yomihub-project.github.io/Yomi-Website/game-mod/icons/gta5.png",
  "modType": "asset", "assetRoot": "", "importer": "NONE", "inject": "none",
  "exe": ["PlayGTAV.exe", "GTA5.exe", "GTA5_Enhanced.exe"], "process": "GTA5.exe",
  "launchArgs": "-scOfflineOnly", "singlePlayerOnly": true, "fomod": true,
  "search": { "gamebanana": 4745, "nexus": "gta5", "web": ["gta5mods"] },
  "steamAppIds": [271590, 3240220], "accent": "#4CAF50"
}
```
GTA V chỉ hỗ trợ **mod hình ảnh/skin ở chế độ chơi đơn**: thay tệp (có sao lưu/khôi phục), Skin Menu chọn biến thể, FOMOD. Không có trainer, mod menu online hay tính năng gian lận. Script Hook V (dev-c.com) do người dùng tự cài; app chỉ kiểm tra và đưa link trang chính thức.

## 10. Công cụ mod tích hợp & cách extension kết nối / Built-in mod tools
Extension **không chứa mã**. Nó chỉ *bật* và *cấu hình* các công cụ đã có sẵn trong ứng dụng (C++/Win32, `src/`) bằng các trường trong `extension.json`. Khi cài hoặc cập nhật extension, ứng dụng đọc manifest (`extensions.cpp` → `ParseManifest` → `GameDef`). Mỗi công cụ bên dưới chỉ xuất hiện trên trang game nếu `GameDef` có trường tương ứng.

### 10.1 Luồng kết nối / How an extension is wired
```
website extensions.json ──► extension.json (repo) ──► ParseManifest() ──► GameDef (games list, sidebar)
                                                                          │
     ┌──────────────── modType = "3dmigoto" (mặc định) ───────────────────┼──────── modType = "asset" ────────────┐
     ▼                                                                    ▼                                       ▼
 Importer (package) + XXMI libs ─► Mods\ (bật/tắt, preset, Mod Menu) ─► YomiLoader64 (inject) ─► game     AssetMods\<id> ─► sao lưu + chép đè ─► game
                                                                                                    (Skin Menu, FOMOD, khôi phục)
 Chung: tự dò game (exe, folderHints, steamAppIds) · Tìm mod (search.*) · Giải nén · Khởi chạy (launchArgs) · Icon (icon) · Linux/Wine
```
Thư mục dữ liệu của mỗi game tách riêng theo `id`, nên hai extension không bao giờ dùng chung mod hay cấu hình:
`Importers\<importer>\`, `Presets\<id>\`, `AssetMods\<id>\`, `Data\Icons\ext\<id>.png`, `config.ini` khoá `game.<id>.*`.

### 10.2 Bảng công cụ / Tool table
| Công cụ trong app | Tệp mã | Trường extension kích hoạt | Cách hoạt động |
|---|---|---|---|
| **Trình cài importer 3Dmigoto** (GIMI/SRMI/ZZMI/WWMI/HIMI/EFMI, kiểu XXMI Installer) | `packages.cpp` | `importer`, `package.{owner,repo,asset}` | Gọi GitHub API `releases/latest` của `owner/repo`, chọn asset có tên chứa `asset`, giải nén vào `Importers\<importer>\` (giữ `Mods\` và giá trị người dùng trong `d3dx.ini`), ghi mục `[Loader]`. Phiên bản đọc từ `Core\<importer>\main.ini`. |
| **XXMI Libs** (`d3d11.dll`, `d3dcompiler_47.dll`, `3dmloader.dll`) | `packages.cpp` | `xxmiLibs: true` | Tải `SpectrumQT/XXMI-Libs-Package` vào `Packages\XXMI\` rồi chép vào thư mục importer. |
| **YomiLoader64** (nạp 3Dmigoto) | `loader/yomiloader.cpp` | `inject`, `process` | `hook`: `HookLibrary` + chờ tiêm (GI, HI3, HSR, ZZZ). `direct`: dò PID theo `process` rồi `Inject` (WuWa, Endfield). `cbt`: `SetWindowsHookEx(WH_CBT)` (3Dmigoto gốc, ToF). `none`: không nạp gì (game asset). Loader cần quyền admin vì game chạy quyền admin. |
| **Quản lý mod 3Dmigoto** (bật/tắt `DISABLED`, preview, phím tắt, preset, xung đột hash, kiểm tra toàn vẹn, F10) | `mods.cpp`, `modmenu.cpp` | `modType` 3dmigoto (mặc định) | Quét `Importers\<importer>\Mods\`, đổi tên thư mục để bật/tắt, đọc `.ini` lấy phím và hash. F10 gửi tới cửa sổ tiến trình `process`. |
| **Mod Menu (chỉ skin)** | `modmenu.cpp` | 3dmigoto | Đọc/sửa `[Key*]` có ghi biến `$` và giá trị khởi tạo trong `[Constants]`. Sửa "phẫu thuật", sao lưu `*.ini.yomi.bak`. Không có tuỳ chọn gameplay. |
| **Sửa skin sau cập nhật game** (đổi hash) | `modmenu.cpp` | `hashFixes` (tuỳ chọn) | Thay `hash = <old>` bằng `<new>` theo bảng của extension hoặc tệp .csv người dùng nạp; xem trước số dòng, sao lưu trước khi sửa. |
| **Dọn & kiểm tra mod** | `modmenu.cpp` | mọi game | Báo/xoá vào Thùng rác `Thumbs.db`, `desktop.ini`, `__MACOSX`, `*.tmp`, thư mục rỗng; báo section trùng. |
| **Mod .pak Unreal** | `pakmods.cpp` | `pakSubdir` | Quản lý `.pak/.utoc/.ucas` trong thư mục `~mods` của game; tắt = đổi đuôi `.disabled`. |
| **Mod asset** (thay tệp có sao lưu) | `assetmods.cpp` | `modType: "asset"`, `assetRoot`, `exeAny` | Mod lưu ở `AssetMods\<id>\<mod>\`, cấu trúc soi gương `thư mục exe + assetRoot`. Bật = sao lưu tệp gốc vào `_backup`, ghi danh sách vào `_applied`, rồi chép đè. Tắt = trả tệp gốc. Có "Cần áp dụng lại" sau khi game cập nhật và "Khôi phục game gốc". Chặn `..`, `:`, đường dẫn tuyệt đối. |
| **Skin Menu** (biến thể skin) | `assetmods.cpp` | `modType: "asset"` | Các mod cùng thay một tệp là các biến thể của một "slot". Chọn 1 biến thể = tắt các biến thể khác của slot đó, bật biến thể được chọn (có hoàn tác khi lỗi). |
| **Trình cài FOMOD** (Nexus) | `fomod.cpp` | `fomod: true` | Sau khi giải nén, nếu có `fomod\ModuleConfig.xml` thì hiện trình hướng dẫn theo bước/nhóm (SelectExactlyOne/AtMostOne/AtLeastOne/Any/All), chép tệp đã chọn rồi nhập như mod thường. Chỉ đọc XML, không chạy script C#. |
| **Giải nén** | `archive.cpp` + `7z\7zz.exe` | mọi game | zip (miniz), 7z (LZMA SDK) tích hợp sẵn trong exe. Mọi định dạng còn lại (rar/rar5, tệp chia phần .001/.part1.rar, zipx, tar/gz/xz/bz2/zst, cab, iso, wim, lzh, arj…) dùng **7-Zip đi kèm ứng dụng** (`7zz.exe` build từ [ip7z/7zip](https://github.com/ip7z/7zip), chương trình riêng giấy phép LGPL + `License.txt`), dự phòng 7-Zip/PeaZip/WinRAR/`tar.exe` trên máy. Nhận dạng theo magic bytes, giải nén lồng 1 lần, chống zip-slip, xoá liên kết (symlink/junction) trong kết quả. |
| **Tìm & tải mod** (15 website) | `search.cpp`, `ui_search.cpp` | `search.gamebanana`, `search.nexus`, `search.curseforge`, `search.modrinth`, `search.thunderstore`, `search.steamWorkshop`, `search.web[]` | Nguồn có API hiện kết quả trong app và tải về → giải nén → nhập vào đúng game. Nguồn chỉ có web thì mở trình duyệt. `SourceAppliesTo()` quyết định nguồn nào hiện cho game. |
| **Tự dò game** | `packages.cpp`, `platforms.cpp` | `exe[]`, `folderHints[]`, `steamAppIds[]` | Registry gỡ cài đặt, HoYoPlay/Kuro, thư viện Steam (VDF + appmanifest), Epic manifests, ổ đĩa phổ biến; Linux: Steam/Proton qua Wine. |
| **Khởi chạy** | `packages.cpp` | `launchArgs`, `singlePlayerOnly`, `inject` | Game asset/không mod: chạy exe trực tiếp với `EffectiveLaunchArgs` (tham số người dùng hoặc `launchArgs`). 3Dmigoto: chạy qua YomiLoader64. `singlePlayerOnly` hiện cảnh báo chỉ chơi đơn. |
| **GI FPS Unlocker** | `fps.cpp` | `fpsUnlock: true` | Tải `SpectrumQT/GI-FPS-Unlocker-Package`, ghi `fps_config.json`, khởi chạy qua `unlockfps_nc.exe` (app không tự ghi bộ nhớ game). |
| **FPS trong cài đặt game** (HSR, HI3, kiểu KeqingUnlock) | `fps.cpp` | theo `id` (`hsr`, `hi3`) | Sửa số FPS trong JSON cài đặt đồ hoạ của chính game (HKCU REG_BINARY), có sao lưu. |
| **Công cụ tạo mod** (MIMITools/MMT) | `fps.cpp`, `ui_game.cpp` | 3dmigoto | Bật/tắt `[Hunting] hunting =` trong `d3dx.ini`, mở thư mục FrameAnalysis (F8 dump). |
| **Icon / huy hiệu** | `games.cpp` | `icon`, `accent` | Thứ tự: icon người dùng chọn → logo `icon` (tải về khi cài) → icon exe → huy hiệu chữ trên màu `accent`. |
| **Linux** | `util.cpp`, `linux/` | (tự động) | Chạy bản Windows trong prefix Wine/Proton của game (`--steam-appid`), nên 3Dmigoto hook như trên Windows. |

### 10.3 Chọn kiểu extension cho game mới / Choosing the extension type
1. Game có cộng đồng **3Dmigoto** (mod `.ini` + buffer) → `modType` mặc định, khai báo `importer`, `package`, `inject`, `process`.
2. Game **Unreal** có thư mục `~mods` → thêm `pakSubdir` (có thể dùng cùng 3Dmigoto, như WuWa/ToF).
3. Game mà mod là **tệp thay thế** (Unity AssetBundle, RPF/ytd của GTA, v.v.) → `modType: "asset"`, `inject: "none"`, `assetRoot` nếu tệp mod nằm trong thư mục con; thêm `fomod: true` nếu mod thường phát hành qua Nexus FOMOD.
4. Luôn khai báo `search.*` để mục Tìm mod biết tìm ở đâu, `accent` để game không lẫn với game khác, và `minAppVersion` đúng với các trường đã dùng (trường 0.0.5 → `"0.0.5"`).

## 11. Tính năng 0.0.7 cho tác giả extension / 0.0.7 features for extension authors

### 11.1 Bảng nhân vật theo hash / Character hash table
Ứng dụng đọc `https://yomihub-project.github.io/Yomi-Website/game-mod/hashdb/<id>.tsv` (id = `id` của extension) để hiện cột **Nhân vật** và lọc mod theo nhân vật.
Không cần sửa `extension.json`: chỉ cần thêm tệp TSV vào repo Yomi-Website (thư mục `game-mod/hashdb/`).

```
# hash<TAB>tên<TAB>loại<TAB>phần          (# = chú thích, UTF-8)
11bba20d	Aino	char	BangsA
50020	学校泳衣	skin	布狼牙通用
```
- `hash`: 8 ký tự hex (IB/VB hash 3Dmigoto, chữ thường); với `skin`/`name` có thể là ID số.
- `loại`: `char` (nhân vật chơi được — dùng cho cột Nhân vật), `npc`, `enemy`, `weapon`, `bangboo`, `skin`, `name`.
- Ứng dụng đếm phiếu theo các dòng `hash = …` trong tối đa 64 tệp `.ini` của mod; tên nhiều phiếu nhất được chọn. Bộ nhớ đệm 7 ngày (`Data\Cache\hashdb_<id>.tsv`).
- Nguồn dữ liệu hiện có: GI/HSR/ZZZ/HI3 `*-Model-Importer-Assets` (tên tệp `<Nhân vật>/<Phần>-ib|vb0=<hash>.txt`), HI3 skin ID, 7DS tên nhân vật.

The app reads `game-mod/hashdb/<id>.tsv` from Yomi-Website for the **Character** column/filter. Add a TSV there — no `extension.json` change needed.

### 11.2 ReShade (mọi game) / ReShade (every game)
Trang game có mục ReShade: phát hiện `dxgi.dll`/`d3d11.dll` + `ReShade.ini` cạnh exe game, bật/tắt (đổi tên `.yomi-off`), chọn/nhập preset (`reshade-presets\`).
Extension không cần khai báo gì thêm; đảm bảo `exe`/`folderHints` đúng để app tìm được thư mục game.

### 11.3 Tìm mod — chi tiết & tệp kèm theo / Mod search — details & extras
- Bấm một mod: GameBanana (`apiv11/Mod/<id>/ProfilePage`) và Modrinth (`/v2/project/<id>`) có mô tả đầy đủ, ảnh, giấy phép, ngày; nguồn khác dùng dữ liệu tìm kiếm; nguồn chỉ có web → nút mở trang.
- Sau khi cài mod từ bất kỳ nguồn nào: `source_url.txt` (+ `preview.<đuôi>` từ ảnh đầu tiên nếu mod chưa có preview; tuỳ chọn tải cả `screenshot N`) — cách lưu của GB 23016.
- CurseForge: tệp tác giả không cho tải qua API → link ForgeCDN trực tiếp (gist FaustVX).
- Khai báo `search.gamebanana` (ID game) để mục **Mod gợi ý** và chi tiết GameBanana hoạt động cho game của bạn.

### 11.4 FPS Unlocker (Genshin)
`fpsUnlock: true` (chỉ `gi`) dùng `tools\FpsUnlock\unlockfps.exe` đi kèm (xiaonian233/genshin-fps-unlock, MIT, không cần .NET). Game khác: FPS theo cài đặt của game (HSR/HI3 qua registry, KeqingUnlock).

## 12. Gói extension 0.1.0 (dữ liệu + mã, chống trùng lặp) / 0.1.0 extension packages

Từ 0.1.0 mỗi repo `*-Mod-Tool-Yomi` chứa **toàn bộ phần riêng của game**, không chỉ `extension.json`:

| Thư mục | Nội dung |
|---|---|
| `data/` | dữ liệu riêng game: `hashdb.tsv` (bảng nhân vật), `hashfix.csv` (cặp hash sửa skin), bảng sửa mod (`fix_*.json`), `menu_mods.json` (chuẩn Menu Mods 51 mục, **giống hệt** ở mọi extension) |
| `src/windows/` | mã C++ riêng game (ví dụ Genshin: Công cụ Genshin, bảng 4.1/7.2). Repo app lấy về lúc build theo `extensions.lock` (repo + commit + SHA-256) |
| `src/android/` | phần Kotlin riêng game cho app Android |

### 12.1 `files[]` và `code{}` trong extension.json

```json
"files": [
  { "path": "data/hashdb.tsv", "sha256": "<64 hex>", "size": 36582, "role": "hashdb",
    "url": "https://raw.githubusercontent.com/YomiHub-Project/<Repo>/<commit>/data/hashdb.tsv" }
],
"code": { "repo": "YomiHub-Project/<Repo>", "commit": "<40 hex>", "windows": "src/windows", "android": "src/android" }
```

- `path`: đường dẫn tương đối an toàn (không `..`, không ổ đĩa, không ký tự `*?"<>|`), tối đa 200 ký tự, tối đa 512 tệp.
- `sha256` bắt buộc (64 hex); `url` bắt buộc `https://` và nên **ghim theo commit** (không dùng `main`) để nội dung không đổi sau khi phát hành.
- `role`: `hashdb`, `hashfix`, `fixtable`, `menu`, `data`, `doc`… App 0.1.0 dùng `hashdb` (Cập nhật bảng nhân vật — không cần mạng) và `hashfix` (Sửa skin sau cập nhật game).
- Giữ `"schema": 1`: launcher 0.0.9 bỏ qua `files[]`/`code{}` nên vẫn cài được; launcher ≥ 0.1.0 dùng kho nội dung. (0.1.0 cũng chấp nhận `"schema": 2`.)

### 12.2 Chống trùng lặp khi tải / No duplicate downloads

- App lưu mỗi tệp **một lần** trong kho theo SHA-256: Windows `Data\Extensions\store\<aa>\<sha256>`, Android `filesDir/extensions/store/<aa>/<sha256>`. Mỗi extension chỉ giữ chỉ mục `<id>.files` (`sha256 \t size \t role \t path`).
- Tệp đã có trong kho (cùng SHA-256 — từ extension khác hoặc bản cũ) **không tải lại**. Cập nhật extension chỉ tải tệp đã đổi.
- Gỡ extension → xoá chỉ mục → `ExtStoreGc()` xoá đối tượng không còn extension nào tham chiếu.
- SHA-256 kiểm khi tải và khi mở lần đầu trong phiên; sai hash → không dùng, tải lại.
- Ví dụ 0.1.0: 14 extension khai báo 28 tệp nhưng kho chỉ cần 15 đối tượng vì `data/menu_mods.json` giống hệt nhau ở 14 repo.

### 12.3 Phát hành bản extension mới / Releasing

1. Sửa `data/` hoặc `src/` trong repo extension → commit → push.
2. Trong repo app: `python3 tools_src/make_ext_packages.py manifest --root <thư mục chứa các repo> --app <Yomi-Game-Mode> --website <Yomi-Website>` → ghi `files[]` theo commit mới, tăng `version`, cập nhật `extensions.lock` + `game-mod/extensions.json`.
3. `python3 tools_src/gen_ext_readme.py <repo> <Tên-Repo>` → README theo mẫu Standard.
4. Push repo extension + Yomi-Website (+ repo app nếu `code{}` đổi).

### 12.4 FPS Unlocker và Tìm mod cho extension ngoài

- FPS: thêm game vào `Yomi-Game-Mod-FPS/fps.json` → `games{}` (`unlocker` / `ingame` / `unsupported`); bộ mở khoá thật cần backend trong app (xem `INTEGRATION_GUIDE.md` của repo FPS).
- Tìm mod: khai báo `search` trong extension.json (`gamebanana`, `nexus`, `curseforge`, `modrinth`, `thunderstore`, `steamWorkshop`, `web[]`). Nguồn không có API mở trong **trình duyệt trong app** (WebView2 trên Windows 10+, WebView trên Android): tải mod ngay trong app, app tự lưu link trang mod + link tải (`.yomi_source.json`, `source_url.txt`). Xem `EXTENSION_SEARCH_GUIDE.md` của repo Yomi-Game-Mode-Search.
