# Yomi-Game Mod Launcher v0.1.1

Publisher: **Yomi-Project** · 12/12/2026 · 14 game · Windows 7 SP1+ (x86/x64), Windows 10+ ARM64 · Android 6.0+ · Linux (Wine/Proton)

## Mới trong 0.1.1 / What's new
- **Logo mới theo bộ kích thước chuẩn**: icon Windows 10 cỡ (16–256 px, thêm 96), Appx có scale-100…400 + targetsize (thanh tác vụ sắc nét ở 125–200 %), ô Start 71/150/310, màn hình chờ; Android mipmap 48–192 px + adaptive (vùng an toàn 66 dp); Linux 48–512 px. / New logo set for every platform.
- **Xem trước nhiều ảnh + GIF động**: bấm vào ảnh để chuyển (‹ 1 / n ›), tự lọc texture rác (Diffuse, LightMap, NormalMap, tên hash…); ảnh `preview` luôn đứng đầu. / Multiple previews, animated GIF, junk textures filtered.
- **Sắp xếp mod**: Tên A–Z · Mới cập nhật · Phù hợp nhất · Đang bật trước (nhớ theo từng game). / Mod sorting.
- **Ít báo xung đột giả hơn** (chỉ tính section override có lệnh thật) và **kiểm tra tương thích Endfield** (chỉ đọc) trong "Dọn & kiểm tra mod". / Fewer false 3Dmigoto conflicts, Endfield compatibility check.
- **Kiểm tra cập nhật mod GameBanana nhanh hơn** (4 luồng, không trùng mod). / Faster GameBanana update check.
- **Khởi động nhanh hơn**: 349 → 308 ms (Portable x64), quét thư mục mod nhanh hơn. / Faster start-up.
- Android: R8 thu gọn mã, tối ưu INI an toàn, nhận diện bundle Blue Archive Unity 6, các tính năng trên. / Android parity.
- Bảng "Dự án GitHub đã sử dụng" có bộ lọc "Không còn tồn tại" (repo 404).

## Sửa lỗi / Fixes
- Thanh Tải xuống hiện tên tạm `*.png.part` khi tải logo extension → hiện tên thật.
- Khung xem trước mở `cover.jpg` trước `preview.png`.
- Không lọc được các repo đã bị xoá (404) trong bảng ghi công.

## Tệp / Files
| Nền tảng | Tệp |
|---|---|
| Windows (cài đặt) | `YomiGameModLauncher-0.1.1-Setup.exe` (x86/x64/ARM64 tự chọn) · `…-x64.msi` · `…-x86.msi` · `…-arm64.msi` |
| Windows (MSIX, Win10 1809+) | `YomiGameModLauncher-0.1.1.appxbundle` + `Yomi-Project.cer` (cài chứng chỉ vào *Trusted People* trước) |
| Windows (không cần cài) | `…-Portable-x64.zip` · `…-Portable-x86.zip` · `…-Portable-arm64.zip` |
| Android 6.0+ | `…-arm64-v8a.apk` · `…-armeabi-v7a.apk` · `…-x86_64.apk` |
| Linux | `…-Linux-x86_64.tar.gz` (chạy qua Wine/Proton, `./install.sh`) |

SHA-256: `SHA256SUMS_v0.1.1.txt`.
