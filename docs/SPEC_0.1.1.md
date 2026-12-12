# SPEC 0.1.1 — Yomi-Game Mod Launcher (12/12/2026)

Người viết: Claude (điều phối). Phạm vi Windows; Android xem `docs/NOTES_ANDROID_0.1.1.md` (Antigravity).

## 1. Thay đổi `src/core.h` (chỉ THÊM, không đổi chữ ký cũ)
- `ModInfo::previews` (`std::vector<std::wstring>`): mọi ảnh xem trước của mod (preview/thumb/cover trước, lọc texture rác theo IMM v4.8.11 PR #183, tối đa 12, gồm thư mục con `preview/ previews/ screenshots/ images/`). `previews[0] == preview`.
- `ModInfo::mtime` (FILETIME 64-bit của thư mục mod) cho sắp xếp "Mới cập nhật".
- `std::vector<std::wstring> FindPreviewImages(const std::wstring& modDir)` (mods.cpp).
- `GameState::sortMode` (0 Tên A–Z · 1 Mới cập nhật · 2 Phù hợp nhất · 3 Đang bật trước), lưu `config.ini` `game.<id>.sortMode`.
- `YOMI_VERSION` = `0.1.1`.

## 2. Giao diện trang game (ui_game.cpp)
- Ảnh GIF động: GDI+ `FrameDimensionTime` + `PropertyTagFrameDelay` (tối thiểu 20 ms/khung), timer `TIMER_PREVIEW_GIF = 7`, tắt khi ẩn trang/đổi ảnh. Chạy Win7.
- Nhiều ảnh xem trước: bấm vào khung ảnh = ảnh kế tiếp; huy hiệu bo tròn `‹ i / n ›` góc dưới phải.
- Ô "Sắp xếp" (`ID_V11_SORT`) nằm cạnh ô "Tìm mod theo tên, nhóm, phím" trong nhóm Menu Mods tương ứng (không thêm mục mới vào danh sách 51 mục).
- Kiểm tra cập nhật mod GameBanana: ID duy nhất, 4 luồng song song (IMM PR #184).

## 3. Lõi
- `FindModConflicts`: chỉ tính section `[TextureOverride*]/[ShaderOverride*]` có lệnh thật (ps-t*, vb*, ib, draw, run, handling…); bỏ qua section chỉ có `hash`/`match_*` hoặc `allow_duplicate_hash` (IMM PR #174).
- `CleanupMods` với Endfield (`ef`): kiểm tra tương thích CHỈ ĐỌC (thiếu tệp Resource, `match_first_index` thiếu `match_index_count`, section override rỗng) (IMM PR #173).
- Quét thư mục: `FindFirstFileExW(FindExInfoBasic, FIND_FIRST_EX_LARGE_FETCH)` trong `EnumDirEntries` (mods.cpp) và `DirSize` (util.cpp) — Win7+.

## 4. Logo (sheet "logo sizes")
- `tools_src/gen_logo_assets.py` từ `Yomi-Logo/Yomi-Icon/PNG/Yomi-Game Mode.png` (2048 px): `res/app.ico` 10 cỡ (16–32 BMP, 40–256 PNG), `res/brand/logo_{48,128,192,512,1024}.png`, `appx/assets` (scale-100…400, targetsize 16…256 + altform-unplated/lightunplated, Square71/150/310, Wide310x150, SplashScreen #0E1428), `linux/icons/{48,64,128,256,512}`.
- Appx: `makepri` tạo `resources.pri` mỗi kiến trúc (BUILD_APPXBUNDLE.bat); manifest thêm `Square71x71Logo`, `Square310x310Logo`, `SplashScreen`.

## 5. Selftest mới
- `0.1.1 preview list` (lọc rác, preview trước, gif, thư mục screenshots).
- `0.1.1 FindModConflicts ignores hash-only sections`.

## 6. Ngoài phạm vi / để sau (ROADMAP)
- Glacier: chỉ exe đóng gói + `anti-ban.json`, không mã nguồn → không tích hợp (giữ quyết định 0.0.4).
- BA Unity 6 (hash hex 32 ký tự trong tên bundle): đổi tên tệp không đủ, cần đóng gói lại bundle bằng BA-Modding-Toolkit → ROADMAP.
- FPS HDR (34736384 v3.6.0, bản .NET): Yomi dùng bản native xiaonian233; gói SpectrumQT vẫn 3.3.2.
- Proxy mạng/thử kết nối (IMM 4.8.10), dịch chi tiết không chặn (IMM 4.8.11) → ROADMAP.
