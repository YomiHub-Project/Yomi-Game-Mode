# SPEC 0.0.6 — Yomi-Game Mod Launcher (29/11/2026)

Nguồn: sheet "Project - Yomi-Game Mod Launcher" (Feature Check → Update), sheet "Project GitHub" mục XXV + Rar/Zip Unpack.
Chủ dự án xác nhận (29/11/2026 11:42): tác giả 6 công cụ GameBanana mới **đã đồng ý** cho sửa/tích hợp; chia việc cho Antigravity.
Mặc định do Claude chọn (chủ dự án chưa trả lời, ghi lại để đổi được): Linux = Wine/Proton (bản Windows), "thanh Tải Xuống ở 4 góc" =
bo tròn 4 góc, video/ảnh QA chỉ lưu D:, Glacier + các repo ✖ vẫn không tích hợp, app đồng hành Android = web app trên điện thoại
(phục vụ từ máy chủ điều khiển từ xa, "Thêm vào màn hình chính"), không viết APK riêng.

Hợp đồng: `src/core.h` khối `0.0.6` (cuối tệp) + trường mới trong `GameState`, `AppConfig`, `ModInfo`.

## 1. Hạng mục & chủ sở hữu tệp

| # | Hạng mục | Nguồn | Tệp | Chủ |
|---|---|---|---|---|
| A | Space saver: nén mod đã tắt vào `ModArchive\<id>\*.zip`, bật lại = giải nén | HoyoModManagerGo | `src/hmm.cpp` (mới), `util.cpp` (ZipFolder dùng miniz writer) | Claude |
| B | Thư mục loại trừ (batch không đụng) | HoyoModManagerGo | `hmm.cpp`, `config.cpp` | Claude |
| C | Playlist chia sẻ được `.yomiplaylist.json` (lưu/nạp/xuất/nhập, báo mod thiếu + link GameBanana) | HoyoModManagerGo | `hmm.cpp` | Claude |
| D | Texture thay thế (thư mục `alt*`/`texture*`/`variant*` có .dds) | HoyoModManagerGo | `hmm.cpp` | Claude |
| E | Bảng hash cộng đồng tải từ Yomi-Website `game-mod/hashfix/<id>.csv` (ROADMAP #14) | HoyoModManagerGo | `hmm.cpp`, repo Yomi-Website | Claude |
| F | Máy chủ điều khiển từ xa + web app điện thoại (token, cổng 8642, mặc định TẮT) | HoyoModManagerGo (HTTP server + Android app) | `hmm.cpp` (Winsock) | Claude |
| G | Ứng dụng chạy kèm game (bỏ qua app đang chạy, đóng khi thoát game), lối tắt quyền cao không UAC (Task Scheduler) | GB 15208, 16627, 19615 | `hmm.cpp` | Claude |
| H | Cảnh báo game đang chạy (#24): Đóng game rồi chạy lại / Chỉ nạp lại mod (F10) / Huỷ | ROADMAP #24 | `hmm.cpp` (CloseGame) + `ui_game.cpp` | Claude + Antigravity |
| I | 4.1 Fix (Gi41), gộp skin giữ độ trong suốt riêng, NSFW ON/OFF cho skin gộp | GB 14912, 15928, 16145 | `src/gbtools.cpp` | Claude |
| J | Cập nhật 7-Zip (bản mới nhất ip7z/7zip, cài im lặng) | gist dansmith65 | `src/archive.cpp` | Claude |
| K | Mod chỉ có ảnh → "Không có INI" (#26); ScanMods liệt kê mod đã nén (packed) + đánh dấu excluded; batch bỏ qua excluded; tắt mod + spaceSaver → PackMod | ROADMAP #26, HMMGo | `src/mods.cpp` | Antigravity |
| L | Thanh **Tải xuống** bo tròn 4 góc, hiển thị đầy đủ: tên tệp, %, đã tải/tổng, tốc độ, thời gian còn lại, nút Huỷ; nhiều tải cùng lúc xếp hàng; dùng cho tải mod, importer, FPS, extension, cập nhật app | sheet dòng "Thiết kế lại giao diện" | `src/ui.cpp`, `src/ui.h` (thêm API `DownloadBar*`, ghi vào SPEC §3), `main.cpp` | Antigravity |
| M | Cài đặt **thu gọn**: mỗi nhóm là 1 tiêu đề bấm để bung, chỉ 1 nhóm mở cùng lúc; nhóm mới: *Quản lý mod* (space saver, điều khiển từ xa + mã QR), *Giải nén* (Cập nhật 7-Zip); trang cài đặt extension game cũng thu gọn tương tự | sheet | `src/ui_settings.cpp` | Antigravity |
| N | Trang game: Playlist (lưu/nạp/xuất/nhập), huy hiệu "Đã nén"/"Loại trừ"/"Không có INI", menu chuột phải mod: Loại trừ, Nén/Giải nén, Texture thay thế; *Ứng dụng chạy kèm* + *Lối tắt không UAC*; nút **Làm mới** (tải lại dữ liệu + quét) và **Làm mới cục bộ** (chỉ quét tệp); Công cụ sửa mod thêm 3 mục (4.1 Fix, Gộp giữ trong suốt, NSFW ON/OFF – chỉ khi bật NSFW); hộp thoại game đang chạy (H) | sheet + HMMGo + GB | `src/ui_game.cpp` | Antigravity |
| O | Tìm kiếm mod: kết quả trong app cho GTA5-Mods, Mod The Sims, Planet Minecraft, Flightsim.to, RuneForge, Steam Workshop khi trang trả HTML đọc được (không cần trình duyệt); vẫn giữ nút mở web (#23). Nhận diện lại mod GameBanana cài trước 0.0.5.1 theo tên thư mục để Kiểm tra cập nhật (#27) | ROADMAP #23, #27 | `src/search.cpp`, `src/ui_search.cpp` | Antigravity |
| P | LaunchGame gọi `StartCompanions` + `WatchCompanions`; main.cpp: xử lý `WM_YOMI_REMOTE` → `HandleRemoteCall`, bật máy chủ khi `Cfg().remoteEnabled`, `--selftest` gọi `SelftestHmm`; i18n vi/en cho mọi chuỗi mới | — | `packages.cpp`, `main.cpp`, `i18n.cpp` | Antigravity |
| Q | QR mã cho URL điều khiển từ xa: nayuki/QR-Code-generator (MIT, sheet Project GitHub mục X) `third_party/qrcodegen/qrcodegen.{hpp,cpp}` vẽ bằng GDI | sheet X.8 | `third_party/`, `ui_settings.cpp` | Antigravity |
| R | Build 0.0.6: `tools_src/BUILD_WIN_0.0.6.bat`, thêm `hmm.cpp` + `qrcodegen.cpp`, link thêm `ws2_32.lib iphlpapi.lib`; version 0.0.6 trong rc/NSIS/MSIX/ps1/linux; MSVC /MT x86 + x64 + ARM64 + loader; ký Yomi-Project; Win7 DLL audit; selftest x64 + x86; đóng gói Setup/Portable×3/appxbundle | — | `tools_src/*`, `res/*.rc`, `installer/*.nsi`, `appx/*` | Antigravity |
| S | Setup nhỏ hơn (#22): chỉ cài 7zz.exe đúng kiến trúc (đã vậy) + nén LZMA solid; báo dung lượng | ROADMAP #22 | `installer/*.nsi` | Antigravity |
| T | Website: trang Hướng dẫn thêm mục 0.0.6 (playlist, điều khiển từ xa, ứng dụng chạy kèm); `game-mod/hashfix/gi.csv` | sheet | repo Yomi-Website | Claude |

## 2. Chi tiết lõi (Claude, `hmm.cpp`)
- `ZipFolder`: miniz `mz_zip_writer_*` (bỏ cờ `MINIZ_NO_ARCHIVE_WRITING_APIS` nếu có), đường dẫn Unicode qua callback HANDLE như đọc, mức nén 6, giữ thư mục rỗng.
- Space saver: `PackMod` chỉ nhận mod **đã tắt** và không bị loại trừ; ghi zip tạm `.part` rồi đổi tên; xoá thư mục vào Thùng rác. `UnpackMod` giải nén vào `ModsDir(g)\<folderName>` (tên vẫn có tiền tố `DISABLED `), xoá zip. Hai chiều có rollback.
- Playlist JSON: `{"schema":1,"name":"…","game":"gi","mods":[{"folder":"Raiden Skin","gb":"https://gamebanana.com/mods/123"}]}`; `gb` lấy từ `<mod>\.yomi_source.json` nếu có.
- Điều khiển từ xa: 1 luồng accept, mỗi kết nối xử lý tuần tự (≤ 64 KB request), chỉ GET/POST, CORS tắt, trả `401` khi thiếu/ sai token, `404` còn lại. Token 16 ký tự `BCryptGenRandom`/`RtlGenRandom`. Mọi thao tác mod chuyển sang luồng UI bằng `WM_YOMI_REMOTE` (đợi tối đa 10 s). Web app = 1 trang HTML nhúng (≤ 8 KB) có chọn game, danh sách mod có công tắc, playlist, nút F10.
- Ứng dụng chạy kèm: `CreateProcessW` thư mục làm việc = thư mục exe; bỏ qua nếu tiến trình cùng tên đang chạy; `WatchCompanions` đợi `processExe` xuất hiện (≤ 120 s) rồi chờ thoát, sau đó `WM_CLOSE` các cửa sổ của app đã khởi động (không TerminateProcess).
- Lối tắt quyền cao: `schtasks /create /tn "Yomi\<id>" /tr "\"<exe>\" --launch <id> --mods" /sc once /st 00:00 /rl highest /f` chạy bằng `ShellExecuteEx runas` (1 lần UAC); shortcut Desktop `schtasks.exe /run /tn "Yomi\<id>"`, icon = icon game.
- GB 14912: bảng hash cũ→mới lấy từ mã nguồn công cụ (v2.6) — chỉ áp dụng cho `gi`; ghi chú: tác giả nói đã cũ, chỉ cần cho máy chủ riêng 4.1/4.2.
- GB 16145: thư mục skin con có "NSFW" trong tên; `Mods\nsfw_toggle.ini` = `[Constants] global persist $nsfw = 1` + `[KeyNsfw] key = n type = cycle $nsfw = 0,1`; trong master .ini, khi `$nsfw == 0` và `$swapvar` trỏ tới skin NSFW → nhảy tới skin an toàn kế tiếp.
- GB 15928: khi gộp, mỗi namespace giữ khối `CustomShaderTransparency` và `match_first_index` của chính nó.

## 3. API giao diện mới (Antigravity, `ui.h`) — ghi vào đây khi viết
- `HWND CreateDownloadBar(HWND parent);` — tạo thanh Tải xuống ở cửa sổ chính (`main.cpp`).
- `int DownloadBarPreferredHeight();` — trả `0` khi không có tải xuống đang hiển thị, chiều cao đã scale DPI khi có tải xuống.
- `int DownloadBarBegin(const std::wstring& name, ULONGLONG total = 0);`
- `void DownloadBarProgress(int id, ULONGLONG done, ULONGLONG total);`
- `void DownloadBarEnd(int id, bool ok, const std::wstring& msg = L"");`
- `bool DownloadBarCancelled(int id);`
- An toàn gọi từ luồng phụ (`PostMessageW` tới cửa sổ thanh tải xuống + mutex cho hàng đợi/trạng thái huỷ). Bo tròn 4 góc bằng GDI+ / `RoundRect` + `SetWindowRgn`, hiển thị tên tệp, %, đã tải/tổng, tốc độ, thời gian còn lại (ETA), số lượng đang chờ trong hàng đợi, và nút Huỷ.

## 4. Selftest 0.0.6
`SelftestHmm`: ZipFolder/Pack/Unpack khứ hồi (Unicode), loại trừ, playlist lưu/nạp/xuất/nhập + mod thiếu, alt texture áp dụng/khôi phục,
NSFW toggle (xem trước + áp dụng + rollback), gộp giữ trong suốt, Gi41 idempotent, máy chủ từ xa: 401 không token, 200 `/api/games`.
Mục tiêu: x64 + x86 ALL PASSED.

## 5. Không làm (giữ nguyên quyết định)
Glacier (exe bị pack, nghi mã độc), OLD-ToF-Input-Patcher, PGRTool, Il2CppDumper, macro AHK, bot 7DS, mod menu GTA online/BigBaseV2,
winrar-keygen, phaser_tanks. Overlay trong game (inject) → 0.1.x.
