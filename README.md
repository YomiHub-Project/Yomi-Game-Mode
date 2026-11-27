<p align="center">
  <a href="https://github.com/YomiHub-Project/Yomi-Game-Mode" rel="noopener">
 <img width=200px height=200px src="https://raw.githubusercontent.com/YomiHub-Project/Yomi-Logo/main/Yomi-Game%20Mode.png" alt="Yomi-Game Mod Launcher logo"></a>
</p>

<h3 align="center">Yomi-Game Mod Launcher</h3>

<div align="center">

  [![Status](https://img.shields.io/badge/status-active-success.svg)]()
  [![Version](https://img.shields.io/badge/version-0.0.1-7C5CFF.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.1)
  [![Platform](https://img.shields.io/badge/Windows-7%20SP1%20→%2011%20%7C%20x86%20%7C%20x64%20%7C%20ARM64-0078D6.svg)]()
  [![GitHub Issues](https://img.shields.io/github/issues/YomiHub-Project/Yomi-Game-Mode.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/issues)
  [![GitHub Pull Requests](https://img.shields.io/github/issues-pr/YomiHub-Project/Yomi-Game-Mode.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/pulls)
  [![License](https://img.shields.io/badge/license-GPL--3.0-blue.svg)](/LICENSE)

</div>

---

<p align="center"> Trình khởi chạy & quản lý mod <b>native</b> (C++17 / Win32 thuần) cho Genshin Impact, Honkai Impact 3rd, Honkai: Star Rail, Wuthering Waves, Zenless Zone Zero, Arknights: Endfield và Tower of Fantasy — một ứng dụng nhỏ (~0.7 MB), không cần .NET/Python/Electron, chạy từ Windows 7 đến Windows 11.
    <br>
 <i>A tiny native mod launcher & manager for 3Dmigoto-based model importers (GIMI · HIMI · SRMI · WWMI · ZZMI · EFMI · 3Dmigoto).</i>
</p>

## ⬇️ Tải về / Download (v0.0.1)

| Gói | Dành cho | Tải |
|---|---|---|
| **Bộ cài .exe** (x86 + x64 + ARM64 trong một file, tự chọn đúng kiến trúc) | Windows 7 SP1 → 11 | [YomiGameModLauncher-0.0.1-Setup.exe](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.1/YomiGameModLauncher-0.0.1-Setup.exe) |
| **Gói MSIX .appxbundle** (x86 + x64 + ARM64) | Windows 10 1607+ / 11 | [YomiGameModLauncher-0.0.1.appxbundle](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.1/YomiGameModLauncher-0.0.1.appxbundle) + chứng chỉ [YomiHub-Project-Test.cer](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.1/YomiHub-Project-Test.cer) |
| **Portable x64** (không cần cài) | Windows 7 SP1+ 64-bit | [YomiGameModLauncher-0.0.1-Portable-x64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.1/YomiGameModLauncher-0.0.1-Portable-x64.zip) |
| **Portable x86** | Windows 7 SP1+ 32-bit | [YomiGameModLauncher-0.0.1-Portable-x86.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.1/YomiGameModLauncher-0.0.1-Portable-x86.zip) |
| **Portable ARM64** | Windows 10/11 ARM | [YomiGameModLauncher-0.0.1-Portable-arm64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.1/YomiGameModLauncher-0.0.1-Portable-arm64.zip) |

Tất cả bản phát hành: [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases)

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

Mỗi game được **tách biệt hoàn toàn**: thư mục Importer, Mods, Presets, cấu hình và màu nhấn riêng — không bao giờ lẫn mod giữa các game. Kiến trúc bảng game (`src/games.cpp`) cho phép thêm game mới chỉ bằng một dòng khai báo.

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
- Build từ mã nguồn (Linux/WSL): `mingw-w64` (GCC 13), [`llvm-mingw`](https://github.com/mstorsjo/llvm-mingw) cho ARM64, `nsis`, Python 3. Đóng gói MSIX: Windows SDK (makeappx, signtool).
- Hoặc Windows: Visual Studio 2022 / Build Tools (MSVC v143) — mã nguồn biên dịch được bằng cả MSVC.

### Installing
```bash
git clone https://github.com/YomiHub-Project/Yomi-Game-Mode
cd Yomi-Game-Mode
./build.sh all          # x86 + x64 + ARM64 + YomiLoader64.exe  -> build/
./package.sh            # Setup.exe (NSIS) + 3 portable zip + MSIX staging -> Output/
# Trên Windows: appx\BUILD_APPXBUNDLE.bat  -> Output\YomiGameModLauncher-0.0.1.appxbundle
```
Cài `.appxbundle`: nhấp đúp `YomiHub-Project-Test.cer` → *Install Certificate* → *Local Machine* → *Trusted People*, sau đó mở file `.appxbundle`.

## 🔧 Running the tests <a name = "tests"></a>
```
YomiGameModLauncher.exe --selftest          # tự kiểm tra, kết quả trong Nhật ký ứng dụng
YomiGameModLauncher.exe --selftest --exit   # dùng cho CI (exit code = số lỗi)
```
Selftest kiểm tra: so sánh phiên bản, 7 game, thư mục importer tách biệt, ghi đường dẫn Unicode, i18n, tạo đủ các trang + Nhật ký + Dự án GitHub. Kết quả kiểm thử thủ công đầy đủ (ảnh + video) được ghi trong [TECHNICAL_UPDATE_NOTES.md](TECHNICAL_UPDATE_NOTES.md).

## 🎈 Usage <a name="usage"></a>
1. Chọn game ở thanh bên trái.
2. **Cài/Cập nhật Model Importer** (tải gói mới nhất từ GitHub).
3. **Tự dò game** hoặc **Chọn file game…** (ví dụ `GenshinImpact.exe`).
4. **Nhập mod (.zip)** / kéo‑thả, tick để bật/tắt, lưu **Preset**.
5. **Khởi chạy + Mod** (Windows sẽ hỏi quyền Administrator cho `YomiLoader64.exe`, giống XXMI Launcher).

Dữ liệu: `%LOCALAPPDATA%\YomiGameModLauncher` (bản cài đặt) hoặc `Data\` cạnh file exe (bản Portable có `portable.txt`).

## 🚀 Deployment <a name = "deployment"></a>
Bản phát hành được build chéo trên Linux (mingw-w64 + llvm-mingw), đóng gói NSIS và MSIX (Windows SDK), ký bằng chứng chỉ thử nghiệm `CN=YomiHub-Project`, rồi tải lên GitHub Releases. Chi tiết quy trình: `A.I Brain - Second Brain/03_build_release_xay_dung_ban_phat_hanh.md`.

## ⛏️ Built Using <a name = "built_using"></a>
- C++17 + Win32 API, GDI+, WinHTTP, Common Controls 6
- [miniz](https://github.com/richgel999/miniz) — giải nén zip
- [mingw-w64](https://www.mingw-w64.org/) · [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) · MSVC v143 — trình biên dịch
- [NSIS](https://nsis.sourceforge.io/) — bộ cài .exe · Windows SDK makeappx/signtool — MSIX

## ✍️ Authors <a name = "authors"></a>
- [YomiHub-Project](https://github.com/YomiHub-Project) — Ý tưởng, yêu cầu & kiểm duyệt
- Claude (Anthropic) — kiến trúc, tích hợp, build, đóng gói, kiểm thử
- Google Antigravity — module quản lý mod, gói importer, loader, giao diện trang game & cài đặt

## 🎉 Acknowledgements <a name = "acknowledgement"></a>
Tham khảo và gộp ý tưởng từ: SpectrumQT/XXMI-Launcher, SpectrumQT/XXMI-Installer, SpectrumQT/XXMI-Libs-Package, bo3b/3Dmigoto, wakka810/3dmigoto-arknights-endfield, SilentNightSound/GI-Model-Importer, leotorrez (GIMI/HIMI/ZZMI), SpectrumQT (SRMI/WWMI/EFMI), Nexus-Mods/NexusMods.App, SilvVF/HoyoModManagerGo, uyujkk/Integrated_Mod_Manager, jpbhatt21/integrated-mod-manager, traveling-lumine/genshin_mod_manager, Tian-W001/PeakyModManager_v3, aniyomiorg/aniyomi, kodjodevf/mangayomi, Seguaz/Nekoyomi. Danh sách đầy đủ có trong app: *Cài đặt → Dự án GitHub đã sử dụng*.

Tên và logo các trò chơi thuộc về chủ sở hữu tương ứng (HoYoverse, Kuro Games, Hypergryph/Gryphline, Hotta Studio/Perfect World). Dự án này không liên kết với các nhà phát hành.
