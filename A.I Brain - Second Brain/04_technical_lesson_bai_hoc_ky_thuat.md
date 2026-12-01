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

### 0.0.9 — MSI và danh mục
- Chung đường dẫn cài không đồng nghĩa hai trình cài NSIS/MSI chia sẻ quyền sở hữu: updater, gỡ và nâng cấp phải được phối hợp; không tự chạy Setup lên bản MSI.
- Upstream `latestRelease` hoặc commit hiện tại không chứng minh phiên bản đang dùng đã cũ; cần nguồn baseline hoặc hash trước khi khuyến nghị cập nhật.
- Đường tải dự kiến chỉ hiện khi release thực sự chứa asset; khi lỗi mạng giữ liên kết dự phòng có nhãn phiên bản rõ ràng.
- WiX `AllowSameVersionUpgrades=yes` chủ ý bao gồm VersionMax nên gây ICE61; cùng phiên bản có thể thay thế nhau theo cả hai chiều. Không che cảnh báo hay coi tùy chọn này là cách sửa ICE61.
- MSI có chuỗi tiếng Việt cần code page biểu diễn được dữ liệu; xác minh mã hóa và chuỗi đọc lại từ cơ sở MSI, rồi thử hiển thị thực trên hệ điều hành đích.
- Tài liệu phát hành nháp phải phân biệt tên/URL dự kiến với asset đã công bố; đối chiếu số lượng thực tế và không điền checksum trước khi có build cuối.
- Khi kiểm kê công cụ bên thứ ba, giấy phép trên trang nguồn và hash của bản tải lên không tự chứng minh binary tương ứng mã nguồn hay được phép tái phân phối; lưu bằng chứng đối chiếu riêng trước khi phát hành.
