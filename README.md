<p align="center">
  <a href="https://github.com/YomiHub-Project/Yomi-Game-Mode" rel="noopener">
 <img width=200px height=200px src="https://raw.githubusercontent.com/YomiHub-Project/Yomi-Logo/main/Yomi-Game%20Mode.png" alt="Yomi-Game Mod Launcher logo"></a>
</p>

<h3 align="center">Yomi-Game Mod Launcher</h3>

<div align="center">

  [![Status](https://img.shields.io/badge/status-active-success.svg)]()
  [![Version](https://img.shields.io/badge/version-0.0.7-7C5CFF.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.7)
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

## ⬇️ Tải về / Download (v0.0.7)

| Bản | Hệ điều hành | Dung lượng | Tải về |
|---|---|---|---|
| **Bộ cài .exe** (x86 + x64 + ARM64 trong một file, tự chọn đúng kiến trúc, đã ký số *Yomi-Project*, kèm 7-Zip) | Windows 7 SP1 → 11 | 4.867.840 bytes (~4,64 MiB) | [YomiGameModLauncher-0.0.7-Setup.exe](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.7/YomiGameModLauncher-0.0.7-Setup.exe) |
| **Gói MSIX .appxbundle** (x86 + x64 + ARM64, đã ký) | Windows 10 1809+ / 11 | 7.556.619 bytes (~7,21 MiB) | [YomiGameModLauncher-0.0.7.appxbundle](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.7/YomiGameModLauncher-0.0.7.appxbundle) |
| **Portable x64** (không cần cài) | Windows 7 SP1+ 64-bit | 2.491.590 bytes (~2,38 MiB) | [YomiGameModLauncher-0.0.7-Portable-x64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.7/YomiGameModLauncher-0.0.7-Portable-x64.zip) |
| **Portable x86** | Windows 7 SP1+ 32-bit | 2.192.094 bytes (~2,09 MiB) | [YomiGameModLauncher-0.0.7-Portable-x86.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.7/YomiGameModLauncher-0.0.7-Portable-x86.zip) |
| **Portable ARM64** | Windows 10/11 ARM | 2.405.267 bytes (~2,29 MiB) | [YomiGameModLauncher-0.0.7-Portable-arm64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.7/YomiGameModLauncher-0.0.7-Portable-arm64.zip) |
| **Linux AppImage** (chạy qua Wine/Proton, không cần cài) | Linux x86_64 + Wine ≥ 8 / Proton | 3.324.408 bytes (~3,17 MiB) | [YomiGameModLauncher-0.0.7-x86_64.AppImage](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.7/YomiGameModLauncher-0.0.7-x86_64.AppImage) |
| **Linux tar.gz** (`install.sh` → menu ứng dụng) | Linux x86_64 + Wine ≥ 8 / Proton | 2.569.147 bytes (~2,45 MiB) | [YomiGameModLauncher-0.0.7-Linux-x86_64.tar.gz](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.7/YomiGameModLauncher-0.0.7-Linux-x86_64.tar.gz) |
| **Chứng chỉ nhà phát hành** `CN=Yomi-Project` | mọi bản Windows | 1.040 bytes (~1 KiB) | [Yomi-Project.cer](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.7/Yomi-Project.cer) |

Ghi chú phát hành: [RELEASE_NOTES_v0.0.7.md](Output/RELEASE_NOTES_v0.0.7.md) · Các bản trước: [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases) · Website: [Yomi-Website / Game Mod](https://yomihub-project.github.io/Yomi-Website/game-mod/)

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

| Tệp Release (`v0.0.7`) | Kích thước (bytes) | SHA-256 |
|---|---|---|
| `YomiGameModLauncher-0.0.7-Setup.exe` | 4.867.840 | `0944a07d107ef09ec4c62ba61adad666c51d33daa067f930c74eea86b7ac81a1` |
| `YomiGameModLauncher-0.0.7.appxbundle` | 7.556.619 | `bb8969c06d1551942115234c6a2bc400b8ff223fb88eb930a9067d33e392e63e` |
| `YomiGameModLauncher-0.0.7-Portable-x64.zip` | 2.491.590 | `e1c1ef24629b400250825d5f35174d5d7f4543fdcb56e9fd692ac2e0910f7265` |
| `YomiGameModLauncher-0.0.7-Portable-x86.zip` | 2.192.094 | `18de83eb578f061480f8094804cdca35d6893b38481652d6c4edfb53ee4b6593` |
| `YomiGameModLauncher-0.0.7-Portable-arm64.zip` | 2.405.267 | `d77195f0fb656f47995f4a1bd61940489d22135c1670fbd61254b9fc10bf3f4a` |
| `YomiGameModLauncher-0.0.7-x86_64.AppImage` | 3.324.408 | `e6e49681e98dfe7a99624d2f27ea291497ed08726dde9dcb9166898074aca08d` |
| `YomiGameModLauncher-0.0.7-Linux-x86_64.tar.gz` | 2.569.147 | `c916ddf76eb4c3e307a7d50f0074e90f61ee8b7ca4370aaea391ca30e5fa1511` |
| `Yomi-Project.cer` | 1.040 | `ad44f201f8b81b3cb970aa4a638858d6967d32749e035c0b60ba73ec0c1a5132` |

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

**Mới trong 0.0.7**
- 🎮 **FPS Unlocker Genshin native, không cần .NET** — bản C++ [xiaonian233/genshin-fps-unlock](https://github.com/xiaonian233/genshin-fps-unlock) (MIT) đi kèm và được ký số; gói SpectrumQT (.NET) vẫn chọn được — thiếu .NET thì báo lỗi và vẫn mở game bình thường.
- 🧰 **Công cụ Genshin** ngay trong app: thành tựu, tính nguyên liệu nhân vật/vũ khí, lịch bí cảnh theo máy chủ, bảng xếp hạng của riêng bạn, xác suất thánh di vật (dữ liệu tokafew420/genshin-impact-tools, MIT, cập nhật qua website).
- 🧑‍🎤 **Nhận diện nhân vật của mod** bằng bảng hash cộng đồng: cột *Nhân vật* + bộ lọc theo nhân vật.
- 🛠️ **Sửa mod 7.2** (7.2 Fix All Character Mods — SilentNightSound, GameBanana 16433, tác giả đã đồng ý): sửa hash qua 4.1 → 7.2 và remap khung xương, kết quả trùng từng byte với công cụ gốc; có xem trước, sao lưu, khôi phục.
- ✨ **ReShade** cho mọi game: phát hiện, bật/tắt, chọn/nhập preset. **Mẫu khởi chạy** theo game.
- 🔎 **Tìm mod**: khung chi tiết (ảnh, mô tả, giấy phép), **mod gợi ý**, tự lưu `source_url.txt` + ảnh preview vào thư mục mod (ý tưởng Arknights download tool, GameBanana 23016), CurseForge tải trực tiếp qua ForgeCDN.
- 🐞 Sửa: cột Nhân vật bị khuất, khung xem trước để lại bóng khi bật ReShade, giấy phép GameBanana hiện HTML, trạng thái FPS native, tên preset ReShade tiếng Việt bị hỏng. Chi tiết: [RELEASE_NOTES_v0.0.7.md](Output/RELEASE_NOTES_v0.0.7.md) · [TECHNICAL_UPDATE_NOTES.md](TECHNICAL_UPDATE_NOTES.md).

> Chỉ hỗ trợ mod hình ảnh/model (3Dmigoto, .pak, mod asset). Không tích hợp bot, macro tự động, đọc/ghi bộ nhớ game hay vượt anti-cheat. "Mod Menu" của Yomi chỉ chứa cài đặt skin; không tích hợp cheat hay cài đặt can thiệp gameplay. Dùng mod trong game online có thể vi phạm điều khoản của nhà phát hành — người dùng tự chịu trách nhiệm.

## 🏁 Getting Started <a name = "getting_started"></a>

### Prerequisites
- Windows 7 SP1 trở lên (x86/x64) hoặc Windows 10/11 ARM64. Trên Windows 7 cần bản cập nhật **KB3140245** để bật TLS 1.2 (tải gói từ GitHub).
- Build trên Windows (cách dùng cho bản 0.0.3–0.0.7): Visual Studio 2022 Build Tools (MSVC v143, gồm công cụ x86/x64/ARM64), Windows SDK 10.0.26100 (makeappx, signtool), NSIS 3.08+. Ký số cần `appx\cert\Yomi-Project.pfx` (không có trong repo; tự tạo chứng chỉ ký mã của bạn bằng `New-SelfSignedCertificate -Type CodeSigningCert`).
- Hoặc Linux/WSL: `mingw-w64` (GCC 13, runtime msvcrt), [`llvm-mingw`](https://github.com/mstorsjo/llvm-mingw) cho ARM64, `nsis`, Python 3.

### Installing
```bash
git clone https://github.com/YomiHub-Project/Yomi-Game-Mode
cd Yomi-Game-Mode
# Windows (khuyên dùng): build 3 kiến trúc + kiểm tra import Win7 + selftest + Setup/Portable/appxbundle
tools_src\BUILD_WIN_0.0.7.bat all        # log: build\BUILD_LOG_0.0.7.txt (build + ký số + selftest + đóng gói)
# Gói Linux (từ Portable x64): APPIMAGETOOL=/path/appimagetool tools_src/package_linux.sh 0.0.7
# Linux/WSL
./build.sh all && ./package.sh             # rồi chạy appx\BUILD_APPXBUNDLE.bat trên Windows
```
Cài `.appxbundle`: cài `Yomi-Project.cer` như mục *Nhà phát hành Yomi-Project* ở trên, sau đó mở file `.appxbundle`.

## 🔧 Running the tests <a name = "tests"></a>
```
YomiGameModLauncher.exe --selftest          # tự kiểm tra, kết quả trong Nhật ký ứng dụng
YomiGameModLauncher.exe --selftest --exit   # dùng cho CI (exit code = số lỗi)
```
Selftest 0.0.7 (x64 + x86: ALL PASSED) thêm 16 mục mới — sửa mod 7.2 (khớp công cụ gốc, chạy lại không sửa trùng, khôi phục), ReShade (UTF-8), nhận diện nhân vật bằng hash, CurseForge ForgeCDN, mod gợi ý, lưu trang mod, Công cụ Genshin (nguyên liệu, vũ khí, lịch bí cảnh, xếp hạng, thành tựu, thánh di vật), FPS native — bên cạnh các mục 0.0.6 (ModArchive, loại trừ, playlist, texture thay thế, điều khiển từ xa, sửa mod 4.1, NSFW toggle, gộp skin) và các mục cũ: 15 nguồn mod, kho extension, FOMOD, Skin Menu, sửa hash, dọn mod, nhận dạng tệp nén, GTA V; và: mod asset (bật/tắt/khôi phục, chặn zip-slip, xung đột), 11 game + 4 game asset, nguồn AyakaMods, huy hiệu/đổi icon, FPS HSR/HI3, chế độ Hunting, Wine path; Mod Menu đọc/ghi/khôi phục INI, phát hiện xung đột, toàn vẹn importer, tắt nguồn mod, NSFW mặc định tắt, lỗi giải nén tiếng Việt, so sánh phiên bản, 7 game, thư mục importer tách biệt, ghi đường dẫn Unicode, i18n, extension (liệt kê / tắt / bật), giải nén .7z tên Unicode, nhận dạng archive, thư mục lưu trữ, tạo đủ các trang + Nhật ký + Dự án GitHub. Kết quả kiểm thử thủ công đầy đủ (ảnh + video) được ghi trong [TECHNICAL_UPDATE_NOTES.md](TECHNICAL_UPDATE_NOTES.md).

## 🎈 Usage <a name="usage"></a>
1. Chọn game ở thanh bên trái. *(Game mod asset — Blue Archive, PGR, Aether Gazer, Seven Deadly Sins: chọn exe → Nhập mod → tick để áp dụng; Khôi phục game gốc để trả về nguyên bản.)*
2. **Cài/Cập nhật Model Importer** (tải gói mới nhất từ GitHub).
   Muốn tìm mod: bấm **Tìm mod** (GameBanana / Nexus Mods…), chọn mod → **Tải & cài**.
3. **Tự dò game** hoặc **Chọn file game…** (ví dụ `GenshinImpact.exe`).
4. **Nhập mod (.zip/.7z/.rar)** / kéo‑thả, tick để bật/tắt, lưu **Preset**. Chọn mod → **Mod Menu (skin)** để đổi phím đổi skin / biến thể mặc định.
5. **Khởi chạy + Mod** (Windows sẽ hỏi quyền Administrator cho `YomiLoader64.exe`, giống XXMI Launcher). Trong game: **F10** (hoặc nút *Nạp lại mod*) để nạp lại mod, **Ctrl+Alt+PageDown/PageUp** đổi preset (bật trong *Cài đặt → Mod Menu*).

Dữ liệu: `%LOCALAPPDATA%\YomiGameModLauncher` (bản cài đặt) hoặc `Data\` cạnh file exe (bản Portable có `portable.txt`).

## 🚀 Deployment <a name = "deployment"></a>
Bản 0.0.7 được build trên Windows bằng MSVC 2022 `/MT` (không phụ thuộc runtime ngoài, chạy từ Windows 7), ký Authenticode SHA-256 + dấu thời gian DigiCert bằng chứng chỉ `CN=Yomi-Project` (exe, `unlockfps.exe`, Setup, Uninstall, MSIX), đóng gói NSIS và MSIX (Windows SDK), gói Linux (AppImage/tar.gz) bằng `tools_src/package_linux.sh`, rồi tải lên GitHub Releases. Chi tiết quy trình: `A.I Brain - Second Brain/03_build_release_xay_dung_ban_phat_hanh.md`.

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
- Claude (Anthropic) — điều phối, kiến trúc, lõi 0.0.7 (FPS native + build unlockfps, nhận diện nhân vật bằng hash, dữ liệu/tính toán Công cụ Genshin, ReShade, sửa mod 7.2, tìm mod chi tiết/gợi ý/lưu trang mod, CurseForge ForgeCDN, selftest), build, đóng gói, kiểm thử có video, phát hành
- ChatGPT Codex — 0.0.7: giao diện Công cụ Genshin, cột/bộ lọc nhân vật, ReShade, Sửa mod 7.2, khung chi tiết mod, lựa chọn FPS; rà soát yêu cầu (phát hiện lỗi chú thích `\` trong core.h)
- Google Gemini — 0.0.7: nháp nội dung trang tải về/hướng dẫn trên website (đã soát lại)

## 🎉 Acknowledgements <a name = "acknowledgement"></a>
Công cụ cộng đồng GameBanana (tích hợp với sự đồng ý của tác giả): 7.2 Fix All Character Mods — SilentNightSound; Arknights download tool — zzninj4; 4.1 Fix All Character Mods — SilentNightSound, LeoMods; Toggle merge with correct transparency — golanah921; NSFW ON/OFF Toggle — Freyzer; 3DMigoto GIMI Launcher+ — KawaiiBiscuit; QuickModStarter — reynal.ivan; Run 3dmigoto and Genshin in one click — usio0; ORFix Repair — Flying Edelweiss; ORFix Applier for Complex Toggle Mods, Face Fix — Sanddino; GI 5.7 3DMigoto Fix — ZaRe4p3r; Add_Skin — beast_w11; In-Game Mod Manager — Nurarihyon; ARG Mod Manager — arccotx; Mod Manager Pro — CaffeineMod; FlairX Mod Manager — Jank8; EMMM — reynal.ivan; AddedPeds Generator & Importer — DeathOverload (gta5-mods.com). Chi tiết: [Yomi-Game-Mod-Fix/upstream](https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix/tree/main/upstream).

Tham khảo và gộp ý tưởng từ: TwintailTeam/TwintailLauncher, TwintailTeam/game-manifests, TwintailTeam/KeqingUnlock, StarBobis/MIMITools, StarBobis/MIMIBlender, Agent-0808/BA-Modding-Toolkit, SpectrumQT/XXMI-Launcher, SpectrumQT/XXMI-Installer, SpectrumQT/XXMI-Libs-Package, bo3b/3Dmigoto, wakka810/3dmigoto-arknights-endfield, SilentNightSound/GI-Model-Importer, leotorrez (GIMI/HIMI/ZZMI), SpectrumQT (SRMI/WWMI/EFMI), Nexus-Mods/NexusMods.App, SilvVF/HoyoModManagerGo (MIT — nền tảng các tính năng quản lý mod 0.0.6), nayuki/QR-Code-generator (MIT), dansmith65/Install-7zip, uyujkk/Integrated_Mod_Manager, jpbhatt21/integrated-mod-manager, traveling-lumine/genshin_mod_manager, Tian-W001/PeakyModManager_v3, aniyomiorg/aniyomi, kodjodevf/mangayomi, Seguaz/Nekoyomi, SpectrumQT/GI-FPS-Unlocker-Package, 34736384/genshin-fps-unlock, xiaonian233/genshin-fps-unlock (MIT, bản native đi kèm), tokafew420/genshin-impact-tools (MIT), CODER-T101/Genshin Impact Mod Manager, festivities/Blender-GenshinPBR, ACIIL/mihoyo-face-normal-mask, Rar/Zip Unpack Project (PeaZip, libarchive, mholt/archiver, ZipXtract, ratarmount), **ip7z/7zip** (7-Zip 26.06 — `7z\\7zz.exe` đi kèm, giấy phép LGPL, `7z\\License.txt`), Nexus-Mods/fomod-installer, Modrinth / Thunderstore / SpaceDock / ModWorkshop API, banana-org (GameBanana API), Nexus-Mods. Danh sách đầy đủ có trong app: *Cài đặt → Dự án GitHub đã sử dụng*.

Tên và logo các trò chơi thuộc về chủ sở hữu tương ứng (HoYoverse, Kuro Games, Hypergryph/Gryphline, Hotta Studio/Perfect World, Nexon/NAT Games, Netmarble, Yostar, Kuro/Kingnet, Rockstar Games). Dự án này không liên kết với các nhà phát hành.
