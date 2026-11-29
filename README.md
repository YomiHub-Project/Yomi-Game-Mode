<p align="center">
  <a href="https://github.com/YomiHub-Project/Yomi-Game-Mode" rel="noopener">
 <img width=200px height=200px src="https://raw.githubusercontent.com/YomiHub-Project/Yomi-Logo/main/Yomi-Game%20Mode.png" alt="Yomi-Game Mod Launcher logo"></a>
</p>

<h3 align="center">Yomi-Game Mod Launcher</h3>

<div align="center">

  [![Status](https://img.shields.io/badge/status-active-success.svg)]()
  [![Version](https://img.shields.io/badge/version-0.0.5.1-7C5CFF.svg)](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.5.1)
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

## ⬇️ Tải về / Download (v0.0.5.1)

| Bản | Hệ điều hành | Dung lượng | Tải về |
|---|---|---|---|
| **Bộ cài .exe** (x86 + x64 + ARM64 trong một file, tự chọn đúng kiến trúc, đã ký số *Yomi-Project*, kèm 7-Zip) | Windows 7 SP1 → 11 | 4.240.496 bytes (~4,04 MiB) | [YomiGameModLauncher-0.0.5.1-Setup.exe](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.5.1/YomiGameModLauncher-0.0.5.1-Setup.exe) |
| **Gói MSIX .appxbundle** (x86 + x64 + ARM64, đã ký) | Windows 10 1809+ / 11 | 6.315.772 bytes (~6,02 MiB) | [YomiGameModLauncher-0.0.5.1.appxbundle](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.5.1/YomiGameModLauncher-0.0.5.1.appxbundle) |
| **Portable x64** (không cần cài) | Windows 7 SP1+ 64-bit | 2.062.836 bytes (~1,97 MiB) | [YomiGameModLauncher-0.0.5.1-Portable-x64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.5.1/YomiGameModLauncher-0.0.5.1-Portable-x64.zip) |
| **Portable x86** | Windows 7 SP1+ 32-bit | 1.824.353 bytes (~1,74 MiB) | [YomiGameModLauncher-0.0.5.1-Portable-x86.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.5.1/YomiGameModLauncher-0.0.5.1-Portable-x86.zip) |
| **Portable ARM64** | Windows 10/11 ARM | 1.984.502 bytes (~1,89 MiB) | [YomiGameModLauncher-0.0.5.1-Portable-arm64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.5.1/YomiGameModLauncher-0.0.5.1-Portable-arm64.zip) |
| **Linux AppImage** (chạy qua Wine/Proton, không cần cài) | Linux x86_64 + Wine ≥ 8 / Proton | 2.923.000 bytes (~2,79 MiB) | [YomiGameModLauncher-0.0.5.1-x86_64.AppImage](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.5.1/YomiGameModLauncher-0.0.5.1-x86_64.AppImage) |
| **Linux tar.gz** (`install.sh` → menu ứng dụng) | Linux x86_64 + Wine ≥ 8 / Proton | 2.138.869 bytes (~2,04 MiB) | [YomiGameModLauncher-0.0.5.1-Linux-x86_64.tar.gz](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.5.1/YomiGameModLauncher-0.0.5.1-Linux-x86_64.tar.gz) |
| **Chứng chỉ nhà phát hành** `CN=Yomi-Project` | mọi bản Windows | 1.040 bytes (~1 KiB) | [Yomi-Project.cer](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.5.1/Yomi-Project.cer) |

Ghi chú phát hành: [RELEASE_NOTES_v0.0.5.1.md](Output/RELEASE_NOTES_v0.0.5.1.md) · [v0.0.5](Output/RELEASE_NOTES_v0.0.5.md) · Tất cả bản phát hành: [Releases](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases) · Website: [Yomi-Website / Game Mod](https://yomihub-project.github.io/Yomi-Website/game-mod/) · Bản trước: [v0.0.4](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.4) · [v0.0.3](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.3) · [v0.0.2](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.2) · [v0.0.1](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/tag/v0.0.1)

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

| Tệp Release (`v0.0.5.1`) | Kích thước (bytes) | SHA-256 |
|---|---|---|
| `YomiGameModLauncher-0.0.5.1-Setup.exe` | 4.240.496 | `c076a31a1ad31611f55944867d97c92d4ba6b1e95b1bb3b792ef61a4f0598811` |
| `YomiGameModLauncher-0.0.5.1.appxbundle` | 6.315.772 | `cf52ebe0eccefd12a162e94318584c125ef2010ed84758620c96015488733d1f` |
| `YomiGameModLauncher-0.0.5.1-Portable-x64.zip` | 2.062.836 | `30a061c4639f0c2deb5e5223981f2f4ff26b0edc965bd64890f1b68f3ceb5896` |
| `YomiGameModLauncher-0.0.5.1-Portable-x86.zip` | 1.824.353 | `f4139ad1b5c8d43f65ecab632b55d894ca8cf3afa22809229fdd858fd1e6498f` |
| `YomiGameModLauncher-0.0.5.1-Portable-arm64.zip` | 1.984.502 | `e9caf01e312387eca5badf3c30c0fc07a4102cf38b11be6541238766e2c84059` |
| `YomiGameModLauncher-0.0.5.1-x86_64.AppImage` | 2.923.000 | `6767dd7f3351e84b6c6650f905562b4a797cae8f3baf353ba8206f37ff86e046` |
| `YomiGameModLauncher-0.0.5.1-Linux-x86_64.tar.gz` | 2.138.869 | `0e0266c3a09e96810d90fa76ccd168d20279d8eec921b81e7c8b67efa7789620` |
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

**Mới trong 0.0.5.1**
- 🛠️ **Công cụ sửa mod** (trang game 3Dmigoto → chọn mod): ORFix/NNFix, ORFix cho mod nhiều toggle, Face Fix, sửa mod 5.7 + hoàn tác, gộp skin — 5 công cụ GameBanana viết lại bằng C++ (được tác giả cho phép), xem trước → áp dụng → khôi phục; cài/cập nhật ORFix.ini (LeoTools, MPL-2.0). Mã nguồn: [Yomi-Game-Mod-Fix](https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix).
- 📦 Quản lý mod: chọn nhiều + bật/tắt/xoá hàng loạt, **Chỉ bật mod này**, **kiểm tra cập nhật mod GameBanana / Cập nhật tất cả**; *Cài đặt → Công cụ cộng đồng* (10 công cụ, tải bản gốc theo yêu cầu).
- 🚗 GTA V: **Danh sách skin cho Simple Trainer** (AddedPeds Generator & Importer — DeathOverload).

**Mới trong 0.0.5**
- 🧩 **Extension không còn nhúng sẵn**: ứng dụng quét kho extension trên website [Yomi-Website / game-mod](https://yomihub-project.github.io/Yomi-Website/game-mod/) (`extensions.json`); *Cài đặt → Extension → Thêm Repo Extension* nhận link website hoặc repo GitHub; logo từng game; tự cập nhật extension; lần đầu chạy có màn hình *Mở Kho Extension / Cài tất cả*.
- 🚗 **Grand Theft Auto V** ([extension](https://github.com/YomiHub-Project/Grand-Theft-Auto-V-Mod-Tool-Yomi)): mod hình ảnh/skin ở chế độ chơi đơn — thay tệp có sao lưu, **Skin Menu** đổi biến thể, trình cài **FOMOD** (Nexus), kiểm tra Script Hook V, khởi chạy `-scOfflineOnly`. Không trainer / mod menu online.
- 🔎 **Tìm mod trên 15 website** (thêm Modrinth, Thunderstore, Steam Workshop, GTA5-Mods, Mod The Sims, Planet Minecraft, Flightsim.to, SpaceDock, ModWorkshop, RuneForge), đổi game ngay trong trang tìm, chỉ hiện nguồn phù hợp với game.
- 🎨 **Skin Menu** cho game mod asset; **Sửa skin sau cập nhật game** (đổi hash theo bảng .csv/extension); **Dọn & kiểm tra mod**.
- 📦 **7-Zip đi kèm** ([ip7z/7zip](https://github.com/ip7z/7zip) 26.06, `7z\7zz.exe`): giải nén rar/rar5, tệp chia phần (.001, .part1.rar), zipx, tar/gz/xz/bz2/zst, cab, iso, wim… không cần cài thêm; nhận dạng định dạng theo nội dung tệp, giải nén lồng.
- ⚡ **FPS Unlocker** (Genshin, HSR, HI3) gom hết vào *Cài đặt → FPS Unlocker*.
- 🔘 Ô nhập / ô chọn **bo tròn 4 góc**; bảng *Dự án GitHub đã sử dụng* có trạng thái từng repo (✔ tích hợp / ◐ tham khảo / ✖ không tích hợp + lý do).
- 📘 [Hướng dẫn tạo Extension](docs/EXTENSION_GUIDE.md) có thêm kho website, ví dụ GTA V, **các công cụ mod tích hợp và cách extension kết nối** — bản HTML lưu sẵn trong ứng dụng.

**Mới trong 0.0.4**
- 🎮 **4 game mới** (extension riêng): Blue Archive, Punishing: Gray Raven, Aether Gazer, The Seven Deadly Sins — **mod skin/asset** (thay tệp tài nguyên, tự sao lưu & khôi phục, chặn xung đột, *Áp dụng lại* sau khi game cập nhật, *Khôi phục game gốc*). Repo: [Blue Archive](https://github.com/YomiHub-Project/Blue-Archive-Mod-Tool-Yomi) · [PGR](https://github.com/YomiHub-Project/Punishing-Gray-Raven-Mod-Tool-Yomi) · [Aether Gazer](https://github.com/YomiHub-Project/Aether-Gazer-Mod-Tool-Yomi) · [Seven Deadly Sins](https://github.com/YomiHub-Project/The-Seven-Deadly-Sins-Mod-Tool-Yomi).
- 🐧 **Linux** qua Wine/Proton: AppImage + tar.gz, tự chọn Proton/umu/Wine, `--steam-appid` dùng prefix của game, dò thư viện Steam Linux (native/Flatpak/Snap).
- 🔎 Nguồn tìm mod **AyakaMods** (chỉ hiện khi bật NSFW 18+); GameBanana tìm toàn site khi game chưa có mã.
- ⚡ **FPS cho Honkai: Star Rail / Honkai Impact 3rd** (theo TwintailTeam/KeqingUnlock — sửa cài đặt đồ hoạ của chính game, không ghi bộ nhớ), tự áp dụng khi khởi chạy.
- 🛠️ **Công cụ tạo mod (MIMITools/MIMIBlender)**: bật/tắt chế độ Hunting của 3Dmigoto, mở FrameAnalysis, tài liệu MMT.
- 🏷️ **Huy hiệu chữ** cho game chưa có icon + **Đổi icon** tuỳ chọn; thanh bên cuộn được khi có nhiều game.
- 📘 [Hướng dẫn tạo Extension](docs/EXTENSION_GUIDE.md); dữ liệu exe chuẩn từ TwintailTeam/game-manifests.

**Mới trong 0.0.3**
- 🎛️ **Mod Menu (skin)** — chỉ cài đặt skin, không can thiệp gameplay: xem các phím đổi skin/biến thể trong INI của mod, **đổi phím** (nhấn phím để gán), chọn **biến thể mặc định**, khôi phục bản gốc (tự sao lưu `.yomi.bak`).
- 🛠️ **Công cụ sửa mod** (0.0.5.1) — ORFix/NNFix (da xanh/vàng, phản chiếu, viền), ORFix cho mod nhiều toggle (chọn section), Face Fix, sửa mod 5.7 + hoàn tác (nhận cả mod sửa bằng 57fix gốc), gộp skin vào một `.ini` có phím đổi; luôn xem trước, sao lưu theo lô `_yomi_fix_backup\`, khôi phục từng bước; cài/cập nhật ORFix.ini.
- 📦 **Quản lý mod hàng loạt** (0.0.5.1) — chọn nhiều (Ctrl/Shift) để bật/tắt/xoá, **Chỉ bật mod này**, **kiểm tra cập nhật mod GameBanana / Cập nhật tất cả**; *Cài đặt → Công cụ cộng đồng*.
- 🔁 **Nạp lại mod (F10)** khi game đang chạy + tự nạp lại sau khi bật/tắt mod; **phím nóng đổi preset** Ctrl+Alt+PageDown / PageUp ngay trong game.
- ⚠️ **Phát hiện xung đột mod** (2 mod cùng ghi đè một hash) và **kiểm tra toàn vẹn importer** + sửa 1 chạm.
- 🌐 **Bật/tắt từng nguồn mod** (GameBanana, Nexus Mods, ModDB, CurseForge) và **bật/tắt nội dung NSFW (18+)** — mặc định tắt, cần xác nhận đủ 18 tuổi.
- 🖼️ Sửa ảnh thu nhỏ Nexus Mods bị trống (hỗ trợ WebP qua WIC); thông báo lỗi giải nén bằng tiếng Việt.
- 🛡️ Nhà phát hành **Yomi-Project**: mọi exe, bộ cài và gói MSIX đều được ký số; YomiLoader64 nhẹ hơn 59 % (313 KB → 130 KB).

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

> Chỉ hỗ trợ mod hình ảnh/model (3Dmigoto, .pak, mod asset). Không tích hợp bot, macro tự động, đọc/ghi bộ nhớ game hay vượt anti-cheat. "Mod Menu" của Yomi chỉ chứa cài đặt skin; không tích hợp cheat hay cài đặt can thiệp gameplay. Dùng mod trong game online có thể vi phạm điều khoản của nhà phát hành — người dùng tự chịu trách nhiệm.

## 🏁 Getting Started <a name = "getting_started"></a>

### Prerequisites
- Windows 7 SP1 trở lên (x86/x64) hoặc Windows 10/11 ARM64. Trên Windows 7 cần bản cập nhật **KB3140245** để bật TLS 1.2 (tải gói từ GitHub).
- Build trên Windows (cách dùng cho bản 0.0.3–0.0.5.1): Visual Studio 2022 Build Tools (MSVC v143, gồm công cụ x86/x64/ARM64), Windows SDK 10.0.26100 (makeappx, signtool), NSIS 3.08+. Ký số cần `appx\cert\Yomi-Project.pfx` (không có trong repo; tự tạo chứng chỉ ký mã của bạn bằng `New-SelfSignedCertificate -Type CodeSigningCert`).
- Hoặc Linux/WSL: `mingw-w64` (GCC 13, runtime msvcrt), [`llvm-mingw`](https://github.com/mstorsjo/llvm-mingw) cho ARM64, `nsis`, Python 3.

### Installing
```bash
git clone https://github.com/YomiHub-Project/Yomi-Game-Mode
cd Yomi-Game-Mode
# Windows (khuyên dùng): build 3 kiến trúc + kiểm tra import Win7 + selftest + Setup/Portable/appxbundle
tools_src\BUILD_WIN_0.0.5.1.bat all      # log: build\BUILD_LOG_0.0.5.1.txt (build + ký số + selftest + đóng gói)
# Gói Linux (từ Portable x64): APPIMAGETOOL=/path/appimagetool tools_src/package_linux.sh 0.0.5.1
# Linux/WSL
./build.sh all && ./package.sh             # rồi chạy appx\BUILD_APPXBUNDLE.bat trên Windows
```
Cài `.appxbundle`: cài `Yomi-Project.cer` như mục *Nhà phát hành Yomi-Project* ở trên, sau đó mở file `.appxbundle`.

## 🔧 Running the tests <a name = "tests"></a>
```
YomiGameModLauncher.exe --selftest          # tự kiểm tra, kết quả trong Nhật ký ứng dụng
YomiGameModLauncher.exe --selftest --exit   # dùng cho CI (exit code = số lỗi)
```
Selftest (74 mục/kiến trúc, 0.0.5.1 — thêm 12 mục công cụ sửa mod + 2 mục AddedPeds) kiểm tra thêm: 15 nguồn mod, kho extension, FOMOD, Skin Menu, sửa hash, dọn mod, nhận dạng tệp nén, GTA V; và: mod asset (bật/tắt/khôi phục, chặn zip-slip, xung đột), 11 game + 4 game asset, nguồn AyakaMods, huy hiệu/đổi icon, FPS HSR/HI3, chế độ Hunting, Wine path; Mod Menu đọc/ghi/khôi phục INI, phát hiện xung đột, toàn vẹn importer, tắt nguồn mod, NSFW mặc định tắt, lỗi giải nén tiếng Việt, so sánh phiên bản, 7 game, thư mục importer tách biệt, ghi đường dẫn Unicode, i18n, extension (liệt kê / tắt / bật), giải nén .7z tên Unicode, nhận dạng archive, thư mục lưu trữ, tạo đủ các trang + Nhật ký + Dự án GitHub. Kết quả kiểm thử thủ công đầy đủ (ảnh + video) được ghi trong [TECHNICAL_UPDATE_NOTES.md](TECHNICAL_UPDATE_NOTES.md).

## 🎈 Usage <a name="usage"></a>
1. Chọn game ở thanh bên trái. *(Game mod asset — Blue Archive, PGR, Aether Gazer, Seven Deadly Sins: chọn exe → Nhập mod → tick để áp dụng; Khôi phục game gốc để trả về nguyên bản.)*
2. **Cài/Cập nhật Model Importer** (tải gói mới nhất từ GitHub).
   Muốn tìm mod: bấm **Tìm mod** (GameBanana / Nexus Mods…), chọn mod → **Tải & cài**.
3. **Tự dò game** hoặc **Chọn file game…** (ví dụ `GenshinImpact.exe`).
4. **Nhập mod (.zip/.7z/.rar)** / kéo‑thả, tick để bật/tắt, lưu **Preset**. Chọn mod → **Mod Menu (skin)** để đổi phím đổi skin / biến thể mặc định.
5. **Khởi chạy + Mod** (Windows sẽ hỏi quyền Administrator cho `YomiLoader64.exe`, giống XXMI Launcher). Trong game: **F10** (hoặc nút *Nạp lại mod*) để nạp lại mod, **Ctrl+Alt+PageDown/PageUp** đổi preset (bật trong *Cài đặt → Mod Menu*).

Dữ liệu: `%LOCALAPPDATA%\YomiGameModLauncher` (bản cài đặt) hoặc `Data\` cạnh file exe (bản Portable có `portable.txt`).

## 🚀 Deployment <a name = "deployment"></a>
Bản 0.0.5.1 được build trên Windows bằng MSVC 2022 `/MT` (không phụ thuộc runtime ngoài, chạy từ Windows 7), ký Authenticode SHA-256 + dấu thời gian DigiCert bằng chứng chỉ `CN=Yomi-Project` (exe, Setup, Uninstall, MSIX), đóng gói NSIS và MSIX (Windows SDK), gói Linux (AppImage/tar.gz) bằng `tools_src/package_linux.sh`, rồi tải lên GitHub Releases. Chi tiết quy trình: `A.I Brain - Second Brain/03_build_release_xay_dung_ban_phat_hanh.md`.

## ⛏️ Built Using <a name = "built_using"></a>
- C++17 + Win32 API, GDI+, WinHTTP, Common Controls 6
- [miniz](https://github.com/richgel999/miniz) — giải nén zip · [LZMA SDK](https://www.7-zip.org/sdk.html) — giải nén .7z · [7-Zip 26.06](https://github.com/ip7z/7zip) — `7z\7zz.exe` đi kèm
- [Yomi-Game-Mod-Fix](https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix) — công cụ sửa mod (`src/gbtools.cpp`) · [LeoTools ORFix.ini](https://github.com/leotorrez/LeoTools) (MPL-2.0) — `tools\ORFix\`
- API: [GameBanana](https://gamebanana.com/) · [Nexus Mods](https://www.nexusmods.com/) · [CurseForge](https://www.curseforge.com/) · [ModDB](https://www.moddb.com/)
- [mingw-w64](https://www.mingw-w64.org/) · [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) · MSVC v143 — trình biên dịch
- [NSIS](https://nsis.sourceforge.io/) — bộ cài .exe · Windows SDK makeappx/signtool — MSIX + ký Authenticode · WIC — giải mã ảnh WebP

## ✍️ Authors <a name = "authors"></a>
- [YomiHub-Project](https://github.com/YomiHub-Project) — Ý tưởng, yêu cầu & kiểm duyệt
- Claude (Anthropic) — kiến trúc, tích hợp, build, đóng gói, kiểm thử; 0.0.5.1: công cụ sửa mod GameBanana viết lại bằng C++ (gbtools.cpp, repo Yomi-Game-Mod-Fix), AddedPeds GTA V, gói Linux, kiểm thử thật Genshin 7.2; 0.0.5: kho extension website, giải nén (magic bytes, 7-Zip đi kèm), GTA V, logo extension, hướng dẫn tạo extension, 12 repo extension, gói Linux
- Google Antigravity — 0.0.5.1: tải 10 công cụ GameBanana, hộp thoại Công cụ sửa mod, quản lý mod hàng loạt / Chỉ bật mod này / cập nhật mod GameBanana, Công cụ cộng đồng, build & ký 0.0.5.1, tạo Release; 0.0.5: 15 nguồn tìm mod, bo tròn ô nhập, FOMOD, Skin Menu / sửa hash / dọn mod, Cài đặt (Kho Extension, FPS Unlocker), website Game Mod, build 7-Zip 26.06, build & ký 0.0.5; mod asset, AyakaMods, giao diện 0.0.4 (huy hiệu, đổi icon, Hunting, FPS HSR/HI3), build & ký 0.0.4; module quản lý mod, gói importer, loader, giao diện trang game, cài đặt, tìm mod, mod .pak; build, ký số & đóng gói Windows 0.0.2–0.0.3; Mod Menu skin, F10, xung đột mod, NSFW/nguồn mod (0.0.3)

## 🎉 Acknowledgements <a name = "acknowledgement"></a>
Công cụ cộng đồng GameBanana (tích hợp với sự đồng ý của tác giả, 0.0.5.1): ORFix Repair — Flying Edelweiss; ORFix Applier for Complex Toggle Mods, Face Fix — Sanddino; GI 5.7 3DMigoto Fix — ZaRe4p3r; Add_Skin — beast_w11; In-Game Mod Manager — Nurarihyon; ARG Mod Manager — arccotx; Mod Manager Pro — CaffeineMod; FlairX Mod Manager — Jank8; EMMM — reynal.ivan; AddedPeds Generator & Importer — DeathOverload (gta5-mods.com). Chi tiết: [Yomi-Game-Mod-Fix/upstream](https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix/tree/main/upstream).

Tham khảo và gộp ý tưởng từ: TwintailTeam/TwintailLauncher, TwintailTeam/game-manifests, TwintailTeam/KeqingUnlock, StarBobis/MIMITools, StarBobis/MIMIBlender, Agent-0808/BA-Modding-Toolkit, SpectrumQT/XXMI-Launcher, SpectrumQT/XXMI-Installer, SpectrumQT/XXMI-Libs-Package, bo3b/3Dmigoto, wakka810/3dmigoto-arknights-endfield, SilentNightSound/GI-Model-Importer, leotorrez (GIMI/HIMI/ZZMI), SpectrumQT (SRMI/WWMI/EFMI), Nexus-Mods/NexusMods.App, SilvVF/HoyoModManagerGo, uyujkk/Integrated_Mod_Manager, jpbhatt21/integrated-mod-manager, traveling-lumine/genshin_mod_manager, Tian-W001/PeakyModManager_v3, aniyomiorg/aniyomi, kodjodevf/mangayomi, Seguaz/Nekoyomi, SpectrumQT/GI-FPS-Unlocker-Package, 34736384/genshin-fps-unlock, Rar/Zip Unpack Project (PeaZip, libarchive, mholt/archiver, ZipXtract, ratarmount), **ip7z/7zip** (7-Zip 26.06 — `7z\\7zz.exe` đi kèm, giấy phép LGPL, `7z\\License.txt`), Nexus-Mods/fomod-installer, Modrinth / Thunderstore / SpaceDock / ModWorkshop API, banana-org (GameBanana API), Nexus-Mods. Danh sách đầy đủ có trong app: *Cài đặt → Dự án GitHub đã sử dụng*.

Tên và logo các trò chơi thuộc về chủ sở hữu tương ứng (HoYoverse, Kuro Games, Hypergryph/Gryphline, Hotta Studio/Perfect World, Nexon/NAT Games, Netmarble, Yostar, Kuro/Kingnet, Rockstar Games). Dự án này không liên kết với các nhà phát hành.
