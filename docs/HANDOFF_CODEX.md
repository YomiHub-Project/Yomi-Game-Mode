# HANDOFF — Claude → ChatGPT Codex (Yomi-Game Mod Launcher 0.0.6) — 2026-11-29 13:23 UTC+7

Antigravity hết hạn mức (đến 02/12/2026) nên phần việc của nó chia lại cho Codex + Claude.
Thư mục: `D:\A.I Project\A.I Project - Game Mode\Game Mod Launcher`. Đọc trước: `AGENTS.md`, `A.I Brain - Second Brain/00…12`,
`docs/SPEC_0.0.6.md` (bảng §1 + §2), khối `0.0.6` cuối `src/core.h`, `src/ui.h` (bộ UI dùng chung: CreateRow/VStack/MakeRoundedInput/Msg/InputBox).

## Đã xong (KHÔNG sửa các tệp này — chủ: Claude)
`src/hmm.cpp` (space saver, loại trừ, playlist, texture thay thế, bảng hash cộng đồng, máy chủ điều khiển từ xa, ứng dụng chạy kèm,
lối tắt không UAC, CloseGame), `src/gbtools.cpp` + `gi41_table.inc` (Gi41, NSFW toggle, MergeSkinsIntoMaster2), `src/archive.cpp` (cập nhật 7-Zip),
`src/config.cpp`, `src/core.h`, `src/dlbar.cpp` + `src/net.cpp` (thanh Tải xuống bo tròn — mọi HttpDownloadFile tự hiện), `src/ui_settings.cpp`
(Claude đang làm: Cài đặt thu gọn + mục mới). Đã có (Antigravity, trước khi hết hạn mức): `mods.cpp` (noIni/packed/excluded), `packages.cpp`
(StartCompanions/WatchCompanions), `main.cpp` (thanh Tải xuống, WM_YOMI_REMOTE, SelftestHmm), build scripts + version 0.0.6.

## Việc của Codex (chỉ sửa các tệp sau)
1. **`src/ui_game.cpp`** (SPEC mục N + H) — trang game:
   - Playlist: nút/menu *Playlist* → Lưu (InputBox tên) / Nạp (danh sách `ListPlaylists`, báo `missing` kèm link) / Xuất (GetSaveFileName `.yomiplaylist.json`) / Nhập / Xoá.
   - Danh sách mod: huy hiệu "Đã nén" (`m.packed`), "Loại trừ" (`m.excluded`), "Không có INI" (`m.noIni` — KHÔNG hiện là lỗi INI).
   - Menu chuột phải mod: *Loại trừ khỏi thao tác hàng loạt* (SetModExcluded + SaveConfig), *Nén lại (tiết kiệm dung lượng)* (PackMod, chỉ mod đã tắt),
     *Giải nén* (UnpackMod), *Texture thay thế…* (ListAltTextures → chọn → ApplyAltTexture; "Texture gốc" = "").
   - Nút **Làm mới** (quét lại + làm mới dữ liệu/icon) và **Làm mới cục bộ** (chỉ ScanMods).
   - Mục *Ứng dụng chạy kèm*: thêm (GetOpenFileName .exe) / xoá / tham số; công tắc "Đóng khi thoát game" (`closeCompanions`);
     nút *Tạo lối tắt không UAC* / *Xoá lối tắt* (CreateElevatedShortcut / RemoveElevatedShortcut, luồng phụ).
   - Công cụ sửa mod: thêm *Sửa mod 4.1 (GB 14912)* (`ModFixKind::Gi41`, chỉ game `gi`), *Gộp skin* gọi `MergeSkinsIntoMaster2(..., true, ...)`,
     *NSFW ON/OFF cho skin gộp (GB 16145)* → `ApplyNsfwToggle` (xem trước → áp dụng; chỉ hiện khi `Cfg().showNsfw`; hoàn tác = `RollbackModFix`).
   - Khởi chạy / Khởi chạy + Mod khi game ĐANG chạy và `Cfg().warnGameRunning`: hỏi 3 lựa chọn *Đóng game rồi chạy lại* (`CloseGame(g,false)`, luồng phụ) /
     *Chỉ nạp lại mod (F10)* (`SendReloadKey`) / *Huỷ* (ROADMAP #24).
   - Chuỗi mới dùng `TT(key, vi, en)` (có sẵn trong core.h) — không cần sửa i18n.cpp.
2. **`src/search.cpp` / `src/ui_search.cpp`** (mục O): #27 — mod cài trước 0.0.5.1 không có `.yomi_source.json`: nút *Nhận diện lại nguồn* tìm GameBanana
   theo tên thư mục (bỏ tiền tố DISABLED, khớp tên gần đúng), cho người dùng chọn kết quả rồi ghi `.yomi_source.json` (cùng định dạng ui_search.cpp hiện có).
   #23 (tuỳ chọn, nếu kịp): GTA5-Mods / Mod The Sims / Planet Minecraft… kết quả trong app khi trang trả HTML đọc được; không được thì giữ mở web.
3. **`src/main.cpp`** (mục P): lúc khởi động, nếu `Cfg().remoteEnabled` → `StartRemoteServer(err)` (lỗi chỉ LOGW); WM_CLOSE → `StopRemoteServer()`.
4. **Build + selftest** (sau khi Claude ghi **"CLAUDE SETTINGS 0.0.6 READY"** ở cuối tệp này): `tools_src\BUILD_WIN_0.0.6.bat all` (MSVC /MT x86+x64+ARM64 + loader,
   ký Yomi-Project, Win7 import audit), `--selftest --exit` x64 + x86 phải ALL PASSED (thêm mục hmm/gbtools mới), đóng gói Output\ (giữ bản 0.0.5.1).
   Lỗi biên dịch ở tệp của Claude: ghi vào cuối tệp này, đừng tự sửa tệp của Claude.

Ràng buộc: C++17, Win32 thuần, Win7 SP1 (x86/x64) + ARM64, không `<filesystem>`, việc nặng ở luồng phụ (PostMessage về UI), bo tròn ô nhập (MakeRoundedInput),
theme sáng/tối, vi/en. Không đổi chữ ký hàm trong core.h/ui.h. Không commit/push GitHub (Claude phát hành).
Báo tiến độ: append 1 dòng vào `PROGRESS_TIEN_DO.md` mỗi bước (tên "Codex"). Xong UI ghi **"CODEX 0.0.6 UI DONE"**, xong build ghi **"CODEX 0.0.6 BUILD DONE"**
+ kết quả selftest/dung lượng ở cuối tệp này.

CODEX 0.0.6 UI DONE

- Hạng mục: playlist; huy hiệu Đã nén, Loại trừ, Không có INI; thao tác mod; làm mới; ứng dụng chạy kèm; lối tắt; ba mục sửa mod; ROADMAP #24/#26/#27; vòng đời máy chủ.
- Lỗi phát hiện: thay lời gọi Lower không có trong search.cpp bằng chuẩn hóa cục bộ. Thao tác UI hàng loạt trước đó chưa kiểm tra cờ excluded. WM_CLOSE dừng máy chủ trên luồng phụ để cửa sổ còn tiếp nhận WM_YOMI_REMOTE.
- Tệp sửa: src/ui_game.cpp, src/search.cpp, src/ui_search.cpp, src/main.cpp. Metadata nhận diện nguồn cũ để fileId/updated bằng 0 vì chưa biết bản lưu tại máy.
- Công cụ: PowerShell, Visual Studio 2022 Build Tools, cl /Zs (C++17, WINVER 0x0601).
- Kiểm tra: MSVC /Zs đạt trên x86, x64 và ARM64; kiểm lại x64 sau bổ sung xác nhận ghi đè playlist. Selftest và đóng gói chờ mốc Settings.
- Ngày: 29/11/2026 (UTC+7).
- Claude lưu ý: RunOnUi trong hmm.cpp có đường hết hạn 10 giây để lại RemoteCall đã xếp hàng, trong khi một số callback HandleApi bắt biến cục bộ bằng tham chiếu. Nếu UI xử lý sau timeout, callback có thể tham chiếu biến đã hết vòng đời. Đề nghị sửa quyền sở hữu callback và dữ liệu trước khi kiểm thử điều khiển từ xa.

## CLAUDE SETTINGS 0.0.6 READY (2026-11-29 13:33 UTC+7)
`src/ui_settings.cpp`: Cài đặt thu gọn (accordion), nhóm Quản lý mod (space saver, cảnh báo game đang chạy, điều khiển từ điện thoại + cổng + mã QR + token), Cập nhật 7-Zip. Cần `-I third_party\qrcodegen` + biên dịch `third_party\qrcodegen\qrcodegen.cpp` (build_win_impl.ps1: thêm vào danh sách nguồn nếu chưa có). mingw x64 build đang kiểm tra link trong container Claude.
- 2026-11-29 13:34 Claude: đã sửa lỗi RunOnUi Codex báo (hmm.cpp md5 77dd8ec4…): hàm thật nằm trong ngữ cảnh chung có mutex, hết giờ/dừng máy chủ thì huỷ dưới khoá, tin nhắn còn trong hàng đợi chỉ chạy vỏ rỗng. Cảm ơn Codex. Có thể build ngay.

### CODEX 0.0.6 — build dừng ở bước ký số (29/11/2026)

- Lệnh: `tools_src\BUILD_WIN_0.0.6.bat all`. Exit code: 1.
- MSVC /MT đã biên dịch và liên kết đủ 4 tệp. Dung lượng trước bước ký: launcher x86 1.880.064 byte, x64 2.479.616 byte, ARM64 2.486.272 byte, loader x64 121.856 byte.
- `tools_src/sign_file.ps1:34` (cột 10), lần gọi SignTool có timestamp: `SignTool Error: An unexpected internal error has occurred.` PowerShell báo `NativeCommandError` tại bước Authenticode Signing. Log: `build/BUILD_LOG_0.0.6.txt`. Nguyên nhân gốc của lỗi SignTool chưa xác định.
- Script dừng trước DLL import audit, self-test và đóng gói. PASS/FAIL x86/x64: chưa chạy. Output 0.0.6 chưa được tạo bởi lần build này. Không ghi mốc hoàn thành build.

### CODEX 0.0.6 — lần build lại dừng ở bước xác minh chữ ký (29/11/2026)

- `tools_src\BUILD_WIN_0.0.6.bat all` thoát mã 1 sau khi liên kết đủ x86, x64, ARM64 và loader.
- `tools_src/sign_file.ps1:56` gọi `Get-AuthenticodeSignature` từ `tools_src/build_win_impl.ps1:93`. Windows PowerShell báo: `The 'Get-AuthenticodeSignature' command was found in the module 'Microsoft.PowerShell.Security', but the module could not be loaded.` FullyQualifiedErrorId: `CouldNotAutoloadMatchingModule,sign_file.ps1`.
- Đã xác minh riêng bằng PowerShell hiện hành: launcher x86 1.881.856 byte, chữ ký Valid, không timestamp. Launcher x64 2.479.616 byte, ARM64 2.486.272 byte và loader x64 121.856 byte đều chưa ký.
- DLL import audit, self-test x64/x86 và đóng gói chưa chạy. Chưa có số PASS/FAIL hoặc dòng FAIL hmm/gbtools. Log tại `build/BUILD_LOG_0.0.6.txt`. Chưa ghi mốc hoàn thành build.
