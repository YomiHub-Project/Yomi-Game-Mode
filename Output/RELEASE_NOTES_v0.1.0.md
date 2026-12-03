# Yomi-Game Mod Launcher v0.1.0

Publisher: **Yomi-Project** · 03/12/2026 · 14 game · Windows 7+ (x86/x64), Windows 10+ ARM64, Android 6.0+, Linux (Wine/Proton)

## Mới trong 0.1.0 / What's new
- **Extension = gói dữ liệu + mã trong từng repo `*-Mod-Tool-Yomi`** (14 repo, bản 1.1.0): bảng nhân vật, bảng sửa hash, bảng sửa mod Genshin 4.1/7.2, chuẩn Menu Mods 51 mục; mã riêng của game (Công cụ Genshin) nằm trong repo extension và được lấy về lúc build theo commit + SHA-256.
- **Chống trùng lặp khi tải**: kho nội dung theo SHA-256 — tệp đã có (từ extension khác hoặc bản cũ) không tải lại; cập nhật chỉ tải tệp đổi; gỡ extension tự dọn tệp không còn dùng. 14 extension: 28 tệp → 15 đối tượng.
- **Tìm mod trong app với mọi nguồn**: 8 trang không có API (ModDB, AyakaMods, Steam Workshop, GTA5-Mods, ModTheSims, Planet Minecraft, Flightsim.to, RuneForge) mở trong **trình duyệt trong app** (WebView2, Windows 10+): tải mod ngay trong app, tự cài vào đúng game, lưu link trang mod + link tải. Windows 7/8 vẫn mở trình duyệt ngoài. Trang chi tiết mod thêm Nexus, CurseForge, Thunderstore, SpaceDock, ModWorkshop.
- **Android**: tải mod trong WebView vào thẳng app (lưu link nguồn), kho extension chống trùng lặp, danh mục FPS/Tìm mod/Công cụ sửa mod, thêm mục Menu Mods hoạt động trên Android, giải nén .tar.xz/.tar.bz2/tệp chia phần, ảnh GIF động, sắp xếp/lọc như Integrated Mod Manager 4.8.9.
- **FPS**: trạng thái rõ ràng cho đủ 14 game (Genshin/HSR/HI3 có bộ mở khoá tích hợp; 10 game dùng tuỳ chọn trong game; Endfield không hỗ trợ do anti-cheat ACE).
- **Rà soát 237 repo gốc** (`docs/UPSTREAM_CHECK_0.1.0.md`) + ghi công 253 dự án (đọc LICENSE thật); danh sách nhân vật sắp A–Z; bảng nhân vật dùng được không cần mạng.

## Sửa lỗi so với 0.0.9 / Fixes
- Danh sách nhân vật không sắp xếp; bảng nhân vật phải có mạng mới dùng được.
- Bảng sửa hash trong gói extension không được áp dụng (code gộp không chạy).
- FPS chỉ có thông tin 3/14 game; dòng trạng thái FPS bị cắt.
- 8 nguồn tìm mod chỉ mở trình duyệt ngoài, mod tải về phải cài tay.
- Thanh tải hiển thị tên tạm `<sha256>.part`; thanh tải trong trình duyệt app đứng 0%; thông báo "Không tải được trang" / "Đang khởi tạo trình duyệt" bị kẹt sau khi trang đã mở (Cloudflare, trang SPA).
- Android: thiếu 29 mục Menu Mods, không giải nén được .tar.xz/.tar.bz2/tệp chia phần.

## Tải về / Downloads
(bảng tệp + SHA-256: xem README và `SHA256SUMS_v0.1.0.txt`)

## Lưu ý / Notes
- Windows 11 Smart App Control có thể chặn bản ký bằng chứng chỉ tự cấp `CN=Yomi-Project` (cài `Yomi-Project.cer` hoặc tắt SAC); chứng chỉ code-signing thương mại để sau.
- `.appxbundle` và trình duyệt trong app cần Windows 10+. Linux chạy bản Windows qua Wine/Proton.
- Chỉ hỗ trợ mod hình ảnh/skin; không cheat, không vượt anti-cheat. Mod có thể vi phạm điều khoản game — tự chịu rủi ro.
