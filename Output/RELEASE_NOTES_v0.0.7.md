# Yomi-Game Mod Launcher v0.0.7 — 29/11/2026

Nhà phát hành: **Yomi-Project**. Mọi exe (kể cả `unlockfps.exe` mới), bộ cài và gói MSIX đều ký số `CN=Yomi-Project`. Người dùng 0.0.6 trở về trước sẽ được ứng dụng báo có bản mới.

## ✨ Mới trong 0.0.7

### Genshin Impact
- **FPS Unlocker native, không cần .NET** — bản C++ `xiaonian233/genshin-fps-unlock` (MIT) được build cùng ứng dụng thành `tools\FpsUnlock\unlockfps.exe`, ký số, đi kèm mọi bản cài. Đây là lựa chọn mặc định (*Cài đặt → FPS Unlocker → Loại FPS Unlocker Genshin*). Gói SpectrumQT (.NET) vẫn chọn được. Nếu chọn gói .NET mà máy chưa có .NET Desktop Runtime, ứng dụng **báo lỗi và vẫn mở game bình thường** (sửa lỗi #28 của 0.0.6).
- **Công cụ Genshin** (nút mới trên trang Genshin Impact, dữ liệu tokafew420/genshin-impact-tools, MIT, cập nhật qua Yomi-Website, không cần cập nhật app):
  - *Thành tựu*: 531 thành tựu theo nhóm, tìm kiếm, đánh dấu đã đạt, đếm Nguyên thạch.
  - *Nguyên liệu*: tính nguyên liệu lên cấp / đột phá / thiên phú cho nhân vật và vũ khí.
  - *Lịch bí cảnh*: sách thiên phú & nguyên liệu vũ khí theo ngày, theo máy chủ Asia / America / Europe.
  - *Xếp hạng*: bảng xếp hạng nhân vật S/A/B/C/D của riêng bạn (lưu trên máy).
  - *Thánh di vật*: xác suất ra dòng phụ mong muốn.
- **Nhận diện nhân vật của mod** bằng bảng hash (Yomi-Website `game-mod/hashdb`, 973 mục cho 5 game 3Dmigoto): cột **Nhân vật** ngay sau tên mod và bộ lọc **Mọi nhân vật / theo nhân vật** + nút *Cập nhật bảng nhân vật*.
- **Sửa mod 7.2** — port C++ của *7.2 Fix All Character Mods* (GameBanana 16433, tác giả đã đồng ý): sửa hash 4.1 → 4.3 → 4.4–4.7 → 5.4 → 7.2, remap trọng số khung xương (VG remap) trong tệp `.buf`, có xem trước, sao lưu, khôi phục; kết quả trùng khớp từng byte với công cụ Python gốc.

### Mọi game
- **ReShade**: phát hiện ReShade trong thư mục game, bật/tắt (đổi tên `dxgi.dll` an toàn), chọn preset, nhập preset (`.ini`), nút tải ReShade chính thức.
- **Mẫu khởi chạy**: lưu tham số khởi chạy theo game.
- **Tìm mod**: khung chi tiết (ảnh, mô tả, giấy phép, tệp) cho GameBanana / Modrinth; **mod gợi ý** (có thể tắt trong Cài đặt); khi cài, ứng dụng lưu `source_url.txt`, ảnh `preview` và (tuỳ chọn) toàn bộ ảnh chụp vào thư mục mod (ý tưởng từ *Arknights download tool*, GameBanana 23016, tác giả đã đồng ý); nguồn chỉ có web hiện nút *Mở trên web*.
- **CurseForge**: tệp không có `downloadUrl` qua API nay tải trực tiếp từ ForgeCDN.
- **Công cụ cộng đồng**: thêm 7 mục (7.2 Fix, Arknights download tool, Genshin Mod Manager, genshin-fps-unlock, Genshin Impact Tools, Blender-GenshinPBR, mihoyo-face-normal-mask). Dự án GitHub mã nguồn mở hiện ghi chú "Mã nguồn mở — dùng theo giấy phép của dự án" và mở trang dự án.

## 🐞 Sửa lỗi (phát hiện khi kiểm thử 0.0.7)
- Cột **Nhân vật** nằm ở cuối bảng, bị khuất ngoài màn hình → đưa lên ngay sau *Tên mod*.
- Bật ReShade làm xuất hiện thêm hàng preset nhưng khung xem trước mod cũ còn lưu trên màn hình → vẽ lại toàn trang.
- Giấy phép GameBanana hiện mã HTML thô (`<a rel="license" …>`) → giải mã và bỏ thẻ HTML.
- *Cài đặt → FPS Unlocker* vẫn ghi "Chưa cài" và nguồn SpectrumQT khi dùng bản native → hiện "Có sẵn (bản native)" và đúng nguồn.
- ReShade: tên preset tiếng Việt (ví dụ *Preset Đẹp.ini*) bị hỏng khi ghi `ReShade.ini` → đọc/ghi INI UTF-8.
- Chú thích kết thúc bằng `\` trong `core.h` nuốt dòng kế tiếp (Codex phát hiện).
- So với công cụ Python gốc, *Sửa mod 7.2* nhận cả hash viết HOA.

## ⚠️ Lưu ý đã biết
- `unlockfps.exe` cần quyền Administrator (Windows sẽ hỏi UAC) giống bản gốc.
- Dữ liệu Công cụ Genshin lấy từ tokafew420 (118 nhân vật); nhân vật mới sẽ có khi dữ liệu trên Yomi-Website được cập nhật.
- Chưa kiểm thử trên máy thật Windows 7 / Windows ARM64 / Linux (chỉ kiểm tra gói và import Windows 7).

## 📦 Tệp phát hành
| Tệp | Dành cho |
|---|---|
| `YomiGameModLauncher-0.0.7-Setup.exe` | Windows 7 SP1 → 11 (x86/x64/ARM64; một tệp, tự chọn kiến trúc) |
| `YomiGameModLauncher-0.0.7.appxbundle` | Windows 10 1809+ / 11 (cài `Yomi-Project.cer` trước) |
| `YomiGameModLauncher-0.0.7-Portable-x64.zip` / `-x86.zip` / `-arm64.zip` | Không cần cài |
| `YomiGameModLauncher-0.0.7-x86_64.AppImage` / `-Linux-x86_64.tar.gz` | Linux qua Wine ≥ 8 / Proton |
| `Yomi-Project.cer` | Chứng chỉ nhà phát hành |

SHA-256: xem README.
