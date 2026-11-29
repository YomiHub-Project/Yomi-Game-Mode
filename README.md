<p align="center">
  <a href="https://github.com/YomiHub-Project/Yomi-Game-Mode" rel="noopener">
 <img width=200px height=200px src="https://raw.githubusercontent.com/YomiHub-Project/Yomi-Logo/main/Yomi-Game%20Mode.png" alt="Yomi-Game Mod Launcher logo"></a>
</p>

<h3 align="center">Yomi-Game Mod Launcher</h3>

<div align="center">

  [![Status](https://img.shields.io/badge/status-active-success.svg)]()
  [![Version](https://img.shields.io/badge/version-0.0.6-7C5CFF.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.6)
  [![Publisher](https://img.shields.io/badge/publisher-Yomi--Project-7C5CFF.svg)]()
  [![Platform](https://img.shields.io/badge/Windows-7%20SP1%20→%2011%20%7C%20x86%20%7C%20x64%20%7C%20ARM64-0078D6.svg)]()
  [![Linux](https://img.shields.io/badge/Linux-Wine%20%7C%20Proton%20%7C%20AppImage-FCC624.svg)](docs/LINUX.md)
  [![GitHub Issues](https://img.shields.io/github/issues/YomiHub-Project/Yomi-Game-Mode.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/issues)
  [![GitHub Pull Requests](https://img.shields.io/github/issues-pr/YomiHub-Project/Yomi-Game-Mode.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/pulls)
  [![License](https://img.shields.io/badge/license-GPL--3.0-blue.svg)](/LICENSE)

</div>

---

<p align="center"> Trình khởi chạy & quản lý mod <b>native</b> (C++17 / Win32 thuần) cho 12 game (mỗi game là một extension cài từ website): Genshin Impact, Honkai Impact 3rd, Honkai: Star Rail, Wuthering Waves, Zenless Zone Zero, Arknights: Endfield, Tower of Fantasy, Blue Archive, Punishing: Gray Raven, Aether Gazer, The Seven Deadly Sins và Grand Theft Auto V — một ứng dụng nhỏ (~1,8 MB + 7-Zip đi kèm), không cần .NET/Python/Electron, chạy từ Windows 7 đến Windows 11 và trên Linux qua Wine/Proton.
    <br>
 <i>A tiny native mod launcher & manager for 3Dmigoto-based model importers (GIMI · HIMI · SRMI · WWMI · ZZMI · EFMI · 3Dmigoto) and skin/asset mods, with installable extensions.</i>
</p>

## ⬇️ Tải về / Download (v0.0.6)

| Bản | Hệ điều hành | Dung lượng | Tải về |
|---|---|---|---|
| **Bộ cài .exe** (x86 + x64 + ARM64 trong một file, tự chọn đúng kiến trúc, đã ký số *Yomi-Project*, kèm 7-Zip) | Windows 7 SP1 → 11 | 4.573.592 bytes (~4,36 MiB) | [YomiGameModLauncher-0.0.6-Setup.exe](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.6/YomiGameModLauncher-0.0.6-Setup.exe) |
| **Gói MSIX .appxbundle** (x86 + x64 + ARM64, đã ký) | Windows 10 1809+ / 11 | 6.807.162 bytes (~6,49 MiB) | [YomiGameModLauncher-0.0.6.appxbundle](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.6/YomiGameModLauncher-0.0.6.appxbundle) |
| **Portable x64** (không cần cài) | Windows 7 SP1+ 64-bit | 2.241.772 bytes (~2,14 MiB) | [YomiGameModLauncher-0.0.6-Portable-x64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.6/YomiGameModLauncher-0.0.6-Portable-x64.zip) |
| **Portable x86** | Windows 7 SP1+ 32-bit | 1.957.552 bytes (~1,87 MiB) | [YomiGameModLauncher-0.0.6-Portable-x86.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.6/YomiGameModLauncher-0.0.6-Portable-x86.zip) |
| **Portable ARM64** | Windows 10/11 ARM | 2.155.328 bytes (~2,06 MiB) | [YomiGameModLauncher-0.0.6-Portable-arm64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.6/YomiGameModLauncher-0.0.6-Portable-arm64.zip) |
| **Linux AppImage** (chạy qua Wine/Proton, không cần cài) | Linux x86_64 + Wine ≥ 8 / Proton | 3.090.936 bytes (~2,95 MiB) | [YomiGameModLauncher-0.0.6-x86_64.AppImage](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.6/YomiGameModLauncher-0.0.6-x86_64.AppImage) |
| **Linux tar.gz** (`install.sh` → menu ứng dụng) | Linux x86_64 + Wine ≥ 8 / Proton | 2.316.176 bytes (~2,21 MiB) | [YomiGameModLauncher-0.0.6-Linux-x86_64.tar.gz](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.6/YomiGameModLauncher-0.0.6-Linux-x86_64.tar.gz) |
| **Chứng chỉ nhà phát hành** `CN=Yomi-Project` | mọi bản Windows | 1.040 bytes (~1 KiB) | [Yomi-Project.cer](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.6/Yomi-Project.cer) |

Ghi chú phát hành: [RELEASE_NOTES_v0.0.6.md](Output/RELEASE_NOTES_v0.0.6.md) · Các bản trước: [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases) · Website: [Yomi-Website / Game Mod](https://yomihub-project.github.io/Yomi-Website/game-mod/)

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

| Tệp Release (`v0.0.6`) | Kích thước (bytes) | SHA-256 |
|---|---|---|
| `YomiGameModLauncher-0.0.6-Setup.exe` | 4.573.592 | `ebbdf290782b748fdace95d4853ed72d14714a14ae65817030f465b2f85aef70` |
| `YomiGameModLauncher-0.0.6.appxbundle` | 6.807.162 | `fe1ba9fca2a32dc0ba0680a818255ecb6324ae3cd8e094907c6fff45f319f8fc` |
| `YomiGameModLauncher-0.0.6-Portable-x64.zip` | 2.241.772 | `1488f00d136ad68b0271cc88d2a47aa54a8f535e3fd9a37d1655e5267b2def1e` |
| `YomiGameModLauncher-0.0.6-Portable-x86.zip` | 1.957.552 | `4121f1ebe0c8f97d702f5439135af4ccf0b56b60049714eac0ff6c0de1ba2bc4` |
| `YomiGameModLauncher-0.0.6-Portable-arm64.zip` | 2.155.328 | `f640d8b2a249af52e276552e6f6fb97ed2a7e72cba324b8f009f777c426c1ada` |
| `YomiGameModLauncher-0.0.6-x86_64.AppImage` | 3.090.936 | `a6578449c5765abc75c829aa6107488ee9ba215d75f59bf6d412af6dca6356f2` |
| `YomiGameModLauncher-0.0.6-Linux-x86_64.tar.gz` | 2.316.176 | `71055e0cae5e8af20fca4c8ec787086bf834add3c4ed62490b2e9c1b95363011` |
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

**Mới trong 0.0.6**
- 🗜️ **Quản lý mod kiểu HoyoModManagerGo** (SilvVF, MIT): **tiết kiệm dung lượng** (mod tắt được nén vào `ModArchive`, bật lại tự giải nén), **loại trừ** mod khỏi thao tác hàng loạt, **playlist** chia sẻ được (`.yomiplaylist.json`, báo mod thiếu kèm link GameBanana), **texture thay thế** (`Alt*`/`Texture*`/`Variant*`), nút **Làm mới / Làm mới cục bộ**.
- 📱 **Điều khiển mod từ điện thoại**: máy chủ nhỏ trong ứng dụng (mặc định tắt, có mã truy cập) — quét **mã QR** trong *Cài đặt → Quản lý mod* để bật/tắt mod, nạp playlist, gửi F10 từ trình duyệt điện thoại cùng Wi-Fi.
- 🛠️ **6 công cụ GameBanana mới** (tác giả đã đồng ý): sửa mod 4.1 (199 hash nhân vật — SilentNightSound, LeoMods), gộp skin giữ độ trong suốt (golanah921), NSFW ON/OFF cho skin gộp (Freyzer), **ứng dụng chạy kèm game** (KawaiiBiscuit, reynal.ivan), **lối tắt không UAC** qua Task Scheduler (usio0); bảng hash cộng đồng cho *Sửa skin sau cập nhật game*.
- 🎨 **Thanh Tải xuống bo tròn 4 góc** cho mọi lượt tải (tên tệp, %, tốc độ, thời gian còn lại, hàng chờ, nút ✕ Huỷ) và **mọi thanh tiến trình đều bo tròn**; **Cài đặt thu gọn** theo nhóm.
- ⚠️ **Cảnh báo khi game đang chạy**: Đóng game rồi chạy lại / Chỉ nạp lại mod (F10) / Huỷ; mod chỉ có ảnh hiện **"Không có INI"**; **nhận diện lại nguồn GameBanana** cho mod cũ; **Cập nhật 7-Zip** ngay trong *Cài đặt → Giới thiệu*.
- 🐞 Sửa: *Đổi thư mục lưu trữ* bỏ sót mod asset và `Tools`; playlist báo nhầm mod bị loại trừ là "thiếu"; mod vừa giải nén cần quét lại; ứng dụng chạy kèm không được đóng khi khởi chạy game lần 2. Chi tiết: [RELEASE_NOTES_v0.0.6.md](Output/RELEASE_NOTES_v0.0.6.md) · [TECHNICAL_UPDATE_NOTES.md](TECHNICAL_UPDATE_NOTES.md).

> Chỉ hỗ trợ mod hình ảnh/model (3Dmigoto, .pak, mod asset). Không tích hợp bot, macro tự động, đọc/ghi bộ nhớ game hay vượt anti-cheat. "Mod Menu" của Yomi chỉ chứa cài đặt skin; không tích hợp cheat hay cài đặt can thiệp gameplay. Dùng mod trong game online có thể vi phạm điều khoản của nhà phát hành — người dùng tự chịu trách nhiệm.

## 🏁 Getting Started <a name = "getting_started"></a>

### Prerequisites
- Windows 7 SP1 trở lên (x86/x64) hoặc Windows 10/11 ARM64. Trên Windows 7 cần bản cập nhật **KB3140245** để bật TLS 1.2 (tải gói từ GitHub).
- Build trên Windows (cách dùng cho bản 0.0.3–0.0.6): Visual Studio 2022 Build Tools (MSVC v143, gồm công cụ x86/x64/ARM64), Windows SDK 10.0.26100 (makeappx, signtool), NSIS 3.08+. Ký số cần `appx\cert\Yomi-Project.pfx` (không có trong repo; tự tạo chứng chỉ ký mã của bạn bằng `New-SelfSignedCertificate -Type CodeSigningCert`).
- Hoặc Linux/WSL: `mingw-w64` (GCC 13, runtime msvcrt), [`llvm-mingw`](https://github.com/mstorsjo/llvm-mingw) cho ARM64, `nsis`, Python 3.

### Installing
```bash
git clone https://github.com/YomiHub-Project/Yomi-Game-Mode
cd Yomi-Game-Mode
# Windows (khuyên dùng): build 3 kiến trúc + kiểm tra import Win7 + selftest + Setup/Portable/appxbundle
tools_src\BUILD_WIN_0.0.6.bat all        # log: build\BUILD_LOG_0.0.6.txt (build + ký số + selftest + đóng gói)
# Gói Linux (từ Portable x64): APPIMAGETOOL=/path/appimagetool tools_src/package_linux.sh 0.0.6
# Linux/WSL
./build.sh all && ./package.sh             # rồi chạy appx\BUILD_APPXBUNDLE.bat trên Windows
```
Cài `.appxbundle`: cài `Yomi-Project.cer` như mục *Nhà phát hành Yomi-Project* ở trên, sau đó mở file `.appxbundle`.

## 🔧 Running the tests <a name = "tests"></a>
```
YomiGameModLauncher.exe --selftest          # tự kiểm tra, kết quả trong Nhật ký ứng dụng
YomiGameModLauncher.exe --selftest --exit   # dùng cho CI (exit code = số lỗi)
```
Selftest 0.0.6 (x64 + x86: ALL PASSED) thêm 18 mục mới — nén/giải nén mod (ModArchive), loại trừ, playlist (lưu/nạp/xuất/nhập), texture thay thế, máy chủ điều khiển từ xa (mã truy cập, web app, dừng), sửa mod 4.1, NSFW toggle, gộp skin giữ trong suốt — bên cạnh các mục cũ: 15 nguồn mod, kho extension, FOMOD, Skin Menu, sửa hash, dọn mod, nhận dạng tệp nén, GTA V; và: mod asset (bật/tắt/khôi phục, chặn zip-slip, xung đột), 11 game + 4 game asset, nguồn AyakaMods, huy hiệu/đổi icon, FPS HSR/HI3, chế độ Hunting, Wine path; Mod Menu đọc/ghi/khôi phục INI, phát hiện xung đột, toàn vẹn importer, tắt nguồn mod, NSFW mặc định tắt, lỗi giải nén tiếng Việt, so sánh phiên bản, 7 game, thư mục importer tách biệt, ghi đường dẫn Unicode, i18n, extension (liệt kê / tắt / bật), giải nén .7z tên Unicode, nhận dạng archive, thư mục lưu trữ, tạo đủ các trang + Nhật ký + Dự án GitHub. Kết quả kiểm thử thủ công đầy đủ (ảnh + video) được ghi trong [TECHNICAL_UPDATE_NOTES.md](TECHNICAL_UPDATE_NOTES.md).

## 🎈 Usage <a name="usage"></a>
1. Chọn game ở thanh bên trái. *(Game mod asset — Blue Archive, PGR, Aether Gazer, Seven Deadly Sins: chọn exe → Nhập mod → tick để áp dụng; Khôi phục game gốc để trả về nguyên bản.)*
2. **Cài/Cập nhật Model Importer** (tải gói mới nhất từ GitHub).
   Muốn tìm mod: bấm **Tìm mod** (GameBanana / Nexus Mods…), chọn mod → **Tải & cài**.
3. **Tự dò game** hoặc **Chọn file game…** (ví dụ `GenshinImpact.exe`).
4. **Nhập mod (.zip/.7z/.rar)** / kéo‑thả, tick để bật/tắt, lưu **Preset**. Chọn mod → **Mod Menu (skin)** để đổi phím đổi skin / biến thể mặc định.
5. **Khởi chạy + Mod** (Windows sẽ hỏi quyền Administrator cho `YomiLoader64.exe`, giống XXMI Launcher). Trong game: **F10** (hoặc nút *Nạp lại mod*) để nạp lại mod, **Ctrl+Alt+PageDown/PageUp** đổi preset (bật trong *Cài đặt → Mod Menu*).

Dữ liệu: `%LOCALAPPDATA%\YomiGameModLauncher` (bản cài đặt) hoặc `Data\` cạnh file exe (bản Portable có `portable.txt`).

## 🚀 Deployment <a name = "deployment"></a>
Bản 0.0.6 được build trên Windows bằng MSVC 2022 `/MT` (không phụ thuộc runtime ngoài, chạy từ Windows 7), ký Authenticode SHA-256 + dấu thời gian DigiCert bằng chứng chỉ `CN=Yomi-Project` (exe, Setup, Uninstall, MSIX), đóng gói NSIS và MSIX (Windows SDK), gói Linux (AppImage/tar.gz) bằng `tools_src/package_linux.sh`, rồi tải lên GitHub Releases. Chi tiết quy trình: `A.I Brain - Second Brain/03_build_release_xay_dung_ban_phat_hanh.md`.

## ⛏️ Built Using <a name = "built_using"></a>
- C++17 + Win32 API, GDI+, WinHTTP, Common Controls 6
- [miniz](https://github.com/richgel999/miniz) — giải nén zip · [LZMA SDK](https://www.7-zip.org/sdk.html) — giải nén .7z · [7-Zip 26.06](https://github.com/ip7z/7zip) — `7z\7zz.exe` đi kèm
- [Yomi-Game-Mod-Fix](https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix) — công cụ sửa mod (`src/gbtools.cpp`) · [LeoTools ORFix.ini](https://github.com/leotorrez/LeoTools) (MPL-2.0) — `tools\ORFix\`
- [QR Code generator](https://github.com/nayuki/QR-Code-generator) (Project Nayuki, MIT) — mã QR điều khiển từ điện thoại (`third_party/qrcodegen`)
- API: [GameBanana](https://gamebanana.com/) · [Nexus Mods](https://www.nexusmods.com/) · [CurseForge](https://www.curseforge.com/) · [ModDB](https://www.moddb.com/)
- [mingw-w64](https://www.mingw-w64.org/) · [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) · MSVC v143 — trình biên dịch
- [NSIS](https://nsis.sourceforge.io/) — bộ cài .exe · Windows SDK makeappx/signtool — MSIX + ký Authenticode · WIC — giải mã ảnh WebP

## ✍️ Authors <a name = "authors"></a>
- [YomiHub-Project](https://github.com/YomiHub-Project) — Ý tưởng, yêu cầu & kiểm duyệt
- Claude (Anthropic) — điều phối, kiến trúc, lõi 0.0.6 (`hmm.cpp`: tiết kiệm dung lượng, loại trừ, playlist, texture thay thế, điều khiển từ điện thoại, ứng dụng chạy kèm, lối tắt không UAC; `gbtools.cpp`: sửa mod 4.1, NSFW toggle, gộp giữ trong suốt; thanh Tải xuống / thanh tiến trình bo tròn; Cài đặt thu gọn; cập nhật 7-Zip), build, đóng gói, kiểm thử, phát hành
- ChatGPT Codex — 0.0.6: giao diện trang game (playlist, huy hiệu, menu chuột phải, ứng dụng chạy kèm, cảnh báo game đang chạy), nhận diện lại nguồn GameBanana, build MSVC
- Google Antigravity — 0.0.6: tải mã nguồn 6 công cụ GameBanana, khung thanh Tải xuống, `main`/`mods`/`packages` (trước khi hết hạn mức)

## 🎉 Acknowledgements <a name = "acknowledgement"></a>
Công cụ cộng đồng GameBanana (tích hợp với sự đồng ý của tác giả): 4.1 Fix All Character Mods — SilentNightSound, LeoMods; Toggle merge with correct transparency — golanah921; NSFW ON/OFF Toggle — Freyzer; 3DMigoto GIMI Launcher+ — KawaiiBiscuit; QuickModStarter — reynal.ivan; Run 3dmigoto and Genshin in one click — usio0; ORFix Repair — Flying Edelweiss; ORFix Applier for Complex Toggle Mods, Face Fix — Sanddino; GI 5.7 3DMigoto Fix — ZaRe4p3r; Add_Skin — beast_w11; In-Game Mod Manager — Nurarihyon; ARG Mod Manager — arccotx; Mod Manager Pro — CaffeineMod; FlairX Mod Manager — Jank8; EMMM — reynal.ivan; AddedPeds Generator & Importer — DeathOverload (gta5-mods.com). Chi tiết: [Yomi-Game-Mod-Fix/upstream](https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix/tree/main/upstream).

Tham khảo và gộp ý tưởng từ: TwintailTeam/TwintailLauncher, TwintailTeam/game-manifests, TwintailTeam/KeqingUnlock, StarBobis/MIMITools, StarBobis/MIMIBlender, Agent-0808/BA-Modding-Toolkit, SpectrumQT/XXMI-Launcher, SpectrumQT/XXMI-Installer, SpectrumQT/XXMI-Libs-Package, bo3b/3Dmigoto, wakka810/3dmigoto-arknights-endfield, SilentNightSound/GI-Model-Importer, leotorrez (GIMI/HIMI/ZZMI), SpectrumQT (SRMI/WWMI/EFMI), Nexus-Mods/NexusMods.App, SilvVF/HoyoModManagerGo (MIT — nền tảng các tính năng quản lý mod 0.0.6), nayuki/QR-Code-generator (MIT), dansmith65/Install-7zip, uyujkk/Integrated_Mod_Manager, jpbhatt21/integrated-mod-manager, traveling-lumine/genshin_mod_manager, Tian-W001/PeakyModManager_v3, aniyomiorg/aniyomi, kodjodevf/mangayomi, Seguaz/Nekoyomi, SpectrumQT/GI-FPS-Unlocker-Package, 34736384/genshin-fps-unlock, Rar/Zip Unpack Project (PeaZip, libarchive, mholt/archiver, ZipXtract, ratarmount), **ip7z/7zip** (7-Zip 26.06 — `7z\\7zz.exe` đi kèm, giấy phép LGPL, `7z\\License.txt`), Nexus-Mods/fomod-installer, Modrinth / Thunderstore / SpaceDock / ModWorkshop API, banana-org (GameBanana API), Nexus-Mods. Danh sách đầy đủ có trong app: *Cài đặt → Dự án GitHub đã sử dụng*.

Tên và logo các trò chơi thuộc về chủ sở hữu tương ứng (HoYoverse, Kuro Games, Hypergryph/Gryphline, Hotta Studio/Perfect World, Nexon/NAT Games, Netmarble, Yostar, Kuro/Kingnet, Rockstar Games). Dự án này không liên kết với các nhà phát hành.
