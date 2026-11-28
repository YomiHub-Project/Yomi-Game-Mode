# Yomi-Game Mod Launcher v0.0.5 — 29/11/2026

Nhà phát hành: **Yomi-Project** (mọi exe, bộ cài, gói MSIX và `7zz.exe` đều ký `CN=Yomi-Project`).

## ✨ Tính năng mới so với 0.0.4
1. **Extension không còn nhúng sẵn — Kho Extension trên website.** Ứng dụng đọc kho `https://yomihub-project.github.io/Yomi-Website/game-mod/extensions.json`. *Cài đặt → Extension* có Kho Extension (logo, mô tả, phiên bản mới nhất), **Thêm Repo Extension** (link website hoặc repo GitHub), danh sách kho, tự cập nhật extension. Lần đầu chạy có màn hình *Mở Kho Extension / Cài tất cả extension chính thức*. Người nâng cấp từ 0.0.4 giữ nguyên các extension đã có; logo được tải bù tự động.
2. **Grand Theft Auto V** (extension `gta5`): mod hình ảnh/skin ở chế độ chơi đơn — thay tệp có sao lưu/khôi phục, **Skin Menu**, trình cài **FOMOD**, kiểm tra Script Hook V, khởi chạy `-scOfflineOnly`, cảnh báo không dùng mod trong GTA Online. Không có trainer hay mod menu online.
3. **Tìm mod trên 15 website** (sheet *Website Game Mod*): GameBanana, Nexus Mods, ModDB, CurseForge, AyakaMods (chỉ khi bật 18+), **Modrinth, Thunderstore, SpaceDock, ModWorkshop** (kết quả trong app), **Steam Workshop, GTA5-Mods, Mod The Sims, Planet Minecraft, Flightsim.to, RuneForge** (mở web). Chọn game ngay trong trang tìm; chỉ hiện nguồn phù hợp; 15 công tắc bật/tắt nguồn.
4. **Menu mod skin:** Skin Menu chọn biến thể cho game mod asset (Blue Archive, PGR, Aether Gazer, 7DS, GTA V); **Sửa skin sau cập nhật game** (đổi hash 3Dmigoto theo bảng của extension hoặc tệp .csv, có sao lưu); **Dọn & kiểm tra mod**.
5. **7-Zip đi kèm** ([ip7z/7zip](https://github.com/ip7z/7zip) 26.06 → `7z\7zz.exe`, chạy Windows 7+): giải nén rar/rar5, tệp chia phần (.001, .part1.rar), zipx, tar/gz/xz/bz2/zst, cab, iso, wim, lzh, arj… không cần cài thêm; nhận dạng định dạng theo nội dung tệp (zip đổi đuôi .rar vẫn mở được); giải nén lồng; báo rõ khi chọn nhầm phần sau của tệp chia nhỏ.
6. **FPS Unlocker** của Genshin Impact, Honkai: Star Rail và Honkai Impact 3rd nằm hết trong *Cài đặt → FPS Unlocker*.
7. **Ô nhập và ô chọn bo tròn 4 góc** (sáng/tối, mọi DPI).
8. **Hướng dẫn tạo Extension** mới: kho website, ví dụ GTA V, **danh sách công cụ mod tích hợp, cách hoạt động và cách extension kết nối** — có bản HTML trong ứng dụng (`docs\EXTENSION_GUIDE.html`).
9. **Dự án GitHub đã sử dụng**: đủ các repo trong sheet, có trạng thái ✔ tích hợp / ◐ tham khảo / ✖ không tích hợp + lý do.
10. **Website Game Mod** (Trang chủ · Tải về · Hướng dẫn · Quyền riêng tư) trong repo Yomi-Website.
11. Logo cho 12 extension (WuWa và ZZZ dùng ảnh mới, extension 1.0.3); README theo mẫu Standard cho 13 repo.

## 🐞 Lỗi đã sửa
- 0.0.4 ROADMAP #19: extension đang **tắt** nhưng có bản mới hiện "Có bản cập nhật" → nay hiện "Đã tắt · có bản mới".
- Extension vẫn được nhúng trong exe (trái yêu cầu) → bỏ hẳn.
- Ô nhập/ô chọn vuông (trái yêu cầu bo tròn).
- Nút *Hướng dẫn tạo Extension* chỉ mở GitHub → mở bản trong ứng dụng.
- Phát hiện khi kiểm thử 0.0.5: `tar.exe` không mở được tệp tên tiếng Việt; kho Extension trống khi mở lần đầu; bộ lọc/nhãn chỉ ghi zip/7z/rar; ModWorkshop lẫn mod game khác; chọn `.002` báo "không hỗ trợ"; FPS Genshin còn trên trang game; tên mod giữ đuôi `.tar`; logo không hiện sau khi nâng cấp từ 0.0.4 (theme tối) và thanh bên không tự vẽ lại; gói Linux thiếu thư mục con `7z\`/`docs\`.

## 📦 Tệp phát hành
| Tệp | Dành cho |
|---|---|
| `YomiGameModLauncher-0.0.5-Setup.exe` | Windows 7 SP1 → 11 (x86/x64/ARM64 trong một bộ cài) |
| `YomiGameModLauncher-0.0.5.appxbundle` | Windows 10 1809+ / 11 (cần cài `Yomi-Project.cer` trước) |
| `YomiGameModLauncher-0.0.5-Portable-x64.zip` / `-x86.zip` / `-arm64.zip` | Không cần cài |
| `YomiGameModLauncher-0.0.5-x86_64.AppImage`, `-Linux-x86_64.tar.gz` | Linux qua Wine/Proton |
| `Yomi-Project.cer` | Chứng chỉ nhà phát hành |

Dung lượng + SHA-256: xem README. Windows 7 không có bản ARM (Microsoft không phát hành) — dùng x86/x64.

## ⚠️ Lưu ý
- Chỉ mod hình ảnh/skin. Không cheat, không bot, không đọc/ghi bộ nhớ game. Dùng mod trong game online có thể vi phạm điều khoản — người dùng tự chịu rủi ro.
- `7z\7zz.exe` là chương trình riêng của 7-Zip (Igor Pavlov), giấy phép GNU LGPL + hạn chế unRAR (`7z\License.txt`).
