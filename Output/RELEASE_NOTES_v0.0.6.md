# Yomi-Game Mod Launcher v0.0.6 — 29/11/2026

Nhà phát hành: **Yomi-Project**. Mọi exe, bộ cài và gói MSIX đều ký số `CN=Yomi-Project`. Người dùng 0.0.5 / 0.0.5.1 sẽ được ứng dụng báo có bản mới.

## ✨ Mới trong 0.0.6

### Quản lý mod kiểu HoyoModManagerGo (SilvVF, MIT)
- **Tiết kiệm dung lượng** (*Cài đặt → Quản lý mod*): mod bị tắt được nén thành `.zip` trong kho lưu trữ (`ModArchive\<game>\`). Bật lại thì ứng dụng tự giải nén. Mod đang tắt sẵn có thể nén bằng chuột phải → *Nén lại*.
- **Loại trừ**: chuột phải mod → *Loại trừ khỏi thao tác hàng loạt*. Preset, playlist, "Chỉ bật mod này" và "Bật đã chọn" sẽ không đụng tới mod này.
- **Playlist chia sẻ được** (`.yomiplaylist.json`): lưu / nạp / xuất / nhập / xoá. Khi nạp, ứng dụng báo các mod còn thiếu kèm link GameBanana để tải.
- **Texture thay thế**: thư mục con `Alt*` / `Texture*` / `Variant*` có tệp `.dds` hiện trong menu mod. Có thể áp dụng một bộ texture hoặc quay về texture gốc (bản gốc được sao lưu).
- **Điều khiển mod từ điện thoại**: máy chủ nhỏ trong ứng dụng, **mặc định TẮT** và cần mã truy cập. Quét **mã QR** trong Cài đặt rồi bật/tắt mod, nạp playlist hoặc gửi F10 ngay trên trình duyệt điện thoại cùng mạng Wi-Fi. Trang này thay cho app Android của HoyoModManagerGo, không cần cài gì thêm.
- **Bảng hash cộng đồng**: *Sửa skin sau cập nhật game* tải thêm bảng `hashfix/<game>.csv` từ Yomi-Website. Các bảng hiện mới có khung, đang chờ cộng đồng đóng góp dữ liệu.
- Nút **Làm mới** (quét lại và tải lại dữ liệu) và **Làm mới cục bộ** (chỉ quét lại tệp trên máy).

### 6 công cụ GameBanana mới (tác giả đã đồng ý cho tích hợp)
- **Sửa mod 4.1** — *4.1 Fix All Character Mods* (SilentNightSound, LeoMods): bảng 199 hash nhân vật; chạy lại không sửa trùng.
- **Gộp skin giữ độ trong suốt riêng** — *Toggle merge with correct transparency* (golanah921).
- **NSFW ON/OFF cho skin gộp** — *NSFW Toggle* (Freyzer): bấm **N** trong game để bỏ qua hoặc hiện skin có chữ "NSFW". Chỉ hiện khi bật NSFW 18+. Có xem trước, sao lưu và hoàn tác.
- **Ứng dụng chạy kèm game** — ý tưởng từ *GIMI Launcher+* (KawaiiBiscuit) và *QuickModStarter* (reynal.ivan): mở cùng game, bỏ qua ứng dụng đang chạy sẵn, đóng lại khi thoát game.
- **Lối tắt không UAC** — ý tưởng từ *Run 3dmigoto and Genshin in one click* (usio0, GPL v3): chỉ hỏi UAC một lần để tạo tác vụ Task Scheduler, sau đó lối tắt trên Desktop mở game và mod mà không hỏi lại.
- Mã nguồn C++ và mã nguồn gốc: https://github.com/YomiHub-Project/Yomi-Game-Mod-Fix

### Giao diện
- **Mọi thanh tiến trình đều bo tròn** (thanh trạng thái của trang game, tìm mod, cài đặt, cửa sổ chính).
- **Thanh Tải xuống bo tròn 4 góc** ở cuối cửa sổ, áp dụng cho mọi lượt tải (mod, importer, FPS Unlocker, extension, cập nhật app, 7-Zip). Thanh hiện tên tệp, %, đã tải / tổng, tốc độ, thời gian còn lại, số tệp đang chờ, và nút **✕ Huỷ** dừng tải ngay.
- **Cài đặt thu gọn**: mỗi nhóm là một tiêu đề, bấm nhóm nào thì chỉ nhóm đó mở ra.
- **Cảnh báo khi game đang chạy** (#24): bấm Khởi chạy khi game đã mở thì ứng dụng hỏi *Đóng game rồi chạy lại* / *Chỉ nạp lại mod (F10)* / *Huỷ*.
- Mod chỉ có ảnh hiện **"Không có INI"**, không còn báo là lỗi INI (#26).
- **Nhận diện lại nguồn GameBanana** cho mod cài trước 0.0.5.1, để *Kiểm tra cập nhật mod* dùng được với các mod này (#27).
- **Cập nhật 7-Zip** (*Cài đặt → Giới thiệu*): kiểm tra bản 7-Zip mới nhất (ip7z/7zip) và cài im lặng. Nếu máy có 7-Zip mới hơn bản đi kèm, ứng dụng dùng bản đó (ý tưởng từ gist dansmith65/Install-7zip).

## 🐞 Sửa lỗi
- **Chuyển thư mục lưu trữ** bỏ sót `AssetMods` (mod Blue Archive / PGR / Aether Gazer / 7DS / GTA V) và `Tools`, nên sau khi chuyển các mod này như bị mất. Nay ứng dụng chuyển đủ, kể cả `ModArchive` mới.
- Các thao tác hàng loạt trên giao diện trước đây không tôn trọng danh sách loại trừ (lỗi do Codex phát hiện khi nối giao diện).
- **Nạp playlist** báo nhầm mod bị *loại trừ* là "thiếu". Nay mod loại trừ được coi là có, nhưng trạng thái của nó không bị playlist thay đổi.
- Bật một mod đang **nén** thì cột INI hiện 0 cho tới khi quét lại. Nay ứng dụng tự quét lại sau khi giải nén.
- **Ứng dụng chạy kèm** không được đóng khi thoát game nếu đã bấm Khởi chạy 2 lần (lần 2 ghi đè danh sách ứng dụng đã mở), và mỗi lần khởi chạy tạo thêm một luồng theo dõi. Nay ứng dụng nhớ đủ các ứng dụng đã mở và chỉ chạy một luồng theo dõi cho mỗi game.
- Dòng ghi công trong *Công cụ sửa mod* nay có đủ 6 tác giả mới.
- Bản build mingw trên Linux (`build.sh`) thiếu `-luuid` và chạy song song làm hết RAM trên máy nhỏ.

## ⚠️ Lưu ý đã biết
- **FPS Unlocker của Genshin** cần **.NET Desktop Runtime**. Máy chưa có thì Windows sẽ hỏi tải về, và game không mở qua FPS Unlocker. Tạm thời hãy tắt FPS Unlocker trong *Cài đặt → FPS Unlocker* hoặc cài .NET Desktop Runtime. Lỗi này sẽ được xử lý ở bản sau.
- **Điều khiển từ điện thoại qua Wi-Fi**: lần đầu bật, Windows Firewall sẽ hỏi. Chọn *Allow* (mạng riêng) thì điện thoại mới mở được trang.

## 📦 Tệp phát hành
| Tệp | Dành cho |
|---|---|
| `YomiGameModLauncher-0.0.6-Setup.exe` | Windows 7 SP1 → 11 (x86/x64/ARM64; một tệp, tự chọn kiến trúc) |
| `YomiGameModLauncher-0.0.6.appxbundle` | Windows 10 1809+ / 11 (cài `Yomi-Project.cer` trước) |
| `YomiGameModLauncher-0.0.6-Portable-x64.zip` / `-x86.zip` / `-arm64.zip` | Không cần cài |
| `YomiGameModLauncher-0.0.6-x86_64.AppImage` / `-Linux-x86_64.tar.gz` | Linux x86_64 qua Wine/Proton |
| `Yomi-Project.cer` | Chứng chỉ nhà phát hành |

### SHA-256
| Tệp | Kích thước (bytes) | SHA-256 |
|---|---|---|
| `YomiGameModLauncher-0.0.6-Setup.exe` | 4.573.592 | `ebbdf290782b748fdace95d4853ed72d14714a14ae65817030f465b2f85aef70` |
| `YomiGameModLauncher-0.0.6.appxbundle` | 6.807.162 | `fe1ba9fca2a32dc0ba0680a818255ecb6324ae3cd8e094907c6fff45f319f8fc` |
| `YomiGameModLauncher-0.0.6-Portable-x64.zip` | 2.241.772 | `1488f00d136ad68b0271cc88d2a47aa54a8f535e3fd9a37d1655e5267b2def1e` |
| `YomiGameModLauncher-0.0.6-Portable-x86.zip` | 1.957.552 | `4121f1ebe0c8f97d702f5439135af4ccf0b56b60049714eac0ff6c0de1ba2bc4` |
| `YomiGameModLauncher-0.0.6-Portable-arm64.zip` | 2.155.328 | `f640d8b2a249af52e276552e6f6fb97ed2a7e72cba324b8f009f777c426c1ada` |
| `YomiGameModLauncher-0.0.6-x86_64.AppImage` | 3.090.936 | `a6578449c5765abc75c829aa6107488ee9ba215d75f59bf6d412af6dca6356f2` |
| `YomiGameModLauncher-0.0.6-Linux-x86_64.tar.gz` | 2.316.176 | `71055e0cae5e8af20fca4c8ec787086bf834add3c4ed62490b2e9c1b95363011` |
| `Yomi-Project.cer` | 1.040 | `ad44f201f8b81b3cb970aa4a638858d6967d32749e035c0b60ba73ec0c1a5132` |

Windows 7: dùng Setup hoặc Portable (MSIX chỉ chạy từ Windows 10). Tải HTTPS trên Windows 7 cần KB3140245 + KB2533623.

## 🙏 Ghi công
HoyoModManagerGo — SilvVF (MIT) · QR Code generator — Project Nayuki (MIT) · 4.1 Fix — SilentNightSound, LeoMods và những người thu thập hash · Merge transparency — golanah921 · NSFW Toggle — Freyzer · GIMI Launcher+ — KawaiiBiscuit · QuickModStarter — reynal.ivan · One-click launch — usio0 · Install-7zip — dansmith65 · 7-Zip — Igor Pavlov (LGPL).
Phát triển: Claude (Anthropic) — điều phối, lõi, build, kiểm thử, phát hành; ChatGPT Codex — giao diện trang game, tìm kiếm, build MSVC; Google Antigravity — tải mã nguồn công cụ, khung thanh Tải xuống / main / mods / packages trước khi hết hạn mức.
