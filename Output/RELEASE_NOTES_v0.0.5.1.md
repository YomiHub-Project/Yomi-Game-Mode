# Yomi-Game Mod Launcher v0.0.5.1 — 29/11/2026

Bản cập nhật nhỏ của 0.0.5. Nhà phát hành: **Yomi-Project** (mọi exe, bộ cài, gói MSIX đều ký `CN=Yomi-Project`). Người dùng 0.0.5 sẽ được ứng dụng báo có bản mới.

## ✨ Mới trong 0.0.5.1
1. **Công cụ sửa mod** (trang game 3Dmigoto → chọn một mod → *Công cụ sửa mod*). Đây là 5 công cụ cộng đồng trên GameBanana, được viết lại bằng C++ ngay trong ứng dụng, không cần Python (bản gốc mỗi công cụ 8–50 MB). Các tác giả đã đồng ý cho tích hợp.
   - **ORFix / NNFix** (ORFix Repair — Flying Edelweiss): sửa da xanh/vàng, phản chiếu và viền sai trên mod nhân vật Genshin.
   - **ORFix cho mod nhiều toggle** (Sanddino): bạn tự chọn section cần sửa trong mod gộp hoặc mod có nhiều phím đổi.
   - **Face Fix** (Sanddino): sửa vòng tròn trên mặt và lớp trang điểm biến mất. Có hỏi xác nhận trước khi sửa.
   - **Sửa mod sau bản 5.7 / Hoàn tác** (ZaRe4p3r): hoàn tác được cả mod đã sửa bằng công cụ gốc.
   - **Gộp skin** (Add_Skin — beast_w11): gộp nhiều skin vào một `.ini`, có phím đổi skin.
   - Mọi công cụ đều **xem trước → áp dụng → khôi phục từng bước**, sao lưu tự động vào `<mod>\_yomi_fix_backup\`. Công cụ không sửa những gì không nhận ra chắc chắn và chỉ chạy trên từng mod, không chạy trên cả thư mục Mods.
   - Nút **Cài/Cập nhật ORFix.ini** (LeoTools 0.9.21, giấy phép MPL-2.0, đóng gói kèm ứng dụng).
2. **Quản lý mod**, lấy ý tưởng từ ARG Mod Manager, Mod Manager Pro, EMMM và FlairX:
   - chọn nhiều mod rồi bật/tắt/xoá cùng lúc;
   - **Chỉ bật mod này**;
   - **Kiểm tra cập nhật mod GameBanana / Cập nhật tất cả** (cho mod cài từ *Tìm mod*).
3. **Cài đặt → Công cụ cộng đồng**: liệt kê 10 công cụ GameBanana kèm tác giả, giấy phép và quyền dùng. Các trình quản lý mod đầy đủ được tải bản gốc theo yêu cầu. In-Game Mod Manager cài thẳng vào importer.
4. **GTA V – Danh sách skin cho Simple Trainer**: viết lại AddedPeds Generator & Importer (DeathOverload). Ứng dụng tạo mục `[AddedPeds]` từ tệp CSV rồi đưa vào `trainerv.ini` của bạn, có sao lưu. Chỉ là danh sách skin/ped, không có chức năng trainer.
5. Mã nguồn bộ công cụ, kèm mã nguồn gốc và ghi công từng tác giả: https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix

## 🐞 Sửa lỗi
- Công cụ 5.7 gốc thay chuỗi trực tiếp nên đổi nhầm cả `ps-t10`, `ps-t11`. Bản tích hợp chỉ đổi đúng slot 0/1/2.

## 📦 Tệp phát hành
| Tệp | Dành cho |
|---|---|
| `YomiGameModLauncher-0.0.5.1-Setup.exe` | Windows 7 SP1 → 11 (x86/x64/ARM64) |
| `YomiGameModLauncher-0.0.5.1.appxbundle` | Windows 10 1809+ / 11 (cài `Yomi-Project.cer` trước) |
| `YomiGameModLauncher-0.0.5.1-Portable-x64.zip` / `-x86.zip` / `-arm64.zip` | Không cần cài |
| `YomiGameModLauncher-0.0.5.1-x86_64.AppImage`, `-Linux-x86_64.tar.gz` | Linux qua Wine/Proton |
| `Yomi-Project.cer` | Chứng chỉ nhà phát hành |

## ⚠️ Lưu ý
- Chỉ hỗ trợ mod hình ảnh/skin. Không có cheat, không sửa exe game. Dùng mod 3Dmigoto trong game online có thể vi phạm điều khoản của nhà phát hành; người dùng tự chịu rủi ro.
- Quyền dùng các công cụ GameBanana (giấy phép gốc CC BY-NC-ND 4.0) được chủ dự án xác nhận ngày 29/11/2026; bản quyền vẫn thuộc tác giả gốc.
