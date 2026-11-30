# Yomi-Game Mod Launcher 0.0.8

## Tính năng mới

- Menu Mods dùng chung 51 mục trong 7 nhóm cho tất cả extension. Mục không áp dụng có nhãn riêng. Công tắc Bật/Tắt tất cả tôn trọng loại trừ.
- Danh mục Model Importer có 7 mục và hiển thị tác giả, giấy phép, phiên bản đang cài và bản mới. Có thể chọn danh mục Yomi hoặc repo gốc và cấu hình kiểm tra/tự cập nhật khi khởi động.
- Dự án GitHub đã sử dụng hiển thị tác giả, giấy phép và ghi chú, với bộ lọc trạng thái.

## Lỗi đã sửa

- Nhận diện đúng các định dạng tương đương của phiên bản importer (ví dụ 8.94 và v8.9.4) và điền phiên bản đã cài vào bảng.
- Nhập nhiều tệp mod trong một lượt. Bật/tắt hàng loạt chỉ gửi một lần F10.
- Vẽ lại dải xung đột, bổ sung chỉ dẫn xóa ở trang 3Dmigoto, trạng thái Script Hook V và khung mục MIMITools khi không áp dụng.
- Sửa thông tin giấy phép libarchive thành BSD-2-Clause.

## Kiểm thử

- Build 5 MSVC x86/x64/ARM64 hoàn tất. Selftest x86 và x64 đều đạt.
- Kiểm tra cài và chạy Setup/MSIX x64 trên build 4. QA build 5 xác nhận các sửa cuối trên Portable. Hai gói Linux được đóng từ Portable x64 cuối; chưa có kết quả chạy trên Linux thật.
- Nhật ký đo khởi động ghi nhận 318 ms ở 0.0.7 và 312 ms ở 0.0.8 trên máy QA; RAM khoảng 24 MB. Chưa có kiểm thử chạy trên Windows 7 hoặc ARM64 thật trong nhật ký đã rà.
- Windows 7 SP1 dùng Setup hoặc Portable x86/x64; ARM64 dùng Windows 10/11. Gói appxbundle từ Windows 10 1809. Linux x86_64 chạy qua Wine/Proton.

## Tệp phát hành

- [Yomi-Project.cer](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/Yomi-Project.cer) — 1.040 byte
- [YomiGameModLauncher-0.0.8-Linux-x86_64.tar.gz](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8-Linux-x86_64.tar.gz) — 2.598.735 byte
- [YomiGameModLauncher-0.0.8-Portable-arm64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8-Portable-arm64.zip) — 2.433.745 byte
- [YomiGameModLauncher-0.0.8-Portable-x64.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8-Portable-x64.zip) — 2.520.476 byte
- [YomiGameModLauncher-0.0.8-Portable-x86.zip](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8-Portable-x86.zip) — 2.214.160 byte
- [YomiGameModLauncher-0.0.8-Setup.exe](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8-Setup.exe) — 4.914.448 byte
- [YomiGameModLauncher-0.0.8-x86_64.AppImage](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8-x86_64.AppImage) — 3.348.984 byte
- [YomiGameModLauncher-0.0.8.appxbundle](https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v0.0.8/YomiGameModLauncher-0.0.8.appxbundle) — 7.636.277 byte

Đối chiếu SHA-256 trong README.md của kho mã nguồn.
