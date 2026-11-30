<p align="center">
  <a href="https://github.com/YomiHub-Project/Yomi-Game-Mode" rel="noopener">
 <img width=200px height=200px src="https://raw.githubusercontent.com/YomiHub-Project/Yomi-Logo/main/Yomi-Game%20Mode.png" alt="Yomi-Game Mod Launcher logo"></a>
</p>

<h3 align="center">Yomi-Game Mod Launcher</h3>

<div align="center">

  [![Status](https://img.shields.io/badge/status-active-success.svg)]()
  [![Version](https://img.shields.io/badge/version-0.0.8-7C5CFF.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.8)
  [![Publisher](https://img.shields.io/badge/publisher-Yomi--Project-7C5CFF.svg)]()
  [![Platform](https://img.shields.io/badge/Windows-7%20SP1%20→%2011%20%7C%20x86%20%7C%20x64%20%7C%20ARM64-0078D6.svg)]()
  [![Linux](https://img.shields.io/badge/Linux-Wine%20%7C%20Proton%20%7C%20AppImage-FCC624.svg)](docs/LINUX.md)
  [![GitHub Issues](https://img.shields.io/github/issues/YomiHub-Project/Yomi-Game-Mode.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/issues)
  [![GitHub Pull Requests](https://img.shields.io/github/issues-pr/YomiHub-Project/Yomi-Game-Mode.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/pulls)
  [![License](https://img.shields.io/badge/license-GPL--3.0-blue.svg)](/LICENSE)

</div>

---

<p align="center"> Trình khởi chạy & quản lý mod <b>native</b> (C++17 / Win32 thuần) cho 12 game (mỗi game là một extension cài từ website): Genshin Impact, Honkai Impact 3rd, Honkai: Star Rail, Wuthering Waves, Zenless Zone Zero, Arknights: Endfield, Tower of Fantasy, Blue Archive, Punishing: Gray Raven, Aether Gazer, The Seven Deadly Sins và Grand Theft Auto V — một ứng dụng nhỏ (~2,7 MB + 7-Zip đi kèm), không cần .NET/Python/Electron, chạy từ Windows 7 đến Windows 11 và trên Linux qua Wine/Proton.
    <br>
 <i>A tiny native mod launcher & manager for 3Dmigoto-based model importers (GIMI · HIMI · SRMI · WWMI · ZZMI · EFMI · 3Dmigoto) and skin/asset mods, with installable extensions.</i>
</p>

## ⬇️ Tải về / Download (v0.0.8)

| Bản | Hệ điều hành | Dung lượng | Tải về |
|---|---|---|---|
| **Bộ cài .exe** (x86 + x64 + ARM64 trong một file, tự chọn đúng kiến trúc, đã ký số *Yomi-Project*, kèm 7-Zip) | Windows 7 SP1 → 11 | 4.914.448 bytes (~4,69 MiB) | [YomiGameModLauncher-0.0.8-Setup.exe](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8-Setup.exe) |
| **Gói MSIX .appxbundle** (x86 + x64 + ARM64, đã ký) | Windows 10 1809+ / 11 | 7.636.277 bytes (~7,28 MiB) | [YomiGameModLauncher-0.0.8.appxbundle](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8.appxbundle) |
| **Portable x64** (không cần cài) | Windows 7 SP1+ 64-bit | 2.520.476 bytes (~2,40 MiB) | [YomiGameModLauncher-0.0.8-Portable-x64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8-Portable-x64.zip) |
| **Portable x86** | Windows 7 SP1+ 32-bit | 2.214.160 bytes (~2,11 MiB) | [YomiGameModLauncher-0.0.8-Portable-x86.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8-Portable-x86.zip) |
| **Portable ARM64** | Windows 10/11 ARM | 2.433.745 bytes (~2,32 MiB) | [YomiGameModLauncher-0.0.8-Portable-arm64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8-Portable-arm64.zip) |
| **Linux AppImage** (chạy qua Wine/Proton, không cần cài) | Linux x86_64 + Wine ≥ 8 / Proton | 3.348.984 bytes (~3,19 MiB) | [YomiGameModLauncher-0.0.8-x86_64.AppImage](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8-x86_64.AppImage) |
| **Linux tar.gz** (`install.sh` → menu ứng dụng) | Linux x86_64 + Wine ≥ 8 / Proton | 2.598.735 bytes (~2,48 MiB) | [YomiGameModLauncher-0.0.8-Linux-x86_64.tar.gz](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8-Linux-x86_64.tar.gz) |
| **Chứng chỉ nhà phát hành** `CN=Yomi-Project` | mọi bản Windows | 1.040 bytes (~1 KiB) | [Yomi-Project.cer](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/Yomi-Project.cer) |

Ghi chú phát hành: [RELEASE_NOTES_v0.0.8.md](Output/RELEASE_NOTES_v0.0.8.md) · Các bản trước: [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases) · Website: [Yomi-Website / Game Mod](https://yomihub-project.github.io/Yomi-Website/game-mod/)

> **Windows 7** chỉ có x86/x64 (Microsoft không phát hành Windows 7 cho ARM) → dùng Setup.exe hoặc Portable x86/x64. Bản **ARM64** dành cho Windows 10/11 ARM; **.appxbundle** cần Windows 10 1809+.
> **Linux**: ứng dụng là bản Windows x64 chạy qua Wine/Proton trong cùng prefix với game (để 3Dmigoto hoạt động) — xem [docs/LINUX.md](docs/LINUX.md).

### 🛡️ Nhà phát hành Yomi-Project (chữ ký số)
Từ 0.0.3 mọi tệp thực thi (`YomiGameModLauncher.exe`, `YomiLoader64.exe`, `Setup.exe`, `Uninstall.exe`) và gói MSIX đều được ký Authenticode SHA-256 bằng chứng chỉ **`CN=Yomi-Project`** (có dấu thời gian DigiCert). Đây là chứng chỉ tự ký, nên để Windows hiện **"Verified publisher: Yomi-Project"** thay cho *Unknown publisher*, hãy cài chứng chỉ một lần (quyền Administrator):
```bat
certutil -addstore -f Root Yomi-Project.cer
certutil -addstore -f TrustedPublisher Yomi-Project.cer
certutil -addstore -f TrustedPeople Yomi-Project.cer
```
(hoặc nhấp đúp `Yomi-Project.cer` → *Install Certificate* → *Local Machine* → lần lượt *Trusted Root Certification Authorities* và *Trusted Publishers*). Gói MSIX cần bước này trước khi cài. Nếu đã cài **MSIX 0.0.2** (publisher cũ `YomiHub-Project`) hãy gỡ nó trước khi cài MSIX 0.0.3+ (MSIX 0.0.3 → 0.0.4 → 0.0.5 nâng cấp trực tiếp); bản Setup.exe/Portable nâng cấp bình thường.

### 🔐 Kiểm tra toàn vẹn (SHA-256)

Kiểm tra bằng PowerShell (`Get-FileHash <tệp> -Algorithm SHA256`) và chữ ký (`Get-AuthenticodeSignature <tệp>` → Signer `CN=Yomi-Project`):

| Tệp Release (`v0.0.8`) | Kích thước (bytes) | SHA-256 |
|---|---|---|
| `YomiGameModLauncher-0.0.8-Setup.exe` | 4914448 | `bf0405a4b7aebe82641988097e26dc8fb80e6ae6d6e447317329c331446b1561` |
| `YomiGameModLauncher-0.0.8.appxbundle` | 7636277 | `4e864c4883bf4d96a639821b79b42241d7997fad823700be7b5cbab00232cd97` |
| `YomiGameModLauncher-0.0.8-Portable-x64.zip` | 2520476 | `65d7f79048303b10713e795ead39f2a8795af8fa16bacdd0ce68ac6e87696003` |
| `YomiGameModLauncher-0.0.8-Portable-x86.zip` | 2214160 | `bcbeb1c44b2d5c1a74b4d617520a9e96c8be9f6cdec6846be3328be78d3aacaf` |
| `YomiGameModLauncher-0.0.8-Portable-arm64.zip` | 2433745 | `0a20f03710b0e0ac0715a971ab0deb7084d0ee853a060dadfd25545f41b26d7a` |
| `YomiGameModLauncher-0.0.8-x86_64.AppImage` | 3348984 | `7c812f296a1e490568c2a6a4aadf240c3a248ce9284ec42bea0542e164f07db1` |
| `YomiGameModLauncher-0.0.8-Linux-x86_64.tar.gz` | 2598735 | `35d6b750d388810665c0c9683d5c430ea113b89afa462a9feeeac39c47655811` |
| `Yomi-Project.cer` | 1040 | `ad44f201f8b81b3cb970aa4a638858d6967d32749e035c0b60ba73ec0c1a5132` |

Linux: `sha256sum <tệp>`.

## 📝 Mục lục / Table of Contents
- [About](#about)
- [Getting Started](#getting_started)
- [Running the tests](#tests)
- [Usage](#usage)
- [Deployment](#deployment)
- [Built Using](#built_using)
- [TODO / Roadmap](docs/ROADMAP.md)
- [Technical update notes](TECHNICAL_UPDATE_NOTES.md)
- [Hướng dẫn tạo Extension / Extension guide](docs/EXTENSION_GUIDE.md)
- [Linux (Wine/Proton)](docs/LINUX.md)
- [Authors](#authors)
- [Acknowledgments](#acknowledgement)

## 🧐 About <a name = "about"></a>
Yomi-Game Mod Launcher gộp các tính năng cốt lõi của XXMI Launcher / XXMI Installer, 3Dmigoto, các gói Model Importer và các trình quản lý mod (HoyoModManagerGo, Integrated Mod Manager, genshin_mod_manager, PeakyModManager) vào **một ứng dụng native duy nhất**, cùng màn hình Cài đặt theo phong cách Aniyomi / Mangayomi / Nekoyomi.

Mỗi game được **tách biệt hoàn toàn**: thư mục Importer, Mods, Presets, cấu hình và màu nhấn riêng — không bao giờ lẫn mod giữa các game. Từ 0.0.2 mỗi game là một extension (`extension.json`), nên có thể thêm game mới bằng một repo GitHub mà không cần build lại ứng dụng.

**Mới trong 0.0.8**

- Menu Mods thống nhất 51 mục trong 7 nhóm cho mọi extension. Mục không áp dụng vẫn có vị trí cố định và nhãn giải thích. Bật/Tắt tất cả dùng một công tắc và giữ nguyên các mod đã loại trừ.
- Cài đặt Model Importer có 7 mục, lựa chọn danh mục Yomi hoặc repo gốc, kiểm tra phiên bản và tùy chọn cập nhật khi khởi động.
- Bảng Dự án GitHub đã sử dụng bổ sung tác giả, giấy phép và bộ lọc trạng thái.
- **Tác giả & giấy phép ở mọi repo**: 141 mục (126 dự án GitHub trong danh sách dự án + phần mềm đi kèm + công cụ build), giấy phép đọc từ tệp LICENSE thật của từng repo, kèm lý do với các dự án không tích hợp — [docs/CREDITS.md](docs/CREDITS.md), `CREDITS.md` của 12 repo extension, Yomi-Game-Mod-Fix, Yomi-Game-Mod-Model-Importer và trang [Tác Giả](https://yomihub-project.github.io/Yomi-Website/game-mod/credits.html) trên website.
- **Kho cài đặt Model Importer** [Yomi-Game-Mod-Model-Importer](https://github.com/YomiHub-Project/Yomi-Game-Mod-Model-Importer) (`importers.json`, `d3dx/*.ini`) — app đọc danh mục này, gói vẫn tải từ Releases của tác giả gốc.
- **Windows 7 → 11 & Linux**: quét import tự động (`tools_src/check_imports.py`: subsystem 6.1, không DLL/API Win8+ cho x86/x64; ARM64 Win10+); sửa lỗi bản **AppImage** từ 0.0.5 không chép `7z\`, `tools\`, `docs\` (thiếu 7-Zip và FPS Unlocker khi chạy trên Linux). Nhập mod chọn được nhiều tệp; nhãn "Script Hook V" rõ ràng.
- Khởi động Portable x64: 318 ms (0.0.7) → 312 ms (0.0.8), RAM ~24 MB; exe x64 2 863 736 B (+2,9 % do bảng ghi công + danh mục importer tích hợp).
- Sửa báo cập nhật importer sai định dạng phiên bản, cột bản đã cài, nhập nhiều tệp mod, gửi F10 trùng khi bật/tắt hàng loạt và lỗi vẽ lại dải xung đột. [Ghi chú phát hành](Output/RELEASE_NOTES_v0.0.8.md)

## 🏁 Getting Started <a name = "getting_started"></a>

### Prerequisites
- Windows 7 SP1 trở lên (x86/x64) hoặc Windows 10/11 ARM64. Trên Windows 7 cần bản cập nhật **KB3140245** để bật TLS 1.2 (tải gói từ GitHub).
- Build trên Windows (cách dùng cho bản 0.0.3–0.0.8): Visual Studio 2022 Build Tools (MSVC v143, gồm công cụ x86/x64/ARM64), Windows SDK 10.0.26100 (makeappx, signtool), NSIS 3.08+. Ký số cần `appx\cert\Yomi-Project.pfx` (không có trong repo; tự tạo chứng chỉ ký mã của bạn bằng `New-SelfSignedCertificate -Type CodeSigningCert`).
- Hoặc Linux/WSL: `mingw-w64` (GCC 13, runtime msvcrt), [`llvm-mingw`](https://github.com/mstorsjo/llvm-mingw) cho ARM64, `nsis`, Python 3.

### Installing
```bash
git clone https://github.com/YomiHub-Project/Yomi-Game-Mode
cd Yomi-Game-Mode
# Windows (khuyên dùng): build 3 kiến trúc + kiểm tra import Win7 + selftest + Setup/Portable/appxbundle
tools_src\BUILD_WIN_0.0.8.bat all        # log: build\BUILD_LOG_0.0.8.txt (build + ký số + selftest + đóng gói)
# Gói Linux (từ Portable x64): APPIMAGETOOL=/path/appimagetool tools_src/package_linux.sh 0.0.8
# Linux/WSL
./build.sh all && ./package.sh             # rồi chạy appx\BUILD_APPXBUNDLE.bat trên Windows
```
Cài `.appxbundle`: cài `Yomi-Project.cer` như mục *Nhà phát hành Yomi-Project* ở trên, sau đó mở file `.appxbundle`.

## 🔧 Running the tests <a name = "tests"></a>
```
YomiGameModLauncher.exe --selftest          # tự kiểm tra, kết quả trong Nhật ký ứng dụng
YomiGameModLauncher.exe --selftest --exit   # dùng cho CI (exit code = số lỗi)
```
Build 0.0.8 đạt selftest trên x86 và x64. Các phép thử mới kiểm tra catalog Model Importer, nguồn tải, bảo toàn cài đặt INI và dữ liệu ghi công. Xem phạm vi kiểm thử trong [ghi chú phát hành](Output/RELEASE_NOTES_v0.0.8.md).

## 🎈 Usage <a name="usage"></a>
1. Chọn game ở thanh bên trái. *(Game mod asset — Blue Archive, PGR, Aether Gazer, Seven Deadly Sins: chọn exe → Nhập mod → tick để áp dụng; Khôi phục game gốc để trả về nguyên bản.)*
2. **Cài/Cập nhật Model Importer** (tải gói mới nhất từ GitHub).
   Muốn tìm mod: bấm **Tìm mod** (GameBanana / Nexus Mods…), chọn mod → **Tải & cài**.
3. **Tự dò game** hoặc **Chọn file game…** (ví dụ `GenshinImpact.exe`).
4. **Nhập mod (.zip/.7z/.rar)** / kéo‑thả, tick để bật/tắt, lưu **Preset**. Chọn mod → **Mod Menu (skin)** để đổi phím đổi skin / biến thể mặc định.
5. **Khởi chạy + Mod** (Windows sẽ hỏi quyền Administrator cho `YomiLoader64.exe`, giống XXMI Launcher). Trong game: **F10** (hoặc nút *Nạp lại mod*) để nạp lại mod, **Ctrl+Alt+PageDown/PageUp** đổi preset (bật trong *Cài đặt → Mod Menu*).

Dữ liệu: `%LOCALAPPDATA%\YomiGameModLauncher` (bản cài đặt) hoặc `Data\` cạnh file exe (bản Portable có `portable.txt`).

## 🚀 Deployment <a name = "deployment"></a>
Bản 0.0.8 được build trên Windows bằng MSVC 2022 `/MT` (không phụ thuộc runtime ngoài, chạy từ Windows 7), ký Authenticode SHA-256 + dấu thời gian DigiCert bằng chứng chỉ `CN=Yomi-Project` (exe, `unlockfps.exe`, Setup, Uninstall, MSIX), đóng gói NSIS và MSIX (Windows SDK), gói Linux (AppImage/tar.gz) bằng `tools_src/package_linux.sh`, để phát hành qua GitHub Releases. Chi tiết quy trình: `A.I Brain - Second Brain/03_build_release_xay_dung_ban_phat_hanh.md`.

## ⛏️ Built Using <a name = "built_using"></a>
- C++17 + Win32 API, GDI+, WinHTTP, Common Controls 6
- [miniz](https://github.com/richgel999/miniz) — giải nén zip · [LZMA SDK](https://www.7-zip.org/sdk.html) — giải nén .7z · [7-Zip 26.06](https://github.com/ip7z/7zip) — `7z\7zz.exe` đi kèm
- [Yomi-Game-Mod-Fix](https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix) — công cụ sửa mod (`src/gbtools.cpp`) · [LeoTools ORFix.ini](https://github.com/leotorrez/LeoTools) (MPL-2.0) — `tools\ORFix\`
- [genshin-fps-unlock](https://github.com/xiaonian233/genshin-fps-unlock) (xiaonian233, MIT) — `tools\FpsUnlock\unlockfps.exe` · [genshin-impact-tools](https://github.com/tokafew420/genshin-impact-tools) (tokafew420, MIT) — dữ liệu Công cụ Genshin
- [QR Code generator](https://github.com/nayuki/QR-Code-generator) (Project Nayuki, MIT) — mã QR điều khiển từ điện thoại (`third_party/qrcodegen`)
- API: [GameBanana](https://gamebanana.com/) · [Nexus Mods](https://www.nexusmods.com/) · [CurseForge](https://www.curseforge.com/) · [ModDB](https://www.moddb.com/)
- [mingw-w64](https://www.mingw-w64.org/) · [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) · MSVC v143 — trình biên dịch
- [NSIS](https://nsis.sourceforge.io/) — bộ cài .exe · Windows SDK makeappx/signtool — MSIX + ký Authenticode · WIC — giải mã ảnh WebP

## ✍️ Authors <a name = "authors"></a>
- [YomiHub-Project](https://github.com/YomiHub-Project) — Ý tưởng, yêu cầu & kiểm duyệt
- Claude (Anthropic) — điều phối, kiến trúc, lõi 0.0.8 (catalog Model Importer, dữ liệu ghi công, selftest), build, đóng gói, kiểm thử có video, phát hành
- ChatGPT Codex — giao diện Menu Mods, Model Importer và bảng ghi công 0.0.8; tài liệu phát hành.
- Google Gemini — nháp nội dung trang tải về/hướng dẫn trên website (đã soát lại)

## 🎉 Acknowledgements <a name = "acknowledgement"></a>
Công cụ cộng đồng GameBanana (tích hợp với sự đồng ý của tác giả): 7.2 Fix All Character Mods — SilentNightSound; Arknights download tool — zzninj4; 4.1 Fix All Character Mods — SilentNightSound, LeoMods; Toggle merge with correct transparency — golanah921; NSFW ON/OFF Toggle — Freyzer; 3DMigoto GIMI Launcher+ — KawaiiBiscuit; QuickModStarter — reynal.ivan; Run 3dmigoto and Genshin in one click — usio0; ORFix Repair — Flying Edelweiss; ORFix Applier for Complex Toggle Mods, Face Fix — Sanddino; GI 5.7 3DMigoto Fix — ZaRe4p3r; Add_Skin — beast_w11; In-Game Mod Manager — Nurarihyon; ARG Mod Manager — arccotx; Mod Manager Pro — CaffeineMod; FlairX Mod Manager — Jank8; EMMM — reynal.ivan; AddedPeds Generator & Importer — DeathOverload (gta5-mods.com). Chi tiết: [Yomi-Game-Mod-Fix/upstream](https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix/tree/main/upstream).

Tham khảo và gộp ý tưởng từ: TwintailTeam/TwintailLauncher, TwintailTeam/game-manifests, TwintailTeam/KeqingUnlock, StarBobis/MIMITools, StarBobis/MIMIBlender, Agent-0808/BA-Modding-Toolkit, SpectrumQT/XXMI-Launcher, SpectrumQT/XXMI-Installer, SpectrumQT/XXMI-Libs-Package, bo3b/3Dmigoto, wakka810/3dmigoto-arknights-endfield, SilentNightSound/GI-Model-Importer, leotorrez (GIMI/HIMI/ZZMI), SpectrumQT (SRMI/WWMI/EFMI), Nexus-Mods/NexusMods.App, SilvVF/HoyoModManagerGo (MIT — nền tảng các tính năng quản lý mod 0.0.6), nayuki/QR-Code-generator (MIT), dansmith65/Install-7zip, uyujkk/Integrated_Mod_Manager, jpbhatt21/integrated-mod-manager, traveling-lumine/genshin_mod_manager, Tian-W001/PeakyModManager_v3, aniyomiorg/aniyomi, kodjodevf/mangayomi, Seguaz/Nekoyomi, SpectrumQT/GI-FPS-Unlocker-Package, 34736384/genshin-fps-unlock, xiaonian233/genshin-fps-unlock (MIT, bản native đi kèm), tokafew420/genshin-impact-tools (MIT), CODER-T101/Genshin Impact Mod Manager, festivities/Blender-GenshinPBR, ACIIL/mihoyo-face-normal-mask, Rar/Zip Unpack Project (PeaZip, libarchive, mholt/archiver, ZipXtract, ratarmount), **ip7z/7zip** (7-Zip 26.06 — `7z\\7zz.exe` đi kèm, giấy phép LGPL, `7z\\License.txt`), Nexus-Mods/fomod-installer, Modrinth / Thunderstore / SpaceDock / ModWorkshop API, banana-org (GameBanana API), Nexus-Mods. Danh sách đầy đủ kèm **tác giả và giấy phép** của từng dự án: [docs/CREDITS.md](docs/CREDITS.md) và trong app: *Cài đặt → Giới thiệu → Dự án GitHub đã sử dụng*.

Tên và logo các trò chơi thuộc về chủ sở hữu tương ứng (HoYoverse, Kuro Games, Hypergryph/Gryphline, Hotta Studio/Perfect World, Nexon/NAT Games, Netmarble, Yostar, Kuro/Kingnet, Rockstar Games). Dự án này không liên kết với các nhà phát hành.
