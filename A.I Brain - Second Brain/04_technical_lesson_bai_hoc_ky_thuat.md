# 04 — Bài học kỹ thuật (0.0.1)

1. **Win7 và TLS:** WinHTTP trên Win7 cần ép `WINHTTP_OPTION_SECURE_PROTOCOLS` = TLS1.2 (và máy cần KB3140245). Nên thử TLS1.2|1.3 trước, lỗi thì lùi về TLS1.2|1.1.
2. **Proxy:** dùng `WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY (4)` trên Win8.1+, lỗi thì lùi về DEFAULT_PROXY.
3. **API mới:** mọi API sau Win7 (`IsWow64Process2`, `DwmSetWindowAttribute` 19/20, `SetProcessDpiAwarenessContext`) phải nạp động. Sau khi build, quét import bằng `objdump -p` để chắc chắn.
4. **mingw và msvcrt:** bản x86/x64 của Ubuntu mingw link `msvcrt.dll`, nên chạy được Win7. llvm-mingw dùng UCRT, chỉ dùng cho ARM64 (Win10+).
5. **Zip Unicode:** `fopen` của miniz không mở được đường dẫn có dấu. Phải dùng `mz_zip_reader_init` + `m_pRead` callback trên `HANDLE` (CreateFileW). Tên entry: nếu có cờ bit 11 hoặc là UTF-8 hợp lệ thì đọc UTF-8, ngược lại đọc CP437. Phải chặn `..`, `:`, đường dẫn tuyệt đối (zip-slip).
6. **Dark mode Win32:** ListView dùng `SetWindowTheme(L"DarkMode_Explorer")`. Header phải custom-draw (`NM_CUSTOMDRAW` → `SetTextColor`). Progress bar phải bỏ theme (`SetWindowTheme(pb,L"",L"")`) thì `PBM_SETBARCOLOR`/`PBM_SETBKCOLOR` mới có tác dụng. Thanh tiêu đề dùng DWM attribute 20 (lùi về 19).
7. **Nút disabled:** màu phải tách hẳn khỏi trạng thái bật (nền pha 22% accent, chữ `subtext`).
8. **Cửa sổ modeless:** khi đóng phải `SetForegroundWindow(MainWindow())`, nếu không cửa sổ chính sẽ bị app khác che.
9. **Gói importer** (lấy từ mã XXMI): tên asset `GIMI-PACKAGE-v*.zip`, `SRMI-TEST-PACKAGE-v*.zip`, `XXMI-PACKAGE-v*.zip`. bo3b/3Dmigoto chỉ lấy thư mục con `x64`. Phiên bản đọc từ `Core/<IMP>/main.ini` (`global $version`), riêng WWMI đọc `WuWa-Model-Importer.ini`.
10. **Logo bên thứ ba:** không tải về để đóng gói. Dùng `PrivateExtractIconsW`/`ExtractIconExW` trên exe game của người dùng lúc chạy.
11. **Chữ tiếng Việt trong nguồn:** lưu UTF-8 không BOM và biên dịch với `-finput-charset=UTF-8` (GCC) / `/utf-8` (MSVC).


# Bài học kỹ thuật (0.0.2, 28/11/2026)
12. **Toolchain trên máy chủ dự án:** chỉ có MinGW UCRT x64 (`D:\yhmingw64`), không có x86/ARM64. Dùng **MSVC 2022 Build Tools `/MT`** (`vcvarsamd64_x86`, `vcvars64`, `vcvarsamd64_arm64`) → x86/x64 không import `ucrtbase`/`api-ms-win-*`, subsystem 6.1, chạy Win7. Container cloud của Claude **không có mingw và không tải được toolchain** → build phải làm trên Windows (`tools_src\BUILD_WIN_0.0.2.bat`).
13. **Tệp .bat phải lưu CRLF.** Với LF, `call :LABEL` báo "The system cannot find the batch label specified".
14. **Shell của Antigravity chạy trong job cô lập:** app khởi chạy từ đó bị tắt khi lệnh kết thúc; ffmpeg `gdigrab` bị Access Denied. → App và quay video phải mở bằng **nhấp đúp `.bat` trong File Explorer** (Claude computer use: Explorer chỉ cho click/nhấp đúp, không gõ).
15. **ffmpeg dừng quay khi màn hình UAC (secure desktop) bật** → quay riêng phần cài đặt sau UAC, hoặc chấp nhận ảnh chụp cho phần đó.
16. **GameBanana apiv11 Util/Search không trả `_nDownloadCount`** → hiện `_nViewCount` (nhãn "Lượt tải/xem").
17. **Chọn thư mục:** dùng `IFileOpenDialog` + `FOS_PICKFOLDERS` (Win7+), khai báo GUID cục bộ (khỏi cần uuid.lib), `SHCreateItemFromParsingName` nạp động; fallback `SHBrowseForFolder` + `BIF_EDITBOX`.
18. **Proxy GitHub của phiên Claude** cho push git nhưng **chặn ghi cài đặt repo** (description/topics/About) và có thể chặn tạo Release → giao Antigravity (`/swarm`, dùng `gh`) hoặc chủ dự án.
19. **Antigravity UI dùng WebView2:** nếu khung chat thành ô xám thì cần cấp quyền computer use cho `msedgewebview2.exe`; cửa sổ cmd riêng của chủ dự án ("YomiHub - tác vụ nhanh") có thể đè lên — không gõ vào đó.
20. **Glacier** (ToF) chỉ có exe đóng gói, không có mã nguồn → không tích hợp; thay bằng quản lý mod `.pak` tự viết.

## Bài học 0.0.3 (28/11/2026)
21. **Rà lại sheet Update mỗi phiên dù sheet không đổi.** Sheet 0.0.3 giống hệt 0.0.2, nhưng grep mã nguồn (`nsfw`, `IsSourceEnabled`) cho thấy 0.0.2 bỏ sót "bật/tắt nguồn + NSFW 18+" (dòng 16). Luôn đối chiếu từng dòng sheet với code thật, không tin báo cáo phiên trước.
22. **Repo trong sheet có thể đã bị xoá** (zenless-zone-zero-mod-menu → 404). Khi đó tự thiết kế theo mô hình an toàn đã biết và ghi rõ vào SPEC.
23. **"Mod menu" = chỉ cài đặt skin** (quyết định chủ dự án 12:09): chỉ đọc/ghi section `[Key*]` có ghi biến `$` + giá trị khởi tạo trong `[Constants]`; section không ghi `$` (chỉ `run =`) bị bỏ qua. Không bao giờ thêm tuỳ chọn gameplay.
24. **Ghi INI của mod phải "phẫu thuật"**: chỉ thay đúng dòng, giữ BOM/CRLF/chú thích/thứ tự, sao lưu `*.ini.yomi.bak` lần đầu. Kiểm chứng bằng `diff` trên đĩa sau khi bấm UI.
25. **Dung lượng exe nhỏ: kiểm tra tài nguyên nhúng trước khi tối ưu code.** YomiLoader64 bỏ STL vẫn 281 KB vì nhúng `app.ico` 166 KB (9 kích cỡ) → icon riêng 16/32/48 px (6,9 KB) → 122 KB.
26. **"Unknown publisher" chỉ hết khi tệp được KÝ Authenticode** bằng chứng chỉ mà máy tin cậy. Đổi CompanyName/PublisherDisplayName là chưa đủ. Chứng chỉ tự ký (`New-SelfSignedCertificate`, EKU 1.3.6.1.5.5.7.3.3) chỉ được tin trên máy đã cài `.cer` vào Root + TrustedPublisher; muốn mọi máy tin cần chứng chỉ OV/EV hoặc Azure Trusted Signing (chủ dự án tự xác minh danh tính).
27. **Ký cả trình gỡ cài đặt NSIS** bằng `!uninstfinalize` (NSIS 3.08+), Setup bằng `!finalize`; luôn `/tr http://timestamp.digicert.com /td SHA256` để chữ ký còn hiệu lực sau khi chứng chỉ hết hạn.
28. **Đổi Publisher của MSIX = đổi danh tính gói** (PublisherId mới, ví dụ `s2nzpqhm4qvqm` → `wga08xepayj4j`): bản MSIX cũ không tự nâng cấp, phải gỡ; mọi script dùng `shell:AppsFolder\<PFN>!App` phải tự dò `(Get-AppxPackage <Name>).PackageFamilyName`, không ghi cứng.
29. **NSIS cài per-machine phải `SetShellVarContext all`** trước khi tạo shortcut, nếu không shortcut chỉ nằm trong Start Menu của tài khoản chạy bộ cài.
30. **Thử F10 / phím nóng không cần game thật:** chép `charmap.exe` **kèm `en-US\charmap.exe.mui`** thành `GenshinImpact.exe` (`QA\10_GIA_LAP_GAME_GI.bat`) — thiếu tệp MUI thì bản sao tự thoát ngay.
31. **Hết credit Antigravity giữa chừng** ("AI credits balance is too low"): chủ dự án đổi model (Gemini 4 Hydrogen High) rồi gửi `/swarm tiếp tục đi`; Claude kiểm tra tệp trên đĩa (cert, Output, log build) để biết việc đã làm tới đâu thay vì giả định.

## Bài học 0.0.4 (28/11/2026)
32. **"Có tên trong danh sách dự án" ≠ đã tích hợp.** Chủ dự án hỏi Twintail/MIMITools: chỉ có trong `kProjects[]`. Khi rà soát, grep cả tính năng (manifest, FPS, Hunting), không chỉ tên repo.
33. **Lấy dữ liệu game từ nguồn có cấu trúc** (TwintailTeam/game-manifests: `paths.exe_filename`) thay vì đoán; đoán `7DS.exe` sai, đúng là `7dsgc.exe`.
34. **FPS kiểu KeqingUnlock** cho HSR/HI3 là chỉnh cài đặt của chính game (JSON REG_BINARY trong HKCU, tên value có hậu tố `_h<hash>` → dò theo tiền tố), an toàn hơn ghi bộ nhớ; GI vẫn dùng gói SpectrumQT.
35. **Zip "một thư mục gốc"** không phải lúc nào cũng là thư mục bọc: với mod asset, nếu thư mục đó tồn tại trong thư mục game (`BlueArchive_Data`) thì phải giữ.
36. **Quy tắc thư mục dành riêng phải hẹp** (chỉ `_backup`, `_applied`…), không chặn mọi tên bắt đầu bằng `_` — selftest đặt tên `__selftest_*` đã lộ lỗi.
37. **Icon game = icon của exe người dùng chọn**; exe giả lập QA (bản sao YomiLoader cũ / charmap) làm chủ dự án tưởng lỗi logo → luôn có huy hiệu chữ + cho người dùng tự đổi icon; không bao giờ đóng gói logo bên thứ ba.
38. **Container Claude: chạy Wine tải về bị hệ thống an toàn chặn** ("Undermining Oversight"); appimagetool (`--appimage-extract-and-run`) thì được. Kiểm thử script Linux bằng "wine giả" (script in tham số) + cây thư mục Steam giả (thư viện phụ, Proton tên có dấu cách).
39. **Không xác nhận hộ chủ dự án các hộp "đủ 18 tuổi"** — hệ thống an toàn chặn; kiểm thử nhánh "No" và để chủ dự án tự thử nhánh "Yes".
40. **Lệnh `rm -rf` dùng biến `$HOME`** bị chặn (nguy cơ xoá /root) → dùng thư mục mới với đường dẫn cố định, không xoá.
41. NSIS 32-bit ghi khoá gỡ cài đặt vào `HKLM\Software\WOW6432Node\…`; script QA phải truy vấn cả hai nhánh.
42. Antigravity có thể báo số mục selftest khác log (39/45 vs 33) → luôn đếm lại trong `build/BUILD_LOG_*.txt` trước khi ghi báo cáo.


## Bài học 0.0.5 (28/11/2026)
43. **Tên tệp đồng bộ `_sync/*.tgz` phải là duy nhất** (tiền tố phiên, ví dụ `c005_*`). `device_commit_files` từ chối ghi đè tệp trùng tên, nhưng lệnh `tar -xzf` chạy ngay sau vẫn giải nén **tệp cũ cùng tên** từ phiên trước → 9 tệp bị ghi đè bằng bản 0.0.2 (đã khôi phục ngay bằng md5). Luôn kiểm tra kết quả `written` trước khi giải nén, và liệt kê `tar tzf` trước khi `--overwrite`.
44. **`tar.exe` của Windows (bsdtar 3.8.9) đổi tham số qua code page ANSI**: tên tệp có dấu ("đỏ") thành "d?" → "Failed to open". `-C <thư mục chưa tồn tại>` cũng lỗi. Cách làm: tạo hard link (hoặc bản sao) tên ASCII ngay trong thư mục đích, chạy tar với `lpCurrentDirectory` = thư mục đích, không dùng `-C`. 7-Zip/UnRAR dùng API Unicode nên không bị.
45. **Biến tên `small` trong code Windows** trùng `#define small char` (rpcndr.h) → MSVC báo C2632. Tránh `small`, `near`, `far`, `interface`.
46. **Container Claude không có trình biên dịch Windows** → viết `QA\CHECK_CLAUDE_CORE.bat` (cl /c x86 + x64) và nhấp đúp trong Explorer để kiểm tra phần lõi trước khi Antigravity build; log ở `build\CHECK_CLAUDE_CORE.txt`.
47. **"Không nhúng extension" mà selftest vẫn cần 12 game** → selftest tự cài manifest từ thư mục `extensions\` của repo (`..\extensions` khi chạy từ `build\`, hoặc `--ext-dir`), không đưa manifest nào vào exe.
48. **Lọc tệp nén phải tập trung ở một hàm** (`IsArchiveFile`): mods/assetmods/pakmods/kéo-thả đều gọi nó, nên thêm định dạng mới chỉ cần sửa một chỗ + magic bytes; nhưng **bộ lọc hộp chọn tệp và nhãn nút** nằm trong UI, phải rà riêng (QA 0.0.5 phát hiện còn "zip/7z/rar").
49. **Nguồn tìm mod "toàn trang"** (ModWorkshop, ModDB…) phải ghép tên game vào truy vấn, nếu không kết quả lẫn game khác.
50. **Antigravity hết credit giữa đợt sửa lỗi** (lần 2, sau bài 31): Claude kiểm tra tệp trên đĩa xem đã sửa tới đâu, tự làm phần còn lại (ghi `// Claude integration`), tự build bằng `tools_src\BUILD_WIN_0.0.5.bat`; khi màn hình đăng nhập Antigravity phủ toàn màn hình thì **dừng thao tác chuột** và hỏi chủ dự án.
51. **Logo game theo yêu cầu chủ dự án**: lấy từ repo Yomi-Logo, chuyển PNG 128 px, đặt trên Yomi-Website (`game-mod/icons/`), manifest trỏ `icon` tới đó; app chỉ tải khi người dùng cài extension (không nhúng vào exe). Repo Yomi-Logo thiếu WuWa/ZZZ → chủ dự án gửi ảnh → extension 1.0.3.
52. **Kiểm thử "không nhúng" phải dùng thư mục Portable MỚI** (`QA\20_PORTABLE_005_MOI.bat`), vì `Output\QA\portable-x64` cũ đã có `Data\Extensions` từ 0.0.4.
53. **Phản ánh "theme tối mất logo" có thể là nguyên nhân khác**: so sánh 2 bản (mới cài vs nâng cấp) trước khi sửa giao diện tối — lỗi thật ở dữ liệu nâng cấp (manifest không có `icon`). Thông điệp `WM_YOMI_THEME` không làm thanh bên vẽ lại → cần `RedrawWindow(RDW_ALLCHILDREN)`.
54. **`ClearGameIconCache()` không được gọi từ luồng phụ** (tranh chấp với UI) → khoá cache icon theo đường dẫn + mtime, tệp mới tự được nhận.
55. **Đóng gói phải theo kịp cấu trúc thư mục mới** (`7z\`, `docs\`): script Linux `cp -f` không `-r` dừng giữa chừng → kiểm tra nội dung từng gói (`tar tzf`, `--appimage-extract`, `cmp` exe).
56. **7-Zip 26.06 build bằng MSVC `/MT` vẫn chạy Windows 7** khi ép `MY_SUB_SYS_VER=6.01`; kiểm bảng import chỉ còn KERNEL32/USER32/ADVAPI32/OLEAUT32.
57. **FPS phải nằm trong Cài đặt ứng dụng** (sheet dòng 31): khi rà soát, kiểm cả việc *xoá* UI cũ ở trang game, không chỉ thêm UI mới ở Cài đặt.
58. **Antigravity: tác vụ nền có thể treo** (0.0.5: "Locate gh.exe" >12 phút) → tin nhắn mới bị xếp hàng "Queued Messages"; bấm mũi tên → bên phải tin nhắn xếp hàng để gửi ngay. Release v0.0.5 tạo qua GitHub REST API (06:30), 8/8 asset, SHA-256 khớp.
59. **Hộp UAC làm ffmpeg gdigrab dừng** (video 1 giây): bắt đầu quay SAU khi chủ dự án đã bấm UAC, hoặc chạy script cài trước rồi mới quay phần kiểm thử bản cài. Kiểm tra tệp video lớn dần (`ls -l` 2 lần) trước khi thao tác.
60. **Selftest bản cài mở chuỗi hộp thoại** (Quản lý Extension → Dự án GitHub → Nhật ký); khi "Shellhost" chiếm tiền cảnh, nhấp bị chặn — đóng app bằng `QA\8_DONG_APP.bat`, đừng nhấp mò vào nút phía sau.
61. **Trước khi quay video / build, kiểm tra dung lượng trống ổ D:** (`df -h $HOME/mnt/<folder>`). 0.0.5: D: đầy 100 % → ffmpeg dừng giữa chừng (mkv thiếu trailer, sửa bằng `ffmpeg -c copy` sang ổ khác), `cp` báo `Input/output error`. Lỗi I/O khi ghi = nghĩ ngay tới ổ đầy.
62. **Game HoYoverse (Genshin Impact, Honkai Impact 3rd, Honkai: Star Rail): bấm Esc để hiện chuột** và thao tác menu/cửa sổ (chủ dự án lưu ý 29/11/2026). Nhưng `GenshinImpact.exe` chạy quyền Administrator (anti-cheat) → công cụ computer-use của Claude (không nâng quyền) bị Windows UIPI chặn mọi phím/nhấp vào game (đã thử Esc, F10, F12, nút thu nhỏ: không tác dụng) và cửa sổ game luôn giành tiền cảnh. Khi test thật: nhờ chủ dự án bấm phím trong game (Esc, F10, đổi nhân vật 1–4) và đưa launcher lên trên; Claude chỉ chụp màn hình kiểm tra. Đặt game ở chế độ cửa sổ (Cài đặt → Graphics → Display Mode) để thấy cả game và launcher.
63. **Tên thư mục sao lưu/lô phải duy nhất trong cùng một giây** (0.0.5.1): `yyyymmdd-hhmmss` không đủ khi selftest/người dùng bấm nhanh → thêm ms + bộ đếm + hậu tố. **Harness giả lập phải tái hiện điều kiện xấu nhất** (đồng hồ đứng yên), nếu không lỗi chỉ lộ trên Windows.
64. **GameBanana** chặn từ container và VM thiết bị (403) → đọc thông tin bằng WebFetch `https://gamebanana.com/apiv11/Tool/<id>/ProfilePage` (có `_aFiles`, `_sLicense`, `_aLicenseChecklist`), tải tệp nhờ Antigravity trên máy chủ dự án.
65. **Kiểm tra giấy phép trước khi đóng gói công cụ cộng đồng**: CC BY-NC-ND / không có LICENSE = không được sửa/phân phối lại nếu chưa xin phép → hỏi chủ dự án; khi chủ dự án xác nhận đã xin phép, ghi rõ "xác nhận bởi chủ dự án ngày …" trong INFO.md/README/ứng dụng và giữ ghi công.
66. **Đọc nội dung tệp chủ dự án gửi, kể cả khi được bảo "an toàn"**: thư mục "Game - Grand Theft Auto V" có trainer gian lận và bản vá exe GTA VI (gỡ kết nối mạng) → không tích hợp, chỉ lấy phần hợp lệ (AddedPeds, danh sách skin). Gói "starter pack" có thể là mod 18+ chứ không phải mã nguồn.
67. **Đồng bộ D: → container**: README/.gitignore trên D: có thể là bản cũ → so sánh từng tệp, không chép đè mù; `tools/` bị .gitignore → `git add -f tools/ORFix`.
68. **Khi chủ dự án nói "chưa thấy bo tròn"**: kiểm tra MỌI chỗ dùng control đó (`grep PROGRESS_CLASSW`), không chỉ thanh mới làm. 0.0.6: thanh Tải xuống đã bo tròn nhưng 6 thanh tiến trình cũ vẫn vuông → lớp vẽ riêng `YomiRoundProgress` thay thế 1-1 (nhận đủ `PBM_*`).
69. **Trạng thái theo game lưu trong map phải gộp, không ghi đè** khi một thao tác có thể chạy lại (0.0.6: lần Khởi chạy thứ 2 ghi đè `g_started` bằng danh sách rỗng → ứng dụng chạy kèm không được đóng; mỗi lần khởi chạy tạo thêm luồng theo dõi). Luồng nền theo dõi theo game → giữ tập `g_watching` để chỉ có một luồng.
70. **Playlist/preset và cờ loại trừ**: mod bị loại trừ vẫn "có mặt" (không báo thiếu) nhưng không đổi trạng thái. Sau thao tác đổi cấu trúc thư mục mod (giải nén mod đã nén) phải quét lại danh sách.
71. **Explorer là cấp "click"**: không gõ được đường dẫn. Điều hướng: thanh bên *testmods_005* → breadcrumb *Game Mod Launcher* → nhấp đúp. Sau khi `device_commit_files` thêm tệp, Explorer có thể chưa làm mới → danh sách lệch dòng, nhấp đúp nhầm tệp .txt (mở hộp "Open with"). Luôn `zoom` xác nhận tên dòng ngay trước khi nhấp đúp.
72. **Video ffmpeg có thể dừng sớm không báo** (0.0.6: chỉ ghi 13:47–14:14). Kiểm tra `ls -l` video tăng dần trước mỗi phần kiểm thử quan trọng; ảnh chụp computer-use lưu ở `/tmp/claude-tool-results/<id>/` trong container → chép về `Output/QA/<ver>_screenshots/claude_qa/` làm bằng chứng.
73. **Proxy container trả 401 khi tải tệp Release** → kiểm tra link tải từ VM thiết bị (`device_bash curl -sIL`), kết quả 200 + SHA-256 khớp.
74. **Hộp Windows Firewall** khi máy chủ điều khiển từ xa mở cổng: là cài đặt bảo mật → không tự bấm, báo chủ dự án chọn.

## 0.0.7 — Giao diện Codex

- Tránh kết thúc chú thích C++ bằng gạch chéo ngược. MSVC nối dòng trước khi bỏ chú thích, khiến chỉ thị tiền xử lý kế tiếp có thể biến mất. Khi thêm worker Win32, kiểm tra mã WM_APP với hợp đồng hiện tại để tránh trùng thông báo theme.
- So khớp đường dẫn thư mục đích trước khi ghi ảnh và metadata. So trước/sau chỉ xác định được thư mục mới, còn trường hợp cài đè/PAK cần đường dẫn do API cài đặt trả về.


### 0.0.7 — UI đợt 2
- Tách cảnh báo FPS khỏi lỗi khởi chạy và lấy cảnh báo ngay trong worker đã gọi LaunchGame. Phân biệt nguồn web-only và công cụ chỉ có homepage trước khi gọi API.


### 0.0.7 — Claude (lõi, build, QA)
- **API INI của Windows (`GetPrivateProfileString`/`WritePrivateProfileString`) là ANSI với tệp không có BOM** → tên preset tiếng Việt ("Preset Đẹp.ini") bị hỏng. Tệp cấu hình của bên thứ ba (ReShade.ini…) phải đọc/ghi bằng hàm INI UTF-8 tự viết.
- **Cột ListView thêm ở cuối có thể nằm ngoài màn hình**. Cột quan trọng (vd. "Nhân vật") phải đưa lên bằng `ListView_SetColumnOrderArray`, và kiểm thử bằng mắt, không chỉ bằng selftest.
- Khi một hàng điều khiển xuất hiện/biến mất làm bố cục dịch xuống, phần vẽ tay (GDI+) trên cửa sổ cha để lại "bóng ma" → gọi `InvalidateRect(hwnd, nullptr, TRUE)` sau `LayoutPage`.
- API GameBanana trả `_sLicense` là HTML **đã mã hoá thực thể** (`&lt;a …&gt;`) → giải mã trước rồi mới bỏ thẻ (`StripHtml(StripHtml(x))`).
- Chương trình C++ bên thứ ba có chuỗi tiếng Trung (genshin-fps-unlock): build MSVC cần `/source-charset:utf-8 /execution-charset:.936`; tool cần `requireAdministrator` → nhúng manifest bằng `/MANIFESTINPUT`.
- Port công cụ Python sang C++: luôn so kết quả **từng byte** với bản gốc trên cùng mod thử (đã làm với 7.2 Fix), kiểm tra chạy lại không sửa trùng (idempotent) và khôi phục.
- Văn bản trạng thái phải theo lựa chọn hiện tại (bản native "Có sẵn" chứ không "Chưa cài"; nguồn GitHub mã nguồn mở không ghi "tác giả cho phép").
- GameBanana chặn tải từ container/VM (403) và bộ phân loại chặn lấy bằng JS → **không lách**; nhờ chủ dự án tải bằng Cốc Cốc (hộp thoại Save As) vào đúng thư mục dự án.

### 0.0.8 — Bố cục Menu Mods
- Dùng một bảng thứ tự vị trí cho mọi extension. Điều khiển tương đương giữa 3Dmigoto, .pak và asset dùng chung vị trí và giữ handler hiện có. Kiểm tra khả năng áp dụng độc lập với trạng thái thu gọn nhóm.

## Bài học 0.0.8 (30/11/2026)
75. **Kiểm tra repo đích trong sheet có nội dung thật không.** 0.0.8: `Yomi-Game-Mod-Model-Importer` chỉ có LICENSE + README 2 dòng dù sheet dòng 32 đã có từ 0.0.4 — các bản trước tích hợp vào app nhưng quên đẩy "cài đặt" lên repo. Rà mỗi repo đích bằng `git clone --depth 1` + `ls`.
76. **Giấy phép đọc từ tệp LICENSE thật, không đoán.** Lấy nhanh 126 repo: `git clone --depth 1 --filter=blob:none --no-checkout` rồi `git show HEAD:LICENSE` (~14 s, 8 luồng). Bộ phân loại theo chuỗi có thể nhầm (libarchive có đoạn CC0 → bị gán CC0, thực tế BSD-2-Clause) → soát lại bằng mắt các giấy phép "lạ". API GitHub của các repo không gắn vào phiên bị chặn (403), git clone công khai thì được.
77. **Một nguồn dữ liệu, nhiều đầu ra:** `docs/credits.json` → app (`credits_data.inc`), `CREDITS.md` mọi repo, trang website. Sửa một chỗ rồi chạy `tools_src/gen_credits.py` cho tất cả; không sửa tay từng README.
78. **So phiên bản phải cùng nguồn:** `Core/GIMI/main.ini` ghi `8.94`, tag Release là `v8.9.4` → `CompareVersions` coi 8.94 > 8.9.5. So tag với tag (`yomi_version.txt` ghi lúc cài).
79. **Selftest không được so chuỗi phiên bản cứng** (`== "0.0.7"`) — dùng `>=`. Selftest ReShade (và mọi thao tác chặn khi game chạy) sẽ lỗi nếu game giả QA còn mở → đóng `GenshinImpact.exe` giả trước khi build/selftest.
80. **Thao tác hàng loạt gọi hàm đơn lẻ có hiệu ứng phụ** (SetModEnabled tự gửi F10) → 5 mod = 5 lần nạp lại. Bọc lô bằng `ModBatchScope` và gửi một lần ở cuối; kiểm chứng bằng đếm dòng `SendReloadKey` trong Nhật ký.
81. **Container Claude cài được MinGW** (`apt-get update && apt-get install g++-mingw-w64-x86-64-posix`) → build thử/kiểm cú pháp trước khi nhờ MSVC; bắt được lỗi thiếu `#include` mà MSVC che. `build.sh` cần chạy từ gốc repo (script `cd` theo `$0`) và `OUT` tương đối (windres dùng `../$obj`).
82. **AppImage/thư mục chỉ đọc:** khi chép ứng dụng sang thư mục người dùng, chép cả thư mục con (`7z/`, `tools/`, `docs/`) — lỗi `find -maxdepth 1 -type f` tồn tại từ 0.0.5 đến 0.0.7 mà không ai thấy vì chỉ thử bản tar.gz chạy tại chỗ. Thử AppRun với `APPIMAGE=…` + HOME giả + wine giả và liệt kê thư mục đích.
83. **Giao diện "mục không áp dụng"** phải là ô có khung + làm mờ + lý do, không phải chữ trơn; nhãn phải nói đúng tên trong sheet ("Script Hook V"), và mục trùng chức năng (Xoá mod vs Xoá đã chọn) phải chỉ chỗ dùng thay vì "không áp dụng".
84. **ChatGPT Desktop có 2 app:** "ChatGPT" (gói `OpenAI.Codex…`, dùng cho Codex) và "ChatGPT Classic" (`OpenAI.ChatGPT-Desktop…`). Chủ dự án muốn dùng **ChatGPT Desktop Codex**. Đặt mức suy luận High trước khi giao việc; Codex có thể đổi tệp sang CRLF → khi ghép vào git chuẩn hoá LF (`tr -d '\r'`).
85. **Chủ dự án có thể dừng khẩn cấp computer use** → không dùng màn hình nữa cho tới khi được bảo "tiếp tục", rồi xin lại quyền (resolve + request). Trong lúc chờ: làm việc qua device_bash/tệp.
86. **App MSIX cấp quyền computer use được** bằng AUMID `YomiHub.YomiGameModLauncher_<PublisherId>!YomiGameModLauncher` (0.0.8; trước đây tưởng không được). Bản cài Setup: cấp theo đường dẫn `c:\program files\yomi-game mod launcher\yomigamemodlauncher.exe`.
87. **Đọc kết quả selftest của bản cài** (dữ liệu ở `%LOCALAPPDATA%`, device_bash không thấy): mở Nhật ký → *Sao chép* → `computer_read_clipboard` (tệp > 400 KB, lọc bằng Python theo giờ chạy).
88. **Lưu tiến độ ≤ 5 phút/lần** (yêu cầu chủ dự án 30/11/2026 08:59): append `PROGRESS_TIEN_DO.md` sau mỗi bước, kể cả khi đang chờ build.



### 0.0.9 — Claude (điều phối, lõi Windows, build, QA, phát hành)
89. **Có 3 bản A.I Brain + 3 bản TECHNICAL_UPDATE_NOTES trên máy** (`A.I Project - Game Mode\`, `…\Game Mod Launcher\`, `GitHub\Yomi-Game-Mode\`) và chúng lệch nhau (bản trong repo GitHub đã cũ hơn 1 phiên). Đầu phiên: so `wc -c`/mtime, chọn bản đầy đủ nhất làm gốc, đồng bộ cả 3 **trước khi** giao tác nhân khác ghi vào; cuối phiên: ghi vào một bản rồi chép sang 2 bản còn lại.
90. **Thư mục build ≠ thư mục git**: build/ký/QA ở `A.I Project - Game Mode\Game Mod Launcher\` (có `appx\cert\*.pfx`, `tools\nsis`, `tools\ffmpeg.exe`, `tools\wix`), git ở `GitHub\Yomi-Game-Mode\`. Sửa mã ở repo git rồi `cp` sang thư mục build; trước mỗi build chạy `diff -q --strip-trailing-cr` để chắc không sót tệp (hai thư mục khác nhau CRLF/LF).
91. **`device_commit_files` có thể ghi bản CŨ** của một tệp vừa sửa lại trong `/mnt/user-data/outputs` (đọc bản lưu trước của phiên) → bản sửa #3 không vào build 4. Với tệp đã commit một lần, **sửa trực tiếp trên máy bằng device_bash (python read-modify-write)** rồi `grep` xác nhận chuỗi mới trước khi build.
92. **Đừng chép mã mới vào thư mục build khi build đang chạy** (danh sách `.cpp` trong `build_win_impl.ps1` đã nạp vào bộ nhớ; x64/arm64 biên dịch sau sẽ lấy mã mới → lỗi link). Muốn đổi mã giữa chừng: đóng cửa sổ cmd build (dừng cả cl.exe) rồi build lại.
93. **Selftest so phiên bản bằng chuỗi cứng lặp lại mỗi bản** (0.0.8 L3, 0.0.9 L1). Quy tắc: mục kiểm tra phiên bản cũ dùng `CompareVersions(YOMI_VERSION, "x") >= 0`; chỉ một mục "phiên bản hiện tại" so bằng, ghi chú "sửa cùng YOMI_VERSION".
94. **Selftest không được dùng `StateOf()` với id giả mà không xoá** — `g_cfg.games[id]` được lưu vào `config.ini`. Dọn bằng `Cfg().games.erase(id)`.
95. **Game mới không cần ModType mới**: mở rộng `ModType::Asset` bằng trường manifest dữ liệu (`assetRootUp`, `assetWrap`, `toolLinks`, `contentNote`) ít rủi ro hơn nhiều so với thêm nhánh vào ~40 chỗ `modType ==`. The Witcher 3 = exe ở `bin\x64` → `assetRootUp: 2`; LoL = coi `cslol-manager.exe` là "file game", `assetRoot: installed`, `assetWrap {mod}`.
96. **Văn bản cảnh báo viết cứng cho một game sẽ lan sang game mới** (dải "GTA Online" hiện ở The Witcher 3). Mọi văn bản theo game phải lấy từ manifest (`contentNote`), chỉ để văn bản cứng cho đúng id game đó.
97. **Nguồn tìm mod không có mã game thì đừng gọi API tìm theo từ khoá** — GameBanana trả mod của game khác (LoL → Deadlock, W3 → Mafia). Coi là "chỉ mở web" và không chọn sẵn nguồn chỉ-web (tránh tự bật trình duyệt).
98. **Icon extension phải lên website TRƯỚC (hoặc cùng commit) với mục trong `extensions.json`** — chủ dự án thấy "logo lỗi" vì danh mục đã có game mới khi `icons/*.png` chưa tồn tại + GitHub Pages trễ vài phút.
99. **MSI + NSIS cùng một thư mục**: phải chặn chéo (MSI LaunchCondition theo khoá Uninstall của NSIS ở view 32-bit `Win64="no"`; NSIS `Abort` khi thấy `install_source.msi`), app nhận biết kiểu cài qua tệp đánh dấu để tự cập nhật đúng gói (`.msi` → `msiexec /passive`). Kiểm thử MSI trong **Windows Sandbox** (máy thật đã có bản NSIS; cửa sổ msiexec không cấp quyền computer use được → đọc log `/l*v`).
100. **WiX 3.14 do Copilot tải nằm trong `%USERPROFILE%\.copilot\session-state\…\files\wix314`** (ngoài thư mục được chia sẻ) → `make_msi_0.0.9.ps1` tự tìm ở đó và chép một lần vào `tools\wix` cho các lần build sau.
101. **Công cụ của tác nhân khác làm trong worktree riêng** (`GitHub\copilot-worktrees\…`) và ghi PROGRESS ở đó → phải yêu cầu rõ "ghi tiến độ vào repo chính" và Claude tự lấy tệp từ worktree/commit của tác nhân.
102. **computer use**: `type` dán qua clipboard — nếu clipboard vừa bị ghi bởi tin nhắn khác có thể dán nhầm nội dung cũ vào hộp chọn tệp; với đường dẫn quan trọng, `write_clipboard` rồi `ctrl+v` và zoom kiểm tra trước khi Enter. Hộp Run/thanh địa chỉ Explorer là tier "click" → chạy script bằng nhấp đúp tệp `.bat` trong Explorer.
103. **Máy ảo device_bash không vào được GitHub (proxy 403)**; container cloud vào được github.com (git clone/push qua `add_repo` push) nhưng không vào raw.githubusercontent.com/gamebanana. Tạo Release vẫn qua `QA\40_TAO_RELEASE_009.bat` trên máy (git credential đã lưu).
104. **Android minSdk 23: không dùng API Java 8 của `Map`/`Collection`** (`putIfAbsent`, `getOrDefault` của Map, `computeIfAbsent`, `removeIf`, `stream`…) — chỉ có từ API 24 và R8 không tự desugar khi chưa bật `coreLibraryDesugaring`; lỗi chỉ lộ khi chạy trên Android 6 (emulator API 23 hiện "No virtual method putIfAbsent"). Dùng `containsKey` + gán, `getOrPut` của Kotlin. Luôn chạy `gradlew :app:lintRelease` (NewApi) và mở app trên emulator API 23 trước khi phát hành.
105. **Build Android trên máy bằng script**: cần `JAVA_HOME=D:\Programs\ADS\jbr` và `ANDROID_HOME=%LOCALAPPDATA%\Android\Sdk` (không có `local.properties` trong repo) → `yh\qa_apk009\71_BUILD_APK.bat`; adb test: `70_NOTE9_APK.bat` (Note 9 `281038ac31217ece` + `emulator-5554` API 23). Lọc gói bằng applicationId `com.yomiproject.gamemodlauncher`, không `findstr yomi` (khớp cả *tachiyomi*).
106. **Smart App Control (Win 11) chặn mọi exe ký bằng chứng chỉ tự cấp** — Windows Sandbox 26100 bật SAC nên app không mở, Setup.exe trả 1073751882. Tắt SAC trong Sandbox (`VerifiedAndReputablePolicyState=0` + `CiTool -r`) làm Sandbox đăng xuất. ⇒ Kiểm thử cài/gỡ/chặn chéo MSI↔Setup làm trên **máy thật** (`QA\63_KIEM_THU_CAI_DAT_MAY_THAT_ADMIN.bat`, chủ dự án bấm UAC một lần). Muốn hết hẳn: chứng chỉ code-signing từ CA tin cậy hoặc Microsoft Store.
107. **Công cụ của tác giả gốc (.exe lớn) không commit vào git**: Release riêng của repo công cụ (`external-tools-YYYY.MM.DD`, không sửa asset cũ) + `tools.json` (url chỉ `https://github.com/YomiHub-Project/…`, sha256) → launcher tải, kiểm SHA-256, sao lưu cả thư mục mod rồi chạy với cwd = thư mục mod (các script GamingFix/7.2/4.1/HSR dùng `os.getcwd()`). So trùng bằng sha256 trước khi giữ tệp người dùng tải lên.
108. **Phiên Claude Code cloud không được tạo/sửa Release** (`gh api …/releases` → 403 "not permitted for this session type") kể cả khi đã `add_repo push`; git push vẫn được. Release làm bằng PowerShell trên máy với git credential đã lưu (mẫu `QA\40_tao_release_009.ps1`, Mod-Fix: `yh\modfix_x\41_release_modfix.ps1`), kiểm tra `digest` từng asset sau khi tải lên.
109. **`device_commit_files` từ `/mnt/user-data/outputs` chỉ nhận tệp ≤ 25 MB** (lớn hơn → HTTP 400); tệp lớn đã có trên máy thì chép bằng device_bash. `.rar` nhiều phần: giải nén bằng `build\7z\7zz.exe` qua `.bat` (container và máy ảo không có unrar).
110. **Quyền computer use và quyền xoá có thể mất khi máy ảo device_bash khởi động lại** ("No applications are granted", `rm` → Operation not permitted) → xin lại một lần đủ danh sách ứng dụng/thư mục. Nhấp nhầm `.txt` lạ mở hộp `openwith.exe` chặn mọi thao tác → cấp quyền `openwith.exe` để đóng.
111. **Video QA**: ffmpeg trên máy ảo (`/usr/bin/ffmpeg`) cắt đoạn ≤150 s/lệnh; làm mờ khung chat Claude nổi (`crop=530:725:1375:20,boxblur`) và tên tài khoản OneDrive ở thanh bên Explorer (`crop=260:60:0:190`) trên khung 1920×1080; gdigrab dừng khi UAC hiện (màn hình bảo mật) → quay lại sau UAC nếu cần.
112. **Android 6.0 + Compose**: `ModalNavigationDrawer` có thể crash trên API 23 (Antigravity sửa A3) và Android 6.0–7.1 thiếu Root CA mới (Let's Encrypt ISRG X1) → lỗi TLS khi tải danh mục; app phải mang Root CA trong `network_security_config` (A4). Kiểm thử mọi màn hình mạng trên API 23 chứ không chỉ API 34.


## Bài học 113 (0.1.0, 03/12/2026 — chủ dự án yêu cầu): XIN ĐỦ QUYỀN NGAY TỪ ĐẦU
- Tác nhân A.I phải **xác định trước mọi quyền cần cho cả phiên** (build, kiểm thử, phát hành, dọn máy). Khi chủ dự án yêu cầu "cấp quyền hàng loạt", đưa ra **toàn bộ danh sách trong một lần**, không xin rải rác giữa chừng.
- Danh sách chuẩn cho dự án này (xem chi tiết 08_ mục "Danh sách quyền chuẩn"):
  1. Điều khiển máy tính (computer use): Antigravity, ChatGPT (Codex), GitHub Desktop, File Explorer, Android Studio, Visual Studio Code, Visual Studio Installer, Windows PowerShell, Task Manager, Settings; khi chạy app thì xin thêm theo tên process: YomiGameModLauncher.exe, Setup/msiexec, cửa sổ emulator (qemu-system-x86_64.exe), scrcpy nếu dùng, Windows Sandbox.
  2. Clipboard đọc + ghi, tổ hợp phím hệ thống.
  3. Quyền xoá tệp cho cả 6 thư mục kết nối (git cần xoá lock file; cuối phiên dọn bản cũ + dữ liệu kiểm thử).
  4. Quyền ghi GitHub (add_repo push) cho **mọi** repo sẽ sửa: Yomi-Game-Mode, 14 repo *-Mod-Tool-Yomi, Yomi-Game-Mod-FPS, Yomi-Game-Mode-Search, Yomi-Game-Mod-Fix, Yomi-Game-Mod-Model-Importer, Yomi-Website.
  5. Tạo Release: script PowerShell trên máy (git credential đã lưu) — xác nhận trước.
  6. Phần mềm dùng thử / test ứng dụng: chạy bản build, cài/gỡ Setup/MSI/appx (UAC chủ dự án bấm), emulator + thiết bị adb.
- Thứ tự: đọc Brain → liệt kê quyền → xin một lượt → mới giao việc tác nhân khác.
- Bổ sung bài học 113 (chủ dự án 03/12 23:28): xin quyền **chính ứng dụng đang kiểm thử ngay từ đầu phiên**, cùng đợt với các quyền khác — computer use cấp theo đường dẫn exe nên phải xin trước cho: bản Portable mới build (`Output\QA\portable-<ver>-x64\YomiGameModLauncher.exe`, giải nén trước bằng QA\50_PORTABLE_<ver>_MOI.bat rồi resolve theo tên process `YomiGameModLauncher.exe`), bản cài Setup/MSI (`C:\Program Files\Yomi-Game Mod Launcher\YomiGameModLauncher.exe`), bản appx ("Yomi-Game Mod Launcher"), `msedgewebview2.exe` (nội dung trình duyệt trong app WebView2), `cmd.exe`/Command Prompt (cửa sổ build), và emulator/scrcpy nếu dùng. Không chờ tới lúc app hiện ra mới xin.

### 0.1.0 — Claude (điều phối, kho extension, WebView2 QA, phát hành)
- **L1 lặp lại:** selftest so phiên bản viết cứng (`main.cpp`) và `BUILD_APPXBUNDLE.bat` viết cứng 0.0.9. Trước build bản mới: `grep -rn "0\.0\.9"` toàn repo (trừ TECHNICAL_UPDATE_NOTES/Output cũ) và sửa hết.
- **WebView2:** không tin vào một mình sự kiện. Chuỗi chuyển hướng (Cloudflare) bắn NavigationCompleted lỗi `OPERATION_CANCELED` cho lần điều hướng trung gian → không coi là lỗi. Trang SPA có thể chưa bắn NavigationCompleted khi đã hiện → xoá thông báo khởi tạo/lỗi khi DocumentTitleChanged có tiêu đề. Tải về: thăm dò `BytesReceived/State` bằng timer 250 ms song song với sự kiện.
- **Kho tải về:** tệp tạm phải mang tên thật (`Temp\ext\<sha12>\<tên>`) để thanh tải dễ đọc; chỉ chuyển vào kho sau khi SHA-256 khớp.
- **Quyền điều khiển máy có thể hết hạn giữa phiên** (máy ngủ/mất kết nối) → xin lại cả lượt; Portable `.exe` chạy rời không xuất hiện trong danh sách app: chạy nó trước rồi xin quyền theo basename mà ảnh chụp màn hình báo (`yomigamemodlauncher.exe`).
- **Video QA quay toàn màn hình** lẫn cửa sổ Claude/Antigravity/Explorer có tên thiết bị cá nhân → chỉ cắt đoạn có cửa sổ app, làm mờ vùng điều hướng Explorer trước khi đưa lên `tests/`.
- **Bộ lọc an toàn chặn chạy nhị phân tải về (appimagetool)** → không lách; Linux chỉ phát hành tar.gz.
- **Đẩy GitHub bằng máy chủ dự án (yêu cầu 04/12):** máy ảo `device_bash` không ra được github.com (proxy 403) và không dùng được thông tin đăng nhập Windows → sửa/commit trong `D:\A.I Project\GitHub\<repo>` bằng git của máy ảo, rồi bấm **Push origin** trong GitHub Desktop. Khi bản sao trên máy chậm hơn GitHub: tạo `git bundle` từ môi trường cloud, chia phần < 20 MB (giới hạn chuyển tệp), ghép lại trên máy, `git fetch <bundle> main:refs/remotes/origin/main` → `reset --hard` (chủ dự án đồng ý trước) → `git branch -u origin/main`. Repo phải được thêm vào GitHub Desktop (Ctrl+O) mới thấy.
- **Tạo Release / sửa About repo bị chặn với phiên Claude (403 "not permitted for this session type")** → không dùng token đã lưu trên máy để lách; chủ dự án tự chạy `QA\40_TAO_RELEASE_<ver>.bat` và `QA\42_CAP_NHAT_ABOUT_<ver>.bat`.

### 0.1.1 — Claude (12/12/2026)
- **Đọc đúng bản A.I Brain:** có 3 bản (`A.I Project - Game Mode\A.I Brain…`, `Game Mod Launcher\A.I Brain…`, `GitHub\Yomi-Game-Mode\A.I Brain…`). Bản ở thư mục gốc Game Mode bị cũ (thiếu bài học 0.1.0). Luôn so `wc -c`/ngày sửa và đọc **bản mới nhất** (thường là bản repo), cuối phiên chép đè cả 3.
- **Antigravity có thể đã nhận cùng yêu cầu từ chủ dự án** trước khi Claude điều phối → xem cửa sổ Antigravity trước, đọc kế hoạch của nó, rồi gửi `/swarm` + `docs/HANDOFF_ANTIGRAVITY_<ver>.md` chia phạm vi (Android + upstream/repo phụ/website ↔ Windows/build/phát hành) để không sửa chồng tệp.
- **"Extension có update mới"**: so HEAD từng repo `*-Mod-Tool-Yomi` với `extensions.lock` bằng `git ls-remote` + `git clone --bare` trong máy ảo, rồi `git diff --name-only <lock>..HEAD`. Phân biệt commit tài liệu/manifest với thay đổi `src/windows`. Gói importer: `git ls-remote --tags --refs` (ZZMI-Package, XXMI-Libs-Package không có trong sheet nên bảng upstream dễ bỏ sót). App luôn tải importer bản mới nhất lúc cài.
- **Kiểm tra cú pháp ở cloud bằng MinGW-w64** (`apt-get install g++-mingw-w64-x86-64`, `-fsyntax-only -DUNICODE -DNOMINMAX`) trước khi build MSVC trên máy: bắt lỗi namespace ẩn danh (hàm public định nghĩa nhầm trong `namespace {}` → "ambiguous"), dấu `;` lọt vào comment. Thêm `-I third_party/qrcodegen` cho `ui_settings.cpp`.
- **Không sửa `src/` khi build đang biên dịch** (bài 92); soạn đợt sửa trên bản sao cloud rồi chép vào sau khi build qua bước selftest.
- **Selftest ReShade FAIL vì game giả đang chạy**: QA để `GenshinImpact.exe` (charmap) chạy → `SetReShadeEnabled` từ chối (đúng thiết kế). Trước build: đóng mọi game giả (`QA\8b_DONG_GAME_GIA_VA_BUILD_011.bat`).
- **Bộ logo Appx đầy đủ làm phình appxbundle** (3 kiến trúc × bộ ảnh): 8,26 → 13,65 MB với 3,5 MB ảnh; giữ đúng mức sheet (targetsize 16/24/32/48/256 + unplated, scale-400 chỉ cho ô nhỏ) → 1,3 MB/kiến trúc, bundle 11,85 MB. Ảnh có `scale-`/`targetsize-` cần `makepri new` (resources.pri) — không để kèm tệp cùng tên không hậu tố. Không giảm màu PNG gradient (nhiễu chấm thấy rõ).
- **Logo nguồn**: `Yomi-Logo/Yomi-Icon/PNG/Yomi-Game Mode.png` là 2048 px (đủ nét cho 1024/512); bản gốc thư mục gốc chỉ 500 px. ICO: 16–32 BMP 32-bit (Win7), ≥40 PNG.
- **Thanh Tải xuống hiện tên tạm**: mọi chỗ gọi `HttpDownloadFile(url, "<name>.part")` → sửa một lần trong `net.cpp` (bỏ `.part`/`.tmp` khi hiển thị).
- **Video QA**: UAC (màn hình bảo mật) làm `ffmpeg gdigrab` dừng ghi → quay thành nhiều phần, bắt đầu phần mới sau UAC. Che bằng `boxblur` cố định: cửa sổ chat Claude nổi (1375,0,545×750 ở 1920×1080), hàng OneDrive (0,135,250×120), tên điện thoại trong thanh bên Explorer (0,678,250×50). `boxblur` chroma radius ≤ 12 khi vùng cao 50 px.
- **Tắt mod khi game giả đang chạy** → app gửi F10 và đưa cửa sổ game lên trước (đúng tính năng tự nạp lại); computer use phải bấm lại biểu tượng app trên thanh tác vụ.
- **Gói Linux build được ngay trong máy ảo `device_bash`** (Linux) — chép zip Portable + `linux/` sang `$HOME` (tránh chmod trên NTFS), chạy `package_linux.sh`, thử `install.sh`/`--uninstall` với `HOME` tạm.

### 0.1.1 — Antigravity (12/12/2026)
- **Đo chiều cao thanh trạng thái thật trước khi che ảnh/video QA:** Ở chế độ WQHD+ (`1440×2960`), thanh trạng thái Samsung Galaxy Note 9 cao `84 px` (lớn hơn `66 px` ở chế độ FHD+ `1080×2220`). Luôn kiểm tra bằng `adb shell uiautomator dump` (`status_bar_container`) + `read_file` trên ảnh mẫu và dùng `drawbox=x=0:y=0:w=iw:h=88` cho Note 9 WQHD+ (không dùng cứng `h=66`).
- **Tạo tệp `.ini` mẫu bằng PowerShell phải dùng single-quoted here-string (`@' ... '@`):** Dùng double-quoted here-string (`@" ... "@`) làm PowerShell mở rộng biến `$swapvar` thành chuỗi rỗng, khiến `[Key*]` trong `mod.ini` mất dấu `$` và bị Mod Menu (Skin) từ chối.
- **Dùng bản clone sạch trong thư mục scratch cho repo vệ tinh / `Yomi-Website`:** Khi thư mục GitHub trên máy (`D:\A.I Project\GitHub\Yomi-Website`) đang có thay đổi chưa commit của chủ dự án, phải `git clone` sạch vào `scratch\repos\` để chỉnh sửa, kiểm thử và đẩy lên `origin main` mà không đụng bản làm việc cục bộ.
- **Kiểm tra bounding box adaptive icon Android bằng Python sau khi resize:** Icon foreground (`ic_launcher_foreground.png`, `108–432 px`) phải giữ phần logo nằm gọn trong vùng an toàn `<= 61%` cạnh khung (`66/108 dp`, thực tế đạt `59,3%–60,0%`), trong khi legacy `ic_launcher.png` & `ic_launcher_round.png` (`48–192 px`) chiếm `~92%` khung; luôn quét alpha bounding box tất cả PNG xuất ra để xác nhận.
- **Chạy trực tiếp script `.ps1` trong tác vụ tự động:** Khi cần chạy công cụ tự động hoá (như `QA\42_cap_nhat_about_011.ps1`), gọi trực tiếp `powershell -NoProfile -ExecutionPolicy Bypass -File ...` thay vì gọi tệp `.bat` bọc ngoài có lệnh `pause` gây treo chờ nhập phím.

### 0.1.1 — Claude, phiên chốt (12/12/2026 16:41–17:00)
- **Phiên cloud dù có quyền push/admin vẫn KHÔNG tạo được Release** (`POST /releases` → HTTP 403 "Creating, editing, or deleting releases is not permitted for this session type"; GraphQL cũng bị chặn). Không thử lại từ cloud: nhấp đúp `QA\40_TAO_RELEASE_<ver>.bat` trong Explorer (quyền "click" đủ để nhấp đúp), đọc `QA\release_log_<ver>.txt` qua `device_bash` (che độ dài token khi in).
- **Cửa sổ Antigravity bị thu nhỏ thì `open_application` không mở lại được** → xin full control, bấm biểu tượng Antigravity trên thanh tác vụ, ghi lệnh `/swarm` vào clipboard, bấm ô chat → Ctrl+V → nút gửi; nhả full control ngay sau khi gửi, theo dõi tiến độ bằng `PROGRESS_TIEN_DO.md` + `computer_app_screenshot` (nền).
- **Máy ảo `device_bash` và proxy cloud không vào được `*.github.io`** → kiểm tra trang website bằng WebFetch; bản `GitHub\Yomi-Website` trên máy đã cũ (0.0.5.1) vì Antigravity sửa ở bản clone trong `scratch\repos\`.
- **Lệnh `/swarm` cho đợt nhỏ nên giao kèm điều kiện chờ** (`chờ dòng "[Claude] RELEASE … DONE"`) và câu báo hết token (`ANTIGRAVITY HET TOKEN — con lai: …`) để Claude nhận phần còn lại; đợt 3 (About 20 repo + 14 link + Brain) Antigravity xong trong ~3 phút.
