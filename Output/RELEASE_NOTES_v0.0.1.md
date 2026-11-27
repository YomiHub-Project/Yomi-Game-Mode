## Yomi-Game Mod Launcher 0.0.1 — bản đầu tiên / first release

Ứng dụng **native C++17 / Win32** dùng để khởi chạy và quản lý mod 3Dmigoto cho **Genshin Impact · Honkai Impact 3rd · Honkai: Star Rail · Wuthering Waves · Zenless Zone Zero · Arknights: Endfield · Tower of Fantasy**.

### ⬇️ Chọn gói phù hợp
| Tệp | Dành cho |
|---|---|
| `YomiGameModLauncher-0.0.1-Setup.exe` | Bộ cài cho Windows 7 SP1 → 11. Một file chứa cả x86, x64, ARM64 và tự chọn đúng kiến trúc |
| `YomiGameModLauncher-0.0.1.appxbundle` + `YomiHub-Project-Test.cer` | Gói MSIX cho Windows 10 1607+ / 11. Cài chứng chỉ vào *Local Machine → Trusted People* trước |
| `YomiGameModLauncher-0.0.1-Portable-x64.zip` / `-x86.zip` / `-arm64.zip` | Bản portable, không cần cài |

### ✨ Tính năng
- 7 game tách biệt hoàn toàn: mỗi game có Importer, Mods, Preset và màu riêng. Icon game được lấy từ chính file game trên máy.
- Cài/cập nhật GIMI, HIMI, SRMI, WWMI, ZZMI, EFMI, 3Dmigoto và thư viện XXMI trực tiếp từ GitHub. Tự cấu hình `d3dx.ini`.
- Khởi chạy game kèm mod qua `YomiLoader64.exe` (3 chế độ hook / direct / cbt) hoặc chạy không mod. Tự dò thư mục game.
- Quản lý mod:
  - bật/tắt (`DISABLED`), nhóm/nhân vật, phím tắt đọc từ ini, ảnh preview
  - tìm kiếm, nhập `.zip`/thư mục, kéo-thả
  - preset, xoá mod vào Thùng rác
- Cài đặt kiểu Aniyomi/Mangayomi:
  - Tiếng Việt/English, giao diện Sáng/Tối
  - **Giới thiệu ứng dụng** đủ 8 mục: phiên bản, kiểm tra cập nhật khi khởi động, kiểm tra cập nhật, dự án GitHub đã dùng, báo cáo lỗi, bật nhật ký, nhật ký, chia sẻ nhật ký
- Nhật ký ứng dụng tự ghi lỗi tải mod, cài đặt, khởi chạy, **treo giao diện** và **crash** (kèm minidump).

### 📏 Dung lượng
- exe: 0,70–0,80 MB
- Setup: 1,0 MB
- appxbundle: 1,9 MB

Không cần .NET, Python hay Electron.

### ⚠️ Lưu ý
- Windows 7 cần bản cập nhật KB3140245 (TLS 1.2) để tải gói từ GitHub.
- `.appxbundle` được ký bằng chứng chỉ tự ký `CN=YomiHub-Project`.
- Chi tiết kỹ thuật và kết quả kiểm thử: [TECHNICAL_UPDATE_NOTES.md](https://github.com/YomiHub-Project/Yomi-Game-Mode/blob/main/TECHNICAL_UPDATE_NOTES.md).
- Lộ trình: [docs/ROADMAP.md](https://github.com/YomiHub-Project/Yomi-Game-Mode/blob/main/docs/ROADMAP.md).

🤖 Generated with [Claude Code](https://claude.com/claude-code)
