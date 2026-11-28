# Hướng dẫn tạo Extension cho Yomi-Game Mod Launcher / Extension authoring guide

> Áp dụng cho launcher **0.0.4+** (schema 1). / Applies to launcher **0.0.4+** (schema 1).

## Mục lục / Table of contents
- [1. Extension là gì?](#1-extension-là-gì--what-is-an-extension)
- [2. Cấu trúc repo](#2-cấu-trúc-repo--repository-layout)
- [3. Các trường của extension.json](#3-các-trường-của-extensionjson--fields)
- [4. Ví dụ 3Dmigoto](#4-ví-dụ-3dmigoto--3dmigoto-example)
- [5. Ví dụ mod asset (Unity/Unreal)](#5-ví-dụ-mod-asset-unityunreal--asset-mod-example)
- [6. Quy tắc bảo mật & nội dung](#6-quy-tắc-bảo-mật--nội-dung--security--content-rules)
- [7. Thử và phát hành](#7-thử-và-phát-hành--testing-and-publishing)

## 1. Extension là gì? / What is an extension?
Mỗi game trong Yomi-Game Mod Launcher là một **extension**, theo mô hình kho extension của Aniyomi / Mangayomi / Nekoyomi.
Một extension chỉ là **một tệp dữ liệu `extension.json`** trong một repo GitHub. Tệp này mô tả game (tên, exe, cách nạp mod, nguồn tìm mod…).
Launcher **không bao giờ chạy mã** từ extension.

Every game in the launcher is an **extension**: a single data file `extension.json` in a GitHub repository. The launcher never runs code from an extension.

11 extension chính thức / official extensions: `gi`, `hi3`, `hsr`, `wuwa`, `zzz`, `ef`, `tof` (3Dmigoto) và `ba`, `pgr`, `ag`, `sds` (mod asset, từ 0.0.4).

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
| `steamAppIds`, `epicAppNames` | mảng | không | Dự phòng cho bản sau. |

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
- Không đưa logo/tài sản thương hiệu của game vào repo. Icon game được launcher lấy từ chính tệp exe của người dùng.
- Mod có thể vi phạm điều khoản dịch vụ của game. Người dùng tự chịu rủi ro với tài khoản của mình.

## 7. Thử và phát hành / Testing and publishing
1. Tạo repo `<owner>/<Ten-Game>-Mod-Tool-Yomi` với `extension.json`, `README.md`, `LICENSE`.
2. Trong launcher: **Cài đặt → Extension → Thêm repo extension** → nhập `<owner>/<repo>` → **Cài đặt**.
3. Kiểm tra: game xuất hiện ở thanh bên với màu `accent`; tự dò/chọn exe; tìm mod; (3Dmigoto) cài importer; (asset) nhập mod → bật → tắt → tệp game trở về như cũ.
4. Mỗi lần sửa: tăng `version` → người dùng bấm **Kiểm tra cập nhật extension**.
5. Muốn đưa vào danh sách chính thức: mở issue tại https://github.com/YomiHub-Project/Yomi-Game-Mode/issues.
