# Yomi-Game Mod Launcher v0.0.4 — 28/11/2026

Publisher: **Yomi-Project** · Windows 7 SP1 → 11 (x86/x64), Windows 10/11 ARM64, **Linux (Wine/Proton)**

## Tính năng mới
- 🎮 **4 game mới** — Blue Archive, Punishing: Gray Raven, Aether Gazer, The Seven Deadly Sins — mỗi game là 1 extension riêng (`*-Mod-Tool-Yomi` 1.0.1) với **mod skin/asset**: nhập .zip/.7z/.rar/thư mục, bật = sao lưu bản gốc rồi thay tệp, tắt = trả bản gốc, chặn xung đột, *Áp dụng lại* sau khi game cập nhật, *Khôi phục game gốc*, chặn zip-slip.
- 🐧 **Linux** qua Wine/Proton: AppImage + tar.gz (`install.sh`), tự chọn Proton/umu/Wine, `--steam-appid <id>` dùng prefix của game, dò thư viện Steam Linux. Xem `docs/LINUX.md`.
- 🔎 Nguồn tìm mod **AyakaMods** (chỉ khi bật NSFW 18+).
- ⚡ **FPS cho Honkai: Star Rail / Honkai Impact 3rd** (TwintailTeam/KeqingUnlock — chỉnh cài đặt đồ hoạ của game, không ghi bộ nhớ).
- 🛠️ **Công cụ tạo mod (MIMITools/MIMIBlender)**: chế độ Hunting 3Dmigoto, mở FrameAnalysis.
- 🏷️ **Huy hiệu chữ** + **Đổi icon** cho từng game; thanh bên cuộn được.
- 📘 **Hướng dẫn tạo Extension**: `docs/EXTENSION_GUIDE.md`.

## Lỗi đã sửa
- Thanh bên đè mục "Tìm mod" khi có nhiều game.
- Nhập mod asset có thư mục gốc là thư mục của game bị mất 1 cấp đường dẫn.
- Thư mục mod bắt đầu bằng "_" bị bỏ qua.
- Tên exe The Seven Deadly Sins (`7dsgc.exe`, theo TwintailTeam/game-manifests).

## Cài đặt
- **Setup.exe** (khuyên dùng, nâng cấp tại chỗ từ 0.0.x) · **Portable** (giải nén, chạy) · **.appxbundle** (Windows 10 1809+; cài `Yomi-Project.cer` trước; MSIX 0.0.3 nâng cấp trực tiếp).
- Linux: `chmod +x *.AppImage && ./YomiGameModLauncher-0.0.4-x86_64.AppImage` hoặc giải nén tar.gz → `./install.sh`.

## SHA-256
| Tệp | Bytes | SHA-256 |
|---|---|---|
| `YomiGameModLauncher-0.0.4-Setup.exe` | 1.516.080 | `325e5b7cebcaaa7182b72d4ff790334ccbd53cbf6aac109dfc7db11c833a3892` |
| `YomiGameModLauncher-0.0.4.appxbundle` | 2.440.502 | `9b8c4c70d3f5a0d750b1b1d249e81d5f7551368722f2ff560cea319bbd1d5496` |
| `Yomi-Project.cer` | 1.040 | `ad44f201f8b81b3cb970aa4a638858d6967d32749e035c0b60ba73ec0c1a5132` |
| `YomiGameModLauncher-0.0.4-Portable-x64.zip` | 736.164 | `b379897d28e1cd1c52ab0ed6b59c949864a17136294c31f521e309090523b00b` |
| `YomiGameModLauncher-0.0.4-Portable-x86.zip` | 642.796 | `4523620293806959a2661d262c65aa4881763a6292d4f1a05535090a8445233c` |
| `YomiGameModLauncher-0.0.4-Portable-arm64.zip` | 696.369 | `cadb1db43a89199eb250c1564430fac11f2ed553dc6af6f28b5d47384ff8fe6c` |
| `YomiGameModLauncher-0.0.4-x86_64.AppImage` | 1.686.008 | `b238228e0e0f19edc2158912907413c55b0780b850c9c7a37f2f6fe25139bf87` |
| `YomiGameModLauncher-0.0.4-Linux-x86_64.tar.gz` | 813.248 | `534de90182b15624c845aec46dddc8cf3926ed45832a660d50d4aea5b4d9db3f` |

Chi tiết kỹ thuật và kết quả kiểm thử: `TECHNICAL_UPDATE_NOTES.md` (mục 0.0.4).
