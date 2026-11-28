# Yomi-Game Mod Launcher trên Linux / on Linux (0.0.4)

## Cách hoạt động / How it works
Yomi-Game Mod Launcher là ứng dụng Windows native (C++/Win32). Trên Linux, ứng dụng chạy qua **Wine** hoặc **Proton**, giống cách
XXMI Launcher được dùng trên Linux. Mod 3Dmigoto (GIMI, SRMI, ZZMI, WWMI, HIMI, EFMI) là DLL của Windows, nên phải nạp **trong cùng
prefix Wine/Proton với game**. Vì vậy launcher cần chạy trong prefix của game. Script đi kèm làm việc này tự động.

The launcher is a native Windows app. On Linux it runs through Wine/Proton **in the same prefix as the game**, so 3Dmigoto can hook
the game exactly like on Windows. Asset-mod games (Blue Archive, PGR, Aether Gazer, Seven Deadly Sins) only need file access.

## Yêu cầu / Requirements
- Linux x86_64, Wine ≥ 8.0 **hoặc** Proton ≥ 8 (Steam) / GE-Proton **hoặc** `umu-launcher`.
- Mạng (tải importer, tìm mod). Bản ARM64 Linux: chưa hỗ trợ.

## Cài đặt / Install
**AppImage** (không cần cài):
```bash
chmod +x YomiGameModLauncher-0.0.4-x86_64.AppImage
./YomiGameModLauncher-0.0.4-x86_64.AppImage
```
**tar.gz** (thêm vào menu ứng dụng + lệnh `yomi-game-mod-launcher`):
```bash
tar xzf YomiGameModLauncher-0.0.4-Linux-x86_64.tar.gz
cd YomiGameModLauncher-0.0.4-Linux-x86_64
./install.sh            # gỡ: ./install.sh --uninstall (giữ lại mod và dữ liệu)
```
Ứng dụng và dữ liệu nằm ở `~/.local/share/yomi-game-mod-launcher/` (`app/Data/` = config, mod, nhật ký; `prefix/` = prefix Wine mặc định).

## Chạy / Run
| Trường hợp | Lệnh |
|---|---|
| Mặc định (prefix riêng, Wine hệ thống → Proton → umu-run) | `yomi-game-mod-launcher` |
| Game Steam chạy bằng Proton (dùng prefix của game) | `yomi-game-mod-launcher --steam-appid <AppID>` |
| Game cài bằng Lutris / Heroic / Bottles | `yomi-game-mod-launcher --prefix ~/Games/<game>/prefix --wine <wine của runner>` |
| Kiểm tra cấu hình | `yomi-game-mod-launcher --print-config` |
| Tự kiểm tra | `yomi-game-mod-launcher -- --selftest --exit` |
Biến môi trường: `YOMI_WINE`, `YOMI_PREFIX`, `WINEDEBUG`.

Trong launcher: **Chọn game** → chọn exe trong ổ `Z:` (ổ `Z:` = thư mục gốc `/` của Linux), hoặc **Tự dò** (đọc thư viện Steam Linux
`~/.local/share/Steam`, `~/.steam/steam`, Flatpak, Snap).

## Lưu ý / Notes
- **3Dmigoto + Proton**: khi chạy game có mod, launcher khởi chạy game bên trong prefix. Với game cần Steam (DRM), hãy mở Steam trước.
- Trình khởi chạy HoYoPlay/Kuro có thể không chạy tốt trên Wine. Hãy dùng launcher cộng đồng (ví dụ TwintailLauncher) để cài game, rồi chọn exe game trong Yomi.
- Phím nóng toàn cục (Ctrl+Alt+PageDown/Up) và F10 chỉ hoạt động khi cửa sổ game thuộc cùng phiên Wine.
- "Tạo shortcut Desktop" là tính năng của Windows. Trên Linux hãy dùng mục menu do `install.sh` tạo.
- Tự cập nhật: tải lại AppImage/tar.gz mới từ Releases (bản Portable trong prefix vẫn tự cập nhật được).
- Bản native Linux (GTK) nằm trong lộ trình 0.1.x.

## Gỡ lỗi / Troubleshooting
- `Wine not found` → cài `wine` (≥ 8) hoặc Proton, hoặc dùng `--wine /đường/dẫn/wine`.
- `Steam prefix for app … not found` → chạy game 1 lần bằng Proton để Steam tạo `compatdata/<AppID>/pfx`.
- Nhật ký: `~/.local/share/yomi-game-mod-launcher/app/Data/Logs/` (hoặc Cài đặt → Nhật ký ứng dụng).
