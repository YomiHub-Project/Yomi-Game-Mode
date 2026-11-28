<p align="center">
  <a href="https://github.com/YomiHub-Project/Yomi-Game-Mode" rel="noopener">
 <img width=200px height=200px src="https://raw.githubusercontent.com/YomiHub-Project/Yomi-Logo/main/Yomi-Game%20Mode.png" alt="Yomi-Game Mod Launcher logo"></a>
</p>

<h3 align="center">Yomi-Game Mod Launcher</h3>

<div align="center">

  [![Status](https://img.shields.io/badge/status-active-success.svg)]()
  [![Version](https://img.shields.io/badge/version-0.0.2-7C5CFF.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.2)
  [![Platform](https://img.shields.io/badge/Windows-7%20SP1%20→%2011%20%7C%20x86%20%7C%20x64%20%7C%20ARM64-0078D6.svg)]()
  [![GitHub Issues](https://img.shields.io/github/issues/YomiHub-Project/Yomi-Game-Mode.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/issues)
  [![GitHub Pull Requests](https://img.shields.io/github/issues-pr/YomiHub-Project/Yomi-Game-Mode.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/pulls)
  [![License](https://img.shields.io/badge/license-GPL--3.0-blue.svg)](/LICENSE)

</div>

---

<p align="center"> Trình khởi chạy & quản lý mod <b>native</b> (C++17 / Win32 thuần) cho Genshin Impact, Honkai Impact 3rd, Honkai: Star Rail, Wuthering Waves, Zenless Zone Zero, Arknights: Endfield và Tower of Fantasy — một ứng dụng nhỏ (~1 MB), không cần .NET/Python/Electron, chạy từ Windows 7 đến Windows 11.
    <br>
 <i>A tiny native mod launcher & manager for 3Dmigoto-based model importers (GIMI · HIMI · SRMI · WWMI · ZZMI · EFMI · 3Dmigoto).</i>
</p>

## ⬇️ Tải về / Download (v0.0.2)

| Gói | Dành cho | Dung lượng | Tải |
|---|---|---|---|
| **Bộ cài .exe** (x86 + x64 + ARM64 trong một file, tự chọn đúng kiến trúc) | Windows 7 SP1 → 11 | 1.209.375 bytes (~1,15 MiB) | [YomiGameModLauncher-0.0.2-Setup.exe](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.2/YomiGameModLauncher-0.0.2-Setup.exe) |
| **Gói MSIX .appxbundle** (x86 + x64 + ARM64) | Windows 10 1809+ / 11 | 2.302.865 bytes (~2,20 MiB) + 1.083 bytes | [YomiGameModLauncher-0.0.2.appxbundle](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.2/YomiGameModLauncher-0.0.2.appxbundle) + chứng chỉ [YomiHub-Project-Test.cer](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.2/YomiHub-Project-Test.cer) |
| **Portable x64** (không cần cài) | Windows 7 SP1+ 64-bit | 695.618 bytes (~679 KiB) | [YomiGameModLauncher-0.0.2-Portable-x64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.2/YomiGameModLauncher-0.0.2-Portable-x64.zip) |
| **Portable x86** | Windows 7 SP1+ 32-bit | 619.473 bytes (~605 KiB) | [YomiGameModLauncher-0.0.2-Portable-x86.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.2/YomiGameModLauncher-0.0.2-Portable-x86.zip) |
| **Portable ARM64** | Windows 10/11 ARM | 659.176 bytes (~644 KiB) | [YomiGameModLauncher-0.0.2-Portable-arm64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.2/YomiGameModLauncher-0.0.2-Portable-arm64.zip) |

Ghi chú phát hành: [RELEASE_NOTES_v0.0.2.md](Output/RELEASE_NOTES_v0.0.2.md) · Tất cả bản phát hành: [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases) · Bản trước: [v0.0.1](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.1)

### 🔐 Kiểm tra toàn vẹn (SHA-256)

Kiểm tra bằng PowerShell (`Get-FileHash <tệp> -Algorithm SHA256`):

| Tệp Release (`v0.0.2`) | Kích thước (bytes) | SHA-256 |
|---|---|---|
| `YomiGameModLauncher-0.0.2-Setup.exe` | 1.209.375 | `49992f066c1d1b2b1de77cc8e26968ec0ad007d966b4a00439b351bb715749fd` |
| `YomiGameModLauncher-0.0.2.appxbundle` | 2.302.865 | `1c3c1cdc875757e1d9f4fbdbaa71984df6859904098063591ecf4d71fb1c1640` |
| `YomiHub-Project-Test.cer` | 1.083 | `b674b186bab2f1fb6aa31e9b4c1984cfdeea683d7f1107235790a616579fc016` |
| `YomiGameModLauncher-0.0.2-Portable-x64.zip` | 695.618 | `61a37a4eb87b1942d07091a0c250b9ce9ede4186375dad6db736326206a08a7c` |
| `YomiGameModLauncher-0.0.2-Portable-x86.zip` | 619.473 | `e88e5e9185ecfa9e8e1f5e87299c6f255c0f1a66980e8f27cde4f3310f56b219` |
| `YomiGameModLauncher-0.0.2-Portable-arm64.zip` | 659.176 | `cf8c663ad11f3f1f00f9f3021a1115828f388e9eb910682f68659531751324c8` |

## 📝 Mục lục / Table of Contents
- [About](#about)
- [Getting Started](#getting_started)
- [Running the tests](#tests)
- [Usage](#usage)
- [Deployment](#deployment)
- [Built Using](#built_using)
- [TODO / Roadmap](docs/ROADMAP.md)
- [Technical update notes](TECHNICAL_UPDATE_NOTES.md)
- [Authors](#authors)
- [Acknowledgments](#acknowledgement)

## 🧐 About <a name = "about"></a>
Yomi-Game Mod Launcher gộp các tính năng cốt lõi của XXMI Launcher / XXMI Installer, 3Dmigoto, các gói Model Importer và các trình quản lý mod (HoyoModManagerGo, Integrated Mod Manager, genshin_mod_manager, PeakyModManager) vào **một ứng dụng native duy nhất**, cùng màn hình Cài đặt theo phong cách Aniyomi / Mangayomi / Nekoyomi.

Mỗi game được **tách biệt hoàn toàn**: thư mục Importer, Mods, Presets, cấu hình và màu nhấn riêng — không bao giờ lẫn mod giữa các game. Từ 0.0.2 mỗi game là một extension (`extension.json`), nên có thể thêm game mới bằng một repo GitHub mà không cần build lại ứng dụng.

**Mới trong 0.0.2**
- 🧩 **Extension** (theo mô hình Aniyomi/Mangayomi): mỗi game là một extension, cài / cập nhật / gỡ / bật-tắt / thêm repo GitHub trong *Cài đặt → Extension*. 7 extension chính thức nằm ở 7 repo riêng: [Genshin](https://github.com/YomiHub-Project/Genshin-Impact-Mod-Tool-Yomi) · [Honkai Impact](https://github.com/YomiHub-Project/Honkai-Impact-Mod-Tool-Yomi) · [Star Rail](https://github.com/YomiHub-Project/Honkai-Star-Rail-Mod-Tool-Yomi) · [Wuthering Waves](https://github.com/YomiHub-Project/Wuthering-Waves-Mod-Tool-Yomi) · [Zenless Zone Zero](https://github.com/YomiHub-Project/Zenless-Zone-Zero-Mod-Tool-Yomi) · [Arknights: Endfield](https://github.com/YomiHub-Project/Arknight-Endfield-Mod-Tool-Yomi) · [Tower of Fantasy](https://github.com/YomiHub-Project/Tower-Of-Fantasy-Mod-Tool-Yomi).
- 🔎 **Tìm mod trực tuyến** trên GameBanana, Nexus Mods, CurseForge (cần API key) và ModDB (mở web): xem trước ảnh, chọn tệp, **tải & cài 1 chạm**.
- 📦 Giải nén **.zip / .7z / .rar** (LZMA SDK nhúng; .rar dùng 7-Zip, WinRAR hoặc `tar.exe` có sẵn của Windows).
- 🧱 **Mod skin .pak** (Unreal) cho Tower of Fantasy và Wuthering Waves: nhóm `.pak/.utoc/.ucas`, bật/tắt, cảnh báo chữ ký.
- 🎮 Tự dò game qua **Steam / Epic**, **shortcut Desktop** cho từng game, **GI FPS Unlocker** có công tắc bật/tắt + FPS mục tiêu.
- 💾 **Chọn vị trí lưu mod** và tự di chuyển dữ liệu; **tự cập nhật** ứng dụng (tuỳ chọn tự động); API key lưu mã hoá DPAPI.

**Tính năng 0.0.1**
- 7 game: Genshin Impact (GIMI), Honkai Impact 3rd (HIMI), Honkai: Star Rail (SRMI), Wuthering Waves (WWMI), Zenless Zone Zero (ZZMI), Arknights: Endfield (EFMI), Tower of Fantasy (3Dmigoto).
- Cài/cập nhật Model Importer + thư viện XXMI trực tiếp từ GitHub Releases (giữ nguyên `Mods/`, `ShaderFixes/`, sao lưu `d3dx.ini`), tự ghi `[Loader] target`.
- Khởi chạy game kèm mod qua `YomiLoader64.exe` (3 chế độ nạp: hook / direct / CBT như XXMI Launcher & 3Dmigoto Loader) hoặc chạy không mod.
- Tự dò thư mục game (Registry + các thư mục phổ biến), chọn file game thủ công; icon game được lấy từ chính file game đã cài trên máy.
- Quản lý mod: danh sách có checkbox bật/tắt (quy ước `DISABLED`), nhóm/nhân vật, phím tắt đọc từ `.ini`, số INI, dung lượng, ảnh preview, tìm kiếm, nhập `.zip`/thư mục, kéo‑thả, bật/tắt tất cả, xoá vào Thùng rác, **preset** (lưu/áp dụng/xoá).
- Cài đặt: Tiếng Việt / English, giao diện Sáng / Tối / Theo hệ thống, xác nhận xoá, thư mục dữ liệu, chế độ Portable.
- **Giới thiệu ứng dụng**: Phiên bản · Kiểm tra cập nhật khi khởi động · Kiểm tra cập nhật · Dự án GitHub đã sử dụng · Báo cáo lỗi · Bật ghi nhật ký · Nhật ký ứng dụng · Chia sẻ nhật ký.
- Nhật ký ứng dụng: ghi lỗi tải mod, cài đặt, khởi chạy; **tự phát hiện treo giao diện (>5 s)** và **crash (kèm minidump)** — luôn được ghi kể cả khi tắt nhật ký thường.

> Chỉ hỗ trợ mod hình ảnh/model kiểu 3Dmigoto. Không tích hợp cheat hay mod menu can thiệp gameplay. Dùng mod trong game online có thể vi phạm điều khoản của nhà phát hành — người dùng tự chịu trách nhiệm.

## 🏁 Getting Started <a name = "getting_started"></a>

### Prerequisites
- Windows 7 SP1 trở lên (x86/x64) hoặc Windows 10/11 ARM64. Trên Windows 7 cần bản cập nhật **KB3140245** để bật TLS 1.2 (tải gói từ GitHub).
- Build trên Windows (cách dùng cho bản 0.0.2): Visual Studio 2022 Build Tools (MSVC v143, gồm công cụ x86/x64/ARM64), Windows SDK 10.0.26100 (makeappx, signtool), NSIS 3.
- Hoặc Linux/WSL: `mingw-w64` (GCC 13, runtime msvcrt), [`llvm-mingw`](https://github.com/mstorsjo/llvm-mingw) cho ARM64, `nsis`, Python 3.

### Installing
```bash
git clone https://github.com/YomiHub-Project/Yomi-Game-Mode
cd Yomi-Game-Mode
# Windows (khuyên dùng): build 3 kiến trúc + kiểm tra import Win7 + selftest + Setup/Portable/appxbundle
tools_src\BUILD_WIN_0.0.2.bat            # log: build\BUILD_LOG_0.0.2.txt
# Linux/WSL
./build.sh all && ./package.sh             # rồi chạy appx\BUILD_APPXBUNDLE.bat trên Windows
```
Cài `.appxbundle`: nhấp đúp `YomiHub-Project-Test.cer` → *Install Certificate* → *Local Machine* → *Trusted People*, sau đó mở file `.appxbundle`.

## 🔧 Running the tests <a name = "tests"></a>
```
YomiGameModLauncher.exe --selftest          # tự kiểm tra, kết quả trong Nhật ký ứng dụng
YomiGameModLauncher.exe --selftest --exit   # dùng cho CI (exit code = số lỗi)
```
Selftest (24 mục) kiểm tra: so sánh phiên bản, 7 game, thư mục importer tách biệt, ghi đường dẫn Unicode, i18n, extension (liệt kê / tắt / bật), giải nén .7z tên Unicode, nhận dạng archive, thư mục lưu trữ, tạo đủ các trang + Nhật ký + Dự án GitHub. Kết quả kiểm thử thủ công đầy đủ (ảnh + video) được ghi trong [TECHNICAL_UPDATE_NOTES.md](TECHNICAL_UPDATE_NOTES.md).

## 🎈 Usage <a name="usage"></a>
1. Chọn game ở thanh bên trái.
2. **Cài/Cập nhật Model Importer** (tải gói mới nhất từ GitHub).
   Muốn tìm mod: bấm **Tìm mod** (GameBanana / Nexus Mods…), chọn mod → **Tải & cài**.
3. **Tự dò game** hoặc **Chọn file game…** (ví dụ `GenshinImpact.exe`).
4. **Nhập mod (.zip/.7z/.rar)** / kéo‑thả, tick để bật/tắt, lưu **Preset**.
5. **Khởi chạy + Mod** (Windows sẽ hỏi quyền Administrator cho `YomiLoader64.exe`, giống XXMI Launcher).

Dữ liệu: `%LOCALAPPDATA%\YomiGameModLauncher` (bản cài đặt) hoặc `Data\` cạnh file exe (bản Portable có `portable.txt`).

## 🚀 Deployment <a name = "deployment"></a>
Bản 0.0.2 được build trên Windows bằng MSVC 2022 `/MT` (không phụ thuộc runtime ngoài, chạy từ Windows 7), đóng gói NSIS và MSIX (Windows SDK), ký bằng chứng chỉ thử nghiệm `CN=YomiHub-Project`, rồi tải lên GitHub Releases. Chi tiết quy trình: `A.I Brain - Second Brain/03_build_release_xay_dung_ban_phat_hanh.md`.

## ⛏️ Built Using <a name = "built_using"></a>
- C++17 + Win32 API, GDI+, WinHTTP, Common Controls 6
- [miniz](https://github.com/richgel999/miniz) — giải nén zip · [LZMA SDK](https://www.7-zip.org/sdk.html) — giải nén .7z
- API: [GameBanana](https://gamebanana.com/) · [Nexus Mods](https://www.nexusmods.com/) · [CurseForge](https://www.curseforge.com/) · [ModDB](https://www.moddb.com/)
- [mingw-w64](https://www.mingw-w64.org/) · [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) · MSVC v143 — trình biên dịch
- [NSIS](https://nsis.sourceforge.io/) — bộ cài .exe · Windows SDK makeappx/signtool — MSIX

## ✍️ Authors <a name = "authors"></a>
- [YomiHub-Project](https://github.com/YomiHub-Project) — Ý tưởng, yêu cầu & kiểm duyệt
- Claude (Anthropic) — kiến trúc, tích hợp, build, đóng gói, kiểm thử
- Google Antigravity — module quản lý mod, gói importer, loader, giao diện trang game, cài đặt, tìm mod, mod .pak; build & đóng gói Windows 0.0.2

## 🎉 Acknowledgements <a name = "acknowledgement"></a>
Tham khảo và gộp ý tưởng từ: SpectrumQT/XXMI-Launcher, SpectrumQT/XXMI-Installer, SpectrumQT/XXMI-Libs-Package, bo3b/3Dmigoto, wakka810/3dmigoto-arknights-endfield, SilentNightSound/GI-Model-Importer, leotorrez (GIMI/HIMI/ZZMI), SpectrumQT (SRMI/WWMI/EFMI), Nexus-Mods/NexusMods.App, SilvVF/HoyoModManagerGo, uyujkk/Integrated_Mod_Manager, jpbhatt21/integrated-mod-manager, traveling-lumine/genshin_mod_manager, Tian-W001/PeakyModManager_v3, aniyomiorg/aniyomi, kodjodevf/mangayomi, Seguaz/Nekoyomi, SpectrumQT/GI-FPS-Unlocker-Package, 34736384/genshin-fps-unlock, Rar/Zip Unpack Project (PeaZip, libarchive, mholt/archiver), banana-org (GameBanana API), Nexus-Mods. Danh sách đầy đủ có trong app: *Cài đặt → Dự án GitHub đã sử dụng*.

Tên và logo các trò chơi thuộc về chủ sở hữu tương ứng (HoYoverse, Kuro Games, Hypergryph/Gryphline, Hotta Studio/Perfect World). Dự án này không liên kết với các nhà phát hành.
